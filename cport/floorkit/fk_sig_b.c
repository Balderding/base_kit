/* fk_sig_b.c: details ported from signatures.py lines 585-1050 (Brimstone books + sci-fi / grimdark). */
#include <stdlib.h>
#include <string.h>
#include "fk.h"

static double pm(double a, double b) { return fmod(fmod(a, b) + b, b); }
static double clampd(double x, double lo, double hi) { return x < lo ? lo : (x > hi ? hi : x); }
static double sgn(double x) { return x > 0 ? 1.0 : (x < 0 ? -1.0 : 0.0); }
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

/* a spot, or (0,0) when there is none (the Python's "if spot is not None else zeros") */
static void spot_or_zero(Fk *F, double r, double *cx, double *cy) {
    if (!fk_spot(F, r, NULL, cx, cy)) { *cx = 0; *cy = 0; }
}

#define WLOOP(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)
#define CELL (fk_ix(F, i, j))

/* ------------------------------------------------------------------ swamp */
static const char *sig_sunken_blocks(Fk *F) {
    int n = fk_int(F, 1, 3);
    for (int it = 0; it < n; it++) {
        double cx, cy;
        if (!fk_spot(F, 3.2, NULL, &cx, &cy)) break;
        double a = fk_uniform(F, 0, M_PI), ca = cos(a), sa = sin(a);
        FkWin w = fk_win(F, cx, cy, 4.5);
        double L = fk_uniform(F, 4.5, 6.5), W = fk_uniform(F, 2.6, 3.4);
        double base = fk_win_median(F, w), tilt = fk_uniform(F, 0.12, 0.25);
        int id = fk_mat(F, "temple block");
        WLOOP(w) {
            double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
            if (!(fabs(u) < L / 2 && fabs(v) < W / 2)) continue;
            size_t q = CELL; double top = base + 0.6 + tilt * v;
            if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
            if (fabs(u) < L / 2 - 0.6 && fabs(fabs(v) - W / 4) < 0.15) F->h[q] -= 0.3;
            if (fabs(v) < W / 4 - 0.3 && fabs(pm(u + fabs(v) * 1.2, 1.6) - 0.8) < 0.14) F->h[q] -= 0.3;
        }
        fk_take(F, cx, cy, L / 2 + 0.4);
    }
    return "sunken temple blocks";
}

static const char *sig_root_bundle(Fk *F) {
    double sx = fk_uniform(F, -0.6, 0.6) * F->R, sy = fk_uniform(F, -0.6, 0.6) * F->R;
    FkPts pts = fk_walk(F, sx, sy, fk_uniform(F, 14, 22), 0.4, 0.18, NAN);
    int nb = fk_int(F, 2, 4);
    for (int k = 0; k < nb; k++) {
        size_t mk = fk_scratch_mark(F);
        FkPts o = fk_pts(F, pts.n);
        for (int s = 0; s < pts.n; s++) {
            double nx, ny, off = 0.75 * sin(s * 0.35 + k * 2.1);
            fk_pts_normal(pts, s, &nx, &ny);
            o.x[s] = pts.x[s] + nx * off; o.y[s] = pts.y[s] + ny * off;
        }
        fk_tube(F, o, fk_uniform(F, 1.0, 1.4), "root", 0.35);
        fk_scratch_reset(F, mk);
        (void)mk;
    }
    return "root bundle";
}

/* ------------------------------------------------------------------ targa */
static const char *sig_ice_crystals(Fk *F) {
    int n = fk_int(F, 2, 4);
    for (int it = 0; it < n; it++) {
        double cx, cy;
        if (!fk_spot(F, 2.2, NULL, &cx, &cy)) break;
        int m = fk_int(F, 4, 7), id = fk_mat(F, "ice crystal");
        for (int k = 0; k < m; k++) {
            double px = cx + fk_normal(F, 0, 0.8), py = cy + fk_normal(F, 0, 0.8);
            FkWin w = fk_win(F, px, py, 1.2);
            double r = fk_uniform(F, 0.6, 1.0), h = fk_uniform(F, 0.6, 1.3), med = fk_win_median(F, w);
            WLOOP(w) {
                double dx = fk_x(F, i) - px, dy = fk_y(F, j) - py, a = atan2(dy, dx);
                double hexd = hypot(dx, dy) * cos(pm(a, M_PI / 3) - M_PI / 6);
                if (!(hexd < r)) continue;
                double top = med + h * clampd(1 - hexd / r, 0, 1) * 1.6; size_t q = CELL;
                if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
            }
        }
        fk_take(F, cx, cy, 2.4);
    }
    return "ice crystal clusters";
}

static const char *sig_glaze(Fk *F) {
    double cx, cy; size_t N = (size_t)F->n * F->n;
    spot_or_zero(F, 3, &cx, &cy);
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 4, 7), 0.35, 4);
    uint8_t *dsc = fk_disc(F); fk_and(F, m, dsc);
    int cnt = fk_count(F, m);
    if (cnt == 0) return NULL;
    double *d = fk_edt(F, m, NULL);
    double *buf = (double *)fk_alloc(F, sizeof(double) * (size_t)cnt); int c = 0;
    for (size_t q = 0; q < N; q++) if (m[q]) buf[c++] = F->h[q];
    qsort(buf, (size_t)c, sizeof(double), cmpd);
    double pos = 0.9 * (c - 1), lo = buf[(int)floor(pos)], hi = buf[(int)ceil(pos)];
    double p90 = lo + (hi - lo) * (pos - floor(pos));
    int id = fk_mat(F, "glaze ice");
    for (size_t q = 0; q < N; q++) if (m[q]) {
        double top = fmax(F->h[q], p90 + 0.15), edge = clampd(d[q] / 0.8, 0, 1);
        F->h[q] += (top - F->h[q]) * edge; F->kind[q] = (uint8_t)id;
    }
    fk_claim(F, m);
    return "ice glaze over the floor";
}

static const char *sig_vent_grate(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 2.0, 2.8); FkWin w = fk_win(F, cx, cy, r + 0.6);
    double base = fk_win_median(F, w); int id = fk_mat(F, "vent");
    WLOOP(w) {
        double dx = fk_x(F, i) - cx, dy = fk_y(F, j) - cy, d = hypot(dx, dy), a = atan2(dy, dx); size_t q = CELL;
        if (d < r + 0.5) { F->h[q] = base + 0.15; F->kind[q] = (uint8_t)id; }
        if (d < r - 0.4 && d > 0.8 && fabs(pm(a * 12 / (2 * M_PI), 1) - 0.5) < 0.17) F->h[q] -= 0.9;
        if (fabs(d - r) < 0.2) F->h[q] -= 0.35;
    }
    fk_take(F, cx, cy, r + 0.8);
    return "geothermal vent";
}

/* ------------------------------------------------------------------ beast */
static const char *sig_mucus_strands(Fk *F) {
    double cx, cy; spot_or_zero(F, 4, &cx, &cy);
    int n = fk_int(F, 5, 9);
    for (int it = 0; it < n; it++) {
        size_t mk = fk_scratch_mark(F);
        double a = fk_uniform(F, 0, 2 * M_PI), b = a + fk_uniform(F, 1.5, 3.5);
        double r0 = fk_uniform(F, 2, 5), p0x = cx + r0 * cos(a), p0y = cy + r0 * sin(a);
        double r1 = fk_uniform(F, 2, 5), p1x = cx + r1 * cos(b), p1y = cy + r1 * sin(b);
        double mx = (p0x + p1x) / 2 + fk_normal(F, 0, 0.8), my = (p0y + p1y) / 2 + fk_normal(F, 0, 0.8);
        FkPts p = fk_pts(F, 16);
        for (int k = 0; k < 8; k++) {
            double t = 0.5 * k / 7.0;
            if (t < 0.5) { p.x[k] = p0x + (mx - p0x) * t; p.y[k] = p0y + (my - p0y) * t; }
            else { p.x[k] = mx; p.y[k] = my; }
            double t2 = k / 7.0; p.x[8 + k] = mx + (p1x - mx) * t2; p.y[8 + k] = my + (p1y - my) * t2;
        }
        fk_tube(F, p, 0.95, "mucus", 0.6);
        fk_scratch_reset(F, mk);
    }
    return "mucus strands";
}

static const char *sig_acid_spatter(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    int n = fk_int(F, 6, 11);
    for (int k = 0; k < n; k++) {
        double px = cx + fk_normal(F, 0, 1.2), py = cy + fk_normal(F, 0, 1.2);
        double r = fk_uniform(F, 0.45, 0.9), dp = fk_uniform(F, 0.25, 0.4);
        fk_pit(F, px, py, r, dp, "acid burn", 0.12);
    }
    fk_take(F, cx, cy, 3);
    return "acid spatter";
}

/* ------------------------------------------------------------------ fortress */
static const char *sig_ritual_slab(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 3.5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 2.6, 3.4); FkWin w = fk_win(F, cx, cy, r + 0.5);
    double med = fk_win_median(F, w); int id = fk_mat(F, "ritual slab");
    WLOOP(w) {
        double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy); size_t q = CELL;
        if (d < r) { F->h[q] = med + 0.3; F->kind[q] = (uint8_t)id; }
        if (fabs(d - r) < 0.18) F->h[q] -= 0.35;
    }
    fk_take(F, cx, cy, r + 0.6);
    double sx = cx + fk_uniform(F, -0.5, 0.5), sy = cy + fk_uniform(F, -0.5, 0.5);
    FkPts pts = fk_walk(F, sx, sy, r * 1.8, 0.4, 0.6, NAN);
    uint8_t *m = fk_mask(F);
    FkWin w2 = fk_win(F, cx, cy, r + 0.5);
    WLOOP(w2) if (hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) < r) m[CELL] = 1;
    fk_cut_line(F, pts, 0.35, 0.4, "crack", 'v', m);
    return "ritual slab";
}

static const char *sig_broken_boards(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI), ca = cos(a), sa = sin(a);
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 3.5, 4.5), 0.2, 4);
    uint8_t *dsc = fk_disc(F); fk_and(F, m, dsc);
    fk_planks(F, m, a, "floorboard", 2.2, 60, fk_median(F, m) + 0.3);
    double off = fk_uniform(F, -1, 1);
    FkWin w = fk_win(F, cx, cy, 7.0);
    WLOOP(w) {
        size_t q = CELL; if (!m[q]) continue;
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
        if (fabs(v) < 1.0 && u > off) F->h[q] -= 0.4 + 0.15 * clampd(u, 0, 3);
    }
    fk_claim(F, m);
    return "broken boards";
}

/* ------------------------------------------------------------------ corridor */
static const char *sig_deck_hatch(Fk *F) {
    double s = fk_uniform(F, 8.5, 10.7) / 2, cx, cy;
    if (!fk_spot(F, s * 1.2, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI / 2), ca = cos(a), sa = sin(a);
    FkWin w = fk_win(F, cx, cy, s * 1.5); double b = fk_win_median(F, w); int id = fk_mat(F, "hatch");
    WLOOP(w) {
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
        double sq = fmax(fabs(u), fabs(v)); size_t q = CELL;
        if (sq < s + 0.4) { F->h[q] = b; F->kind[q] = (uint8_t)id; }
        if (fabs(sq - s) < 0.18) F->h[q] -= 0.4;
        if (fabs(u) < 1.6 && fabs(v - s * 0.55) < 0.5) F->h[q] -= 0.4;
        for (int su = -1; su <= 1; su += 2) for (int sv = -1; sv <= 1; sv += 2)
            if (hypot(u - su * (s - 1.1), v - sv * (s - 1.1)) < 0.5) F->h[q] += 0.25;
    }
    fk_take(F, cx, cy, s * 1.45);
    return "deck hatch";
}

static const char *sig_tread_plate(Fk *F) {
    double cx, cy; size_t N = (size_t)F->n * F->n;
    spot_or_zero(F, 4.5, &cx, &cy);
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 5, 8), 0.1, 4);
    uint8_t *dsc = fk_disc(F); fk_and(F, m, dsc);
    for (size_t q = 0; q < N; q++) m[q] = m[q] && F->free[q];
    double a = fk_uniform(F, 0, M_PI / 2), ca = cos(a), sa = sin(a), p = 3.0;
    int any = fk_count(F, m) > 0; double b = any ? fk_median(F, m) : 0;
    double *edge = fk_edt(F, m, NULL);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = CELL; if (!m[q]) continue;
        double X = fk_x(F, i), Y = fk_y(F, j), u = X * ca + Y * sa, v = -X * sa + Y * ca;
        double iu = floor(u / p), iv = floor(v / p), lu = u - (iu + 0.5) * p, lv = v - (iv + 0.5) * p;
        int alt = pm(iu + iv, 2) == 0, lug;
        if (alt) lug = fabs(lu) < 0.9 && fabs(lv) < 0.48; else lug = fabs(lv) < 0.9 && fabs(lu) < 0.48;
        F->h[q] = b;
        if (edge[q] < 0.2) F->h[q] = b - 0.35;
        if (lug && edge[q] > 0.6) F->h[q] = b + 0.25;
    }
    fk_paint(F, m, "tread plate"); fk_claim(F, m);
    return "tread plate";
}

static const char *sig_hazard_band(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    FkPts pts = fk_curve(F, NAN, 0.0, 0.0);
    double *s, *d = fk_dist_to(F, pts, 2.6, &s);
    uint8_t *band = fk_mask(F);
    for (size_t q = 0; q < N; q++) band[q] = d[q] < 2.25 && F->allow[q];
    double b = fk_median(F, band);
    for (size_t q = 0; q < N; q++) {
        if (band[q]) {
            F->h[q] = b;
            if (pm(s[q] + d[q], 3.6) < 1.8) F->h[q] = b + 0.25;
        }
        if (fabs(d[q] - 2.25) < 0.17) F->h[q] -= 0.35;
    }
    fk_paint(F, band, "hazard stripes"); fk_claim(F, band);
    return "hazard band";
}

/* ------------------------------------------------------------------ infestation */
static const char *sig_resin_ribs(Fk *F) {
    double a = fk_uniform(F, 0, M_PI), cx, cy; spot_or_zero(F, 5, &cx, &cy);
    double L = fk_uniform(F, 9, 14); int n = fk_int(F, 4, 7); double pitch = fk_uniform(F, 2.6, 3.4);
    double dx = cos(a), dy = sin(a), nx = -sin(a), ny = cos(a);
    FkPts sp = fk_pts(F, 30);
    for (int k = 0; k < 30; k++) { double t = -L / 2 + L * k / 29.0; sp.x[k] = cx + t * dx; sp.y[k] = cy + t * dy; }
    fk_tube(F, sp, 1.6, "resin rib", 0.55);
    for (int k = 0; k < n; k++) {
        size_t mk = fk_scratch_mark(F);
        double o = (k - (n - 1) / 2.0) * pitch, qx = cx + o * dx, qy = cy + o * dy, half = fk_uniform(F, 3, 5), sg = sgn(o + 1e-3);
        FkPts arc = fk_pts(F, 20);
        for (int m = 0; m < 20; m++) {
            double t = -half + 2 * half * m / 19.0, sh = fabs(t) * 0.35 * sg;
            arc.x[m] = qx + t * nx + sh * dx; arc.y[m] = qy + t * ny + sh * dy;
        }
        fk_tube(F, arc, 1.3, "resin rib", 0.6);
        fk_scratch_reset(F, mk);
    }
    fk_take(F, cx, cy, L / 2);
    return "resin ribs";
}

static const char *sig_egg_hollow(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 3.5, 5); FkWin w = fk_win(F, cx, cy, r + 2);
    double b = fk_win_median(F, w); int k = fk_int(F, 5, 8); double ph = fk_uniform(F, 0, 6.3); int id = fk_mat(F, "egg hollow");
    WLOOP(w) {
        double dx = fk_x(F, i) - cx, dy = fk_y(F, j) - cy, d = hypot(dx, dy), a = atan2(dy, dx); size_t q = CELL;
        if (d < r) { double t = d / r; F->h[q] = b - 0.7 * (1 - t * t); }
        if (d > r && d < r + 1.4 + 0.5 * cos(k * a + ph)) F->h[q] = fmax(F->h[q], b + 0.35 * clampd(1 - (d - r) / 1.9, 0.2, 1));
        if (d < r + 1.9) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r + 2);
    return "egg chamber hollow";
}

/* ------------------------------------------------------------------ ferrum */
static const char *sig_slag_crust(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    FkPts pts = fk_curve(F, NAN, 0.0, 2.5);
    double w = fk_uniform(F, 2.5, 3.8);
    double *d = fk_dist_to(F, pts, 4.6, NULL);
    uint8_t *bed = fk_mask(F);
    for (size_t q = 0; q < N; q++) bed[q] = d[q] < w && F->allow[q];
    for (size_t q = 0; q < N; q++) {
        if (bed[q]) F->h[q] = -0.7;
        else if (d[q] >= w && d[q] < w + 0.6) F->h[q] += 0.35;
    }
    double sx[60], sy[60], so[60];
    for (int k = 0; k < 60; k++) { sx[k] = fk_uniform(F, -F->R, F->R); sy[k] = fk_uniform(F, -F->R, F->R); }
    for (int k = 0; k < 60; k++) so[k] = fk_uniform(F, -0.08, 0.08);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = CELL; if (!bed[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), d1 = INFINITY, d2 = INFINITY; int k1 = 0;
        for (int k = 0; k < 60; k++) {
            double dd = hypot(x - sx[k], y - sy[k]);
            if (dd < d1) { d2 = d1; d1 = dd; k1 = k; } else if (dd < d2) d2 = dd;
        }
        if (d2 - d1 > 0.4) F->h[q] = -0.25 + so[k1];
    }
    fk_paint(F, bed, "slag");
    uint8_t *cl = fk_mask(F);
    for (size_t q = 0; q < N; q++) cl[q] = d[q] < w + 0.6;
    fk_claim(F, cl);
    return "slag runner";
}

static const char *sig_ferrum_plates(Fk *F) {
    double cx, cy; spot_or_zero(F, 5, &cx, &cy);
    double a = fk_uniform(F, 0, M_PI / 2), s = fk_uniform(F, 5, 8), ca = cos(a), sa = sin(a);
    FkWin w = fk_win(F, cx, cy, s * 1.5); double b = fk_win_median(F, w); int id = fk_mat(F, "floor plate");
    WLOOP(w) {
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
        double sq = fmax(fabs(u), fabs(v)), along = fabs(u) > fabs(v) ? v : u; size_t q = CELL;
        int m = sq < s;
        if (m) { F->h[q] = b + 0.2; F->kind[q] = (uint8_t)id; }
        if (fabs(sq - s) < 0.18) F->h[q] -= 0.4;
        if (m && fabs(sq - (s - 0.9)) < 0.45 && fabs(pm(along + 1.1, 2.2) - 1.1) < 0.45) F->h[q] = b + 0.45;
    }
    fk_take(F, cx, cy, s + 0.4);
    return "riveted plate";
}

/* ------------------------------------------------------------------ ashveil */
static const char *sig_pipe_ridge(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    FkPts pts = fk_curve(F, NAN, 0.0, 1.5);
    double w = fk_uniform(F, 4, 5.5), *s, *d = fk_dist_to(F, pts, 6.0, &s);
    double mid = fk_uniform(F, 0.3, 0.7) * fk_pts_length(pts);
    uint8_t *op = fk_mask(F), *cl = fk_mask(F);
    for (size_t q = 0; q < N; q++) {
        if (d[q] < w) { double t = d[q] / w; F->h[q] += 0.45 * clampd(1 - t * t, 0, 1); }
        if (d[q] < 2.2 && fabs(s[q] - mid) < 3.5) {
            op[q] = 1;
            double pipe = sqrt(fmax(1.8 * 1.8 - d[q] * d[q], 0)) - 0.6;
            F->h[q] = fmax(F->h[q] - 0.6, pipe);
            if (fabs(fabs(s[q] - mid) - 1.5) < 0.45 && d[q] < 2.0) F->h[q] = pipe + 0.3;
        }
        cl[q] = d[q] < w * 0.6;
    }
    fk_paint(F, op, "pipe"); fk_claim(F, cl);
    return "buried pipeline";
}

static const char *sig_road_remnant(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    FkPts pts = fk_curve(F, NAN, 0.0, 1.0);
    double w = fk_uniform(F, 6, 9), *s, *d = fk_dist_to(F, pts, w + 1.2, &s);
    double *nz = fk_noise(F, 3.0, 1.0, 2), thr = fk_uniform(F, -0.1, 0.3);
    uint8_t *show = fk_mask(F), *kerb = fk_mask(F);
    for (size_t q = 0; q < N; q++) {
        int cover = nz[q] > thr;
        show[q] = d[q] < w && F->allow[q] && cover;
        kerb[q] = fabs(d[q] - w) < 0.9 && cover;
        if (show[q]) {
            F->h[q] = 0.05;
            if (d[q] < 0.9 && pm(s[q], 6.0) < 3.4) F->h[q] = 0.3;
        }
        if (kerb[q]) F->h[q] = 0.55;
    }
    fk_paint(F, show, "asphalt"); fk_paint(F, kerb, "kerb");
    fk_cracks(F, fk_int(F, 1, 3), show, 5, 10, 0.35, 0.45);
    fk_claim(F, show);
    return "buried road";
}

static const char *sig_manhole(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 5.5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 4.5, 5.35); FkWin w = fk_win(F, cx, cy, r + 0.8);
    double ang = fk_uniform(F, 0, M_PI), ca = cos(ang), sa = sin(ang);
    double b = fk_win_median(F, w); int id = fk_mat(F, "manhole");
    WLOOP(w) {
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), u = X * ca + Y * sa, v = -X * sa + Y * ca; size_t q = CELL;
        if (d < r + 0.5) { F->h[q] = b; F->kind[q] = (uint8_t)id; }
        if (fabs(d - r) < 0.2) F->h[q] -= 0.45;
        if (fabs(d - r * 0.62) < 0.15) F->h[q] -= 0.3;
        if (d < r * 0.55 && fabs(pm(u + 0.75, 1.5) - 0.75) < 0.45) F->h[q] += 0.25;
        if (d > r * 0.7 && d < r - 0.4 && fabs(pm(atan2(v, u) * 16 / M_PI, 2) - 1) < 0.35) F->h[q] += 0.25;
    }
    fk_take(F, cx, cy, r + 0.8);
    return "manhole cover";
}

/* ------------------------------------------------------------------ blight */
static const char *sig_rune_circle(Fk *F) {
    double cx, cy; spot_or_zero(F, 7.5, &cx, &cy);
    double r = fmin(fk_uniform(F, 7, 10), F->R - 2); FkWin w = fk_win(F, cx, cy, r + 1);
    double aoff = fk_uniform(F, 0, 6.3), wd = 0.18, b = fk_win_median(F, w);
    int n = fk_int(F, 0, 2) ? 7 : 5; double ri = r * 0.8;
    double px[8], py[8];
    for (int k = 0; k <= n; k++) { px[k] = cos(2 * M_PI * k * 2 / n) * ri; py[k] = sin(2 * M_PI * k * 2 / n) * ri; }
    int id = fk_mat(F, "rune");
    WLOOP(w) {
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), a = atan2(Y, X) + aoff; size_t q = CELL;
        if (d < r + 0.6) F->h[q] = clampd(F->h[q], b - 0.2, b + 0.2);
        int g = fabs(d - r) < wd || fabs(d - r * 0.82) < wd;
        for (int k = 0; k < n && !g; k++) {
            double ex = px[k + 1] - px[k], ey = py[k + 1] - py[k];
            double t = clampd(((X - px[k]) * ex + (Y - py[k]) * ey) / (ex * ex + ey * ey), 0, 1);
            if (hypot(X - px[k] - t * ex, Y - py[k] - t * ey) < wd) g = 1;
        }
        int tick = d > r * 0.84 && d < r * 0.98 && fabs(pm(a * 24 / (2 * M_PI), 1) - 0.5) < 0.06;
        if (g || tick) { F->h[q] -= 0.35; F->kind[q] = (uint8_t)id; }
    }
    fk_take(F, cx, cy, r + 0.8);
    return "rune circle";
}

static const char *sig_rot_rift(Fk *F) {
    size_t N = (size_t)F->n * F->n; double cx, cy; spot_or_zero(F, 5, &cx, &cy);
    FkPts pts = fk_walk(F, cx, cy, fk_uniform(F, 10, 18), 0.6, 0.7, NAN);
    double *s, *d = fk_dist_to(F, pts, 2.6, &s), L = fk_pts_length(pts) + 1e-6;
    uint8_t *rift = fk_mask(F), *cl = fk_mask(F);
    for (size_t q = 0; q < N; q++) {
        if (!(d[q] < 2.6)) continue;
        double w = 0.6 + 0.5 * sin(M_PI * clampd(s[q] / L, 0, 1));
        if (d[q] < w) { F->h[q] -= 1.1; rift[q] = 1; }
        else if (d[q] < w + 0.9) F->h[q] += 0.35 * (1 - (d[q] - w) / 0.9);
        cl[q] = d[q] < w + 1;
    }
    fk_paint(F, rift, "rift"); fk_claim(F, cl);
    return "rot rift";
}

/* ------------------------------------------------------------------ obelis */
static const char *sig_glyph_panel(Fk *F) {
    double cx, cy; spot_or_zero(F, 6, &cx, &cy);
    double a = fk_uniform(F, 0, M_PI), L = fk_uniform(F, 10, 14), W = fk_uniform(F, 6, 8), ca = cos(a), sa = sin(a);
    FkWin w = fk_win(F, cx, cy, L / 2 + 1); double b = fk_win_median(F, w);
    uint8_t *g = fk_mask(F); int id = fk_mat(F, "glyph panel");
    int cols = (int)floor((L - 2.4) / 3.4), rows = (int)floor((W - 2.4) / 3.4);
    for (int ci = 0; ci < cols; ci++) for (int cj = 0; cj < rows; cj++) {
        double cu = -L / 2 + 1.7 + 3.4 * (ci + 0.5), cv = -W / 2 + 1.7 + 3.4 * (cj + 0.5);
        int kind = fk_int(F, 0, 5);
        WLOOP(w) {
            double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca, du = u - cu, dv = v - cv; int on;
            if (kind == 0) on = fabs(hypot(du, dv) - 1.1) < 0.15;
            else if (kind == 1) on = (fabs(du) < 0.15 && fabs(dv) < 1.3) || (fabs(dv + 1.0) < 0.15 && fabs(du) < 0.9);
            else if (kind == 2) on = fabs(dv - 0.6 * sin(du * 2.6)) < 0.15;
            else if (kind == 3) on = fabs(fabs(du) + fabs(dv) - 1.1) < 0.15;
            else on = (fabs(dv) < 0.15 && fabs(du) < 1.2) || (fabs(du - 0.8) < 0.15 && dv > 0 && dv < 1.2);
            if (on) g[CELL] = 1;
        }
    }
    WLOOP(w) {
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca; size_t q = CELL;
        if (!(fabs(u) < L / 2 && fabs(v) < W / 2)) continue;
        F->h[q] = b + 0.15;
        int frame = fabs(fabs(u) - (L / 2 - 0.7)) < 0.16 || fabs(fabs(v) - (W / 2 - 0.7)) < 0.16;
        if (frame || g[q]) F->h[q] -= 0.3;
        F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, fmax(L, W) / 2 + 0.5);
    return "glyph panel";
}

static const char *sig_energy_channel(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    FkPts pts = fk_curve(F, NAN, 0.0, 0.0);
    fk_cut_line(F, pts, 1.2, 0.4, "energy channel", 'f', NULL);
    double t = fk_uniform(F, 0.25, 0.4);
    for (int e = 0; e < 2; e++) {
        double f = e ? 1 - t : t; int k = (int)(f * (pts.n - 1)); double px = pts.x[k], py = pts.y[k];
        if (hypot(px, py) < F->R - 3) {
            FkWin w = fk_win(F, px, py, 2.4);
            WLOOP(w) {
                double d = hypot(fk_x(F, i) - px, fk_y(F, j) - py); size_t q = CELL;
                if (fabs(d - 1.8) < 0.18) F->h[q] -= 0.35;
                if (d < 0.9) F->h[q] -= 0.4;
            }
        }
    }
    double *d = fk_dist_to(F, pts, 1.5, NULL); uint8_t *cl = fk_mask(F);
    for (size_t q = 0; q < N; q++) cl[q] = d[q] < 1.0;
    fk_claim(F, cl);
    return "energy channel";
}

/* ------------------------------------------------------------------ sundered */
static const char *sig_shell_crater(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 6, NULL, &cx, &cy)) { cx = fk_uniform(F, -0.3, 0.3) * F->R; cy = fk_uniform(F, -0.3, 0.3) * F->R; }
    double r = fmin(fk_uniform(F, 6, 12), F->R * 0.45); FkWin w = fk_win(F, cx, cy, r * 1.8);
    double ph = fk_uniform(F, 0, 6), b = fk_win_median(F, w); int id = fk_mat(F, "crater");
    WLOOP(w) {
        double dx = fk_x(F, i) - cx, dy = fk_y(F, j) - cy, d = hypot(dx, dy), a = atan2(dy, dx); size_t q = CELL;
        double rr = r * (1 + 0.12 * sin(5 * a + ph) + 0.06 * sin(11 * a));
        if (d < rr) { double t = d / rr; F->h[q] = b - 1.0 * (1 - t * t); }
        else if (d < rr * 1.35) F->h[q] = fmax(F->h[q], b + 0.5 * (1 - (d - rr) / (rr * 0.35)));
        if (d < rr * 1.35) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r * 1.4);
    int n = fk_int(F, 4, 8), sid = fk_mat(F, "thrown sett");
    for (int k = 0; k < n; k++) {
        double t = fk_uniform(F, 0, 6.3), rad = fk_uniform(F, r * 1.2, r * 1.7);
        double qx = cx + rad * cos(t), qy = cy + rad * sin(t);
        if (hypot(qx, qy) > F->R - 2) continue;
        FkWin sq = fk_win(F, qx, qy, 1.9); double ang = fk_uniform(F, 0, M_PI), ca = cos(ang), sa = sin(ang);
        double top = fk_win_median(F, sq) + 0.45;
        WLOOP(sq) {
            double X = fk_x(F, i) - qx, Y = fk_y(F, j) - qy, u = X * ca + Y * sa, v = -X * sa + Y * ca; size_t q = CELL;
            if (fabs(u) < 1.5 && fabs(v) < 1.0 && top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)sid; }
        }
    }
    return "shell crater";
}

static const char *sig_gutter(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    double off = fk_uniform(F, -0.5, 0.5) * F->R;
    FkPts pts = fk_curve(F, NAN, off, 0.6);
    double *d = fk_dist_to(F, pts, 4.6, NULL);
    fk_cut_line(F, pts, fk_uniform(F, 4, 5), 0.45, "gutter", 'v', NULL);
    uint8_t *k = fk_mask(F), *cl = fk_mask(F);
    for (size_t q = 0; q < N; q++) {
        k[q] = d[q] > 2.6 && d[q] < 4.4;
        if (k[q]) F->h[q] = fmax(F->h[q], 0.4);
        if (fabs(d[q] - 3.5) < 0.15) F->h[q] -= 0.3;
        cl[q] = d[q] < 4.4;
    }
    fk_paint(F, k, "kerb"); fk_claim(F, cl);
    return "gutter and kerb";
}

/* ------------------------------------------------------------------ thornwild */
static const char *sig_buttress_root(Fk *F) {
    size_t N = (size_t)F->n * F->n;
    double a = fk_uniform(F, 0, 2 * M_PI), sx = (F->R + 2) * cos(a), sy = (F->R + 2) * sin(a);
    double len = F->R * fk_uniform(F, 0.9, 1.3), hd = a + M_PI + fk_uniform(F, -0.4, 0.4);
    FkPts pts = fk_walk(F, sx, sy, len, 0.5, 0.15, hd);
    double *s, *d = fk_dist_to(F, pts, 4.0, &s), L = fk_pts_length(pts) + 1e-6;
    uint8_t *on = fk_mask(F);
    for (size_t q = 0; q < N; q++) {
        double w = 6 * (1 - s[q] / L) + 1.2;
        if (!(d[q] < w / 2)) continue;
        double top = 1.1 * (1 - s[q] / L) + 0.35, t = 2 * d[q] / w, prof = top * sqrt(clampd(1 - t * t, 0, 1));
        on[q] = 1; F->h[q] = fmax(F->h[q], prof);
        if (fabs(d[q] - w / 4) < 0.15 && s[q] < L * 0.7) F->h[q] -= 0.2;
    }
    fk_paint(F, on, "buttress root"); fk_claim(F, on);
    return "buttress root";
}

static const char *sig_mycelium(Fk *F) {
    double cx, cy; spot_or_zero(F, 3, &cx, &cy);
    int n = fk_int(F, 5, 9);
    for (int it = 0; it < n; it++) {
        size_t mk = fk_scratch_mark(F);
        FkPts pts = fk_walk(F, cx, cy, fk_uniform(F, 5, 11), 0.4, 0.5, NAN);
        fk_tube(F, pts, 0.95, "mycelium", 0.62);
        if (fk_random(&F->rng) < 0.6) {
            int k = pts.n / 2;
            FkPts br = fk_walk(F, pts.x[k], pts.y[k], fk_uniform(F, 2, 5), 0.4, 0.6, NAN);
            fk_tube(F, br, 0.95, "mycelium", 0.62);
        }
        fk_scratch_reset(F, mk);
    }
    int m = fk_int(F, 3, 6), id = fk_mat(F, "sclerotium");
    for (int k = 0; k < m; k++) {
        double px = cx + fk_normal(F, 0, 0.9), py = cy + fk_normal(F, 0, 0.9);
        FkWin w = fk_win(F, px, py, 1.6); double r = fk_uniform(F, 0.8, 1.5), med = fk_win_median(F, w);
        WLOOP(w) {
            double d = hypot(fk_x(F, i) - px, fk_y(F, j) - py); if (!(d < r)) continue;
            double t = d / r, top = med + 0.6 * sqrt(clampd(1 - t * t, 0, 1)); size_t q = CELL;
            if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
        }
    }
    fk_take(F, cx, cy, 2.5);
    return "mycelium and nodules";
}

static const char *sig_shelf_caps(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 3.5, NULL, &cx, &cy)) return NULL;
    int n = fk_int(F, 3, 6), id = fk_mat(F, "fungus cap");
    for (int k = 0; k < n; k++) {
        double px = cx + fk_normal(F, 0, 1.4), py = cy + fk_normal(F, 0, 1.4), r = fk_uniform(F, 1.1, 2.5);
        FkWin w = fk_win(F, px, py, r + 0.5); double b = fk_win_median(F, w);
        WLOOP(w) {
            double d = hypot(fk_x(F, i) - px, fk_y(F, j) - py); size_t q = CELL;
            if (d < r) { double top = b + 0.4 + 0.25 * clampd(1 - d / r, 0, 1); if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
            if (fabs(d - r * 0.6) < 0.13) F->h[q] -= 0.2;
        }
    }
    fk_take(F, cx, cy, 4);
    return "fungus caps";
}

const FkDetail FK_SIG_B[] = {
    {"sunken_blocks", sig_sunken_blocks}, {"root_bundle", sig_root_bundle}, {"ice_crystals", sig_ice_crystals},
    {"glaze", sig_glaze}, {"vent_grate", sig_vent_grate}, {"mucus_strands", sig_mucus_strands},
    {"acid_spatter", sig_acid_spatter}, {"ritual_slab", sig_ritual_slab}, {"broken_boards", sig_broken_boards},
    {"deck_hatch", sig_deck_hatch}, {"tread_plate", sig_tread_plate}, {"hazard_band", sig_hazard_band},
    {"resin_ribs", sig_resin_ribs}, {"egg_hollow", sig_egg_hollow}, {"slag_crust", sig_slag_crust},
    {"ferrum_plates", sig_ferrum_plates}, {"pipe_ridge", sig_pipe_ridge}, {"road_remnant", sig_road_remnant},
    {"manhole", sig_manhole}, {"rune_circle", sig_rune_circle}, {"rot_rift", sig_rot_rift},
    {"glyph_panel", sig_glyph_panel}, {"energy_channel", sig_energy_channel}, {"shell_crater", sig_shell_crater},
    {"gutter", sig_gutter}, {"buttress_root", sig_buttress_root}, {"mycelium", sig_mycelium},
    {"shelf_caps", sig_shelf_caps}, {NULL, NULL}
};
