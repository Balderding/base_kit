/* fk_sig_c.c: floor details ported from floorkit/signatures.py (boardwalk_edge ... snow_drift). */
#include "fk.h"

#define NN ((size_t)F->n * F->n)
#define LOOP_ALL for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++)
#define LOOP_WIN(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)

static double pmod(double a, double b) { return fmod(fmod(a, b) + b, b); }
static double clip01(double x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

/* spot(), falling back to the centre of the base (the Python's "else np.zeros(2)") */
static void spot0(Fk *F, double r, double *cx, double *cy) {
    if (!fk_spot(F, r, NULL, cx, cy)) { *cx = 0; *cy = 0; }
}

/* round dome: cells within rl of (cx,cy) raised to median(window)+amp*(1-(d/rl)^2) */
static void dome(Fk *F, double cx, double cy, double rl, double winr, double amp, const char *name) {
    FkWin w = fk_win(F, cx, cy, winr); double b = fk_win_median(F, w); int id = fk_mat(F, name);
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d < rl) { double top = b + amp * clip01(1 - (d / rl) * (d / rl)); if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
    }
}

/* ------------------------------------------------------------------ band helpers */
typedef struct { FkPts pts; double *d, *s; uint8_t *m; } Band;

static Band band(Fk *F, double w, double bend, int has_off, double offset) {
    Band b; double off = has_off ? offset : fk_uniform(F, -0.45, 0.45) * F->R;
    b.pts = fk_curve(F, NAN, off, bend);
    b.d = fk_dist_to(F, b.pts, w / 2 + 1.0, &b.s);
    b.m = fk_mask(F);
    for (size_t q = 0; q < NN; q++) b.m[q] = b.d[q] < w / 2 && F->allow[q];
    return b;
}

static void boards_across(Fk *F, const uint8_t *m, const double *s, double pitch, double gap, double top, const char *name) {
    for (size_t q = 0; q < NN; q++) if (m[q]) {
        double k = pmod(s[q], pitch), h = top;
        if (k < gap) h = top - 0.4;
        if (fabs(k - pitch * 0.55) < 0.12) h = top - 0.15;
        F->h[q] = h;
    }
    fk_paint(F, m, name); fk_claim(F, m);
}

/* ------------------------------------------------------------------ details */
static const char *sig_boardwalk_edge(Fk *F) {
    double w = fk_uniform(F, 7, 11), sgn = fk_int(F, 0, 2) ? 1 : -1;
    Band b = band(F, w, 0.0, 1, (F->R - w / 2 + 1.5) * sgn);
    boards_across(F, b.m, b.s, fk_uniform(F, 2.8, 3.4), 0.3, 0.55, "boardwalk");
    for (size_t q = 0; q < NN; q++)
        if (b.m[q] && fabs(b.d[q] - (w / 2 - 0.9)) < 0.45 && fabs(pmod(b.s[q] + 2.2, 4.4) - 2.2) < 0.45) F->h[q] = 0.75;
    return "boardwalk";
}

static const char *sig_plank_crossing(Fk *F) {
    Band b = band(F, fk_uniform(F, 6, 9), 0.5, 0, 0);
    boards_across(F, b.m, b.s, fk_uniform(F, 2.6, 3.2), 0.3, 0.3, "plank crossing");
    return "plank crossing";
}

static const char *sig_tram_rails(Fk *F) {
    FkPts pts = fk_curve(F, NAN, fk_uniform(F, -0.3, 0.3) * F->R, 1.0);
    double g = fmin(25.6, F->R * 1.1);
    for (int sg = -1; sg <= 1; sg += 2) {
        FkPts rp = fk_offset(F, pts, sg * g / 2);
        double *d = fk_dist_to(F, rp, 2.0, NULL);
        uint8_t *rail = fk_mask(F), *cl = fk_mask(F);
        for (size_t q = 0; q < NN; q++) {
            rail[q] = d[q] < 1.0 && F->allow[q]; cl[q] = d[q] < 1.6;
            if (rail[q]) { F->h[q] = 0.15; if (fabs(d[q] - 0.1) < 0.28) F->h[q] = -0.35; }
        }
        fk_paint(F, rail, "tram rail"); fk_claim(F, cl);
    }
    return "tram rails";
}

static const char *sig_kerbed_plot(Fk *F) {
    double L = fmin(fk_uniform(F, 20, 30), F->R * 1.5), W = L * 0.43, cx, cy;
    spot0(F, W / 2 + 1, &cx, &cy);
    double a = fk_uniform(F, 0, M_PI); FkWin w = fk_win(F, cx, cy, L / 2 + 1.5); double b = fk_win_median(F, w);
    int id = fk_mat(F, "kerbed plot");
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        int out = fabs(u) < L / 2 && fabs(v) < W / 2, inn = fabs(u) < L / 2 - 1.3 && fabs(v) < W / 2 - 1.3;
        if (out && !inn) F->h[q] = b + 0.45;
        if (inn) F->h[q] = b + 0.1 + 0.12 * sin(u * 5.1) * sin(v * 4.3);
        if (out) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, L / 2 + 0.5);
    return "kerbed plot";
}

static const char *sig_flag_path(Fk *F) {
    Band b = band(F, fk_uniform(F, 9, 13), 1.2, 0, 0);
    fk_voronoi(F, b.m, (int)(4 * F->R * F->R / fk_uniform(F, 25, 49)), "flagstone", 0.3, 0.25, 0.4, 0.45, 0.35, 0.05);
    fk_claim(F, b.m);
    return "flagstone path";
}

static const char *sig_open_grave(Fk *F) {
    double L = fmin(fk_uniform(F, 14, 20), F->R * 1.1), W = L * 0.42, cx, cy;
    spot0(F, W, &cx, &cy);
    double a = fk_uniform(F, 0, M_PI); FkWin w = fk_win(F, cx, cy, L / 2 + W); double b = fk_win_median(F, w);
    int id = fk_mat(F, "open grave");
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        int pit = fabs(u) < L / 2 && fabs(v) < W / 2, sp = fabs(u) < L / 2 && v > W / 2 + 0.2 && v < W / 2 + 3.5;
        if (pit) F->h[q] = b - 1.0;
        if (sp) { double t = b + 0.9 * sin(M_PI * (v - W / 2 - 0.2) / 3.3) * cos(M_PI * u / L / 1.2); if (t > F->h[q]) F->h[q] = t; }
        if (pit || sp) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, L / 2 + 1);
    return "open grave";
}

static const char *sig_hummocks(Fk *F) {
    int n = fk_int(F, 2, 4);
    for (int k = 0; k < n; k++) {
        double cx, cy;
        if (!fk_spot(F, 4, NULL, &cx, &cy)) break;
        double r = fk_uniform(F, 3.5, 6);
        dome(F, cx, cy, r, r, 1.2, "hummock");
        fk_take(F, cx, cy, r);
    }
    return "sphagnum hummocks";
}

static const char *sig_peat_gully(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0.0, 3.0);
    fk_cut_line(F, pts, fk_uniform(F, 2.5, 4), 0.7, "peat gully", 'f', NULL);
    int k = (int)(fk_uniform(F, 0.3, 0.7) * pts.n);
    fk_cut_line(F, fk_walk(F, pts.x[k], pts.y[k], fk_uniform(F, 5, 10), 0.4, 0.4, NAN), 1.8, 0.55, "peat gully", 'f', NULL);
    double *d = fk_dist_to(F, pts, 2.7, NULL); uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < NN; q++) m[q] = d[q] < 2.2;
    fk_claim(F, m);
    return "peat gully";
}

static const char *sig_rock_pools(Fk *F) {
    int n = fk_int(F, 2, 4);
    for (int k = 0; k < n; k++) {
        double cx, cy;
        if (!fk_spot(F, 3, NULL, &cx, &cy)) break;
        uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 2.2, 4.5), 0.3, 3); fk_and(F, m, F->allow);
        fk_pool(F, m, 0.7, "tide pool", 1, fk_median(F, m) - 0.7);
    }
    for (int k = 0; k < 2; k++) fk_cut_line(F, fk_curve(F, NAN, 0.0, 0.4), 0.45, 0.4, "rock joint", 'v', NULL);
    return "tide pools";
}

static const char *sig_strandline(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0.0, 2.5);
    for (int k = 0; k < pts.n; k++) pts.y[k] += 0.8 * sin(9.0 * k / (pts.n - 1));
    fk_tube(F, pts, 1.2, "strandline", 0.7);
    for (int k = 0; k < pts.n; k += 6) {
        if (hypot(pts.x[k], pts.y[k]) >= F->R - 1.5) continue;
        FkWin w = fk_win(F, pts.x[k], pts.y[k], 1.2); double top = fk_win_median(F, w) + 0.35; int id = fk_mat(F, "wrack");
        LOOP_WIN(w) {
            size_t q = fk_ix(F, i, j);
            if (hypot(fk_x(F, i) - pts.x[k], fk_y(F, j) - pts.y[k]) < 0.9 && top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; }
        }
    }
    return "strandline";
}

static const char *sig_pit_and_mound(Fk *F) {
    double cx, cy; spot0(F, 5, &cx, &cy);
    double a = fk_uniform(F, 0, 2 * M_PI), r = fk_uniform(F, 3.5, 5), ox = cos(a) * r * 1.3, oy = sin(a) * r * 1.3;
    fk_pit(F, cx - ox / 2, cy - oy / 2, r, 1.0, "windthrow pit", 0.0);
    dome(F, cx + ox / 2, cy + oy / 2, r * 1.1, r * 1.2, 1.3, "root mound");
    for (int k = 0; k < 4; k++) {
        double b = a + M_PI + fk_uniform(F, -1, 1), dx = cos(b), dy = sin(b);
        double p0x = cx - ox / 2 + dx * r * 0.8, p0y = cy - oy / 2 + dy * r * 0.8;
        fk_tube(F, fk_line(F, p0x, p0y, p0x + 2.5 * dx, p0y + 2.5 * dy, 8), 1.0, "root", 0.4);
    }
    fk_take(F, cx, cy, r * 1.8);
    return "pit and mound";
}

static const char *sig_fallen_log(Fk *F) {
    FkPts pts = fk_curve(F, NAN, fk_uniform(F, -0.4, 0.4) * F->R, 0.6);
    double w = fk_uniform(F, 5, 7), r = w / 2, *s, *d = fk_dist_to(F, pts, r + 0.5, &s), smax = 0;
    for (size_t q = 0; q < NN; q++) if (d[q] < INFINITY && s[q] > smax) smax = s[q];
    double sb = smax * fk_uniform(F, 0.3, 0.7); uint8_t *on = fk_mask(F), *cl = fk_mask(F);
    for (size_t q = 0; q < NN; q++) {
        cl[q] = d[q] < r + 0.5; on[q] = d[q] < r && F->allow[q];
        if (!on[q]) continue;
        double top = 1.4 * sqrt(clip01(1 - (d[q] / r) * (d[q] / r)));
        if (top > F->h[q]) F->h[q] = top;
        if (fabs(d[q] - r * 0.35) < 0.14 || fabs(d[q] - r * 0.75) < 0.14) F->h[q] -= 0.25;
        if (fabs(s[q] - sb) < 0.35) F->h[q] -= 0.5;
    }
    fk_paint(F, on, "fallen log"); fk_claim(F, cl);
    return "fallen log";
}

static const char *sig_dry_wash(Fk *F) {
    Band b = band(F, fk_uniform(F, 10, 15), 3.0, 0, 0);
    for (size_t q = 0; q < NN; q++) if (b.m[q]) F->h[q] = fmin(F->h[q], -0.8) + 0.05 * sin(b.s[q] * 1.3);
    fk_paint(F, b.m, "wash bed");
    double *nz = fk_noise(F, 2.5, 1.0, 1); uint8_t *sp = fk_mask(F);
    for (size_t q = 0; q < NN; q++) sp[q] = b.m[q] && nz[q] > 0.35;
    fk_pebbles(F, (int)(fk_count(F, sp) * F->res * F->res / 2.5), sp, 0.5, 0.75, 0.25, 0.4, "wash gravel");
    fk_cut_line(F, b.pts, 1.0, 0.3, "low-flow thread", 'u', NULL);
    fk_claim(F, b.m);
    return "dry wash";
}

static const char *sig_oubliette(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 6.5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 4, 5.5); FkWin w = fk_win(F, cx, cy, r + 2); double b = fk_win_median(F, w);
    int sq = fk_random(&F->rng) < 0.5; double a = sq ? fk_uniform(F, 0, M_PI) : 0; int id = fk_mat(F, "oubliette");
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d;
        if (sq) { double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a); d = fmax(fabs(u), fabs(v)); }
        else d = hypot(X, Y);
        if (d >= r && d < r + 1.6) F->h[q] = b + 0.3;
        if (fabs(d - (r + 1.6)) < 0.15) F->h[q] -= 0.35;
        if (d < r) F->h[q] = b - 1.5;
        if (d < r + 1.6) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r + 2);
    return "oubliette shaft";
}

static const char *sig_floor_ring(Fk *F) {
    int n = fk_int(F, 1, 3);
    for (int k = 0; k < n; k++) {
        double cx, cy;
        if (!fk_spot(F, 3, NULL, &cx, &cy)) break;
        double a = fk_uniform(F, 0, M_PI); FkWin w = fk_win(F, cx, cy, 3); double b = fk_win_median(F, w); int id = fk_mat(F, "ring plate");
        LOOP_WIN(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
            double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
            int pl = fabs(u) < 1.8 && fabs(v) < 1.8;
            if (pl) { F->h[q] = b + 0.1; if (fabs(fmax(fabs(u), fabs(v)) - 1.8) < 0.15) F->h[q] -= 0.3; }
            int ring = fabs(hypot(u, v + 1.6) - 1.5) < 0.5;
            if (ring && b + 0.45 > F->h[q]) F->h[q] = b + 0.45;
            if (pl || ring) F->kind[q] = (uint8_t)id;
        }
        fk_take(F, cx, cy, 3.5);
    }
    return "floor ring";
}

static const char *sig_culvert(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0.0, 0.3); double w = fk_uniform(F, 2.2, 3.2), *s, *d = fk_dist_to(F, pts, w / 2 + 1.8, &s);
    fk_cut_line(F, pts, w, 0.8, "culvert", 'f', NULL);
    uint8_t *cap = fk_mask(F), *cl = fk_mask(F);
    for (size_t q = 0; q < NN; q++) {
        cl[q] = d[q] < w / 2 + 1.3;
        double k = pmod(s[q], 14);
        cap[q] = d[q] < w / 2 + 1.2 && k < 7 && F->allow[q];
        if (cap[q]) { F->h[q] = 0.25; if (fabs(k - 0.2) < 0.2 || fabs(k - 6.8) < 0.2) F->h[q] -= 0.35; }
    }
    fk_paint(F, cap, "cap slab"); fk_claim(F, cl);
    return "capped culvert";
}

static const char *sig_opus_star(Fk *F) {
    double cx, cy; spot0(F, 8, &cx, &cy);
    double R = fmin(fk_uniform(F, 8, 13), F->R - 1.5); FkWin w = fk_win(F, cx, cy, R + 0.5);
    double a0 = fk_uniform(F, 0, 1), octr = R * 0.42, b = fk_win_median(F, w), q4 = M_PI / 4, q8 = M_PI / 8; int id = fk_mat(F, "opus sectile");
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), a = atan2(Y, X) + a0;
        double am = pmod(a, q4) - q8;
        double od = d * cos(am) / cos(q8), sa = fabs(pmod(a + q8, q4) - q8);
        double tip = octr + (R - octr) * (1 - sa / q8);
        int inside = d < tip || od < octr;
        int joints = fabs(od - octr) < 0.16 || (fabs(d - tip) < 0.16 && d > octr) || (fabs(am) * d < 0.16 && od > octr && d < tip);
        if (d < R + 0.3) F->h[q] = b;
        if (inside) F->h[q] = b + 0.2;
        if (joints) F->h[q] -= 0.35;
        if (fabs(d - R) < 0.16) F->h[q] -= 0.35;
        if (d < R) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, R);
    return "opus sectile star";
}

static const char *sig_stylobate(Fk *F) {
    double a = fk_uniform(F, 0, M_PI), off = fk_uniform(F, -0.2, 0.3) * F->R; int n = fk_int(F, 2, 4); double tread = fk_uniform(F, 2.5, 3.5);
    double *u = fk_field(F, 0); uint8_t *pos = fk_mask(F), *cl = fk_mask(F);
    LOOP_ALL { size_t q = fk_ix(F, i, j); u[q] = fk_x(F, i) * cos(a) + fk_y(F, j) * sin(a) - off; pos[q] = u[q] > 0; cl[q] = u[q] > -0.5; }
    for (int k = 0; k < n; k++)
        for (size_t q = 0; q < NN; q++) {
            if (u[q] > k * tread && F->allow[q]) { if (k == 0) F->h[q] = 0.6; else F->h[q] = fmax(F->h[q], 0.6 * (k + 1)); }
            if (fabs(u[q] - k * tread - 0.25) < 0.15) F->h[q] -= 0.25;
        }
    fk_paint(F, pos, "stylobate"); fk_claim(F, cl);
    return "stylobate steps";
}

static const char *sig_pick_marks(Fk *F) {
    int n = fk_int(F, 3, 6);
    for (int g = 0; g < n; g++) {
        double cx, cy;
        if (!fk_spot(F, 2.2, NULL, &cx, &cy)) { cx = fk_uniform(F, -0.5, 0.5) * F->R; cy = fk_uniform(F, -0.5, 0.5) * F->R; }
        double a = fk_uniform(F, 0, M_PI); int m = fk_int(F, 4, 8);
        for (int k = 0; k < m; k++) {
            double o = (k - 3) * 0.9, ccx = cx + o * cos(a), ccy = cy + o * sin(a);
            FkPts arc = fk_pts(F, 6);
            for (int t = 0; t < 6; t++) {
                double tt = -0.5 + t / 5.0;
                arc.x[t] = ccx + 1.3 * cos(a + M_PI / 2 + tt) - 1.3 * cos(a + M_PI / 2);
                arc.y[t] = ccy + 1.3 * sin(a + M_PI / 2 + tt) - 1.3 * sin(a + M_PI / 2);
            }
            fk_cut_line(F, arc, 0.45, 0.3, "pick mark", 'u', NULL);
        }
        fk_take(F, cx, cy, 3);
    }
    return "pick marks";
}

static const char *sig_blast_scar(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 2.8, 4.2), 0.4, 6); fk_and(F, m, F->allow);
    double b = fk_median(F, m), *dd = fk_edt(F, m, NULL);
    for (size_t q = 0; q < NN; q++) if (m[q]) F->h[q] = b - fmin(dd[q], 1.6) * 0.45 - (dd[q] > 1.0 ? 0.2 : 0.0);
    fk_paint(F, m, "blast scar");
    double a = fk_uniform(F, 0, 6.3);
    for (int k = 0; k < 3; k++) fk_pit(F, cx + 2.8 * cos(a + k * 0.7), cy + 2.8 * sin(a + k * 0.7), 0.5, 0.45, "drill hole", 0.0);
    fk_take(F, cx, cy, 4.5);
    return "blast scar";
}

static const char *sig_crust_path(Fk *F) {
    Band b = band(F, fk_uniform(F, 8, 12), 2.0, 0, 0);
    fk_pool(F, b.m, 0.8, "lava", 1, -0.8);
    double ang = atan2(b.pts.y[b.pts.n - 1] - b.pts.y[0], b.pts.x[b.pts.n - 1] - b.pts.x[0]) + M_PI / 2 + fk_uniform(F, -0.4, 0.4);
    FkPts path = fk_curve(F, ang, 0.0, 0.8); double w = fk_uniform(F, 2, 3), *pd = fk_dist_to(F, path, w + 0.5, NULL);
    uint8_t *on = fk_mask(F), *pm = fk_mask(F);
    for (size_t q = 0; q < NN; q++) {
        on[q] = pd[q] < w && F->allow[q]; pm[q] = on[q] && b.m[q];
        if (pm[q]) {
            double x = fk_x(F, (int)(q % F->n)), y = fk_y(F, (int)(q / F->n));
            F->h[q] = 0.25 + 0.1 * sin(x * 1.7) * sin(y * 1.3);
            if (fabs(pd[q] - w) < 0.2) F->h[q] = -0.2;
        }
    }
    fk_paint(F, pm, "crust path"); fk_claim(F, on);
    return "crust path over lava";
}

static const char *sig_tumulus(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 4, 6);
    dome(F, cx, cy, r, r, 0.65, "tumulus");
    double a = fk_uniform(F, 0, M_PI); FkPts crack = fk_pts(F, 20);
    for (int k = 0; k < 20; k++) {
        double t = -r * 0.8 + 1.6 * r * k / 19.0;
        crack.x[k] = cx + t * cos(a) - 0.3 * sin(t * 2) * sin(a);
        crack.y[k] = cy + t * sin(a) + 0.3 * sin(t * 2) * cos(a);
    }
    fk_cut_line(F, crack, 0.55, 0.6, "tumulus crack", 'v', NULL);
    fk_take(F, cx, cy, r);
    return "tumulus";
}

static const char *sig_duckboard_trench(Fk *F) {
    Band b = band(F, fk_uniform(F, 12, 16), 0.8, 0, 0);
    double *nz = fk_noise(F, 1.2, 0.15, 1); uint8_t *db = fk_mask(F);
    for (size_t q = 0; q < NN; q++) if (b.m[q]) {
        F->h[q] = -1.0 + nz[q];
        if (b.d[q] < 3.6 && pmod(b.s[q], 2.15) > 0.35) db[q] = 1;
    }
    fk_paint(F, b.m, "trench floor");
    for (size_t q = 0; q < NN; q++) if (db[q]) F->h[q] = -0.5;
    fk_paint(F, db, "duckboard"); fk_claim(F, b.m);
    return "duckboard trench";
}

static const char *sig_sump_pit(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    double r = fk_uniform(F, 1.6, 2.5); FkWin w = fk_win(F, cx, cy, r + 1.5); double b = fk_win_median(F, w); int id = fk_mat(F, "sump");
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), a = atan2(Y, X);
        int ring = d >= r && d < r + 1.1;
        if (ring) { F->h[q] = b + 0.2; if (fabs(pmod(a * 9 / M_PI, 1.0) - 0.5) < 0.08) F->h[q] -= 0.3; }
        if (d < r) F->h[q] = b - 1.0;
        if (d < r + 1.1) F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, r + 1.5);
    return "sump pit";
}

static const char *sig_buried_steps(Fk *F) {
    double cx, cy; spot0(F, 5, &cx, &cy);
    double a = fk_uniform(F, 0, 2 * M_PI); FkWin w = fk_win(F, cx, cy, 7); double b = fk_win_median(F, w);
    double W = fk_uniform(F, 7, 10), tread = 1.8; int n = fk_int(F, 3, 5), id = fk_mat(F, "buried steps");
    double *nz = fk_noise(F, 1.5, 1.0, 1);
    LOOP_WIN(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        double u = X * cos(a) + Y * sin(a), v = -X * sin(a) + Y * cos(a);
        if (!(fabs(v) < W / 2 && u > -n * tread / 2 && u < n * tread / 2)) continue;
        double uu = u + n * tread / 2, step = floor(uu / tread);
        F->h[q] = b + 0.3 - 0.3 * step;
        if (fabs(pmod(uu, tread)) < 0.15) F->h[q] -= 0.2;
        if (fabs(v) > W / 2 - 2 && nz[q] > 0 && b + 0.1 > F->h[q]) F->h[q] = b + 0.1;
        F->kind[q] = (uint8_t)id;
    }
    fk_take(F, cx, cy, fmax(W, n * tread) / 2 + 0.5);
    return "buried steps";
}

static const char *sig_wall_top(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0.0, 0.2); double w = fk_uniform(F, 2.5, 4), *s, *d = fk_dist_to(F, pts, w / 2 + 0.5, &s);
    double *nz = fk_noise(F, 4, 1.0, 2); uint8_t *show = fk_mask(F), *cl = fk_mask(F);
    for (size_t q = 0; q < NN; q++) {
        cl[q] = d[q] < w / 2 + 0.3; show[q] = d[q] < w / 2 && nz[q] > -0.3 && F->allow[q];
        if (show[q]) F->h[q] = pmod(s[q], 3.6) < 0.3 ? 0.1 : 0.45;
    }
    fk_paint(F, show, "wall top"); fk_claim(F, cl);
    return "buried wall top";
}

static const char *sig_crystal_bed(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    int n = fk_int(F, 7, 13);
    for (int k = 0; k < n; k++) {
        double px = cx + fk_normal(F, 0, 1.3), py = cy + fk_normal(F, 0, 1.3); FkWin w = fk_win(F, px, py, 1.3);
        double a0 = fk_uniform(F, 0, 1), r = fk_uniform(F, 0.6, 1.1), b = fk_win_median(F, w) + fk_uniform(F, 0.3, 0.45); int id = fk_mat(F, "crystal");
        LOOP_WIN(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - px, Y = fk_y(F, j) - py, a = atan2(Y, X) + a0;
            double hd = hypot(X, Y) * cos(pmod(a, M_PI / 3) - M_PI / 6);
            if (hd < r) { double top = b + 0.2 * (1 - hd / r); if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
        }
    }
    fk_take(F, cx, cy, 3.5);
    return "crystal bed";
}

static const char *sig_stepping_zigzag(Fk *F) {
    FkPts pts = fk_curve(F, NAN, 0.0, 1.0); double *seg = fk_alloc(F, sizeof(double) * (size_t)pts.n);
    for (int k = 1; k < pts.n; k++) seg[k] = seg[k - 1] + hypot(pts.x[k] - pts.x[k - 1], pts.y[k] - pts.y[k - 1]);
    double pos = 0; int k = 0;
    while (pos < seg[pts.n - 1]) {
        int i = 0; while (i < pts.n - 1 && seg[i] < pos) i++;
        double r = fk_uniform(F, 2.5, 3.5), nx, ny; fk_pts_normal(pts, i, &nx, &ny);
        double sd = (k % 2) ? 1.2 : -1.2, px = pts.x[i] + nx * sd, py = pts.y[i] + ny * sd;
        if (fk_inside(F, px, py, r + 0.6)) {
            uint8_t *m = fk_blob(F, px, py, r, 0.2, 3); fk_and(F, m, F->allow);
            double med = fk_median(F, m) + 0.4;
            for (size_t q = 0; q < NN; q++) if (m[q]) F->h[q] = med;
            fk_paint(F, m, "stepping stone"); fk_claim(F, m);
        }
        pos += 2 * r + 1.8; k++;
    }
    return "stepping stones";
}

static const char *sig_villi(Fk *F) {
    double cx, cy; spot0(F, 4, &cx, &cy);
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 5, 8), 0.35, 5);
    for (size_t q = 0; q < NN; q++) m[q] = m[q] && F->allow[q] && F->free[q];
    LOOP_ALL {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), gx = pmod(x + y * 0.5, 2.0) - 1.0, gy = pmod(y, 1.73) - 0.865, h = hypot(gx, gy);
        if (h < 0.48) F->h[q] += 0.25 * (1 - (h / 0.48) * (h / 0.48));
    }
    fk_paint(F, m, "villi"); fk_claim(F, m);
    return "villi field";
}

static const char *sig_muscle_ribs(Fk *F) {
    double a = fk_uniform(F, 0, M_PI), p = fk_uniform(F, 3.2, 4.5); uint8_t *rib = fk_mask(F);
    LOOP_ALL {
        size_t q = fk_ix(F, i, j); double x = fk_x(F, i), y = fk_y(F, j);
        double u = x * cos(a) + y * sin(a), v = -x * sin(a) + y * cos(a), w = u + 0.8 * sin(v * 0.25), k = fabs(pmod(w + p / 2, p) - p / 2);
        if (k < 0.6 && F->free[q] && F->allow[q]) { rib[q] = 1; F->h[q] += 0.35 * sqrt(clip01(1 - (k / 0.6) * (k / 0.6))); }
    }
    fk_paint(F, rib, "muscle rib");
    return "muscle ribs";
}

static const char *sig_bubbling_bog(Fk *F) {
    double cx, cy;
    if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 3.5, 5.5), 0.3, 3); fk_and(F, m, F->allow);
    double lvl = fk_median(F, m) - 0.5;
    fk_pool(F, m, 0.5, "bog", 1, lvl);
    int n = fk_int(F, 4, 8);
    for (int k = 0; k < n; k++) {
        double px = cx + fk_normal(F, 0, 1.4), py = cy + fk_normal(F, 0, 1.4), r = fk_uniform(F, 0.5, 0.75);
        FkWin w = fk_win(F, px, py, r + 0.3);
        LOOP_WIN(w) {
            size_t q = fk_ix(F, i, j); if (!m[q]) continue;
            double d = hypot(fk_x(F, i) - px, fk_y(F, j) - py);
            if (d < r) F->h[q] = lvl + 0.3 * sqrt(clip01(1 - (d / r) * (d / r)));
            if (fabs(d - r - 0.15) < 0.12) F->h[q] = lvl + 0.15;
        }
    }
    return "bubbling bog";
}

static const char *sig_snow_drift(Fk *F) {
    double a = fk_uniform(F, 0, 2 * M_PI), fr = F->R * fk_uniform(F, 0.2, 0.5), ph = fk_uniform(F, 0, 6); uint8_t *m = fk_mask(F);
    LOOP_ALL {
        size_t q = fk_ix(F, i, j); double x = fk_x(F, i), y = fk_y(F, j);
        double u = x * cos(a) + y * sin(a), v = -x * sin(a) + y * cos(a), front = fr + 1.5 * sin(v * 0.35 + ph);
        if (u > front && F->allow[q]) {
            double rise = clip01((u - front) / 2.5), t = 0.5 * rise + 0.12 * sin(u * 4.2) * rise;
            m[q] = 1; if (t > F->h[q]) F->h[q] = t;
        }
    }
    fk_paint(F, m, "snow drift"); fk_claim(F, m);
    return "snow drift";
}

const FkDetail FK_SIG_C[] = {
    {"boardwalk_edge", sig_boardwalk_edge}, {"plank_crossing", sig_plank_crossing}, {"tram_rails", sig_tram_rails},
    {"kerbed_plot", sig_kerbed_plot}, {"flag_path", sig_flag_path}, {"open_grave", sig_open_grave},
    {"hummocks", sig_hummocks}, {"peat_gully", sig_peat_gully}, {"rock_pools", sig_rock_pools},
    {"strandline", sig_strandline}, {"pit_and_mound", sig_pit_and_mound}, {"fallen_log", sig_fallen_log},
    {"dry_wash", sig_dry_wash}, {"oubliette", sig_oubliette}, {"floor_ring", sig_floor_ring},
    {"culvert", sig_culvert}, {"opus_star", sig_opus_star}, {"stylobate", sig_stylobate},
    {"pick_marks", sig_pick_marks}, {"blast_scar", sig_blast_scar}, {"crust_path", sig_crust_path},
    {"tumulus", sig_tumulus}, {"duckboard_trench", sig_duckboard_trench}, {"sump_pit", sig_sump_pit},
    {"buried_steps", sig_buried_steps}, {"wall_top", sig_wall_top}, {"crystal_bed", sig_crystal_bed},
    {"stepping_zigzag", sig_stepping_zigzag}, {"villi", sig_villi}, {"muscle_ribs", sig_muscle_ribs},
    {"bubbling_bog", sig_bubbling_bog}, {"snow_drift", sig_snow_drift},
    {NULL, NULL}};
