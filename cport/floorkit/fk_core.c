/* fk_core.c: the floor raster, scratch memory, random numbers, masks, curves, distance fields, noise and the
   floor primitives (the C of floor.py + the helpers of signatures.py / signatures2.py). See fk.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fk.h"

/* ------------------------------------------------------------------ rng */
static uint64_t sm64(uint64_t *x) { uint64_t z = (*x += 0x9e3779b97f4a7c15ULL); z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL; z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL; return z ^ (z >> 31); }
void fk_rng_seed(FkRng *r, uint64_t seed) { uint64_t x = seed; for (int i = 0; i < 4; i++) r->s[i] = sm64(&x); r->has_g = 0; }
static uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
static uint64_t xo(FkRng *r) {
    uint64_t *s = r->s, res = rotl(s[1] * 5, 7) * 9, t = s[1] << 17;
    s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t; s[3] = rotl(s[3], 45);
    return res;
}
double fk_random(FkRng *r) { return (xo(r) >> 11) * (1.0 / 9007199254740992.0); }
double fk_uniform(Fk *F, double a, double b) { return a + (b - a) * fk_random(&F->rng); }
int fk_int(Fk *F, int lo, int hi) { if (hi <= lo) return lo; return lo + (int)(fk_random(&F->rng) * (hi - lo)); }
double fk_normal(Fk *F, double mu, double sd) {
    FkRng *r = &F->rng;
    if (r->has_g) { r->has_g = 0; return mu + sd * r->g; }
    double u, v, s;
    do { u = 2 * fk_random(r) - 1; v = 2 * fk_random(r) - 1; s = u * u + v * v; } while (s >= 1 || s == 0);
    double m = sqrt(-2 * log(s) / s); r->g = v * m; r->has_g = 1;
    return mu + sd * u * m;
}
int fk_pick_weighted(Fk *F, const double *w, int n) {
    double t = 0; for (int i = 0; i < n; i++) t += w[i];
    double x = fk_random(&F->rng) * t;
    for (int i = 0; i < n; i++) { if (x < w[i]) return i; x -= w[i]; }
    return n - 1;
}

/* ------------------------------------------------------------------ scratch */
void *fk_alloc(Fk *F, size_t bytes) {
    bytes = (bytes + 15) & ~(size_t)15;
    FkArena *a = &F->arena;
    while (a->used + bytes > a->cap) {
        if (!a->next) {
            FkArena *b = (FkArena *)calloc(1, sizeof(FkArena)); if (!b) return NULL;
            size_t cap = bytes > ((size_t)64 << 20) ? bytes : ((size_t)64 << 20);
            b->buf = (unsigned char *)malloc(cap); if (!b->buf) { free(b); return NULL; }
            b->cap = cap; a->next = b;
        }
        a = a->next;
    }
    void *p = a->buf + a->used; a->used += bytes; memset(p, 0, bytes);
    return p;
}
/* mark = total bytes used over the chain; reset frees back to it */
size_t fk_scratch_mark(Fk *F) { size_t t = 0; for (FkArena *a = &F->arena; a; a = a->next) t += a->used; return t; }
void fk_scratch_reset(Fk *F, size_t mark) {
    for (FkArena *a = &F->arena; a; a = a->next) { if (mark >= a->used) mark -= a->used; else { a->used = mark; mark = 0; } }
}
uint8_t *fk_mask(Fk *F) { return (uint8_t *)fk_alloc(F, (size_t)F->n * F->n); }
double *fk_field(Fk *F, double fill) { size_t N = (size_t)F->n * F->n; double *d = (double *)fk_alloc(F, N * sizeof(double)); if (d && fill != 0) for (size_t q = 0; q < N; q++) d[q] = fill; return d; }

/* ------------------------------------------------------------------ the floor */

int fk_init(Fk *F, double R, double res, uint64_t seed) {
    memset(F, 0, sizeof *F);
    F->R = R; F->res = res; F->n = (int)floor(2 * R / res + 0.5) + 1;
    size_t N = (size_t)F->n * F->n;
    F->h = (double *)calloc(N, sizeof(double)); F->kind = (uint8_t *)calloc(N, 1); F->free = (uint8_t *)malloc(N); F->allow = (uint8_t *)malloc(N);
    F->arena.cap = (size_t)32 << 20; F->arena.buf = (unsigned char *)malloc(F->arena.cap);
    if (!F->h || !F->kind || !F->free || !F->allow || !F->arena.buf) { fk_free(F); return 0; }
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) { size_t q = fk_ix(F, i, j); F->allow[q] = hypot(fk_x(F, i), fk_y(F, j)) <= R + 0.2; F->free[q] = 1; }
    fk_rng_seed(&F->rng, seed);
    fk_mat(F, "ground");
    fk_rim_forget();
    F->axis = NAN;
    F->strength_pct = 100;
    return 1;
}
void fk_rim_release(Fk *F);
void fk_free(Fk *F) {
    fk_rim_release(F);
    free(F->h); free(F->kind); free(F->free); free(F->allow); free(F->arena.buf);
    for (FkArena *a = F->arena.next; a;) { FkArena *b = a->next; free(a->buf); free(a); a = b; }
    for (int k = 0; k < F->nmat; k++) free(F->names[k]);
    memset(F, 0, sizeof *F);
}
int fk_mat(Fk *F, const char *name) {
    for (int k = 0; k < F->nmat; k++) if (!strcmp(F->names[k], name)) return k;
    if (F->nmat >= FK_MAXMAT) return FK_MAXMAT - 1;
    size_t l = strlen(name); F->names[F->nmat] = (char *)malloc(l + 1); memcpy(F->names[F->nmat], name, l + 1);
    return F->nmat++;
}

/* ------------------------------------------------------------------ masks */
uint8_t *fk_disc(Fk *F) { uint8_t *m = fk_mask(F); memcpy(m, F->allow, (size_t)F->n * F->n); return m; }
uint8_t *fk_blob(Fk *F, double cx, double cy, double r, double wobble, int lobes) {
    uint8_t *m = fk_mask(F); double ph0 = fk_uniform(F, 0, 6.283), ph1 = fk_uniform(F, 0, 6.283), ph2 = fk_uniform(F, 0, 6.283);
    FkWin w = fk_win(F, cx, cy, r * (1 + wobble) + F->res);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        double dx = fk_x(F, i) - cx, dy = fk_y(F, j) - cy, a = atan2(dy, dx);
        double rr = r * (1 + wobble * (0.6 * sin(lobes * a + ph0) + 0.3 * sin((lobes + 2) * a + ph1) + 0.2 * sin(2 * a + ph2)) / 1.1);
        if (hypot(dx, dy) < rr) m[fk_ix(F, i, j)] = 1;
    }
    return m;
}
void fk_claim(Fk *F, const uint8_t *m) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) if (m[q]) F->free[q] = 0; }
void fk_take(Fk *F, double cx, double cy, double r) {
    FkWin w = fk_win(F, cx, cy, r);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) if (hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) < r) F->free[fk_ix(F, i, j)] = 0;
}
void fk_paint(Fk *F, const uint8_t *m, const char *name) { int id = fk_mat(F, name); size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) if (m[q]) F->kind[q] = (uint8_t)id; }
int fk_count(Fk *F, const uint8_t *m) { size_t N = (size_t)F->n * F->n; int c = 0; for (size_t q = 0; q < N; q++) c += m[q] != 0; return c; }
void fk_and(Fk *F, uint8_t *a, const uint8_t *b) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) a[q] = a[q] && b[q]; }
void fk_andnot(Fk *F, uint8_t *a, const uint8_t *b) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) a[q] = a[q] && !b[q]; }
void fk_or(Fk *F, uint8_t *a, const uint8_t *b) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) a[q] = a[q] || b[q]; }

static void qsel(double *a, int n, int k) {          /* quickselect: a[k] = the k-th smallest */
    int lo = 0, hi = n - 1;
    while (lo < hi) {
        double p = a[(lo + hi) / 2]; int i = lo, j = hi;
        while (i <= j) { while (a[i] < p) i++; while (a[j] > p) j--; if (i <= j) { double t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; } }
        if (k <= j) hi = j; else if (k >= i) lo = i; else break;
    }
}
static double median_of(double *a, int n) {
    if (n <= 0) return 0;
    qsel(a, n, n / 2); double hi = a[n / 2];
    if (n % 2) return hi;
    double lo = a[0]; for (int i = 1; i < n / 2; i++) if (a[i] > lo) lo = a[i];
    { double m = -1e300; for (int i = 0; i < n / 2; i++) if (a[i] > m) m = a[i]; lo = m; }
    return 0.5 * (lo + hi);
}
double fk_median(Fk *F, const uint8_t *m) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; int c = 0;
    double *buf = (double *)fk_alloc(F, sizeof(double) * (size_t)fk_count(F, m) + 8);
    for (size_t q = 0; q < N; q++) if (m[q]) buf[c++] = F->h[q];
    double r = median_of(buf, c); fk_scratch_reset(F, mk); return r;
}
FkWin fk_win(const Fk *F, double cx, double cy, double r) {
    int k = (int)(r / F->res) + 2, j = (int)floor((cy + F->R) / F->res + 0.5), i = (int)floor((cx + F->R) / F->res + 0.5);
    FkWin w = { i - k, i + k + 1, j - k, j + k + 1 };
    if (w.i0 < 0) w.i0 = 0; if (w.j0 < 0) w.j0 = 0; if (w.i1 > F->n) w.i1 = F->n; if (w.j1 > F->n) w.j1 = F->n;
    if (w.i1 < w.i0) w.i1 = w.i0; if (w.j1 < w.j0) w.j1 = w.j0;
    return w;
}
double fk_win_median(Fk *F, FkWin w) {
    int c = 0, cnt = (w.i1 - w.i0) * (w.j1 - w.j0); if (cnt <= 0) return 0;
    size_t mk = fk_scratch_mark(F); double *buf = (double *)fk_alloc(F, sizeof(double) * (size_t)cnt);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) buf[c++] = F->h[fk_ix(F, i, j)];
    double r = median_of(buf, c); fk_scratch_reset(F, mk); return r;
}
void fk_raise_to(Fk *F, FkWin w, const uint8_t *m, double top, const char *name) {
    int id = fk_mat(F, name);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) { size_t q = fk_ix(F, i, j); if ((!m || m[q]) && top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
}

/* ------------------------------------------------------------------ points */
FkPts fk_pts(Fk *F, int n) { FkPts p; p.n = n; p.x = (double *)fk_alloc(F, sizeof(double) * (size_t)(n > 0 ? n : 1)); p.y = (double *)fk_alloc(F, sizeof(double) * (size_t)(n > 0 ? n : 1)); return p; }
double fk_axis_angle(Fk *F) {
    if (isnan(F->axis)) return fk_uniform(F, 0, M_PI);
    double r = fk_random(&F->rng), a = F->axis + (r < 0.4 ? 0 : r < 0.7 ? M_PI / 2 : (r < 0.85 ? M_PI / 4 : -M_PI / 4));
    return a + fk_uniform(F, -0.14, 0.14);
}
FkPts fk_curve(Fk *F, double angle, double offset, double bend) {
    double a = isnan(angle) ? fk_axis_angle(F) : angle, ext = 1.15, k = fk_uniform(F, -1, 1) * bend, ph = fk_uniform(F, 0, 6.283);
    int n = 60; FkPts p = fk_pts(F, n);
    for (int q = 0; q < n; q++) {
        double t = (-1 + 2.0 * q / (n - 1)) * F->R * ext;
        double d = offset + k * sin(M_PI * (t / (F->R * ext)) + ph) * 0.5 + k * (t / F->R) * (t / F->R) * 0.5;
        p.x[q] = t * cos(a) - d * sin(a); p.y[q] = t * sin(a) + d * cos(a);
    }
    return p;
}
FkPts fk_walk(Fk *F, double sx, double sy, double length, double step, double turn, double heading) {
    double a = isnan(heading) ? fk_uniform(F, 0, 6.283) : heading; int n = (int)(length / step) + 1; if (n < 2) n = 2;
    FkPts p = fk_pts(F, n); p.x[0] = sx; p.y[0] = sy;
    for (int q = 1; q < n; q++) { a += fk_normal(F, 0, turn); p.x[q] = p.x[q - 1] + step * cos(a); p.y[q] = p.y[q - 1] + step * sin(a); }
    return p;
}
FkPts fk_line(Fk *F, double x0, double y0, double x1, double y1, int n) {
    if (n < 2) n = 2; FkPts p = fk_pts(F, n);
    for (int q = 0; q < n; q++) { double t = (double)q / (n - 1); p.x[q] = x0 + (x1 - x0) * t; p.y[q] = y0 + (y1 - y0) * t; }
    return p;
}
void fk_pts_tangent(FkPts p, int k, double *tx, double *ty) {
    int a = k > 0 ? k - 1 : 0, b = k < p.n - 1 ? k + 1 : p.n - 1;
    double dx = p.x[b] - p.x[a], dy = p.y[b] - p.y[a], l = hypot(dx, dy);
    if (l < 1e-12) { *tx = 1; *ty = 0; } else { *tx = dx / l; *ty = dy / l; }
}
void fk_pts_normal(FkPts p, int k, double *nx, double *ny) { double tx, ty; fk_pts_tangent(p, k, &tx, &ty); *nx = -ty; *ny = tx; }
FkPts fk_offset(Fk *F, FkPts p, double off) {
    FkPts o = fk_pts(F, p.n);
    for (int k = 0; k < p.n; k++) { double nx, ny; fk_pts_normal(p, k, &nx, &ny); o.x[k] = p.x[k] + nx * off; o.y[k] = p.y[k] + ny * off; }
    return o;
}
FkPts fk_concat(Fk *F, FkPts a, FkPts b) {
    FkPts c = fk_pts(F, a.n + b.n);
    memcpy(c.x, a.x, sizeof(double) * a.n); memcpy(c.y, a.y, sizeof(double) * a.n);
    memcpy(c.x + a.n, b.x, sizeof(double) * b.n); memcpy(c.y + a.n, b.y, sizeof(double) * b.n);
    return c;
}
double fk_pts_length(FkPts p) { double s = 0; for (int k = 1; k < p.n; k++) s += hypot(p.x[k] - p.x[k - 1], p.y[k] - p.y[k - 1]); return s; }
void fk_pts_at(FkPts p, double s, double *x, double *y, int *k) {
    double acc = 0;
    for (int q = 1; q < p.n; q++) {
        double l = hypot(p.x[q] - p.x[q - 1], p.y[q] - p.y[q - 1]);
        if (acc + l >= s || q == p.n - 1) { double t = l > 0 ? (s - acc) / l : 0; if (t < 0) t = 0; if (t > 1) t = 1; *x = p.x[q - 1] + (p.x[q] - p.x[q - 1]) * t; *y = p.y[q - 1] + (p.y[q] - p.y[q - 1]) * t; if (k) *k = q - 1; return; }
        acc += l;
    }
    *x = p.x[0]; *y = p.y[0]; if (k) *k = 0;
}

/* ------------------------------------------------------------------ distance fields */
double *fk_dist_to(Fk *F, FkPts p, double maxd, double **arc) {
    size_t N = (size_t)F->n * F->n; double *d = fk_field(F, INFINITY), *s = arc ? fk_field(F, 0) : NULL;
    if (arc) *arc = s;
    if (!d || p.n < 1) return d;
    double acc = 0;
    for (int q = 0; q < p.n - 1 || (p.n == 1 && q == 0); q++) {
        double ax = p.x[q], ay = p.y[q], bx = p.n > 1 ? p.x[q + 1] : ax, by = p.n > 1 ? p.y[q + 1] : ay;
        double ex = bx - ax, ey = by - ay, l2 = ex * ex + ey * ey, l = sqrt(l2);
        double x0 = fmin(ax, bx) - maxd, x1 = fmax(ax, bx) + maxd, y0 = fmin(ay, by) - maxd, y1 = fmax(ay, by) + maxd;
        int i0 = (int)floor((x0 + F->R) / F->res), i1 = (int)ceil((x1 + F->R) / F->res), j0 = (int)floor((y0 + F->R) / F->res), j1 = (int)ceil((y1 + F->R) / F->res);
        if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (i1 > F->n - 1) i1 = F->n - 1; if (j1 > F->n - 1) j1 = F->n - 1;
        for (int j = j0; j <= j1; j++) { double y = fk_y(F, j);
            for (int i = i0; i <= i1; i++) {
                double x = fk_x(F, i), t = l2 > 0 ? ((x - ax) * ex + (y - ay) * ey) / l2 : 0;
                if (t < 0) t = 0; if (t > 1) t = 1;
                double dd = hypot(x - ax - t * ex, y - ay - t * ey);
                size_t k = fk_ix(F, i, j);
                if (dd <= maxd && dd < d[k]) { d[k] = dd; if (s) s[k] = acc + t * l; }
            } }
        acc += l;
    }
    (void)N;
    return d;
}

/* exact Euclidean distance transform (Felzenszwalb & Huttenlocher), squared distances in cells */
static void edt1(const double *f, int n, double *d, int *arg, int *v, double *z) {
    int k = 0; v[0] = 0; z[0] = -1e300; z[1] = 1e300;
    for (int q = 1; q < n; q++) {
        double s;
        for (;;) { int p = v[k]; s = ((f[q] + (double)q * q) - (f[p] + (double)p * p)) / (2.0 * q - 2.0 * p); if (s <= z[k] && k > 0) k--; else break; }
        if (s <= z[k]) { v[k] = q; z[k] = -1e300; z[k + 1] = 1e300; continue; }
        k++; v[k] = q; z[k] = s; z[k + 1] = 1e300;
    }
    k = 0;
    for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; d[q] = (double)(q - v[k]) * (q - v[k]) + f[v[k]]; arg[q] = v[k]; }
}
double *fk_edt(Fk *F, const uint8_t *mask, int **idx) {
    int n = F->n; size_t N = (size_t)n * n;
    double *g = fk_field(F, 0), *out = fk_field(F, 0);
    int *colarg = (int *)fk_alloc(F, sizeof(int) * N);
    double *f = (double *)fk_alloc(F, sizeof(double) * n), *d = (double *)fk_alloc(F, sizeof(double) * n), *z = (double *)fk_alloc(F, sizeof(double) * (n + 1));
    int *v = (int *)fk_alloc(F, sizeof(int) * n), *arg = (int *)fk_alloc(F, sizeof(int) * n);
    int *ix = idx ? (int *)fk_alloc(F, sizeof(int) * N) : NULL;
    const double BIG = 1e20;
    for (int i = 0; i < n; i++) {          /* columns */
        for (int j = 0; j < n; j++) f[j] = mask[fk_ix(F, i, j)] ? BIG : 0;
        edt1(f, n, d, arg, v, z);
        for (int j = 0; j < n; j++) { g[fk_ix(F, i, j)] = d[j]; colarg[fk_ix(F, i, j)] = arg[j]; }
    }
    for (int j = 0; j < n; j++) {          /* rows */
        for (int i = 0; i < n; i++) f[i] = g[fk_ix(F, i, j)];
        edt1(f, n, d, arg, v, z);
        for (int i = 0; i < n; i++) {
            size_t q = fk_ix(F, i, j);
            out[q] = mask[q] ? sqrt(d[i] > BIG * 0.5 ? BIG : d[i]) * F->res : 0;
            if (ix) { int ii = arg[i], jj = colarg[fk_ix(F, ii, j)]; ix[q] = mask[q] ? jj * n + ii : (int)q; }
        }
    }
    if (idx) *idx = ix;
    return out;
}

/* ------------------------------------------------------------------ places */
static _Thread_local Fk *rim_last; static _Thread_local double *rim_cache; static _Thread_local size_t rim_n;
void fk_rim_forget(void) { rim_last = NULL; }
void fk_rim_release(Fk *F) { if (rim_last == F) { free(rim_cache); rim_cache = NULL; rim_n = 0; rim_last = NULL; } }
static double *rimd_of(Fk *F) {          /* distance to the edge of the allowed ground; computed once per floor (kept off the scratch) */
#define last rim_last
#define cache rim_cache
#define cache_n rim_n
    if (last == F && cache && cache_n == (size_t)F->n * F->n) return cache;
    size_t mk = fk_scratch_mark(F); double *e = fk_edt(F, F->allow, NULL);
    size_t N = (size_t)F->n * F->n; free(cache); cache = (double *)malloc(sizeof(double) * N); if (!cache) { fk_scratch_reset(F, mk); return NULL; }
    memcpy(cache, e, sizeof(double) * N); cache_n = N; last = F; fk_scratch_reset(F, mk); return cache;
#undef last
#undef cache
#undef cache_n
}
int fk_inside(Fk *F, double x, double y, double margin) {
    double *r = rimd_of(F); int i = (int)floor((x + F->R) / F->res + 0.5), j = (int)floor((y + F->R) / F->res + 0.5);
    if (i < 0 || j < 0 || i >= F->n || j >= F->n || !r) return 0;
    return r[fk_ix(F, i, j)] > margin;
}
static int spot_in(Fk *F, double r, const uint8_t *where, double *cx, double *cy);
int fk_spot(Fk *F, double r, const uint8_t *where, double *cx, double *cy) {
    /* rule: supporting details go round the main feature (F->bias), most of the time; anywhere when there is no room there */
    if (!where && F->bias && fk_random(&F->rng) < 0.7 && spot_in(F, r, F->bias, cx, cy)) return 1;
    return spot_in(F, r, where, cx, cy);
}
static int spot_in(Fk *F, double r, const uint8_t *where, double *cx, double *cy) {
    double needs[4] = { r, r * 0.75, r * 0.55, r * 0.4 }; double *rim = rimd_of(F); size_t N = (size_t)F->n * F->n;
    for (int t = 0; t < 4; t++) {
        size_t mk = fk_scratch_mark(F); uint8_t *m = fk_mask(F); double need = needs[t];
        for (size_t q = 0; q < N; q++) m[q] = F->free[q] && F->allow[q] && rim && rim[q] > need + 0.8 && (!where || where[q]);
        double *room = fk_edt(F, m, NULL); size_t cnt = 0;
        for (size_t q = 0; q < N; q++) cnt += room[q] > need;
        if (cnt) {
            size_t k = (size_t)(fk_random(&F->rng) * cnt);
            for (size_t q = 0; q < N; q++) if (room[q] > need) { if (k-- == 0) { *cx = fk_x(F, (int)(q % F->n)); *cy = fk_y(F, (int)(q / F->n)); break; } }
            fk_scratch_reset(F, mk); return 1;
        }
        fk_scratch_reset(F, mk);
    }
    return 0;
}
int fk_patch(Fk *F, double r, double wobble, double *cx, double *cy, uint8_t **mo) {
    if (!fk_spot(F, r * 0.8, NULL, cx, cy)) return 0;
    uint8_t *m = fk_blob(F, *cx, *cy, r, wobble, 4); double *rim = rimd_of(F); size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) m[q] = m[q] && F->allow[q] && rim && rim[q] > 0.8;
    *mo = m; return 1;
}

/* ------------------------------------------------------------------ noise: value noise on a random grid, bicubic */
static double cr(double p0, double p1, double p2, double p3, double t) { return p1 + 0.5 * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0))); }
double *fk_noise(Fk *F, double scale, double amp, int octaves) {
    double *out = fk_field(F, 0);
    for (int o = 0; o < octaves; o++) {
        int cells = (int)(2 * F->R / (scale / pow(2, o))) + 3; if (cells < 3) cells = 3;
        size_t mk = fk_scratch_mark(F); double *g = (double *)fk_alloc(F, sizeof(double) * (size_t)cells * cells);
        for (int k = 0; k < cells * cells; k++) g[k] = fk_random(&F->rng);
        double a = 2 * amp / pow(2, o);
        for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
            double u = (double)i / (F->n - 1) * (cells - 1), v = (double)j / (F->n - 1) * (cells - 1);
            int iu = (int)floor(u), iv = (int)floor(v); double tu = u - iu, tv = v - iv, row[4];
            for (int b = -1; b <= 2; b++) {
                int y = iv + b; if (y < 0) y = 0; if (y > cells - 1) y = cells - 1;
                double c[4]; for (int a2 = -1; a2 <= 2; a2++) { int x = iu + a2; if (x < 0) x = 0; if (x > cells - 1) x = cells - 1; c[a2 + 1] = g[y * cells + x]; }
                row[b + 1] = cr(c[0], c[1], c[2], c[3], tu);
            }
            out[fk_ix(F, i, j)] += (cr(row[0], row[1], row[2], row[3], tv) - 0.5) * a;
        }
        fk_scratch_reset(F, mk);          /* g was allocated after out: freeing it keeps out */
    }
    return out;
}

/* ------------------------------------------------------------------ nearest two seeds (bucket grid) */
typedef struct { int nb, bw; double x0, cs; int *start, *list; } Buckets;
static Buckets buckets(Fk *F, const double *px, const double *py, int n, double cs) {
    Buckets B; B.cs = cs; B.x0 = -F->R * 1.3 - cs; B.bw = (int)((2 * F->R * 1.3 + 2 * cs) / cs) + 2; B.nb = B.bw * B.bw;
    B.start = (int *)fk_alloc(F, sizeof(int) * (B.nb + 1)); B.list = (int *)fk_alloc(F, sizeof(int) * (n + 1));
    int *cnt = (int *)fk_alloc(F, sizeof(int) * (B.nb + 1));
    for (int k = 0; k < n; k++) { int bi = (int)((px[k] - B.x0) / cs), bj = (int)((py[k] - B.x0) / cs); if (bi < 0) bi = 0; if (bj < 0) bj = 0; if (bi >= B.bw) bi = B.bw - 1; if (bj >= B.bw) bj = B.bw - 1; cnt[bj * B.bw + bi]++; }
    B.start[0] = 0; for (int b = 0; b < B.nb; b++) B.start[b + 1] = B.start[b] + cnt[b];
    memset(cnt, 0, sizeof(int) * B.nb);
    for (int k = 0; k < n; k++) { int bi = (int)((px[k] - B.x0) / cs), bj = (int)((py[k] - B.x0) / cs); if (bi < 0) bi = 0; if (bj < 0) bj = 0; if (bi >= B.bw) bi = B.bw - 1; if (bj >= B.bw) bj = B.bw - 1; int b = bj * B.bw + bi; B.list[B.start[b] + cnt[b]++] = k; }
    return B;
}
static void near2(const Buckets *B, const double *px, const double *py, double x, double y, int *i1, double *d1, double *d2) {
    int bi = (int)((x - B->x0) / B->cs), bj = (int)((y - B->x0) / B->cs); *d1 = *d2 = 1e300; *i1 = 0;
    for (int rad = 1; rad <= 6; rad++) {
        *d1 = *d2 = 1e300;
        for (int dj = -rad; dj <= rad; dj++) for (int di = -rad; di <= rad; di++) {
            int a = bi + di, b = bj + dj; if (a < 0 || b < 0 || a >= B->bw || b >= B->bw) continue;
            int c = b * B->bw + a;
            for (int q = B->start[c]; q < B->start[c + 1]; q++) { int k = B->list[q]; double d = hypot(x - px[k], y - py[k]); if (d < *d1) { *d2 = *d1; *d1 = d; *i1 = k; } else if (d < *d2) *d2 = d; }
        }
        if (*d2 < (rad - 0.5) * B->cs) return;
    }
}

/* ------------------------------------------------------------------ jointed surfaces */
void fk_apply_stones(Fk *F, const uint8_t *mask, const int *label, const double *edge, const double *cell_h, int ncell,
                     const char *name, double joint_w, double joint_d, double chamfer) {
    /* print rule: joints at least 0.45 mm wide, 0.25 mm deep at least, and no deeper than 0.8 x their width */
    if (joint_w < 0.45) joint_w = 0.45; if (joint_d > 0.8 * joint_w) joint_d = 0.8 * joint_w; if (joint_d < 0.25) joint_d = 0.25;
    int id = fk_mat(F, name), jid = fk_mat(F, "joint"); double jw = joint_w / 2; size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) if (mask[q]) {
        int L = label[q]; if (L < 0) L = 0; if (L >= ncell) L %= ncell;
        double top = cell_h[L], ch = chamfer > 0 ? (chamfer - (edge[q] - jw)) / chamfer : 0;
        if (ch < 0) ch = 0; if (ch > 1) ch = 1;
        double z = edge[q] < jw ? -joint_d : top - ch * chamfer * 0.6;
        F->h[q] = z; F->kind[q] = (uint8_t)(edge[q] < jw ? jid : id); F->free[q] = 0;
    }
}
void fk_terrain(Fk *F, const uint8_t *mask, double scale, double amp, const char *name, double base) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; double *z = fk_noise(F, scale, amp, 2); int id = fk_mat(F, name);
    for (size_t q = 0; q < N; q++) if (mask[q]) { F->h[q] = base + z[q]; F->kind[q] = (uint8_t)id; }
    fk_scratch_reset(F, mk);
}
void fk_voronoi(Fk *F, const uint8_t *mask, int n, const char *name, double base, double jitter, double joint_w, double joint_d, double chamfer, double tilt) {
    if (n < 2) n = 2;
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n;
    double *px = (double *)fk_alloc(F, sizeof(double) * n), *py = (double *)fk_alloc(F, sizeof(double) * n);
    for (int k = 0; k < n; k++) { px[k] = fk_uniform(F, -F->R * 1.1, F->R * 1.1); py[k] = fk_uniform(F, -F->R * 1.1, F->R * 1.1); }
    double cs = 2 * F->R * 1.1 / sqrt((double)n); if (cs < 0.5) cs = 0.5;
    {   /* one relaxation step (Lloyd), as the Python does */
        Buckets B = buckets(F, px, py, n, cs); double *sx = (double *)fk_alloc(F, sizeof(double) * n), *sy = (double *)fk_alloc(F, sizeof(double) * n); int *c = (int *)fk_alloc(F, sizeof(int) * n);
        for (int j = 0; j < F->n; j += 2) for (int i = 0; i < F->n; i += 2) { int k; double d1, d2; near2(&B, px, py, fk_x(F, i), fk_y(F, j), &k, &d1, &d2); sx[k] += fk_x(F, i); sy[k] += fk_y(F, j); c[k]++; }
        for (int k = 0; k < n; k++) if (c[k]) { px[k] = sx[k] / c[k]; py[k] = sy[k] / c[k]; }
    }
    Buckets B = buckets(F, px, py, n, cs);
    int *lab = (int *)fk_alloc(F, sizeof(int) * N); double *edge = fk_field(F, 0), *ch = (double *)fk_alloc(F, sizeof(double) * n);
    for (int k = 0; k < n; k++) ch[k] = base + fk_uniform(F, -jitter, jitter);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) { size_t q = fk_ix(F, i, j); if (!mask[q]) continue; int k; double d1, d2; near2(&B, px, py, fk_x(F, i), fk_y(F, j), &k, &d1, &d2); lab[q] = k; edge[q] = (d2 - d1) / 2; }
    fk_apply_stones(F, mask, lab, edge, ch, n, name, joint_w, joint_d, chamfer);
    double *gx = (double *)fk_alloc(F, sizeof(double) * n), *gy = (double *)fk_alloc(F, sizeof(double) * n);
    for (int k = 0; k < n; k++) { gx[k] = fk_uniform(F, -tilt, tilt); gy[k] = fk_uniform(F, -tilt, tilt); }
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) { size_t q = fk_ix(F, i, j); if (mask[q] && edge[q] >= joint_w / 2) { int k = lab[q]; F->h[q] += gx[k] * (fk_x(F, i) - px[k]) + gy[k] * (fk_y(F, j) - py[k]); } }
    fk_scratch_reset(F, mk);
}
static long pmod(long a, long m) { long r = a % m; return r < 0 ? r + m : r; }
void fk_bond(Fk *F, const uint8_t *mask, double angle, double length, double width, const char *name, double base,
             double stagger, double jitter, double joint_w, double joint_d, double chamfer, int random_rows) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; const int NR = 4096, NC = 65521;
    double *offs = (double *)fk_alloc(F, sizeof(double) * NR), *ch = (double *)fk_alloc(F, sizeof(double) * NC);
    for (int r = 0; r < NR; r++) offs[r] = (random_rows ? fk_random(&F->rng) : (r % 2) * stagger) * length;
    for (int k = 0; k < NC; k++) ch[k] = base + fk_uniform(F, -jitter, jitter);
    int *lab = (int *)fk_alloc(F, sizeof(int) * N); double *edge = fk_field(F, 0), ca = cos(angle), sa = sin(angle);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca;
        long row = (long)floor(v / width); double uu = u + offs[pmod(row, NR)]; long col = (long)floor(uu / length);
        double ev = fmin(v - row * width, (row + 1) * width - v), eu = fmin(uu - col * length, (col + 1) * length - uu);
        edge[q] = fmin(eu, ev); lab[q] = (int)pmod(row * 7919 + col * 104729, NC);
    }
    fk_apply_stones(F, mask, lab, edge, ch, NC, name, joint_w, joint_d, chamfer);
    fk_scratch_reset(F, mk);
}
void fk_planks(Fk *F, const uint8_t *mask, double angle, const char *name, double width, double length, double base) {
    fk_bond(F, mask, angle, length, width, name, base, 0.37, 0.0, 0.25, 0.5, 0.05, 1);
    double ca = cos(angle), sa = sin(angle);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca, row = floor(v / width), vv = v - row * width;
        double ph = fmod(row * 2.399, 2 * M_PI); if (ph < 0) ph += 2 * M_PI;
        int g = 0; for (int k = 0; k < 2; k++) { double f = k ? 0.68 : 0.32, gg = width * f + 0.18 * sin(u * 0.55 + ph * (1 + f)) + 0.08 * sin(u * 1.7 + ph); g |= fabs(vv - gg) < 0.22; }
        if (g && F->h[q] > base - 0.1) F->h[q] -= 0.25;          /* grain: 0.44 mm wide, 0.25 deep (printable) */
    }
}
void fk_hexes(Fk *F, const uint8_t *mask, double s, const char *name, double base, double jitter) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; int m = (int)(F->R / s) + 3, cap = (2 * m + 1) * (2 * m + 1), n = 0;
    double *px = (double *)fk_alloc(F, sizeof(double) * cap), *py = (double *)fk_alloc(F, sizeof(double) * cap);
    for (int j = -m; j <= m; j++) for (int i = -m; i <= m; i++) { double x = i * s * 1.5, y = j * s * sqrt(3.0) + (pmod(i, 2)) * s * sqrt(3.0) / 2; if (fabs(x) < F->R + 2 * s && fabs(y) < F->R + 2 * s) { px[n] = x; py[n] = y; n++; } }
    Buckets B = buckets(F, px, py, n, s * 1.5);
    int *lab = (int *)fk_alloc(F, sizeof(int) * N); double *edge = fk_field(F, 0), *ch = (double *)fk_alloc(F, sizeof(double) * (n + 1));
    for (int k = 0; k < n; k++) ch[k] = base + fk_uniform(F, -jitter, jitter);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) { size_t q = fk_ix(F, i, j); if (!mask[q]) continue; int k; double d1, d2; near2(&B, px, py, fk_x(F, i), fk_y(F, j), &k, &d1, &d2); lab[q] = k; edge[q] = (d2 - d1) / 2; }
    fk_apply_stones(F, mask, lab, edge, ch, n, name, 0.35, 0.4, 0.25);
    fk_scratch_reset(F, mk);
}
void fk_plates(Fk *F, const uint8_t *mask, double angle, double w, double l, const char *name, double base, int rivets, int diamond) {
    fk_bond(F, mask, angle, l, w, name, base, 0.0, 0.0, 0.4, 0.4, 0.15, 0);
    double ca = cos(angle), sa = sin(angle);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca;
        if (rivets) {
            int ru = fabs(fmod(fmod(u + 0.9, 2.2) + 2.2, 2.2) - 1.1) < 0.45, rv_ = fabs(fmod(fmod(v + 0.9, 2.2) + 2.2, 2.2) - 1.1) < 0.45;
            double vm = fmod(fmod(v, w) + w, w), um = fmod(fmod(u, l) + l, l), rv = fmin(vm, w - vm), rv2 = fmin(um, l - um);
            if ((rv < 1.05 && rv > 0.55 && ru) || (rv2 < 1.05 && rv2 > 0.55 && rv_)) F->h[q] += 0.25;
        }
        if (diamond) {
            double a = fmod(fmod(u + v, 2.6) + 2.6, 2.6), b = fmod(fmod(u - v, 2.6) + 2.6, 2.6);          /* lozenges 0.9 x 2 mm (printable) */
            if (fabs(a - 1.3) < 1.0 && fabs(b - 1.3) < 0.45 && F->h[q] > base - 0.1) F->h[q] += 0.3;
        }
    }
}
static double rect_edge(double u, double v, double x0, double y0, double x1, double y1) { return fmin(fmin(u - x0, x1 - u), fmin(v - y0, y1 - v)); }
#define STONE_BEGIN(NC) size_t mk_ = fk_scratch_mark(F), N_ = (size_t)F->n * F->n; int *lab = (int *)fk_alloc(F, sizeof(int) * N_); double *edge = fk_field(F, 0), *ch = (double *)fk_alloc(F, sizeof(double) * (NC)); for (int k_ = 0; k_ < (NC); k_++) ch[k_] = base + fk_uniform(F, -0.12, 0.12); double ca = cos(angle), sa = sin(angle); (void)ca; (void)sa;
#define STONE_END(NC, JW, JD, CH) fk_apply_stones(F, mask, lab, edge, ch, NC, name, JW, JD, CH); fk_scratch_reset(F, mk_);
#define FOR_MASK for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) { size_t q = fk_ix(F, i, j); if (!mask[q]) continue; double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca; (void)u; (void)v;
#define END_FOR }
void fk_herring(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base) {
    STONE_BEGIN(65521)
    FOR_MASK
        double uu = u / W + 1000, vv = v / W + 1000; long cx = (long)floor(uu), cy = (long)floor(vv), r = pmod(cx - cy, 4); int hor = r <= 1;
        long m = hor ? (long)floor((cx - cy) / 4.0) : (long)floor((cx - cy + 2) / 4.0), k = hor ? cy + 2 * m : cx - 2 * m;
        double x0 = k + 2 * m, y0 = hor ? k - 2 * m : k + 1 - 2 * m, x1 = x0 + (hor ? 2 : 1), y1 = y0 + (hor ? 1 : 2);
        edge[q] = rect_edge(uu, vv, x0, y0, x1, y1) * W; lab[q] = (int)pmod(k * 7919 + m * 104729 + hor * 31, 65521);
    END_FOR
    STONE_END(65521, 0.35, 0.4, 0.25)
}
void fk_basket(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base, int nsplit) {
    STONE_BEGIN(65521)
    double S = W * nsplit;
    FOR_MASK
        double uu = u + 1000, vv = v + 1000; long bx = (long)floor(uu / S), by = (long)floor(vv / S); double lu = uu - bx * S, lv = vv - by * S;
        int par = pmod(bx + by, 2) == 0; long b = (long)floor((par ? lv : lu) / W);
        double x0 = par ? 0 : b * W, x1 = par ? S : (b + 1) * W, y0 = par ? b * W : 0, y1 = par ? (b + 1) * W : S;
        edge[q] = rect_edge(lu, lv, x0, y0, x1, y1); lab[q] = (int)pmod(bx * 7919 + by * 104729 + b * 31, 65521);
    END_FOR
    STONE_END(65521, 0.35, 0.4, 0.25)
}
void fk_fan(Fk *F, const uint8_t *mask, double angle, double a, const char *name, double base, double sett) {
    STONE_BEGIN(65521)
    double hx = 1.6 * a, hy = 0.55 * a;
    FOR_MASK
        long jr0 = (long)floor(v / hy); double own_d = 1e300, own_t = 0; long own_j = -1000000000L, own_i = 0;
        double cd[5][3]; long cj[5], ci[5][3];
        for (int dj = -1; dj < 4; dj++) {
            long jj = jr0 - dj; double off = pmod(jj, 2) * 0.8 * a; long i0 = (long)floor((u - off) / hx + 0.5);
            cj[dj + 1] = jj;
            for (int di = -1; di <= 1; di++) {
                long ii = i0 + di; double cxp = ii * hx + off, cyp = jj * hy, d = hypot(u - cxp, v - cyp);
                cd[dj + 1][di + 1] = d; ci[dj + 1][di + 1] = ii;
                if (d < a && (jj > own_j || (jj == own_j && d < own_d))) { own_d = d; own_j = jj; own_i = ii; own_t = atan2(v - cyp, u - cxp); }
            }
        }
        double ef = a - own_d;
        for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) {
            double d = cd[r][c];
            if (cj[r] > own_j && d >= a) ef = fmin(ef, d - a);
            if (cj[r] == own_j && ci[r][c] != own_i && d < a) ef = fmin(ef, (d - own_d) / 2);
        }
        double ring = floor(own_d / sett), er = fmin(own_d - ring * sett, (ring + 1) * sett - own_d);
        double arc = own_t * fmax(ring + 0.5, 0.5) * sett, ph = arc / sett + pmod((long)ring, 2) * 0.5;
        double seg = floor(ph), et = (0.5 - fabs(fmod(fmod(ph, 1) + 1, 1) - 0.5)) * sett;
        double e = fmin(fmin(er, et), ef); if (!isfinite(e) || own_d > 1e299) e = 0;
        edge[q] = e; lab[q] = (int)pmod(own_i * 7919 + own_j * 104729 + (long)ring * 31 + (long)seg * 3, 65521);
    END_FOR
    STONE_END(65521, 0.35, 0.4, 0.25)
}
void fk_scales(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    double ca = cos(angle), sa = sin(angle); int id = fk_mat(F, name);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca; long row = (long)floor(v / (s * 0.5));
        double bd = 1e300; long br = -1000000000L;
        for (int dr = 0; dr < 3; dr++) { long r = row - dr; double off = pmod(r, 2) * s * 0.5, c = floor((u - off) / s + 0.5), d = hypot(u - (c * s + off), v - r * s * 0.5); if (d < s * 0.62 && r > br) { bd = d; br = r; } }
        double rim = fmin(bd / (s * 0.62), 1.0);
        F->h[q] = rim > 0.9 ? base - 0.3 : base + 0.22 * sqrt(1 - rim); F->kind[q] = (uint8_t)id;
    }
}
void fk_sunburst(Fk *F, const uint8_t *mask, double cx, double cy, int wedges, const char *name, double base, double ring) {
    double angle = 0; STONE_BEGIN(65521)
    FOR_MASK
        double X = x - cx, Y = y - cy, d = hypot(X, Y), a = fmod(atan2(Y, X) + 2 * M_PI, 2 * M_PI), rr = floor(d / ring);
        double nn = wedges * (1 + floor(rr / 2)), t = a / (2 * M_PI) * nn, sh = pmod((long)rr, 2) * 0.5, seg = floor(t + sh);
        double et = (0.5 - fabs(fmod(t + sh, 1) - 0.5)) * 2 * M_PI * d / nn, er = fmin(d - rr * ring, (rr + 1) * ring - d);
        edge[q] = rr == 0 ? ring - d : fmin(et, er); lab[q] = (int)pmod((long)rr * 997 + (long)seg, 65521);
    END_FOR
    STONE_END(65521, 0.35, 0.4, 0.25)
}
void fk_tris(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    STONE_BEGIN(65521)
    double hh = s * sqrt(3.0) / 2;
    FOR_MASK
        double e[3], fr = 1e300;
        for (int k = 0; k < 3; k++) { double th = k * 2 * M_PI / 3; e[k] = (u * cos(th) + v * sin(th)) / hh; double f = fabs(fmod(fmod(e[k] + 0.5, 1) + 1, 1) - 0.5) * hh; if (f < fr) fr = f; }
        edge[q] = fr; lab[q] = (int)pmod((long)floor(e[0]) * 31 + (long)floor(e[1]) * 997 + (long)floor(e[2]) * 7, 65521);
    END_FOR
    STONE_END(65521, 0.35, 0.4, 0.2)
}
void fk_perforated(Fk *F, const uint8_t *mask, double angle, const char *name, double base) {
    double ca = cos(angle), sa = sin(angle), p = 2.0, hole = 0.8; int id = fk_mat(F, name);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca, r = floor(v / (p * 0.866)), uu = u + pmod((long)r, 2) * p / 2;
        double a = fmod(fmod(uu + p / 2, p) + p, p) - p / 2, b = fmod(fmod(v + p * 0.433, p * 0.866) + p * 0.866, p * 0.866) - p * 0.433;
        F->h[q] = hypot(a, b) < hole / 2 ? base - 0.3 : base; F->kind[q] = (uint8_t)id;
    }
}
void fk_corrugated(Fk *F, const uint8_t *mask, double angle, const char *name, double base) {
    double ca = cos(angle), sa = sin(angle), pitch = 2.4, amp = 0.25, sheet = fk_uniform(F, 18, 25); int id = fk_mat(F, name);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca;
        F->h[q] = base + amp * (0.5 + 0.5 * cos(2 * M_PI * u / pitch)) + 0.15 * pmod((long)floor((v + 300) / sheet), 2); F->kind[q] = (uint8_t)id;
    }
}
void fk_ripples(Fk *F, const uint8_t *mask, double angle, double spacing, double amp, const char *name) {
    double ca = cos(angle), sa = sin(angle); int id = fk_mat(F, name);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa, v = -x * sa + y * ca;
        F->h[q] += amp * sin(2 * M_PI * (u + 0.6 * sin(v * 0.35)) / spacing); F->kind[q] = (uint8_t)id;
    }
}

/* ------------------------------------------------------------------ cuts and laid-in things */
/* rule: a line that stops inside the base tapers out over its last TAPER mm (a line that runs off the base does not);
   returns the width factor at arc length s (never below lo) */
#define TAPER 1.4
static double taper_at(double s, double L, int t0, int t1, double lo) {
    double t = 1;
    if (t0 && s < TAPER) t = fmin(t, s / TAPER);
    if (t1 && L - s < TAPER) t = fmin(t, (L - s) / TAPER);
    if (t < 0) t = 0; t = t * t * (3 - 2 * t);
    return lo + (1 - lo) * t;
}
static void line_ends(Fk *F, FkPts p, int *t0, int *t1) {          /* which ends of a line stop inside the base */
    *t0 = p.n > 1 && fk_inside(F, p.x[0], p.y[0], 0.3); *t1 = p.n > 1 && fk_inside(F, p.x[p.n - 1], p.y[p.n - 1], 0.3);
}
void fk_cut_line(Fk *F, FkPts p, double width, double depth, const char *name, char profile, const uint8_t *mask) {
    /* print rule: a groove is at least 0.5 mm wide and 0.25 mm deep, and no deeper than 0.8 x its width */
    if (width < 0.5) width = 0.5; if (depth > 0.8 * width) depth = 0.8 * width; if (depth < 0.25) depth = 0.25;
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; double w0 = width / 2, *arc, *d = fk_dist_to(F, p, w0 + F->res * 2, &arc); int id = fk_mat(F, name);
    int t0, t1; line_ends(F, p, &t0, &t1); double L = fk_pts_length(p), lo = fmin(1.0, 0.5 / fmax(width, 0.5));
    for (size_t q = 0; q < N; q++) {
        if (!(d[q] < w0) || (mask && !mask[q])) continue;
        double tf = (t0 || t1) ? taper_at(arc[q], L, t0, t1, lo) : 1.0, w = w0 * tf, depth_ = depth * (0.5 + 0.5 * tf);
        if (!(d[q] < w)) continue;
        double depth = depth_; double c;
        if (profile == 'v') { c = (w - d[q]) / (w * 0.6); if (c > 1) c = 1; c *= depth; }          /* print rule: a V with a flat floor (40% of its width), so it stays open */
        else if (profile == 'u') { double t = d[q] / w; c = (1 - t * t * t * t) * depth; }
        else { c = (w - d[q]) / (w * 0.35); if (c > 1) c = 1; c *= depth; }
        if (c < 0) c = 0;
        F->h[q] -= c; if (c > depth * 0.4) F->kind[q] = (uint8_t)id;
    }
    fk_scratch_reset(F, mk);
}
void fk_tube(Fk *F, FkPts p, double dia, const char *name, double sink) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; double r0 = dia / 2, *arc, *d = fk_dist_to(F, p, r0 + F->res, &arc); int id = fk_mat(F, name);
    int t0, t1; line_ends(F, p, &t0, &t1); double L = fk_pts_length(p), lo = fmin(1.0, 0.95 / fmax(dia, 0.95));          /* a root tip: never thinner than 0.95 mm */
    for (size_t q = 0; q < N; q++) if (d[q] < r0) {
        double r = r0 * ((t0 || t1) ? taper_at(arc[q], L, t0, t1, lo) : 1.0); if (!(d[q] < r)) continue;
        double top = sqrt(r * r - d[q] * d[q]) - r * sink; if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
    fk_scratch_reset(F, mk);
}
void fk_pit(Fk *F, double cx, double cy, double r, double depth, const char *name, double lip) {
    if (r < 0.6) r = 0.6;          /* print rule: a pit at least 1.2 mm across, or it closes up */
    if (depth < 0.25) depth = 0.25;
    FkWin w = fk_win(F, cx, cy, r * 2.0); int id = fk_mat(F, name);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) / r;
        if (d < 1) F->h[q] -= depth * (1 - d * d);
        if (lip) { double z = (d - 1.1) * r / 0.45; F->h[q] += lip * exp(-z * z); }          /* the lip about 0.9 mm wide whatever the pit's size */
        if (d < 0.8) F->kind[q] = (uint8_t)id;
    }
}
void fk_pool(Fk *F, const uint8_t *mask, double depth, const char *name, int has_level, double level) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; double *edge = fk_edt(F, mask, NULL), bottom = has_level ? level : -depth; int id = fk_mat(F, name);
    for (size_t q = 0; q < N; q++) if (mask[q]) {
        double t = edge[q] / 0.6; if (t > 1) t = 1;
        double z = fmax(bottom, F->h[q] - t * (F->h[q] - bottom));
        F->h[q] = edge[q] > 0.6 ? bottom : z; if (edge[q] > 0.3) F->kind[q] = (uint8_t)id; F->free[q] = 0;
    }
    fk_scratch_reset(F, mk);
}
void fk_track(Fk *F, FkPts p, double gauge, double rail_w, double rail_h, double sl_w, double sl_len, double sl_h, double pitch, int ballast) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; double *arc, *d = fk_dist_to(F, p, sl_len / 2 + 1.0, &arc), L = sl_len / 2 + 0.9;
    double *gr = ballast ? fk_noise(F, 0.9, 0.18, 1) : NULL; int bid = fk_mat(F, "ballast"), sid = fk_mat(F, "sleeper"), rid = fk_mat(F, "rail");
    for (size_t q = 0; q < N; q++) {
        if (!(d[q] < L)) continue;
        if (ballast) { F->h[q] = fmin(F->h[q], 0) * 0.3 + 0.05 + gr[q]; F->kind[q] = (uint8_t)bid; }
        double s = arc[q], m = fmod(fmod(s + pitch / 2, pitch) + pitch, pitch) - pitch / 2;
        if (fabs(m) < sl_w / 2 && d[q] < sl_len / 2) { if (F->h[q] < sl_h) F->h[q] = sl_h; F->kind[q] = (uint8_t)sid; }
        F->free[q] = 0;
    }
    for (int sg = -1; sg <= 1; sg += 2) {
        FkPts rp = fk_offset(F, p, sg * gauge / 2); double *rd = fk_dist_to(F, rp, rail_w, NULL);
        for (size_t q = 0; q < N; q++) if (rd[q] < rail_w / 2) { double cut = rd[q] - rail_w * 0.3; if (cut < 0) cut = 0; double top = sl_h + rail_h - cut * 0.6; if (top > F->h[q]) F->h[q] = top; F->kind[q] = (uint8_t)rid; }
    }
    fk_scratch_reset(F, mk);
}
void fk_cracks(Fk *F, int n, const uint8_t *mask, double len0, double len1, double width, double depth) {
    for (int k = 0; k < n; k++) {
        size_t mk = fk_scratch_mark(F);
        double ax = fk_uniform(F, -F->R * 0.8, F->R * 0.8), ay = fk_uniform(F, -F->R * 0.8, F->R * 0.8);
        FkPts p = fk_walk(F, ax, ay, fk_uniform(F, len0, len1), 0.4, 0.45, NAN);
        fk_cut_line(F, p, fk_uniform(F, fmax(0.3, width - 0.12), fmin(0.6, width + 0.12)), depth, "crack", 'v', mask);
        fk_scratch_reset(F, mk);
    }
}
void fk_glyph_ring(Fk *F, double cx, double cy, double r, double w, double depth, const char *name, int spokes) {
    FkWin W = fk_win(F, cx, cy, r + w); int id = fk_mat(F, name);
    for (int j = W.j0; j < W.j1; j++) for (int i = W.i0; i < W.i1; i++) {
        size_t q = fk_ix(F, i, j); double dx = fk_x(F, i) - cx, dy = fk_y(F, j) - cy, d = hypot(dx, dy), a = atan2(dy, dx);
        int ring = fabs(d - r) < w / 2 || fabs(d - r * 0.78) < w / 2;
        double fr = fmod(fmod(a * spokes / (2 * M_PI), 1) + 1, 1);
        int sp = fabs(fr - 0.5) > 0.47 && d > r * 0.78 && d < r;
        if (ring || sp) { F->h[q] -= depth; F->kind[q] = (uint8_t)id; }
    }
}
void fk_slots(Fk *F, const uint8_t *mask, double angle, double pitch, double slot_w, double depth, const char *name, double frame) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; double *e = fk_edt(F, mask, NULL), sa = sin(angle), ca = cos(angle); int fid = fk_mat(F, "frame"), id = fk_mat(F, name);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue; F->kind[q] = (uint8_t)fid;
        double v = -fk_x(F, i) * sa + fk_y(F, j) * ca, m = fmod(fmod(v, pitch) + pitch, pitch);
        if (e[q] > frame && fabs(m - pitch / 2) < slot_w / 2) { F->h[q] -= depth; F->kind[q] = (uint8_t)id; }
    }
    (void)N; fk_scratch_reset(F, mk);
}
void fk_pebbles(Fk *F, int n, const uint8_t *mask, double r0, double r1, double h0, double h1, const char *name) {
    size_t N = (size_t)F->n * F->n; int cnt = fk_count(F, mask); if (!cnt) return; int id = fk_mat(F, name);
    for (int k = 0; k < n; k++) {
        int pick = fk_int(F, 0, cnt); size_t q0 = 0; for (size_t q = 0; q < N; q++) if (mask[q] && pick-- == 0) { q0 = q; break; }
        int ci = (int)(q0 % F->n), cj = (int)(q0 / F->n); double cx = fk_x(F, ci), cy = fk_y(F, cj), rr = fk_uniform(F, r0, r1), sx = fk_uniform(F, 0.8, 1.2), hh = fk_uniform(F, h0, h1), base = F->h[q0];
        FkWin w = fk_win(F, cx, cy, rr);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); double d = hypot((fk_x(F, i) - cx) * sx, fk_y(F, j) - cy) / rr; if (d >= 1) continue;
            double t = 1.4 * (1 - d); if (t > 1) t = 1; double top = base + hh * t;
            if (top > F->h[q]) { F->h[q] = top; if (d < 0.8) F->kind[q] = (uint8_t)id; }
        }
    }
}

/* ------------------------------------------------------------------ round-2 helpers */
void fk_poly_cracks(Fk *F, const uint8_t *mask, double cell, double w, double depth, const char *name, double lift) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; int cnt = fk_count(F, mask); if (cnt < 4) { fk_scratch_reset(F, mk); return; }
    int n = (int)(cnt * F->res * F->res / (cell * cell) * 1.3); if (n < 3) n = 3;
    double *px = (double *)fk_alloc(F, sizeof(double) * n), *py = (double *)fk_alloc(F, sizeof(double) * n);
    for (int k = 0; k < n; k++) { int pick = fk_int(F, 0, cnt); for (size_t q = 0; q < N; q++) if (mask[q] && pick-- == 0) { px[k] = fk_x(F, (int)(q % F->n)); py[k] = fk_y(F, (int)(q / F->n)); break; } }
    Buckets B = buckets(F, px, py, n, fmax(cell, 0.5)); int id = fk_mat(F, name);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue; int k; double d1, d2; near2(&B, px, py, fk_x(F, i), fk_y(F, j), &k, &d1, &d2);
        double e = (d2 - d1) / 2, t = e / 1.2; if (t > 1) t = 1;
        F->h[q] += lift * sqrt(t);
        if (e < w / 2) { F->h[q] -= depth; F->kind[q] = (uint8_t)id; }
    }
    fk_scratch_reset(F, mk);
}
void fk_scatter(Fk *F, const uint8_t *mask, int n, double s0, double s1, double h0, double h1, const char *shape, const char *name) {
    size_t N = (size_t)F->n * F->n; int cnt = fk_count(F, mask); if (!cnt) return; int id = fk_mat(F, name);
    for (int k = 0; k < n; k++) {
        int pick = fk_int(F, 0, cnt); size_t q0 = 0; for (size_t q = 0; q < N; q++) if (mask[q] && pick-- == 0) { q0 = q; break; }
        double cx = fk_x(F, (int)(q0 % F->n)), cy = fk_y(F, (int)(q0 / F->n)), r = fk_uniform(F, s0, s1), a = fk_uniform(F, 0, M_PI), ca = cos(a), sa = sin(a);
        int sides = 0; if (!strcmp(shape, "chip")) sides = fk_int(F, 3, 6);
        FkWin w = fk_win(F, cx, cy, r * 1.6); double top = fk_win_median(F, w) + fk_uniform(F, h0, h1);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
            double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca; int in;
            if (!strcmp(shape, "leaf")) { double U = u / (r * 1.4), V = v / (r * 0.6); in = U * U + V * V < 1 - 0.3 * fabs(U); }
            else if (!strcmp(shape, "needle")) in = fabs(u) < r * 1.5 && fabs(v) < 0.48;
            else if (!strcmp(shape, "dot")) in = hypot(u, v) < r / 2;
            else { double aa = atan2(v, u), sec = 2 * M_PI / sides; in = hypot(u, v) * cos(fmod(fmod(aa, sec) + sec, sec) - M_PI / sides) < r / 2; }
            if (in && F->h[q] < top) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
        }
    }
}
void fk_lid(Fk *F, double cx, double cy, double r, const char *name, int square, int cross, int bolts) {
    double a = fk_axis_angle(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, r + 1); double b = fk_win_median(F, w); int id = fk_mat(F, name);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca, d = square ? fmax(fabs(u), fabs(v)) : hypot(u, v);
        if (d >= r + 0.3) continue;
        double z = b; if (fabs(d - r) < 0.24) z -= 0.35;          /* seam 0.48 mm wide */
        if (cross && d < r - 0.6 && (fabs(u) < 0.48 || fabs(v) < 0.48)) z += 0.25;
        for (int k = 0; k < bolts; k++) { double t = 2 * M_PI * k / bolts; if (hypot(u - (r - 0.9) * cos(t), v - (r - 0.9) * sin(t)) < 0.48) z += 0.3; }
        F->h[q] = z; F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r + 0.6);
}
void fk_slot_plate(Fk *F, double cx, double cy, double L, double W, const char *name, double slot, double pitch, double depth) {
    double a = fk_axis_angle(F), ca = cos(a), sa = sin(a), big = fmax(L, W); FkWin w = fk_win(F, cx, cy, big / 2 + 1); double b = fk_win_median(F, w); int id = fk_mat(F, name);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
        if (!(fabs(u) < L / 2 && fabs(v) < W / 2)) continue;
        double z = b; int inner = fabs(u) < L / 2 - 0.9 && fabs(v) < W / 2 - 0.9;
        if (inner && fabs(fmod(fmod(u + pitch / 2, pitch) + pitch, pitch) - pitch / 2) < slot / 2) z -= depth;
        if (!inner && (L / 2 - fabs(u) < 0.68 || W / 2 - fabs(v) < 0.68) && (L / 2 - fabs(u) > 0.18 && W / 2 - fabs(v) > 0.18)) z -= 0.35;   /* frame seam, 0.5 mm wide */
        F->h[q] = z; F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, big / 2 + 0.5);
}
void fk_ring_of_stones(Fk *F, double cx, double cy, double r, int n, double size, const char *name, double dish) {
    char fl[96]; snprintf(fl, sizeof fl, "%s floor", name);
    if (dish) fk_pit(F, cx, cy, r * 0.9, dish, fl, 0);
    for (int k = 0; k < n; k++) {
        double t = 2 * M_PI * k / n + fk_uniform(F, -0.1, 0.1), px = cx + r * cos(t), py = cy + r * sin(t), ct = cos(t), st = sin(t);
        FkWin w = fk_win(F, px, py, size); double top = fk_win_median(F, w) + 0.4; int id = fk_mat(F, name);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - px, Y = fk_y(F, j) - py, u = X * ct + Y * st, v = -X * st + Y * ct;
            if (fabs(u) < size * 0.5 && fabs(v) < size * 0.7 && top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
        }
    }
    fk_take(F, cx, cy, r + size);
}
FkPts fk_rills(Fk *F, double sx, double sy, double length, double w, double depth, int branches, const char *name, double heading) {
    FkPts trunk = fk_walk(F, sx, sy, length, 0.4, 0.35, heading);
    fk_cut_line(F, trunk, w, depth, name, 'u', NULL);
    for (int b = 0; b < branches; b++) {
        int k = fk_int(F, trunk.n / 4, trunk.n);
        FkPts br = fk_walk(F, trunk.x[k], trunk.y[k], length * fk_uniform(F, 0.25, 0.5), 0.4, 0.5, NAN);
        fk_cut_line(F, br, fmax(0.3, w * 0.7), depth * 0.8, name, 'u', NULL);
    }
    return trunk;
}
void fk_trail(Fk *F, double step, double s0, double s1, double depth, const char *name, int pair) {
    FkPts p = fk_curve(F, NAN, 0, 2.0); double L = fk_pts_length(p), s = 0; int k = 0, id = fk_mat(F, name);
    while (s < L) {
        double x, y; int kk; fk_pts_at(p, s, &x, &y, &kk); double tx, ty, nx, ny; fk_pts_tangent(p, kk, &tx, &ty); nx = -ty; ny = tx;
        double off = pair ? (k % 2 ? 0.8 : -0.8) : 0; x += nx * off; y += ny * off;
        if (hypot(x, y) < F->R - 1.5 && fk_inside(F, x, y, 0.8)) {
            FkWin w = fk_win(F, x, y, 1.5); double a = atan2(ty, tx), ca = cos(a), sa = sin(a);
            for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
                size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - x, Y = fk_y(F, j) - y, u = X * ca + Y * sa, v = -X * sa + Y * ca;
                if ((u / s1) * (u / s1) + (v / s0) * (v / s0) < 1) { F->h[q] -= depth; F->kind[q] = (uint8_t)id; }
            }
        }
        s += step; k++;
    }
}
