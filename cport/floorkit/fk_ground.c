/* fk_ground.c - the ground every base stands on (ported from the Python texture pass, to the v3 print rules).
   Every style gets its own ground over ALL open floor: natural ground (packed earth, rock, mud, sand, snow, ash,
   leaf litter, turf, flesh, resin) or laid floor (flagstones, paving, cobbles, deck plates), often two of them in
   zones with a broken edge between. It runs after the details, around them: a detail keeps its own surface and the
   ground fades in over a short apron next to it.
   Print rules (0.4 mm nozzle): raised grains >= 1.0 mm across and 0.2-0.5 mm tall; cut lines >= 0.5 mm wide and
   no deeper than 0.8 x width; pits >= 1.2 mm across; facet steps <= 0.18 mm (a layer or two). */
#include "fk.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef struct { int n; int *q; } Cells;
static Cells cells_of(Fk *F, const uint8_t *m) {
    size_t N = (size_t)F->n * F->n; Cells c = { 0, NULL }; int cnt = 0;
    for (size_t q = 0; q < N; q++) cnt += m[q] != 0;
    c.q = (int *)fk_alloc(F, sizeof(int) * (size_t)(cnt + 1));
    for (size_t q = 0; q < N; q++) if (m[q]) c.q[c.n++] = (int)q;
    return c;
}
static double area_of(Fk *F, Cells c) { return c.n * F->res * F->res; }
static int count_for(Fk *F, Cells c, double per100) {      /* Poisson-ish: mean +- 15% */
    double mu = per100 * area_of(F, c) / 100.0; return (int)floor(mu * fk_uniform(F, 0.85, 1.15) + fk_uniform(F, 0, 1));
}
static void at(Fk *F, Cells c, double *x, double *y, size_t *q0) {
    int q = c.q[fk_int(F, 0, c.n)]; *q0 = (size_t)q; *x = fk_x(F, q % F->n); *y = fk_y(F, q / F->n);
}

/* jointless facets: the ground broken into small flat facets with tiny steps and tilts (crushed earth, worn rock) */
static void g_facets(Fk *F, const uint8_t *m, double c0, double c1, double s0, double s1, double t0, double t1) {
    size_t mk = fk_scratch_mark(F); double cell = fk_uniform(F, c0, c1), step = fk_uniform(F, s0, s1), tilt = fk_uniform(F, t0, t1);
    int g = (int)ceil(2 * F->R / cell) + 3; size_t G = (size_t)g * g;
    double *sx = (double *)fk_alloc(F, sizeof(double) * G), *sy = (double *)fk_alloc(F, sizeof(double) * G);
    double *dz = (double *)fk_alloc(F, sizeof(double) * G), *tx = (double *)fk_alloc(F, sizeof(double) * G), *ty = (double *)fk_alloc(F, sizeof(double) * G);
    for (int b = 0; b < g; b++) for (int a = 0; a < g; a++) {
        size_t k = (size_t)b * g + a; sx[k] = -F->R - cell + (a + fk_uniform(F, 0.1, 0.9)) * cell; sy[k] = -F->R - cell + (b + fk_uniform(F, 0.1, 0.9)) * cell;
        dz[k] = fk_uniform(F, -1, 1) * step; tx[k] = fk_uniform(F, -1, 1) * tilt; ty[k] = fk_uniform(F, -1, 1) * tilt;
    }
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j); int a0 = (int)((x + F->R + cell) / cell), b0 = (int)((y + F->R + cell) / cell);
        double best = 1e30; size_t bk = 0;
        for (int b = b0 - 1; b <= b0 + 1; b++) for (int a = a0 - 1; a <= a0 + 1; a++) {
            if (a < 0 || b < 0 || a >= g || b >= g) continue; size_t k = (size_t)b * g + a;
            double d = (x - sx[k]) * (x - sx[k]) + (y - sy[k]) * (y - sy[k]); if (d < best) { best = d; bk = k; }
        }
        F->h[q] += dz[bk] + tx[bk] * (x - sx[bk]) + ty[bk] * (y - sy[bk]);
    }
    fk_scratch_reset(F, mk);
}

/* gentle undulation (no edges): lumps about 3 mm across, +-amp; prints as a soft uneven ground */
static _Thread_local const double *und;    /* one undulation field per base, shared by all its zones (no seam between them) */
static void g_undulate(Fk *F, const uint8_t *m, double amp) {
    size_t N = (size_t)F->n * F->n; if (!und) return;
    for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] += amp * und[q];
}

/* raised grains: round (sides 0) or angular chips (3-6 sides), with a flat chamfered top and a slight tilt */
static void g_grains(Fk *F, const uint8_t *m, double per100, double r0, double r1, double h0, double h1, int s0, int s1, const char *name) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100), id = fk_mat(F, name);
    for (int k = 0; k < n; k++) {
        double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0);
        double rr = fk_uniform(F, r0, r1), hh = fk_uniform(F, h0, h1), rot = fk_uniform(F, 0, 2 * M_PI), base = F->h[q0];
        int sides = s1 > 0 ? fk_int(F, s0, s1 + 1) : 0; double gx = fk_uniform(F, -0.12, 0.12), gy = fk_uniform(F, -0.12, 0.12), el = fk_uniform(F, 0.75, 1.0);
        FkWin w = fk_win(F, cx, cy, rr * 1.1);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); if (!m[q]) continue;
            double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * cos(rot) + Y * sin(rot), v = (-X * sin(rot) + Y * cos(rot)) / el;
            double rad = rr;
            if (sides) { double a = atan2(v, u), seg = 2 * M_PI / sides; rad = rr * cos(M_PI / sides) / cos(fmod(a + 4 * M_PI, seg) - M_PI / sides); }
            double d = hypot(u, v) / rad; if (d >= 1) continue;
            double t = (1 - d) / 0.35; if (t > 1) t = 1; double top = base + hh * t + gx * X + gy * Y;
            if (top > F->h[q]) { F->h[q] = top; if (d < 0.85) F->kind[q] = (uint8_t)id; }
        }
    }
    fk_scratch_reset(F, mk);
}

/* little round pits (bubbles, pocks, hoof prints): >= 1.2 mm across */
static void g_pits(Fk *F, const uint8_t *m, double per100, double r0, double r1, double d0, double d1, double lip, const char *name) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100);
    for (int k = 0; k < n; k++) { double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0); fk_pit(F, cx, cy, fmax(0.6, fk_uniform(F, r0, r1)), fk_uniform(F, d0, d1), name, lip); }
    fk_scratch_reset(F, mk);
}

/* short wandering cracks, kept inside the mask */
static void g_cracks(Fk *F, const uint8_t *m, double per100, double l0, double l1, double depth) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100);
    for (int k = 0; k < n; k++) {
        double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0); size_t m2 = fk_scratch_mark(F);
        FkPts p = fk_walk(F, cx, cy, fk_uniform(F, l0, l1), 0.3, 0.5, NAN);
        fk_cut_line(F, p, fk_uniform(F, 0.5, 0.6), depth, "crack", 'v', m);
        fk_scratch_reset(F, m2);
    }
    fk_scratch_reset(F, mk);
}

/* soft raised cushions: grass tussocks, moss clumps, flesh nodules (rounded, lobed top) */
static void g_tussocks(Fk *F, const uint8_t *m, double per100, double r0, double r1, double h0, double h1, int lobes, const char *name) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100), id = fk_mat(F, name);
    for (int k = 0; k < n; k++) {
        double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0);
        double rr = fk_uniform(F, r0, r1), hh = fk_uniform(F, h0, h1), ph = fk_uniform(F, 0, 6.3), base = F->h[q0];
        FkWin w = fk_win(F, cx, cy, rr);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); if (!m[q]) continue;
            double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, a = atan2(Y, X), d = hypot(X, Y) / (rr * (lobes ? 0.88 + 0.12 * cos(lobes * a + ph) : 1));
            if (d >= 1) continue;
            double top = base + hh * sqrt(1 - d * d) * (lobes ? 0.85 + 0.15 * cos(lobes * a + ph) : 1);
            if (top > F->h[q]) { F->h[q] = top; if (d < 0.8) F->kind[q] = (uint8_t)id; }
        }
    }
    fk_scratch_reset(F, mk);
}

/* flat things lying on the ground: leaves (ellipses), shell bits, ash flakes */
static void g_flakes(Fk *F, const uint8_t *m, double per100, double r0, double r1, double h0, double h1, const char *name) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100), id = fk_mat(F, name);
    for (int k = 0; k < n; k++) {
        double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0);
        double r = fk_uniform(F, r0, r1), a = fk_uniform(F, 0, M_PI), ca = cos(a), sa = sin(a), top = F->h[q0] + fk_uniform(F, h0, h1), gx = fk_uniform(F, -0.08, 0.08);
        FkWin w = fk_win(F, cx, cy, r);
        for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
            size_t q = fk_ix(F, i, j); if (!m[q]) continue;
            double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca;
            double e = (u / r) * (u / r) + (v / (r * 0.55)) * (v / (r * 0.55)); if (e >= 1) continue;
            double t = top + gx * u - 0.05 * e; if (t > F->h[q]) { F->h[q] = t; F->kind[q] = (uint8_t)id; }
        }
    }
    fk_scratch_reset(F, mk);
}

/* twigs / thorns / bone splinters: short bent tubes half sunk (0.95 mm, the tube minimum) */
static void g_twigs(Fk *F, const uint8_t *m, double per100, double l0, double l1, const char *name) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100);
    for (int k = 0; k < n; k++) {
        double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0); size_t m2 = fk_scratch_mark(F);
        double a = fk_uniform(F, 0, M_PI), L = fk_uniform(F, l0, l1), bend = fk_uniform(F, -0.35, 0.35);
        FkPts p = fk_pts(F, 10);
        for (int s = 0; s < 10; s++) { double t = -L / 2 + L * s / 9.0, o = bend * sin(M_PI * s / 9.0);
            p.x[s] = cx + t * cos(a) - sin(a) * o; p.y[s] = cy + t * sin(a) + cos(a) * o; }
        if (fk_inside(F, p.x[0], p.y[0], 0.5) && fk_inside(F, p.x[9], p.y[9], 0.5)) fk_tube(F, p, 0.95, name, 0.5);
        fk_scratch_reset(F, m2);
    }
    fk_scratch_reset(F, mk);
}

/* low curved ridges pushed up by feet and water (mud, flesh folds, ash drifts) */
static void g_sludge(Fk *F, const uint8_t *m, double per100, double h, double half) {
    size_t mk = fk_scratch_mark(F); Cells c = cells_of(F, m); if (c.n < 10) { fk_scratch_reset(F, mk); return; }
    int n = count_for(F, c, per100);
    for (int k = 0; k < n; k++) {
        double cx, cy; size_t q0; at(F, c, &cx, &cy, &q0); size_t m2 = fk_scratch_mark(F);
        FkPts p = fk_walk(F, cx, cy, fk_uniform(F, 3, 6), 0.3, 0.35, NAN); double *d = fk_dist_to(F, p, half, NULL);
        size_t N = (size_t)F->n * F->n;
        for (size_t q = 0; q < N; q++) if (m[q] && d[q] < half) { double t = 1 - d[q] / half; F->h[q] += h * t * t * (3 - 2 * t); }
        fk_scratch_reset(F, m2);
    }
    fk_scratch_reset(F, mk);
}

/* soften (wind-smoothed sand, ash, snow): blend toward a box-blurred copy, inside the mask only */
static void g_smooth(Fk *F, const uint8_t *m, double rad, double keep) {
    size_t mk = fk_scratch_mark(F), N = (size_t)F->n * F->n; int n = F->n, r = (int)(rad / F->res); if (r < 1) r = 1;
    double *a = fk_field(F, 0), *b = fk_field(F, 0);
    for (int pass = 0; pass < 2; pass++) {
        const double *src = pass ? a : F->h; double *dst = pass ? b : a;
        for (int j = 0; j < n; j++) { double s = 0; int c = 0;
            for (int i = -r; i <= r; i++) { int ii = i < 0 ? 0 : i >= n ? n - 1 : i; s += pass ? src[(size_t)ii * n + j] : src[(size_t)j * n + ii]; c++; }
            for (int i = 0; i < n; i++) {
                if (pass) dst[(size_t)i * n + j] = s / c; else dst[(size_t)j * n + i] = s / c;
                int lo = i - r < 0 ? 0 : i - r, hi = i + r + 1 >= n ? n - 1 : i + r + 1;
                s += (pass ? src[(size_t)hi * n + j] : src[(size_t)j * n + hi]) - (pass ? src[(size_t)lo * n + j] : src[(size_t)j * n + lo]);
            }
        }
    }
    for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] = keep * F->h[q] + (1 - keep) * b[q];
    fk_scratch_reset(F, mk);
}

/* a zone: the share frac of allowed ground where a smooth noise is highest (one or two big areas, not speckle) */
static uint8_t *zone(Fk *F, const uint8_t *in, double frac, double scale) {
    size_t N = (size_t)F->n * F->n; double *nz = fk_noise(F, scale, 1.0, 2); uint8_t *z = fk_mask(F);
    int lo = 0; double a = -1.5, b = 1.5; int cnt = 0; for (size_t q = 0; q < N; q++) cnt += in[q] != 0; if (!cnt) return z;
    for (int it = 0; it < 30; it++) { double mid = (a + b) / 2; lo = 0; for (size_t q = 0; q < N; q++) lo += in[q] && nz[q] > mid; if (lo > frac * cnt) a = mid; else b = mid; }
    for (size_t q = 0; q < N; q++) z[q] = in[q] && nz[q] > b;
    return z;
}
static uint8_t *minus(Fk *F, const uint8_t *a, const uint8_t *b) { size_t N = (size_t)F->n * F->n; uint8_t *z = fk_mask(F); for (size_t q = 0; q < N; q++) z[q] = a[q] && !b[q]; return z; }

/* laid floor wear: a cracked stone here and there, pitting */
static void g_laid_wear(Fk *F, const uint8_t *m, double cracks, double pits) {
    g_cracks(F, m, cracks, 1.5, 3.5, 0.3);
    g_pits(F, m, pits, 0.6, 0.7, 0.2, 0.28, 0.0, "pitting");
}

/* ------------------------------------------------------------------ natural grounds */
static void earth(Fk *F, const uint8_t *m, double grit, double stones) {          /* packed earth / dirt */
    g_undulate(F, m, 0.07);
    g_grains(F, m, grit, 0.5, 0.7, 0.2, 0.3, 0, 0, "grit");
    g_grains(F, m, stones, 0.75, 1.3, 0.3, 0.5, 5, 7, "stone");
}
static void rock(Fk *F, const uint8_t *m) {                                         /* bare rock floor */
    g_facets(F, m, 1.6, 2.6, 0.1, 0.18, 0.04, 0.08);
    fk_poly_cracks(F, m, fk_uniform(F, 3.0, 4.5), 0.5, 0.35, "fracture", 0);
    g_grains(F, m, 7, 0.5, 0.9, 0.25, 0.45, 3, 5, "rock chip");
    g_cracks(F, m, 0.25, 3, 6, 0.35);
}
static void mud(Fk *F, const uint8_t *m, double ridges) {
    g_undulate(F, m, 0.07);
    g_sludge(F, m, ridges, 0.22, 1.0);
    g_pits(F, m, 1.6, 0.6, 0.85, 0.25, 0.35, 0.15, "bubble");
    g_grains(F, m, 3, 0.5, 0.7, 0.2, 0.28, 0, 0, "grit");
}
static void sand(Fk *F, const uint8_t *m, double ripple_amp) {
    double ax = isnan(F->axis) ? fk_uniform(F, 0, M_PI) : F->axis + 0.4;
    if (ripple_amp > 0) fk_ripples(F, m, ax, fk_uniform(F, 1.6, 2.2), ripple_amp, "ripple");
    g_undulate(F, m, 0.07);
    g_grains(F, m, 4, 0.5, 0.65, 0.2, 0.26, 0, 0, "drift grit");
    g_grains(F, m, 0.8, 0.8, 1.2, 0.3, 0.45, 5, 7, "stone");
    g_smooth(F, m, 0.35, 0.55);
}
static void turf(Fk *F, const uint8_t *m, double tuss) {
    g_undulate(F, m, 0.07);
    g_tussocks(F, m, tuss, 1.1, 1.8, 0.35, 0.55, 5, "tussock");
    g_tussocks(F, m, 2.5, 0.6, 0.9, 0.22, 0.32, 0, "clump");
}
static void litter(Fk *F, const uint8_t *m) {                                       /* forest floor */
    g_undulate(F, m, 0.07);
    g_flakes(F, m, 12, 0.9, 1.3, 0.2, 0.26, "leaf");
    g_twigs(F, m, 1.0, 2.5, 4.5, "twig");
    g_grains(F, m, 2, 0.5, 0.7, 0.2, 0.28, 0, 0, "grit");
}

/* ------------------------------------------------------------------ laid floors (the pattern, its wear, a broken edge) */
static _Thread_local int no_laid;          /* 1 when a detail already lays a floor: the ground stays natural */
static void laid_x(Fk *F, const uint8_t *m, int kind, const uint8_t *all, int main_floor);
static void laid(Fk *F, const uint8_t *m, int kind, const uint8_t *all) { laid_x(F, m, kind, all, 0); }
static void laid_main(Fk *F, const uint8_t *m, int kind, const uint8_t *all) { laid_x(F, m, kind, all, 1); }
static void laid_x(Fk *F, const uint8_t *m, int kind, const uint8_t *all, int main_floor) {
    if (no_laid && !main_floor) { if (kind == 3) { g_undulate(F, m, 0.07); g_grains(F, m, 3, 0.5, 0.7, 0.2, 0.3, 3, 5, "debris"); }
                   else earth(F, m, 8, 0.5); return; }
    double ax = isnan(F->axis) ? fk_uniform(F, 0, M_PI) : F->axis;
    switch (kind) {
    case 0: fk_crazy(F, m, fk_uniform(F, 3.2, 4.2), "flagstone", 0.0); break;                      /* dungeon flags */
    case 1: fk_ashlar(F, m, ax, fk_uniform(F, 3.0, 3.8), "paving slab", 0.0); break;               /* dressed temple paving */
    case 2: fk_cobble_rows(F, m, ax, fk_uniform(F, 1.6, 2.0), "cobble", 0.0); break;               /* street setts */
    case 3: fk_plates(F, m, ax, fk_uniform(F, 4.5, 6.0), fk_uniform(F, 7.0, 9.0), "deck plate", 0.0, 1, 0); break;
    case 4: fk_bond(F, m, ax, fk_uniform(F, 4.5, 6.0), fk_uniform(F, 3.0, 4.0), "slab", 0.0, 0.5, 0.25, 0.5, 0.4, 0.2, 1); break;   /* big worn slabs */
    case 5: fk_versailles(F, m, ax, fk_uniform(F, 2.4, 3.0), "gothic tile", 0.0); break;
    case 6: fk_hexes(F, m, fk_uniform(F, 2.4, 3.0), "alien tile", 0.0, 0.1); break;
    }
    if (kind != 3) g_laid_wear(F, m, 0.5, 1.2);
    if (all) { size_t N = (size_t)F->n * F->n; int part = 0; for (size_t q = 0; q < N; q++) if (all[q] && !m[q]) { part = 1; break; }
        if (part) fk_break_edges(F, m, fk_uniform(F, 1.6, 2.4)); }
}


/* the style's natural ground, for ground-like detail surfaces (shelves, banks, dips, flesh) */
static void natural(Fk *F, const char *s, const uint8_t *m) {
    #define IS(x) (!strcmp(s, x))
    if (IS("swamp") || IS("trederra")) mud(F, m, 2.0);
    else if (IS("maahl") || IS("obelis") || IS("coast") || IS("ashveil") || IS("targa")) sand(F, m, 0);
    else if (IS("highland") || IS("graveyard") || IS("thornwild")) turf(F, m, 1.5);
    else if (IS("forest")) litter(F, m);
    else if (IS("beast")) { g_undulate(F, m, 0.07); g_tussocks(F, m, 2.0, 0.6, 1.0, 0.2, 0.3, 0, "nodule"); g_pits(F, m, 1.0, 0.6, 0.8, 0.22, 0.3, 0.12, "pore"); }
    else if (IS("infestation")) { g_undulate(F, m, 0.07); g_pits(F, m, 1.6, 0.6, 0.9, 0.25, 0.35, 0.15, "resin bubble"); }
    else if (IS("mine") || IS("cynder")) earth(F, m, 9, 0.6);
    else earth(F, m, 7, 0.5);
    #undef IS
}
static int has(const char *n, const char *const *w) { for (; *w; w++) if (strstr(n, *w)) return 1; return 0; }
/* how much of the natural ground a detail surface of this material takes: 0 none, 0.5 trodden, 1 full */
static double takes_ground(const char *n) {
    static const char *const no[] = { "water", "pool", "puddle", "wet", "ice", "acid", "bile", "lava", "slime", "mucus", "oil", "tar", "blood", "coolant",
        "liquid", "glaze", "plate", "deck", "slab", "flag", "tile", "panel", "stone", "board", "plank", "tatami", "iron", "steel", "brass", "bronze", "grat",
        "lid", "hatch", "cover", "glyph", "inlay", "marble", "brick", "cobble", "sett", "pav", "concrete", "asphalt", "wood", "log", "timber", "glass", "crystal",
        "obsidian", "metal", "rail", "cable", "pipe", "chain", "rivet", "seam", "ring", "gantry", "duck", "joint", "crack", "fissure", "grave", "rune", "carv", NULL };
    static const char *const half[] = { "trail", "path", "scrape", "worn", "rut", "track", "road", "desire", NULL };
    static const char *const yes[] = { "ground", "earth", "soil", "dirt", "mud", "sand", "dust", "ash", "snow", "turf", "moss", "peat", "bog", "shelf", "terrace",
        "bank", "berm", "mound", "hummock", "dip", "hollow", "wallow", "bed", "flat", "flesh", "hide", "gum", "crust", "cleared", "churned", "dune", "drift",
        "tailings", "spill", "fan", "floor", "edge", "apron", "patch", "heap", "scree", NULL };
    if (has(n, no)) return 0;
    if (has(n, half)) return 0.5;
    if (has(n, yes)) return 1;
    return 0;
}

/* ------------------------------------------------------------------ per-style recipes */
static void recipe(Fk *F, const char *s, const uint8_t *all) {
    uint8_t *z, *r;
    #define IS(x) (!strcmp(s, x))
    if (IS("mine")) { z = zone(F, all, fk_uniform(F, 0.25, 0.4), 7); r = minus(F, all, z); rock(F, r); earth(F, z, 14, 1.5); }
    else if (IS("swamp")) { z = zone(F, all, fk_uniform(F, 0.2, 0.35), 7); r = minus(F, all, z); mud(F, r, 2.5); turf(F, z, 1.5); }
    else if (IS("cynder")) { rock(F, all); g_grains(F, all, 5, 0.5, 0.7, 0.2, 0.3, 0, 0, "cinder"); g_pits(F, all, 0.8, 0.6, 0.8, 0.25, 0.3, 0.1, "gas pocket"); }
    else if (IS("targa")) { z = zone(F, all, fk_uniform(F, 0.3, 0.45), 8); r = minus(F, all, z); laid(F, z, 6, all); sand(F, r, 0.06); g_smooth(F, all, 0.5, 0.75); }   /* alien tiles under drifted snow */
    else if (IS("trederra")) { mud(F, all, 3.0); g_pits(F, all, 1.4, 0.8, 1.2, 0.3, 0.45, 0.2, "shell pock"); g_grains(F, all, 1.0, 0.6, 1.0, 0.25, 0.4, 3, 5, "shrapnel"); }
    else if (IS("fortress")) { earth(F, all, 9, 0.4); }
    else if (IS("beast")) { g_undulate(F, all, 0.1); g_sludge(F, all, 3.0, 0.25, 1.1); g_tussocks(F, all, 2.0, 0.6, 1.0, 0.2, 0.32, 0, "nodule"); g_pits(F, all, 1.2, 0.6, 0.8, 0.22, 0.3, 0.12, "pore"); }
    else if (IS("badlands")) { earth(F, all, 6, 1.4); g_cracks(F, all, 0.3, 3, 6, 0.35); }
    else if (IS("highland")) { z = zone(F, all, fk_uniform(F, 0.25, 0.35), 7); r = minus(F, all, z); turf(F, r, 2.2); rock(F, z); }
    else if (IS("maahl")) { z = zone(F, all, fk_uniform(F, 0.2, 0.35), 8); r = minus(F, all, z); sand(F, r, 0.12); laid(F, z, 1, all); g_smooth(F, z, 0.4, 0.8); }
    else if (IS("corridor")) { laid_main(F, all, 3, NULL); }
    else if (IS("infestation")) { z = zone(F, all, fk_uniform(F, 0.35, 0.5), 7); r = minus(F, all, z); laid_main(F, r, 3, all);
        g_undulate(F, z, 0.1); g_pits(F, z, 2.0, 0.6, 0.9, 0.25, 0.35, 0.15, "resin bubble"); g_sludge(F, z, 2.0, 0.25, 1.0); }
    else if (IS("urban")) { z = zone(F, all, fk_uniform(F, 0.2, 0.3), 7); r = minus(F, all, z); laid_main(F, r, 2, all); earth(F, z, 9, 1.0); }
    else if (IS("frontier")) { earth(F, all, 6, 0.6); g_pits(F, all, 2.0, 0.6, 0.85, 0.28, 0.35, 0.08, "hoof pock"); g_smooth(F, all, 0.3, 0.7); }
    else if (IS("graveyard")) { z = zone(F, all, fk_uniform(F, 0.2, 0.3), 7); r = minus(F, all, z); turf(F, r, 1.4); earth(F, z, 16, 0.8); }
    else if (IS("forest")) { z = zone(F, all, fk_uniform(F, 0.2, 0.3), 7); r = minus(F, all, z); litter(F, r); turf(F, z, 1.8); }
    else if (IS("dungeon")) { z = zone(F, all, fk_uniform(F, 0.12, 0.22), 7); r = minus(F, all, z); laid_main(F, r, 0, all); earth(F, z, 10, 1.0); }
    else if (IS("temple")) { z = zone(F, all, fk_uniform(F, 0.12, 0.2), 7); r = minus(F, all, z); laid_main(F, r, 1, all); sand(F, z, 0); g_grains(F, z, 2, 0.8, 1.3, 0.3, 0.5, 3, 5, "rubble"); }
    else if (IS("coast")) { z = zone(F, all, fk_uniform(F, 0.4, 0.55), 7); r = minus(F, all, z); rock(F, z); g_pits(F, z, 1.5, 0.6, 0.9, 0.25, 0.35, 0.15, "barnacle pit");
        sand(F, r, 0); g_flakes(F, r, 2.0, 0.7, 1.0, 0.2, 0.25, "shell"); }
    else if (IS("ashveil")) { sand(F, all, 0); g_grains(F, all, 1.2, 0.7, 1.2, 0.25, 0.45, 3, 4, "scrap"); g_smooth(F, all, 0.4, 0.7); }
    else if (IS("blight")) {          /* the blight is every other place gone rotten: wet sludge, and in it a sunken, cracked piece of some
                                         other style's floor (flags, cobbles, deck plates, big slabs), blistered all over */
        static const int K[] = { 0, 2, 3, 4 };
        z = zone(F, all, fk_uniform(F, 0.25, 0.4), 7); r = minus(F, all, z);
        laid(F, z, K[(int)fk_uniform(F, 0, 3.999)], all); g_undulate(F, z, 0.12); g_cracks(F, z, 0.5, 2, 4, 0.3);
        mud(F, r, 3.0); g_sludge(F, r, 2.5, 0.25, 1.1); g_pits(F, all, 1.4, 0.6, 0.9, 0.22, 0.32, 0.18, "blister"); }
    else if (IS("ferrum")) { z = zone(F, all, fk_uniform(F, 0.3, 0.45), 7); r = minus(F, all, z); laid_main(F, r, 3, all);
        g_facets(F, z, 1.8, 2.6, 0.08, 0.14, 0.03, 0.06); g_pits(F, z, 1.6, 0.6, 0.8, 0.25, 0.35, 0.12, "slag bubble"); g_grains(F, z, 6, 0.5, 0.8, 0.22, 0.35, 3, 5, "slag"); }
    else if (IS("obelis")) { z = zone(F, all, fk_uniform(F, 0.3, 0.45), 8); r = minus(F, all, z); laid(F, z, 4, all); sand(F, r, 0.08); }
    else if (IS("sundered")) { z = zone(F, all, fk_uniform(F, 0.35, 0.5), 7); r = minus(F, all, z); laid_main(F, r, 5, all);
        earth(F, z, 8, 0.8); g_grains(F, z, 1.5, 0.9, 1.5, 0.35, 0.55, 3, 5, "rubble"); }
    else if (IS("thornwild")) { turf(F, all, 2.5); g_twigs(F, all, 1.6, 2.0, 3.5, "thorn"); g_pits(F, all, 0.8, 0.6, 0.8, 0.22, 0.3, 0.15, "spore pit"); }
    else earth(F, all, 8, 1.0);
    #undef IS
}

/* the public entry: lay the style's ground on all allowed floor, around what the details built.
   fade: apron (mm) where the ground blends into a detail's edge. */
int fk_ground(Fk *F, const char *style, double fade) {
    size_t N = (size_t)F->n * F->n, mk = fk_scratch_mark(F);
    double *hd = (double *)fk_alloc(F, sizeof(double) * N); uint8_t *kd = (uint8_t *)fk_alloc(F, N);
    memcpy(hd, F->h, sizeof(double) * N); memcpy(kd, F->kind, N);
    /* the details' footprint: anything they raised, cut or painted */
    uint8_t *foot = fk_mask(F), *open = fk_mask(F); int any = 0;
    for (size_t q = 0; q < N; q++) { foot[q] = F->allow[q] && (fabs(hd[q]) > 0.004 || kd[q] != 0); open[q] = !foot[q]; any += F->allow[q]; }
    if (!any) { fk_scratch_reset(F, mk); return 0; }
    {   int jid = fk_mat(F, "joint"), jc = 0; for (size_t q = 0; q < N; q++) jc += F->allow[q] && kd[q] == jid;
        no_laid = jc > 0.02 * any; }
    double *dd = fk_edt(F, open, NULL);            /* 0 on the footprint... */
    uint8_t *nf = fk_mask(F); for (size_t q = 0; q < N; q++) nf[q] = !foot[q];
    double *df = fk_edt(F, nf, NULL);              /* ...distance from it outside */
    (void)dd;
    /* ground-like detail surfaces that are smooth (no edges, joints or carving): they take the natural ground too */
    double wk[FK_MAXMAT]; for (int k = 0; k < F->nmat && k < FK_MAXMAT; k++) wk[k] = k == 0 ? 1.0 : takes_ground(F->names[k]);
    uint8_t *el = fk_mask(F); int ne = 0, n = F->n, s2 = (int)(0.16 / F->res + 0.5); if (s2 < 1) s2 = 1;
    for (int j = s2; j < n - s2; j++) for (int i = s2; i < n - s2; i++) {
        size_t q = fk_ix(F, i, j); if (!foot[q] || wk[kd[q]] <= 0) continue;
        double lap = hd[q + s2] + hd[q - s2] + hd[q + (size_t)s2 * n] + hd[q - (size_t)s2 * n] - 4 * hd[q];
        double gx = (hd[q + s2] - hd[q - s2]) / (2 * s2 * F->res), gy = (hd[q + (size_t)s2 * n] - hd[q - (size_t)s2 * n]) / (2 * s2 * F->res);
        if (fabs(lap) < 0.012 && gx * gx + gy * gy < 0.36) { el[q] = 1; ne++; }
    }
    und = fk_noise(F, fmax(4.0, 2 * F->R / 3.2), 1.0, 2);
    double *de = NULL; double *g2 = NULL;
    if (ne * F->res * F->res > 6) {
        de = fk_edt(F, el, NULL);
        memset(F->h, 0, sizeof(double) * N);
        natural(F, style, el);
        g2 = (double *)fk_alloc(F, sizeof(double) * N); memcpy(g2, F->h, sizeof(double) * N);
    }
    memset(F->h, 0, sizeof(double) * N);
    for (size_t q = 0; q < N; q++) F->kind[q] = 0;
    recipe(F, style, F->allow);
    int moved = 0;
    for (size_t q = 0; q < N; q++) {
        if (foot[q]) {
            double t = 0; if (g2 && el[q]) { t = fmin(1.0, de[q] / 0.5); t = t * t * (3 - 2 * t) * wk[kd[q]]; }
            F->h[q] = hd[q] + (g2 ? g2[q] : 0) * t; F->kind[q] = kd[q]; continue;
        }
        double t = fade > 0 ? fmin(1.0, df[q] / fade) : 1.0; t = t * t * (3 - 2 * t);
        double g = F->h[q]; F->h[q] = hd[q] + g * t;
        if (t > 0.5 && kd[q] == 0) moved += F->kind[q] != 0; else F->kind[q] = kd[q];
    }
    und = NULL;
    fk_scratch_reset(F, mk);
    return moved > 0;
}
