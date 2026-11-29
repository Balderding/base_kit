/* fk_sig_g.c: hand-made floor details, batch G: urban, frontier, graveyard, forest, dungeon, temple (8 each). */
#include "fk.h"
#include <string.h>

#define G_WL(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)
/* place a detail: a free spot with room rad, its window, the ground level b, a random angle a (ca, sa) */
#define G_BEGIN(rad) \
    double cx, cy; if (!fk_spot(F, (rad), NULL, &cx, &cy)) return NULL; \
    FkWin w = fk_win(F, cx, cy, (rad)); double b = fk_win_median(F, w); \
    double a = fk_uniform(F, 0, M_PI), ca = cos(a), sa = sin(a); (void)b; (void)ca; (void)sa;
/* local coordinates u, v of cell (i, j) */
#define G_UV double X_ = fk_x(F, i) - cx, Y_ = fk_y(F, j) - cy, u = X_ * ca + Y_ * sa, v = -X_ * sa + Y_ * ca; (void)u; (void)v;

static double g_pmod(double a, double m) { return fmod(fmod(a, m) + m, m); }
static double g_clip(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double g_smooth(double t) { t = g_clip(t); return t * t * (3 - 2 * t); }
static void g_w2(double cx, double cy, double ca, double sa, double u, double v, double *x, double *y) {
    *x = cx + u * ca - v * sa; *y = cy + u * sa + v * ca;
}
static uint8_t *g_and_free(Fk *F, uint8_t *m) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) m[q] = m[q] && F->free[q]; return m; }
static uint8_t *g_dup(Fk *F, const uint8_t *m) { uint8_t *c = fk_mask(F); memcpy(c, m, (size_t)F->n * F->n); return c; }

/* a straight groove between two points, cut down from the surface level top (print rules: width >= 0.5, depth >= 0.25) */
static void g_cutseg(Fk *F, double top, double x0, double y0, double x1, double y1, double wd, double depth, int id) {
    double hw = wd / 2, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
    FkWin W = fk_win(F, 0.5 * (x0 + x1), 0.5 * (y0 + y1), 0.5 * sqrt(l2) + hw + 0.3);
    G_WL(W) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double X = fk_x(F, i) - x0, Y = fk_y(F, j) - y0, t = l2 > 0 ? (X * dx + Y * dy) / l2 : 0;
        t = g_clip(t); double d = hypot(X - t * dx, Y - t * dy);
        if (d < hw) {
            double c = fmin(1.0, (hw - d) / (hw * 0.6)) * depth, z = top - c;
            if (z < F->h[q]) { F->h[q] = z; if (c > 0.4 * depth) F->kind[q] = (uint8_t)id; }
        }
    }
}
/* a groove along a local (u, v) polyline */
static void g_cutpoly(Fk *F, double cx, double cy, double ca, double sa, const double *uv, int n, double top, double wd, double depth, int id) {
    for (int k = 0; k + 1 < n; k++) {
        double x0, y0, x1, y1;
        g_w2(cx, cy, ca, sa, uv[2 * k], uv[2 * k + 1], &x0, &y0); g_w2(cx, cy, ca, sa, uv[2 * k + 2], uv[2 * k + 3], &x1, &y1);
        g_cutseg(F, top, x0, y0, x1, y1, wd, depth, id);
    }
}
static void g_cutcircle(Fk *F, double top, double cx, double cy, double r, double wd, double depth, int id) {
    double hw = wd / 2; FkWin W = fk_win(F, cx, cy, r + hw + 0.3);
    G_WL(W) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double d = fabs(hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) - r);
        if (d < hw) { double c = fmin(1.0, (hw - d) / (hw * 0.6)) * depth, z = top - c; if (z < F->h[q]) { F->h[q] = z; if (c > 0.4 * depth) F->kind[q] = (uint8_t)id; } }
    }
}
/* a raised ridge along a polyline, half width w0 -> w1, height hm (dome section), standing on level top */
static void g_ridge(Fk *F, FkPts p, double w0, double w1, double hm, double top, int id) {
    if (p.n < 2) return;
    double x0 = p.x[0], x1 = x0, y0 = p.y[0], y1 = y0;
    for (int k = 1; k < p.n; k++) { x0 = fmin(x0, p.x[k]); x1 = fmax(x1, p.x[k]); y0 = fmin(y0, p.y[k]); y1 = fmax(y1, p.y[k]); }
    FkWin W = fk_win(F, 0.5 * (x0 + x1), 0.5 * (y0 + y1), 0.5 * hypot(x1 - x0, y1 - y0) + fmax(w0, w1) + 0.3);
    double *cum = (double *)fk_alloc(F, sizeof(double) * (size_t)p.n);
    for (int k = 1; k < p.n; k++) cum[k] = cum[k - 1] + hypot(p.x[k] - p.x[k - 1], p.y[k] - p.y[k - 1]);
    double L = cum[p.n - 1]; if (L < 1e-6) return;
    G_WL(W) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double px = fk_x(F, i), py = fk_y(F, j), best = 1e30, barc = 0;
        for (int k = 0; k + 1 < p.n; k++) {
            double dx = p.x[k + 1] - p.x[k], dy = p.y[k + 1] - p.y[k], l2 = dx * dx + dy * dy;
            double t = l2 > 0 ? ((px - p.x[k]) * dx + (py - p.y[k]) * dy) / l2 : 0; t = g_clip(t);
            double d = hypot(px - p.x[k] - t * dx, py - p.y[k] - t * dy);
            if (d < best) { best = d; barc = cum[k] + t * sqrt(l2); }
        }
        double f = barc / L, wd = w0 + (w1 - w0) * f;
        if (best < wd) {
            double t = best / wd, hh = hm * (0.55 + 0.45 * (1 - f)) * sqrt(1 - t * t);
            if (top + hh > F->h[q]) { F->h[q] = top + hh; F->kind[q] = (uint8_t)id; }
        }
    }
}
/* distance from a point to a segment */
static double g_segdist(double px, double py, double x0, double y0, double x1, double y1) {
    double dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, t = l2 > 0 ? ((px - x0) * dx + (py - y0) * dy) / l2 : 0; t = g_clip(t);
    return hypot(px - x0 - t * dx, py - y0 - t * dy);
}
/* raise a disc to a dome */
static void g_dome(Fk *F, double cx, double cy, double r, double hh, double top, int id) {
    FkWin W = fk_win(F, cx, cy, r + 0.2);
    G_WL(W) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d < r) { double z = top + hh * sqrt(1 - (d / r) * (d / r)); if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)id; } }
    }
}

/* ================================================================== urban */
static const char *sig_urban_cellar_stair_breach(Fk *F) {
    G_BEGIN(9.0)
    int sid = fk_mat(F, "cellar stair"), pid = fk_mat(F, "broken slab");
    uint8_t *dbr = fk_mask(F); const double hu = 6.0, hv = 3.4;
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double wob = 0.35 * sin(u * 1.7 + 1.0) + 0.25 * sin(v * 2.3), e = fmax(fabs(u) - hu, fabs(v) - hv) - wob;
        if (e < 0) {
            int k = (int)floor((u + hu) / 1.5); if (k < 0) k = 0; if (k > 7) k = 7;
            F->h[q] = b - (0.15 + 0.11 * k); F->kind[q] = (uint8_t)sid;
        } else if (e < 1.3) { F->h[q] = b + 0.25 + 0.06 * sin(u * 2.1 + v); F->kind[q] = (uint8_t)pid; }
        else if (e < 3.4) dbr[q] = 1;
    }
    fk_scatter(F, dbr, 14, 0.9, 1.5, 0.22, 0.45, "chip", "rubble");
    fk_take(F, cx, cy, 9.0);
    return "cellar stair breach";
}

static const char *sig_urban_tank_tracks(Fk *F) {
    FkPts c = fk_curve(F, NAN, fk_uniform(F, -2, 2), fk_uniform(F, -1.2, 1.2));
    size_t N = (size_t)F->n * F->n; int tid = fk_mat(F, "tank tread"), bid = fk_mat(F, "pushed-up berm");
    for (int s = -1; s <= 1; s += 2) {
        size_t mk = fk_scratch_mark(F); FkPts p = fk_offset(F, c, s * 3.4); double *arc, *d = fk_dist_to(F, p, 2.6, &arc);
        for (size_t q = 0; q < N; q++) {
            if (!F->allow[q] || !(d[q] < 2.5)) continue;
            if (d[q] < 1.8) {
                double t = d[q] / 1.8, c0 = 0.38 * (1 - 0.3 * t * t);
                if (g_pmod(arc[q], 1.7) < 0.5) c0 += 0.3;
                F->h[q] -= c0; F->kind[q] = (uint8_t)tid;
            } else if (d[q] < 2.4) { F->h[q] += 0.26 * (1 - (d[q] - 1.8) / 0.6); F->kind[q] = (uint8_t)bid; }
            F->free[q] = 0;
        }
        fk_scratch_reset(F, mk);
    }
    return "tank tracks";
}

static const char *sig_urban_hose_run(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -4, 4), fk_uniform(F, -3, 3));
    fk_tube(F, p, 2.6, "canvas hose", 0.35);
    double L = fk_pts_length(p); int first = 1;
    for (int k2 = 0; k2 < 2; k2++) {
        double x, y, tx, ty, nx, ny; int k; fk_pts_at(p, L * (0.4 + 0.2 * k2), &x, &y, &k);
        if (!fk_inside(F, x, y, 1.2)) continue;
        fk_pts_tangent(p, k, &tx, &ty); fk_pts_normal(p, k, &nx, &ny);
        FkPts cp = fk_line(F, x - tx * 0.8, y - ty * 0.8, x + tx * 0.8, y + ty * 0.8, 4);
        fk_tube(F, cp, 3.5, "brass coupling", 0.3);
        if (first) {
            double sg = fk_int(F, 0, 2) ? 1.0 : -1.0, px = x + nx * 4.0 * sg, py = y + ny * 4.0 * sg;
            if (fk_inside(F, px, py, 2.6)) { uint8_t *m = fk_blob(F, px, py, 2.9, 0.3, 5); fk_pool(F, m, 0.3, "spilled water", 0, 0); }
            first = 0;
        }
    }
    return "fire hose run";
}

static const char *sig_urban_cobble_gaps(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, 4.4, 0.2, &cx, &cy, &m)) return NULL;
    g_and_free(F, m); if (fk_count(F, m) < 30) return NULL;
    double base = fk_median(F, m) + 0.15;
    fk_voronoi(F, m, 20, "setts", base, 0.55, 0.5, 0.45, 0.2, 0.04);
    fk_break_edges(F, m, 0);
    for (int k = 0; k < 3; k++) {
        double r = fk_uniform(F, 0.5, 2.6), t = fk_uniform(F, 0, 2 * M_PI), px = cx + r * cos(t), py = cy + r * sin(t);
        if (fk_inside(F, px, py, 1.0)) fk_pit(F, px, py, 0.9, 0.55, "bedding sand", 0.0);
    }
    fk_claim(F, m);
    return "cobbles with missing setts";
}

static const char *sig_urban_scorch_ring(Fk *F) {
    G_BEGIN(4.6)
    int rid = fk_mat(F, "burnt rubber"), sid = fk_mat(F, "scorch");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v), ang = atan2(v, u);
        if (d >= 1.7 && d < 2.9) { double t = fabs(d - 2.3) / 0.6; F->h[q] = b + 0.28 * sqrt(1 - t * t) + 0.05 * sin(ang * 9); F->kind[q] = (uint8_t)rid; }
        else if (d < 1.7) { F->h[q] = b - 0.18; F->kind[q] = (uint8_t)sid; }
    }
    for (int k = 0; k < 6; k++) {
        double t = a + 2 * M_PI * k / 6 + fk_uniform(F, -0.2, 0.2), x0 = cx + 3.0 * cos(t), y0 = cy + 3.0 * sin(t);
        g_cutseg(F, b, x0, y0, cx + 4.3 * cos(t), cy + 4.3 * sin(t), 0.5, 0.25, sid);
    }
    fk_take(F, cx, cy, 4.6);
    return "burnt-out tyre ring";
}

static const char *sig_urban_cable_duct_lid(Fk *F) {
    G_BEGIN(5.0)
    int lid = fk_mat(F, "duct lid"), sm = fk_mat(F, "duct seam");
    const double hl = 3.6, hw = 1.9;
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        int inner = fabs(u) < hl && fabs(v) < hw, outer = fabs(u) < hl + 0.55 && fabs(v) < hw + 0.55;
        if (inner) {
            double z = b - 0.12;
            if (fabs(fabs(v) - 1.0) < 0.25) z -= 0.28;
            if (fabs(fabs(u) - 2.5) < 0.4 && fabs(v) < 0.4) z -= 0.5;
            F->h[q] = z; F->kind[q] = (uint8_t)lid;
        } else if (outer) { F->h[q] = b - 0.55; F->kind[q] = (uint8_t)sm; }
    }
    fk_take(F, cx, cy, 5.0);
    return "cable duct lid";
}

static const char *sig_urban_askew_manhole(Fk *F) {
    G_BEGIN(6.2)
    int hid = fk_mat(F, "open shaft"), fid = fk_mat(F, "iron frame"), lid = fk_mat(F, "iron lid");
    const double lu = 2.7, lv = 0.5;
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v);
        if (d < 2.4) { F->h[q] = b - 0.9; F->kind[q] = (uint8_t)hid; }
        else if (d < 3.1) { F->h[q] = b + 0.14; F->kind[q] = (uint8_t)fid; }
        double dl = hypot(u - lu, v - lv);
        if (dl < 2.3) {
            double z = b + 0.3;
            if (g_pmod(u - lu + 0.5, 1.0) < 0.42 || g_pmod(v - lv + 0.5, 1.0) < 0.42) z -= 0.28;
            F->h[q] = z; F->kind[q] = (uint8_t)lid;
        }
    }
    fk_take(F, cx, cy, 6.2);
    return "manhole with its lid knocked askew";
}

static const char *sig_urban_wire_coil(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, 2 * M_PI), ca = cos(a), sa = sin(a); int n = 90;
    FkPts p = fk_pts(F, n + 5);
    for (int k = 0; k < n; k++) {
        double th = 2 * M_PI * 2.0 * k / (n - 1), r = 1.0 + 2.1 * th / (4 * M_PI), u = 1.15 * r * cos(th), v = 0.9 * r * sin(th);
        g_w2(cx, cy, ca, sa, u, v, &p.x[k], &p.y[k]);
    }
    double ex = p.x[n - 1], ey = p.y[n - 1];
    for (int k = 1; k <= 5; k++) { double t = k / 5.0; p.x[n - 1 + k] = ex + t * 1.6 * ca; p.y[n - 1 + k] = ey + t * 1.6 * sa; }
    p.n = n + 5;
    fk_tube(F, p, 0.9, "barbed wire", 0.15);
    fk_take(F, cx, cy, 4.8);
    return "coil of barbed wire";
}

/* ================================================================== frontier */
static const char *sig_frontier_smithy_yard(Fk *F) {
    G_BEGIN(9.0)
    int aid = fk_mat(F, "anvil stone"), sh = fk_mat(F, "ash"), hs = fk_mat(F, "hearth stone"), ts = fk_mat(F, "trough stone"), wt = fk_mat(F, "quench water");
    uint8_t *m = fk_mask(F);
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double dh = hypot(u - 3.4, v + 2.4), tu = fabs(u - 1.4), tv = fabs(v - 4.0); int used = 0;
        if (fabs(u + 3.6) < 1.6 && fabs(v - 0.3) < 1.15) { F->h[q] = b + 0.5; F->kind[q] = (uint8_t)aid; used = 1; }
        else if (dh < 2.6) { if (dh < 1.5) { F->h[q] = b - 0.45; F->kind[q] = (uint8_t)sh; } else { F->h[q] = b + 0.3; F->kind[q] = (uint8_t)hs; } used = 1; }
        else if (tu < 3.1 && tv < 1.6) { if (tu < 2.3 && tv < 0.8) { F->h[q] = b - 0.6; F->kind[q] = (uint8_t)wt; } else { F->h[q] = b + 0.3; F->kind[q] = (uint8_t)ts; } used = 1; }
        if (!used && hypot(u, v) < 7.8) { m[q] = 1; F->h[q] = b - 0.12; }
    }
    fk_scatter(F, m, 16, 0.9, 1.3, 0.2, 0.35, "chip", "slag");
    fk_take(F, cx, cy, 9.0);
    return "blacksmith's yard";
}

static const char *sig_frontier_wagon_turnaround(Fk *F) {
    G_BEGIN(10.0)
    int rid = fk_mat(F, "wheel rut");
    static const double rr[2] = { 4.6, 8.0 };
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v);
        for (int k = 0; k < 2; k++) {
            double dr = fabs(d - rr[k]);
            if (dr < 0.75) { F->h[q] -= 0.38 * (1 - (dr / 0.75) * (dr / 0.75)); F->kind[q] = (uint8_t)rid; }
        }
    }
    for (int k = 0; k < 12; k++) {
        double t = a + 2 * M_PI * k / 12 + fk_uniform(F, -0.12, 0.12), r = 6.3 + fk_uniform(F, -0.3, 0.3), x = cx + r * cos(t), y = cy + r * sin(t);
        if (fk_inside(F, x, y, 1.0)) fk_pit(F, x, y, 0.65, 0.4, "hoof print", 0.0);
    }
    fk_take(F, cx, cy, 9.5);
    return "wagon turnaround ruts";
}

static const char *sig_frontier_dry_wash(Fk *F) {
    FkPts c = fk_curve(F, NAN, fk_uniform(F, -3, 3), fk_uniform(F, -3, 3));
    size_t N = (size_t)F->n * F->n; double *arc, *d = fk_dist_to(F, c, 8.0, &arc);
    uint8_t *bed = fk_mask(F); int mid = fk_mat(F, "dry mud"), bk = fk_mat(F, "cut bank");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 7.5)) continue;
        double wd = 3.6 + 0.9 * sin(arc[q] * 0.45) + 0.5 * sin(arc[q] * 1.3 + 2.0);
        if (d[q] < wd) { F->h[q] = -0.4; F->kind[q] = (uint8_t)mid; bed[q] = 1; F->free[q] = 0; }
        else if (d[q] < wd + 0.9) { double t = (d[q] - wd) / 0.9; F->h[q] = -0.4 * (1 - t) + F->h[q] * t; F->kind[q] = (uint8_t)bk; }
    }
    uint8_t *cm = g_dup(F, bed);
    fk_poly_cracks(F, cm, 2.8, 0.45, 0.4, "mud crack", 0.2);
    fk_pebbles(F, 12, bed, 0.55, 0.9, 0.2, 0.4, "wash gravel");
    return "dry wash";
}

static const char *sig_frontier_playing_cards(Fk *F) {
    G_BEGIN(4.2)
    double px[5], py[5], pa[5]; int cid = fk_mat(F, "playing card");
    for (int k = 0; k < 5; k++) {
        double r = fk_uniform(F, 0, 2.2), t = fk_uniform(F, 0, 2 * M_PI); px[k] = r * cos(t); py[k] = r * sin(t); pa[k] = fk_uniform(F, 0, M_PI);
    }
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        for (int k = 0; k < 5; k++) {
            double X = u - px[k], Y = v - py[k], uu = X * cos(pa[k]) + Y * sin(pa[k]), vv = -X * sin(pa[k]) + Y * cos(pa[k]);
            if (fabs(uu) < 0.95 && fabs(vv) < 0.65) { double z = b + 0.2 + 0.035 * k; if (z > F->h[q] || F->kind[q] != (uint8_t)cid) { F->h[q] = z; F->kind[q] = (uint8_t)cid; } }
        }
    }
    fk_take(F, cx, cy, 4.2);
    return "scattered playing cards";
}

static const char *sig_frontier_barrel_ring(Fk *F) {
    G_BEGIN(4.2)
    int rid = fk_mat(F, "rust ring"), did = fk_mat(F, "dry dust");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v);
        if (d < 1.9) { F->h[q] = b - 0.15; F->kind[q] = (uint8_t)did; }
        else if (d < 2.9) { double t = fabs(d - 2.4) / 0.5; F->h[q] = b + 0.22 * sqrt(fmax(0, 1 - t * t)) + 0.08; F->kind[q] = (uint8_t)rid; }
    }
    fk_take(F, cx, cy, 4.0);
    return "barrel ring in the dust";
}

static const char *sig_frontier_sidewinder_track(Fk *F) {
    G_BEGIN(6.6)
    int id = fk_mat(F, "sidewinder track");
    for (int k = 0; k < 7; k++) {
        double u0 = -4.8 + 1.6 * k;
        const double uv[8] = { u0 - 0.6, -1.4, u0 - 0.2, -0.5, u0 + 0.3, 0.5, u0 + 0.55, 1.4 };
        g_cutpoly(F, cx, cy, ca, sa, uv, 4, b, 0.5, 0.3, id);
    }
    fk_take(F, cx, cy, 6.0);
    return "sidewinder track";
}

static const char *sig_frontier_chicken_scratch(Fk *F) {
    G_BEGIN(4.2)
    int id = fk_mat(F, "scratched dirt");
    for (int k = 0; k < 5; k++) {
        double r = fk_uniform(F, 0, 2.4), t = fk_uniform(F, 0, 2 * M_PI), x = cx + r * cos(t), y = cy + r * sin(t), h0 = fk_uniform(F, 0, 2 * M_PI);
        for (int s = -1; s <= 1; s++) g_cutseg(F, b, x, y, x + 1.6 * cos(h0 + 0.65 * s), y + 1.6 * sin(h0 + 0.65 * s), 0.5, 0.25, id);
    }
    fk_take(F, cx, cy, 4.0);
    return "chicken scratchings";
}

static const char *sig_frontier_dropped_wheel(Fk *F) {
    G_BEGIN(5.2)
    int rid = fk_mat(F, "wheel rim"), sid = fk_mat(F, "wheel spoke"), hid = fk_mat(F, "wheel hub");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v), ang = atan2(v, u), ph = fabs(g_pmod(ang + M_PI / 10, M_PI / 5) - M_PI / 10), z = -1; int id = 0;
        if (d > 3.1 && d < 4.2) { z = b + 0.3; id = rid; }
        else if (d < 1.0) { z = b + 0.42; id = hid; }
        else if (d >= 1.0 && d <= 3.1 && d * sin(ph) < 0.5) { z = b + 0.26; id = sid; }
        if (id && z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)id; }
    }
    fk_take(F, cx, cy, 5.0);
    return "wagon wheel lying flat";
}

/* ================================================================== graveyard */
static const char *sig_graveyard_raked_gravel_walk(Fk *F) {
    FkPts c = fk_curve(F, NAN, fk_uniform(F, -3, 3), fk_uniform(F, -1.5, 1.5));
    size_t N = (size_t)F->n * F->n; double *arc, *d = fk_dist_to(F, c, 5.0, &arc);
    int gid = fk_mat(F, "raked gravel"), eid = fk_mat(F, "kerb edging");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 4.6)) continue;
        if (d[q] < 3.5) {
            double z = 0.12;
            if (d[q] < 3.1 && g_pmod(d[q] + 0.25 * sin(arc[q] * 0.8), 1.1) < 0.45) z -= 0.28;
            F->h[q] = z; F->kind[q] = (uint8_t)gid;
        } else if (d[q] < 4.5) {
            double z = 0.38; if (g_pmod(arc[q], 2.4) < 0.4) z -= 0.3;
            F->h[q] = z; F->kind[q] = (uint8_t)eid;
        }
        F->free[q] = 0;
    }
    return "raked gravel walk";
}

static const char *sig_graveyard_spoil_heap(Fk *F) {
    G_BEGIN(9.0)
    int sid = fk_mat(F, "spoil earth"), pid = fk_mat(F, "plank");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double hu = u / 6.3, hv = (v + 1.2) / 3.9, e = hu * hu + hv * hv;
        if (e < 1) {
            double ang = atan2(v + 1.2, u), hh = 1.0 * pow(1 - e, 0.6) * (0.85 + 0.15 * sin(3 * u + v));
            hh -= 0.3 * pow(fmax(0, sin(6 * ang)), 6) * g_smooth(e * 2.0);
            if (hh < 0.05) hh = 0.05;
            F->h[q] = b + hh; F->kind[q] = (uint8_t)sid;
        } else if (fabs(u) < 3.8 && fabs(v - 5.3) < 1.15) {
            double z = b + 0.28; if (fabs(v - 5.3) < 0.25) z -= 0.28;
            F->h[q] = z; F->kind[q] = (uint8_t)pid;
        }
    }
    fk_take(F, cx, cy, 8.8);
    return "gravedigger's spoil heap";
}

static const char *sig_graveyard_railed_plot(Fk *F) {
    G_BEGIN(9.0)
    const double hx = 5.3, hy = 3.6; int kid = fk_mat(F, "kerb"), sid = fk_mat(F, "grave soil");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double e = fmax(fabs(u) - hx, fabs(v) - hy);
        if (e < 0) { F->h[q] = b + 0.2; F->kind[q] = (uint8_t)sid; }
        else if (e < 1.3) { F->h[q] = b + 0.4; F->kind[q] = (uint8_t)kid; }
    }
    double cu = hx + 0.65, cv = hy + 0.65; int nu = 5, nv = 3;
    for (int k = 0; k <= nu; k++) for (int s = -1; s <= 1; s += 2) {
        double uu = -cu + 2 * cu * k / nu, x, y; g_w2(cx, cy, ca, sa, uu, s * cv, &x, &y);
        if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, (k == 0 || k == nu) ? 0.72 : 0.6, 0.6, "railing socket", 0.0);
    }
    for (int k = 1; k < nv; k++) for (int s = -1; s <= 1; s += 2) {
        double vv = -cv + 2 * cv * k / nv, x, y; g_w2(cx, cy, ca, sa, s * cu, vv, &x, &y);
        if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 0.6, 0.6, "railing socket", 0.0);
    }
    int cid = fk_mat(F, "carved cross");
    const double cv1[4] = { -3.4, -1.2, -3.4, 1.2 }, cv2[4] = { -4.2, -0.4, -2.6, -0.4 };
    g_cutpoly(F, cx, cy, ca, sa, cv1, 2, b + 0.2, 0.5, 0.3, cid); g_cutpoly(F, cx, cy, ca, sa, cv2, 2, b + 0.2, 0.5, 0.3, cid);
    fk_take(F, cx, cy, 9.0);
    return "railed family plot";
}

static const char *sig_graveyard_dropped_wreath(Fk *F) {
    G_BEGIN(4.9)
    int wid = fk_mat(F, "funeral wreath"), rid = fk_mat(F, "ribbon");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v), ang = atan2(v, u);
        if (d > 1.4 && d < 3.0) { double t = fabs(d - 2.2) / 0.8, z = b + 0.3 * sqrt(1 - t * t) + 0.06 * sin(ang * 13) + 0.05; if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)wid; } }
        double d1 = g_segdist(u, v, 0, -2.9, -1.3, -4.3), d2 = g_segdist(u, v, 0, -2.9, 1.3, -4.3);
        if (fmin(d1, d2) < 0.55 && d > 2.3) { double z = b + 0.24; if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)rid; } }
    }
    fk_take(F, cx, cy, 4.8);
    return "dropped funeral wreath";
}

static const char *sig_graveyard_molehills(Fk *F) {
    G_BEGIN(6.0)
    int id = fk_mat(F, "molehill soil");
    double mx[3] = { -2.8, 0.4, 2.9 }, my[3] = { -1.2, 1.8, -0.9 }, mr[3] = { 1.4, 1.7, 1.3 };
    for (int k = 0; k < 3; k++) { mx[k] += fk_uniform(F, -0.4, 0.4); my[k] += fk_uniform(F, -0.4, 0.4); }
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d1 = g_segdist(u, v, mx[0], my[0], mx[1], my[1]), d2 = g_segdist(u, v, mx[1], my[1], mx[2], my[2]), dd = fmin(d1, d2);
        if (dd < 0.5) { double z = b + 0.28 * sqrt(1 - (dd / 0.5) * (dd / 0.5)); if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)id; } }
    }
    for (int k = 0; k < 3; k++) { double x, y; g_w2(cx, cy, ca, sa, mx[k], my[k], &x, &y); g_dome(F, x, y, mr[k], 0.75, b, id); }
    fk_take(F, cx, cy, 6.0);
    return "molehills and runs";
}

static const char *sig_graveyard_fallen_headstone(Fk *F) {
    G_BEGIN(5.6)
    int sid = fk_mat(F, "fallen headstone"), cid = fk_mat(F, "carved lettering");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        int in = (u > -2.7 && u < 1.0 && fabs(v) < 1.7) || (u >= 1.0 && ((u - 1.0) / 1.7) * ((u - 1.0) / 1.7) + (v / 1.7) * (v / 1.7) < 1);
        if (in) {
            double z = b + 0.5 + 0.04 * u;
            if ((fabs(u - 0.9) < 0.25 && fabs(v) < 1.1) || (fabs(v - 0.35) < 0.25 && fabs(u - 0.9) < 0.85) ||
                ((fabs(u + 2.0) < 0.25 || fabs(u + 0.8) < 0.25) && fabs(v) < 1.0)) { z -= 0.3; F->kind[q] = (uint8_t)cid; }
            else F->kind[q] = (uint8_t)sid;
            F->h[q] = z;
        }
    }
    fk_take(F, cx, cy, 5.2);
    return "fallen headstone";
}

static const char *sig_graveyard_vase_rings(Fk *F) {
    G_BEGIN(4.6)
    int id = fk_mat(F, "vase mark");
    for (int k = 0; k < 3; k++) {
        double t = a + 2 * M_PI * k / 3, x = cx + 2.5 * cos(t), y = cy + 2.5 * sin(t);
        g_cutcircle(F, b, x, y, 1.25, 0.5, 0.35, id);
    }
    fk_take(F, cx, cy, 4.6);
    return "flower vase rings";
}

static const char *sig_graveyard_eave_drip_line(Fk *F) {
    G_BEGIN(7.0)
    int id = fk_mat(F, "drip trench"), gid = 0; (void)gid;
    double x0, y0, x1, y1; g_w2(cx, cy, ca, sa, -6.2, 0, &x0, &y0); g_w2(cx, cy, ca, sa, 6.2, 0, &x1, &y1);
    g_cutseg(F, b, x0, y0, x1, y1, 1.4, 0.3, id);
    uint8_t *m = fk_mask(F);
    G_WL(w) { size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV if (fabs(u) < 6.0 && fabs(v) > 1.0 && fabs(v) < 2.4) m[q] = 1; }
    for (int k = 0; k < 8; k++) { double x, y; g_w2(cx, cy, ca, sa, -5.1 + 1.45 * k, 0, &x, &y); if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 0.6, 0.7, "drip pit", 0.0); }
    fk_scatter(F, m, 9, 1.8, 2.3, 0.22, 0.35, "dot", "splash gravel");
    fk_take(F, cx, cy, 6.8);
    return "eave drip line";
}

/* ================================================================== forest */
static const char *sig_forest_root_flare_web(Fk *F) {
    double cx, cy; if (!fk_spot(F, 11.0, NULL, &cx, &cy)) return NULL;
    FkWin w0 = fk_win(F, cx, cy, 3.0); double b = fk_win_median(F, w0); int id = fk_mat(F, "root");
    int nr = fk_int(F, 4, 6); double h0 = fk_uniform(F, 0, 2 * M_PI);
    for (int k = 0; k < nr; k++) {
        double hd = h0 + 2 * M_PI * k / nr + fk_uniform(F, -0.25, 0.25), len = fk_uniform(F, 8, 10.5);
        FkPts p = fk_walk(F, cx, cy, len, 0.5, 0.12, hd);
        g_ridge(F, p, 1.5, 0.5, 0.85, b, id);
        double x, y, tx, ty; int kk; fk_pts_at(p, fk_pts_length(p) * fk_uniform(F, 0.35, 0.55), &x, &y, &kk);
        fk_pts_tangent(p, kk, &tx, &ty);
        FkPts p2 = fk_walk(F, x, y, len * 0.45, 0.5, 0.15, atan2(ty, tx) + (fk_int(F, 0, 2) ? 0.8 : -0.8));
        g_ridge(F, p2, 0.9, 0.5, 0.55, b, id);
    }
    g_dome(F, cx, cy, 2.4, 0.6, b, id);
    fk_take(F, cx, cy, 10.0);
    return "buttress root flare";
}

static const char *sig_forest_boar_wallow(Fk *F) {
    G_BEGIN(9.4)
    size_t N = (size_t)F->n * F->n; uint8_t *m = fk_blob(F, cx, cy, 3.8, 0.3, 5);
    fk_pool(F, m, 0.7, "muddy water", 0, 0);
    uint8_t *inv = fk_mask(F); for (size_t q = 0; q < N; q++) inv[q] = !m[q];
    double *e = fk_edt(F, inv, NULL); int rid = fk_mat(F, "churned earth");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q] || m[q]) continue;
        if (e[q] < 1.5) { double z = b + 0.32 * sin(M_PI * e[q] / 1.5); if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)rid; } }
    }
    for (int k = 0; k < 5; k++) {
        double t = a + 2 * M_PI * k / 5 + fk_uniform(F, -0.3, 0.3), x = cx + 5.8 * cos(t), y = cy + 5.8 * sin(t);
        if (!fk_inside(F, x, y, 1.0)) continue;
        FkPts p = fk_walk(F, x, y, 3.5, 0.4, 0.2, t + fk_uniform(F, 1.2, 1.9));
        fk_cut_line(F, p, 0.8, 0.35, "rooted-up earth", 'u', NULL);
    }
    for (int k = 0; k < 4; k++) {
        double t = fk_uniform(F, 0, 2 * M_PI), x = cx + 5.0 * cos(t), y = cy + 5.0 * sin(t);
        if (fk_inside(F, x, y, 1.0)) { fk_pit(F, x, y, 0.65, 0.4, "trotter print", 0.0); fk_pit(F, x + 1.5 * cos(t + 1.5), y + 1.5 * sin(t + 1.5), 0.65, 0.4, "trotter print", 0.0); }
    }
    fk_take(F, cx, cy, 9.0);
    return "boar wallow";
}

static const char *sig_forest_bedrock_outcrop(Fk *F) {
    G_BEGIN(9.0)
    uint8_t *m = fk_blob(F, cx, cy, 6.8, 0.3, 6); g_and_free(F, m);
    int id = fk_mat(F, "bedrock"), sid = fk_mat(F, "glacial scratch"), mid = fk_mat(F, "moss pocket");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!m[q] || !F->allow[q]) continue;
        F->h[q] = b + 0.35 + 0.06 * sin(0.9 * fk_x(F, i)) * sin(1.1 * fk_y(F, j)); F->kind[q] = (uint8_t)id;
    }
    uint8_t *cm = g_dup(F, m); fk_poly_cracks(F, cm, 3.8, 0.45, 0.45, "joint", 0.0);
    for (int k = 0; k < 6; k++) {
        double v0 = -3.3 + 1.2 * k, u0 = fk_uniform(F, -3.5, 0.5), len = fk_uniform(F, 3, 6), x0, y0, x1, y1;
        g_w2(cx, cy, ca, sa, u0, v0, &x0, &y0); g_w2(cx, cy, ca, sa, u0 + len, v0 + fk_uniform(F, -0.2, 0.2), &x1, &y1);
        g_cutseg(F, b + 0.35, x0, y0, x1, y1, 0.5, 0.25, sid);
    }
    for (int k = 0; k < 2; k++) {
        double r = fk_uniform(F, 0.5, 3.2), t = fk_uniform(F, 0, 2 * M_PI), x = cx + r * cos(t), y = cy + r * sin(t);
        if (fk_inside(F, x, y, 1.0)) fk_pit(F, x, y, 1.1, 0.45, "moss pocket", 0.0);
    }
    (void)mid;
    fk_claim(F, m);
    return "bedrock outcrop";
}

static const char *sig_forest_bark_gallery_plate(Fk *F) {
    G_BEGIN(4.8)
    int bid = fk_mat(F, "bark"), gid = fk_mat(F, "beetle gallery"); double top = b + 0.45;
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double e = (u / 4.0) * (u / 4.0) + (v / 2.5) * (v / 2.5);
        if (e < 1.0 + 0.1 * sin(3 * u)) { F->h[q] = top + 0.04 * v; F->kind[q] = (uint8_t)bid; }
    }
    const double mid[4] = { -3.0, 0, 3.0, 0 };
    g_cutpoly(F, cx, cy, ca, sa, mid, 2, top, 0.5, 0.3, gid);
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 5; k++) {
        double u0 = -2.2 + 1.1 * k + (s > 0 ? 0 : 0.55);
        const double uv[10] = { u0, 0.2 * s, u0 + 0.35, 0.9 * s, u0 - 0.2, 1.4 * s, u0 + 0.1, 1.8 * s, u0 + 0.1, 1.8 * s };
        g_cutpoly(F, cx, cy, ca, sa, uv, 4, top, 0.5, 0.3, gid);
    }
    fk_take(F, cx, cy, 4.6);
    return "beetle-galleried bark";
}

static const char *sig_forest_squirrel_digs(Fk *F) {
    G_BEGIN(5.0)
    double px[6], py[6]; int np = 0;
    for (int tries = 0; tries < 60 && np < 6; tries++) {
        double r = 3.8 * sqrt(fk_uniform(F, 0, 1)), t = fk_uniform(F, 0, 2 * M_PI), x = r * cos(t), y = r * sin(t); int ok = 1;
        for (int k = 0; k < np; k++) if (hypot(x - px[k], y - py[k]) < 1.9) ok = 0;
        if (ok) { px[np] = x; py[np] = y; np++; }
    }
    uint8_t *m = fk_mask(F);
    G_WL(w) { size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV if (hypot(u, v) < 4.5) m[q] = 1; }
    for (int k = 0; k < np; k++) fk_pit(F, cx + px[k], cy + py[k], fk_uniform(F, 0.65, 0.95), 0.55, "dug hole", 0.18);
    fk_scatter(F, m, 8, 1.8, 2.2, 0.2, 0.3, "dot", "nut shell");
    fk_take(F, cx, cy, 4.8);
    return "squirrel digs";
}

static const char *sig_forest_fiddleheads(Fk *F) {
    G_BEGIN(5.0)
    for (int k = 0; k < 3; k++) {
        double phi = M_PI / 2 + (k - 1) * 0.5, s = k == 1 ? 1.0 : (k == 0 ? 1.0 : -1.0), bx = 0, by = -3.0;
        double ex = bx + 3.0 * cos(phi), ey = by + 3.0 * sin(phi), nx = -sin(phi) * s, ny = cos(phi) * s, ccx = ex + 1.1 * nx, ccy = ey + 1.1 * ny;
        double a0 = atan2(ey - ccy, ex - ccx); int ns = 16, nc = 22; FkPts p = fk_pts(F, ns + nc);
        for (int q = 0; q < ns; q++) { double t = (double)q / ns, u = bx + t * (ex - bx) + 0.3 * sin(t * M_PI) * nx * -1, v = by + t * (ey - by) + 0.3 * sin(t * M_PI) * ny * -1; g_w2(cx, cy, ca, sa, u, v, &p.x[q], &p.y[q]); }
        for (int q = 0; q < nc; q++) { double t = (double)q / (nc - 1), th = a0 - s * 1.5 * M_PI * t, r = 1.1 - 0.55 * t; g_w2(cx, cy, ca, sa, ccx + r * cos(th), ccy + r * sin(th), &p.x[ns + q], &p.y[ns + q]); }
        fk_tube(F, p, 0.95, "fern frond", 0.25);
    }
    fk_take(F, cx, cy, 5.0);
    return "unfurling fern fiddleheads";
}

static const char *sig_forest_trillium(Fk *F) {
    G_BEGIN(4.4)
    int lid = fk_mat(F, "trillium leaf"), fid = fk_mat(F, "trillium flower");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        for (int k = 0; k < 3; k++) {
            double t = 2 * M_PI * k / 3, uu = u * cos(t) + v * sin(t) - 1.9, vv = -u * sin(t) + v * cos(t);
            if ((uu / 1.55) * (uu / 1.55) + (vv / 0.85) * (vv / 0.85) < 1) { double z = b + 0.26; if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)lid; } }
        }
    }
    g_dome(F, cx, cy, 0.8, 0.4, b + 0.2, fid);
    fk_take(F, cx, cy, 4.2);
    return "trillium leaves";
}

static const char *sig_forest_woodpecker_chips(Fk *F) {
    G_BEGIN(5.0)
    int did = fk_mat(F, "bark dust"); uint8_t *m = fk_mask(F);
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double e = (u / 4.2) * (u / 4.2) + (v / 3.0) * (v / 3.0);
        if (e < 1) { F->h[q] = b - 0.18 * g_smooth((1 - e) * 3); F->kind[q] = (uint8_t)did; if (e < 0.85) m[q] = 1; }
    }
    fk_scatter(F, m, 16, 1.4, 2.4, 0.2, 0.35, "needle", "bark chip");
    fk_take(F, cx, cy, 4.8);
    return "woodpecker chips";
}

/* ================================================================== dungeon */
static const char *sig_dungeon_coat_of_arms(Fk *F) {
    G_BEGIN(9.0)
    uint8_t *m = fk_mask(F); int id = fk_mat(F, "heraldic inlay"), rid = fk_mat(F, "red inlay"), jid = fk_mat(F, "inlay joint");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double s = u - 0.5; int in = 0;
        if (u > -5.2 && u <= 0.5 && fabs(v) < 4.6) in = 1;
        else if (u > 0.5 && u < 6.8 && fabs(v) < 4.6 * sqrt(fmax(0, 1 - (s / 6.3) * (s / 6.3)))) in = 1;
        m[q] = (uint8_t)in;
    }
    double *e = fk_edt(F, m, NULL);
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue; G_UV
        double z = b + 0.2; int k = id;
        if (e[q] > 0.9 && e[q] < 1.4) { z -= 0.45; k = jid; }
        else if (e[q] >= 1.4) {
            if (((v < 0) != (u < -1.0))) { z += 0.22; k = rid; }
            if (fabs(v) < 0.25 || fabs(u + 1.0) < 0.25) { z = b + 0.2 - 0.4; k = jid; }
        }
        F->h[q] = z; F->kind[q] = (uint8_t)k;
    }
    for (int s = -1; s <= 1; s += 2) { double x, y; g_w2(cx, cy, ca, sa, 3.0, 2.3 * s, &x, &y); if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 0.7, 0.3, "roundel", 0.0); }
    fk_claim(F, m);
    return "inlaid coat of arms";
}

static const char *sig_dungeon_cistern_grate(Fk *F) {
    G_BEGIN(8.0)
    int pid = fk_mat(F, "cistern water"), bid = fk_mat(F, "iron bar"), cid = fk_mat(F, "curb flag");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v), ang = atan2(v, u);
        if (d < 5.1) {
            double z = b - 0.95; int k = pid;
            if (fabs(g_pmod(v + 0.85, 1.7) - 0.85) < 0.45 || fabs(u) < 0.45) { z = b - 0.08; k = bid; }
            F->h[q] = z; F->kind[q] = (uint8_t)k;
        } else if (d < 6.3) {
            double z = b + 0.18, sec = 2 * M_PI / 16, ph = g_pmod(ang, sec);
            if (d * fmin(ph, sec - ph) < 0.25) z -= 0.3;
            F->h[q] = z; F->kind[q] = (uint8_t)cid;
        }
    }
    fk_take(F, cx, cy, 7.6);
    return "barred cistern";
}

static const char *sig_dungeon_labyrinth(Fk *F) {
    G_BEGIN(9.0)
    int sid = fk_mat(F, "labyrinth slab"), gid = fk_mat(F, "labyrinth groove");
    double gap[5]; for (int k = 0; k < 5; k++) gap[k] = fk_uniform(F, -M_PI, M_PI);
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v), ang = atan2(v, u);
        if (d >= 8.4) continue;
        double z = b + 0.15; int k = sid;
        for (int r = 0; r < 5; r++) {
            double rr = 1.7 + 1.45 * r;
            if (fabs(d - rr) < 0.25) { double da = fabs(g_pmod(ang - gap[r] + M_PI, 2 * M_PI) - M_PI); if (da * rr > 0.6) { z -= 0.35; k = gid; } }
        }
        if (d < 0.7) { z -= 0.45; k = gid; }
        if (d > 8.0) z -= 0.3;
        F->h[q] = z; F->kind[q] = (uint8_t)k;
    }
    fk_take(F, cx, cy, 8.8);
    return "carved labyrinth";
}

static const char *sig_dungeon_tally_marks(Fk *F) {
    G_BEGIN(4.2)
    int id = fk_mat(F, "scratched tally");
    for (int row = 0; row < 2; row++) {
        double vc = row ? -1.6 : 1.6; int ns = row ? 3 : 4;
        for (int k = 0; k < ns; k++) { double uu = -2.0 + 0.95 * k; const double uv[4] = { uu, vc - 1.0, uu, vc + 1.0 }; g_cutpoly(F, cx, cy, ca, sa, uv, 2, b, 0.5, 0.3, id); }
        if (!row) { const double uv[4] = { -2.4, vc - 0.9, 1.2, vc + 0.9 }; g_cutpoly(F, cx, cy, ca, sa, uv, 2, b, 0.5, 0.3, id); }
    }
    fk_take(F, cx, cy, 4.2);
    return "prisoner's tally marks";
}

static const char *sig_dungeon_nine_mens_morris(Fk *F) {
    G_BEGIN(6.0)
    int sid = fk_mat(F, "game slab"), gid = fk_mat(F, "game lines"); double top = b + 0.18;
    G_WL(w) { size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV if (fabs(u) < 3.9 && fabs(v) < 3.9) { F->h[q] = top; F->kind[q] = (uint8_t)sid; } }
    for (int k = 1; k <= 3; k++) {
        double s = 1.1 * k; const double uv[10] = { -s, -s, s, -s, s, s, -s, s, -s, -s };
        g_cutpoly(F, cx, cy, ca, sa, uv, 5, top, 0.5, 0.3, gid);
    }
    for (int k = 0; k < 4; k++) { double c = cos(k * M_PI / 2), s = sin(k * M_PI / 2); const double uv[4] = { 1.1 * c, 1.1 * s, 3.3 * c, 3.3 * s }; g_cutpoly(F, cx, cy, ca, sa, uv, 2, top, 0.5, 0.3, gid); }
    fk_take(F, cx, cy, 5.8);
    return "nine men's morris board";
}

static const char *sig_dungeon_wax_drips(Fk *F) {
    G_BEGIN(4.4)
    int id = fk_mat(F, "candle wax");
    static const double dx[6] = { 0, 2.4, 3.5, -0.8, -0.5, 1.2 }, dy[6] = { 0, -0.2, 0.3, -2.4, -3.4, 2.2 }, dr[6] = { 1.7, 0.9, 0.6, 0.8, 0.55, 0.6 };
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        for (int k = 0; k < 6; k++) {
            double d = hypot(u - dx[k], v - dy[k]);
            if (d < dr[k]) { double z = b + 0.32 * fmin(1.0, (dr[k] - d) / 0.4); if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)id; } }
        }
        if (g_segdist(u, v, 0.8, 0, 2.4, -0.2) < 0.5 || g_segdist(u, v, -0.2, -1.2, -0.8, -2.4) < 0.5) { double z = b + 0.26; if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)id; } }
    }
    fk_take(F, cx, cy, 4.4);
    return "candle wax drips";
}

static const char *sig_dungeon_chain_drag_scrape(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), fk_uniform(F, -2, 2));
    fk_cut_line(F, p, 1.3, 0.28, "drag scrape", 'u', NULL);
    double L = fk_pts_length(p), s = 0.15 * L; int alt = 1;
    for (; s < 0.85 * L; s += 1.9) {
        double x, y, nx, ny; int k; fk_pts_at(p, s, &x, &y, &k); fk_pts_normal(p, k, &nx, &ny); alt = -alt;
        x += nx * 0.3 * alt; y += ny * 0.3 * alt;
        if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 0.6, 0.4, "chain link dent", 0.0);
    }
    return "dragged chain scrape";
}

static const char *sig_dungeon_lead_sockets(Fk *F) {
    G_BEGIN(5.2)
    int lid = fk_mat(F, "poured lead"), iid = fk_mat(F, "iron staple");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        for (int k = -1; k <= 1; k++) {
            double uu = u - 3.0 * k, ang = atan2(v, uu), lim = 1.35 + 0.1 * sin(ang * 5 + k);
            if (fabs(uu) < lim && fabs(v) < lim) {
                double z = b + 0.2; int id = lid;
                if (fabs(uu) < 0.95 && fabs(v) < 0.35) { z = b - 0.4; id = iid; }
                F->h[q] = z; F->kind[q] = (uint8_t)id;
            }
        }
    }
    fk_take(F, cx, cy, 5.2);
    return "lead-poured staple sockets";
}

/* ================================================================== temple */
static const char *sig_temple_serpent_processional(Fk *F) {
    FkPts base = fk_curve(F, NAN, fk_uniform(F, -2, 2), 0.0); int n = base.n; double L0 = fk_pts_length(base), ph = fk_uniform(F, 0, 2 * M_PI);
    FkPts p = fk_pts(F, n);
    for (int k = 0; k < n; k++) { double nx, ny; fk_pts_normal(base, k, &nx, &ny); double sv = 2.3 * sin(2 * M_PI * (L0 * k / (n - 1)) / 11.5 + ph); p.x[k] = base.x[k] + nx * sv; p.y[k] = base.y[k] + ny * sv; }
    double L = fk_pts_length(p), sH = L * fk_uniform(F, 0.6, 0.7); size_t N = (size_t)F->n * F->n;
    double *arc, *d = fk_dist_to(F, p, 3.2, &arc); int sid = fk_mat(F, "serpent body"), gid = fk_mat(F, "serpent scale");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 3.2)) continue;
        double wd = 1.75 + 0.75 * g_smooth((arc[q] - (sH - 4.0)) / 3.0), dd = arc[q] <= sH ? d[q] : hypot(arc[q] - sH, d[q]);
        if (dd >= wd) continue;
        double hh = 0.5 * sqrt(1 - (dd / wd) * (dd / wd));
        if (arc[q] <= sH - 0.4 && dd < wd - 0.3 && g_pmod(arc[q] + 0.9 * d[q], 1.7) < 0.45) hh -= 0.3;
        hh = fmax(hh, 0.0);
        if (hh > F->h[q] - 0.0) { F->h[q] = hh; F->kind[q] = (uint8_t)((hh < 0.45 && dd < wd - 0.3) ? gid : sid); }
        F->free[q] = 0;
    }
    double x, y, nx, ny; int k; fk_pts_at(p, sH - 1.2, &x, &y, &k); fk_pts_normal(p, k, &nx, &ny);
    for (int sg = -1; sg <= 1; sg += 2) if (fk_inside(F, x + nx * sg, y + ny * sg, 0.8)) fk_pit(F, x + nx * sg, y + ny * sg, 0.6, 0.35, "serpent eye", 0.0);
    return "feathered serpent processional";
}

static const char *sig_temple_lustral_basin(Fk *F) {
    G_BEGIN(8.6)
    int wid = fk_mat(F, "basin water"), sid = fk_mat(F, "basin step"), cid = fk_mat(F, "coping");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double m = fmax(fabs(u), fabs(v)), z; int k = sid;
        if (m < 1.4) { z = b - 0.9; k = wid; }
        else if (m < 2.8) z = b - 0.6;
        else if (m < 4.2) z = b - 0.3;
        else if (m < 5.6) { z = b + 0.2; k = cid; if (fabs(m - 5.35) < 0.25) z -= 0.3; }
        else continue;
        F->h[q] = z; F->kind[q] = (uint8_t)k;
    }
    fk_pit(F, cx, cy, 0.6, 0.3, "drain eye", 0.0);
    fk_take(F, cx, cy, 8.2);
    return "stepped lustral basin";
}

static const char *sig_temple_calendar_disc(Fk *F) {
    G_BEGIN(8.2)
    int fid = fk_mat(F, "sun face"), bid = fk_mat(F, "day band"), rid = fk_mat(F, "sun rays"), gid = fk_mat(F, "ring groove");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double d = hypot(u, v), ang = atan2(v, u), z = 0; int k = 0;
        if (d < 1.8) { z = b + 0.45; k = fid; }
        else if (d < 2.4) { z = b - 0.25; k = gid; }
        else if (d < 2.7) { z = b + 0.1; k = bid; }
        else if (d < 4.6) {
            double sec = 2 * M_PI / 12, ph = g_pmod(ang, sec); z = b + 0.3; k = bid;
            if (d * fmin(ph, sec - ph) < 0.22) z -= 0.3;
        }
        else if (d < 5.1) { z = b - 0.25; k = gid; }
        else if (d < 6.9) {
            double phi = fabs(g_pmod(ang + M_PI / 8, M_PI / 4) - M_PI / 8), hw = (M_PI / 8) * (0.85 - 0.5 * (d - 5.1) / 1.8);
            z = b + 0.1; k = rid; if (phi < hw) z = b + 0.35;
        }
        else if (d < 7.4) { z = b - 0.25; k = gid; }
        if (k) { F->h[q] = z; F->kind[q] = (uint8_t)k; }
    }
    for (int s = -1; s <= 1; s += 2) { double x, y; g_w2(cx, cy, ca, sa, 0.7 * s, 0.3, &x, &y); if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 0.6, 0.3, "sun eye", 0.0); }
    fk_take(F, cx, cy, 8.0);
    return "carved calendar disc";
}

static const char *sig_temple_square_spiral_fret(Fk *F) {
    G_BEGIN(6.2)
    int sid = fk_mat(F, "fret tile"), gid = fk_mat(F, "fret groove"); double top = b + 0.2;
    G_WL(w) { size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV if (fabs(u) < 3.9 && fabs(v) < 3.9) { F->h[q] = top; F->kind[q] = (uint8_t)sid; } }
    static const double uv[24] = { -3.3, -3.3, 3.3, -3.3, 3.3, 3.3, -2.2, 3.3, -2.2, -2.2, 2.2, -2.2, 2.2, 2.2, -1.1, 2.2, -1.1, -1.1, 1.1, -1.1, 1.1, 1.1, 0, 1.1 };
    g_cutpoly(F, cx, cy, ca, sa, uv, 12, top, 0.5, 0.3, gid);
    fk_take(F, cx, cy, 6.0);
    return "stepped spiral fret tile";
}

static const char *sig_temple_ankh_plaque(Fk *F) {
    G_BEGIN(6.5)
    int pid = fk_mat(F, "plaque"), aid = fk_mat(F, "carved ankh");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        if (fabs(u) < 3.0 && fabs(v) < 5.2) {
            double lu = u / 1.5, lv = (v - 2.6) / 1.9, iu = u / 0.6, iv = (v - 2.6) / 1.0;
            int loop = lu * lu + lv * lv < 1 && iu * iu + iv * iv > 1, stem = fabs(u) < 0.5 && v > -4.2 && v < 0.8, bar = fabs(v - 0.3) < 0.5 && fabs(u) < 2.2;
            if (loop || stem || bar) { F->h[q] = b - 0.28; F->kind[q] = (uint8_t)aid; }
            else { F->h[q] = b + 0.22; F->kind[q] = (uint8_t)pid; }
        }
    }
    fk_take(F, cx, cy, 6.4);
    return "carved ankh plaque";
}

static const char *sig_temple_cupmark_row(Fk *F) {
    G_BEGIN(7.4)
    int sid = fk_mat(F, "offering slab"), cid = fk_mat(F, "offering channel");
    G_WL(w) { size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV if (fabs(u) < 7.0 && fabs(v) < 2.2) { F->h[q] = b + 0.15; F->kind[q] = (uint8_t)sid; } }
    double x0, y0, x1, y1; g_w2(cx, cy, ca, sa, -4.2, 0, &x0, &y0); g_w2(cx, cy, ca, sa, 5.6, 0, &x1, &y1);
    g_cutseg(F, b + 0.15, x0, y0, x1, y1, 0.5, 0.3, cid);
    for (int k = 0; k < 4; k++) { double x, y; g_w2(cx, cy, ca, sa, -4.2 + 2.4 * k, 0, &x, &y); if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 0.9, 0.6, "offering cup", 0.12); }
    { double x, y; g_w2(cx, cy, ca, sa, 5.6, 0, &x, &y); if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, 1.2, 0.8, "libation bowl", 0.12); }
    fk_take(F, cx, cy, 7.2);
    return "row of offering cups";
}

static const char *sig_temple_palmette(Fk *F) {
    G_BEGIN(5.0)
    int pid = fk_mat(F, "palmette petal"), bid = fk_mat(F, "palmette bead");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double X = u, Y = v + 2.4;
        for (int k = 0; k < 7; k++) {
            double al = (k - 3) * 22.0 * M_PI / 180, dx = sin(al), dy = cos(al), uu = X * dx + Y * dy - 2.0, vv = -X * dy + Y * dx;
            if ((uu / 1.9) * (uu / 1.9) + (vv / 0.62) * (vv / 0.62) < 1) { double z = b + 0.3; if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)pid; } }
        }
        if (hypot(X, Y) < 1.0) { double z = b + 0.45; if (z > F->h[q]) { F->h[q] = z; F->kind[q] = (uint8_t)bid; } }
    }
    fk_take(F, cx, cy, 5.0);
    return "palmette inlay";
}

static const char *sig_temple_lewis_holes(Fk *F) {
    G_BEGIN(6.0)
    int bid = fk_mat(F, "ashlar block"), jid = fk_mat(F, "block joint"), lid = fk_mat(F, "lewis hole");
    G_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; G_UV
        double e = fmax(fabs(u) - 4.2, fabs(v) - 2.4);
        if (e < 0) {
            double z = b + 0.2; int k = bid;
            double hw = 0.55 - 0.15 * (u + 1.1) / 2.2;
            if (fabs(u) < 1.1 && fabs(v) < hw) { z = b - 0.6; k = lid; }
            F->h[q] = z; F->kind[q] = (uint8_t)k;
        } else if (e < 0.5) { F->h[q] = b - 0.3; F->kind[q] = (uint8_t)jid; }
        if (fabs(u) < 0.7 && fabs(v) > 2.0 && fabs(v) < 3.0) { F->h[q] = b - 0.55; F->kind[q] = (uint8_t)lid; }
    }
    fk_take(F, cx, cy, 5.8);
    return "ashlar block with lewis hole";
}

const FkDetail FK_SIG_G[] = {
    {"urban_cellar_stair_breach", sig_urban_cellar_stair_breach},
    {"urban_tank_tracks", sig_urban_tank_tracks},
    {"urban_hose_run", sig_urban_hose_run},
    {"urban_cobble_gaps", sig_urban_cobble_gaps},
    {"urban_scorch_ring", sig_urban_scorch_ring},
    {"urban_cable_duct_lid", sig_urban_cable_duct_lid},
    {"urban_askew_manhole", sig_urban_askew_manhole},
    {"urban_wire_coil", sig_urban_wire_coil},
    {"frontier_smithy_yard", sig_frontier_smithy_yard},
    {"frontier_wagon_turnaround", sig_frontier_wagon_turnaround},
    {"frontier_dry_wash", sig_frontier_dry_wash},
    {"frontier_playing_cards", sig_frontier_playing_cards},
    {"frontier_barrel_ring", sig_frontier_barrel_ring},
    {"frontier_sidewinder_track", sig_frontier_sidewinder_track},
    {"frontier_chicken_scratch", sig_frontier_chicken_scratch},
    {"frontier_dropped_wheel", sig_frontier_dropped_wheel},
    {"graveyard_raked_gravel_walk", sig_graveyard_raked_gravel_walk},
    {"graveyard_spoil_heap", sig_graveyard_spoil_heap},
    {"graveyard_railed_plot", sig_graveyard_railed_plot},
    {"graveyard_dropped_wreath", sig_graveyard_dropped_wreath},
    {"graveyard_molehills", sig_graveyard_molehills},
    {"graveyard_fallen_headstone", sig_graveyard_fallen_headstone},
    {"graveyard_vase_rings", sig_graveyard_vase_rings},
    {"graveyard_eave_drip_line", sig_graveyard_eave_drip_line},
    {"forest_root_flare_web", sig_forest_root_flare_web},
    {"forest_boar_wallow", sig_forest_boar_wallow},
    {"forest_bedrock_outcrop", sig_forest_bedrock_outcrop},
    {"forest_bark_gallery_plate", sig_forest_bark_gallery_plate},
    {"forest_squirrel_digs", sig_forest_squirrel_digs},
    {"forest_fiddleheads", sig_forest_fiddleheads},
    {"forest_trillium", sig_forest_trillium},
    {"forest_woodpecker_chips", sig_forest_woodpecker_chips},
    {"dungeon_coat_of_arms", sig_dungeon_coat_of_arms},
    {"dungeon_cistern_grate", sig_dungeon_cistern_grate},
    {"dungeon_labyrinth", sig_dungeon_labyrinth},
    {"dungeon_tally_marks", sig_dungeon_tally_marks},
    {"dungeon_nine_mens_morris", sig_dungeon_nine_mens_morris},
    {"dungeon_wax_drips", sig_dungeon_wax_drips},
    {"dungeon_chain_drag_scrape", sig_dungeon_chain_drag_scrape},
    {"dungeon_lead_sockets", sig_dungeon_lead_sockets},
    {"temple_serpent_processional", sig_temple_serpent_processional},
    {"temple_lustral_basin", sig_temple_lustral_basin},
    {"temple_calendar_disc", sig_temple_calendar_disc},
    {"temple_square_spiral_fret", sig_temple_square_spiral_fret},
    {"temple_ankh_plaque", sig_temple_ankh_plaque},
    {"temple_cupmark_row", sig_temple_cupmark_row},
    {"temple_palmette", sig_temple_palmette},
    {"temple_lewis_holes", sig_temple_lewis_holes},
    {NULL, NULL}
};
