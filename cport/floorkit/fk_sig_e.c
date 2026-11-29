/* fk_sig_e.c: new hand-made floor details for mine, swamp, cynder, targa, trederra, fortress (8 each). */
#include "fk.h"
#include <string.h>

#define WLOOP(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)

static double e_pm(double a, double b) { return fmod(fmod(a, b) + b, b); }
static double e_clip(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double e_ang(Fk *F) { return fk_uniform(F, 0, M_PI); }
static double e_sg(Fk *F) { return fk_int(F, 0, 2) ? 1.0 : -1.0; }
static double e_gmed(Fk *F) { FkWin w = { 0, F->n, 0, F->n }; return fk_win_median(F, w); }
static void e_up(Fk *F, size_t q, double top, int id) { if (F->allow[q] && top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
static void e_set(Fk *F, size_t q, double h, int id) { if (F->allow[q]) { F->h[q] = h; F->kind[q] = (uint8_t)id; } }
static void e_dn(Fk *F, size_t q, double d, int id) { if (F->allow[q]) { F->h[q] -= d; F->kind[q] = (uint8_t)id; } }
static void e_uv(const Fk *F, int i, int j, double cx, double cy, double ca, double sa, double *u, double *v) {
    double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy; *u = X * ca + Y * sa; *v = -X * sa + Y * ca;
}
/* distance from (px,py) to segment, t = position along it 0..1 */
static double e_segd(double px, double py, double x0, double y0, double x1, double y1, double *t) {
    double dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, s = l2 > 0 ? ((px - x0) * dx + (py - y0) * dy) / l2 : 0;
    s = e_clip(s); if (t) *t = s; return hypot(px - x0 - s * dx, py - y0 - s * dy);
}
/* a V-groove with a flat floor along a short segment (windowed, cheap) */
static void e_groove(Fk *F, double x0, double y0, double x1, double y1, double w, double depth, const char *name) {
    int id = fk_mat(F, name); double hw = w / 2;
    FkWin win = fk_win(F, (x0 + x1) / 2, (y0 + y1) / 2, hypot(x1 - x0, y1 - y0) / 2 + w + 0.4);
    WLOOP(win) {
        size_t q = fk_ix(F, i, j); double d = e_segd(fk_x(F, i), fk_y(F, j), x0, y0, x1, y1, NULL);
        if (d < hw) { double c = e_clip((hw - d) / (hw * 0.6)); e_dn(F, q, c * depth, id); }
    }
}
static uint8_t *e_free(Fk *F, uint8_t *m) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) m[q] = m[q] && F->free[q] && F->allow[q]; return m; }

/* ================================================================== mine */
/* turntable plate: round iron plate with rail slots and a hub, in a pit gap */
static const char *sig_mine_turntable_plate(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a), R0 = 6.0;
    FkWin w = fk_win(F, cx, cy, R0 + 1.2); double b = fk_win_median(F, w);
    int iron = fk_mat(F, "turntable plate"), gap = fk_mat(F, "turntable pit"), sl = fk_mat(F, "rail slot");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v); double d = hypot(u, v);
        if (d < R0) {
            double h = b + 0.3;
            if (fabs(d - (R0 - 1.1)) < 0.22) h = b - 0.05;
            if (fabs(v) < 0.55 && d > 1.2) h = b - 0.2;
            if (fabs(u) < 0.45 && d > 1.2 && d < R0 - 1.4) h = b - 0.2;
            if (d < 1.1) h = b + 0.55;
            if (d < 0.4) h = b - 0.2;
            e_set(F, q, h, (h < b + 0.1) ? sl : iron);
        } else if (d < R0 + 0.55) e_set(F, q, b - 0.45, gap);
    }
    fk_take(F, cx, cy, R0 + 1.2); return "turntable plate";
}

/* timber flume: a plank-lined water channel across the base */
static const char *sig_mine_flume(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -0.4, 0.4) * F->R, 0.6);
    double *arc, *d = fk_dist_to(F, p, 3.2, &arc); size_t N = (size_t)F->n * F->n; double b = e_gmed(F);
    int tid = fk_mat(F, "flume plank"), wid = fk_mat(F, "flume water");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 2.5)) continue;
        if (d[q] < 1.2) F->h[q] = b - 0.45, F->kind[q] = (uint8_t)wid;
        else if (d[q] < 2.4) {
            double h = b + 0.45;
            if (e_pm(arc[q], 2.3) < 0.3) h -= 0.3;
            if (fabs(d[q] - 1.8) < 0.15) h -= 0.2;
            F->h[q] = h; F->kind[q] = (uint8_t)tid;
        }
        if (d[q] < 2.8) F->free[q] = 0;
    }
    return "timber flume";
}

/* tailings fan: terraced dump of waste rock spreading from an apex */
static const char *sig_mine_tailings_fan(Fk *F) {
    double cx, cy; uint8_t *m; double r = fk_uniform(F, 6, 8);
    if (!fk_patch(F, r, 0.2, &cx, &cy, &m)) return NULL;
    e_free(F, m); double a = e_ang(F), ax = cx - 0.9 * r * cos(a), ay = cy - 0.9 * r * sin(a), b = fk_median(F, m);
    int id = fk_mat(F, "tailings"); FkWin w = fk_win(F, cx, cy, r + 1); double ph = fk_uniform(F, 0, 6.28);
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); if (!m[q]) continue;
        double X = fk_x(F, i), Y = fk_y(F, j), s = hypot(X - ax, Y - ay), th = atan2(Y - ay, X - ax);
        double t = e_pm(s, 1.7) / 1.7, taper = e_clip((1 - hypot(X - cx, Y - cy) / r) * 3.5);
        double h = b + taper * (0.12 + 0.5 * t + 0.1 * sin(9 * th + ph));
        F->h[q] = h; F->kind[q] = (uint8_t)id;
    }
    fk_claim(F, m); return "tailings fan";
}

/* fuse burn: thin scorched line ending in a scorch pit */
static const char *sig_mine_fuse_burn(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    FkPts p = fk_walk(F, cx, cy, 9, 0.4, 0.22, NAN); int id = fk_mat(F, "fuse burn");
    for (int k = 0; k + 1 < p.n; k++) {
        if (e_pm(k, 6) > 3.5) continue;     /* dashes where the fuse skipped */
        if (!fk_inside(F, p.x[k], p.y[k], 0.6) || !fk_inside(F, p.x[k + 1], p.y[k + 1], 0.6)) continue;
        e_groove(F, p.x[k], p.y[k], p.x[k + 1], p.y[k + 1], 0.5, 0.3, "fuse burn");
    }
    (void)id;
    double ex = p.x[p.n - 1], ey = p.y[p.n - 1];
    if (fk_inside(F, ex, ey, 1.6)) fk_pit(F, ex, ey, 1.5, 0.45, "scorch", 0.1);
    fk_take(F, cx, cy, 4); fk_take(F, ex, ey, 2.2); return "burnt fuse line";
}

/* bucket ring: the stain ring of a set-down bucket with drips */
static const char *sig_mine_bucket_ring(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.6, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 4.2); int id = fk_mat(F, "bucket ring");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (fabs(d - 2.4) < 0.25) e_dn(F, q, 0.3, id);
        else if (d < 2.1 && d > 1.9) e_dn(F, q, 0.2, id);
    }
    double a = e_ang(F);
    for (int k = 0; k < 3; k++) { double px = cx + (3.0 + 1.3 * k) * cos(a), py = cy + (3.0 + 1.3 * k) * sin(a); if (fk_inside(F, px, py, 1.2)) fk_pit(F, px, py, 0.8 - 0.1 * k, 0.35, "drip", 0); }
    fk_take(F, cx, cy, 3.6); return "bucket ring and drips";
}

/* log ends: three cut log ends laid flat, with growth rings and a check */
static const char *sig_mine_log_ends(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double a0 = fk_uniform(F, 0, 6.28); int id = fk_mat(F, "log end"), rid = fk_mat(F, "log ring");
    for (int k = 0; k < 3; k++) {
        double a = a0 + k * 2.0944, lx = cx + 2.3 * cos(a), ly = cy + 2.3 * sin(a), r = fk_uniform(F, 1.7, 2.0), ck = fk_uniform(F, 0, 6.28);
        FkWin w = fk_win(F, lx, ly, r + 0.5); double top = fk_win_median(F, w) + 0.35;
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - lx, Y = fk_y(F, j) - ly, d = hypot(X, Y);
            if (d < r) {
                double h = top;
                if (fabs(d - r * 0.7) < 0.17 || fabs(d - r * 0.38) < 0.17) h -= 0.25;
                if (d < 0.35) h -= 0.2;
                double ang = atan2(Y, X) - ck; if (fabs(sin(ang)) * d < 0.2 && cos(ang) > 0 && d > 0.5) h -= 0.3;
                e_set(F, q, h, h < top - 0.1 ? rid : id);
            }
        }
    }
    fk_take(F, cx, cy, 4.8); return "cut log ends";
}

/* mule hoof prints: horseshoe prints walking across the base */
static const char *sig_mine_mule_hoofprints(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), 1.0); double L = fk_pts_length(p), side = e_sg(F); int n = 0, id = fk_mat(F, "hoof print");
    for (double s = 2.5; s < L - 2.5; s += 3.3, side = -side) {
        double x, y, tx, ty; int k; fk_pts_at(p, s, &x, &y, &k); fk_pts_tangent(p, k, &tx, &ty);
        double px = x - ty * side * 1.0, py = y + tx * side * 1.0;
        if (!fk_inside(F, px, py, 1.9)) continue;
        FkWin w = fk_win(F, px, py, 1.9);
        WLOOP(w) {
            double X = fk_x(F, i) - px, Y = fk_y(F, j) - py, d = hypot(X, Y);
            if (d < 0.9 || d > 1.45 || d < 1e-9) continue;
            if ((X * tx + Y * ty) / d < -0.6) continue;
            e_dn(F, fk_ix(F, i, j), 0.3, id);
        }
        fk_take(F, px, py, 1.8); n++;
    }
    return n ? "mule hoof prints" : NULL;
}

/* iron strap with nail heads and a ring end */
static const char *sig_mine_iron_strap(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 5.6); double b = fk_win_median(F, w);
    int id = fk_mat(F, "iron strap"), nid = fk_mat(F, "nail head");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(u) < 3.6 && fabs(v) < 0.95) {
            double h = b + 0.3;
            for (int k = -1; k <= 1; k++) if (hypot(u - 1.9 * k, v) < 0.55) h = b + 0.55;
            e_set(F, q, h, h > b + 0.4 ? nid : id);
        }
        double dr = hypot(u - 4.1, v);
        if (dr < 1.25 && dr > 0.45) e_up(F, q, b + 0.3, id);
    }
    fk_take(F, cx, cy, 5.2); return "iron strap with nails";
}

/* ================================================================== swamp */
/* sunken causeway: a paved causeway eroding into the bog */
static const char *sig_swamp_sunken_causeway(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -0.35, 0.35) * F->R, 1.0);
    double *arc, *d = fk_dist_to(F, p, 3.2, &arc), *nz = fk_noise(F, 4.0, 0.6, 2); size_t N = (size_t)F->n * F->n; double b = e_gmed(F);
    int sid = fk_mat(F, "causeway slab"), wid = fk_mat(F, "bog water"), kid = fk_mat(F, "kerb");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 2.6)) continue;
        double de = d[q] + 0.4 * nz[q];
        if (de > 1.95) continue;
        if (nz[q] < -0.38) { F->h[q] = b - 0.25; F->kind[q] = (uint8_t)wid; continue; }
        double h = b + 0.35; int id = sid;
        if (de > 1.5) { h += 0.15; id = kid; }
        if (e_pm(arc[q], 2.6) < 0.3) h -= 0.3;
        if (d[q] < 0.18) h -= 0.25;
        F->h[q] = h; F->kind[q] = (uint8_t)id;
    }
    for (size_t q = 0; q < N; q++) if (d[q] < 2.3) F->free[q] = 0;
    return "sunken causeway";
}

/* drowned stair: steps leading down into black water */
static const char *sig_swamp_drowned_stair(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 7.8); double b = fk_win_median(F, w);
    int sid = fk_mat(F, "stair step"), wid = fk_mat(F, "bog water"), kid = fk_mat(F, "stair cheek");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(v) > 4.0 || u < -5.2 || u > 5.2) continue;
        if (fabs(v) > 3.1) { e_set(F, q, b + 0.5, kid); continue; }
        double t = (u + 5.2) / 1.9;
        if (t < 4) { int k = (int)t; double h = b + 0.4 - 0.27 * k; if (e_pm(u + 5.2, 1.9) < 0.3) h -= 0.2; e_set(F, q, h, sid); }
        else e_set(F, q, b - 0.7, wid);
    }
    fk_take(F, cx, cy, 7); return "drowned stair";
}

/* serpent eye basin: a lens-shaped pool with a slit-pupil island */
static const char *sig_swamp_serpent_eye_basin(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a), L = 8.0, H = 4.2;
    FkWin w = fk_win(F, cx, cy, 10); double b = fk_win_median(F, w);
    int wid = fk_mat(F, "bog water"), lid = fk_mat(F, "eyelid stone"), pid = fk_mat(F, "pupil stone");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        double in = fabs(u) < L ? H * (1 - (u / L) * (u / L)) : -1, out = fabs(u) < L + 1.2 ? (H + 1.0) * (1 - (u / (L + 1.2)) * (u / (L + 1.2))) : -1;
        if (in > 0 && fabs(v) < in) {
            double h = b - 0.55; int id = wid;
            double pw = 0.65 * (1 - (v / 3.0) * (v / 3.0));
            if (fabs(v) < 3.0 && fabs(u) < pw + 0.3) { h = b + 0.2; id = pid; }
            e_set(F, q, h, id);
        } else if (out > 0 && fabs(v) < out) e_set(F, q, b + 0.3, lid);
    }
    fk_take(F, cx, cy, 8.5); return "serpent eye basin";
}

/* heron prints: three-toed bird prints along a wandering line */
static const char *sig_swamp_heron_prints(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    FkPts p = fk_walk(F, cx, cy, 13, 0.4, 0.15, NAN); double side = e_sg(F); int n = 0;
    for (double s = 1.0; s < fk_pts_length(p) - 0.5; s += 2.7, side = -side) {
        double x, y, tx, ty; int k; fk_pts_at(p, s, &x, &y, &k); fk_pts_tangent(p, k, &tx, &ty);
        double px = x - ty * side * 0.8, py = y + tx * side * 0.8, h = atan2(ty, tx);
        if (!fk_inside(F, px, py, 2.0)) continue;
        for (int t = -1; t <= 1; t++) e_groove(F, px, py, px + 1.7 * cos(h + 0.5 * t), py + 1.7 * sin(h + 0.5 * t), 0.5, 0.3, "heron print");
        e_groove(F, px, py, px - 0.8 * cos(h), py - 0.8 * sin(h), 0.5, 0.3, "heron print");
        fk_take(F, px, py, 1.9); n++;
    }
    return n ? "heron prints" : NULL;
}

/* carved glyph tile: one square tile with a diamond groove, an eye boss and a crack */
static const char *sig_swamp_glyph_tile(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.2, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 4.6); double b = fk_win_median(F, w);
    int tid = fk_mat(F, "glyph tile"), gid = fk_mat(F, "glyph groove");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(u) < 3.0 && fabs(v) < 3.0) {
            double h = b + 0.3; int id = tid, d = hypot(u, v) < 1.0;
            if (fabs(fabs(u) + fabs(v) - 2.4) < 0.22) { h -= 0.3; id = gid; }
            if (d) h += 0.15;
            if (hypot(u, v) < 0.4) { h -= 0.35; id = gid; }
            if (fabs((u - v) * M_SQRT1_2 + 0.5) < 0.2 && u + v > 0.5 && u + v < 4.6) { h -= 0.3; id = gid; }
            e_set(F, q, h, id);
        }
    }
    fk_take(F, cx, cy, 4.4); return "carved glyph tile";
}

/* vine tendrils: flat vines ending in curls */
static const char *sig_swamp_vine_tendrils(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F);
    for (int v = 0; v < 2; v++) {
        double dir = v ? -1.0 : 1.0, h0 = a + (v ? M_PI : 0) + fk_uniform(F, -0.3, 0.3), turn = e_sg(F);
        int ns = 14, nc = 36; FkPts p = fk_pts(F, ns + nc);
        double x = cx, y = cy;
        for (int k = 0; k < ns; k++) { p.x[k] = x; p.y[k] = y; x += 0.25 * cos(h0); y += 0.25 * sin(h0); }
        double hd = h0, step = 0.25;
        for (int k = 0; k < nc; k++) { p.x[ns + k] = x; p.y[ns + k] = y; hd += turn * step / (1.7 - 1.0 * k / nc); x += step * cos(hd); y += step * sin(hd); }
        (void)dir; fk_tube(F, p, v ? 0.95 : 1.15, "vine", 0.55);
    }
    fk_take(F, cx, cy, 5); return "flat vine tendrils";
}

/* shed snakeskin: a flat sinuous lens with a diamond scale pattern */
static const char *sig_swamp_shed_skin(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 6); double b = fk_win_median(F, w); int id = fk_mat(F, "shed skin"), gid = fk_mat(F, "skin scale");
    double ph = fk_uniform(F, 0, 6.28);
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(u) >= 4.6) continue;
        double hw = 1.3 * sqrt(1 - (u / 4.6) * (u / 4.6)), v0 = 1.0 * sin(u * 0.7 + ph);
        if (fabs(v - v0) < hw) {
            double h = b + 0.38; int k = id;
            if (fabs(e_pm(u + (v - v0), 1.5) - 0.75) < 0.17 || fabs(e_pm(u - (v - v0), 1.5) - 0.75) < 0.17) { h -= 0.22; k = gid; }
            e_set(F, q, h, k);
        }
    }
    fk_take(F, cx, cy, 5); return "shed snakeskin";
}

/* fish skeleton: spine, ribs and skull pressed in the mud */
static const char *sig_swamp_fish_skeleton(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 6.5); double b = fk_win_median(F, w); int id = fk_mat(F, "fish bone");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        double top = b + 0.3;
        if (fabs(u + 0.2) < 4.4 && fabs(v) < 0.5) e_up(F, q, top, id);
        for (int k = 0; k < 5; k++) {
            double rc = -2.6 + 1.6 * k, len = 0.6 + 1.9 * (1 - (rc / 4.4) * (rc / 4.4));
            if (fabs(u - rc - 0.25 * fabs(v)) < 0.45 && fabs(v) < len) e_up(F, q, top, id);
        }
        if (hypot(u - 5.0, v) < 1.3 && hypot(u - 5.3, v) > 0.45) e_up(F, q, top + 0.05, id);
        if (u < -4.4 && u > -6.0 && fabs(v) < 0.4 + (-4.4 - u) * 1.0) e_up(F, q, top, id);
    }
    fk_take(F, cx, cy, 6); return "fish skeleton";
}

/* ================================================================== cynder */
/* lava river: a lava channel with levees and floating crust rafts */
static const char *sig_cynder_lava_river(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -0.35, 0.35) * F->R, 1.2);
    double *d = fk_dist_to(F, p, 3.4, NULL), *nz = fk_noise(F, 3.5, 0.6, 2); size_t N = (size_t)F->n * F->n; double b = e_gmed(F);
    int lid = fk_mat(F, "lava"), rid = fk_mat(F, "crust raft"), vid = fk_mat(F, "levee crust");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 3.2)) continue;
        double de = d[q] + 0.5 * nz[q];
        if (de < 1.7) {
            if (nz[q] > 0.22 && d[q] < 1.5) { F->h[q] = b - 0.12; F->kind[q] = (uint8_t)rid; }
            else { F->h[q] = b - 0.65; F->kind[q] = (uint8_t)lid; }
        } else if (de < 3.0) {
            double t = (de - 1.7) / 1.3; F->h[q] = b + 0.5 * sin(M_PI * t) + 0.05; F->kind[q] = (uint8_t)vid;
        }
        if (d[q] < 3.1) F->free[q] = 0;
    }
    return "lava river with levees";
}

/* alien iris hatch: a big round hatch of spiral leaves */
static const char *sig_cynder_alien_iris_hatch(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 7.4); double b = fk_win_median(F, w), tw = e_sg(F) * 0.18; int id = fk_mat(F, "alien hatch"), gid = fk_mat(F, "hatch seam");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
        if (d >= 6.8) continue;
        double h = b + 0.3; int k = id;
        if (d > 6.0) h = b - 0.15, k = gid;
        else {
            double phi = atan2(Y, X) + tw * d, sec = e_pm(phi, M_PI / 3), arc = fmin(sec, M_PI / 3 - sec) * d;
            if (d > 1.3 && d < 5.6 && arc < 0.25) { h -= 0.3; k = gid; }
            if (fabs(d - 5.75) < 0.2) { h -= 0.3; k = gid; }
            if (d < 1.2) h += 0.25;
            if (d < 0.45) { h -= 0.45; k = gid; }
        }
        e_set(F, q, h, k);
    }
    fk_take(F, cx, cy, 7.2); return "alien iris hatch";
}

/* bathtub terraces: stepped rings around a draining lava hollow */
static const char *sig_cynder_bathtub_terraces(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    static const double rad[4] = { 2.0, 3.4, 4.8, 6.2 }, dep[4] = { -0.95, -0.65, -0.4, -0.18 };
    static const char *nm[4] = { "lava", "hot crust", "cooling shelf", "cooled rim" };
    int id[4]; for (int k = 0; k < 4; k++) id[k] = fk_mat(F, nm[k]);
    FkWin w = fk_win(F, cx, cy, 7); double b = fk_win_median(F, w), p1 = fk_uniform(F, 0, 6.28), p2 = fk_uniform(F, 0, 6.28);
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, th = atan2(Y, X);
        double dd = hypot(X, Y) / (1 + 0.1 * sin(3 * th + p1) + 0.05 * sin(5 * th + p2));
        for (int k = 0; k < 4; k++) if (dd < rad[k]) { e_set(F, q, b + dep[k], id[k]); break; }
    }
    fk_take(F, cx, cy, 7); return "lava bathtub terraces";
}

/* frozen lava tongue: three lobes of a flow front */
static const char *sig_cynder_lava_tongue(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F); FkWin w = fk_win(F, cx, cy, 5.2); double b = fk_win_median(F, w); int id = fk_mat(F, "frozen lava");
    double la[3] = { -0.45, 0.0, 0.45 }, ll[3] = { 3.2, 3.8, 3.0 };
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, top = -1;
        for (int k = 0; k < 3; k++) {
            double ang = a + la[k], ca = cos(ang), sa = sin(ang), u = X * ca + Y * sa - ll[k] * 0.55, v = -X * sa + Y * ca, s = (u / (ll[k] * 0.6)) * (u / (ll[k] * 0.6)) + (v / 1.25) * (v / 1.25);
            if (s < 1) { double t = 0.2 + 0.28 * sqrt(1 - s); if (t > top) top = t; }
        }
        if (top > 0) e_up(F, q, b + top, id);
    }
    fk_take(F, cx, cy, 5); return "frozen lava tongue";
}

/* conduit elbow: an alien pipe turning a corner under a boss */
static const char *sig_cynder_conduit_elbow(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a), sg = e_sg(F), Rr = 1.8; int na = 8, nb = 10, nc = 12; FkPts p = fk_pts(F, na + nb + nc);
    int n = 0;
    for (int k = 0; k < na; k++, n++) { double u = -3.6 + 0.3 * k, v = 0; p.x[n] = cx + u * ca - v * sa; p.y[n] = cy + u * sa + v * ca; }
    for (int k = 0; k < nb; k++, n++) { double t = M_PI / 2 * (k + 1) / nb, u = -1.2 + Rr * sin(t) , v = sg * Rr * (1 - cos(t)); p.x[n] = cx + u * ca - v * sa; p.y[n] = cy + u * sa + v * ca; }
    for (int k = 0; k < nc; k++, n++) { double u = -1.2 + Rr, v = sg * (Rr + 0.3 * (k + 1)); p.x[n] = cx + u * ca - v * sa; p.y[n] = cy + u * sa + v * ca; }
    fk_tube(F, p, 1.5, "alien conduit", 0.45);
    double bx = cx + (-1.2 + Rr * 0.5) * ca - sg * Rr * 0.3 * sa, by = cy + (-1.2 + Rr * 0.5) * sa + sg * Rr * 0.3 * ca;
    FkWin w = fk_win(F, bx, by, 1.6); double top = 0; WLOOP(w) { size_t q = fk_ix(F, i, j); if (F->h[q] > top) top = F->h[q]; }
    int id = fk_mat(F, "conduit boss");
    WLOOP(w) { size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - bx, fk_y(F, j) - by); if (d < 1.4) { e_set(F, q, top + 0.15 - (d < 0.4 ? 0.35 : 0), id); } }
    fk_take(F, cx, cy, 4.8); return "alien conduit elbow";
}

/* tilted crust slab: a crust plate hinged up on one side over a glowing gap */
static const char *sig_cynder_tilted_slab(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 5.6); double b = fk_win_median(F, w); int id = fk_mat(F, "crust slab"), gid = fk_mat(F, "glow seam");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(v) < 2.6 && u > -3.5 && u < 3.5) e_set(F, q, b + 0.2 + 0.17 * (u + 3.5), id);
        else if (fabs(v) < 2.9 && u > -3.9 && u < 3.5 && (u < -3.5 || fabs(v) >= 2.6)) e_set(F, q, b - 0.4, gid);
    }
    fk_take(F, cx, cy, 5.2); return "tilted crust slab";
}

/* ember dimples: a line of scorch dimples dropped by something burning */
static const char *sig_cynder_ember_dimples(Fk *F) {
    double cx, cy; if (!fk_spot(F, 2.5, NULL, &cx, &cy)) return NULL;
    FkPts p = fk_walk(F, cx, cy, 17, 0.4, 0.4, NAN); int n = 0;
    for (int k = 0; k < p.n; k += 4) {
        if (!fk_inside(F, p.x[k], p.y[k], 1.4)) continue;
        fk_pit(F, p.x[k], p.y[k], 0.75 - 0.01 * k, 0.35, "ember scorch", 0.1); fk_take(F, p.x[k], p.y[k], 1.1); n++;
    }
    return n ? "ember dimples" : NULL;
}

/* sulfur bloom: yellow crust round a small vent, with crystals */
static const char *sig_cynder_sulfur_bloom(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4, NULL, &cx, &cy)) return NULL;
    uint8_t *m = fk_blob(F, cx, cy, 3.3, 0.3, 5); e_free(F, m); FkWin w = fk_win(F, cx, cy, 4); int id = fk_mat(F, "sulfur crust");
    size_t N = (size_t)F->n * F->n; double *nz = fk_noise(F, 1.5, 0.12, 1);
    WLOOP(w) { size_t q = fk_ix(F, i, j); if (m[q]) e_up(F, q, F->h[q] + 0.22 + nz[q] * 0.5, id); }
    (void)N;
    uint8_t *ring = fk_mask(F);
    WLOOP(w) { size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy); if (m[q] && d > 1.4 && d < 3.0) ring[q] = 1; }
    fk_scatter(F, ring, fk_int(F, 8, 13), 0.9, 1.2, 0.2, 0.35, "dot", "sulfur crystal");
    fk_pit(F, cx, cy, 0.8, 0.5, "sulfur vent", 0.1); fk_claim(F, m); return "sulfur bloom";
}

/* ================================================================== targa */
/* frozen canal: an alien lined canal with cracked ice and cross ribs */
static const char *sig_targa_frozen_canal(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -0.35, 0.35) * F->R, 0.3);
    double *arc, *d = fk_dist_to(F, p, 3.4, &arc); size_t N = (size_t)F->n * F->n; double b = e_gmed(F);
    int iid = fk_mat(F, "canal ice"), cid = fk_mat(F, "canal coping"), rid = fk_mat(F, "canal rib");
    uint8_t *ch = fk_mask(F);
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 3.1)) continue;
        if (d[q] < 2.0) {
            F->h[q] = b - 0.55; F->kind[q] = (uint8_t)iid; ch[q] = 1;
            if (fabs(e_pm(arc[q], 6.5) - 3.25) < 0.45) { F->h[q] = b - 0.1; F->kind[q] = (uint8_t)rid; ch[q] = 0; }
        } else if (d[q] < 2.5) { F->h[q] = b + 0.15; F->kind[q] = (uint8_t)cid; }
        else if (d[q] < 3.0) { F->h[q] = b + 0.4; F->kind[q] = (uint8_t)cid; if (fabs(d[q] - 2.5) < 0.0) F->h[q] -= 0.2; }
        if (d[q] < 3.2) F->free[q] = 0;
    }
    for (int k = 0; k < 3; k++) {
        double x, y; int kk; fk_pts_at(p, fk_pts_length(p) * fk_uniform(F, 0.15, 0.85), &x, &y, &kk);
        fk_cut_line(F, fk_walk(F, x, y, 4.5, 0.4, 0.3, NAN), 0.4, 0.3, "ice crack", 'v', ch);
    }
    return "frozen alien canal";
}

/* hex medallion: concentric hexagonal bands with spokes */
static const char *sig_targa_hex_medallion(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F); FkWin w = fk_win(F, cx, cy, 7.4); double b = fk_win_median(F, w); int id = fk_mat(F, "alien inlay"), gid = fk_mat(F, "inlay groove");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, hd = 0;
        for (int k = 0; k < 3; k++) { double an = a + M_PI / 6 + k * M_PI / 3, t = fabs(X * cos(an) + Y * sin(an)); if (t > hd) hd = t; }
        if (hd >= 6.2) continue;
        double h = b + 0.3; int k = id, d = (int)hypot(X, Y);
        (void)d;
        if (e_pm(hd, 1.5) < 0.32) { h -= 0.3; k = gid; }
        if (hd < 1.0) h += 0.2;
        else {
            double sec = e_pm(atan2(Y, X) - a, M_PI / 3), arc = fmin(sec, M_PI / 3 - sec) * hypot(X, Y);
            if (arc < 0.22) { h -= 0.3; k = gid; }
        }
        e_set(F, q, h, k);
    }
    fk_take(F, cx, cy, 7.2); return "alien hex medallion";
}

/* street sinkhole: the plaza collapsing into a hole with tilted slabs */
static const char *sig_targa_street_sinkhole(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.8, NULL, &cx, &cy)) return NULL;
    double amp[7], p1 = fk_uniform(F, 0, 6.28); for (int k = 0; k < 7; k++) amp[k] = fk_uniform(F, 0.5, 1.1);
    FkWin w = fk_win(F, cx, cy, 7.4); double b = fk_win_median(F, w); int iid = fk_mat(F, "sinkhole ice"), sid = fk_mat(F, "tilted slab"), gid = fk_mat(F, "slab gap");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), th = atan2(Y, X);
        double rw = 6.0 * (1 + 0.1 * sin(3 * th + p1) + 0.05 * sin(5 * th)), r0 = rw * 0.55;
        if (d < r0) { e_set(F, q, b - 0.85, iid); continue; }
        if (d >= rw) continue;
        double ph = e_pm(th, 2 * M_PI) / (2 * M_PI) * 7; int k = (int)ph % 7; double sec = (ph - floor(ph)) * (2 * M_PI / 7) * d, secw = (1 - (ph - floor(ph))) * (2 * M_PI / 7) * d;
        double t = (d - r0) / (rw - r0);
        if (fmin(sec, secw) < 0.2) { e_set(F, q, b - 0.55 + 0.4 * t, gid); continue; }
        e_set(F, q, b + 0.12 - amp[k] * 0.9 * (1 - t), sid);
    }
    fk_take(F, cx, cy, 7); return "plaza sinkhole";
}

/* rime spokes: frost rays radiating from a vent hole */
static const char *sig_targa_rime_spokes(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.3, NULL, &cx, &cy)) return NULL;
    int n = fk_int(F, 8, 12); double a0 = fk_uniform(F, 0, 6.28); FkWin w = fk_win(F, cx, cy, 4.6); double b = fk_win_median(F, w); int id = fk_mat(F, "rime spoke"), vid = fk_mat(F, "vent");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
        if (d < 0.9) { e_set(F, q, b - 0.4, vid); continue; }
        if (d > 4.2) continue;
        double sec = e_pm(atan2(Y, X) - a0, 2 * M_PI / n), arc = fmin(sec, 2 * M_PI / n - sec) * d;
        if (arc < 0.55 - 0.1 * d / 4.0 && d > 1.2) e_up(F, q, b + 0.3, id);
        else if (d < 1.2) e_up(F, q, b + 0.25, id);
    }
    fk_take(F, cx, cy, 4.5); return "rime spokes";
}

/* sled runners: two runner grooves with a scuffed stop */
static const char *sig_targa_sled_runners(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3, NULL, &cx, &cy)) return NULL;
    FkPts p = fk_walk(F, cx, cy, 17, 0.45, 0.12, NAN);
    fk_cut_line(F, fk_offset(F, p, 0.9), 0.5, 0.3, "sled runner", 'v', NULL);
    fk_cut_line(F, fk_offset(F, p, -0.9), 0.5, 0.3, "sled runner", 'v', NULL);
    double ex = p.x[p.n - 1], ey = p.y[p.n - 1];
    if (fk_inside(F, ex, ey, 1.8)) fk_pit(F, ex, ey, 1.4, 0.3, "scuff", 0);
    for (int k = 0; k < p.n; k += 3) fk_take(F, p.x[k], p.y[k], 1.8);
    return "sled runner tracks";
}

/* freeze rings: ripple rings frozen round a dropped bead of water */
static const char *sig_targa_freeze_rings(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 5); double b = fk_win_median(F, w); int id = fk_mat(F, "freeze ring"), cid = fk_mat(F, "frozen bead");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d < 0.8) e_up(F, q, b + 0.35 * sqrt(1 - d * d / 0.64) + 0.1, cid);
        else if (d < 4.4 && fabs(e_pm(d - 1.0, 1.1) - 0.55) < 0.22 && d > 1.2) e_dn(F, q, 0.3, id);
    }
    fk_take(F, cx, cy, 4.6); return "frozen drop rings";
}

/* expansion joint: two alien plates meeting in a toothed seam */
static const char *sig_targa_expansion_joint(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 6); double b = fk_win_median(F, w); int id = fk_mat(F, "alien plate"), gid = fk_mat(F, "joint gap");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(u) < 4.5 && fabs(v) < 2.6) {
            double zz = 0.8 * (2 * fabs(e_pm(u, 2.4) / 1.2 - 1) - 1);
            if (fabs(v - zz) < 0.25) e_set(F, q, b - 0.2, gid); else e_set(F, q, b + 0.3, id);
        }
    }
    fk_take(F, cx, cy, 5.2); return "alien expansion joint";
}

/* ice cushions: pillowed lumps of ice */
static const char *sig_targa_ice_cushions(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.2, NULL, &cx, &cy)) return NULL;
    double px[6], py[6], pr[6]; int n = 0, id = fk_mat(F, "ice cushion");
    for (int t = 0; t < 60 && n < 6; t++) {
        double r = fk_uniform(F, 1.0, 1.5), ang = fk_uniform(F, 0, 6.28), dd = 3.0 * sqrt(fk_random(&F->rng)), x = cx + dd * cos(ang), y = cy + dd * sin(ang); int ok = fk_inside(F, x, y, r + 0.3);
        for (int k = 0; k < n && ok; k++) if (hypot(x - px[k], y - py[k]) < r + pr[k] + 0.45) ok = 0;
        if (ok) { px[n] = x; py[n] = y; pr[n] = r; n++; }
    }
    for (int k = 0; k < n; k++) {
        FkWin w = fk_win(F, px[k], py[k], pr[k] + 0.3); double b = fk_win_median(F, w), ax = fk_uniform(F, 1.0, 1.25);
        WLOOP(w) { double X = (fk_x(F, i) - px[k]) / (pr[k] * ax), Y = (fk_y(F, j) - py[k]) / (pr[k] / ax), s = X * X + Y * Y; if (s < 1) e_up(F, fk_ix(F, i, j), b + 0.2 + 0.3 * sqrt(1 - s), id); }
    }
    fk_take(F, cx, cy, 4.2); return n ? "ice cushions" : NULL;
}

/* ================================================================== trederra */
/* zigzag trench: a traversed trench with spoil parapets */
static const char *sig_trederra_zigzag_trench(Fk *F) {
    double a = e_ang(F), ca = cos(a), sa = sin(a), off = fk_uniform(F, -0.3, 0.3) * F->R, sg = e_sg(F);
    int nseg = (int)(2 * F->R / 4.2) + 3, per = 8; FkPts p = fk_pts(F, nseg * per + 1);
    for (int s = 0; s <= nseg * per; s++) {
        double along = -F->R - 2.0 + 4.2 * s / per, k = floor((double)s / per), t = (double)s / per - k;
        double v0 = ((int)k % 2 ? 2.2 : -2.2) * sg, v1 = ((int)k % 2 ? -2.2 : 2.2) * sg, lat = off + v0 + (v1 - v0) * t;
        p.x[s] = along * ca - lat * sa; p.y[s] = along * sa + lat * ca;
    }
    double *arc, *d = fk_dist_to(F, p, 2.8, &arc); size_t N = (size_t)F->n * F->n; double b = e_gmed(F);
    int fid = fk_mat(F, "trench floor"), pid = fk_mat(F, "parapet spoil");
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 2.6)) continue;
        if (d[q] < 1.3) { F->h[q] = b - 0.8 + (e_pm(arc[q], 2.0) < 0.35 ? 0.15 : 0); F->kind[q] = (uint8_t)fid; }
        else if (d[q] < 2.5) { F->h[q] = b + 0.38 * sin(M_PI * (d[q] - 1.3) / 1.2) + 0.03; F->kind[q] = (uint8_t)pid; }
        if (d[q] < 2.7) F->free[q] = 0;
    }
    return "zigzag trench";
}

/* wire coils: two strings of loose barbed-wire coils on the ground */
static const char *sig_trederra_wire_coils(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 8.2); double b = fk_win_median(F, w); int id = fk_mat(F, "barbed wire coil");
    double ox[10], oy[10], rr[10]; int n = 0;
    for (int row = 0; row < 2; row++) for (int k = 0; k < 5; k++) {
        double u = (k - 2) * 1.9 + (row ? 0.9 : -0.9), v = (row ? 2.1 : -2.1) + 0.25 * (k - 2) * (row ? -1 : 1);
        ox[n] = u * ca - v * sa; oy[n] = u * sa + v * ca; rr[n] = fk_uniform(F, 1.9, 2.2); n++;
    }
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        for (int k = 0; k < n; k++) { double d = hypot(X - ox[k], Y - oy[k]); if (fabs(d - rr[k]) < 0.48) e_up(F, q, b + 0.3 + 0.05 * k * 0.2, id); }
    }
    fk_take(F, cx, cy, 7.5); return "barbed wire coils";
}

/* walker footprints: huge three-toed prints of an alien war machine */
static const char *sig_trederra_walker_prints(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -2, 2), 0.5); double L = fk_pts_length(p), side = e_sg(F); int n = 0;
    int pid = fk_mat(F, "walker print"), rid = fk_mat(F, "mud lip");
    for (double s = 2.5; s < L - 2.5; s += 5.4, side = -side) {
        double x, y, tx, ty; int k; fk_pts_at(p, s, &x, &y, &k); fk_pts_tangent(p, k, &tx, &ty);
        double px = x - ty * side * 2.0, py = y + tx * side * 2.0;
        if (!fk_inside(F, px, py, 1.8)) continue;
        double h0 = atan2(ty, tx); FkWin w = fk_win(F, px + 1.4 * tx, py + 1.4 * ty, 4.6);
        WLOOP(w) {
            size_t q = fk_ix(F, i, j); double X = fk_x(F, i), Y = fk_y(F, j), dh = hypot(X - px, Y - py), dm = 99;
            for (int t = -1; t <= 1; t++) {
                double th = h0 + 0.6 * t, sx = px + 1.0 * cos(th), sy = py + 1.0 * sin(th), ex = px + 3.4 * cos(th), ey = py + 3.4 * sin(th), tt, dd = e_segd(X, Y, sx, sy, ex, ey, &tt);
                dd = dd / (1.0 - 0.45 * tt); if (dd < dm) dm = dd;
            }
            if (dh < 1.5) e_dn(F, q, 0.7 * (1 - 0.5 * dh / 1.5), pid);
            else if (dm < 0.7) e_dn(F, q, 0.55, pid);
            else if (dm < 1.35 || (dh >= 1.5 && dh < 2.0)) e_up(F, q, F->h[q] + 0.15, rid);
        }
        fk_take(F, px + 1.4 * tx, py + 1.4 * ty, 3.4); n++;
    }
    return n ? "alien walker footprints" : NULL;
}

/* painted arrow: a stencilled direction arrow on a board */
static const char *sig_trederra_arrow_stencil(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 5.2); double b = fk_win_median(F, w); int id = fk_mat(F, "stencil arrow"), bid = fk_mat(F, "sign board");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (fabs(u) < 4.2 && fabs(v) < 3.0) {
            double h = b + 0.15; int k = bid;
            if ((u > -3.4 && u < 0.5 && fabs(v) < 0.9) || (u >= 0.5 && u < 3.5 && fabs(v) < 2.2 * (1 - (u - 0.5) / 3.0))) { h = b + 0.4; k = id; }
            e_set(F, q, h, k);
        }
    }
    fk_take(F, cx, cy, 4.8); return "stencilled arrow board";
}

/* gun spade gouge: the deep dig of a gun trail spade with a spoil mound */
static const char *sig_trederra_spade_gouge(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a), L = 7.0, x0 = cx - 3.5 * ca, y0 = cy - 3.5 * sa, x1 = cx + 3.5 * ca, y1 = cy + 3.5 * sa;
    FkWin w = fk_win(F, cx, cy, 6); int gid = fk_mat(F, "spade gouge"), mid = fk_mat(F, "spoil mound");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v); double t = (u + L / 2) / L;
        if (t >= 0 && t <= 1) { double hw = 0.55 + 0.6 * t; if (fabs(v) < hw) { e_dn(F, q, 0.25 + 0.6 * t * t, gid); continue; } }
        double d = hypot(u - L / 2 - 0.4, v);
        if (d > 1.0 && d < 2.5 && u > L / 2 - 0.3) e_up(F, q, F->h[q] + 0.35 * sin(M_PI * (d - 1.0) / 1.5), mid);
    }
    (void)x0; (void)y0; (void)x1; (void)y1;
    fk_take(F, cx, cy, 5.2); return "gun spade gouge";
}

/* exposed rebar: broken concrete with a grid of rebar in the hole */
static const char *sig_trederra_exposed_rebar(Fk *F) {
    double cx, cy; uint8_t *m; if (!fk_patch(F, fk_uniform(F, 3.8, 4.6), 0.2, &cx, &cy, &m)) return NULL;
    e_free(F, m); double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 6); double b = fk_median(F, m);
    int cid = fk_mat(F, "broken concrete"), rid = fk_mat(F, "rebar"), lid = fk_mat(F, "concrete lip");
    double *e = fk_edt(F, m, NULL);
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        if (m[q]) {
            if (e[q] < 0.9) { e_set(F, q, b + 0.25, lid); continue; }
            double h = b - 0.5; int k = cid;
            if (fabs(e_pm(u + 1.1, 2.3) - 1.15) < 0.45 || fabs(e_pm(v + 1.1, 2.3) - 1.15) < 0.45) { h = b + 0.05; k = rid; }
            e_set(F, q, h, k);
        }
    }
    fk_claim(F, m); return "exposed rebar hole";
}

/* isotope spill: a glowing puddle with droplets */
static const char *sig_trederra_isotope_spill(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    uint8_t *m = fk_blob(F, cx, cy, fk_uniform(F, 2.3, 2.9), 0.35, 5); e_free(F, m);
    fk_pool(F, m, 0.35, "isotope spill", 0, 0);
    double a0 = fk_uniform(F, 0, 6.28); int n = fk_int(F, 4, 7);
    for (int k = 0; k < n; k++) {
        double an = a0 + k * 6.28 / n + fk_uniform(F, -0.3, 0.3), dd = fk_uniform(F, 3.5, 4.4), x = cx + dd * cos(an), y = cy + dd * sin(an);
        if (fk_inside(F, x, y, 1.0)) fk_pit(F, x, y, fk_uniform(F, 0.6, 0.85), 0.3, "isotope drop", 0);
    }
    fk_take(F, cx, cy, 4.8); return "isotope spill";
}

/* sandbag pillows: courses of collapsed, flattened sandbags */
static const char *sig_trederra_sandbag_pillows(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.2, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 6.2); double b = fk_win_median(F, w); int id = fk_mat(F, "sandbag");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double u, v; e_uv(F, i, j, cx, cy, ca, sa, &u, &v);
        int jr = (int)floor(v / 1.9 + 0.5); if (jr < -1 || jr > 1) continue;
        double dv = v - jr * 1.9, uu = u - ((jr & 1) ? 1.6 : 0.0); int iu = (int)floor(uu / 3.2 + 0.5);
        if (iu < -1 || iu > 1) continue;
        double du = uu - iu * 3.2, s = pow(fabs(du) / 1.4, 2.5) + pow(fabs(dv) / 0.8, 2.5);
        if (s < 1) e_up(F, q, b + 0.18 + 0.32 * sqrt(1 - s), id);
    }
    fk_take(F, cx, cy, 5.6); return "collapsed sandbags";
}

/* ================================================================== fortress */
/* kitchen flags with a gutter and drain basin */
static const char *sig_fortress_kitchen_drain(Fk *F) {
    double cx, cy; uint8_t *m; double r = fk_uniform(F, 6.2, 7.2);
    if (!fk_patch(F, r, 0.2, &cx, &cy, &m)) return NULL;
    e_free(F, m); if (fk_count(F, m) < 60) return NULL;
    double b = fk_median(F, m) + 0.2, a = e_ang(F);
    fk_voronoi(F, m, 14, "kitchen flagstone", b, 0.4, 0.45, 0.35, 0.15, 0.03);
    int n = 24; FkPts p = fk_pts(F, n);
    for (int k = 0; k < n; k++) { double t = -r + 2 * r * k / (n - 1), w = 0.7 * sin(t * 0.8); p.x[k] = cx + t * cos(a) - w * sin(a); p.y[k] = cy + t * sin(a) + w * cos(a); }
    fk_cut_line(F, p, 1.2, 0.6, "kitchen gutter", 'u', m);
    fk_pit(F, p.x[n - 3], p.y[n - 3], 1.3, 0.7, "kitchen drain", 0);
    fk_break_edges(F, m, 0); fk_claim(F, m); return "kitchen flagstones with gutter";
}

/* dojo sparring ring: an inlaid ring with footwork marks */
static const char *sig_fortress_dojo_ring(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.4, NULL, &cx, &cy)) return NULL;
    double a0 = e_ang(F); FkWin w = fk_win(F, cx, cy, 7.8); double b = fk_win_median(F, w); int rid = fk_mat(F, "inlaid ring"), fid = fk_mat(F, "footwork mark"), gid = fk_mat(F, "ring groove");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
        if (d > 5.7 && d < 6.9) {
            double h = b + 0.25; int k = rid;
            if (fabs(d - 5.7) < 0.28 || fabs(d - 6.9) < 0.0) { h = b - 0.3; k = gid; }
            e_set(F, q, h, k);
        } else if (d > 5.4 && d <= 5.7) e_set(F, q, b - 0.3, gid);
        else if (d < 5.4) {
            double u = X * cos(a0) + Y * sin(a0), v = -X * sin(a0) + Y * cos(a0);
            if ((fabs(u) < 0.25 && fabs(v) > 1.4 && fabs(v) < 4.6) || (fabs(v) < 0.25 && fabs(u) > 1.4 && fabs(u) < 4.6)) e_set(F, q, b - 0.28, gid);
            for (int k = 0; k < 8; k++) {
                double an = a0 + M_PI / 4 * k + M_PI / 8, ex = 3.1 * cos(an), ey = 3.1 * sin(an), tu = X - ex, tv = Y - ey;
                double ca = cos(an + M_PI / 2), sa = sin(an + M_PI / 2), pu = tu * ca + tv * sa, pv = -tu * sa + tv * ca;
                if ((pu / 1.1) * (pu / 1.1) + (pv / 0.6) * (pv / 0.6) < 1) e_up(F, q, b + 0.25, fid);
            }
        }
    }
    fk_take(F, cx, cy, 7.4); return "dojo sparring ring";
}

/* zen pond with a zigzag iris bridge */
static const char *sig_fortress_yatsuhashi_pond(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.2, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a);
    FkWin w = fk_win(F, cx, cy, 8.6); double b = fk_win_median(F, w);
    uint8_t *m = fk_blob(F, cx, cy, 6.3, 0.12, 4); e_free(F, m); fk_pool(F, m, 0.6, "koi pond", 0, 0);
    static const double bu[8] = { -6.8, -3.6, -3.6, -0.4, -0.4, 2.8, 2.8, 6.8 }, bv[8] = { 0, 0, 1.6, 1.6, -1.6, -1.6, 0, 0 };
    int id = fk_mat(F, "plank bridge"), gid = fk_mat(F, "plank gap");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, dm = 99, at = 0;
        for (int k = 0; k < 7; k++) { double t, d = e_segd(X, Y, bu[k] * ca - bv[k] * sa, bu[k] * sa + bv[k] * ca, bu[k + 1] * ca - bv[k + 1] * sa, bu[k + 1] * sa + bv[k + 1] * ca, &t); if (d < dm) { dm = d; at = k + t; } }
        if (dm < 0.65) e_set(F, q, e_pm(at * 3.0, 1.0) < 0.1 ? b + 0.1 : b + 0.35, e_pm(at * 3.0, 1.0) < 0.1 ? gid : id);
    }
    fk_take(F, cx, cy, 8.2); return "pond with zigzag bridge";
}

/* sword cuts: three slashes across the boards */
static const char *sig_fortress_sword_cuts(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.2, NULL, &cx, &cy)) return NULL;
    double a = e_ang(F), ca = cos(a), sa = sin(a); static const double len[3] = { 6.0, 7.0, 5.2 };
    for (int k = 0; k < 3; k++) {
        double off = (k - 1) * 1.5, l = len[k] / 2, sh = fk_uniform(F, -0.4, 0.4);
        double x0 = cx + (-l + sh) * ca - off * sa, y0 = cy + (-l + sh) * sa + off * ca, x1 = cx + (l + sh) * ca - (off + 0.3) * sa, y1 = cy + (l + sh) * sa + (off + 0.3) * ca;
        e_groove(F, x0, y0, x1, y1, 0.6, 0.5, "sword cut");
    }
    fk_take(F, cx, cy, 4.6); return "sword cut gashes";
}

/* tomoe inlay: a three-comma crest in a ring */
static const char *sig_fortress_tomoe_inlay(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.8, NULL, &cx, &cy)) return NULL;
    double a0 = fk_uniform(F, 0, 6.28); FkWin w = fk_win(F, cx, cy, 4.2); double b = fk_win_median(F, w); int id = fk_mat(F, "tomoe"), gid = fk_mat(F, "crest ring");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
        if (fabs(d - 3.3) < 0.25) { e_dn(F, q, 0.3, gid); continue; }
        if (d > 3.0) continue;
        double th = atan2(Y, X);
        for (int k = 0; k < 3; k++) {
            double ak = a0 + k * 2.0944, hx = 1.5 * cos(ak), hy = 1.5 * sin(ak);
            int in = hypot(X - hx, Y - hy) < 0.95;
            double rel = e_pm(ak - th, 2 * M_PI);       /* angle behind the head */
            if (!in && rel < 1.7 && fabs(d - 1.5) < 0.9 * (1 - rel / 1.7) + 0.0 && d > 0.6) in = fabs(d - 1.5) < 0.35 + 0.55 * (1 - rel / 1.7);
            if (in) e_up(F, q, b + 0.28, id);
        }
    }
    fk_take(F, cx, cy, 3.8); return "tomoe crest inlay";
}

/* millstone: a round mill stone with furrows and an eye */
static const char *sig_fortress_millstone(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.8, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, 3.9); double b = fk_win_median(F, w), tw = e_sg(F) * 0.12; int id = fk_mat(F, "millstone"), gid = fk_mat(F, "mill furrow");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
        if (d >= 3.3) continue;
        double h = b + 0.4; int k = id;
        if (d > 0.9 && d < 3.0) {
            double sec = e_pm(atan2(Y, X) + tw * d, M_PI / 4), arc = fmin(sec, M_PI / 4 - sec) * d;
            if (arc < 0.25) { h -= 0.25; k = gid; }
        }
        if (d < 0.6) { h = b - 0.35; k = gid; }
        e_set(F, q, h, k);
    }
    fk_take(F, cx, cy, 3.8); return "millstone";
}

/* ume inlay: a five-petal plum blossom */
static const char *sig_fortress_ume_inlay(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.6, NULL, &cx, &cy)) return NULL;
    double a0 = fk_uniform(F, 0, 6.28); FkWin w = fk_win(F, cx, cy, 3.6); double b = fk_win_median(F, w); int id = fk_mat(F, "ume petal"), cid = fk_mat(F, "ume heart");
    WLOOP(w) {
        size_t q = fk_ix(F, i, j); double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy;
        for (int k = 0; k < 5; k++) {
            double an = a0 + k * 1.2566, pxx = 1.45 * cos(an), pyy = 1.45 * sin(an), d = hypot(X - pxx, Y - pyy);
            if (d < 1.2) { double h = b + 0.3; if (fabs(d - 0.0) < 0.0) h = b; e_up(F, q, h, id); }
        }
        if (hypot(X, Y) < 0.55) e_set(F, q, b - 0.25, cid);
    }
    fk_take(F, cx, cy, 3.6); return "plum blossom inlay";
}

/* rope coil: a flat coil of rope with a loose tail */
static const char *sig_fortress_rope_coil(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.0, NULL, &cx, &cy)) return NULL;
    int n = 90, nt = 10; FkPts p = fk_pts(F, n + nt); double ph = fk_uniform(F, 0, 6.28), sg = e_sg(F);
    for (int k = 0; k < n; k++) { double t = (double)k / (n - 1), th = ph + sg * t * 2.0 * 2 * M_PI, r = 0.9 + 2.3 * t; p.x[k] = cx + r * cos(th); p.y[k] = cy + r * sin(th); }
    for (int k = 0; k < nt; k++) { double th = ph + sg * 4 * M_PI, r = 3.2 + 0.3 * (k + 1), d = 0.1 * (k + 1); p.x[n + k] = cx + r * cos(th) - sg * d * sin(th) * 3.0; p.y[n + k] = cy + r * sin(th) + sg * d * cos(th) * 3.0; }
    fk_tube(F, p, 1.0, "rope", 0.45);
    fk_take(F, cx, cy, 4.4); return "coiled rope";
}

const FkDetail FK_SIG_E[] = {
    { "mine_turntable_plate", sig_mine_turntable_plate }, { "mine_flume", sig_mine_flume }, { "mine_tailings_fan", sig_mine_tailings_fan },
    { "mine_fuse_burn", sig_mine_fuse_burn }, { "mine_bucket_ring", sig_mine_bucket_ring }, { "mine_log_ends", sig_mine_log_ends },
    { "mine_mule_hoofprints", sig_mine_mule_hoofprints }, { "mine_iron_strap", sig_mine_iron_strap },
    { "swamp_sunken_causeway", sig_swamp_sunken_causeway }, { "swamp_drowned_stair", sig_swamp_drowned_stair }, { "swamp_serpent_eye_basin", sig_swamp_serpent_eye_basin },
    { "swamp_heron_prints", sig_swamp_heron_prints }, { "swamp_glyph_tile", sig_swamp_glyph_tile }, { "swamp_vine_tendrils", sig_swamp_vine_tendrils },
    { "swamp_shed_skin", sig_swamp_shed_skin }, { "swamp_fish_skeleton", sig_swamp_fish_skeleton },
    { "cynder_lava_river", sig_cynder_lava_river }, { "cynder_alien_iris_hatch", sig_cynder_alien_iris_hatch }, { "cynder_bathtub_terraces", sig_cynder_bathtub_terraces },
    { "cynder_lava_tongue", sig_cynder_lava_tongue }, { "cynder_conduit_elbow", sig_cynder_conduit_elbow }, { "cynder_tilted_slab", sig_cynder_tilted_slab },
    { "cynder_ember_dimples", sig_cynder_ember_dimples }, { "cynder_sulfur_bloom", sig_cynder_sulfur_bloom },
    { "targa_frozen_canal", sig_targa_frozen_canal }, { "targa_hex_medallion", sig_targa_hex_medallion }, { "targa_street_sinkhole", sig_targa_street_sinkhole },
    { "targa_rime_spokes", sig_targa_rime_spokes }, { "targa_sled_runners", sig_targa_sled_runners }, { "targa_freeze_rings", sig_targa_freeze_rings },
    { "targa_expansion_joint", sig_targa_expansion_joint }, { "targa_ice_cushions", sig_targa_ice_cushions },
    { "trederra_zigzag_trench", sig_trederra_zigzag_trench }, { "trederra_wire_coils", sig_trederra_wire_coils }, { "trederra_walker_prints", sig_trederra_walker_prints },
    { "trederra_arrow_stencil", sig_trederra_arrow_stencil }, { "trederra_spade_gouge", sig_trederra_spade_gouge }, { "trederra_exposed_rebar", sig_trederra_exposed_rebar },
    { "trederra_isotope_spill", sig_trederra_isotope_spill }, { "trederra_sandbag_pillows", sig_trederra_sandbag_pillows },
    { "fortress_kitchen_drain", sig_fortress_kitchen_drain }, { "fortress_dojo_ring", sig_fortress_dojo_ring }, { "fortress_yatsuhashi_pond", sig_fortress_yatsuhashi_pond },
    { "fortress_sword_cuts", sig_fortress_sword_cuts }, { "fortress_tomoe_inlay", sig_fortress_tomoe_inlay }, { "fortress_millstone", sig_fortress_millstone },
    { "fortress_ume_inlay", sig_fortress_ume_inlay }, { "fortress_rope_coil", sig_fortress_rope_coil },
    { NULL, NULL }
};
