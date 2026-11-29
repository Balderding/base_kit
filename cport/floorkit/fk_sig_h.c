/* fk_sig_h.c: new hand-made floor details for coast, ashveil, blight, ferrum, obelis, sundered, thornwild.
   Per style: 3 main features + 5 supporting details. Floor only (cut in, laid flat, worn into the ground). */
#include "fk.h"
#include <string.h>

/* loop over a window in the frame of (cx,cy,a): X,Y offsets, u along a, v across; only on allowed ground */
#define H_FOR(w, cx, cy, a) { const double h_ca = cos(a), h_sa = sin(a); \
    for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++) { \
    const size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; \
    const double X = fk_x(F, i) - (cx), Y = fk_y(F, j) - (cy), u = X * h_ca + Y * h_sa, v = -X * h_sa + Y * h_ca; \
    (void)X; (void)Y; (void)u; (void)v;
#define H_END } }

static double h_pmod(double a, double b) { return fmod(fmod(a, b) + b, b); }
static double h_clip(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double h_smooth(double x) { x = h_clip(x); return x * x * (3 - 2 * x); }
static double h_ang(Fk *F) { return fk_uniform(F, 0, M_PI); }
static double h_sgn(Fk *F) { return fk_int(F, 0, 2) ? 1.0 : -1.0; }
static FkWin h_all(const Fk *F) { FkWin w; w.i0 = 0; w.i1 = F->n; w.j0 = 0; w.j1 = F->n; return w; }
static void h_up(Fk *F, size_t q, double top, int id) { if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
static void h_set(Fk *F, size_t q, double val, int id) { F->h[q] = val; F->kind[q] = (uint8_t)id; }
static uint8_t *h_and_free(Fk *F, uint8_t *m) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) m[q] = m[q] && F->free[q]; return m; }
static void h_world(double cx, double cy, double a, double u, double v, double *x, double *y) {
    *x = cx + u * cos(a) - v * sin(a); *y = cy + u * sin(a) + v * cos(a);
}
/* a gently wavy line of length L through (cx,cy) along angle a */
static FkPts h_path(Fk *F, double cx, double cy, double a, double L, double amp, double freq, int n) {
    FkPts p = fk_pts(F, n);
    for (int k = 0; k < n; k++) { double t = -L / 2 + L * k / (n - 1); h_world(cx, cy, a, t, amp * sin(freq * t), &p.x[k], &p.y[k]); }
    return p;
}
/* distance from (px,py) to the segment (x0,y0)-(x1,y1) */
static double h_segdist(double px, double py, double x0, double y0, double x1, double y1) {
    double dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, t = l2 > 0 ? ((px - x0) * dx + (py - y0) * dy) / l2 : 0;
    t = h_clip(t); return hypot(px - x0 - t * dx, py - y0 - t * dy);
}
/* up to n well-spaced points inside the disc (cx,cy,R) and on the ground; returns how many */
static int h_scatter_pts(Fk *F, double cx, double cy, double R, double margin, double sep, int n, double *px, double *py) {
    int done = 0;
    for (int t = 0; t < 80 && done < n; t++) {
        double ang = fk_uniform(F, 0, 2 * M_PI), rr = R * sqrt(fk_uniform(F, 0, 1)), x = cx + rr * cos(ang), y = cy + rr * sin(ang);
        if (!fk_inside(F, x, y, margin)) continue;
        int ok = 1; for (int k = 0; k < done; k++) if (hypot(x - px[k], y - py[k]) < sep) ok = 0;
        if (!ok) continue;
        px[done] = x; py[done] = y; done++;
    }
    return done;
}
/* additive dome (dh > 0) or bowl (dh < 0) with smooth profile */
static void h_dome(Fk *F, double cx, double cy, double r, double dh, int id) {
    FkWin w = fk_win(F, cx, cy, r + 0.2);
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y) / r;
        if (d < 1) { F->h[q] += dh * (1 - d * d); if (d < 0.85) F->kind[q] = (uint8_t)id; }
    H_END
}

/* ================================================================== coast */
static const char *sig_coast_wavecut_terraces(Fk *F) {
    double a = h_ang(F), off = fk_uniform(F, -2.5, 2.5), step = fk_uniform(F, 3.8, 4.8), rise = fk_uniform(F, 0.4, 0.55);
    double *nz = fk_noise(F, 5.0, 0.9, 2);
    int wet = fk_mat(F, "wet platform"), rock = fk_mat(F, "wave-cut rock"), ledge = fk_mat(F, "ledge edge");
    FkWin all = h_all(F);
    H_FOR(all, 0, 0, a)
        if (!F->free[q]) continue;
        double t = (v - off + nz[q]) / step, lo = floor(t), fr = t - lo;
        double L = lo + h_smooth((fr - 0.8) / 0.2);
        L = fmax(-1.0, fmin(1.0, L));
        F->h[q] += rise * L;
        F->kind[q] = (uint8_t)(fr > 0.8 ? ledge : L < -0.5 ? wet : rock);
        if (fabs(t) < 1.4 && fr < 0.8 && h_pmod(u + lo * 1.3, 3.3) < 0.4) { F->h[q] -= 0.28; F->kind[q] = (uint8_t)rock; }
        if (fabs(t) < 1.2) F->free[q] = 0;
    H_END
    return "wave-cut terraces";
}

static const char *sig_coast_wreck_deck(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5.6, 6.4), 0.2, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 80) return NULL;
    double a = h_ang(F), b = fk_median(F, m) + 0.15;
    fk_planks(F, m, a, "wreck planking", 1.6, 5.0, b);
    int sand = fk_mat(F, "beach sand"), rib = fk_mat(F, "wreck rib");
    double vm = fk_uniform(F, -2.5, 2.5), um = fk_uniform(F, -2, 2), ribp = fk_uniform(F, 4.2, 5.0), rib0 = fk_uniform(F, 0, ribp);
    FkWin w = fk_win(F, cx, cy, 8.0);
    H_FOR(w, cx, cy, a)
        if (!m[q]) continue;
        if (fabs(v - vm) < 0.8 && u > um && u < um + 4.5) h_set(F, q, b - 0.45, sand);
        else if (h_pmod(u - rib0, ribp) < 1.0) h_up(F, q, b + 0.4, rib);
    H_END
    fk_break_edges(F, m, 0); fk_claim(F, m);
    return "wreck deck planking";
}

static const char *sig_coast_beach_cusps(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 7.5, 9.0), 0.2, &cx, &cy, &m)) return NULL;
    h_and_free(F, m);
    double a = h_ang(F), lam = fk_uniform(F, 5.5, 7.0), amp = fk_uniform(F, 1.2, 1.6), pitch = 1.7;
    double *e = fk_edt(F, m, NULL); int wet = fk_mat(F, "wet sand"), dry = fk_mat(F, "dry sand");
    FkWin w = fk_win(F, cx, cy, 10.0);
    H_FOR(w, cx, cy, a)
        if (!m[q]) continue;
        double vv = v + amp * cos(2 * M_PI * u / lam), k = h_pmod(vv, pitch) / pitch, f = h_clip(e[q] / 1.2);
        double s = sin(M_PI * k); F->h[q] += f * (0.4 * s * sqrt(s) + 0.05 * v);
        F->kind[q] = (uint8_t)(k < 0.5 ? wet : dry);
    H_END
    fk_claim(F, m);
    return "beach cusps";
}

static const char *sig_coast_crab_burrows(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.2, NULL, &cx, &cy)) return NULL;
    double px[10], py[10]; int n = h_scatter_pts(F, cx, cy, 3.6, 1.0, 2.0, fk_int(F, 5, 9), px, py);
    if (n < 3) return NULL;
    for (int k = 0; k < n; k++) fk_pit(F, px[k], py[k], fk_uniform(F, 0.55, 0.8), 0.65, "crab burrow", 0.18);
    fk_take(F, cx, cy, 4.2); return "crab burrows";
}

static const char *sig_coast_driftwood_log(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.5, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); FkPts p = h_path(F, cx, cy, a, 10.0, 0.6, 0.45, 24);
    fk_tube(F, p, 2.0, "driftwood", 0.4);
    double bx = p.x[7], by = p.y[7], ba = a + h_sgn(F) * 0.9;
    FkPts br = fk_line(F, bx, by, bx + 3.0 * cos(ba), by + 3.0 * sin(ba), 8);
    fk_tube(F, br, 1.1, "driftwood", 0.3);
    for (int s = -1; s <= 1; s += 2) fk_cut_line(F, fk_offset(F, p, s * 0.45), 0.35, 0.25, "wood grain", 'v', NULL);
    fk_take(F, cx, cy, 5.5); return "driftwood log";
}

static const char *sig_coast_rope_coil(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.4, NULL, &cx, &cy)) return NULL;
    int n = 70, tail = 8; FkPts p = fk_pts(F, n + tail); double ph = fk_uniform(F, 0, 2 * M_PI), sg = h_sgn(F);
    for (int k = 0; k < n; k++) {
        double t = (double)k / (n - 1), th = ph + sg * t * 2 * M_PI * 2.3, r = 0.7 + 3.0 * t;
        p.x[k] = cx + r * cos(th); p.y[k] = cy + r * sin(th);
    }
    double tx = p.x[n - 1] - p.x[n - 2], ty = p.y[n - 1] - p.y[n - 2], tl = hypot(tx, ty); tx /= tl; ty /= tl;
    for (int k = 0; k < tail; k++) { p.x[n + k] = p.x[n - 1] + (k + 1) * 0.5 * tx; p.y[n + k] = p.y[n - 1] + (k + 1) * 0.5 * ty; }
    fk_tube(F, p, 0.95, "rope", 0.3);
    fk_take(F, cx, cy, 4.4); return "coiled rope";
}

static const char *sig_coast_fishnet_tangle(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 4.0, 4.8), 0.25, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 30) return NULL;
    double a = h_ang(F), p = 2.2; int net = fk_mat(F, "fishing net"), fl = fk_mat(F, "net float");
    FkWin w = fk_win(F, cx, cy, 6.0);
    H_FOR(w, cx, cy, a)
        if (!m[q]) continue;
        double u1 = (u + v) * M_SQRT1_2, v1 = (u - v) * M_SQRT1_2;
        double g1 = fmin(h_pmod(u1, p), p - h_pmod(u1, p)), g2 = fmin(h_pmod(v1, p), p - h_pmod(v1, p));
        if (fmin(g1, g2) < 0.2) { F->h[q] -= 0.3; F->kind[q] = (uint8_t)net; }
    H_END
    double px[4], py[4]; int n = h_scatter_pts(F, cx, cy, 3.0, 1.0, 2.2, 3, px, py);
    for (int k = 0; k < n; k++) h_dome(F, px[k], py[k], 0.75, 0.45, fl);
    fk_claim(F, m); return "fishing net tangle";
}

static const char *sig_coast_ammonite_fossil(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.9, NULL, &cx, &cy)) return NULL;
    double ph = fk_uniform(F, 0, 2 * M_PI), sg = h_sgn(F), th1 = 3.5 * M_PI; int n = 120, fos = fk_mat(F, "fossil");
    FkWin w = fk_win(F, cx, cy, 4.2);
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y); if (d < 3.9) { F->h[q] += 0.35 * (1 - (d / 3.9) * (d / 3.9)); F->kind[q] = (uint8_t)fos; }
    H_END
    FkPts p = fk_pts(F, n);
    for (int k = 0; k < n; k++) { double th = th1 * k / (n - 1), r = 0.4 * exp(0.2 * th); p.x[k] = cx + r * cos(ph + sg * th); p.y[k] = cy + r * sin(ph + sg * th); }
    fk_cut_line(F, p, 0.5, 0.4, "fossil whorl", 'u', NULL);
    for (double th = 3.0; th < th1 - 0.3; th += 0.55) {
        double r = 0.4 * exp(0.2 * th), an = ph + sg * th; FkPts rb = fk_line(F, cx + r * cos(an), cy + r * sin(an), cx + 1.9 * r * cos(an), cy + 1.9 * r * sin(an), 4);
        fk_cut_line(F, rb, 0.35, 0.25, "fossil rib", 'v', NULL);
    }
    fk_take(F, cx, cy, 4.0); return "ammonite fossil";
}

/* ================================================================== ashveil */
static const char *sig_ashveil_pipeline_trench(Fk *F) {
    double a = h_ang(F), off = fk_uniform(F, -3, 3), sp = fk_uniform(F, 4.6, 5.6), fp = fk_uniform(F, 6.5, 8.0);
    int tr = fk_mat(F, "pipe trench"), pi = fk_mat(F, "buried pipe"), fl = fk_mat(F, "pipe flange"), sd = fk_mat(F, "pipe saddle"), sp_ = fk_mat(F, "spoil bank");
    double *nz = fk_noise(F, 2.5, 0.25, 2); FkWin all = h_all(F);
    H_FOR(all, 0, 0, a)
        if (!F->free[q]) continue;
        double vv = v - off, av = fabs(vv);
        if (av < 3.7) F->free[q] = 0;
        if (av < 2.6) {
            double floor_ = -0.9, slope = h_clip((2.6 - av) / 0.5), z = F->h[q] * (1 - slope) + floor_ * slope;
            h_set(F, q, z, tr);
            if (av < 1.9 && h_pmod(u, sp) < 0.9) h_set(F, q, floor_ + 0.9, sd);
            double rad = 1.1 + (h_pmod(u, fp) < 0.9 ? 0.25 : 0.0);
            if (av < rad) { double top = floor_ + 1.3 * sqrt(1 - (av / rad) * (av / rad)) + (rad > 1.1 ? 0.25 : 0); if (top > F->h[q]) h_set(F, q, top, rad > 1.1 ? fl : pi); }
        } else if (av < 3.7) { F->h[q] += (0.25 + 0.2 * nz[q]) * h_clip((3.7 - av) / 0.8); F->kind[q] = (uint8_t)sp_; }
    H_END
    return "exposed pipeline trench";
}

static const char *sig_ashveil_buried_zebra(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), *nz = fk_noise(F, 3.2, 0.5, 2); FkWin w = fk_win(F, cx, cy, 8.4);
    int paint = fk_mat(F, "faded paint"), ash = fk_mat(F, "ash drift");
    H_FOR(w, cx, cy, a)
        if (!F->free[q] || hypot(X, Y) > 7.8) continue;
        double n = nz[q];
        int bar = (fabs(h_pmod(v + 1.15, 2.3) - 1.15) < 0.6 && fabs(v) < 5.8 && fabs(u) < 3.4) || (fabs(v) < 5.8 && fabs(u) > 4.0 && fabs(u) < 4.9);
        if (n > 0.1) { F->h[q] += 0.4 * h_clip((n - 0.1) / 0.25); if (n > 0.2) F->kind[q] = (uint8_t)ash; }
        else if (bar) h_up(F, q, F->h[q] + 0.28, paint);
        F->free[q] = 0;
    H_END
    return "buried zebra crossing";
}

static const char *sig_ashveil_car_park_bays(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 8.5, 9.5), 0.15, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 100) return NULL;
    double a = h_ang(F), u0 = fk_uniform(F, 0, 4), *nz = fk_noise(F, 3.0, 0.5, 2);
    int line = fk_mat(F, "bay line"), stop = fk_mat(F, "wheel stop"), ash = fk_mat(F, "ash drift");
    FkWin w = fk_win(F, cx, cy, 10.5);
    H_FOR(w, cx, cy, a)
        if (!m[q]) continue;
        double av = fabs(v), n = nz[q];
        if (n > 0.2) { F->h[q] += 0.3 * h_clip((n - 0.2) / 0.25); if (n > 0.3) F->kind[q] = (uint8_t)ash; continue; }
        int groove = 0;
        if (av > 1.6 && av < 6.6 && fabs(h_pmod(u - u0 + 2.0, 4.0) - 2.0) < 0.22) groove = 1;
        if (fabs(av - 6.6) < 0.22 && fabs(u) < 8.5) groove = 1;
        if (groove) h_set(F, q, F->h[q] - 0.3, line);
        else if (av > 5.3 && av < 6.2 && fabs(h_pmod(u - u0, 4.0) - 2.0) < 0.8) h_up(F, q, F->h[q] + 0.35, stop);
    H_END
    fk_claim(F, m); return "buried car park bays";
}

static const char *sig_ashveil_tar_bubbles(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.2, NULL, &cx, &cy)) return NULL;
    double px[9], py[9]; int n = h_scatter_pts(F, cx, cy, 3.6, 1.0, 2.2, fk_int(F, 5, 8), px, py), tar = fk_mat(F, "melted tar");
    if (n < 3) return NULL;
    for (int k = 0; k < n; k++) {
        double r = fk_uniform(F, 0.8, 1.4); FkWin w = fk_win(F, px[k], py[k], r + 0.7);
        H_FOR(w, px[k], py[k], 0.0)
            double d = hypot(X, Y);
            if (d < r) { F->h[q] += 0.4 * (1 - (d / r) * (d / r)); F->kind[q] = (uint8_t)tar; if (d < 0.35 && r > 1.0) F->h[q] -= 0.45; }
            else if (d < r + 0.45) F->h[q] -= 0.15;
        H_END
    }
    fk_take(F, cx, cy, 4.2); return "tar bubbles";
}

static const char *sig_ashveil_survey_marker(Fk *F) {
    double cx, cy; if (!fk_spot(F, 2.9, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 3.0); b = fk_win_median(F, w); int mk = fk_mat(F, "survey marker");
    H_FOR(w, cx, cy, a)
        double d = hypot(X, Y);
        if (d < 1.7) {
            if ((fabs(u) < 0.2 && fabs(v) < 1.3) || (fabs(v) < 0.2 && fabs(u) < 1.3)) h_set(F, q, b, mk);
            else h_set(F, q, b + 0.32, mk);
        } else if (fabs(d - 2.2) < 0.22) h_set(F, q, b - 0.3, mk);
    H_END
    fk_take(F, cx, cy, 3.0); return "survey marker disc";
}

static const char *sig_ashveil_crescent_dune(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), R1 = fk_uniform(F, 4.0, 4.6), R2 = R1 - 0.9, sh = fk_uniform(F, 1.6, 2.1); FkWin w = fk_win(F, cx, cy, 5.4);
    int dn = fk_mat(F, "ash dune");
    H_FOR(w, cx, cy, a)
        double s1 = R1 - hypot(u, v), s2 = hypot(u + sh, v) - R2, t = fmin(s1, s2);
        if (t > 0) { F->h[q] += 0.9 * sqrt(h_clip(t / 1.4)); F->kind[q] = (uint8_t)dn; }
    H_END
    fk_take(F, cx, cy, 5.0); return "ash crescent dune";
}

static const char *sig_ashveil_chain_in_ash(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); int ch = fk_mat(F, "chain link");
    for (int k = 0; k < 6; k++) {
        double lu = (k - 2.5) * 1.9, lv = 0.6 * sin(0.8 * k), x, y; h_world(cx, cy, a, lu, lv, &x, &y);
        FkWin w = fk_win(F, x, y, 2.0);
        H_FOR(w, x, y, a)
            if (k % 2 == 0) { double s = sqrt((u / 1.5) * (u / 1.5) + (v / 0.85) * (v / 0.85)); if (s < 1 && s > 0.5) h_up(F, q, 0.4, ch); }
            else if (fabs(u) < 1.1 && fabs(v) < 0.45) h_up(F, q, 0.4, ch);
        H_END
    }
    fk_take(F, cx, cy, 6.0); return "chain in the ash";
}

static const char *sig_ashveil_fused_glass(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 3.6, 4.2), 0.25, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 25) return NULL;
    double *e = fk_edt(F, m, NULL), b = fk_median(F, m); int gl = fk_mat(F, "fused glass"); size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) if (m[q]) { double f = h_clip(e[q] / 0.6); F->h[q] = F->h[q] * (1 - f) + (b - 0.25) * f; if (e[q] > 0.3) F->kind[q] = (uint8_t)gl; }
    int n = fk_int(F, 5, 8);
    for (int k = 0; k < n; k++) {
        double an = 2 * M_PI * k / n + fk_uniform(F, -0.3, 0.3), r = fk_uniform(F, 2.6, 3.4);
        FkPts p = fk_line(F, cx, cy, cx + r * cos(an), cy + r * sin(an), 8); fk_cut_line(F, p, 0.35, 0.25, "glass craze", 'v', m);
    }
    fk_claim(F, m); return "fused glass patch";
}

/* ================================================================== blight */
static const char *sig_blight_gaping_maw(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.6, NULL, &cx, &cy)) return NULL;
    double ph = fk_uniform(F, 0, 2 * M_PI); int nt = 12, gum = fk_mat(F, "gum flesh"), tooth = fk_mat(F, "fiend tooth"), lip = fk_mat(F, "maw lip");
    FkWin w = fk_win(F, cx, cy, 6.8);
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y), an = atan2(Y, X) - ph;
        if (d >= 6.6) continue;
        double base = -0.9 + 0.7 * h_clip((d - 1.8) / 1.4);
        if (d < 5.0) { h_set(F, q, base, gum); }
        double sector = 2 * M_PI / nt, dl = fmod(fmod(an, sector) + sector, sector) - sector / 2;
        if (d >= 3.4 && d < 4.8) {
            double ha = (0.45 + (d - 3.4) * 0.35) / d;
            if (fabs(dl) < ha) h_set(F, q, 0.35 + 0.25 * (1 - fabs(dl) / ha), tooth);
        }
        if (d >= 5.0 && d < 6.6) { double t = h_clip((d - 5.0) / 0.5) * h_clip((6.6 - d) / 0.7); h_set(F, q, F->h[q] * (1 - t) + 0.35 * t, lip); }
    H_END
    fk_take(F, cx, cy, 6.8); return "gaping maw";
}

static const char *sig_blight_cell_colony(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5.5, 6.1), 0.25, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); int cnt = fk_count(F, m); if (cnt < 80) return NULL;
    double area = cnt * F->res * F->res;
    fk_voronoi(F, m, (int)(area / 10.0) + 3, "cell membrane", fk_median(F, m) + 0.25, 0.3, 0.45, 0.35, 0.45, 0.05);
    double px[7], py[7]; int n = h_scatter_pts(F, cx, cy, 5.2, 1.3, 2.6, 6, px, py);
    for (int k = 0; k < n; k++) fk_pit(F, px[k], py[k], 0.6, 0.3, "cell nucleus", 0);
    fk_claim(F, m);
    return "cell colony";
}

static const char *sig_blight_flesh_road(Fk *F) {
    FkPts pts = fk_curve(F, NAN, fk_uniform(F, -3, 3), 1.5);
    double *d = fk_dist_to(F, pts, 4.4, NULL); size_t N = (size_t)F->n * F->n; uint8_t *m = fk_mask(F);
    for (size_t q = 0; q < N; q++) m[q] = d[q] < 2.8 && F->allow[q] && F->free[q];
    if (fk_count(F, m) < 150) return NULL;
    fk_ashlar(F, m, fk_uniform(F, 0, M_PI), 2.0, "road flagstone", 0.2);
    double *nz = fk_noise(F, 2.4, 0.5, 2); int fl = fk_mat(F, "defiled flesh");
    for (size_t q = 0; q < N; q++) if (F->allow[q] && d[q] < 4.2 && nz[q] > (d[q] < 2.8 ? 0.05 : 0.3)) {
        double e = h_clip((nz[q] - 0.05) / 0.4), top = 0.25 + 0.3 * (0.5 + 0.5 * sin(11.0 * nz[q]));
        F->h[q] = F->h[q] * (1 - e) + top * e; if (e > 0.3) F->kind[q] = (uint8_t)fl;
    }
    for (size_t q = 0; q < N; q++) if (d[q] < 4.2 && F->allow[q]) F->free[q] = 0;
    return "flesh-swallowed road";
}

static const char *sig_blight_watching_eyes(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double px[6], py[6]; int n = h_scatter_pts(F, cx, cy, 3.6, 1.8, 3.6, fk_int(F, 3, 5), px, py), eye = fk_mat(F, "fiend eye"), pup = fk_mat(F, "pupil");
    if (n < 2) return NULL;
    for (int k = 0; k < n; k++) {
        double a = h_ang(F); FkWin w = fk_win(F, px[k], py[k], 2.2);
        H_FOR(w, px[k], py[k], a)
            double t = u / 1.9, hw = 1.1 * (1 - t * t);
            if (fabs(t) < 1 && fabs(v) < hw) { h_set(F, q, F->h[q] - 0.3, eye); if (hypot(u, v) < 0.6) h_set(F, q, F->h[q] + 0.65, pup); }
        H_END
    }
    fk_take(F, cx, cy, 5.0); return "watching eyes";
}

static const char *sig_blight_scab_crust(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 3.4, 4.2), 0.3, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 25) return NULL;
    double *e = fk_edt(F, m, NULL); size_t N = (size_t)F->n * F->n; int sc = fk_mat(F, "scab");
    for (size_t q = 0; q < N; q++) if (m[q] && e[q] > 0.3) { F->h[q] += 0.3 + 0.15 * h_clip(e[q] / 2.0); F->kind[q] = (uint8_t)sc; }
    FkPts p = fk_walk(F, cx - 2, cy, 5.0, 0.4, 0.4, NAN);
    fk_cut_line(F, p, 0.4, 0.35, "scab crack", 'v', m);
    fk_claim(F, m); return "scab crust";
}

static const char *sig_blight_fiend_handprint(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); fk_pit(F, cx, cy, 1.5, 0.45, "fiend palm", 0);
    double angs[5] = { -0.75, -0.3, 0.1, 0.5, 1.9 }, lens[5] = { 3.0, 3.5, 3.7, 3.2, 2.4 };
    for (int k = 0; k < 5; k++) {
        double an = a + angs[k] * (k == 4 ? 1.0 : 1.0), x0 = cx + 1.1 * cos(an), y0 = cy + 1.1 * sin(an);
        FkPts p = fk_line(F, x0, y0, cx + lens[k] * cos(an), cy + lens[k] * sin(an), 6);
        fk_cut_line(F, p, 0.9, 0.4, "fiend claw", 'u', NULL);
    }
    fk_take(F, cx, cy, 4.6); return "fiend handprint";
}

static const char *sig_blight_sucker_mouth(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.7, NULL, &cx, &cy)) return NULL;
    double ph = fk_uniform(F, 0, 2 * M_PI); int sm = fk_mat(F, "sucker groove"); FkWin w = fk_win(F, cx, cy, 3.8);
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y), an = atan2(Y, X) - ph;
        if (d < 0.5) h_set(F, q, F->h[q] - 0.5, sm);
        else if (fabs(d - 1.2) < 0.22 || fabs(d - 2.0) < 0.22 || fabs(d - 3.2) < 0.22) h_set(F, q, F->h[q] - 0.35, sm);
        else if (d > 2.0 && d < 3.2 && fabs(h_pmod(an, 2 * M_PI / 12) - M_PI / 12) < 0.5 / d) h_set(F, q, F->h[q] - 0.3, sm);
        else if (d < 1.2 && fabs(h_pmod(an, 2 * M_PI / 3)) < 0.22 / d * 1.0 && d > 0.6) h_set(F, q, F->h[q] - 0.4, sm);
    H_END
    fk_take(F, cx, cy, 3.8); return "sucker mouth";
}

static const char *sig_blight_tentacle_imprint(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); FkPts p = h_path(F, cx, cy, a, 12.0, 1.8, 0.55, 30);
    fk_tube(F, p, 2.0, "tentacle", 0.35);
    for (double s = 1.8; s < 10.2; s += 1.5) {
        double x, y; int k; fk_pts_at(p, s, &x, &y, &k);
        if (fk_inside(F, x, y, 0.9)) fk_pit(F, x, y, 0.45, 0.3, "sucker", 0);
    }
    fk_take(F, cx, cy, 6.0); return "tentacle imprint";
}

/* ================================================================== ferrum */
static const char *sig_ferrum_conveyor_belt(Fk *F) {
    double a = h_ang(F), off = fk_uniform(F, -3, 3), ug = fk_uniform(F, -5, 5), pitch = 1.7;
    int rl = fk_mat(F, "conveyor rail"), ro = fk_mat(F, "belt roller"), gap = fk_mat(F, "machinery pit"); FkWin all = h_all(F);
    H_FOR(all, 0, 0, a)
        if (!F->free[q]) continue;
        double vv = fabs(v - off);
        if (vv > 3.8) continue;
        F->free[q] = 0;
        if (vv >= 2.7) h_set(F, q, 0.7 - 0.4 * h_clip((vv - 3.4) / 0.4), rl);
        else if (vv >= 2.45) h_set(F, q, -0.2, gap);
        else if (fabs(u - ug) < 1.6) h_set(F, q, -0.45, gap);
        else { double s = h_pmod(u, pitch) / pitch, sn = sin(M_PI * s); h_set(F, q, 0.15 + 0.3 * sqrt(sn), ro); }
    H_END
    return "roller conveyor bed";
}

static const char *sig_ferrum_furnace_grate(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.1, NULL, &cx, &cy)) return NULL;
    double ph = fk_uniform(F, 0, 2 * M_PI); int fr = fk_mat(F, "grate frame"), bar = fk_mat(F, "grate bar"), gl = fk_mat(F, "furnace glow"), hub = fk_mat(F, "grate hub");
    FkWin w = fk_win(F, cx, cy, 6.3);
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y), an = atan2(Y, X) - ph;
        if (d > 5.9) continue;
        if (d >= 5.1) { h_set(F, q, 0.5, fr); continue; }
        if (d < 1.0) { h_set(F, q, 0.5, hub); continue; }
        double sec = 2 * M_PI / 8, dl = fabs(fmod(fmod(an, sec) + sec, sec) - sec / 2), perp = d * sin(sec / 2 - dl);
        int spoke = perp < 0.4, ring = fabs(d - 1.9) < 0.35 || fabs(d - 3.3) < 0.35 || fabs(d - 4.5) < 0.35;
        if (spoke || ring) h_set(F, q, 0.35, bar); else h_set(F, q, -0.8, gl);
    H_END
    fk_take(F, cx, cy, 6.3); return "furnace spoke grate";
}

static const char *sig_ferrum_ingot_moulds(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.6, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 7.6); b = fk_win_median(F, w);
    int ap = fk_mat(F, "casting apron"), mo = fk_mat(F, "ingot mould"), ru = fk_mat(F, "runner");
    H_FOR(w, cx, cy, a)
        if (fabs(u) < 6.2 && fabs(v) < 4.0) {
            double e = fmin(6.2 - fabs(u), 4.0 - fabs(v)); h_set(F, q, b + 0.4 * h_clip(e / 0.5), ap);
            for (int k = -1; k <= 1; k++) for (int s = -1; s <= 1; s += 2) {
                double lu = u - k * 3.8, lv = (v - s * 1.7) * s, hw = 0.95 + 0.12 * lu / 1.6;
                if (fabs(lu) < 1.6 && fabs(lv) < hw) h_set(F, q, b - 0.7, mo);
            }
            if (fabs(v) < 0.3) h_set(F, q, b - 0.4, ru);
            for (int k = -1; k <= 1; k++) if (fabs(u - k * 3.8) < 0.25 && fabs(v) > 0.3 && fabs(v) < 0.85) h_set(F, q, b - 0.4, ru);
        }
    H_END
    fk_take(F, cx, cy, 6.6); return "ingot mould apron";
}

static const char *sig_ferrum_weld_bead(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 5.2); b = fk_win_median(F, w); int sm = fk_mat(F, "weld seam"), bd = fk_mat(F, "weld bead");
    H_FOR(w, cx, cy, a)
        if (fabs(u) > 4.3) continue;
        double av = fabs(v);
        if (av < 0.2) h_set(F, q, b - 0.3, sm);
        else if (av < 0.95 && h_pmod(u + 0.6 * av, 1.0) < 0.55) h_set(F, q, b + 0.3, bd);
    H_END
    double px[5], py[5]; int n = h_scatter_pts(F, cx, cy, 3.5, 1.0, 1.8, 4, px, py);
    for (int k = 0; k < n; k++) h_dome(F, px[k], py[k], 0.5, 0.25, bd);
    fk_take(F, cx, cy, 5.0); return "weld bead seam";
}

static const char *sig_ferrum_riveted_strap(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 5.2); b = fk_win_median(F, w); int st = fk_mat(F, "strap plate"), rv = fk_mat(F, "strap rivet");
    H_FOR(w, cx, cy, a)
        if (fabs(u) < 4.2 && fabs(v) < 1.25) {
            h_set(F, q, b + 0.3, st);
            if (fabs(u) < 0.2) h_set(F, q, b - 0.1, st);
            else {
                double lu = h_pmod(u + 0.85, 1.7) - 0.85; int row = ((int)floor((u + 0.85) / 1.7) & 1) ? 1 : -1;
                if (hypot(lu, v - row * 0.55) < 0.5) h_set(F, q, b + 0.6, rv);
            }
        }
    H_END
    fk_take(F, cx, cy, 5.0); return "riveted strap plate";
}

static const char *sig_ferrum_door_swing_scrapes(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), hx, hy; h_world(cx, cy, a, -2.4, -2.4, &hx, &hy);
    for (int k = 0; k < 4; k++) {
        double r = 2.4 + 0.85 * k, a0 = a + 0.3 + 0.1 * k, a1 = a0 + 1.1 - 0.1 * k; FkPts p = fk_pts(F, 20);
        for (int t = 0; t < 20; t++) { double an = a0 + (a1 - a0) * t / 19; p.x[t] = hx + r * cos(an); p.y[t] = hy + r * sin(an); }
        fk_cut_line(F, p, 0.35, 0.25, "door scrape", 'v', NULL);
    }
    fk_pit(F, hx, hy, 0.7, 0.4, "hinge socket", 0.15);
    fk_take(F, cx, cy, 5.0); return "door-swing scrapes";
}

static const char *sig_ferrum_turntable(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 5.0); b = fk_win_median(F, w); int pl = fk_mat(F, "turntable plate"), rl = fk_mat(F, "turntable rail"), hb = fk_mat(F, "turntable hub");
    H_FOR(w, cx, cy, a)
        double d = hypot(X, Y);
        if (d < 4.1) {
            h_set(F, q, b + 0.18, pl);
            if (fabs(fabs(v) - 1.0) < 0.22 && fabs(u) < 3.9) h_set(F, q, b - 0.25, rl);
            if (d < 0.9) h_set(F, q, b + 0.5, hb);
        } else if (fabs(d - 4.4) < 0.22) h_set(F, q, b - 0.4, rl);
    H_END
    fk_take(F, cx, cy, 5.0); return "foundry turntable";
}

static const char *sig_ferrum_girder_lying(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.2, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 6.6); b = fk_win_median(F, w); int gd = fk_mat(F, "steel girder"), rv = fk_mat(F, "girder rivet");
    H_FOR(w, cx, cy, a)
        if (fabs(u) < 5.5 && fabs(v) < 1.3) {
            double e = h_clip((5.5 - fabs(u)) / 0.6), top = b + (0.3 + 0.6 * (u + 5.5) / 11.0) * e;
            h_set(F, q, top, gd);
            if (fabs(v) < 0.2) h_set(F, q, top - 0.28, gd);
            else if (fabs(v) > 0.7 && hypot(h_pmod(u + 0.9, 1.8) - 0.9, fabs(v) - 1.0) < 0.42 && fabs(u) < 4.8) h_set(F, q, top + 0.25, rv);
        }
    H_END
    fk_take(F, cx, cy, 6.2); return "fallen girder";
}

/* ================================================================== obelis */
static const char *sig_obelis_winged_sun(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.3, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 7.6); b = fk_win_median(F, w); int dk = fk_mat(F, "sun disc");
    H_FOR(w, cx, cy, a)
        double d = hypot(u, v);
        if (d < 1.7) h_set(F, q, b + 0.35, dk);
        else if (fabs(d - 2.1) < 0.22) h_set(F, q, b - 0.25, dk);
    H_END
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 6; k++) {
        double L = 4.4 - 0.4 * fabs(k - 2.5); FkPts p = fk_pts(F, 12);
        for (int t = 0; t < 12; t++) {
            double f = t / 11.0, x = s * (2.7 + L * f), y = (k - 2.5) * (0.65 + 0.25 * f);
            h_world(cx, cy, a, x, y, &p.x[t], &p.y[t]);
        }
        fk_cut_line(F, p, 0.4, 0.3, "wing feather", 'v', NULL);
    }
    fk_take(F, cx, cy, 7.3); return "winged sun disc relief";
}

static const char *sig_obelis_senet_board(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.7, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 8.4); b = fk_win_median(F, w);
    int sq = fk_mat(F, "senet square"), sp = fk_mat(F, "senet mark"), fr = fk_mat(F, "senet frame");
    H_FOR(w, cx, cy, a)
        if (fabs(u) < 7.0 && fabs(v) < 3.0) {
            int ci = (int)floor((u + 7) / 2), ri = (int)floor((v + 3) / 2);
            double lu = h_pmod(u + 7, 2) - 1, lv = h_pmod(v + 3, 2) - 1;
            if (fabs(lu) > 0.8 || fabs(lv) > 0.8) h_set(F, q, b - 0.15, sq);
            else {
                h_set(F, q, b + (((ci + ri) & 1) ? 0.32 : 0.14), sq);
                if (ci == 4 && ri == 1 && hypot(lu, lv) < 0.55) h_set(F, q, b - 0.4, sp);
                if (ci == 2 && ri == 1 && hypot(lu, lv) < 0.5) h_set(F, q, b + 0.55, sp);
            }
        } else if (fabs(u) < 7.7 && fabs(v) < 3.7) h_set(F, q, b + 0.45, fr);
    H_END
    fk_take(F, cx, cy, 7.7); return "senet game board";
}

static const char *sig_obelis_stepped_pool(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5.8, 6.6), 0.2, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 90) return NULL;
    double b = fk_median(F, m), *e = fk_edt(F, m, NULL); size_t N = (size_t)F->n * F->n;
    int cp = fk_mat(F, "pool coping"), st = fk_mat(F, "pool step"), wt = fk_mat(F, "sacred water");
    for (size_t q = 0; q < N; q++) if (m[q]) {
        double z = 0.25 - 0.55 * h_smooth((e[q] - 0.5) / 0.25) - 0.3 * h_smooth((e[q] - 1.9) / 0.25) - 0.35 * h_smooth((e[q] - 2.9) / 0.25);
        h_set(F, q, b + z, e[q] < 0.5 ? cp : e[q] > 3.0 ? wt : st);
    }
    fk_claim(F, m); return "stepped sacred pool";
}

static const char *sig_obelis_lotus_rosette(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.8, NULL, &cx, &cy)) return NULL;
    double a0 = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 3.9); b = fk_win_median(F, w); int lt = fk_mat(F, "lotus petal");
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y), an = atan2(Y, X) - a0;
        if (d < 0.95) { h_set(F, q, b + 0.5, lt); continue; }
        double c = cos(5 * an);
        if (c > 0 && d < 3.6 * pow(c, 0.4)) {
            double loc = h_pmod(an + M_PI / 5, 2 * M_PI / 5) - M_PI / 5;
            if (fabs(loc) * d < 0.2 && d > 1.2) h_set(F, q, b + 0.05, lt); else h_set(F, q, b + 0.32, lt);
        }
    H_END
    fk_take(F, cx, cy, 3.8); return "lotus rosette inlay";
}

static const char *sig_obelis_water_frieze(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.3, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F);
    for (int li = -1; li <= 1; li++) {
        FkPts p = fk_pts(F, 11);
        for (int k = 0; k < 11; k++) h_world(cx, cy, a, -4 + 0.8 * k, li * 1.3 + ((k & 1) ? 0.55 : -0.55), &p.x[k], &p.y[k]);
        fk_cut_line(F, p, 0.4, 0.3, "water sign", 'v', NULL);
    }
    for (int s = -1; s <= 1; s += 2) {
        double x0, y0, x1, y1; h_world(cx, cy, a, -4.4, s * 2.5, &x0, &y0); h_world(cx, cy, a, 4.4, s * 2.5, &x1, &y1);
        fk_cut_line(F, fk_line(F, x0, y0, x1, y1, 12), 0.4, 0.3, "frieze border", 'v', NULL);
    }
    fk_take(F, cx, cy, 5.3); return "water-sign frieze";
}

static const char *sig_obelis_cobra_inlay(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); FkPts p = h_path(F, cx, cy, a, 9.0, 1.3, 0.9, 28);
    fk_tube(F, p, 1.2, "cobra body", 0.3);
    double hx = p.x[27], hy = p.y[27], tx, ty; fk_pts_tangent(p, 27, &tx, &ty);
    FkWin w = fk_win(F, hx, hy, 2.4); double ang = atan2(ty, tx);
    H_FOR(w, hx + 0.4 * tx, hy + 0.4 * ty, ang)
        double s = (u / 1.5) * (u / 1.5) + (v / 1.15) * (v / 1.15);
        if (s < 1) { double top = 0.2 + 0.45 * (1 - s); if (top > F->h[q]) h_set(F, q, top, fk_mat(F, "cobra hood")); }
    H_END
    fk_take(F, cx, cy, 5.0); return "cobra inlay";
}

static const char *sig_obelis_djed_pillar(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 6.4); b = fk_win_median(F, w); int dj = fk_mat(F, "djed pillar");
    H_FOR(w, cx, cy, a)
        int in = (u > -4.5 && u < 5.5 && fabs(v) < 0.5) || (u > -4.5 && u < -3.4 && fabs(v) < 1.3);
        for (int k = 0; k < 3; k++) if (fabs(u - (1.6 + 1.7 * k)) < 0.45 && fabs(v) < 1.6) in = 1;
        if (in) h_set(F, q, b + 0.45, dj);
    H_END
    fk_take(F, cx, cy, 6.0); return "djed pillar inlay";
}

static const char *sig_obelis_libation_basin(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 6.4); b = fk_win_median(F, w); int bs = fk_mat(F, "basin"), fr = fk_mat(F, "basin rim"), dr = fk_mat(F, "libation channel");
    H_FOR(w, cx, cy, a)
        if (fabs(u) < 2.6 && fabs(v) < 1.6) {
            h_set(F, q, b - 0.45, bs);
            if (hypot(u - 1.0, v) < 0.65 || hypot(u + 1.0, v) < 0.65) h_set(F, q, b - 0.8, bs);
        } else if (fabs(u) < 3.5 && fabs(v) < 2.5) h_set(F, q, b + 0.25, fr);
        if (u > 2.0 && u < 5.5 && fabs(v) < 0.25) h_set(F, q, b - 0.4, dr);
    H_END
    fk_take(F, cx, cy, 6.0); return "libation basin";
}

/* ================================================================== sundered */
static const char *sig_sundered_labyrinth(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.0, NULL, &cx, &cy)) return NULL;
    double ph = fk_uniform(F, 0, 2 * M_PI), b; FkWin w = fk_win(F, cx, cy, 7.2); b = fk_win_median(F, w); int lb = fk_mat(F, "labyrinth inlay");
    H_FOR(w, cx, cy, 0.0)
        double d = hypot(X, Y), an = atan2(Y, X) - ph;
        if (d < 1.2) h_set(F, q, b + 0.3, lb);
        else if (d < 6.9) { h_set(F, q, b + 0.15, lb); for (int k = 0; k < 5; k++) {
            double r = 1.9 + 1.15 * k;
            if (fabs(d - r) < 0.23) {
                double g = (k & 1) * M_PI, da = fabs(fmod(fmod(an - g + M_PI, 2 * M_PI) + 2 * M_PI, 2 * M_PI) - M_PI);
                if (da > 0.7 / r) h_set(F, q, b - 0.3, lb);
            }
        } }
    H_END
    fk_take(F, cx, cy, 7.0); return "cathedral labyrinth";
}

static const char *sig_sundered_trench_cut(Fk *F) {
    double a = h_ang(F), off = fk_uniform(F, -3, 3); int n = (int)(2 * (F->R + 2) / 0.5) + 1; FkPts p = fk_pts(F, n);
    for (int k = 0; k < n; k++) { double t = -(F->R + 2) + 0.5 * k, tri = 1 - 4 * fabs(h_pmod(t / 6.0, 1.0) - 0.5); h_world(0, 0, a, t, off + 1.6 * tri, &p.x[k], &p.y[k]); }
    double *arc, *d = fk_dist_to(F, p, 3.0, &arc); size_t N = (size_t)F->n * F->n; int tr = fk_mat(F, "street trench"), db = fk_mat(F, "duckboard"), sp = fk_mat(F, "trench spoil");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !F->free[q] || !(d[q] < 2.6)) continue;
        if (d[q] < 1.3) {
            double s = h_clip((1.3 - d[q]) / 0.4), z = F->h[q] * (1 - s) - 0.9 * s;
            if (s > 0.99 && h_pmod(arc[q], 1.2) < 0.55) z = -0.65;
            h_set(F, q, z, s > 0.99 && z > -0.8 ? db : tr);
        } else { F->h[q] += 0.4 * (1 - (d[q] - 1.3) / 1.3); F->kind[q] = (uint8_t)sp; }
        F->free[q] = 0;
    }
    return "trench cut through the paving";
}

static const char *sig_sundered_cellar_breach(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.9, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 7.4); b = fk_win_median(F, w); uint8_t *rub = fk_mask(F);
    int stp = fk_mat(F, "cellar stair"), cl = fk_mat(F, "cellar floor"), cp = fk_mat(F, "stair coping");
    H_FOR(w, cx, cy, a)
        double av = fabs(v);
        if (u >= -5.5 && u < 0.8 && av < 1.8) { int n = (int)floor((u + 5.5) / 1.26); h_set(F, q, b - 0.2 * (n + 1), stp); }
        else if (u >= -5.5 && u < 1.5 && av >= 1.8 && av < 2.6) h_set(F, q, b + 0.3, cp);
        else if (u >= 0.8 && u < 5.5) {
            double hw = 1.8 + (u - 0.8) * 0.45 + 0.4 * sin(u * 1.7);
            if (av < hw) { double s = h_clip((hw - av) / 0.5) * h_clip((5.5 - u) / 0.5); h_set(F, q, F->h[q] * (1 - s) + (b - 1.0) * s, cl); }
            else if (av < hw + 1.6) rub[q] = 1;
        }
    H_END
    fk_scatter(F, h_and_free(F, rub), fk_int(F, 9, 15), 0.9, 1.3, 0.25, 0.4, "chip", "rubble");
    fk_take(F, cx, cy, 6.9); return "breached cellar stair";
}

static const char *sig_sundered_bullet_stitch(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.6, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); int done = 0;
    for (int k = 0; k < 7; k++) {
        double x, y; h_world(cx, cy, a, -4.5 + 1.5 * k + fk_uniform(F, -0.15, 0.15), 0.35 * sin(k * 1.3) + fk_uniform(F, -0.2, 0.2), &x, &y);
        if (!fk_inside(F, x, y, 0.8)) continue;
        fk_pit(F, x, y, fk_uniform(F, 0.5, 0.65), 0.4, "bullet pock", 0.12); done++;
    }
    if (done < 3) return NULL;
    fk_take(F, cx, cy, 5.6); return "autocannon stitch";
}

static const char *sig_sundered_repair_patch(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); uint8_t *m = fk_mask(F); FkWin w = fk_win(F, cx, cy, 4.2);
    H_FOR(w, cx, cy, a) if (fabs(u) < 3.1 && fabs(v) < 2.0 && F->free[q]) m[q] = 1; H_END
    if (fk_count(F, m) < 30) return NULL;
    double b = fk_median(F, m); fk_herring(F, m, a, 1.3, "brick repair", b + 0.1);
    int bd = fk_mat(F, "repair border");
    H_FOR(w, cx, cy, a) if (m[q] && fmin(3.1 - fabs(u), 2.0 - fabs(v)) < 0.35) h_set(F, q, b - 0.3, bd); H_END
    fk_claim(F, m); return "brick repair patch";
}

static const char *sig_sundered_chalk_hopscotch(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.2, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 6.6); b = fk_win_median(F, w); int hp = fk_mat(F, "hopscotch line");
    static const double row_v[2] = { -0.85, 0.85 };
    H_FOR(w, cx, cy, a)
        int edge = 0;
        /* rows along u: single, double, single, double, single (5 rows of 1.7) */
        for (int r = 0; r < 5; r++) {
            double lu = u - (r - 2) * 1.7;
            for (int s = 0; s < ((r & 1) ? 2 : 1); s++) {
                double lv = v - ((r & 1) ? row_v[s] : 0.0), mx = fmax(fabs(lu), fabs(lv));
                if (mx < 1.05 && mx > 0.65) edge = 1;
            }
        }
        if (edge && fabs(u) < 4.6 && fabs(v) < 1.8) h_set(F, q, b - 0.3, hp);
    H_END
    fk_take(F, cx, cy, 6.2); return "hopscotch grid";
}

static const char *sig_sundered_kerb_grating(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.3, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b; FkWin w = fk_win(F, cx, cy, 5.6); b = fk_win_median(F, w); int fr = fk_mat(F, "grating frame"), br = fk_mat(F, "grating bar"), sl = fk_mat(F, "drain slot"), kb = fk_mat(F, "kerb stone");
    H_FOR(w, cx, cy, a)
        if (fabs(u) < 3.5 && fabs(v) < 1.4) {
            if (fabs(u) < 3.0 && fabs(v) < 1.0) { if (h_pmod(u + 3.0, 1.1) < 0.5) h_set(F, q, b - 0.8, sl); else h_set(F, q, b + 0.3, br); }
            else h_set(F, q, b + 0.35, fr);
        } else if (v >= 1.4 && v < 2.2 && fabs(u) < 5.0) h_set(F, q, b + 0.35, kb);
    H_END
    fk_take(F, cx, cy, 5.3); return "kerb drain grating";
}

static const char *sig_sundered_shrapnel_gouges(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.2, NULL, &cx, &cy)) return NULL;
    fk_pit(F, cx, cy, 1.3, 0.5, "blast point", 0.15); int n = fk_int(F, 11, 16), done = 0;
    for (int k = 0; k < n; k++) {
        double an = fk_uniform(F, 0, 2 * M_PI), d0 = fk_uniform(F, 2.4, 5.0), len = fk_uniform(F, 1.0, 2.2);
        double x0 = cx + d0 * cos(an), y0 = cy + d0 * sin(an), x1 = x0 + len * cos(an), y1 = y0 + len * sin(an);
        if (!fk_inside(F, x0, y0, 0.8) || !fk_inside(F, x1, y1, 0.8)) continue;
        fk_cut_line(F, fk_line(F, x0, y0, x1, y1, 5), 0.5, 0.4, "shrapnel gouge", 'v', NULL); done++;
    }
    if (done < 4) return NULL;
    fk_take(F, cx, cy, 6.2); return "shrapnel gouges";
}

/* ================================================================== thornwild */
static const char *sig_thornwild_fallen_trunk(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.2, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); FkPts p = h_path(F, cx, cy, a, 13.0, 0.8, 0.35, 30);
    double *d = fk_dist_to(F, p, 3.6, NULL); size_t N = (size_t)F->n * F->n; int mo = fk_mat(F, "moss");
    for (size_t q = 0; q < N; q++) if (d[q] < 3.4 && F->allow[q]) { F->h[q] += 0.22; F->kind[q] = (uint8_t)mo; }
    fk_tube(F, p, 4.4, "fallen trunk", 0.75);
    static const double offs[4] = { -1.2, -0.5, 0.3, 1.1 };
    for (int k = 0; k < 4; k++) fk_cut_line(F, fk_offset(F, p, offs[k]), 0.35, 0.25, "bark furrow", 'v', NULL);
    double tx, ty; fk_pts_tangent(p, 20, &tx, &ty); double ba = atan2(ty, tx) + h_sgn(F) * 0.8, bx = p.x[20], by = p.y[20];
    if (fk_inside(F, bx + 2.8 * cos(ba), by + 2.8 * sin(ba), 0.8)) fk_tube(F, fk_line(F, bx, by, bx + 2.8 * cos(ba), by + 2.8 * sin(ba), 8), 1.2, "broken limb", 0.3);
    for (size_t q = 0; q < N; q++) if (d[q] < 3.4 && F->allow[q]) F->free[q] = 0;
    return "fallen trunk";
}

static const char *sig_thornwild_lily_pond(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 5.2, 6.0), 0.2, &cx, &cy, &m)) return NULL;
    h_and_free(F, m); if (fk_count(F, m) < 70) return NULL;
    double *e = fk_edt(F, m, NULL), bm = fk_median(F, m); int pad = fk_mat(F, "lily pad");
    fk_pool(F, m, 0.5, "pond water", 1, bm - 0.5);
    double px[9], py[9]; int n = h_scatter_pts(F, cx, cy, 4.0, 0.5, 2.4, 8, px, py);
    for (int k = 0; k < n; k++) {
        double r = fk_uniform(F, 0.85, 1.15), nd = fk_uniform(F, 0, 2 * M_PI); FkWin w = fk_win(F, px[k], py[k], r + 0.2);
        int ci = (int)floor((px[k] + F->R) / F->res + 0.5), cj = (int)floor((py[k] + F->R) / F->res + 0.5);
        if (ci < 0 || cj < 0 || ci >= F->n || cj >= F->n || e[fk_ix(F, ci, cj)] < r + 0.5) continue;
        H_FOR(w, px[k], py[k], 0.0)
            double d = hypot(X, Y), an = atan2(Y, X) - nd, da = fabs(fmod(fmod(an + M_PI, 2 * M_PI) + 2 * M_PI, 2 * M_PI) - M_PI);
            if (d < r && !(da < 0.22)) h_set(F, q, bm - 0.1, pad);
        H_END
    }
    fk_claim(F, m); return "lily pond";
}

static const char *sig_thornwild_fallen_frond(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.6, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); FkPts p = h_path(F, cx, cy, a, 12.0, 0.8, 0.35, 32); double L = fk_pts_length(p);
    fk_tube(F, p, 1.1, "frond rib", 0.2);
    for (int k = 0; k < 8; k++) {
        double s = 1.3 + 1.5 * k, x, y, tx, ty; int idx; if (s > L - 0.8) break;
        fk_pts_at(p, s, &x, &y, &idx); fk_pts_tangent(p, idx, &tx, &ty);
        double ll = 1.5 + 1.8 * pow(sin(M_PI * s / L), 0.8);
        for (int sg = -1; sg <= 1; sg += 2) {
            double an = atan2(ty, tx) + sg * 1.0, ex = x + ll * cos(an), ey = y + ll * sin(an);
            if (!fk_inside(F, ex, ey, 0.6)) continue;
            fk_tube(F, fk_line(F, x, y, ex, ey, 6), 1.0, "frond leaflet", 0.3);
        }
    }
    fk_take(F, cx, cy, 6.6); return "fallen frond";
}

static const char *sig_thornwild_slime_trail(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), 3.0);
    fk_cut_line(F, p, 1.6, 0.3, "slime trail", 'u', NULL);
    for (int k = 4; k < p.n - 4; k += 5) {
        double nx, ny; fk_pts_normal(p, k, &nx, &ny);
        if (!fk_inside(F, p.x[k], p.y[k], 1.0)) continue;
        fk_cut_line(F, fk_line(F, p.x[k] - 0.6 * nx, p.y[k] - 0.6 * ny, p.x[k] + 0.6 * nx, p.y[k] + 0.6 * ny, 3), 0.35, 0.25, "slime scrape", 'v', NULL);
    }
    return "giant slug trail";
}

static const char *sig_thornwild_pressed_web(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.4, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); static const double rings[3] = { 1.5, 2.6, 3.6 };
    for (int k = 0; k < 8; k++) {
        double an = a + k * M_PI / 4;
        fk_cut_line(F, fk_line(F, cx + 0.8 * cos(an), cy + 0.8 * sin(an), cx + 4.0 * cos(an), cy + 4.0 * sin(an), 8), 0.35, 0.28, "web thread", 'v', NULL);
    }
    for (int r = 0; r < 3; r++) for (int k = 0; k < 8; k++) {
        if (fk_random(&F->rng) < 0.25) continue;
        double a0 = a + k * M_PI / 4, a1 = a0 + M_PI / 4, am = (a0 + a1) / 2, rm = rings[r] * 0.924 - 0.2; FkPts p = fk_pts(F, 3);
        p.x[0] = cx + rings[r] * cos(a0); p.y[0] = cy + rings[r] * sin(a0);
        p.x[1] = cx + rm * cos(am); p.y[1] = cy + rm * sin(am);
        p.x[2] = cx + rings[r] * cos(a1); p.y[2] = cy + rings[r] * sin(a1);
        fk_cut_line(F, p, 0.35, 0.28, "web thread", 'v', NULL);
    }
    fk_take(F, cx, cy, 4.4); return "dew-pressed spider web";
}

static const char *sig_thornwild_fallen_reeds(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.2, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F);
    for (int k = -1; k <= 1; k++) {
        double sx, sy, sa = a + fk_uniform(F, -0.12, 0.12), L = fk_uniform(F, 7.5, 9.5); h_world(cx, cy, a, fk_uniform(F, -0.6, 0.6), k * 1.6, &sx, &sy);
        FkPts p = h_path(F, sx, sy, sa, L, 0.15, 0.5, 20); fk_tube(F, p, 1.0, "reed stem", 0.15);
        double Lp = fk_pts_length(p);
        for (double s = 1.1; s < Lp - 0.8; s += 2.2) {
            double x, y, tx, ty; int idx; fk_pts_at(p, s, &x, &y, &idx); fk_pts_tangent(p, idx, &tx, &ty);
            FkWin w = fk_win(F, x, y, 1.1); int nd = fk_mat(F, "reed node");
            H_FOR(w, x, y, atan2(ty, tx)) if (fabs(u) < 0.5 && fabs(v) < 0.85) h_up(F, q, 0.62, nd); H_END
        }
    }
    fk_take(F, cx, cy, 5.2); return "fallen reeds";
}

static const char *sig_thornwild_leaf_imprint(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.6, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F), b, sc = 1.25; FkWin w = fk_win(F, cx, cy, 5.8); b = fk_win_median(F, w); int lf = fk_mat(F, "leaf imprint"), rb = fk_mat(F, "leaf vein");
    H_FOR(w, cx, cy, a)
        double uu = u / sc, av = fabs(v) / sc, t = (uu + 3.4) / 6.8;
        if (t <= 0 || t >= 1) continue;
        double hw = 1.9 * pow(sin(M_PI * t), 0.8);
        if (av < hw) {
            h_set(F, q, b - 0.3 * h_clip((hw - av) / 0.4), lf);
            int vein = av < 0.45;
            for (int k = 0; k < 4 && !vein; k++) {
                double uk = -3.0 + 2.0 * k;
                if (h_segdist(uu, av, uk, 0, uk + 1.6 * cos(0.87), 1.6 * sin(0.87)) < 0.45) vein = 1;
            }
            if (vein) h_set(F, q, b + 0.05, rb);
        }
    H_END
    fk_take(F, cx, cy, 5.6); return "leaf imprint";
}

static const char *sig_thornwild_seep_fan(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = h_ang(F); fk_pit(F, cx, cy, 1.3, 0.5, "seep pool", 0);
    for (int k = 0; k < 4; k++) {
        double an = a + (k - 1.5) * 0.6, sx = cx + 1.2 * cos(an), sy = cy + 1.2 * sin(an);
        FkPts p = fk_walk(F, sx, sy, fk_uniform(F, 3.2, 4.0), 0.4, 0.25, an);
        fk_cut_line(F, p, 0.5, 0.3, "seep rill", 'u', NULL);
    }
    fk_take(F, cx, cy, 5.0); return "spring seep fan";
}

/* ================================================================== table */
const FkDetail FK_SIG_H[] = {
    {"coast_wavecut_terraces", sig_coast_wavecut_terraces}, {"coast_wreck_deck", sig_coast_wreck_deck},
    {"coast_beach_cusps", sig_coast_beach_cusps}, {"coast_crab_burrows", sig_coast_crab_burrows},
    {"coast_driftwood_log", sig_coast_driftwood_log}, {"coast_rope_coil", sig_coast_rope_coil},
    {"coast_fishnet_tangle", sig_coast_fishnet_tangle}, {"coast_ammonite_fossil", sig_coast_ammonite_fossil},
    {"ashveil_pipeline_trench", sig_ashveil_pipeline_trench}, {"ashveil_buried_zebra", sig_ashveil_buried_zebra},
    {"ashveil_car_park_bays", sig_ashveil_car_park_bays}, {"ashveil_tar_bubbles", sig_ashveil_tar_bubbles},
    {"ashveil_survey_marker", sig_ashveil_survey_marker}, {"ashveil_crescent_dune", sig_ashveil_crescent_dune},
    {"ashveil_chain_in_ash", sig_ashveil_chain_in_ash}, {"ashveil_fused_glass", sig_ashveil_fused_glass},
    {"blight_gaping_maw", sig_blight_gaping_maw}, {"blight_cell_colony", sig_blight_cell_colony},
    {"blight_flesh_road", sig_blight_flesh_road}, {"blight_watching_eyes", sig_blight_watching_eyes},
    {"blight_scab_crust", sig_blight_scab_crust}, {"blight_fiend_handprint", sig_blight_fiend_handprint},
    {"blight_sucker_mouth", sig_blight_sucker_mouth}, {"blight_tentacle_imprint", sig_blight_tentacle_imprint},
    {"ferrum_conveyor_belt", sig_ferrum_conveyor_belt}, {"ferrum_furnace_grate", sig_ferrum_furnace_grate},
    {"ferrum_ingot_moulds", sig_ferrum_ingot_moulds}, {"ferrum_weld_bead", sig_ferrum_weld_bead},
    {"ferrum_riveted_strap", sig_ferrum_riveted_strap}, {"ferrum_door_swing_scrapes", sig_ferrum_door_swing_scrapes},
    {"ferrum_turntable", sig_ferrum_turntable}, {"ferrum_girder_lying", sig_ferrum_girder_lying},
    {"obelis_winged_sun", sig_obelis_winged_sun}, {"obelis_senet_board", sig_obelis_senet_board},
    {"obelis_stepped_pool", sig_obelis_stepped_pool}, {"obelis_lotus_rosette", sig_obelis_lotus_rosette},
    {"obelis_water_frieze", sig_obelis_water_frieze}, {"obelis_cobra_inlay", sig_obelis_cobra_inlay},
    {"obelis_djed_pillar", sig_obelis_djed_pillar}, {"obelis_libation_basin", sig_obelis_libation_basin},
    {"sundered_labyrinth", sig_sundered_labyrinth}, {"sundered_trench_cut", sig_sundered_trench_cut},
    {"sundered_cellar_breach", sig_sundered_cellar_breach}, {"sundered_bullet_stitch", sig_sundered_bullet_stitch},
    {"sundered_repair_patch", sig_sundered_repair_patch}, {"sundered_chalk_hopscotch", sig_sundered_chalk_hopscotch},
    {"sundered_kerb_grating", sig_sundered_kerb_grating}, {"sundered_shrapnel_gouges", sig_sundered_shrapnel_gouges},
    {"thornwild_fallen_trunk", sig_thornwild_fallen_trunk}, {"thornwild_lily_pond", sig_thornwild_lily_pond},
    {"thornwild_fallen_frond", sig_thornwild_fallen_frond}, {"thornwild_slime_trail", sig_thornwild_slime_trail},
    {"thornwild_pressed_web", sig_thornwild_pressed_web}, {"thornwild_fallen_reeds", sig_thornwild_fallen_reeds},
    {"thornwild_leaf_imprint", sig_thornwild_leaf_imprint}, {"thornwild_seep_fan", sig_thornwild_seep_fan},
    {NULL, NULL}
};
