/* fk_sig_d.c: per-style floor details from signatures2.py (mine ... temple), ported to C. */
#include "fk.h"
#include <string.h>

#define WLOOP(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)

static double pmod(double a, double b) { return fmod(fmod(a, b) + b, b); }
static double clip01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double rangle(Fk *F) { return fk_uniform(F, 0, M_PI); }
static double sgn_pick(Fk *F) { return fk_int(F, 0, 2) ? 1.0 : -1.0; }
static void raise1(Fk *F, size_t q, double top, int id) { if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }

static uint8_t *and_free(Fk *F, uint8_t *m) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) m[q] = m[q] && F->free[q]; return m; }
static uint8_t *dup_mask(Fk *F, const uint8_t *m) { size_t N = (size_t)F->n * F->n; uint8_t *c = fk_mask(F); memcpy(c, m, N); return c; }
/* indices of the set cells (scratch) */
static int *cells_of(Fk *F, const uint8_t *m, int *cnt) {
    size_t N = (size_t)F->n * F->n; int c = fk_count(F, m); int *a = (int *)fk_alloc(F, sizeof(int) * (size_t)(c > 0 ? c : 1)); int k = 0;
    for (size_t q = 0; q < N; q++) if (m[q]) a[k++] = (int)q;
    *cnt = c; return a;
}
/* ring of cells just outside m within 1 mm (the Python's edt(~m)*res < 1 & ~m & disc) */
static uint8_t *rim_of(Fk *F, const uint8_t *m, double w) {
    size_t N = (size_t)F->n * F->n; uint8_t *inv = fk_mask(F), *r = fk_mask(F);
    for (size_t q = 0; q < N; q++) inv[q] = !m[q];
    double *e = fk_edt(F, inv, NULL);
    for (size_t q = 0; q < N; q++) r[q] = e[q] < w && !m[q] && F->allow[q];
    return r;
}
static double global_median(Fk *F) { FkWin w = { 0, F->n, 0, F->n }; return fk_win_median(F, w); }
static int pattern_patch_begin(Fk *F, double r, uint8_t **m, double *base) {
    double cx, cy;
    if (!fk_patch(F, r, 0.25, &cx, &cy, m)) return 0;
    and_free(F, *m);
    if (fk_count(F, *m) < 30) return 0;
    *base = fk_median(F, *m) + 0.15;
    return 1;
}

/* ================================================================== mine */
static const char *sig_sump_gutter(Fk *F) {
    FkPts pts = fk_curve(F, NAN, (F->R - 3) * sgn_pick(F), 0.5);
    fk_cut_line(F, pts, 0.6, 0.45, "sump gutter", 'v', NULL);
    double px = pts.x[pts.n / 2] * 0.92, py = pts.y[pts.n / 2] * 0.92;
    fk_pit(F, px, py, 1.6, 0.8, "sump", 0); fk_take(F, px, py, 2);
    return "sump gutter";
}

static const char *sig_framed_puddle(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    double a = rangle(F), L = fk_uniform(F, 8, 11), W = fk_uniform(F, 5, 7);
    FkWin w = fk_win(F, cx, cy, L / 2 + 2); double b = fk_win_median(F, w);
    int tid = fk_mat(F, "timber frame"), wid = fk_mat(F, "water");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        int inner = fabs(u) < L / 2 && fabs(v) < W / 2, outer = fabs(u) < L / 2 + 1.1 && fabs(v) < W / 2 + 1.1;
        if (outer && !inner) F->h[q] = b + 0.35;
        if (inner) F->h[q] = b - 0.4;
        if (outer) F->kind[q] = (uint8_t)tid;
        if (inner) F->kind[q] = (uint8_t)wid;
    }
    fk_take(F, cx, cy, L / 2 + 1.5);
    return "timber-framed puddle";
}

static const char *sig_ore_spill(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, 4.5, 0.25, &cx, &cy, &m)) return NULL;
    fk_scatter(F, and_free(F, m), fk_int(F, 15, 26), 1.0, 1.5, 0.25, 0.4, "chip", "ore chunk");
    return "ore spill";
}

/* ================================================================== swamp */
static const char *sig_serpent_scales(Fk *F) {
    uint8_t *m; double b;
    if (!pattern_patch_begin(F, fk_uniform(F, 5, 7), &m, &b)) return NULL;
    fk_scales(F, m, rangle(F), 3.2, "serpent scale", b); fk_claim(F, m);
    return "serpent-scale paving";
}

static const char *sig_slither_trail(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 4.0);
    for (int k = 0; k < pts.n; k++) pts.y[k] += 1.8 * sin(10.0 * k / (pts.n - 1));
    fk_cut_line(F, pts, 1.6, 0.35, "slither trail", 'u', NULL);
    return "serpent slither trail";
}

static const char *sig_root_cracked_slab(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkWin w = fk_win(F, cx, cy, 5); double b = fk_win_median(F, w); int id = fk_mat(F, "temple slab");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        if (fabs(u) < 4.5 && fabs(v) < 3.2) {
            F->h[q] = b + 0.3 + 0.06 * v;
            if (fabs(u + 0.4 * v) < 0.22) F->h[q] -= 0.45;
            F->kind[q] = (uint8_t)id;
        }
    }
    fk_take(F, cx, cy, 5);
    FkPts p = fk_pts(F, 20);
    for (int k = 0; k < 20; k++) { double t = -6 + 12.0 * k / 19; p.x[k] = cx + t / 1.08; p.y[k] = cy - 0.4 * t / 1.08; }
    fk_tube(F, p, 1.1, "root", 0.5);
    return "root-cracked slab";
}

/* ================================================================== cynder */
static const char *sig_fumarole(Fk *F) {
    int n = fk_int(F, 1, 3);
    for (int k = 0; k < n; k++) {
        double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) break;
        FkWin w = fk_win(F, cx, cy, 3); double b = fk_win_median(F, w); int id = fk_mat(F, "fumarole");
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
            if (d < 2.5) raise1(F, q, b + 0.45 * clip01(1 - fabs(d - 1.6) / 0.9), id);
            if (d < 0.6) F->h[q] = b - 0.8;
        }
        fk_take(F, cx, cy, 3);
    }
    return "fumarole ring";
}

static const char *sig_crust_plates(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 9), 0.25, &cx, &cy, &m)) return NULL;
    fk_poly_cracks(F, and_free(F, dup_mask(F, m)), fk_uniform(F, 4, 6), 0.5, 0.6, "glow seam", 0.3);
    fk_claim(F, m); return "cooling crust plates";
}

/* ================================================================== targa */
static const char *sig_frost_fern(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    int n = fk_int(F, 4, 7);
    for (int k = 0; k < n; k++) {
        double a = 2 * M_PI * k / 6 + fk_uniform(F, -0.3, 0.3), len = fk_uniform(F, 4, 6);
        FkPts main = fk_line(F, cx, cy, cx + len * cos(a), cy + len * sin(a), 12);
        fk_cut_line(F, main, 0.35, 0.3, "frost fern", 'v', NULL);
        for (int ti = 0; ti < 4; ti++) {
            double t = 1 + ti, px = cx + t * cos(a), py = cy + t * sin(a);
            for (int sg = -1; sg <= 1; sg += 2) {
                double qx = px + 1.2 * cos(a + sg * 0.7), qy = py + 1.2 * sin(a + sg * 0.7);
                FkPts br = fk_pts(F, 3);
                br.x[0] = px; br.y[0] = py; br.x[1] = (px + qx) / 2; br.y[1] = (py + qy) / 2; br.x[2] = qx; br.y[2] = qy;
                fk_cut_line(F, br, 0.3, 0.25, "frost fern", 'v', NULL);
            }
        }
    }
    fk_take(F, cx, cy, 6); return "frost fern";
}

static const char *sig_geo_fissure(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 4, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    FkPts pts = fk_walk(F, cx, cy, fk_uniform(F, 12, 20), 0.6, 0.6, NAN);
    double *d = fk_dist_to(F, pts, 1.8, NULL); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, "fissure");
    for (size_t q = 0; q < N; q++) {
        double dd = d[q];
        if (dd < 0.35) F->h[q] -= 0.9;
        else if (dd < 1.3) F->h[q] += 0.3 * (1 - (dd - 0.35) / 0.95);
        if (dd < 1.3) F->kind[q] = (uint8_t)id;
        if (dd < 1.4) F->free[q] = 0;
    }
    return "geothermal fissure";
}

static const char *sig_ice_wedges(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 7, 10), 0.25, &cx, &cy, &m)) return NULL;
    fk_poly_cracks(F, and_free(F, m), fk_uniform(F, 5, 7), 0.45, 0.45, "ice wedge", 0.15);
    return "ice-wedge polygons";
}

/* ================================================================== trederra */
static const char *sig_corrugated_sheet(Fk *F) {
    uint8_t *m; double b;
    if (!pattern_patch_begin(F, fk_uniform(F, 5, 7), &m, &b)) return NULL;
    fk_corrugated(F, m, rangle(F), "corrugated iron", b + 0.1); fk_claim(F, m);
    return "corrugated sheet";
}

static const char *sig_cable_run(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 2.5);
    fk_cut_line(F, pts, 0.5, 0.35, "cable run", 'v', NULL);
    fk_tube(F, pts, 0.95, "cable", 0.7);
    for (int k = 0; k < pts.n; k += 8) {
        double px = pts.x[k], py = pts.y[k];
        if (hypot(px, py) < F->R - 1.5) {
            double a = rangle(F); FkWin w = fk_win(F, px, py, 1.2); double top = fk_win_median(F, w) + 0.35; int id = fk_mat(F, "staple");
            WLOOP(w) {
                double X = fk_x(F, i) - px, Y = fk_y(F, j) - py, u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
                if (fabs(u) < 0.5 && fabs(v) < 1.0) raise1(F, fk_ix(F, i, j), top, id);
            }
        }
    }
    return "cable run";
}

static const char *sig_splintered_slab(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkWin w = fk_win(F, cx, cy, 6); double b = fk_win_median(F, w); int id = fk_mat(F, "concrete");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        if (fabs(u) < 5.5 && fabs(v) < 4.5) { F->h[q] = b + 0.35; F->kind[q] = (uint8_t)id; }
    }
    fk_take(F, cx, cy, 6);
    double ox = cx + fk_uniform(F, -1.5, 1.5), oy = cy + fk_uniform(F, -1.5, 1.5);
    int n = fk_int(F, 5, 8), cid = fk_mat(F, "crack"); size_t N = (size_t)F->n * F->n;
    for (int k = 0; k < n; k++) {
        size_t mk = fk_scratch_mark(F); uint8_t *mm = fk_mask(F);
        for (size_t q = 0; q < N; q++) mm[q] = F->kind[q] == id || F->kind[q] == cid;
        double ha = fk_uniform(F, 0, 2 * M_PI);
        fk_cut_line(F, fk_walk(F, ox, oy, fk_uniform(F, 3, 6), 0.4, 0.3, ha), 0.35, 0.4, "crack", 'v', mm);
        fk_scratch_reset(F, mk);
    }
    fk_pit(F, ox, oy, 0.9, 0.5, "impact", 0);
    return "shell-splintered slab";
}

/* ================================================================== fortress */
static const char *sig_sunoko(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    double L = fk_uniform(F, 9, 12), W = fk_uniform(F, 7, 9);
    fk_slot_plate(F, cx, cy, L, W, "sunoko slats", 0.5, 1.6, 0.6);
    return "bath-house drain slats";
}

static const char *sig_tsukubai(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 5); double b = fk_win_median(F, w); int id = fk_mat(F, "tsukubai");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d < 3.5) F->h[q] = b - 0.35; else if (d < 4.5) F->h[q] = b + 0.35;
        if (d < 4.5) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, 4.8);
    uint8_t *m = fk_mask(F); FkWin w2 = fk_win(F, cx, cy, 6.6);
    WLOOP(w2) { double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy); size_t q = fk_ix(F, i, j); if (d > 4.6 && d < 6.5 && F->allow[q]) m[q] = 1; }
    fk_scatter(F, m, 10, 1.0, 1.4, 0.25, 0.35, "dot", "pebble");
    return "tsukubai apron";
}

static const char *sig_doma_hearth(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkWin w = fk_win(F, cx, cy, 6); double b = fk_win_median(F, w), s = fk_uniform(F, 4, 5); int id = fk_mat(F, "hearth");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a), sq = fmax(fabs(u), fabs(v));
        if (sq < s) F->h[q] = b - 0.3;
        else if (sq < s + 1.2) { F->h[q] = b + 0.35; if (fabs(pmod(u + v + 50, 2.4) - 1.2) < 0.15) F->h[q] -= 0.3; }
        if (sq < s + 1.2) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, s + 1.5); return "sunken hearth";
}

/* ================================================================== beast */
static const char *sig_tendon_bands(Fk *F) {
    int n = fk_int(F, 1, 3); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, "tendon");
    for (int k = 0; k < n; k++) {
        size_t mk = fk_scratch_mark(F);
        FkPts pts = fk_curve(F, NAN, 0, 1.5); double *d = fk_dist_to(F, pts, 2.0, NULL), w = fk_uniform(F, 1.8, 2.6), med = global_median(F);
        for (size_t q = 0; q < N; q++) {
            if (!(d[q] < w / 2) || !F->allow[q]) continue;
            double t = 2 * d[q] / w, top = 0.35 * sqrt(clip01(1 - t * t)) + med;
            if (top > F->h[q]) F->h[q] = top;
            if (fabs(d[q] - w / 4) < 0.13) F->h[q] -= 0.2;
            F->kind[q] = (uint8_t)id;
        }
        fk_scratch_reset(F, mk);
    }
    return "tendon bands";
}

static const char *sig_bone_plates(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 9), 0.25, &cx, &cy, &m)) return NULL;
    and_free(F, m); size_t N = (size_t)F->n * F->n; double b = fk_median(F, m);
    for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] = b + 0.3;
    fk_poly_cracks(F, m, fk_uniform(F, 5, 8), 0.35, 0.4, "suture", 0);
    fk_paint(F, m, "bone plate"); fk_claim(F, m); return "bone plates";
}

static const char *sig_burrow_trail(Fk *F) {
    double cx, cy; if (!fk_spot(F, 2, NULL, &cx, &cy)) return NULL;
    FkPts pts = fk_walk(F, cx, cy, fk_uniform(F, 10, 18), 0.4, 0.5, NAN);
    fk_cut_line(F, pts, 1.4, 0.4, "burrow", 'u', NULL);
    fk_pit(F, pts.x[pts.n - 1], pts.y[pts.n - 1], 0.9, 0.8, "burrow hole", 0.2);
    return "parasite burrow";
}

/* ================================================================== maahl */
static const char *sig_column_drums(Fk *F) {
    int n = fk_int(F, 1, 4);
    for (int k = 0; k < n; k++) {
        double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) break;
        double r = fk_uniform(F, 2.5, 3.5); FkWin w = fk_win(F, cx, cy, r + 0.5); double top = fk_win_median(F, w) + 0.35; int id = fk_mat(F, "column drum");
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
            if (d < r) raise1(F, q, top, id);
            if (fabs(d - r * 0.55) < 0.15) F->h[q] -= 0.3;
            double a = atan2(Y, X);
            if (d < r && d > r - 0.6 && fabs(pmod(a * 10 / M_PI, 1) - 0.5) < 0.1) F->h[q] -= 0.25;
        }
        fk_take(F, cx, cy, r + 0.5);
    }
    return "column drums";
}

static const char *sig_salt_pan(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5, 7), 0.25, &cx, &cy, &m)) return NULL;
    size_t N = (size_t)F->n * F->n; double b = fk_median(F, m);
    for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] = b - 0.3;
    uint8_t *rim = rim_of(F, m, 1.0);
    fk_scatter(F, rim, (int)(fk_count(F, rim) * F->res * F->res / 1.5), 0.9, 1.1, 0.2, 0.3, "dot", "salt crust");
    fk_poly_cracks(F, m, 3.5, 0.3, 0.2, "salt crack", 0);
    fk_paint(F, m, "salt pan"); fk_claim(F, m); return "salt pan";
}

static const char *sig_dry_watercourse(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 3.5); double *d = fk_dist_to(F, pts, 2.3, NULL); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) if (d[q] < 1.8 && F->allow[q]) { m[q] = 1; F->h[q] -= 0.35; }
    fk_poly_cracks(F, m, 2.2, 0.3, 0.2, "mud crack", 0);
    fk_paint(F, m, "dry watercourse"); fk_claim(F, m); return "dry watercourse";
}

/* ================================================================== corridor */
static const char *sig_perforated_panel(Fk *F) {
    uint8_t *m; double b;
    if (!pattern_patch_begin(F, fk_uniform(F, 5, 7), &m, &b)) return NULL;
    fk_perforated(F, m, 0, "perforated plate", b); fk_claim(F, m);
    return "perforated panel";
}

static const char *sig_light_strip(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.0); double *s, *d = fk_dist_to(F, pts, 1.5, &s); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, "light strip");
    for (size_t q = 0; q < N; q++) {
        if (d[q] < 0.6 && F->allow[q]) {
            F->h[q] -= 0.4;
            if (fmod(s[q], 2.4) < 1.2 && d[q] < 0.48) F->h[q] += 0.6;
            F->kind[q] = (uint8_t)id;
        }
        if (d[q] < 1.0) F->free[q] = 0;
    }
    return "floor light strip";
}

static const char *sig_plate_breach(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 5); double b = fk_win_median(F, w); int id = fk_mat(F, "sub-deck");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u = fk_x(F, i) - cx, v = fk_y(F, j) - cy;
        if (fabs(u) < 4 && fabs(v) < 3) {
            F->h[q] = b - 0.6;
            if (fabs(pmod(u + 1, 2) - 1) < 0.48 || fabs(pmod(v + 1, 2) - 1) < 0.48) F->h[q] = b - 0.25;
            F->kind[q] = (uint8_t)id;
        }
    }
    fk_take(F, cx, cy, 4.8); return "missing deck plate";
}

/* ================================================================== infestation */
static const char *sig_chitin_scales(Fk *F) {
    uint8_t *m; double b;
    if (!pattern_patch_begin(F, fk_uniform(F, 5, 8), &m, &b)) return NULL;
    fk_scales(F, m, rangle(F), 4.0, "chitin", b); fk_claim(F, m);
    return "chitin scales";
}

static const char *sig_breach_crater(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 7); double b = fk_win_median(F, w), r = fk_uniform(F, 4, 5.5); int id = fk_mat(F, "breach");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), a = atan2(Y, X);
        if (d < r) { double t = d / r; F->h[q] = b - 0.55 * (1 - t * t); }
        if (d >= r && d < r + 1.0 + 0.8 * cos(6 * a)) F->h[q] = fmax(F->h[q], b + 0.4);
        if (d < r + 1.8) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r + 1.8); return "hive breach";
}

static const char *sig_slime_trail(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 3); double *d = fk_dist_to(F, pts, 1.9, NULL); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, "slime trail");
    for (size_t q = 0; q < N; q++) {
        if (d[q] < 0.9) F->h[q] -= 0.25; else if (d[q] < 1.4) F->h[q] += 0.2;
        if (d[q] < 1.4) F->kind[q] = (uint8_t)id;
    }
    return "slime trail";
}

/* ================================================================== ferrum */
static const char *sig_bar_grating(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double L = fk_uniform(F, 8, 10), W = fk_uniform(F, 6, 8);
    fk_slot_plate(F, cx, cy, L, W, "bar grating", 0.45, 1.35, 0.6);
    return "bar grating";
}

static const char *sig_anchor_bolts(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkWin w = fk_win(F, cx, cy, 5); double b = fk_win_median(F, w), s = fk_uniform(F, 3, 4); int id = fk_mat(F, "machine footing");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a), sq = fmax(fabs(u), fabs(v));
        if (fabs(sq - s) < 0.17) F->h[q] -= 0.35;
        for (int su = -1; su <= 1; su += 2) for (int sv = -1; sv <= 1; sv += 2) {
            double d = hypot(u - su * (s - 0.9), v - sv * (s - 0.9));
            if (d < 0.55) F->h[q] = b + 0.45; else if (d < 0.95) F->h[q] = fmax(F->h[q], b + 0.15);
        }
        if (sq < s + 0.3) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, s + 0.5); return "anchor-bolt footing";
}

static const char *sig_oil_sump(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    for (int k = 0; k < 6; k++) {
        double a = 2 * M_PI * k / 6 + fk_uniform(F, -0.2, 0.2);
        FkPts p = fk_line(F, cx + 2.6 * cos(a), cy + 2.6 * sin(a), cx + 6 * cos(a), cy + 6 * sin(a), 8);
        fk_cut_line(F, p, 0.4, 0.35, "feed groove", 'v', NULL);
    }
    fk_lid(F, cx, cy, 2.5, "oil sump", 1, 0, 4); return "oil sump";
}

/* ================================================================== ashveil */
static const char *sig_ash_footprints(Fk *F) { fk_trail(F, 2.6, 0.75, 1.1, 0.25, "boot print", 1); return "footprints in ash"; }

static const char *sig_squeeze_ridge(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 4);
    fk_tube(F, pts, 2.2, "pressure ridge", 0.7);
    fk_cut_line(F, pts, 0.35, 0.3, "ridge crack", 'v', NULL);
    return "pressure ridge";
}

/* ================================================================== blight */
static const char *sig_sigil(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 8, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    double r = fmin(fk_uniform(F, 7, 9.5), F->R - 2); static const int ns[3] = { 5, 7, 8 }, ks[3] = { 2, 3, 3 };
    int pick = fk_int(F, 0, 3), n = ns[pick], stepk = ks[pick]; double a0 = fk_uniform(F, 0, 6.3);
    FkPts line = fk_pts(F, n * 20);
    for (int k = 0; k < n; k++) {
        double t0 = a0 + 2 * M_PI * k * stepk / n, t1 = a0 + 2 * M_PI * (k + 1) * stepk / n;
        double px = cx + r * cos(t0), py = cy + r * sin(t0), qx = cx + r * cos(t1), qy = cy + r * sin(t1);
        for (int m = 0; m < 20; m++) { double t = m / 19.0; line.x[k * 20 + m] = px + (qx - px) * t; line.y[k * 20 + m] = py + (qy - py) * t; }
    }
    fk_cut_line(F, line, 0.4, 0.35, "sigil", 'v', NULL);
    fk_take(F, cx, cy, r); return "sigil";
}

static const char *sig_blisters(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5, 7), 0.25, &cx, &cy, &m)) return NULL;
    int cnt; int *ok = cells_of(F, and_free(F, m), &cnt); if (!cnt) return "blistered crust";
    int n = fk_int(F, 12, 20); if (n > cnt) n = cnt; int id = fk_mat(F, "blister");
    for (int k = 0; k < n; k++) {
        int q0 = ok[fk_int(F, 0, cnt)]; double px = fk_x(F, q0 % F->n), py = fk_y(F, q0 / F->n), r = fk_uniform(F, 0.5, 0.7);
        FkWin w = fk_win(F, px, py, r + 0.3); double b = fk_win_median(F, w);
        WLOOP(w) {
            double d = hypot(fk_x(F, i) - px, fk_y(F, j) - py);
            if (d < r) { double t = d / r; raise1(F, fk_ix(F, i, j), b + 0.35 * sqrt(clip01(1 - t * t)), id); }
        }
        if (fk_random(&F->rng) < 0.3) WLOOP(w) if (hypot(fk_x(F, i) - px, fk_y(F, j) - py) < r * 0.5) F->h[fk_ix(F, i, j)] = b - 0.1;
    }
    return "blistered crust";
}

static const char *sig_spiral_mark(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    double tmax = 2 * M_PI * fk_uniform(F, 2.2, 3.0), k = fk_uniform(F, 0.55, 0.7); FkPts p = fk_pts(F, 160); double rmax = 0;
    for (int q = 0; q < 160; q++) {
        double t = tmax * q / 159, r = 0.7 + t * k / (2 * M_PI) * 2; if (r > rmax) rmax = r;
        p.x[q] = cx + r * cos(t); p.y[q] = cy + r * sin(t);
    }
    fk_cut_line(F, p, 0.4, 0.35, "spiral", 'v', NULL); fk_take(F, cx, cy, rmax + 0.5); return "spiral mark";
}

static const char *sig_sludge_delta(Fk *F) {
    double a = fk_uniform(F, 0, 2 * M_PI);
    fk_rills(F, (F->R - 1) * cos(a), (F->R - 1) * sin(a), F->R * 1.0, 1.3, 0.35, 4, "sludge", a + M_PI);
    return "sludge delta";
}

/* ================================================================== obelis */
static const char *sig_guilloche(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.0); size_t N = (size_t)F->n * F->n; double *d = fk_dist_to(F, pts, 2.6, NULL);
    uint8_t *band = fk_mask(F);
    for (size_t q = 0; q < N; q++) band[q] = d[q] < 2.4 && F->allow[q];
    double b = fk_median(F, band);
    for (size_t q = 0; q < N; q++) if (band[q]) F->h[q] = b + 0.15;
    double *ss = (double *)fk_alloc(F, sizeof(double) * (size_t)pts.n);
    for (int k = 1; k < pts.n; k++) ss[k] = ss[k - 1] + hypot(pts.x[k] - pts.x[k - 1], pts.y[k] - pts.y[k - 1]);
    for (int pi = 0; pi < 2; pi++) {
        double ph = pi ? M_PI : 0; FkPts w = fk_pts(F, pts.n);
        for (int k = 0; k < pts.n; k++) { double nx, ny; fk_pts_normal(pts, k, &nx, &ny); double o = 1.4 * sin(ss[k] * 2 * M_PI / 6 + ph); w.x[k] = pts.x[k] + nx * o; w.y[k] = pts.y[k] + ny * o; }
        fk_cut_line(F, w, 0.35, 0.3, "guilloche", 'v', band);
    }
    for (size_t q = 0; q < N; q++) if (fabs(d[q] - 2.4) < 0.15) F->h[q] -= 0.3;
    fk_paint(F, band, "guilloche band"); fk_claim(F, band); return "guilloche band";
}

static const char *sig_sun_disc(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 6); double b = fk_win_median(F, w); int id = fk_mat(F, "sun disc");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), a = atan2(Y, X);
        if (d < 5) F->h[q] = b + 0.15;
        if (fabs(d - 5) < 0.18) F->h[q] -= 0.35;
        if (fabs(d - 2.2) < 0.18) F->h[q] -= 0.35;
        if (d < 1.3) F->h[q] = b + 0.45;
        if (d > 2.5 && d < 4.6 && fabs(pmod(a * 12 / (2 * M_PI), 1) - 0.5) < 0.07 * 5 / fmax(d, 1)) F->h[q] -= 0.3;
        if (d < 5.2) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, 5.5); return "sun-disc medallion";
}

static const char *sig_scarab_trail(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 3); int id = fk_mat(F, "scarab");
    for (int k = 0; k < pts.n; k += 3) {
        double px = pts.x[k], py = pts.y[k];
        if (hypot(px, py) < F->R - 1.2) {
            FkWin w = fk_win(F, px, py, 1); double top = fk_win_median(F, w) + 0.3;
            WLOOP(w) if (hypot(fk_x(F, i) - px, fk_y(F, j) - py) < 0.5) raise1(F, fk_ix(F, i, j), top, id);
        }
    }
    return "scarab trail";
}

/* ================================================================== sundered */
static const char *sig_street_drain(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    fk_slot_plate(F, cx, cy, 6, 4.5, "drain grate", 0.5, 1.2, 0.6); return "street drain";
}

static const char *sig_blast_scorch(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 5, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    int n = fk_int(F, 8, 13);
    for (int k = 0; k < n; k++) {
        double a = fk_uniform(F, 0, 2 * M_PI);
        fk_cut_line(F, fk_walk(F, cx + 1.2 * cos(a), cy + 1.2 * sin(a), fk_uniform(F, 3, 7), 0.4, 0.15, a), 0.35, 0.3, "scorch", 'v', NULL);
    }
    fk_pit(F, cx, cy, 1.2, 0.5, "blast pit", 0); return "blast scorch";
}

/* ================================================================== thornwild / forest */
static const char *sig_leaf_litter(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 9), 0.25, &cx, &cy, &m)) return NULL;
    int n = (int)(fk_count(F, m) * F->res * F->res / 4);
    fk_scatter(F, and_free(F, m), n, 0.8, 1.2, 0.2, 0.3, "leaf", "leaf"); return "leaf litter";
}

static const char *sig_needle_litter(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 9), 0.25, &cx, &cy, &m)) return NULL;
    int n = (int)(fk_count(F, m) * F->res * F->res / 3.5);
    fk_scatter(F, and_free(F, m), n, 0.9, 1.3, 0.2, 0.25, "needle", "needle"); return "needle litter";
}

static const char *sig_creeper_pads(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5, 7), 0.25, &cx, &cy, &m)) return NULL;
    int cnt; int *ok = cells_of(F, and_free(F, m), &cnt); if (!cnt) return "creeper pads";
    int n = cnt < 9 ? cnt : 9, id = fk_mat(F, "creeper pad");
    for (int k = 0; k < n; k++) {
        int q0 = ok[fk_int(F, 0, cnt)]; double px = fk_x(F, q0 % F->n), py = fk_y(F, q0 / F->n), r = fk_uniform(F, 1.5, 2.5);
        FkWin w = fk_win(F, px, py, r + 0.3); double b = fk_win_median(F, w), a = rangle(F);
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - px, Y = fk_y(F, j) - py, d = hypot(X, Y);
            if (d < r) raise1(F, q, b + 0.3, id);
            double v = -X * sin(a) + Y * cos(a);
            if (d < r - 0.3 && fabs(v) < 0.14) F->h[q] -= 0.2;
        }
    }
    return "creeper pads";
}

static const char *sig_animal_burrow(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    fk_pit(F, cx, cy, 2.0, 0.9, "burrow", 0.3);
    double a = fk_uniform(F, 0, 2 * M_PI), sx = cx + 3 * cos(a), sy = cy + 3 * sin(a); FkWin w = fk_win(F, sx, sy, 2.6); int id = fk_mat(F, "spoil");
    WLOOP(w) { size_t q = fk_ix(F, i, j); if (hypot(fk_x(F, i) - sx, fk_y(F, j) - sy) < 2.5 && F->allow[q]) { F->h[q] += 0.25; F->kind[q] = (uint8_t)id; } }
    for (int k = 0; k < 3; k++) {
        double ta = a + M_PI + k * 0.3;
        fk_cut_line(F, fk_walk(F, cx + 2.2 * cos(ta), cy + 2.2 * sin(ta), 2, 0.4, 0.1, a + M_PI), 0.3, 0.2, "scratch", 'v', NULL);
    }
    fk_take(F, cx, cy, 5); return "animal burrow";
}

static const char *sig_deer_bed(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkWin w = fk_win(F, cx, cy, 8); int id = fk_mat(F, "deer bed");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a), e = (u / 7) * (u / 7) + (v / 4.5) * (v / 4.5);
        if (e < 1) { F->h[q] -= 0.35 * (1 - e); F->kind[q] = (uint8_t)id; }
    }
    fk_take(F, cx, cy, 7); return "deer bed";
}

static const char *sig_seep_rill(Fk *F) {
    double sx = fk_uniform(F, -0.5, 0.5) * F->R, sy = fk_uniform(F, -0.5, 0.5) * F->R;
    fk_rills(F, sx, sy, F->R * 0.9, 0.55, 0.35, 3, "seep", NAN); return "seep rill";
}

/* ================================================================== frontier */
static const char *sig_crossing_stones(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.5); int n = fk_int(F, 3, 5), id = fk_mat(F, "crossing stone");
    for (int s = 0; s < n; s++) {
        double f = 0.15 + 0.7 * s / (n > 1 ? n - 1 : 1); int k = (int)(f * (pts.n - 1));
        double px = pts.x[k], py = pts.y[k];
        if (hypot(px, py) > F->R - 5) continue;
        double a = rangle(F); FkWin w = fk_win(F, px, py, 5); double top = fk_win_median(F, w) + 0.35;
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - px, Y = fk_y(F, j) - py;
            double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
            if (fabs(u) < 3.5 && fabs(v) < 2.3) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
        }
        fk_take(F, px, py, 4);
    }
    return "mud-crossing stones";
}

static const char *sig_herring_walk(Fk *F) {
    FkPts pts = fk_curve(F, NAN, (F->R - 4) * sgn_pick(F), 0.0); double *d = fk_dist_to(F, pts, 5.0, NULL); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) m[q] = d[q] < 4.5 && F->allow[q] && F->free[q];
    if (fk_count(F, m) < 30) return NULL;
    fk_herring(F, m, rangle(F), 2.0, "brick floor", 0.4); fk_claim(F, m); return "herringbone brick walk";
}

static const char *sig_doorstep(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkWin w = fk_win(F, cx, cy, 6); double b = fk_win_median(F, w); int id = fk_mat(F, "doorstep");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        if (fabs(u) < 5 && fabs(v) < 4) { double e = (u / 3.5) * (u / 3.5) + (v / 2.5) * (v / 2.5); F->h[q] = b + 0.45 - 0.25 * clip01(1 - e); F->kind[q] = (uint8_t)id; }
        if (fabs(fmax(fabs(u) / 5, fabs(v) / 4) - 1) < 0.035) F->h[q] -= 0.3;
    }
    fk_take(F, cx, cy, 6); return "worn doorstep";
}

/* ================================================================== urban */
static const char *sig_rubble_spread(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 9), 0.25, &cx, &cy, &m)) return NULL;
    fk_scatter(F, m, (int)(fk_count(F, m) * F->res * F->res / 4), 1.0, 2.0, 0.25, 0.45, "chip", "rubble"); return "rubble spread";
}

static const char *sig_coal_holes(Fk *F) {
    int n = fk_int(F, 1, 3);
    for (int k = 0; k < n; k++) {
        double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) break;
        fk_lid(F, cx, cy, fk_uniform(F, 2.0, 2.6), "coal hole", 0, 0, 0);
        FkWin w = fk_win(F, cx, cy, 2);
        WLOOP(w) if (fabs(hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) - 1.1) < 0.15) F->h[fk_ix(F, i, j)] -= 0.3;
    }
    return "coal-hole covers";
}

static const char *sig_trench_scar(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.3); double *d = fk_dist_to(F, pts, 5.5, NULL), lim = fk_uniform(F, 3, 5); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) m[q] = d[q] < lim && F->allow[q];
    double med = fk_median(F, m), dmax = -1; double *nz = fk_noise(F, 2, 0.06, 1);
    for (size_t q = 0; q < N; q++) if (m[q]) { F->h[q] = med - 0.05 + nz[q]; if (d[q] > dmax) dmax = d[q]; }
    if (dmax < 0) dmax = 3;
    for (size_t q = 0; q < N; q++) if (fabs(d[q] - dmax) < 0.18) F->h[q] -= 0.35;
    fk_paint(F, m, "patch"); fk_claim(F, m); return "utility trench patch";
}

static const char *sig_area_grating(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double L = fk_uniform(F, 8, 11), W = fk_uniform(F, 5.5, 7);
    fk_slot_plate(F, cx, cy, L, W, "area grating", 0.5, 1.4, 0.6); return "cellar grating";
}

/* ================================================================== graveyard */
static const char *sig_lozenge_cobbles(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.8); double *d = fk_dist_to(F, pts, 5.5, NULL); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) m[q] = d[q] < 5 && F->allow[q] && F->free[q];
    if (fk_count(F, m) < 30) return NULL;
    fk_bond(F, m, rangle(F) + M_PI / 4, 2.8, 2.8, "cobble", 0.3, 0.0, 0.12, 0.35, 0.4, 0.3, 0);
    for (size_t q = 0; q < N; q++) if (m[q] && fabs(d[q] - 5) < 0.9) F->h[q] = 0.45;
    fk_claim(F, m); return "lozenge cobble path";
}

static const char *sig_cobble_drain(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.6); double *d = fk_dist_to(F, pts, 3.0, NULL); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) if (d[q] < 2.5 && F->allow[q]) { m[q] = 1; F->h[q] = -0.3 - 0.2 * (1 - d[q] / 2.5); }
    fk_scatter(F, m, (int)(fk_count(F, m) * F->res * F->res / 2.2), 1.4, 1.9, 0.25, 0.3, "dot", "drain cobble");
    fk_claim(F, m); return "cobbled drain";
}

static const char *sig_settled_grave(Fk *F) {
    double cx, cy; if (!fk_spot(F, 8, NULL, &cx, &cy)) return NULL;
    double L = fmin(fk_uniform(F, 18, 26), F->R * 1.3), W = L / 2, a = rangle(F); FkWin w = fk_win(F, cx, cy, L / 2 + 1); int id = fk_mat(F, "settled grave");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a), e = fmax(fabs(u) / (L / 2), fabs(v) / (W / 2));
        if (e < 1) { F->h[q] -= 0.45 * clip01((1 - e) * 3); F->kind[q] = (uint8_t)id; }
    }
    fk_take(F, cx, cy, L / 2); return "settled grave";
}

/* ================================================================== highland */
static const char *sig_moss_bog_pools(Fk *F) {
    int n = fk_int(F, 2, 4); size_t N = (size_t)F->n * F->n;
    for (int k = 0; k < n; k++) {
        double cx, cy; uint8_t *m;
        if (!fk_patch(F, fk_uniform(F, 2.5, 5), 0.25, &cx, &cy, &m)) break;
        uint8_t *rim = rim_of(F, m, 1.0);
        for (size_t q = 0; q < N; q++) if (rim[q]) F->h[q] += 0.3;
        fk_pool(F, m, 0.35, "bog pool", 1, fk_median(F, m) - 0.35);
    }
    return "moss-rimmed bog pools";
}

static const char *sig_striated_rock(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 8), 0.25, &cx, &cy, &m)) return NULL;
    and_free(F, m); size_t N = (size_t)F->n * F->n; double b = fk_median(F, m) + 0.3, a = rangle(F);
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double v = -fk_x(F, i) * sin(a) + fk_y(F, j) * cos(a);
        F->h[q] = fabs(pmod(v + 2, 4) - 2) < 0.12 ? b - 0.2 : b;
    }
    (void)N;
    fk_poly_cracks(F, m, 8, 0.45, 0.4, "rock joint", 0);
    fk_paint(F, m, "glacial slab"); fk_claim(F, m); return "striated glacial slab";
}

static const char *sig_ford_cobbles(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 1); double *d = fk_dist_to(F, pts, 4.5, NULL); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) if (d[q] < 4 && F->allow[q]) { m[q] = 1; if (F->h[q] > -0.4) F->h[q] = -0.4; }
    fk_scatter(F, m, (int)(fk_count(F, m) * F->res * F->res / 2.5), 1.4, 2.0, 0.3, 0.4, "dot", "ford cobble");
    fk_claim(F, m); return "cobbled ford";
}

/* ================================================================== coast */
static const char *sig_limpet_scars(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5, 8), 0.25, &cx, &cy, &m)) return NULL;
    int cnt; int *ok = cells_of(F, m, &cnt); if (!cnt) return "limpet scars";
    int n = cnt < 8 ? cnt : 8;
    for (int k = 0; k < n; k++) {
        int q0 = ok[fk_int(F, 0, cnt)]; double px = fk_x(F, q0 % F->n), py = fk_y(F, q0 / F->n), a = rangle(F);
        FkWin w = fk_win(F, px, py, 2);
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - px, Y = fk_y(F, j) - py;
            double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a), e = (u / 1.4) * (u / 1.4) + (v / 1.0) * (v / 1.0);
            if (fabs(e - 1) < 0.25) F->h[q] -= 0.3;
            if (e < 0.4) F->h[q] += 0.3;
        }
    }
    return "limpet scars";
}

static const char *sig_kelp_mat(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 3, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    int n = fk_int(F, 5, 9);
    for (int k = 0; k < n; k++) {
        double sx = cx + fk_normal(F, 0, 1), sy = cy + fk_normal(F, 0, 1);
        fk_tube(F, fk_walk(F, sx, sy, fk_uniform(F, 6, 12), 0.4, 0.25, NAN), 0.95, "kelp", 0.7);
    }
    return "kelp mat";
}

static const char *sig_scour_pothole(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 3, 4.5); fk_pit(F, cx, cy, r, 0.6, "pothole", 0.1);
    uint8_t *m = fk_mask(F); FkWin w = fk_win(F, cx, cy, r * 0.6);
    WLOOP(w) if (hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) < r * 0.6) m[fk_ix(F, i, j)] = 1;
    fk_scatter(F, m, fk_int(F, 4, 7), 1.2, 1.6, 0.3, 0.4, "dot", "pebble");
    fk_take(F, cx, cy, r); return "scour pothole";
}

static const char *sig_clints_grikes(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 8), 0.25, &cx, &cy, &m)) return NULL;
    and_free(F, m); size_t N = (size_t)F->n * F->n; double b = fk_median(F, m) + 0.35;
    for (size_t q = 0; q < N; q++) if (m[q]) F->h[q] = b;
    fk_poly_cracks(F, m, fk_uniform(F, 7, 10), 0.55, 0.6, "grike", 0);
    fk_paint(F, m, "clint"); fk_claim(F, m); return "clints and grikes";
}

/* ================================================================== badlands */
static const char *sig_badland_rills(Fk *F) {
    double a = fk_uniform(F, 0, 2 * M_PI); int n = fk_int(F, 2, 4);
    for (int k = 0; k < n; k++) {
        double t = a + k * 0.5;
        fk_rills(F, (F->R - 1) * cos(t), (F->R - 1) * sin(t), F->R * 1.1, 0.55, 0.4, 4, "rill", t + M_PI);
    }
    return "rill network";
}

static const char *sig_desert_pavement(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6, 9), 0.25, &cx, &cy, &m)) return NULL;
    and_free(F, m);
    fk_voronoi(F, m, (int)(4 * F->R * F->R / 4.5), "desert pavement", fk_median(F, m) + 0.2, 0.25, 0.4, 0.3, 0.3, 0.05);
    return "desert pavement";
}

static const char *sig_alluvial_fan(Fk *F) {
    double a = fk_uniform(F, 0, 2 * M_PI), ax = (F->R - 1) * cos(a), ay = (F->R - 1) * sin(a); int n = fk_int(F, 5, 8);
    for (int k = 0; k < n; k++) {
        double h = a + M_PI + fk_uniform(F, -0.6, 0.6), len = F->R * fk_uniform(F, 0.6, 1.0);
        fk_cut_line(F, fk_walk(F, ax, ay, len, 0.4, 0.15, h), 0.45, 0.3, "fan channel", 'u', NULL);
    }
    return "alluvial fan";
}

/* ================================================================== dungeon */
static const char *sig_hearth_ring(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 3.5, 4.5); int n = fk_int(F, 8, 12);
    fk_ring_of_stones(F, cx, cy, r, n, 1.3, "hearth stone", 0.3); return "hearth";
}

static const char *sig_postholes(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0, 0.0); int n = fk_int(F, 3, 5);
    for (int s = 0; s < n; s++) {
        double f = 0.2 + 0.6 * s / (n > 1 ? n - 1 : 1); int k = (int)(f * (pts.n - 1));
        if (hypot(pts.x[k], pts.y[k]) < F->R - 2) fk_pit(F, pts.x[k], pts.y[k], 1.1, 0.8, "posthole", 0.0);
    }
    return "postholes";
}

static const char *sig_door_scrape(Fk *F) {
    double t = fk_uniform(F, 0, 6.3), cx = (F->R - 2) * cos(t), cy = (F->R - 2) * sin(t), r = fk_uniform(F, 7, 11), a0 = t + M_PI;
    FkPts arc = fk_pts(F, 40);
    for (int k = 0; k < 40; k++) { double an = a0 - 0.2 + 1.4 * k / 39; arc.x[k] = cx + r * cos(an); arc.y[k] = cy + r * sin(an); }
    for (int o = 0; o < 2; o++) {
        double off = o ? 0.9 : 0; FkPts p = fk_pts(F, 40);
        for (int k = 0; k < 40; k++) { p.x[k] = cx + (r - off) * (arc.x[k] - cx) / r; p.y[k] = cy + (r - off) * (arc.y[k] - cy) / r; }
        fk_cut_line(F, p, 0.35, 0.3, "door scrape", 'v', NULL);
    }
    return "door scrape arcs";
}

static const char *sig_straw_patch(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5, 7), 0.25, &cx, &cy, &m)) return NULL;
    fk_scatter(F, m, (int)(fk_count(F, m) * F->res * F->res / 3), 1.0, 1.5, 0.2, 0.25, "needle", "straw"); return "straw bedding";
}

/* ================================================================== temple */
static const char *sig_libation_channel(Fk *F) {
    double cx = 0, cy = 0; if (!fk_spot(F, 4, NULL, &cx, &cy)) { cx = 0; cy = 0; }
    double a = fk_uniform(F, 0, 2 * M_PI);
    FkPts p = fk_line(F, cx, cy, cx + F->R * 1.3 * cos(a), cy + F->R * 1.3 * sin(a), 40);
    fk_cut_line(F, p, 0.55, 0.45, "libation channel", 'u', NULL);
    fk_lid(F, cx, cy, 1.8, "libation basin", 0, 0, 0);
    FkWin w = fk_win(F, cx, cy, 1.5);
    WLOOP(w) if (hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) < 1.4) F->h[fk_ix(F, i, j)] -= 0.5;
    return "libation channel";
}

static const char *sig_clamp_repair(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = rangle(F); FkPts crack = fk_pts(F, 30);
    for (int k = 0; k < 30; k++) {
        double t = -5 + 10.0 * k / 29;
        crack.x[k] = cx + t * cos(a) - 0.3 * sin(t) * sin(a); crack.y[k] = cy + t * sin(a) + 0.3 * sin(t) * cos(a);
    }
    fk_cut_line(F, crack, 0.4, 0.45, "crack", 'v', NULL);
    int id = fk_mat(F, "clamp slot");
    for (int s = 0; s < 2; s++) {
        double t = s ? 2.5 : -2.5, px = cx + t * cos(a), py = cy + t * sin(a), ba = a + M_PI / 2; FkWin w = fk_win(F, px, py, 2);
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - px, Y = fk_y(F, j) - py;
            double u = X * cos(ba) + Y * sin(ba), v = -X * sin(ba) + Y * cos(ba);
            if (fabs(u) < 1.6 && fabs(v) < 0.5 + 0.25 * fabs(u)) { F->h[q] -= 0.35; F->kind[q] = (uint8_t)id; }
        }
    }
    fk_take(F, cx, cy, 5); return "dovetail clamp repair";
}

static const char *sig_mosaic_field(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5, 7), 0.25, &cx, &cy, &m)) return NULL;
    and_free(F, m); double b = fk_median(F, m) + 0.1;
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double gx = pmod(fk_x(F, i) + 0.6, 1.2) - 0.6, gy = pmod(fk_y(F, j) + 0.6, 1.2) - 0.6;
        F->h[q] = fmax(fabs(gx), fabs(gy)) < 0.46 ? b + 0.2 : b;
    }
    fk_paint(F, m, "tesserae"); fk_claim(F, m); return "tessellated mosaic";
}

const FkDetail FK_SIG_D[] = {
    {"sump_gutter", sig_sump_gutter}, {"framed_puddle", sig_framed_puddle}, {"ore_spill", sig_ore_spill},
    {"serpent_scales", sig_serpent_scales}, {"slither_trail", sig_slither_trail}, {"root_cracked_slab", sig_root_cracked_slab},
    {"fumarole", sig_fumarole}, {"crust_plates", sig_crust_plates}, {"frost_fern", sig_frost_fern},
    {"geo_fissure", sig_geo_fissure}, {"ice_wedges", sig_ice_wedges}, {"corrugated_sheet", sig_corrugated_sheet},
    {"cable_run", sig_cable_run}, {"splintered_slab", sig_splintered_slab}, {"sunoko", sig_sunoko},
    {"tsukubai", sig_tsukubai}, {"doma_hearth", sig_doma_hearth}, {"tendon_bands", sig_tendon_bands},
    {"bone_plates", sig_bone_plates}, {"burrow_trail", sig_burrow_trail}, {"column_drums", sig_column_drums},
    {"salt_pan", sig_salt_pan}, {"dry_watercourse", sig_dry_watercourse}, {"perforated_panel", sig_perforated_panel},
    {"light_strip", sig_light_strip}, {"plate_breach", sig_plate_breach}, {"chitin_scales", sig_chitin_scales},
    {"breach_crater", sig_breach_crater}, {"slime_trail", sig_slime_trail}, {"bar_grating", sig_bar_grating},
    {"anchor_bolts", sig_anchor_bolts}, {"oil_sump", sig_oil_sump}, {"ash_footprints", sig_ash_footprints},
    {"squeeze_ridge", sig_squeeze_ridge}, {"sigil", sig_sigil}, {"blisters", sig_blisters},
    {"spiral_mark", sig_spiral_mark}, {"sludge_delta", sig_sludge_delta}, {"guilloche", sig_guilloche},
    {"sun_disc", sig_sun_disc}, {"scarab_trail", sig_scarab_trail}, {"street_drain", sig_street_drain},
    {"blast_scorch", sig_blast_scorch}, {"leaf_litter", sig_leaf_litter}, {"needle_litter", sig_needle_litter},
    {"creeper_pads", sig_creeper_pads}, {"animal_burrow", sig_animal_burrow}, {"deer_bed", sig_deer_bed},
    {"seep_rill", sig_seep_rill}, {"crossing_stones", sig_crossing_stones}, {"herring_walk", sig_herring_walk},
    {"doorstep", sig_doorstep}, {"rubble_spread", sig_rubble_spread}, {"coal_holes", sig_coal_holes},
    {"trench_scar", sig_trench_scar}, {"area_grating", sig_area_grating}, {"lozenge_cobbles", sig_lozenge_cobbles},
    {"cobble_drain", sig_cobble_drain}, {"settled_grave", sig_settled_grave}, {"moss_bog_pools", sig_moss_bog_pools},
    {"striated_rock", sig_striated_rock}, {"ford_cobbles", sig_ford_cobbles}, {"limpet_scars", sig_limpet_scars},
    {"kelp_mat", sig_kelp_mat}, {"scour_pothole", sig_scour_pothole}, {"clints_grikes", sig_clints_grikes},
    {"badland_rills", sig_badland_rills}, {"desert_pavement", sig_desert_pavement}, {"alluvial_fan", sig_alluvial_fan},
    {"hearth_ring", sig_hearth_ring}, {"postholes", sig_postholes}, {"door_scrape", sig_door_scrape},
    {"straw_patch", sig_straw_patch}, {"libation_channel", sig_libation_channel}, {"clamp_repair", sig_clamp_repair},
    {"mosaic_field", sig_mosaic_field},
    {NULL, NULL}
};
