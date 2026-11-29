/* fk_mesh.c: the floor kit on bbb_kit's mesh (fk_floor_mesh, see fk.h).

   1. Open ground = the flat, upward faces whose middle is not on a "not ground" cell of the host's mask (grain.c's
      GT_SMOOTH: water, the tops of objects). It is drawn into a raster, shrunk by opt->margin, and that is where the
      floor kit may work (F->allow).
   2. The style's floor detail is built on that raster (fk_build): a height change per cell.
   3. Ground faces under detail are split (longest edge first, each split edge shared by both its faces, as grain.c
      does, so the mesh stays closed) until no edge there is longer than opt->split.
   4. Every point inside the open ground moves up or down by the raster (bilinear). Points on a face that is not
      open ground never move; the move fades in over FADE mm from them, so walls, rims and object feet stay put.
   Run it before grain_apply: grain then textures the flat tops that are left. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fk.h"

#define FADE 0.3
#define SLIVER 1e-3          /* mm: bbb_kit trial fix, no new point this close to a face's far corner */
#define MAXROUNDS 40

/* ---------------------------------------------------------------- edge -> midpoint map (as grain.c) */
typedef struct { uint64_t *k; int *m; size_t cap, n; } Emap;
static uint64_t ekey(int a, int b) { return a < b ? ((uint64_t)(uint32_t)a << 32) | (uint32_t)b : ((uint64_t)(uint32_t)b << 32) | (uint32_t)a; }
static size_t eslot(uint64_t k, size_t cap) { k *= 0x9e3779b97f4a7c15ULL; return (size_t)(k ^ (k >> 29)) & (cap - 1); }
static int em_init(Emap *e, size_t want) {
    e->cap = 64; while (e->cap < want * 2) e->cap <<= 1; e->n = 0;
    e->k = (uint64_t *)malloc(sizeof(uint64_t) * e->cap); e->m = (int *)malloc(sizeof(int) * e->cap);
    if (!e->k || !e->m) { free(e->k); free(e->m); return -1; }
    for (size_t i = 0; i < e->cap; i++) e->k[i] = UINT64_MAX;
    return 0;
}
static int *em_find(Emap *e, uint64_t k) { size_t s = eslot(k, e->cap); while (e->k[s] != UINT64_MAX) { if (e->k[s] == k) return &e->m[s]; s = (s + 1) & (e->cap - 1); } return NULL; }
static void em_put(Emap *e, uint64_t k) { size_t s = eslot(k, e->cap); while (e->k[s] != UINT64_MAX) { if (e->k[s] == k) return; s = (s + 1) & (e->cap - 1); } e->k[s] = k; e->m[s] = -1; e->n++; }
static void em_free(Emap *e) { free(e->k); free(e->m); }
static double d2(const double *v, int a, int b) { double x = v[3 * a] - v[3 * b], y = v[3 * a + 1] - v[3 * b + 1], z = v[3 * a + 2] - v[3 * b + 2]; return x * x + y * y + z * z; }

/* ---------------------------------------------------------------- open ground */
typedef struct { const FkMeshOpt *o; } Ctx;
static int is_ground(const Ctx *C, const double *v, const int *t) {
    const double *a = v + 3 * t[0], *b = v + 3 * t[1], *c = v + 3 * t[2];
    double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], wx = c[0] - a[0], wy = c[1] - a[1], wz = c[2] - a[2];
    double nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx, l = sqrt(nx * nx + ny * ny + nz * nz);
    if (!(l > 1e-12 && nz / l > 0.99995)) return 0;
    const FkMeshOpt *o = C->o;
    if (o && o->mask) {
        int i = (int)floor(((a[0] + b[0] + c[0]) / 3 - o->mx0) / o->mstep), j = (int)floor(((a[1] + b[1] + c[1]) / 3 - o->my0) / o->mstep);
        if (i >= 0 && j >= 0 && i < o->mw && j < o->mh && o->mask[(size_t)j * o->mw + i] == (o->smooth_code ? o->smooth_code : 255)) return 0;
    }
    return 1;
}
static int mask_smooth_at(const FkMeshOpt *o, double x, double y) {
    if (!o || !o->mask) return 0;
    int i = (int)floor((x - o->mx0) / o->mstep), j = (int)floor((y - o->my0) / o->mstep);
    return i >= 0 && j >= 0 && i < o->mw && j < o->mh && o->mask[(size_t)j * o->mw + i] == (o->smooth_code ? o->smooth_code : 255);
}

/* ---------------------------------------------------------------- the raster's height at a point */
static double sample(const Fk *F, double x, double y) {
    double u = (x - F->cx + F->R) / F->res, w = (y - F->cy + F->R) / F->res; int i = (int)floor(u), j = (int)floor(w);
    if (i < 0 || j < 0 || i >= F->n - 1 || j >= F->n - 1) return 0;
    double fu = u - i, fw = w - j, *h = F->h; int n = F->n;
    return (h[j * n + i] * (1 - fu) + h[j * n + i + 1] * fu) * (1 - fw) + (h[(j + 1) * n + i] * (1 - fu) + h[(j + 1) * n + i + 1] * fu) * fw;
}

/* ---------------------------------------------------------------- Dijkstra over the edges (distance to the fixed points) */
typedef struct { double d; int v; } Hn;
static void hpush(Hn *h, int *n, double d, int v) { int i = (*n)++; while (i > 0) { int p = (i - 1) / 2; if (h[p].d <= d) break; h[i] = h[p]; i = p; } h[i].d = d; h[i].v = v; }
static Hn hpop(Hn *h, int *n) {
    Hn top = h[0], last = h[--(*n)]; int i = 0;
    for (;;) { int c = 2 * i + 1; if (c >= *n) break; if (c + 1 < *n && h[c + 1].d < h[c].d) c++; if (h[c].d >= last.d) break; h[i] = h[c]; i = c; }
    if (*n > 0) h[i] = last;
    return top;
}

/* TRIAL diagnostics (BBB_FK_DIAG=file): the mesh as floorkit gets it and leaves it: points at exactly the same place under
   two numbers, edges used by one face (open) and by more than two */
static void fk_diag(const char *when, const double *v, int nv, const int *f, int nt) {
    const char *dg = getenv("BBB_FK_DIAG"); Emap ed; long dup = 0, open = 0, over = 0;
    if (!dg || !*dg) return;
    if (em_init(&ed, (size_t)nv + 16) == 0) {
        for (int i = 0; i < nv; i++) { uint64_t h = 1469598103934665603ull; const unsigned char *b = (const unsigned char *)(v + 3 * i); for (int z = 0; z < 24; z++) h = (h ^ b[z]) * 1099511628211ull; if (h == UINT64_MAX) h--; if (em_find(&ed, h)) dup++; else em_put(&ed, h); }
        em_free(&ed);
    }
    if (em_init(&ed, (size_t)nt * 3 + 16) == 0) {
        for (int t = 0; t < nt; t++) for (int k = 0; k < 3; k++) { uint64_t key = ekey(f[3 * t + k], f[3 * t + (k + 1) % 3]); int *c = em_find(&ed, key); if (!c) { em_put(&ed, key); c = em_find(&ed, key); *c = 0; } (*c)++; }
        for (size_t s = 0; s < ed.cap; s++) if (ed.k[s] != UINT64_MAX) { if (ed.m[s] == 1) open++; else if (ed.m[s] > 2) over++; }
        em_free(&ed);
    }
    FILE *lf = fopen(dg, "a"); if (lf) { fprintf(lf, "fk_floor_mesh %s: %d points, %d faces; duplicate points %ld, open edges %ld, edges in >2 faces %ld\n", when, nv, nt, dup, open, over); fclose(lf); }
}
int fk_floor_mesh(double **vp, int *nvp, int **fp, int *ntp, const char *style, uint64_t seed, const FkMeshOpt *o, char *labels, int lablen) {
    double *v = *vp; int nv = *nvp, *f = *fp, nt = *ntp;
    FkMeshOpt def = { 0 }; if (!o) { def.margin = 0.6; o = &def; }
    Ctx C = { o };
    if (labels && lablen > 0) labels[0] = 0;
    fk_diag("in", v, nv, f, nt);
    /* 1. extent of the open ground */
    double x0 = 1e300, x1 = -1e300, y0 = 1e300, y1 = -1e300; int ng = 0;
    for (int t = 0; t < nt; t++) if (is_ground(&C, v, f + 3 * t)) { ng++; for (int k = 0; k < 3; k++) { const double *p = v + 3 * f[3 * t + k]; if (p[0] < x0) x0 = p[0]; if (p[0] > x1) x1 = p[0]; if (p[1] < y0) y0 = p[1]; if (p[1] > y1) y1 = p[1]; } }
    if (!ng) return 0;
    double R = fmax(x1 - x0, y1 - y0) / 2 + 0.2, dia = 2 * R;
    double res = o->res > 0 ? o->res : dia <= 40 ? 0.06 : dia <= 60 ? 0.08 : dia <= 100 ? 0.11 : 0.15;
    double split = o->split > 0 ? o->split : fmax(0.1, res * 1.6);          /* the finest edge, where the surface bends */
    double coarse = fmax(0.35, split * 3), tol = 0.025;                     /* edges up to coarse are kept when the surface is straight along them */
    Fk F; if (!fk_init(&F, R, res, seed)) return -1;
    F.cx = (x0 + x1) / 2; F.cy = (y0 + y1) / 2;
    /* draw the open ground into allow */
    memset(F.allow, 0, (size_t)F.n * F.n);
    for (int t = 0; t < nt; t++) {
        if (!is_ground(&C, v, f + 3 * t)) continue;
        const double *a = v + 3 * f[3 * t], *b = v + 3 * f[3 * t + 1], *c = v + 3 * f[3 * t + 2];
        double ax = a[0] - F.cx, ay = a[1] - F.cy, bx = b[0] - F.cx, by = b[1] - F.cy, cx = c[0] - F.cx, cy = c[1] - F.cy;
        double den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy); if (fabs(den) < 1e-14) continue;
        int i0 = (int)floor((fmin(ax, fmin(bx, cx)) + R) / res), i1 = (int)ceil((fmax(ax, fmax(bx, cx)) + R) / res), j0 = (int)floor((fmin(ay, fmin(by, cy)) + R) / res), j1 = (int)ceil((fmax(ay, fmax(by, cy)) + R) / res);
        if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (i1 > F.n - 1) i1 = F.n - 1; if (j1 > F.n - 1) j1 = F.n - 1;
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
            double x = fk_x(&F, i), y = fk_y(&F, j), l1 = ((by - cy) * (x - cx) + (cx - bx) * (y - cy)) / den, l2 = ((cy - ay) * (x - cx) + (ax - cx) * (y - cy)) / den;
            if (l1 >= -1e-9 && l2 >= -1e-9 && l1 + l2 <= 1 + 1e-9 && !mask_smooth_at(o, x + F.cx, y + F.cy)) F.allow[fk_ix(&F, i, j)] = 1;
        }
    }
    {   /* keep clear of walls, objects and water */
        double *e = fk_edt(&F, F.allow, NULL); size_t N = (size_t)F.n * F.n, mg = 0;
        for (size_t q = 0; q < N; q++) { if (F.allow[q] && e[q] <= (o->margin > 0 ? o->margin : 0.6)) F.allow[q] = 0; mg += F.allow[q]; }
        fk_scratch_reset(&F, 0); fk_rim_forget();
        if (mg * res * res < 20) { fk_free(&F); return 0; }
    }
    /* 2. the floor detail */
    int built = fk_build_ex(&F, style, o->count, o->base_number > 0 ? o->base_number - 1 : -1, o->set_seed, labels, lablen);
    {   double st = o->strength > 0 ? o->strength : 1.0; size_t N = (size_t)F.n * F.n; double *h0 = (double *)malloc(sizeof(double) * N);
        if (h0) memcpy(h0, F.h, sizeof(double) * N);
        for (size_t q = 0; q < N; q++) F.h[q] = F.allow[q] ? F.h[q] * st : 0;
        fk_print_check(&F, 0.2, 0.4, h0, st);          /* rule: nothing too fine for the nozzle goes onto the mesh */
        free(h0); }
    /* active cells (some height change nearby) as a summed-area table, so a face's box can be asked in O(1) */
    int n = F.n; long *sat = (long *)calloc((size_t)(n + 1) * (n + 1), sizeof(long));
    if (!sat) { fk_free(&F); return -1; }
    /* a cell counts where the height changes next to it (an edge, a groove, a slope): flat plateaus need no split */
    for (int j = 0; j < n; j++) { long row = 0; for (int i = 0; i < n; i++) {
        double c = F.h[j * n + i]; int act = 0;
        if (i > 0 && fabs(F.h[j * n + i - 1] - c) > 0.015) act = 1; if (i < n - 1 && fabs(F.h[j * n + i + 1] - c) > 0.015) act = 1;
        if (j > 0 && fabs(F.h[(j - 1) * n + i] - c) > 0.015) act = 1; if (j < n - 1 && fabs(F.h[(j + 1) * n + i] - c) > 0.015) act = 1;
        row += act; sat[(size_t)(j + 1) * (n + 1) + i + 1] = sat[(size_t)j * (n + 1) + i + 1] + row; } }
#define SAT(I, J) sat[(size_t)(J) * (n + 1) + (I)]
    /* 3. split detailed ground faces */
    for (int round = 0; round < MAXROUNDS; round++) {
        Emap e; int marks = 0;
        if (em_init(&e, (size_t)nt + 16) < 0) { free(sat); fk_free(&F); *vp = v; *nvp = nv; *fp = f; *ntp = nt; return -1; }
        for (int t = 0; t < nt; t++) {
            int *q = f + 3 * t, best = -1; double bl = split * split;
            if (!is_ground(&C, v, q)) continue;
            for (int k = 0; k < 3; k++) { double l = d2(v, q[k], q[(k + 1) % 3]); if (l > bl) { bl = l; best = k; } }
            if (best < 0) continue;
            {   /* bbb_kit trial fix: a sliver (a face under SLIVER mm high over its longest edge) is never split from:
                   its new points land next to its third corner and meet at float32 in the STL (maahl 60: not watertight) */
                const double *A = v + 3 * q[0], *B = v + 3 * q[1], *Cc = v + 3 * q[2];
                double ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2], wx = Cc[0] - A[0], wy = Cc[1] - A[1], wz = Cc[2] - A[2];
                double cx_ = uy * wz - uz * wy, cy_ = uz * wx - ux * wz, cz_ = ux * wy - uy * wx;
                if (sqrt(cx_ * cx_ + cy_ * cy_ + cz_ * cz_) / sqrt(bl) < SLIVER) continue;
            }
            {   /* error-driven: an edge shorter than coarse is split only where the surface bends away from a straight
                   line along it (at its quarter points or the face's middle), so flat tops and plain slopes stay coarse */
                double lb = sqrt(bl);
                if (lb <= coarse) {
                    const double *A = v + 3 * q[0], *B = v + 3 * q[1], *Cc = v + 3 * q[2];
                    double hA = sample(&F, A[0], A[1]), hB = sample(&F, B[0], B[1]), hC = sample(&F, Cc[0], Cc[1]), err = 0;
                    const double *P[3] = { A, B, Cc }; double H[3] = { hA, hB, hC };
                    for (int k = 0; k < 3; k++) for (int z = 1; z < 4; z++) {
                        double tt = z / 4.0; const double *p0 = P[k], *p1 = P[(k + 1) % 3];
                        double e = fabs(sample(&F, p0[0] + (p1[0] - p0[0]) * tt, p0[1] + (p1[1] - p0[1]) * tt) - (H[k] + (H[(k + 1) % 3] - H[k]) * tt)); if (e > err) err = e;
                    }
                    { double e = fabs(sample(&F, (A[0] + B[0] + Cc[0]) / 3, (A[1] + B[1] + Cc[1]) / 3) - (hA + hB + hC) / 3); if (e > err) err = e; }
                    if (err < tol) continue;
                }
            }
            double fx0 = 1e300, fx1 = -1e300, fy0 = 1e300, fy1 = -1e300;
            for (int k = 0; k < 3; k++) { const double *p = v + 3 * q[k]; fx0 = fmin(fx0, p[0]); fx1 = fmax(fx1, p[0]); fy0 = fmin(fy0, p[1]); fy1 = fmax(fy1, p[1]); }
            int i0 = (int)floor((fx0 - F.cx + R) / res) - 2, i1 = (int)ceil((fx1 - F.cx + R) / res) + 2, j0 = (int)floor((fy0 - F.cy + R) / res) - 2, j1 = (int)ceil((fy1 - F.cy + R) / res) + 2;
            if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (i1 > n) i1 = n; if (j1 > n) j1 = n;
            if (i1 <= i0 || j1 <= j0 || SAT(i1, j1) - SAT(i0, j1) - SAT(i1, j0) + SAT(i0, j0) == 0) continue;          /* the height does not change under this face */
            if (2 * (e.n + 1) > e.cap) break;
            em_put(&e, ekey(q[best], q[(best + 1) % 3])); marks++;
        }
        if (marks) {          /* bbb_kit trial fix: an edge whose middle would land within SLIVER mm of the far corner of any face on it is
                                 not split (that face is a sliver: the new point and the corner would meet at float32) */
            int kept = 0;
            for (int t = 0; t < nt; t++) for (int k = 0; k < 3; k++) {
                int *q = f + 3 * t, *p = em_find(&e, ekey(q[k], q[(k + 1) % 3])); if (!p || *p == -2) continue;
                const double *a = v + 3 * q[k], *b = v + 3 * q[(k + 1) % 3], *c = v + 3 * q[(k + 2) % 3];
                double mx_ = 0.5 * (a[0] + b[0]) - c[0], my_ = 0.5 * (a[1] + b[1]) - c[1], mz_ = 0.5 * (a[2] + b[2]) - c[2];
                if (mx_ * mx_ + my_ * my_ + mz_ * mz_ < SLIVER * SLIVER) *p = -2;
            }
            for (size_t s = 0; s < e.cap; s++) if (e.k[s] != UINT64_MAX && e.m[s] != -2) kept++;
            marks = kept;
        }
        if (!marks) { em_free(&e); break; }
        double *nvv = (double *)realloc(v, sizeof(double) * 3 * (size_t)(nv + e.n));
        if (!nvv) { em_free(&e); free(sat); fk_free(&F); *vp = v; *nvp = nv; *fp = f; *ntp = nt; return -1; }
        v = nvv;
        for (size_t s = 0; s < e.cap; s++) if (e.k[s] != UINT64_MAX && e.m[s] != -2) {          /* -2: not split (the sliver fix above) */
            int a = (int)(e.k[s] >> 32), b = (int)(uint32_t)e.k[s];
            for (int c = 0; c < 3; c++) v[3 * nv + c] = 0.5 * (v[3 * a + c] + v[3 * b + c]);
            e.m[s] = nv++;
        }
        int *nf = (int *)malloc(sizeof(int) * 3 * (size_t)nt * 4), n2 = 0;
        if (!nf) { em_free(&e); free(sat); fk_free(&F); *vp = v; *nvp = nv; *fp = f; *ntp = nt; return -1; }
        for (int t = 0; t < nt; t++) {
            int *q = f + 3 * t, m[3], cnt = 0;
            for (int k = 0; k < 3; k++) { int *p = em_find(&e, ekey(q[k], q[(k + 1) % 3])); m[k] = p && *p >= 0 ? *p : -1; cnt += m[k] >= 0; }
#define TRI(A, B, Cc) do { nf[3 * n2] = (A); nf[3 * n2 + 1] = (B); nf[3 * n2 + 2] = (Cc); n2++; } while (0)
            if (cnt == 0) TRI(q[0], q[1], q[2]);
            else if (cnt == 1) { int k = m[0] >= 0 ? 0 : m[1] >= 0 ? 1 : 2, a = q[k], b = q[(k + 1) % 3], c = q[(k + 2) % 3]; TRI(a, m[k], c); TRI(m[k], b, c); }
            else if (cnt == 2) {
                int k = m[0] < 0 ? 0 : m[1] < 0 ? 1 : 2, a = q[k], b = q[(k + 1) % 3], c = q[(k + 2) % 3], m1 = m[(k + 1) % 3], m2 = m[(k + 2) % 3];
                TRI(m1, c, m2);
                if (d2(v, a, m1) <= d2(v, b, m2)) { TRI(a, b, m1); TRI(a, m1, m2); } else { TRI(a, b, m2); TRI(b, m1, m2); }
            } else { TRI(q[0], m[0], m[2]); TRI(m[0], q[1], m[1]); TRI(m[2], m[1], q[2]); TRI(m[0], m[1], m[2]); }
#undef TRI
        }
        free(f); f = nf; nt = n2; em_free(&e);
    }
    free(sat);
#undef SAT
    /* 4. move the points of the open ground */
    {
        unsigned char *gr = (unsigned char *)calloc((size_t)nv, 1), *fix = (unsigned char *)calloc((size_t)nv, 1);
        double *dist = (double *)malloc(sizeof(double) * (size_t)nv);
        int *deg = (int *)calloc((size_t)nv + 1, sizeof(int)), *adj = NULL, hn = 0; Hn *heap = NULL;
        if (!gr || !fix || !dist || !deg) { free(gr); free(fix); free(dist); free(deg); fk_free(&F); *vp = v; *nvp = nv; *fp = f; *ntp = nt; return -1; }
        for (int t = 0; t < nt; t++) { int g = is_ground(&C, v, f + 3 * t); for (int k = 0; k < 3; k++) { if (g) gr[f[3 * t + k]] = 1; else fix[f[3 * t + k]] = 1; } }
        for (int t = 0; t < 3 * nt; t++) deg[f[t] + 1] += 2;
        for (int i = 0; i < nv; i++) deg[i + 1] += deg[i];
        adj = (int *)malloc(sizeof(int) * (size_t)(deg[nv] ? deg[nv] : 1)); heap = (Hn *)malloc(sizeof(Hn) * (size_t)(deg[nv] + nv + 1));
        int *fill = (int *)malloc(sizeof(int) * (size_t)(nv ? nv : 1));
        if (!adj || !heap || !fill) { free(gr); free(fix); free(dist); free(deg); free(adj); free(heap); free(fill); fk_free(&F); *vp = v; *nvp = nv; *fp = f; *ntp = nt; return -1; }
        memcpy(fill, deg, sizeof(int) * (size_t)nv);
        for (int t = 0; t < nt; t++) for (int k = 0; k < 3; k++) { int a = f[3 * t + k], b = f[3 * t + (k + 1) % 3]; adj[fill[a]++] = b; adj[fill[b]++] = a; }
        free(fill);
        for (int i = 0; i < nv; i++) { dist[i] = 1e300; if (gr[i] && fix[i]) { dist[i] = 0; hpush(heap, &hn, 0, i); } }
        while (hn) {
            Hn h = hpop(heap, &hn);
            if (h.d > dist[h.v] || h.d >= FADE) continue;
            for (int j = deg[h.v]; j < deg[h.v + 1]; j++) { int w = adj[j]; if (!gr[w] || fix[w]) continue; double nd = h.d + sqrt(d2(v, h.v, w)); if (nd < dist[w]) { dist[w] = nd; hpush(heap, &hn, nd, w); } }
        }
        for (int i = 0; i < nv; i++) {
            if (!gr[i] || fix[i]) continue;
            double s = dist[i] >= FADE ? 1.0 : dist[i] / FADE; s = s * s * (3 - 2 * s);
            v[3 * i + 2] += s * sample(&F, v[3 * i], v[3 * i + 1]);
        }
        free(gr); free(fix); free(dist); free(deg); free(adj); free(heap);
    }
    fk_free(&F);
    fk_diag("out", v, nv, f, nt);
    *vp = v; *nvp = nv; *fp = f; *ntp = nt;
    return built;
}
