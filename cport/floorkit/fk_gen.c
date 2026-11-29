/* fk_gen.c: the adjustable shape routines (details30.py G_*) that most of each style's 30+ details are built from.
   One table row (FkGen, in fk_tables.c) = one named detail: which routine, its numbers p[] and a word s.
   The order of p[] for each routine is in the comment above it (ranges are two numbers: lo, hi). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fk.h"
#include "fk_gen.h"

#define U(a, b) fk_uniform(F, (a), (b))
static int RI(Fk *F, double a, double b) { int lo = (int)a, hi = (int)b; return fk_int(F, lo, (hi > lo ? hi : lo) + 1); }
static double fm(double a, double m) { double r = fmod(a, m); return r < 0 ? r + m : r; }
static _Thread_local int changed;          /* set when a routine built something */

/* lid: r0 r1 square cross bolts n0 n1 */
static void g_lid(Fk *F, const double *p, const char *L) {
    int n = RI(F, p[5], p[6]);
    for (int k = 0; k < n; k++) { double r = U(p[0], p[1]), cx, cy; if (!fk_spot(F, r + 0.8, NULL, &cx, &cy)) break; fk_lid(F, cx, cy, r, L, (int)p[2], (int)p[3], (int)p[4]); changed = 1; }
}
/* grate: L0 L1 W0 W1 slot pitch */
static void g_grate(Fk *F, const double *p, const char *L) {
    double l = U(p[0], p[1]), w = U(p[2], p[3]), cx, cy; if (!fk_spot(F, fmax(l, w) / 2 + 0.5, NULL, &cx, &cy)) return;
    fk_slot_plate(F, cx, cy, l, w, L, p[4], p[5], 0.6); changed = 1;
}
/* pattern: r0 r1 rise unit a sett s wedges ring cell l w size pitch; s = the pattern kind */
/* where a laid surface goes: an island (blob), a path running across the base, or an area coming in from the rim */
static int shape_patch(Fk *F, double r, double *cx, double *cy, uint8_t **mo) {
    double roll = fk_random(&F->rng);
    if (roll < 0.45) return fk_patch(F, r, 0.25, cx, cy, mo);
    size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F); int c = 0;
    if (roll < 0.75) {          /* a path: a band along a gently bending line */
        FkPts ln = fk_curve(F, NAN, U(-0.45, 0.45) * F->R, 1.5); double w = r * U(0.9, 1.25) / 2, *d = fk_dist_to(F, ln, w + 0.5, NULL);
        for (size_t q = 0; q < N; q++) { m[q] = d[q] < w && F->allow[q] && F->free[q] && fk_inside(F, fk_x(F, (int)(q % F->n)), fk_y(F, (int)(q / F->n)), 0.8); c += m[q]; }
        int k = ln.n / 2; *cx = ln.x[k]; *cy = ln.y[k];
    } else {                    /* an area from the rim: everything past a wavy chord */
        double a = U(0, 2 * M_PI), ca = cos(a), sa = sin(a), d0 = F->R * U(0.15, 0.45), *nz = fk_noise(F, 4, 1.2, 1);
        for (size_t q = 0; q < N; q++) { double x = fk_x(F, (int)(q % F->n)), y = fk_y(F, (int)(q / F->n)); m[q] = x * ca + y * sa > d0 + nz[q] && F->allow[q] && F->free[q] && fk_inside(F, x, y, 0.8); c += m[q]; }
        *cx = (d0 + (F->R - d0) / 2) * ca; *cy = (d0 + (F->R - d0) / 2) * sa;
    }
    if (c * F->res * F->res < 12) return 0;
    *mo = m; return 1;
}
static void g_pattern(Fk *F, const double *p, const char *L, const char *kind) {
    double cx, cy; uint8_t *m; if (!shape_patch(F, U(p[0], p[1]), &cx, &cy, &m)) return;
    fk_and(F, m, F->free); if (fk_count(F, m) < 40) return;
    double b = fk_median(F, m) + p[2], a = fk_axis_angle(F);
#define K(x) (!strcmp(kind, x))
    if (K("herring")) fk_herring(F, m, a, p[3], L, b);
    else if (K("basket")) fk_basket(F, m, a, p[3], L, b, 2);
    else if (K("fan")) fk_fan(F, m, a, p[4], L, b, p[5]);
    else if (K("scales")) fk_scales(F, m, a, p[6], L, b);
    else if (K("tris")) fk_tris(F, m, a, p[6], L, b);
    else if (K("perforated")) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] = b; fk_perforated(F, m, a, L, b); }
    else if (K("corrugated")) fk_corrugated(F, m, a, L, b);
    else if (K("sunburst")) fk_sunburst(F, m, cx, cy, (int)p[7], L, b, p[8]);
    else if (K("voronoi")) fk_voronoi(F, m, (int)(4 * F->R * F->R / (p[9] * p[9])), L, b, 0.2, 0.4, 0.45, 0.35, 0.05);
    else if (K("bond")) fk_bond(F, m, a, p[10], p[11], L, b, 0.5, 0.15, 0.4, 0.4, 0.3, 0);
    else if (K("hex")) fk_hexes(F, m, p[12], L, b, 0.1);
    else if (K("planks")) fk_planks(F, m, a, L, p[11], 60, b);
    else if (K("dots")) {
        size_t N = (size_t)F->n * F->n; double pt = p[13]; int id = fk_mat(F, L);
        for (size_t q = 0; q < N; q++) if (m[q]) { double gx = fm(fk_x(F, (int)(q % F->n)) + pt / 2, pt) - pt / 2, gy = fm(fk_y(F, (int)(q / F->n)) + pt / 2, pt) - pt / 2; F->h[q] = b + (hypot(gx, gy) < 0.48 ? 0.25 : 0); F->kind[q] = (uint8_t)id; }
    }
    /* round-3 patterns */
    else if (K("pinwheel")) fk_pinwheel(F, m, a, p[3], L, b);
    else if (K("hopscotch")) fk_hopscotch(F, m, a, p[3], L, b);
    else if (K("ashlar")) fk_ashlar(F, m, a, p[3], L, b);
    else if (K("stack")) fk_stack(F, m, a, p[10], p[11], L, b);
    else if (K("flemish")) fk_flemish(F, m, a, p[3], L, b);
    else if (K("parquet")) fk_parquet(F, m, a, p[3], L, b);
    else if (K("chevron")) fk_chevron(F, m, a, p[3], L, b);
    else if (K("octdot")) fk_octdot(F, m, a, p[6], L, b);
    else if (K("trihex")) fk_trihex(F, m, a, p[6], L, b);
    else if (K("zigzag")) fk_zigzag_pavers(F, m, a, p[3], L, b);
    else if (K("rings")) fk_rings(F, m, cx, cy, p[8], p[5], L, b);
    else if (K("spiral")) fk_spiral(F, m, cx, cy, p[8], p[5], L, b);
    else if (K("crazy")) fk_crazy(F, m, p[9], L, b);
    else if (K("versailles")) fk_versailles(F, m, a, p[3], L, b);
    else if (K("diamonds")) fk_diamonds(F, m, a, p[6], L, b);
    else if (K("weave")) fk_weave(F, m, a, p[3], L, b);
    else if (K("brickborder")) fk_brickgrid_border(F, m, a, p[3], L, b);
    else if (K("cobblerows")) fk_cobble_rows(F, m, a, p[6], L, b);
    else return;
    /* jointed surfaces break up into the ground at their edges (not sheets: scales, perforated, corrugated, dots) */
    if (!(K("scales") || K("perforated") || K("corrugated") || K("dots"))) fk_break_edges(F, m, 0);
#undef K
    fk_claim(F, m); changed = 1;
}
/* cracks: r0 r1 cell0 cell1 w depth lift whole */
static void g_cracks(Fk *F, const double *p, const char *L) {
    uint8_t *m; double cx, cy;
    if (p[7]) { m = fk_disc(F); fk_and(F, m, F->free); }
    else { if (!fk_patch(F, U(p[0], p[1]), 0.25, &cx, &cy, &m)) return; fk_and(F, m, F->free); }
    fk_poly_cracks(F, m, U(p[2], p[3]), p[4], p[5], L, p[6]); changed = 1;
}
/* rills: w depth branches from_rim n0 n1 */
static void g_rills(Fk *F, const double *p, const char *L) {
    int n = RI(F, p[4], p[5]);
    for (int k = 0; k < n; k++) {
        double a = U(0, 2 * M_PI);
        if (p[3]) fk_rills(F, (F->R - 1) * cos(a), (F->R - 1) * sin(a), F->R * U(0.8, 1.2), p[0], p[1], (int)p[2], L, a + M_PI + U(-0.4, 0.4));
        else fk_rills(F, U(-0.4, 0.4) * F->R, U(-0.4, 0.4) * F->R, F->R * 0.8, p[0], p[1], (int)p[2], L, NAN);
        changed = 1;
    }
}
/* scatter: size0 size1 h0 h1 per r0 r1; s = shape */
static void g_scatter(Fk *F, const double *p, const char *L, const char *shape) {
    double cx, cy; uint8_t *m; if (!fk_patch(F, U(p[5], p[6]), 0.25, &cx, &cy, &m)) return;
    fk_and(F, m, F->free); int c = fk_count(F, m); int n = (int)(c * F->res * F->res / p[4]); if (n < 4) n = 4;
    fk_scatter(F, m, n, p[0], p[1], p[2], p[3], shape, L); changed = 1;
}
/* ring: r0 r1 n0 n1 size dish */
static void g_ring(Fk *F, const double *p, const char *L) {
    double r = U(p[0], p[1]), cx, cy; if (!fk_spot(F, r + p[4], NULL, &cx, &cy)) return;
    fk_ring_of_stones(F, cx, cy, r, fk_int(F, (int)p[2], (int)p[3]), p[4], L, p[5]); changed = 1;
}
/* pits: n0 n1 r0 r1 d0 d1 lip spread */
static void g_pits(Fk *F, const double *p, const char *L) {
    double cx, cy; if (!fk_spot(F, p[7], NULL, &cx, &cy)) { cx = U(-0.4, 0.4) * F->R; cy = U(-0.4, 0.4) * F->R; }
    int n = fk_int(F, (int)p[0], (int)p[1]);
    for (int k = 0; k < n; k++) { double x = cx + fk_normal(F, 0, p[7] / 2), y = cy + fk_normal(F, 0, p[7] / 2); if (fk_inside(F, x, y, 1.2)) fk_pit(F, x, y, U(p[2], p[3]), U(p[4], p[5]), L, p[6]); }
    fk_take(F, cx, cy, p[7]); changed = 1;
}
/* channel: w0 w1 depth caps bend bank; s = profile */
static void g_channel(Fk *F, const double *p, const char *L, const char *prof) {
    FkPts c = fk_curve(F, NAN, U(-0.5, 0.5) * F->R, p[4]); double w = U(p[0], p[1]);
    char pr = prof && prof[0] == 'v' ? 'v' : prof && prof[0] == 'u' ? 'u' : 'f';
    fk_cut_line(F, c, w, p[2], L, pr, NULL);
    double *arc, *d = fk_dist_to(F, c, w / 2 + 1.5, &arc); size_t N = (size_t)F->n * F->n; char cv[96]; snprintf(cv, sizeof cv, "%s cover", L); int cid = fk_mat(F, cv);
    for (size_t q = 0; q < N; q++) {
        if (!(d[q] < w / 2 + 1.0)) continue;
        if (p[5] && d[q] > w / 2) F->h[q] += p[5];
        if (p[3] && d[q] < w / 2 + 0.9 && fm(arc[q], 9) < 4 && F->allow[q]) { if (F->h[q] < 0.2) F->h[q] = 0.2; F->kind[q] = (uint8_t)cid; }
        F->free[q] = 0;
    }
    changed = 1;
}
/* glyphring: r0 r1 spokes0 spokes1 */
static void g_glyphring(Fk *F, const double *p, const char *L) {
    double r = U(p[0], p[1]), cx, cy; if (!fk_spot(F, r + 0.6, NULL, &cx, &cy)) return;
    fk_glyph_ring(F, cx, cy, r, 0.4, 0.35, L, RI(F, p[2], p[3])); fk_take(F, cx, cy, r + 0.6); changed = 1;
}
/* tubes: n0 n1 dia0 dia1 len0 len1 sink from_point */
static void g_tubes(Fk *F, const double *p, const char *L) {
    double cx = 0, cy = 0; int pt = p[7] != 0 && fk_spot(F, 2, NULL, &cx, &cy);
    int n = RI(F, p[0], p[1]);
    for (int k = 0; k < n; k++) {
        double sx = pt ? cx : U(-0.6, 0.6) * F->R, sy = pt ? cy : U(-0.6, 0.6) * F->R;
        fk_tube(F, fk_walk(F, sx, sy, U(p[4], p[5]), 0.4, 0.3, NAN), U(p[2], p[3]), L, p[6]); changed = 1;
    }
}
/* prints: step size0 size1 depth pair */
static void g_prints(Fk *F, const double *p, const char *L) { fk_trail(F, p[0], p[1], p[2], p[3], L, (int)p[4]); changed = 1; }
/* slab: L0 L1 W0 W1 rise tilt lines crack frame n0 n1 round */
static void g_slab(Fk *F, const double *p, const char *L) {
    int n = RI(F, p[9], p[10]), id = fk_mat(F, L);
    for (int k = 0; k < n; k++) {
        double l = U(p[0], p[1]), w = U(p[2], p[3]), cx, cy; if (!fk_spot(F, fmax(l, w) / 2 * 0.9, NULL, &cx, &cy)) break;
        double a = fk_axis_angle(F), ca = cos(a), sa = sin(a), co = U(-1, 1); FkWin W = fk_win(F, cx, cy, fmax(l, w) / 2 + 1); double b = fk_win_median(F, W);
        int lines = (int)p[6];
        for (int j = W.j0; j < W.j1; j++) for (int i = W.i0; i < W.i1; i++) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
            double eu = u / (l / 2), ev = v / (w / 2); int in = p[11] ? eu * eu + ev * ev < 1 : fabs(u) < l / 2 && fabs(v) < w / 2;
            if (!in) continue;
            double z = b + p[4] + p[5] * v, edge = p[11] ? hypot(eu, ev) : fmax(fabs(eu), fabs(ev));
            if (p[8] && fabs(edge - 0.82) < 0.3 / fmax(l, w)) z -= 0.3;
            for (int t = 0; t < lines; t++) { double yy = -w / 2 + w * (t + 1) / (lines + 1); if (fabs(v - yy) < 0.17 && fabs(u) < l / 2 - 1) z -= 0.3; }
            if (p[7] && fabs(u - 0.5 * v + co) < 0.2) z -= 0.4;
            F->h[q] = z; F->kind[q] = (uint8_t)id;
        }
        fk_take(F, cx, cy, fmax(l, w) / 2); changed = 1;
    }
}
/* steps: n0 n1 tread0 tread1 rise */
static void g_steps(Fk *F, const double *p, const char *L) {
    /* rule: a step edge never runs under the miniature: it sits in the outer part of the base (>= 0.5 R from the centre),
       with at most two low steps on small bases; board steps get planks, metal (gantry/bulkhead) steps get tread plate */
    double a = U(0, 2 * M_PI), off = U(0.5, 0.62) * F->R, ca = cos(a), sa = sin(a); int k = RI(F, p[0], p[1]); double t = U(p[2], p[3]);
    double rise = fmin(p[4], 0.45); if (F->R < 20 && k > 2) k = 2; while (k > 1 && off + (k - 1) * t > F->R - 1.5) k--;
    size_t N = (size_t)F->n * F->n; int id = fk_mat(F, L);
    int board = strstr(L, "board") || strstr(L, "plank") || strstr(L, "duck"), metal = strstr(L, "gantry") || strstr(L, "bulkhead") || strstr(L, "deck");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q]) continue;
        double u = fk_x(F, (int)(q % F->n)) * ca + fk_y(F, (int)(q / F->n)) * sa - off;
        for (int s = 0; s < k; s++) if (u > s * t && F->h[q] < rise * (s + 1)) F->h[q] = rise * (s + 1);
        if (u > 0) F->kind[q] = (uint8_t)id;
        if (u > -0.3) F->free[q] = 0;
    }
    if (board || metal) for (int s = 0; s < k; s++) {
        size_t mk = fk_scratch_mark(F); uint8_t *m = fk_mask(F); double *h0 = fk_field(F, 0); int c = 0;
        for (size_t q = 0; q < N; q++) { if (!F->allow[q]) continue; double u = fk_x(F, (int)(q % F->n)) * ca + fk_y(F, (int)(q / F->n)) * sa - off;
            if (u > s * t + 0.35 && (s == k - 1 || u < (s + 1) * t - 0.35)) { m[q] = 1; c++; h0[q] = F->h[q]; } }
        if (c > 20) {
            double *keep = fk_field(F, 0); for (size_t q = 0; q < N; q++) if (m[q]) { keep[q] = F->h[q]; F->h[q] = 0; }
            if (board) fk_planks(F, m, a + M_PI / 2, L, U(1.3, 1.6), U(5, 8), 0.0);
            else fk_plates(F, m, a, 4.0, 6.0, L, 0.0, 1, 1);
            for (size_t q = 0; q < N; q++) if (m[q]) { F->h[q] = keep[q] + fmin(F->h[q], 0.25); F->kind[q] = (uint8_t)id; }
        }
        (void)h0; fk_scratch_reset(F, mk);
    }
    changed = 1;
}
/* band: w0 w1 bend; s = motif */
static void g_band(Fk *F, const double *p, const char *L, const char *motif) {
    FkPts c = fk_curve(F, NAN, U(-0.4, 0.4) * F->R, p[2]); double ww = U(p[0], p[1]) / 2, *arc, *d = fk_dist_to(F, c, ww + 0.5, &arc);
    size_t N = (size_t)F->n * F->n, mk = fk_scratch_mark(F); uint8_t *band = fk_mask(F);
    for (size_t q = 0; q < N; q++) band[q] = d[q] < ww && F->allow[q];
    double b = fk_median(F, band) + 0.15; fk_scratch_reset(F, mk); band = fk_mask(F);
    int id = fk_mat(F, L);
    for (size_t q = 0; q < N; q++) {
        if (!(d[q] < ww + 0.3)) continue;
        double s = arc[q], dd = d[q]; int on;
        if (fabs(dd - ww) < 0.17) { F->h[q] -= 0.35; continue; }
        if (dd >= ww || !F->allow[q]) continue;
        F->h[q] = b;
        if (!strcmp(motif, "stripes")) on = fm(s + dd, 3.6) < 1.8;
        else if (!strcmp(motif, "bars")) on = fm(s, 3.6) < 1.8;
        else if (!strcmp(motif, "dashes")) on = dd < 0.6 && fm(s, 5) < 2.8;
        else if (!strcmp(motif, "zigzag")) on = fabs(dd - (ww - 0.9) * (2 * fabs(fm(s / 3, 1) - 0.5) * 2 - 1)) < 0.5;
        else if (!strcmp(motif, "dots")) on = hypot(fm(s + 1.25, 2.5) - 1.25, dd) < 0.55;
        else if (!strcmp(motif, "chevron")) on = fabs(fm(s + dd, 3.0) - 1.5) < 0.5;
        else on = dd < 0.5;
        if (on && dd < ww - 0.4) F->h[q] = b + 0.25;
        F->kind[q] = (uint8_t)id; F->free[q] = 0;
    }
    changed = 1;
}
/* dip: r0 r1 depth ellipse */
static void g_dip(Fk *F, const double *p, const char *L) {
    double r = U(p[0], p[1]), cx, cy; if (!fk_spot(F, r, NULL, &cx, &cy)) return;
    double a = U(0, M_PI), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, r * p[3] + 0.5); int id = fk_mat(F, L);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca, e = (u / (r * p[3])) * (u / (r * p[3])) + (v / r) * (v / r);
        if (e < 1) { F->h[q] -= p[2] * (1 - e); F->kind[q] = (uint8_t)id; }
    }
    fk_take(F, cx, cy, r); changed = 1;
}
/* pool: r0 r1 depth rim n0 n1 */
static void g_pool(Fk *F, const double *p, const char *L) {
    int n = RI(F, p[4], p[5]);
    for (int k = 0; k < n; k++) {
        double cx, cy; uint8_t *m; if (!fk_patch(F, U(p[0], p[1]), 0.3, &cx, &cy, &m)) break;
        if (p[3]) {
            size_t N = (size_t)F->n * F->n; uint8_t *inv = fk_mask(F); for (size_t q = 0; q < N; q++) inv[q] = !m[q];
            double *e = fk_edt(F, inv, NULL); for (size_t q = 0; q < N; q++) if (!m[q] && e[q] < 1.0 && F->allow[q]) F->h[q] += p[3];
        }
        fk_pool(F, m, p[2], L, 1, fk_median(F, m) - p[2]); changed = 1;
    }
}
/* domes: n0 n1 r0 r1 h0 h1 spread split */
static void g_domes(Fk *F, const double *p, const char *L) {
    double cx, cy; if (!fk_spot(F, p[6], NULL, &cx, &cy)) return;
    int n = fk_int(F, (int)p[0], (int)p[1]); int id = fk_mat(F, L);
    for (int k = 0; k < n; k++) {
        double x = cx + fk_normal(F, 0, p[6] / 2), y = cy + fk_normal(F, 0, p[6] / 2), r = U(p[2], p[3]);
        if (!fk_inside(F, x, y, r + 0.5)) continue;
        FkWin w = fk_win(F, x, y, r + 0.3); double b = fk_win_median(F, w), hh = U(p[4], p[5]);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); double dx = fk_x(F, i) - x, d = hypot(dx, fk_y(F, j) - y); if (d >= r) continue;
            double top = b + hh * sqrt(1 - (d / r) * (d / r)); if (p[7] && d < r * 0.9 && fabs(dx) < 0.17) top -= 0.25;
            if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
        }
        changed = 1;
    }
    fk_take(F, cx, cy, p[6] + 1);
}
/* ridges: pitch0 pitch1 w h r0 r1 wave */
static void g_ridges(Fk *F, const double *p, const char *L) {
    double cx, cy; uint8_t *m; if (!fk_patch(F, U(p[4], p[5]), 0.25, &cx, &cy, &m)) return;
    fk_and(F, m, F->free); double a = fk_axis_angle(F), ca = cos(a), sa = sin(a), pt = U(p[0], p[1]); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, L);
    for (size_t q = 0; q < N; q++) if (m[q]) {
        double x = fk_x(F, (int)(q % F->n)), y = fk_y(F, (int)(q / F->n)), u = x * ca + y * sa, v = -x * sa + y * ca, k = fabs(fm(u + p[6] * sin(v * 0.5) + pt / 2, pt) - pt / 2);
        if (k < p[2] / 2) { F->h[q] += p[3] * sqrt(fmax(0, 1 - (2 * k / p[2]) * (2 * k / p[2]))); F->kind[q] = (uint8_t)id; }
    }
    changed = 1;
}
/* stones_line: size0 size1 gap rise zig */
static void g_stones_line(Fk *F, const double *p, const char *L) {
    FkPts c = fk_curve(F, NAN, 0, 1.0); double len = fk_pts_length(c), s = 0; int k = 0;
    while (s < len) {
        double x, y; int kk; fk_pts_at(c, s, &x, &y, &kk); double nx, ny; fk_pts_normal(c, kk, &nx, &ny); double r = U(p[0], p[1]), z = k % 2 ? p[4] : -p[4];
        x += nx * z; y += ny * z;
        if (fk_inside(F, x, y, r + 0.6)) {
            size_t mk = fk_scratch_mark(F); uint8_t *m = fk_blob(F, x, y, r, 0.2, 3); fk_and(F, m, F->free);
            if (fk_count(F, m)) { double b = fk_median(F, m) + p[3]; size_t N = (size_t)F->n * F->n; int id = fk_mat(F, L); for (size_t q = 0; q < N; q++) if (m[q]) { F->h[q] = b; F->kind[q] = (uint8_t)id; F->free[q] = 0; } changed = 1; }
            fk_scratch_reset(F, mk);
        }
        s += 2 * r + p[2]; k++;
    }
}
/* boards: w0 w1 pitch0 pitch1 rise bend */
static void g_boards(Fk *F, const double *p, const char *L) {
    FkPts c = fk_curve(F, NAN, U(-0.4, 0.4) * F->R, p[5]); double ww = U(p[0], p[1]) / 2, *arc, *d = fk_dist_to(F, c, ww + 0.2, &arc), pt = U(p[2], p[3]); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, L);
    for (size_t q = 0; q < N; q++) if (d[q] < ww && F->allow[q]) {
        double k = fm(arc[q], pt); F->h[q] = p[4]; if (k < 0.35) F->h[q] = p[4] - 0.4; if (fabs(k - pt * 0.55) < 0.12) F->h[q] = p[4] - 0.15;
        F->kind[q] = (uint8_t)id; F->free[q] = 0;
    }
    changed = 1;
}
/* rails: gauge0 gauge1 rail sleepers */
static void g_rails(Fk *F, const double *p, const char *L) {
    (void)L; FkPts c = fk_curve(F, NAN, 0, 1.0); double g = U(p[0], p[1]);
    fk_track(F, c, g, p[2], 0.6, 1.6, U(p[0], p[1]) + 3, 0.3, 3.2, (int)p[3]); changed = 1;
}
/* impact: r0 r1 rays0 rays1 len0 len1 */
static void g_impact(Fk *F, const double *p, const char *L) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) { cx = U(-0.4, 0.4) * F->R; cy = U(-0.4, 0.4) * F->R; }
    fk_pit(F, cx, cy, U(p[0], p[1]), 0.6, L, 0.2); int n = fk_int(F, (int)p[2], (int)p[3]); char cr[96]; snprintf(cr, sizeof cr, "%s crack", L);
    for (int k = 0; k < n; k++) { double a = U(0, 2 * M_PI); fk_cut_line(F, fk_walk(F, cx + 1.3 * cos(a), cy + 1.3 * sin(a), U(p[4], p[5]), 0.4, 0.25, a), 0.35, 0.35, cr, 'v', NULL); }
    fk_take(F, cx, cy, 3); changed = 1;
}
/* drawing: r0 r1; s = star cross arrow spiral triangle eye */
static void g_drawing(Fk *F, const double *p, const char *L, const char *kind) {
    double r = fmin(U(p[0], p[1]), F->R - 2), cx, cy; if (!fk_spot(F, r, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    double a0 = U(0, 6.3);
    if (!strcmp(kind, "cross")) { for (int k = 0; k < 2; k++) { double t = a0 + k * M_PI / 2; fk_cut_line(F, fk_line(F, cx - r * cos(t), cy - r * sin(t), cx + r * cos(t), cy + r * sin(t), 30), 0.45, 0.35, L, 'v', NULL); } }
    else if (!strcmp(kind, "arrow")) {
        double dx = cos(a0), dy = sin(a0), nx = -dy, ny = dx; fk_cut_line(F, fk_line(F, cx - r * dx, cy - r * dy, cx + r * dx, cy + r * dy, 30), 0.45, 0.35, L, 'v', NULL);
        for (int s = -1; s <= 1; s += 2) fk_cut_line(F, fk_line(F, cx + r * dx, cy + r * dy, cx + r * dx - 2.5 * dx + s * 2 * nx, cy + r * dy - 2.5 * dy + s * 2 * ny, 10), 0.45, 0.35, L, 'v', NULL);
    } else if (!strcmp(kind, "spiral")) {
        int n = 150; FkPts P = fk_pts(F, n);
        for (int k = 0; k < n; k++) { double t = 2 * M_PI * 2.5 * k / (n - 1), rad = 0.8 + (double)k / (n - 1) * (r - 0.8); P.x[k] = cx + rad * cos(t + a0); P.y[k] = cy + rad * sin(t + a0); }
        fk_cut_line(F, P, 0.4, 0.35, L, 'v', NULL);
    } else if (!strcmp(kind, "eye")) {
        for (int s = -1; s <= 1; s += 2) { FkPts P = fk_pts(F, 30); for (int k = 0; k < 30; k++) { double t = -1 + 2.0 * k / 29; P.x[k] = cx + t * r; P.y[k] = cy + s * r * 0.45 * (1 - t * t); } fk_cut_line(F, P, 0.4, 0.35, L, 'v', NULL); }
        fk_pit(F, cx, cy, r * 0.25, 0.4, L, 0);
    } else if (!strcmp(kind, "gearmark")) {          /* a cog ring with a skull in it */
        int teeth = 8, n = teeth * 24; FkPts P = fk_pts(F, n + 1);
        for (int k = 0; k <= n; k++) { double t = a0 + 2 * M_PI * k / n, ph = fmod(k, 24) / 24.0, rad = ph < 0.5 ? r : r * 0.8; P.x[k] = cx + rad * cos(t); P.y[k] = cy + rad * sin(t); }
        fk_cut_line(F, P, 0.5, 0.35, L, 'v', NULL);
        double sr = r * 0.45, ux = cos(a0 + M_PI / 2), uy = sin(a0 + M_PI / 2), vx = -uy, vy = ux; FkPts D = fk_pts(F, 40);
        for (int k = 0; k < 40; k++) { double t = M_PI * k / 39; D.x[k] = cx + sr * (cos(t) * vx + sin(t) * ux) + 0.1 * r * ux; D.y[k] = cy + sr * (cos(t) * vy + sin(t) * uy) + 0.1 * r * uy; }
        fk_cut_line(F, D, 0.5, 0.35, L, 'v', NULL);
        fk_cut_line(F, fk_line(F, cx - sr * 0.6 * vx - 0.35 * r * ux, cy - sr * 0.6 * vy - 0.35 * r * uy, cx + sr * 0.6 * vx - 0.35 * r * ux, cy + sr * 0.6 * vy - 0.35 * r * uy, 12), 0.5, 0.3, L, 'v', NULL);
        for (int e = -1; e <= 1; e += 2) fk_pit(F, cx + e * sr * 0.42 * vx + 0.05 * r * ux, cy + e * sr * 0.42 * vy + 0.05 * r * uy, 0.6, 0.35, L, 0);
    } else if (!strcmp(kind, "seal")) {             /* a wax seal: ring, inner ring and two ribbon tails */
        FkPts P = fk_pts(F, 61), Q = fk_pts(F, 61);
        for (int k = 0; k <= 60; k++) { double t = 2 * M_PI * k / 60; P.x[k] = cx + r * 0.55 * cos(t); P.y[k] = cy + r * 0.55 * sin(t); Q.x[k] = cx + r * 0.3 * cos(t); Q.y[k] = cy + r * 0.3 * sin(t); }
        fk_cut_line(F, P, 0.5, 0.35, L, 'v', NULL); fk_cut_line(F, Q, 0.5, 0.3, L, 'v', NULL);
        for (int e = -1; e <= 1; e += 2) { double t = a0 + e * 0.35; fk_cut_line(F, fk_line(F, cx + 0.6 * r * cos(t), cy + 0.6 * r * sin(t), cx + r * cos(t + e * 0.15), cy + r * sin(t + e * 0.15), 10), 0.6, 0.3, L, 'u', NULL); }
    } else {          /* star (5 points, every second joined) or triangle */
        int tri = !strcmp(kind, "triangle"), n = tri ? 3 : 5, stepk = tri ? 1 : 2; FkPts P = fk_pts(F, 20 * n);
        for (int k = 0; k < n; k++) {
            double t0 = a0 + 2 * M_PI * k * stepk / n, t1 = a0 + 2 * M_PI * (k + 1) * stepk / n;
            for (int m = 0; m < 20; m++) { double f = m / 19.0; P.x[20 * k + m] = cx + r * ((1 - f) * cos(t0) + f * cos(t1)); P.y[20 * k + m] = cy + r * ((1 - f) * sin(t0) + f * sin(t1)); }
        }
        fk_cut_line(F, P, 0.4, 0.35, L, 'v', NULL);
    }
    fk_take(F, cx, cy, r); changed = 1;
}
/* rivets: pitch ring r0 r1 */
static void g_rivets(Fk *F, const double *p, const char *L) {
    int id = fk_mat(F, L);
    if (p[1]) {
        double r = U(p[2], p[3]), cx, cy; if (!fk_spot(F, r + 0.5, NULL, &cx, &cy)) return;
        int n = (int)(2 * M_PI * r / p[0]);
        for (int k = 0; k < n; k++) { double x = cx + r * cos(2 * M_PI * k / n), y = cy + r * sin(2 * M_PI * k / n); FkWin w = fk_win(F, x, y, 0.8); double t = fk_win_median(F, w) + 0.3;
            for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) { size_t q = fk_ix(F, i, j); if (hypot(fk_x(F, i) - x, fk_y(F, j) - y) < 0.5 && t > F->h[q]) { F->h[q] = t; F->kind[q] = (uint8_t)id; } } }
        fk_take(F, cx, cy, r + 0.5);
    } else {
        FkPts c = fk_curve(F, NAN, 0, 0); char sm[96]; snprintf(sm, sizeof sm, "%s seam", L); fk_cut_line(F, c, 0.35, 0.35, sm, 'v', NULL);
        double nx, ny; fk_pts_normal(c, 0, &nx, &ny); double len = fk_pts_length(c);
        for (double s = 0; s < len; s += p[0]) { double x, y; int kk; fk_pts_at(c, s, &x, &y, &kk); x += nx; y += ny; if (!fk_inside(F, x, y, 1)) continue;
            FkWin w = fk_win(F, x, y, 0.8); double t = fk_win_median(F, w) + 0.3;
            for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) { size_t q = fk_ix(F, i, j); if (hypot(fk_x(F, i) - x, fk_y(F, j) - y) < 0.5 && t > F->h[q]) { F->h[q] = t; F->kind[q] = (uint8_t)id; } } }
    }
    changed = 1;
}
/* crater: r0 r1 depth rim */
static void g_crater(Fk *F, const double *p, const char *L) {
    double r = U(p[0], p[1]), cx, cy; if (!fk_spot(F, r * 1.2, NULL, &cx, &cy)) return;
    FkWin w = fk_win(F, cx, cy, r * 1.5); double b = fk_win_median(F, w); int id = fk_mat(F, L);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d < r) F->h[q] = b - p[2] * (1 - (d / r) * (d / r));
        else if (d < r * 1.35) { double t = b + p[3] * (1 - (d - r) / (r * 0.35)); if (t > F->h[q]) F->h[q] = t; }
        if (d < r * 1.35) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r * 1.35); changed = 1;
}
/* fissure: len0 len1 w0 w1 depth lip */
static void g_fissure(Fk *F, const double *p, const char *L) {
    double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) { cx = U(-0.3, 0.3) * F->R; cy = U(-0.3, 0.3) * F->R; }
    FkPts c = fk_walk(F, cx, cy, U(p[0], p[1]), 0.6, 0.6, NAN); double ww = U(p[2], p[3]) / 2, *d = fk_dist_to(F, c, ww + 1.2, NULL); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, L);
    for (size_t q = 0; q < N; q++) {
        if (d[q] < ww) F->h[q] -= p[4]; else if (d[q] < ww + 0.9) F->h[q] += p[5] * (1 - (d[q] - ww) / 0.9);
        if (d[q] < ww + 0.9) F->kind[q] = (uint8_t)id; if (d[q] < ww + 1) F->free[q] = 0;
    }
    changed = 1;
}
/* tiles_inlay: cells0 cells1 s0 s1 */
static void g_tiles_inlay(Fk *F, const double *p, const char *L) {
    int k = RI(F, p[0], p[1]); double t = U(p[2], p[3]), half = k * t / 2 + 0.6, cx, cy; if (!fk_spot(F, half, NULL, &cx, &cy)) return;
    double a = fk_axis_angle(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, half * 1.5); double b = fk_win_median(F, w); int id = fk_mat(F, L);
    for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
        if (!(fabs(u) < half && fabs(v) < half)) continue;
        double z = b + 0.1; int inner = fabs(u) < k * t / 2 && fabs(v) < k * t / 2;
        if (inner) {
            double cu = floor((u + k * t / 2) / t), cv = floor((v + k * t / 2) / t), gx = fabs(fm(u + k * t / 2, t) - t / 2), gy = fabs(fm(v + k * t / 2, t) - t / 2);
            if (fmax(gx, gy) < t / 2 - 0.2) z = b + 0.1 + 0.25 * (fmod(cu + cv, 2) == 0); else z = b - 0.25;
        }
        F->h[q] = z; F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, half); changed = 1;
}
/* worn_path: w0 w1 depth bend */
static void g_worn_path(Fk *F, const double *p, const char *L) {
    FkPts c = fk_curve(F, NAN, 0, p[3]); double ww = U(p[0], p[1]) / 2, *d = fk_dist_to(F, c, ww + 0.2, NULL); size_t N = (size_t)F->n * F->n;
    size_t mk = fk_scratch_mark(F); uint8_t *m = fk_mask(F); for (size_t q = 0; q < N; q++) m[q] = d[q] < ww && F->allow[q];
    double med = fk_median(F, m); fk_scratch_reset(F, mk); int id = fk_mat(F, L);
    for (size_t q = 0; q < N; q++) if (d[q] < ww && F->allow[q]) {
        F->h[q] -= p[2] * fmax(0, 1 - (d[q] / ww) * (d[q] / ww)); F->h[q] = F->h[q] * 0.6 + med * 0.4;
        if (d[q] < ww * 0.7) F->kind[q] = (uint8_t)id;
    }
    changed = 1;
}
/* ledge: rise0 rise1 rough */
static void g_ledge(Fk *F, const double *p, const char *L) {
    double a = U(0, 2 * M_PI), off = U(0.55, 0.7) * F->R, ca = cos(a), sa = sin(a), r = fmin(U(p[0], p[1]), 0.8), *nz = p[2] ? fk_noise(F, 3, 1.0, 2) : NULL; size_t N = (size_t)F->n * F->n; int id = fk_mat(F, L);
    for (size_t q = 0; q < N; q++) if (F->allow[q]) {
        double u = fk_x(F, (int)(q % F->n)) * ca + fk_y(F, (int)(q / F->n)) * sa - off + (nz ? nz[q] : 0);
        if (u > 0) { F->h[q] += r; F->kind[q] = (uint8_t)id; } else if (u > -0.6) F->h[q] += r * (u + 0.6) / 0.6 * 0.5;
    }
    if (strstr(L, "ishigaki") || strstr(L, "plinth") || strstr(L, "stone")) {     /* a stone ledge shows its blocks */
        size_t mk = fk_scratch_mark(F); uint8_t *m = fk_mask(F); double *keep = fk_field(F, 0); int c = 0;
        for (size_t q = 0; q < N; q++) if (F->allow[q] && F->kind[q] == id) { m[q] = 1; keep[q] = F->h[q]; F->h[q] = 0; c++; }
        if (c > 20) { fk_crazy(F, m, U(2.6, 3.4), L, 0.0); for (size_t q = 0; q < N; q++) if (m[q]) { F->h[q] = keep[q] + fmin(F->h[q], 0.2); F->kind[q] = (uint8_t)id; } }
        else for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] = keep[q];
        fk_scratch_reset(F, mk);
    }
    changed = 1;
}

const char *fkg_run(Fk *F, const FkGen *g) {
    changed = 0; const double *p = g->p; const char *L = g->label;
    switch (g->gen) {
    case G_LID: g_lid(F, p, L); break;
    case G_GRATE: g_grate(F, p, L); break;
    case G_PATTERN: g_pattern(F, p, L, g->s); break;
    case G_CRACKS: g_cracks(F, p, L); break;
    case G_RILLS: g_rills(F, p, L); break;
    case G_SCATTER: g_scatter(F, p, L, g->s); break;
    case G_RING: g_ring(F, p, L); break;
    case G_PITS: g_pits(F, p, L); break;
    case G_CHANNEL: g_channel(F, p, L, g->s); break;
    case G_GLYPHRING: g_glyphring(F, p, L); break;
    case G_TUBES: g_tubes(F, p, L); break;
    case G_PRINTS: g_prints(F, p, L); break;
    case G_SLAB: g_slab(F, p, L); break;
    case G_STEPS: g_steps(F, p, L); break;
    case G_BAND: g_band(F, p, L, g->s); break;
    case G_DIP: g_dip(F, p, L); break;
    case G_POOL: g_pool(F, p, L); break;
    case G_DOMES: g_domes(F, p, L); break;
    case G_RIDGES: g_ridges(F, p, L); break;
    case G_STONES_LINE: g_stones_line(F, p, L); break;
    case G_BOARDS: g_boards(F, p, L); break;
    case G_RAILS: g_rails(F, p, L); break;
    case G_IMPACT: g_impact(F, p, L); break;
    case G_DRAWING: g_drawing(F, p, L, g->s); break;
    case G_RIVETS: g_rivets(F, p, L); break;
    case G_CRATER: g_crater(F, p, L); break;
    case G_FISSURE: g_fissure(F, p, L); break;
    case G_TILES_INLAY: g_tiles_inlay(F, p, L); break;
    case G_WORN_PATH: g_worn_path(F, p, L); break;
    case G_LEDGE: g_ledge(F, p, L); break;
    default: break;
    }
    return changed ? L : NULL;
}
