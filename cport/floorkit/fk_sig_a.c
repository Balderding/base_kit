/* fk_sig_a.c: signature details drill_holes .. hoof_trail (port of floorkit/signatures.py lines 62-530). */
#include "fk.h"
#include <string.h>

/* ------------------------------------------------------------------ helpers */
#define NN ((size_t)F->n * F->n)
#define FOR_WIN(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)
#define XY(dx0, dy0) double X = fk_x(F, i) - (dx0), Y = fk_y(F, j) - (dy0)

static double pmodd(double a, double m) { double r = fmod(a, m); return r < 0 ? r + m : r; }
static double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* cells whose material is one of names[] and that are still free (Python ground_mask) */
static uint8_t *ground_mask(Fk *F, const char *const *names, int nn) {
    uint8_t *m = fk_mask(F);
    for (int k = 0; k < nn; k++) {
        int id = -1;
        for (int t = 0; t < F->nmat; t++) if (F->names[t] && strcmp(F->names[t], names[k]) == 0) { id = t; break; }
        if (id < 0) continue;
        for (size_t q = 0; q < NN; q++) if (F->kind[q] == (uint8_t)id && F->free[q]) m[q] = 1;
    }
    return m;
}
/* free open ground: fallback when the special ground is absent */
static uint8_t *free_ground(Fk *F) {
    uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < NN; q++) m[q] = F->free[q] && F->allow[q];
    return m;
}
static void cut_cell(Fk *F, size_t q, double depth, int id) { F->h[q] -= depth; F->kind[q] = (uint8_t)id; }
static void raise_cell(Fk *F, size_t q, double top, int id) { if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }

/* two nearest seeds (grid search); returns d1, d2 */
static void two_nearest(const double *sx, const double *sy, int ns, const int *head, const int *next, int G, double cs, double R,
                        double x, double y, double *d1o, double *d2o) {
    double d1 = INFINITY, d2 = INFINITY;
    int gi = (int)((x + R) / cs), gj = (int)((y + R) / cs);
    gi = gi < 0 ? 0 : (gi >= G ? G - 1 : gi); gj = gj < 0 ? 0 : (gj >= G ? G - 1 : gj);
    (void)ns;
    for (int r = 0; r <= G; r++) {
        for (int bj = gj - r; bj <= gj + r; bj++) for (int bi = gi - r; bi <= gi + r; bi++) {
            if (bi < 0 || bj < 0 || bi >= G || bj >= G) continue;
            if (r > 0 && bi > gi - r && bi < gi + r && bj > gj - r && bj < gj + r) continue;
            for (int s = head[bj * G + bi]; s >= 0; s = next[s]) {
                double d = hypot(sx[s] - x, sy[s] - y);
                if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
            }
        }
        if (d2 <= r * cs) break;
    }
    *d1o = d1; *d2o = d2;
}
/* e = (d2 - d1) / 2 for random seeds, evaluated on every cell of mask; e[] is n*n (INFINITY outside the mask) */
static double *cell_edge(Fk *F, const uint8_t *m, int nseeds) {
    if (nseeds < 2) nseeds = 2;
    double *sx = (double *)fk_alloc(F, sizeof(double) * nseeds), *sy = (double *)fk_alloc(F, sizeof(double) * nseeds);
    for (int k = 0; k < nseeds; k++) { sx[k] = fk_uniform(F, -F->R, F->R); sy[k] = fk_uniform(F, -F->R, F->R); }
    double cs = 2 * F->R / sqrt((double)nseeds) * 1.5; int G = (int)(2 * F->R / cs) + 1;
    int *head = (int *)fk_alloc(F, sizeof(int) * (size_t)G * G), *next = (int *)fk_alloc(F, sizeof(int) * nseeds);
    for (int k = 0; k < G * G; k++) head[k] = -1;
    for (int k = 0; k < nseeds; k++) {
        int gi = (int)((sx[k] + F->R) / cs), gj = (int)((sy[k] + F->R) / cs);
        gi = gi >= G ? G - 1 : gi; gj = gj >= G ? G - 1 : gj;
        next[k] = head[gj * G + gi]; head[gj * G + gi] = k;
    }
    double *e = fk_field(F, INFINITY);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double d1, d2; two_nearest(sx, sy, nseeds, head, next, G, cs, F->R, fk_x(F, i), fk_y(F, j), &d1, &d2);
        e[q] = (d2 - d1) / 2;
    }
    return e;
}

/* ------------------------------------------------------------------ details */
static const char *sig_drill_holes(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI); int n = fk_int(F, 4, 7); double step = fk_uniform(F, 1.6, 2.1); int id = fk_mat(F, "drill hole");
    for (int k = 0; k < n; k++) {
        double px = cx + (k - (n - 1) / 2.0) * step * cos(a), py = cy + (k - (n - 1) / 2.0) * step * sin(a);
        FkWin w = fk_win(F, px, py, 1);
        FOR_WIN(w) { XY(px, py); if (hypot(X, Y) < 0.48) cut_cell(F, fk_ix(F, i, j), 0.9, id); }
    }
    fk_take(F, cx, cy, n * step / 2 + 1);
    return "drill-hole row";
}

static const char *sig_ore_vein(Fk *F) {
    FkPts pts = fk_walk(F, fk_uniform(F, -0.5, 0.5) * F->R, fk_uniform(F, -0.5, 0.5) * F->R, fk_uniform(F, 10, 18), 0.4, 0.25, NAN);
    double w = fk_uniform(F, 0.9, 1.4), *d = fk_dist_to(F, pts, w / 2 + 0.5, NULL); int id = fk_mat(F, "ore vein");
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j);
        if (!(d[q] < w / 2) || !F->free[q] || !F->allow[q]) continue;
        double facet = fmod(floor((fk_x(F, i) + fk_y(F, j)) / 0.9) + 2, 2) * 0.08, dh = 0.3 + facet - d[q] * 0.2;
        if (dh > 0) F->h[q] += dh;
        F->kind[q] = (uint8_t)id;
    }
    return "ore vein";
}

static const char *sig_lily_pads(Fk *F) {
    int wid = fk_mat(F, "water"); uint8_t *water = fk_mask(F); int any = 0;
    for (size_t q = 0; q < NN; q++) if (F->kind[q] == (uint8_t)wid) { water[q] = 1; any = 1; }
    if (!any) water = free_ground(F);                 /* no water on this ground: float the pads on open ground */
    double *e = fk_edt(F, water, NULL); size_t cnt = 0;
    for (size_t q = 0; q < NN; q++) if (water[q] && e[q] > 1.2) cnt++;
    if (!cnt) return NULL;
    int np = fk_int(F, 2, 5), id = fk_mat(F, "lily pad");
    for (int p = 0; p < np; p++) {
        size_t k = (size_t)(fk_random(&F->rng) * cnt), qc = 0;
        for (size_t q = 0; q < NN; q++) if (water[q] && e[q] > 1.2) { if (k-- == 0) { qc = q; break; } }
        double cx = fk_x(F, (int)(qc % F->n)), cy = fk_y(F, (int)(qc / F->n)), r = fk_uniform(F, 0.9, 1.4), a0 = fk_uniform(F, 0, 6.28);
        double top = F->h[qc] + 0.25; FkWin w = fk_win(F, cx, cy, r);
        FOR_WIN(w) {
            XY(cx, cy); double d = hypot(X, Y), a = atan2(Y, X);
            int notch = fabs(pmodd(a - a0 + M_PI, 2 * M_PI) - M_PI) < 0.35;
            if (d < r && !notch) raise_cell(F, fk_ix(F, i, j), top, id);
        }
    }
    return "lily pads";
}

static const char *sig_sawn_stump(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 1.8, 2.6); FkWin w = fk_win(F, cx, cy, r + 0.6);
    double top = fk_win_median(F, w) + 0.45, a = fk_uniform(F, 0, M_PI); int id = fk_mat(F, "stump");
    FOR_WIN(w) { XY(cx, cy); if (hypot(X, Y) < r) raise_cell(F, fk_ix(F, i, j), top, id); }
    FOR_WIN(w) {
        XY(cx, cy); double d = hypot(X, Y); size_t q = fk_ix(F, i, j);
        if (d < r && fabs(fmod(d, 0.7) - 0.35) < 0.12 && d > 0.4) F->h[q] -= 0.2;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        if (fabs(v) < 0.15 && u > 0 && d < r) F->h[q] -= 0.35;
    }
    fk_take(F, cx, cy, r + 0.8);
    return "sawn stump";
}

static const char *sig_ropy_lava(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 4, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    double a = fk_uniform(F, 0, 2 * M_PI), bx = cx + 6 * cos(a), by = cy + 6 * sin(a); int id = fk_mat(F, "lava rope");
    FkWin w = fk_win(F, cx, cy, 4.6);
    FOR_WIN(w) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - bx, fk_y(F, j) - by);
        if (d > 3 && d < 9 && hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) < 4.5 && F->allow[q]) {
            F->h[q] += clampd(1 - fabs(fmod(d, 1.1) - 0.55) / 0.45, 0, 1) * 0.3; F->kind[q] = (uint8_t)id;
        }
    }
    fk_take(F, cx, cy, 4.5);
    return "ropy lava";
}

static const char *sig_stepped_columns(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double s = fk_uniform(F, 1.5, 2.0); static const int ij[7][2] = {{0,0},{1,0},{-1,0},{0,1},{1,-1},{-1,1},{0,-1}}; int id = fk_mat(F, "basalt column");
    for (int k = 0; k < 7; k++) {
        double px = cx + s * 1.5 * ij[k][0], py = cy + s * sqrt(3.0) * (ij[k][1] + ij[k][0] / 2.0);
        FkWin w = fk_win(F, px, py, s); double top = fk_win_median(F, w) + fk_uniform(F, 0.3, 1.4);
        FOR_WIN(w) {
            XY(px, py); double a = atan2(Y, X), hexd = hypot(X, Y) * cos(pmodd(a, M_PI / 3) - M_PI / 6);
            if (hexd < s * 0.82) raise_cell(F, fk_ix(F, i, j), top, id);
        }
    }
    fk_take(F, cx, cy, 4.5);
    return "stepped columns";
}

static const char *sig_pressure_ridge(Fk *F) {
    FkPts pts = fk_curve(F, NAN, fk_uniform(F, -0.5, 0.5) * F->R, 1.5);
    double *d = fk_dist_to(F, pts, 1.9, NULL); int id = fk_mat(F, "ice ridge");
    for (size_t q = 0; q < NN; q++) if (d[q] < 1.4 && F->free[q] && F->allow[q]) { F->h[q] += 0.7 * (1 - d[q] / 1.4); F->kind[q] = (uint8_t)id; }
    for (int k = 0; k < 4; k++) {
        int pk = fk_int(F, 10, pts.n - 10);
        FkPts cr = fk_walk(F, pts.x[pk], pts.y[pk], fk_uniform(F, 2, 4), 0.4, 0.5, NAN);
        fk_cut_line(F, cr, 0.3, 0.3, "crack", 'v', NULL);
    }
    return "pressure ridge";
}

static const char *sig_circuit(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 5, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    static const double A0[3] = {0, M_PI / 4, M_PI / 2}, TURN[3] = {-M_PI / 2, 0, M_PI / 2};
    double a = A0[fk_int(F, 0, 3)]; int nseg = fk_int(F, 4, 8); FkPts pts = fk_pts(F, nseg + 1); int n = 0;
    double px = cx, py = cy; pts.x[n] = px; pts.y[n] = py; n++;
    for (int k = 0; k < nseg; k++) {
        a += TURN[fk_int(F, 0, 3)]; double l = fk_uniform(F, 2, 4.5);
        px += l * cos(a); py += l * sin(a);
        if (hypot(px, py) > F->R - 1.5) break;
        pts.x[n] = px; pts.y[n] = py; n++;
    }
    if (n < 3) return NULL;
    pts.n = n;
    fk_cut_line(F, pts, 0.45, 0.35, "circuit", 'f', F->allow);
    int id = fk_mat(F, "circuit");
    for (int k = 0; k < n; k++) {
        FkWin w = fk_win(F, pts.x[k], pts.y[k], 1);
        FOR_WIN(w) { XY(pts.x[k], pts.y[k]); double d = hypot(X, Y); if (d < 0.7 && d > 0.3) cut_cell(F, fk_ix(F, i, j), 0.3, id); }
    }
    return "circuit grooves";
}

static const char *sig_tread_marks(Fk *F) {
    FkPts c = fk_curve(F, NAN, fk_uniform(F, -0.4, 0.4) * F->R, 1.0); double gauge = fk_uniform(F, 6, 8); int id = fk_mat(F, "tread mark");
    for (int s = -1; s <= 1; s += 2) {
        FkPts o = fk_offset(F, c, s * gauge / 2); double *arc, *d = fk_dist_to(F, o, 1.9, &arc);
        for (size_t q = 0; q < NN; q++) if (d[q] < 1.4 && F->free[q] && F->allow[q]) {
            int cleat = fabs(fmod(arc[q], 1.2) - 0.6) < 0.25;
            F->h[q] -= 0.25 + 0.25 * cleat; F->kind[q] = (uint8_t)id;
        }
    }
    return "tank tread marks";
}

static const char *shards_impl(Fk *F, const char *name, const char *label) {
    int n = fk_int(F, 4, 8), id = fk_mat(F, name), built = 0;
    for (int k = 0; k < n; k++) {
        double cx, cy; if (!fk_spot(F, 1.2, NULL, &cx, &cy)) break;
        double a = fk_uniform(F, 0, M_PI); FkWin w = fk_win(F, cx, cy, 1.4);
        double Ln = fk_uniform(F, 1.4, 2.4), W = fk_uniform(F, 0.9, 1.2), med = fk_win_median(F, w);
        FOR_WIN(w) {
            XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
            if (u > -Ln / 2 && u < Ln / 2 && fabs(v) < W / 2 * (1 - (u + Ln / 2) / Ln * 0.6)) raise_cell(F, fk_ix(F, i, j), med + 0.25 + 0.1 * (u / Ln), id);
        }
        fk_take(F, cx, cy, 1.6); built++;
    }
    return built ? label : NULL;
}
static const char *sig_shards(Fk *F) { return shards_impl(F, "shell fragment", "shell fragments"); }

static const char *sig_raked_circles(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double r0 = fk_uniform(F, 1.4, 1.8); FkWin w = fk_win(F, cx, cy, r0 + 3.3);
    FOR_WIN(w) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d > r0 && d < r0 + 3.2 && F->allow[q]) F->h[q] = F->h[q] * 0.3 + 0.18 * sin(2 * M_PI * (d - r0) / 1.0);
    }
    uint8_t *b = fk_blob(F, cx, cy, r0, 0.12, 5);
    fk_voronoi(F, b, 1, "garden stone", 0.6, 0.0, 0.4, 0.45, 0.35, 0.05);
    fk_take(F, cx, cy, r0 + 3.3);
    return "raked rings round a stone";
}

static const char *sig_pores(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 1.8, 2.6); FkWin w = fk_win(F, cx, cy, r * 1.6); int id = fk_mat(F, "sphincter");
    FOR_WIN(w) {
        XY(cx, cy); size_t q = fk_ix(F, i, j); double d = hypot(X, Y), a = atan2(Y, X);
        double wr = (d < r * 1.5 && d > r * 0.35) ? clampd(1 - fabs(pmodd(a * 9 / (2 * M_PI), 1) - 0.5) / 0.18, 0, 1) * 0.25 : 0;
        double t = d / (r * 0.4);
        F->h[q] += wr - 0.9 * fmax(1 - t * t, 0);
        if (d < r * 1.5) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r * 1.6);
    return "sphincter";
}

static const char *sig_desiccation(Fk *F) {
    static const char *const nm[] = {"dirt", "dry mud", "wash gravel"};
    uint8_t *m = ground_mask(F, nm, 3);
    if (fk_count(F, m) * F->res * F->res < 20) m = free_ground(F);     /* not badlands ground: dry out any free ground */
    if (fk_count(F, m) * F->res * F->res < 20) return NULL;
    double *e = cell_edge(F, m, (int)(4 * F->R * F->R / 9)); int id = fk_mat(F, "crack");
    for (size_t q = 0; q < NN; q++) if (m[q]) {
        if (e[q] < 0.2) { F->h[q] += -0.45; F->kind[q] = (uint8_t)id; }
        else F->h[q] += clampd(1 - (e[q] - 0.2) / 0.5, 0, 1) * 0.25;
    }
    return "curled mud cracks";
}

static const char *sig_peat_cuts(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI); FkWin w = fk_win(F, cx, cy, 5); int id = fk_mat(F, "peat cut"); static const double dz[2] = {0.4, 0.8};
    for (int k = 0; k < 2; k++) {
        double med = fk_win_median(F, w);
        FOR_WIN(w) {
            XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a); size_t q = fk_ix(F, i, j);
            if (fabs(u) < 3.2 - k * 1.0 && fabs(v - k * 0.6) < 1.6 - k * 0.4) { F->h[q] = fmin(F->h[q], med - dz[k]); F->kind[q] = (uint8_t)id; }
        }
    }
    fk_take(F, cx, cy, 4);
    return "peat cutting";
}

static const char *buried_tiles_impl(Fk *F, const char *name, const char *label) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI / 2);
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 2.8, 4.0), 0.35, 5);
    for (size_t q = 0; q < NN; q++) m[q] = m[q] && F->free[q];
    double base = fk_count(F, m) ? fk_median(F, m) + 0.2 : 0.2;
    fk_bond(F, m, a, 3.0, 3.0, name, base, 0, 0.15, 0.35, 0.4, 0.3, 0);
    return label;
}
static const char *sig_buried_tiles(Fk *F) { return buried_tiles_impl(F, "buried tile", "buried tiles showing through"); }

static const char *sig_cartouche(Fk *F) {
    const char *name = "cartouche"; double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI), L = fk_uniform(F, 5, 7), W = fk_uniform(F, 2.4, 3.0); FkWin w = fk_win(F, cx, cy, 5); int id = fk_mat(F, name);
    FOR_WIN(w) {
        XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        int outer = fabs(u) < L / 2 && fabs(v) < W / 2, inner = fabs(u) < L / 2 - 0.45 && fabs(v) < W / 2 - 0.45;
        if (outer && !inner) cut_cell(F, fk_ix(F, i, j), 0.35, id);
    }
    int ns = (int)floor(L / 1.4);
    for (int k = 0; k < ns; k++) {
        double x0 = -L / 2 + 0.9 + k * 1.4; int g = fk_int(F, 0, 3);
        FOR_WIN(w) {
            XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a); int sign;
            if (g == 0) sign = fabs(u - x0) < 0.18 && fabs(v) < 0.7;
            else if (g == 1) sign = fabs(hypot(u - x0, v) - 0.45) < 0.15;
            else sign = fabs(v) < 0.15 && fabs(u - x0) < 0.45;
            if (sign) cut_cell(F, fk_ix(F, i, j), 0.3, id);
        }
    }
    fk_take(F, cx, cy, L / 2 + 0.6);
    return name;
}

static const char *sig_meander_border(Fk *F) {
    double a = fk_uniform(F, 0, M_PI), off = fk_uniform(F, -0.5, 0.5) * F->R; int id = fk_mat(F, "carving");
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * cos(a) + y * sin(a), v = -x * sin(a) + y * cos(a) - off;
        if (fabs(v) >= 1.6) continue;
        double p = pmodd(u, 3.2);
        int key = fabs(fabs(v) - 1.3) < 0.18 || (fabs(p - 0.2) < 0.18 && v > -1.3 && v < 0.6) || (fabs(v - 0.6) < 0.18 && p > 0.2 && p < 2.0) ||
                  (fabs(p - 2.0) < 0.18 && v < 0.6 && v > -0.5) || (fabs(v + 0.5) < 0.18 && p > 1.0 && p < 2.0);
        if (key) cut_cell(F, q, 0.35, id);
    }
    return "key-pattern border";
}

static const char *sig_asphalt_patch(Fk *F) {
    static const char *const nm[] = {"asphalt"};
    uint8_t *where = ground_mask(F, nm, 1); double cx, cy;
    if (!fk_count(F, where)) where = NULL;            /* not on a road: patch any free ground */
    if (!fk_spot(F, 3.5, where, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI), L = fk_uniform(F, 4, 7), W = fk_uniform(F, 2.5, 4); FkWin w = fk_win(F, cx, cy, 5); int id = fk_mat(F, "patch");
    FOR_WIN(w) {
        XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a); size_t q = fk_ix(F, i, j);
        if (fabs(u) < L / 2 && fabs(v) < W / 2) {
            F->h[q] += 0.15;
            if (!(fabs(u) < L / 2 - 0.3 && fabs(v) < W / 2 - 0.3)) F->h[q] -= 0.35;
            F->kind[q] = (uint8_t)id;
        }
    }
    fk_take(F, cx, cy, L / 2);
    return "road patch";
}

static const char *sig_grave_plot(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI), L = fk_uniform(F, 7, 8.5), W = fk_uniform(F, 3.4, 4.0); FkWin w = fk_win(F, cx, cy, 6);
    double base = fk_win_median(F, w); int kid = fk_mat(F, "kerb stone"), gid = fk_mat(F, "grave earth");
    FOR_WIN(w) {
        XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a); size_t q = fk_ix(F, i, j);
        int inside = fabs(u) < L / 2 - 0.9 && fabs(v) < W / 2 - 0.9, kerb = fabs(u) < L / 2 && fabs(v) < W / 2 && !inside;
        if (kerb) {
            raise_cell(F, q, base + 0.6, kid);
            if (fabs(fmod(pmodd(u + v, 2.0), 2.0) - 1.0) < 0.12) F->h[q] -= 0.3;
        } else if (inside) {
            double t = u / (L / 2 - 0.9), s = v / (W / 2 - 0.9), mound = fmax(1 - t * t - s * s, 0);
            F->h[q] = base + 0.2 + 0.7 * sqrt(mound); F->kind[q] = (uint8_t)gid;
        }
    }
    fk_take(F, cx, cy, L / 2 + 0.5);
    return "grave plot";
}

static const char *sig_ledger_slab(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.5, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, M_PI), L = fk_uniform(F, 5.5, 7), W = fk_uniform(F, 3, 3.6); FkWin w = fk_win(F, cx, cy, 5);
    double base = fk_win_median(F, w) + 0.1; int id = fk_mat(F, "ledger slab");
    FOR_WIN(w) {
        XY(cx, cy); double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a); size_t q = fk_ix(F, i, j);
        if (!(fabs(u) < L / 2 && fabs(v) < W / 2)) continue;
        F->h[q] = base; F->kind[q] = (uint8_t)id;
        if (!(fabs(u) < L / 2 - 0.3 && fabs(v) < W / 2 - 0.3)) F->h[q] -= 0.35;
        for (int k = 0; k < 3; k++)
            if (fabs(v - (k - 1) * 0.8) < 0.13 && fabs(u) < L / 2 - 1.2 - 0.5 * (k == 2)) F->h[q] -= 0.3;
    }
    fk_take(F, cx, cy, L / 2 + 0.5);
    return "ledger slab";
}

static const char *sig_weld_seams(Fk *F) {
    int jid = fk_mat(F, "joint"); uint8_t *j = fk_mask(F);
    for (size_t q = 0; q < NN; q++) j[q] = F->kind[q] == (uint8_t)jid && F->allow[q];
    if (fk_count(F, j) < 50) j = free_ground(F);      /* no plate joints: beads on any free ground */
    int cnt = fk_count(F, j); if (cnt < 50) return NULL;
    int *ok = (int *)fk_alloc(F, sizeof(int) * cnt), c = 0;
    for (size_t q = 0; q < NN; q++) if (j[q]) ok[c++] = (int)q;
    int nb = (int)(fk_int(F, 25, 50) * (F->R / 14) * (F->R / 14)), id = fk_mat(F, "weld bead");
    for (int b = 0; b < nb; b++) {
        int q0 = ok[fk_int(F, 0, cnt)]; double cx = fk_x(F, q0 % F->n), cy = fk_y(F, q0 / F->n);
        FkWin w = fk_win(F, cx, cy, 0.7); double med = fk_win_median(F, w);
        FOR_WIN(w) { XY(cx, cy); double d = hypot(X, Y); if (d < 0.5) raise_cell(F, fk_ix(F, i, j), med + 0.45 - d * 0.3, id); }
    }
    return "weld seams";
}

static const char *sig_gear_pit(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 3, 3.8); FkWin w = fk_win(F, cx, cy, r + 1); int id = fk_mat(F, "gear pit");
    FOR_WIN(w) {
        XY(cx, cy); double d = hypot(X, Y), a = atan2(Y, X); size_t q = fk_ix(F, i, j);
        int teeth = d < r + 0.7 && d >= r && pmodd(a * 14 / (2 * M_PI), 1) < 0.5;
        if (d < r || teeth) cut_cell(F, q, 0.9, id);
        if (d < 0.9) F->h[q] += 0.9;
    }
    fk_take(F, cx, cy, r + 1);
    return "gear pit";
}

static const char *sig_hive_ridges(Fk *F) {
    static const char *const nm[] = {"hive resin"};
    uint8_t *m = ground_mask(F, nm, 1);
    if (fk_count(F, m) * F->res * F->res < 15) m = free_ground(F);   /* no resin: ridge any free ground */
    if (fk_count(F, m) * F->res * F->res < 15) return NULL;
    double *e = cell_edge(F, m, (int)(4 * F->R * F->R / 4));
    for (size_t q = 0; q < NN; q++) if (m[q]) F->h[q] += clampd(1 - e[q] / 0.5, 0, 1) * 0.4 - 0.15;
    return "hive ridges";
}

static const char *sig_barnacles(Fk *F) {
    static const char *const nm[] = {"rock shelf", "sand", "wet sand"};
    uint8_t *rock = ground_mask(F, nm, 3); if (!fk_count(F, rock)) rock = NULL;   /* no rock/sand: any free ground */
    int nc = fk_int(F, 2, 4), id = fk_mat(F, "barnacle"), built = 0;
    for (int k = 0; k < nc; k++) {
        double cx, cy; if (!fk_spot(F, 2, rock, &cx, &cy)) break;
        int nb = fk_int(F, 5, 9);
        for (int b = 0; b < nb; b++) {
            double px = cx + fk_normal(F, 0, 0.9), py = cy + fk_normal(F, 0, 0.9), r = fk_uniform(F, 0.5, 0.7);
            FkWin w = fk_win(F, px, py, 0.8); double med = fk_win_median(F, w);
            FOR_WIN(w) {
                XY(px, py); double d = hypot(X, Y);
                if (d < r) raise_cell(F, fk_ix(F, i, j), med + 0.3 * clampd((r - d) / 0.25, 0, 1) - 0.25 * (d < r * 0.4), id);
            }
        }
        fk_take(F, cx, cy, 2.2); built++;
    }
    return built ? "barnacle clusters" : NULL;
}

static const char *sig_wave_ripples(Fk *F) {
    static const char *const nm[] = {"sand", "wet sand"};
    uint8_t *m = ground_mask(F, nm, 2); if (!fk_count(F, m)) m = free_ground(F);
    if (!fk_count(F, m)) return NULL;
    double a = fk_uniform(F, 0, M_PI);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * cos(a) + y * sin(a), v = -x * sin(a) + y * cos(a);
        F->h[q] += 0.15 * sin(2 * M_PI * (u + 0.5 * sin(v * 0.4)) / 1.8);
    }
    return "tide ripples";
}

static const char *sig_boils(Fk *F) {
    int n = fk_int(F, 3, 6), id = fk_mat(F, "boil"), built = 0;
    for (int k = 0; k < n; k++) {
        double cx, cy; if (!fk_spot(F, 1.8, NULL, &cx, &cy)) break;
        double r = fk_uniform(F, 1.0, 1.6); FkWin w = fk_win(F, cx, cy, r); double med = fk_win_median(F, w);
        FOR_WIN(w) {
            XY(cx, cy); double d = hypot(X, Y);
            if (d < r) raise_cell(F, fk_ix(F, i, j), med + 0.7 * sqrt(fmax(1 - (d / r) * (d / r), 0)) - 0.6 * (d < r * 0.35), id);
        }
        fk_take(F, cx, cy, r + 0.4); built++;
    }
    return built ? "boils" : NULL;
}

static const char *sig_thorn_vines(Fk *F) {
    int nv = fk_int(F, 2, 4);
    for (int v = 0; v < nv; v++) {
        FkPts p = fk_walk(F, fk_uniform(F, -0.6, 0.6) * F->R, fk_uniform(F, -0.6, 0.6) * F->R, fk_uniform(F, 12, 20), 0.4, 0.35, NAN);
        fk_tube(F, p, 1.0, "thorn vine", 0.35);
        for (int k = 3; k < p.n - 3; k += 4) {
            double tx = p.x[k + 1] - p.x[k - 1], ty = p.y[k + 1] - p.y[k - 1], l = hypot(tx, ty) + 1e-9, nx = -ty / l, ny = tx / l;
            double s = fk_int(F, 0, 2) ? 1 : -1; FkPts sp = fk_pts(F, 2);
            sp.x[0] = p.x[k]; sp.y[0] = p.y[k];
            sp.x[1] = p.x[k] + s * nx * 1.1 + tx / l * 0.6; sp.y[1] = p.y[k] + s * ny * 1.1 + ty / l * 0.6;
            fk_tube(F, sp, 0.9, "thorn", 0.45);
        }
    }
    return "thorn vines";
}

static const char *sig_fungus_ring(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double R = fk_uniform(F, 3, 4.5); int n = (int)(R * 2.2), id = fk_mat(F, "cap");
    for (int k = 0; k < n; k++) {
        double a = 2 * M_PI * k / n + fk_uniform(F, -0.15, 0.15), px = cx + R * cos(a), py = cy + R * sin(a), r = fk_uniform(F, 0.6, 0.9);
        FkWin w = fk_win(F, px, py, r); double top = fk_win_median(F, w) + 0.4;
        FOR_WIN(w) { XY(px, py); if (hypot(X, Y) < r) raise_cell(F, fk_ix(F, i, j), top, id); }
    }
    fk_take(F, cx, cy, R + 1);
    return "fungus ring";
}

static const char *sig_blood_channels(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 1.2); int id = fk_mat(F, "drain hole");
    FOR_WIN(w) { XY(cx, cy); if (hypot(X, Y) < 0.9) cut_cell(F, fk_ix(F, i, j), 0.9, id); }
    int n = fk_int(F, 2, 4);
    for (int k = 0; k < n; k++) {
        double a = fk_uniform(F, 0, 2 * M_PI), t1 = fk_uniform(F, 5, 9);
        FkPts p = fk_line(F, cx + 0.8 * cos(a), cy + 0.8 * sin(a), cx + t1 * cos(a), cy + t1 * sin(a), 30);
        fk_cut_line(F, p, 0.5, 0.4, "channel", 'u', NULL);
    }
    fk_take(F, cx, cy, 2);
    return "channels to a drain";
}

static const char *sig_rosette(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double R = fk_uniform(F, 3.5, 5); int n = fk_int(F, 8, 14); FkWin w = fk_win(F, cx, cy, R + 0.5);
    uint8_t *m = fk_mask(F), *rr = fk_mask(F);
    FOR_WIN(w) {
        XY(cx, cy); double d = hypot(X, Y), a = atan2(Y, X); size_t q = fk_ix(F, i, j);
        if (d >= R) continue;
        m[q] = 1;
        int rays = fabs(pmodd(a * n / (2 * M_PI), 1) - 0.5) > 0.46 && d > 1.0;
        int rings = fabs(d - R + 0.2) < 0.2 || fabs(d - 1.0) < 0.2 || fabs(d - R * 0.6) < 0.2;
        rr[q] = rays || rings;
    }
    double med = fk_median(F, m); int rid = fk_mat(F, "rosette"), jid = fk_mat(F, "joint");
    for (size_t q = 0; q < NN; q++) if (m[q]) {
        F->h[q] = med + 0.1; F->kind[q] = (uint8_t)rid;
        if (rr[q]) { F->h[q] -= 0.4; F->kind[q] = (uint8_t)jid; }
    }
    fk_take(F, cx, cy, R + 0.4);
    return "rosette";
}

static const char *sig_chevron_plate(Fk *F) {
    static const double A0[3] = {0, M_PI / 4, M_PI / 2};
    double a = A0[fk_int(F, 0, 3)], off = fk_uniform(F, -0.5, 0.5) * F->R; uint8_t *band = fk_mask(F);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); double x = fk_x(F, i), y = fk_y(F, j), v = -x * sin(a) + y * cos(a) - off;
        band[q] = fabs(v) < 2.2 && F->allow[q];
    }
    if (!fk_count(F, band)) return NULL;
    double med = fk_median(F, band); int id = fk_mat(F, "chevron plate");
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!band[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * cos(a) + y * sin(a), v = -x * sin(a) + y * cos(a) - off;
        F->h[q] = med; if (fabs(pmodd(u + fabs(v) * 0.9, 2.0) - 1.0) < 0.3) F->h[q] += 0.3;
        F->kind[q] = (uint8_t)id;
    }
    return "chevron lane";
}

static const char *sig_scrap_bits(Fk *F) { return shards_impl(F, "scrap", "scraps"); }
static const char *sig_tile_shards(Fk *F) { return shards_impl(F, "broken tile", "broken tiles"); }

static const char *sig_cinders(Fk *F) {
    fk_pebbles(F, (int)(30 * (F->R / 14) * (F->R / 14)), free_ground(F), 0.45, 0.7, 0.2, 0.35, "cinder");
    return "cinders";
}

static const char *sig_tyre_ruts(Fk *F) {
    FkPts c = fk_curve(F, NAN, fk_uniform(F, -0.4, 0.4) * F->R, 1.0); double gauge = fk_uniform(F, 5.5, 7);
    for (int s = -1; s <= 1; s += 2) fk_cut_line(F, fk_offset(F, c, s * gauge / 2), 1.8, 0.45, "rut", 'u', NULL);
    return "vehicle ruts";
}

static const char *sig_hoof_trail(Fk *F) {
    FkPts c = fk_curve(F, NAN, fk_uniform(F, -0.5, 0.5) * F->R, 2); int n = (int)(8 * F->R / 14);
    for (int k = 0; k < n; k++) {
        int idx = n > 1 ? (int)(2 + (double)k * (c.n - 5) / (n - 1)) : 2;
        double px = c.x[idx] + fk_normal(F, 0, 0.4), py = c.y[idx] + fk_normal(F, 0, 0.4);
        if (hypot(px, py) > F->R - 1.2) continue;
        fk_pit(F, px, py, 0.75, 0.35, "print", 0.0);
    }
    return "hoof trail";
}

const FkDetail FK_SIG_A[] = {
    {"drill_holes", sig_drill_holes}, {"ore_vein", sig_ore_vein}, {"lily_pads", sig_lily_pads}, {"sawn_stump", sig_sawn_stump},
    {"ropy_lava", sig_ropy_lava}, {"stepped_columns", sig_stepped_columns}, {"pressure_ridge", sig_pressure_ridge}, {"circuit", sig_circuit},
    {"tread_marks", sig_tread_marks}, {"shards", sig_shards}, {"raked_circles", sig_raked_circles}, {"pores", sig_pores},
    {"desiccation", sig_desiccation}, {"peat_cuts", sig_peat_cuts}, {"buried_tiles", sig_buried_tiles}, {"cartouche", sig_cartouche},
    {"meander_border", sig_meander_border}, {"asphalt_patch", sig_asphalt_patch}, {"grave_plot", sig_grave_plot}, {"ledger_slab", sig_ledger_slab},
    {"weld_seams", sig_weld_seams}, {"gear_pit", sig_gear_pit}, {"hive_ridges", sig_hive_ridges}, {"barnacles", sig_barnacles},
    {"wave_ripples", sig_wave_ripples}, {"boils", sig_boils}, {"thorn_vines", sig_thorn_vines}, {"fungus_ring", sig_fungus_ring},
    {"blood_channels", sig_blood_channels}, {"rosette", sig_rosette}, {"chevron_plate", sig_chevron_plate}, {"scrap_bits", sig_scrap_bits},
    {"tile_shards", sig_tile_shards}, {"cinders", sig_cinders}, {"tyre_ruts", sig_tyre_ruts}, {"hoof_trail", sig_hoof_trail},
    {NULL, NULL}
};
