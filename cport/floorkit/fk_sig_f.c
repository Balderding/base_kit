/* fk_sig_f.c: hand-made floor details, file F. Styles: beast, badlands, highland, maahl, corridor, infestation.
   Everything here is cut into, laid flat in or worn into the ground. Helper prefix f_. */
#include "fk.h"
#include <string.h>

#define F_WL(w) for (int j = (w).j0; j < (w).j1; j++) for (int i = (w).i0; i < (w).i1; i++)
/* a window loop with the cell's local frame (X, Y from cx, cy; u, v rotated by a): needs cx, cy, ca, sa in scope */
#define F_BEGIN(w) F_WL(w) { size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue; \
    double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, u = X * ca + Y * sa, v = -X * sa + Y * ca; \
    (void)u; (void)v; (void)X; (void)Y;
#define F_END }

static double f_clip01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double f_smooth(double x) { x = f_clip01(x); return x * x * (3 - 2 * x); }
static double f_hash(int a, int b) {
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + 0x9e3779b9u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return (h & 0xffffffu) / 16777216.0;
}
static double f_ang(Fk *F) { return fk_uniform(F, 0, M_PI); }
static double f_sgn(Fk *F) { return fk_int(F, 0, 2) ? 1.0 : -1.0; }
static double f_pmod(double a, double b) { return fmod(fmod(a, b) + b, b); }
/* move the height toward target by weight f (0..1); the material changes where f > 0.5 */
static void f_blend(Fk *F, size_t q, double target, double f, int id) {
    f = f_clip01(f); if (f <= 0) return;
    F->h[q] = F->h[q] * (1 - f) + target * f;
    if (f > 0.5) F->kind[q] = (uint8_t)id;
}
static void f_raise1(Fk *F, size_t q, double top, int id) { if (top > F->h[q]) { F->h[q] = top; F->kind[q] = (uint8_t)id; } }
static uint8_t *f_and_free(Fk *F, uint8_t *m) { size_t N = (size_t)F->n * F->n; for (size_t q = 0; q < N; q++) m[q] = m[q] && F->free[q]; return m; }
/* an arc of a ring groove (amount > 0, cut) or ridge (amount < 0, raised); span >= 6.28 = full ring */
static void f_arc(Fk *F, double cx, double cy, double r, double a0, double span, double w, double amount, const char *name) {
    FkWin win = fk_win(F, cx, cy, r + w); int id = fk_mat(F, name);
    F_WL(win) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, dd = fabs(hypot(X, Y) - r);
        if (dd >= w / 2) continue;
        if (span < 6.28) { double an = f_pmod(atan2(Y, X) - a0, 2 * M_PI); if (an > span) continue; }
        double c = amount * f_clip01((w / 2 - dd) / (w * 0.3));
        F->h[q] -= c; if (fabs(c) > fabs(amount) * 0.4) F->kind[q] = (uint8_t)id;
    }
}
/* a straight groove */
static void f_seg(Fk *F, double x0, double y0, double x1, double y1, double w, double depth, const char *name) {
    int n = 2 + (int)(hypot(x1 - x0, y1 - y0) / 0.3);
    FkPts p = fk_line(F, x0, y0, x1, y1, n);
    fk_cut_line(F, p, w, depth, name, 'u', NULL);
}
/* cut a line short where it leaves the ground */
static void f_trim(Fk *F, FkPts *p, double margin) { int k = 0; while (k < p->n && fk_inside(F, p->x[k], p->y[k], margin)) k++; p->n = k; }
/* a rounded raised ridge profile: width w, top height */
static double f_ridge(double d, double w, double top) { return top * f_clip01((w * 0.5 - fabs(d)) / 0.3); }

/* ================================================================== beast */
/* acid terraces: curved ridges of deposit holding back stepped pools, like rimstone in a cave */
static const char *sig_beast_rimstone_terraces(Fk *F) {
    double R0 = fk_uniform(F, 6.6, 7.8), cx, cy;
    if (!fk_spot(F, R0, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a), bend = 0.05 * f_sgn(F), P = fk_uniform(F, 3.5, 4.3), off = fk_uniform(F, 0, P);
    FkWin w = fk_win(F, cx, cy, R0 + 1);
    uint8_t *m = f_and_free(F, fk_blob(F, cx, cy, R0, 0.15, 5));
    double *e = fk_edt(F, m, NULL);
    int did = fk_mat(F, "rimstone dam"), pid = fk_mat(F, "acid pool");
    double tmin = floor((R0 + off) / P);
    F_BEGIN(w)
        if (!m[q]) continue;
        double t = (u + bend * v * v + 2 * R0 + off) / P, tier = floor(t), ph = (t - tier) * P, tgt;
        int id = pid;
        if (ph < 1.15) {
            double c = (ph - 0.575) / 0.575; tgt = 0.5 * sqrt(fmax(0, 1 - c * c)) + 0.05; id = did;
            if (fabs(v - (f_hash((int)tier, 7) - 0.5) * R0) < 0.65) { tgt = -0.05; id = pid; }
        } else {
            double k = tier - tmin; if (k < 0) k = 0; if (k > 4) k = 4;
            tgt = -0.28 - 0.07 * k;
        }
        f_blend(F, q, tgt, e[q] / 0.8, id);
    F_END
    fk_claim(F, m);
    return "acid terraces behind rimstone dams";
}

/* a labyrinth of stomach folds: ridges along the zero contour of a noise field */
static const char *sig_beast_stomach_rugae(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6.2, 7.4), 0.2, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    double *e = fk_edt(F, m, NULL), *nz = fk_noise(F, fk_uniform(F, 2.8, 3.6), 1.0, 2);
    int rid = fk_mat(F, "rugae fold"), vid = fk_mat(F, "gastric floor");
    size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) {
        if (!m[q]) continue;
        double r = f_smooth(1 - fabs(nz[q]) / 0.2) * 0.62;
        f_blend(F, q, -0.12 + r, e[q] / 0.8, r > 0.3 ? rid : vid);
    }
    fk_claim(F, m);
    return "stomach rugae folds";
}

/* a curved gum line with a row of teeth set in it */
static const char *sig_beast_gumline_teeth(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), 2.5);
    double *arc, *d = fk_dist_to(F, p, 3.8, &arc), L = fk_pts_length(p), S = 2.9, off = fk_uniform(F, 0, S);
    int gid = fk_mat(F, "gum"), tid = fk_mat(F, "enamel"); size_t N = (size_t)F->n * F->n; (void)arc;
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 3.4)) continue;
        F->h[q] -= 0.2 * f_clip01((3.4 - d[q]) / 0.7);
        if (d[q] < 2.9) F->kind[q] = (uint8_t)gid;
    }
    int k = 0;
    for (double s = off; s < L; s += S, k++) {
        double x, y, nx, ny, tx, ty; int pk;
        fk_pts_at(p, s, &x, &y, &pk); fk_pts_normal(p, pk, &nx, &ny); fk_pts_tangent(p, pk, &tx, &ty);
        if (!fk_inside(F, x, y, 0.5)) continue;
        double A = 1.15 + 0.2 * (k & 1), B = 1.5 + 0.25 * f_hash(k, 3);
        FkWin w = fk_win(F, x, y, 2.2);
        F_WL(w) {
            size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
            double X = fk_x(F, i) - x, Y = fk_y(F, j) - y, a = X * tx + Y * ty, b = X * nx + Y * ny, rr = (a / A) * (a / A) + (b / B) * (b / B);
            if (rr >= 1) continue;
            F->h[q] += 0.35 + 0.35 * sqrt(1 - rr); F->kind[q] = (uint8_t)tid;
        }
    }
    for (double s = 0; s < L; s += 2.4) { double x, y; int pk; fk_pts_at(p, s, &x, &y, &pk); if (fk_inside(F, x, y, 0)) fk_take(F, x, y, 3.2); }
    return "gum line with teeth";
}

/* a ringed parasite worm lying in the flesh */
static const char *sig_beast_parasite_worm(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    FkPts p = fk_walk(F, cx, cy, 13.0, 0.3, 0.22, NAN); f_trim(F, &p, 0.8);
    if (p.n < 20) return NULL;
    double *arc, *d = fk_dist_to(F, p, 1.0, &arc), L = fk_pts_length(p); int id = fk_mat(F, "worm"); size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) {
        if (!(d[q] < 0.8) || !F->allow[q]) continue;
        double r0 = 0.74 * (0.72 + 0.28 * f_clip01((L - arc[q]) / 3.0));
        if (d[q] >= r0) continue;
        double z = 0.5 * sqrt(1 - (d[q] / r0) * (d[q] / r0)), g = fmod(arc[q], 1.15);
        if (g < 0.42) z -= 0.2 * sin(M_PI * g / 0.42);
        F->h[q] += z; F->kind[q] = (uint8_t)id; F->free[q] = 0;
    }
    for (int k = 0; k < p.n; k += 4) fk_take(F, p.x[k], p.y[k], 1.4);
    return "parasite worm";
}

/* gizzard stones swallowed and left in a slick of mucus */
static const char *sig_beast_gizzard_stones(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 3.4, 4.2), 0.25, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 20) return NULL;
    fk_pool(F, m, 0.3, "mucus film", 0, 0);
    fk_pebbles(F, fk_int(F, 7, 12), m, 0.5, 0.85, 0.25, 0.45, "gizzard stone");
    return "gizzard stones in mucus";
}

/* a drop of acid splashing: a crater with rays */
static const char *sig_beast_drip_splash(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    fk_pit(F, cx, cy, 1.0, 0.7, "acid burn", 0.2);
    int n = fk_int(F, 7, 11), built = 0; double a0 = fk_uniform(F, 0, 6.28);
    for (int k = 0; k < n; k++) {
        double a = a0 + 2 * M_PI * k / n + fk_uniform(F, -0.2, 0.2), L = fk_uniform(F, 2.0, 3.8);
        FkPts p = fk_line(F, cx + 1.1 * cos(a), cy + 1.1 * sin(a), cx + (1.1 + L) * cos(a), cy + (1.1 + L) * sin(a), 2 + (int)(L / 0.3));
        fk_cut_line(F, p, 0.4, 0.35, "acid burn", 'v', NULL); built++;
    }
    fk_take(F, cx, cy, 4.6);
    return built ? "acid drip splash" : NULL;
}

/* round sucker scars in two staggered rows, left by a tentacle */
static const char *sig_beast_sucker_rings(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.6, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); int n = fk_int(F, 3, 5), built = 0;
    for (int k = 0; k < n; k++) for (int sd = 0; sd < 2; sd++) {
        double t = (k - (n - 1) / 2.0) * 2.7 + (sd ? 1.35 : 0), o = sd ? 1.5 : -1.5, r = 1.35 - 0.1 * k;
        double x = cx + t * ca - o * sa, y = cy + t * sa + o * ca;
        if (!fk_inside(F, x, y, r + 0.4)) continue;
        f_arc(F, x, y, r, 0, 7, 0.45, 0.4, "sucker scar"); fk_pit(F, x, y, 0.5, 0.35, "sucker scar", 0); built++;
    }
    if (!built) return NULL;
    fk_take(F, cx, cy, 5.6);
    return "tentacle sucker scars";
}

/* rings of short combed dashes: ciliary beating in a swirl */
static const char *sig_beast_cilia_swirl(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.8, NULL, &cx, &cy)) return NULL;
    double ph = fk_uniform(F, 0, 6.28);
    for (int m = 0; m < 4; m++) {
        double r = 1.4 + 1.15 * m; int dn = (int)(2 * M_PI * r / 2.3);
        for (int k = 0; k < dn; k++) f_arc(F, cx, cy, r, ph + m * 0.7 + 2 * M_PI * k / dn, 1.5 / r, 0.45, 0.3, "ciliary comb");
    }
    fk_take(F, cx, cy, 5.8);
    return "ciliary swirl";
}

/* ================================================================== badlands */
static void f_loc(double cx, double cy, double ca, double sa, double lu, double lv, double *x, double *y) {
    *x = cx + lu * ca - lv * sa; *y = cy + lu * sa + lv * ca;
}

/* a narrow-gauge rail bed running across the base, drifted over with sand in places */
static const char *sig_badlands_buried_rail_bed(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), 1.6);
    fk_track(F, p, 5.0, 1.0, 0.45, 1.0, 7.0, 0.3, 2.5, 0);
    int id = fk_mat(F, "drift sand"), nd = fk_int(F, 1, 3);
    for (int k = 0; k < nd; k++) {
        int pk = fk_int(F, p.n / 4, 3 * p.n / 4); double dx = p.x[pk], dy = p.y[pk], rr = fk_uniform(F, 2.8, 3.8);
        FkWin w = fk_win(F, dx, dy, rr + 1.2);
        F_WL(w) {
            size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
            double X = fk_x(F, i) - dx, Y = fk_y(F, j) - dy, d = hypot(X, Y);
            f_blend(F, q, 0.12 + 0.06 * sin(X * 2.4 + Y * 1.3), f_clip01((rr - d) / 1.0), id);
        }
    }
    return "half-buried narrow-gauge rail bed";
}

/* a dried-out stock pond: mud-cracked bowl, hoof-pocked bank */
static const char *sig_badlands_dry_stock_pond(Fk *F) {
    double cx, cy, R0 = fk_uniform(F, 5.4, 6.2); if (!fk_spot(F, R0 + 1.6, NULL, &cx, &cy)) return NULL;
    uint8_t *m = f_and_free(F, fk_blob(F, cx, cy, R0, 0.18, 4)), *mi = fk_mask(F);
    double *e = fk_edt(F, m, NULL); size_t N = (size_t)F->n * F->n; int id = fk_mat(F, "dried mud");
    for (size_t q = 0; q < N; q++) {
        if (!m[q]) continue;
        F->h[q] -= 0.95 * f_smooth(e[q] / 3.2);
        if (e[q] > 0.6) F->kind[q] = (uint8_t)id;
        mi[q] = e[q] > 1.5;
    }
    fk_poly_cracks(F, mi, 2.6, 0.45, 0.35, "mud crack", 0.15);
    int n = fk_int(F, 11, 16);
    for (int k = 0; k < n; k++) {
        double an = fk_uniform(F, 0, 6.28), rr = R0 + fk_uniform(F, 0.3, 1.1), x = cx + rr * cos(an), y = cy + rr * sin(an);
        if (fk_inside(F, x, y, 0.8)) fk_pit(F, x, y, fk_uniform(F, 0.5, 0.65), 0.35, "hoof pock", 0.1);
    }
    fk_take(F, cx, cy, R0 + 1.6);
    return "dried-out stock pond";
}

/* a plank boardwalk across the base: boards missing, boards snapped, stringers showing */
static const char *sig_badlands_boardwalk(Fk *F) {
    double a = f_ang(F), ca = cos(a), sa = sin(a), cx = 0, cy = 0, voff = fk_uniform(F, -3, 3), off = fk_uniform(F, 0, 2.05);
    int bid = fk_mat(F, "weathered plank"), did = fk_mat(F, "trodden dirt"), sid = fk_mat(F, "stringer"), salt = fk_int(F, 0, 1000);
    FkWin w = { 0, F->n, 0, F->n };
    F_BEGIN(w)
        double vv = v - voff; if (fabs(vv) > 2.7) continue;
        double s = u + off, ph; int k = (int)floor(s / 2.05); ph = s - k * 2.05;
        double hb = f_hash(k, salt), hm = f_hash(k, salt + 5), edge = f_clip01((2.7 - fabs(vv)) / 0.25);
        int missing = hb < 0.16, broken = !missing && hb < 0.3; double brk = (hm - 0.5) * 3.0;
        if (ph < 1.6 && !missing && !(broken && vv > brk)) {
            double ch = fmin(f_clip01(ph / 0.25), f_clip01((1.6 - ph) / 0.25));
            f_blend(F, q, 0.05 + (0.33 + 0.1 * (hm - 0.5)) * ch, edge, bid);
        } else if (ph < 1.6 && (fabs(vv - 1.7) < 0.5 || fabs(vv + 1.7) < 0.5)) {
            f_blend(F, q, -0.1, edge, sid);
        } else {
            f_blend(F, q, ph < 1.6 ? -0.5 : -0.3, edge, did);
        }
        F->free[q] = 0;
    F_END
    return "plank boardwalk with missing boards";
}

/* sidewinder rattlesnake track: short slanting J-dashes in a row */
static const char *sig_badlands_sidewinder_track(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.0, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), da = a + 0.95; int built = 0;
    for (int k = 0; k < 8; k++) {
        double u0 = (k - 3.5) * 1.9, x = cx + u0 * cos(a), y = cy + u0 * sin(a), hx = 1.4 * cos(da), hy = 1.4 * sin(da);
        if (!fk_inside(F, x + hx, y + hy, 0.3) || !fk_inside(F, x - hx, y - hy, 0.3)) continue;
        f_seg(F, x - hx, y - hy, x + hx, y + hy, 0.6, 0.3, "sidewinder track"); built++;
    }
    if (built < 3) return NULL;
    fk_take(F, cx, cy, 7.0);
    return "sidewinder track";
}

/* a lost horseshoe lying in the dust */
static const char *sig_badlands_horseshoe(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.9, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, 6.28), r = 2.5; FkPts p = fk_pts(F, 24);
    for (int k = 0; k < 24; k++) { double t = a + 0.9 + (2 * M_PI - 1.8) * k / 23; p.x[k] = cx + r * cos(t); p.y[k] = cy + r * sin(t); }
    fk_tube(F, p, 1.3, "iron shoe", 0.45);
    for (int k = 0; k < 6; k++) { double t = a + 1.5 + (2 * M_PI - 3.0) * k / 5; fk_pit(F, cx + r * cos(t), cy + r * sin(t), 0.22, 0.1, "nail hole", 0); }
    fk_take(F, cx, cy, 3.9);
    return "lost horseshoe";
}

/* a row of prospector's test pits with their spoil heaps */
static const char *sig_badlands_prospect_pits(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.6, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, 6.28); int built = 0;
    for (int k = 0; k < 4; k++) {
        double t = (k - 1.5) * 3.1, x = cx + t * cos(a) + fk_uniform(F, -0.3, 0.3), y = cy + t * sin(a) + fk_uniform(F, -0.3, 0.3);
        if (!fk_inside(F, x, y, 2.0)) continue;
        fk_pit(F, x, y, fk_uniform(F, 1.0, 1.35), fk_uniform(F, 0.55, 0.8), "test pit", 0.35); built++;
    }
    if (built < 2) return NULL;
    fk_take(F, cx, cy, 6.6);
    return "prospect test pits";
}

/* a flat slab of caprock with a cattle brand burned into it */
static const char *sig_badlands_brand_slab(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.4, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 4.4); double b = fk_win_median(F, w); int id = fk_mat(F, "branded slab");
    F_BEGIN(w)
        double sd = fmax(fabs(u) - 3.0, fabs(v) - 2.2);
        if (sd < 0) f_blend(F, q, b + 0.3, -sd / 0.4, id);
    F_END
    double x0, y0, x1, y1, x2, y2; int var = fk_int(F, 0, 3);
    if (var == 0) {
        f_loc(cx, cy, ca, sa, 0, 0.5, &x0, &y0); f_arc(F, x0, y0, 1.15, 0, 7, 0.5, 0.4, "brand");
        f_loc(cx, cy, ca, sa, -1.6, -1.0, &x1, &y1); f_loc(cx, cy, ca, sa, 1.6, -1.0, &x2, &y2); f_seg(F, x1, y1, x2, y2, 0.5, 0.4, "brand");
    } else if (var == 1) {
        double pu[5] = { 0, 1.3, 0, -1.3, 0 }, pv[5] = { 1.4, 0, -1.4, 0, 1.4 };
        for (int k = 0; k < 4; k++) { f_loc(cx, cy, ca, sa, pu[k], pv[k], &x1, &y1); f_loc(cx, cy, ca, sa, pu[k + 1], pv[k + 1], &x2, &y2); f_seg(F, x1, y1, x2, y2, 0.5, 0.4, "brand"); }
        f_loc(cx, cy, ca, sa, 0, 0.9, &x1, &y1); f_loc(cx, cy, ca, sa, 0, -0.9, &x2, &y2); f_seg(F, x1, y1, x2, y2, 0.5, 0.4, "brand");
    } else {
        f_loc(cx, cy, ca, sa, -1.7, 0.1, &x0, &y0); f_loc(cx, cy, ca, sa, 0, 1.4, &x1, &y1); f_loc(cx, cy, ca, sa, 1.7, 0.1, &x2, &y2);
        f_seg(F, x0, y0, x1, y1, 0.5, 0.4, "brand"); f_seg(F, x1, y1, x2, y2, 0.5, 0.4, "brand");
        f_loc(cx, cy, ca, sa, -1.4, -1.0, &x0, &y0); f_loc(cx, cy, ca, sa, 1.4, -1.0, &x2, &y2); f_seg(F, x0, y0, x2, y2, 0.5, 0.4, "brand");
        f_loc(cx, cy, ca, sa, 0, 1.4, &x0, &y0); f_loc(cx, cy, ca, sa, 0, -1.0, &x2, &y2); f_seg(F, x0, y0, x2, y2, 0.5, 0.4, "brand");
    }
    fk_take(F, cx, cy, 4.4);
    return "cattle brand on a caprock slab";
}

/* a harvester-ant nest: cleared disc, crater with its entrance, foraging trails */
static const char *sig_badlands_ant_disc(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.8, NULL, &cx, &cy)) return NULL;
    int cid = fk_mat(F, "cleared ground"), mid = fk_mat(F, "ant mound"); FkWin w = fk_win(F, cx, cy, 3.6);
    F_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy);
        if (d < 3.4) { F->h[q] -= 0.15 * f_clip01((3.4 - d) / 0.6); F->kind[q] = (uint8_t)cid; }
        if (d > 0.5 && d < 1.7) { double t = (d - 0.5) / 1.2; F->h[q] += 0.5 * sin(M_PI * t) * sin(M_PI * t) + 0.1; F->kind[q] = (uint8_t)mid; }
        if (d < 0.5) F->h[q] -= 0.5;
    }
    int n = fk_int(F, 3, 6); double a0 = fk_uniform(F, 0, 6.28);
    for (int k = 0; k < n; k++) {
        double a = a0 + 2 * M_PI * k / n + fk_uniform(F, -0.25, 0.25), L = fk_uniform(F, 2.2, 3.0);
        FkPts p = fk_line(F, cx + 3.1 * cos(a), cy + 3.1 * sin(a), cx + (3.1 + L) * cos(a), cy + (3.1 + L) * sin(a), 2 + (int)(L / 0.3));
        fk_cut_line(F, p, 0.45, 0.25, "ant trail", 'u', NULL);
    }
    fk_take(F, cx, cy, 5.8);
    return "harvester ant nest";
}

/* ================================================================== highland */
/* old lazy beds: curved potato ridges and wet furrows */
static const char *sig_highland_lazy_beds(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 7.0, 8.0), 0.2, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 120) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a), P = fk_uniform(F, 3.2, 4.0), kc = 0.03 * f_sgn(F), *e = fk_edt(F, m, NULL);
    int tid = fk_mat(F, "lazy bed"), fid = fk_mat(F, "wet furrow");
    FkWin w = fk_win(F, cx, cy, 11.5);
    F_BEGIN(w)
        if (!m[q]) continue;
        double t = (v + kc * u * u) / P, ph = t - floor(t), c = 0.5 * (1 + cos(2 * M_PI * ph)), tgt = -0.1 + 0.5 * c;
        if (fabs(ph - 0.5) * P < 0.22) tgt -= 0.2;
        f_blend(F, q, tgt, e[q] / 0.8, c > 0.5 ? tid : fid);
    F_END
    fk_claim(F, m);
    return "old lazy beds";
}

/* the footing of a ruined croft: low wall, doorway, trodden floor, hearth slab */
static const char *sig_highland_croft_footing(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.9, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 7.9);
    int wid = fk_mat(F, "footing stones"), fid = fk_mat(F, "trodden floor"), hid = fk_mat(F, "hearth slab"), tid = fk_mat(F, "threshold slab");
    F_BEGIN(w)
        double sd = fmax(fabs(u) - 6.6, fabs(v) - 3.8);
        if (sd >= 0) continue;
        F->free[q] = 0;
        if (sd > -1.1) {
            if (v < -2.7 && fabs(u) < 0.95) { f_blend(F, q, 0.25, 1, tid); continue; }
            double st = f_hash((int)floor((u + 10) / 1.15), (int)floor((v + 10) / 1.15));
            f_blend(F, q, 0.32 + 0.14 * st, fmin(f_clip01((sd + 1.1) / 0.25), f_clip01(-sd / 0.2)), wid);
        } else {
            f_blend(F, q, -0.2, f_clip01((-sd - 1.1) / 0.4), fid);
            if (fabs(u - 4.9) < 0.85 && fabs(v) < 0.75) f_blend(F, q, 0.28, 1, hid);
        }
    F_END
    return "ruined croft footing";
}

/* a peaty burn meandering across, with gravel bars on the inside bends */
static const char *sig_highland_burn_bars(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), 5.0);
    fk_cut_line(F, p, 3.2, 0.75, "burn water", 'u', NULL);
    double *d = fk_dist_to(F, p, 2.0, NULL), L = fk_pts_length(p), side = f_sgn(F); size_t N = (size_t)F->n * F->n; int built = 0;
    for (int k = 1; k <= 4; k++, side = -side) {
        double x, y, nx, ny; int pk; fk_pts_at(p, L * (0.14 + 0.2 * k), &x, &y, &pk); fk_pts_normal(p, pk, &nx, &ny);
        double bx = x + nx * side * 0.7, by = y + ny * side * 0.7;
        if (!fk_inside(F, bx, by, 0.8)) continue;
        uint8_t *m = fk_mask(F);
        for (size_t q = 0; q < N; q++) {
            if (!F->allow[q] || !(d[q] < 1.4)) continue;
            if (hypot(fk_x(F, (int)(q % F->n)) - bx, fk_y(F, (int)(q / F->n)) - by) < 1.7) m[q] = 1;
        }
        if (fk_count(F, m) > 20) { fk_scatter(F, m, fk_int(F, 7, 11), 1.0, 1.5, 0.25, 0.4, "chip", "burn gravel"); built++; }
    }
    fk_cut_line(F, fk_offset(F, p, f_sgn(F) * 2.15), 0.4, 0.3, "peat undercut", 'v', NULL);
    for (int k = 0; k < p.n; k += 4) if (fk_inside(F, p.x[k], p.y[k], 0)) fk_take(F, p.x[k], p.y[k], 2.6);
    (void)built;
    return "burn with gravel bars";
}

/* prehistoric cup and ring marks on a flat outcrop, with the gutter running out */
static const char *sig_highland_cup_and_ring(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, 6.28); FkWin w = fk_win(F, cx, cy, 4.8); double b = fk_win_median(F, w);
    uint8_t *m = fk_blob(F, cx, cy, 4.0, 0.15, 4); double *e = fk_edt(F, m, NULL); int rid = fk_mat(F, "outcrop");
    F_WL(w) { size_t q = fk_ix(F, i, j); if (m[q]) f_blend(F, q, b + 0.25, e[q] / 0.5, rid); }
    fk_pit(F, cx, cy, 0.8, 0.7, "cup mark", 0);
    f_arc(F, cx, cy, 1.7, a + 0.5, 5.28, 0.45, 0.4, "ring mark");
    f_arc(F, cx, cy, 2.8, a + 0.5, 5.28, 0.45, 0.4, "ring mark");
    FkPts g = fk_line(F, cx, cy, cx + 4.0 * cos(a), cy + 4.0 * sin(a), 14);
    fk_cut_line(F, g, 0.45, 0.4, "ring mark", 'u', NULL);
    fk_take(F, cx, cy, 4.6);
    return "cup-and-ring rock carving";
}

/* two flat slabs laid across a small burn */
static const char *sig_highland_clapper_slabs(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 6.2);
    int sid = fk_mat(F, "clapper slab"), wid = fk_mat(F, "burn water");
    F_BEGIN(w)
        double ch = 0.7 * f_clip01((1.2 - fabs(u)) / 0.5) * f_clip01((5.2 - fabs(v)) / 0.6);
        if (ch > 0) { F->h[q] -= ch; if (ch > 0.35) F->kind[q] = (uint8_t)wid; }
        double e1 = fmin(2.7 - fabs(u), fmin(v + 2.05, -0.45 - v)), e2 = fmin(2.7 - fabs(u), fmin(v - 0.05, 1.65 - v));
        if (e1 > 0) f_blend(F, q, 0.35, e1 / 0.25, sid);
        if (e2 > 0) f_blend(F, q, 0.3, e2 / 0.25, sid);
    F_END
    fk_take(F, cx, cy, 6.0);
    return "clapper slabs over a burn";
}

/* lichen rosettes spreading over a flat rock */
static const char *sig_highland_lichen_rosettes(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 3.6, 4.2), 0.2, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 20) return NULL;
    FkWin w = fk_win(F, cx, cy, 5.4); double b = fk_win_median(F, w), *e = fk_edt(F, m, NULL); int rid = fk_mat(F, "bare rock"), lid = fk_mat(F, "lichen");
    F_WL(w) { size_t q = fk_ix(F, i, j); if (m[q]) f_blend(F, q, b + 0.2, e[q] / 0.5, rid); }
    int n = fk_int(F, 7, 11);
    for (int k = 0; k < n; k++) {
        double an = fk_uniform(F, 0, 6.28), rr = 2.6 * sqrt(fk_uniform(F, 0, 1)), x = cx + rr * cos(an), y = cy + rr * sin(an);
        double rho = fk_uniform(F, 0.6, 1.2), ph = fk_uniform(F, 0, 6.28); FkWin lw = fk_win(F, x, y, rho * 1.3);
        F_WL(lw) {
            size_t q = fk_ix(F, i, j); if (!m[q]) continue;
            double X = fk_x(F, i) - x, Y = fk_y(F, j) - y, rb = rho * (1 + 0.18 * sin(5 * atan2(Y, X) + ph));
            f_blend(F, q, b + 0.42, (rb - hypot(X, Y)) / 0.25, lid);
        }
    }
    fk_claim(F, m);
    return "lichen rosettes on a flat rock";
}

/* an Ordnance Survey benchmark cut into a flat stone */
static const char *sig_highland_benchmark(Fk *F) {
    double cx, cy; if (!fk_spot(F, 3.8, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 3.8); double b = fk_win_median(F, w); int id = fk_mat(F, "survey stone");
    F_BEGIN(w)
        double sd = fmax(fabs(u) - 2.3, fabs(v) - 1.7);
        if (sd < 0) f_blend(F, q, b + 0.3, -sd / 0.35, id);
    F_END
    double x0, y0, x1, y1;
    f_loc(cx, cy, ca, sa, 0, 1.1, &x0, &y0); f_loc(cx, cy, ca, sa, -0.95, -0.1, &x1, &y1); f_seg(F, x0, y0, x1, y1, 0.45, 0.35, "benchmark");
    f_loc(cx, cy, ca, sa, 0.95, -0.1, &x1, &y1); f_seg(F, x0, y0, x1, y1, 0.45, 0.35, "benchmark");
    f_loc(cx, cy, ca, sa, 0, -1.2, &x1, &y1); f_seg(F, x0, y0, x1, y1, 0.45, 0.35, "benchmark");
    f_loc(cx, cy, ca, sa, -1.2, -0.1, &x0, &y0); f_loc(cx, cy, ca, sa, 1.2, -0.1, &x1, &y1); f_seg(F, x0, y0, x1, y1, 0.45, 0.35, "benchmark");
    fk_take(F, cx, cy, 3.8);
    return "survey benchmark stone";
}

/* a wrack line of twigs and heather left by a spate */
static const char *sig_highland_wrack_line(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.0, NULL, &cx, &cy)) return NULL;
    double hd = fk_uniform(F, 0, 6.28);
    FkPts p = fk_walk(F, cx - 5.5 * cos(hd), cy - 5.5 * sin(hd), 11.0, 0.3, 0.1, hd); f_trim(F, &p, 0.8);
    if (p.n < 15) return NULL;
    double *d = fk_dist_to(F, p, 1.0, NULL); uint8_t *m = fk_mask(F); size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) m[q] = F->allow[q] && F->free[q] && d[q] < 0.9;
    if (fk_count(F, m) < 20) return NULL;
    fk_scatter(F, m, fk_int(F, 14, 20), 0.9, 1.6, 0.2, 0.35, "needle", "flood wrack");
    fk_scatter(F, m, 4, 1.0, 1.4, 0.2, 0.3, "leaf", "flood wrack");
    fk_claim(F, m);
    return "flood wrack line";
}

/* ================================================================== maahl */
/* a sunken round court: three terraces going down, spokes, a crystal hub */
static const char *sig_maahl_sunken_court(Fk *F) {
    double R0 = fk_uniform(F, 7.0, 8.0), cx, cy; if (!fk_spot(F, R0 + 0.6, NULL, &cx, &cy)) return NULL;
    double ca = 1, sa = 0; FkWin w = fk_win(F, cx, cy, R0 + 1.2); int tid = fk_mat(F, "temple terrace"), cid = fk_mat(F, "hub crystal");
    F_BEGIN(w)
        double d = hypot(X, Y);
        if (d >= R0) { if (d < R0 + 0.9) F->h[q] += 0.25 * f_clip01((R0 + 0.9 - d) / 0.4); continue; }
        double val = (R0 - d) / 1.9, kf = floor(val), fr = val - kf, dep = kf >= 3 ? 0.9 : 0.3 * (kf + f_smooth(fr / 0.2));
        F->h[q] -= dep; F->kind[q] = (uint8_t)tid;
        if (fmax(fabs(X), fmax(fabs(0.5 * X + 0.866 * Y), fabs(0.5 * X - 0.866 * Y))) < 1.05) { F->h[q] += 0.75; F->kind[q] = (uint8_t)cid; }
    F_END
    double a0 = fk_uniform(F, 0, 6.28);
    for (int k = 0; k < 8; k++) {
        double a = a0 + k * M_PI / 4;
        f_seg(F, cx + 2.2 * cos(a), cy + 2.2 * sin(a), cx + (R0 - 0.3) * cos(a), cy + (R0 - 0.3) * sin(a), 0.35, 0.25, "terrace seam");
    }
    fk_take(F, cx, cy, R0 + 0.6);
    return "sunken terraced court";
}

/* a fallen obelisk lying across the sand, glyph-cut, cracked in two */
static const char *sig_maahl_fallen_obelisk(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.0, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a), Lh = 10.0, u0 = fk_uniform(F, -3, 3); int oid = fk_mat(F, "obelisk"), cid = fk_mat(F, "crack"), salt = fk_int(F, 0, 500);
    FkWin w = fk_win(F, cx, cy, 11.5);
    F_BEGIN(w)
        if (fabs(u) >= Lh) continue;
        double vv = u > u0 ? v - 0.55 : v, hw = 2.5 - 0.5 * f_clip01((u + Lh) / (2 * Lh));
        if (fabs(u - u0 - 0.25 * v) < 0.28 && fabs(vv) < hw + 0.6) { f_blend(F, q, -0.25, 1, cid); F->free[q] = 0; continue; }
        if (u > Lh - 1.7) hw *= f_clip01((Lh - u) / 1.7);
        if (fabs(vv) >= hw) continue;
        double tgt = 0.9, g = f_pmod(u + Lh, 1.6);
        if (g < 0.45 && fabs(vv) < 0.8 + 0.4 * f_hash((int)floor((u + Lh) / 1.6), salt)) tgt -= 0.32;
        f_blend(F, q, tgt, fmin(hw - fabs(vv), Lh - fabs(u)) / 0.35, oid);
        F->free[q] = 0;
    F_END
    return "fallen cracked obelisk";
}

/* a split geode: rough crust ring around a cavity of sloping crystal facets */
static const char *sig_maahl_split_geode(Fk *F) {
    double R0 = fk_uniform(F, 5.6, 6.2), cx, cy; if (!fk_spot(F, R0 + 0.8, NULL, &cx, &cy)) return NULL;
    double phi = fk_uniform(F, 0, 6.28), psi = fk_uniform(F, 0, 6.28); int nf = 12 + fk_int(F, 0, 5), cid = fk_mat(F, "geode crust"), xid = fk_mat(F, "crystal facet"), salt = fk_int(F, 0, 500);
    FkWin w = fk_win(F, cx, cy, R0 * 1.3);
    F_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y), th = atan2(Y, X);
        double rb = R0 * (1 + 0.12 * sin(3 * th + phi) + 0.07 * sin(5 * th + psi)), rr = d / rb;
        if (rr >= 1) continue;
        double wt = (rb - d) / 0.5;
        if (rr > 0.78) {
            double t = (rr - 0.78) / 0.22, top = 0.15 + 0.35 * sqrt(sin(M_PI * t)) + 0.1 * (f_hash((int)floor(X * 3), (int)floor(Y * 3)) - 0.5);
            f_blend(F, q, top, wt, cid);
        } else {
            double s = f_pmod(th, 2 * M_PI) / (2 * M_PI) * nf, k = floor(s), fr = s - k, dep = 0.35 + 0.45 * f_hash((int)k, salt);
            double hh = -dep * (1 - f_clip01((rr - 0.3) / 0.48));
            if (d > 0.8 && fmin(fr, 1 - fr) * (2 * M_PI * d / nf) < 0.2) hh += 0.18;
            if (rr < 0.16) hh = 0.2;
            f_blend(F, q, hh, wt, xid);
        }
        F->free[q] = 0;
    }
    return "split geode";
}

/* a star map pitted into a slab: dots joined by hairlines */
static const char *sig_maahl_star_map(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double sx[7], sy[7]; int n = 0;
    for (int t = 0; t < 120 && n < 7; t++) {
        double an = fk_uniform(F, 0, 6.28), rr = 4.0 * sqrt(fk_uniform(F, 0, 1)), x = cx + rr * cos(an), y = cy + rr * sin(an); int ok = fk_inside(F, x, y, 0.5);
        for (int k = 0; k < n && ok; k++) if (hypot(x - sx[k], y - sy[k]) < 1.6) ok = 0;
        if (ok) { sx[n] = x; sy[n] = y; n++; }
    }
    if (n < 4) return NULL;
    for (int k = 0; k + 1 < n; k++) {
        double dx = sx[k + 1] - sx[k], dy = sy[k + 1] - sy[k], L = hypot(dx, dy);
        if (L > 2.4) f_seg(F, sx[k] + dx / L * 0.8, sy[k] + dy / L * 0.8, sx[k + 1] - dx / L * 0.8, sy[k + 1] - dy / L * 0.8, 0.35, 0.25, "star line");
    }
    for (int k = 0; k < n; k++) fk_pit(F, sx[k], sy[k], k == 0 ? 0.85 : fk_uniform(F, 0.5, 0.65), 0.55, "star pit", 0);
    fk_take(F, cx, cy, 4.8);
    return "alien star map";
}

/* a sand funnel with spiral flutes and a hole at the bottom */
static const char *sig_maahl_sand_funnel(Fk *F) {
    double cx, cy, R0 = fk_uniform(F, 3.5, 4.0); if (!fk_spot(F, R0 + 0.6, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, R0 + 0.5); int id = fk_mat(F, "funnel sand"), hid = fk_mat(F, "funnel hole"); double sgn = f_sgn(F);
    F_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, d = hypot(X, Y);
        if (d >= R0) continue;
        double s = d / 1.05 - sgn * atan2(Y, X) / (2 * M_PI);
        F->h[q] += -0.9 * pow(1 - d / R0, 1.2) + 0.14 * cos(2 * M_PI * s) * f_clip01((R0 - d) / 0.8);
        F->kind[q] = (uint8_t)id;
        if (d < 0.4) { F->h[q] -= 0.5; F->kind[q] = (uint8_t)hid; }
    }
    fk_take(F, cx, cy, R0 + 0.6);
    return "sand funnel";
}

/* a double metal inlay line broken and shifted by an old earthquake fault */
static const char *sig_maahl_faulted_inlay(Fk *F) {
    double cx, cy; if (!fk_spot(F, 6.0, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a), u0 = fk_uniform(F, -1.5, 1.5); FkWin w = fk_win(F, cx, cy, 6.6);
    int mid = fk_mat(F, "inlay metal"), cid = fk_mat(F, "fault crack");
    F_BEGIN(w)
        if (fabs(u) >= 5.4) continue;
        double side = u - u0 - 0.35 * v, vv = side > 0 ? v - 1.3 : v;
        if (side > 0) F->h[q] -= 0.18 * f_clip01(side / 0.3) * f_clip01((1.6 - side) / 0.8);
        if (fabs(side) < 0.28) { F->h[q] -= 0.55 * f_clip01((0.28 - fabs(side)) / 0.12); F->kind[q] = (uint8_t)cid; continue; }
        double t = f_ridge(vv - 1.0, 1.0, 0.3) + f_ridge(vv + 1.0, 1.0, 0.3);
        if (t > 0.05) { f_raise1(F, q, F->h[q] + t, mid); }
    F_END
    fk_take(F, cx, cy, 6.0);
    return "faulted inlay line";
}

/* basalt-like crystal columns cut off at different heights */
static const char *sig_maahl_crystal_stumps(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double S = 1.05, ca = 1, sa = 0; int id = fk_mat(F, "crystal column"), salt = fk_int(F, 0, 500); FkWin w = fk_win(F, cx, cy, 5.2);
    F_BEGIN(w)
        double qa = (sqrt(3.0) / 3 * X - Y / 3) / S, ra = (2.0 / 3 * Y) / S, ya = -qa - ra, rx = floor(qa + 0.5), ry = floor(ya + 0.5), rz = floor(ra + 0.5);
        double ex = fabs(rx - qa), ey = fabs(ry - ya), ez = fabs(rz - ra);
        if (ex > ey && ex > ez) rx = -ry - rz; else if (ey > ez) ry = -rx - rz; else rz = -rx - ry;
        double hx = S * sqrt(3.0) * (rx + rz / 2), hy = S * 1.5 * rz, dx = X - hx, dy = Y - hy;
        if (hypot(hx, hy) > 3.0 + 0.9 * f_hash((int)rx, (int)rz + salt)) continue;
        double ed = S * sqrt(3.0) / 2 - fmax(fabs(dx), fmax(fabs(0.5 * dx + 0.866 * dy), fabs(0.5 * dx - 0.866 * dy)));
        if (ed < 0.2) continue;
        double top = 0.25 + 0.75 * pow(f_hash((int)rx + 5, (int)rz + salt + 9), 1.3);
        f_blend(F, q, top, (ed - 0.2) / 0.2, id); F->free[q] = 0;
    F_END
    return "crystal column stumps";
}

/* a scorpion fossil in a flat stone: body, curled tail, claws, legs */
static const char *sig_maahl_fossil_scorpion(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.0, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, 6.28), ca = cos(a), sa = sin(a), sg = f_sgn(F);
    FkWin w = fk_win(F, cx, cy, 5.2); double b = fk_win_median(F, w);
    uint8_t *m = fk_blob(F, cx, cy, 4.4, 0.15, 4); double *e = fk_edt(F, m, NULL); int rid = fk_mat(F, "fossil stone");
    F_WL(w) { size_t q = fk_ix(F, i, j); if (m[q]) f_blend(F, q, b + 0.18, e[q] / 0.5, rid); }
    FkPts p = fk_pts(F, 10);
    for (int k = 0; k < 10; k++) f_loc(cx, cy, ca, sa, -1.4 + 2.8 * k / 9, 0, &p.x[k], &p.y[k]);
    fk_tube(F, p, 1.4, "fossil chitin", 0.2);
    FkPts t = fk_pts(F, 14);
    for (int k = 0; k < 14; k++) { double s = 2.4 * k / 13; f_loc(cx, cy, ca, sa, 1.2 + 1.5 * sin(s), sg * 1.5 * (1 - cos(s)), &t.x[k], &t.y[k]); }
    fk_tube(F, t, 0.95, "fossil chitin", 0.2);
    for (int side = -1; side <= 1; side += 2) {
        FkPts c = fk_pts(F, 8); double ux[4] = { -1.3, -2.1, -2.8, -3.5 }, uv[4] = { 0.5, 1.4, 1.5, 0.8 };
        for (int k = 0; k < 8; k++) {
            double s = 3.0 * k / 7; int k0 = (int)s; if (k0 > 2) k0 = 2; double fr = s - k0;
            f_loc(cx, cy, ca, sa, ux[k0] + (ux[k0 + 1] - ux[k0]) * fr, side * (uv[k0] + (uv[k0 + 1] - uv[k0]) * fr), &c.x[k], &c.y[k]);
        }
        fk_tube(F, c, 0.95, "fossil chitin", 0.2);
        for (int k = 0; k < 3; k++) {
            double u1 = -0.8 + 0.9 * k, x0, y0, x1, y1;
            f_loc(cx, cy, ca, sa, u1, side * 0.75, &x0, &y0); f_loc(cx, cy, ca, sa, u1 + 0.3, side * 1.9, &x1, &y1);
            f_seg(F, x0, y0, x1, y1, 0.35, 0.2, "leg mark");
        }
    }
    for (int k = 0; k < 3; k++) {
        double x0, y0, x1, y1; f_loc(cx, cy, ca, sa, -0.9 + 0.9 * k, -0.6, &x0, &y0); f_loc(cx, cy, ca, sa, -0.9 + 0.9 * k, 0.6, &x1, &y1);
        f_seg(F, x0, y0, x1, y1, 0.3, 0.2, "segment groove");
    }
    fk_claim(F, m);
    return "fossil scorpion in stone";
}

/* ================================================================== corridor */
/* an iris airlock set in the deck: eight curved blades, a groove ring, a hazard ring */
static const char *sig_corridor_iris_airlock(Fk *F) {
    double R0 = 7.9, cx, cy; if (!fk_spot(F, R0 + 0.5, NULL, &cx, &cy)) return NULL;
    double ca = 1, sa = 0, a0 = fk_uniform(F, 0, 6.28), sw = 2 * M_PI / 8; FkWin w = fk_win(F, cx, cy, R0 + 0.6);
    int iid = fk_mat(F, "iris blade"), gid = fk_mat(F, "iris seam"), hid = fk_mat(F, "hazard dash");
    F_BEGIN(w)
        double d = hypot(X, Y), th = atan2(Y, X);
        if (d >= R0) continue;
        F->free[q] = 0;
        if (d < 5.7) {
            double s = f_pmod(th - a0 - 0.9 * d / 5.7, 2 * M_PI) / sw, k = floor(s), fr = s - k, ds = fmin(fr, 1 - fr) * sw * d;
            if (d < 1.0) f_blend(F, q, 0.3, 1, iid);
            else if (d > 1.3 && ds < 0.24) f_blend(F, q, -0.35, 1, gid);
            else f_blend(F, q, 0.12 + 0.14 * ((int)k & 1), 1, iid);
        } else if (d < 6.15) f_blend(F, q, -0.45, 1, gid);
        else if (d < 7.4) { if (((int)floor(f_pmod(th - a0, 2 * M_PI) / (2 * M_PI) * 24) & 1) == 0) f_blend(F, q, 0.28, 1, hid); }
        else if (d > 7.5) f_blend(F, q, -0.4, 1, gid);
    F_END
    return "iris airlock floor";
}

/* a service duct across the deck with its cover plates: some bolted down, some off to show pipe and cable */
static const char *sig_corridor_duct_covers_off(Fk *F) {
    double a = f_ang(F), ca = cos(a), sa = sin(a), cx = 0, cy = 0, voff = fk_uniform(F, -3, 3), off = fk_uniform(F, 0, 6.4);
    int pid = fk_mat(F, "cover plate"), fid = fk_mat(F, "duct frame"), did = fk_mat(F, "duct pipe"), salt = fk_int(F, 0, 500);
    FkWin w = { 0, F->n, 0, F->n };
    F_BEGIN(w)
        double vv = v - voff, av = fabs(vv); if (av > 3.3) continue;
        F->free[q] = 0;
        if (av >= 2.3) { f_blend(F, q, 0.2, (3.3 - av) / 0.3, fid); continue; }
        double s = u + off; int k = (int)floor(s / 6.4); double ph = s - k * 6.4;
        int open = f_hash(k, salt) < 0.45;
        if (ph > 5.9) { f_blend(F, q, -0.5, 1, fid); continue; }
        if (!open) {
            double bd = fmin(hypot(ph - 0.9, av - 1.5), hypot(ph - 5.0, av - 1.5));
            f_blend(F, q, bd < 0.55 ? 0.5 : 0.3, 1, pid);
        } else {
            double z = -0.95, dp = fabs(vv + 0.7), dc = fabs(vv - 1.1); int id = fid;
            if (dp < 0.7) { z += sqrt(0.49 - dp * dp); id = did; }
            else if (dc < 0.5) { z += 0.9 * sqrt(0.25 - dc * dc); id = did; }
            f_blend(F, q, z, 1, id);
        }
    F_END
    return "service duct, covers off";
}

/* a cargo monorail channel with guide rails and cross brackets */
static const char *sig_corridor_monorail_channel(Fk *F) {
    FkPts p = fk_curve(F, NAN, fk_uniform(F, -3, 3), 2.0); double *arc, *d = fk_dist_to(F, p, 3.2, &arc);
    int cid = fk_mat(F, "monorail channel"), rid = fk_mat(F, "guide rail"), bid = fk_mat(F, "bracket"); size_t N = (size_t)F->n * F->n; double off = fk_uniform(F, 0, 4.2);
    for (size_t q = 0; q < N; q++) {
        if (!F->allow[q] || !(d[q] < 2.9)) continue;
        int br = f_pmod(arc[q] + off, 4.2) < 0.9;
        double tgt; int id;
        if (br && d[q] < 2.7) { tgt = 0.5; id = bid; }
        else if (d[q] < 0.75) { tgt = -0.75; id = cid; }
        else if (d[q] < 1.75) { tgt = 0.35; id = rid; }
        else if (d[q] > 2.15 && d[q] < 2.6) { tgt = -0.3; id = cid; }
        else continue;
        f_blend(F, q, tgt, 1, id); F->free[q] = 0;
    }
    return "cargo monorail channel";
}

/* a two-digit deck number stencilled in raised seven-segment figures */
static const char *sig_corridor_deck_number(Fk *F) {
    static const unsigned char seg7[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    static const double sx[7] = { 0, 1.05, 1.05, 0, -1.05, -1.05, 0 }, sy[7] = { 2.1, 1.05, -1.05, -2.1, -1.05, 1.05, 0 };
    double cx, cy; if (!fk_spot(F, 4.6, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); int dg[2] = { fk_int(F, 0, 10), fk_int(F, 0, 10) }, id = fk_mat(F, "deck stencil");
    FkWin w = fk_win(F, cx, cy, 4.8); double b = fk_win_median(F, w);
    F_BEGIN(w)
        for (int dgi = 0; dgi < 2; dgi++) {
            double du = u - (dgi ? 2.0 : -2.0);
            for (int s = 0; s < 7; s++) {
                if (!(seg7[dg[dgi]] >> s & 1)) continue;
                double lu = du - sx[s], lv = v - sy[s];
                int horiz = (s == 0 || s == 3 || s == 6);
                if (horiz ? (fabs(lu) < 1.3 && fabs(lv) < 0.475) : (fabs(lu) < 0.475 && fabs(lv) < 1.3)) f_raise1(F, q, b + 0.25, id);
            }
        }
    F_END
    fk_take(F, cx, cy, 4.6);
    return "deck number stencil";
}

/* a coolant leak: shallow puddle and a trail of drips */
static const char *sig_corridor_coolant_leak(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 2.6, 3.2), 0.25, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 15) return NULL;
    fk_pool(F, m, 0.3, "spilled coolant", 0, 0);
    double hd = fk_uniform(F, 0, 6.28), r[4] = { 3.9, 5.0, 6.0, 6.8 };
    for (int k = 0; k < 4; k++) {
        double x = cx + r[k] * cos(hd) + fk_uniform(F, -0.2, 0.2), y = cy + r[k] * sin(hd) + fk_uniform(F, -0.2, 0.2);
        if (fk_inside(F, x, y, 0.7)) fk_pit(F, x, y, 0.55 - 0.05 * k, 0.25, "coolant drop", 0);
    }
    return "leaking coolant";
}

/* a bulkhead door track: slot with raised guide lips and end stops */
static const char *sig_corridor_door_track(Fk *F) {
    double cx, cy; if (!fk_spot(F, 7.0, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 7.4);
    int sid = fk_mat(F, "door track"), lid = fk_mat(F, "guide lip"), eid = fk_mat(F, "end stop");
    F_BEGIN(w)
        double ds = hypot(fmax(fabs(u) - 4.9, 0), v), av = fabs(v);
        if (ds < 0.6) { f_blend(F, q, -0.8, (0.65 - ds) / 0.15, sid); F->free[q] = 0; }
        else if (fabs(u) < 5.5 && av < 1.6) { f_blend(F, q, 0.22, (1.6 - av) / 0.25, lid); F->free[q] = 0; }
        else if (fabs(u) >= 5.5 && fabs(u) < 6.6 && av < 1.2) { f_blend(F, q, 0.4, fmin(1.2 - av, 6.6 - fabs(u)) / 0.25, eid); F->free[q] = 0; }
    F_END
    return "bulkhead door track";
}

/* a docking clamp socket: four radial clamp pads inside a groove ring */
static const char *sig_corridor_clamp_socket(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = 1, sa = 0; FkWin w = fk_win(F, cx, cy, 5.0); int pid = fk_mat(F, "clamp pad"), gid = fk_mat(F, "socket ring");
    F_BEGIN(w)
        double d = hypot(X, Y), dth = f_pmod(atan2(Y, X) - a + M_PI / 4, M_PI / 2) - M_PI / 4, lat = fabs(d * sin(dth)), rad = d * cos(dth);
        if (fabs(d - 3.9) < 0.25) f_blend(F, q, -0.5, (0.25 - fabs(d - 3.9)) / 0.08, gid);
        else if (d < 3.6 && rad > 1.6 && rad < 3.3 && lat < 0.8) f_blend(F, q, 0.35, fmin(0.8 - lat, fmin(rad - 1.6, 3.3 - rad)) / 0.2, pid);
        else if (d < 1.0) f_blend(F, q, 0.15, 1, pid);
    F_END
    fk_pit(F, cx, cy, 0.45, 0.4, "socket bolt", 0);
    fk_take(F, cx, cy, 4.8);
    return "docking clamp socket";
}

/* a floor panel pried up at one edge: tilted plate, open gap, crowbar gouges */
static const char *sig_corridor_tilted_panel(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a); FkWin w = fk_win(F, cx, cy, 4.9); int pid = fk_mat(F, "pried panel"), gid = fk_mat(F, "panel gap");
    F_BEGIN(w)
        double sd = fmax(fabs(u) - 3.1, fabs(v) - 2.2);
        if (sd < 0) f_blend(F, q, 0.08 + 0.6 * f_clip01((u + 3.1) / 6.2), -sd / 0.2, pid);
        else if (sd < 0.55) f_blend(F, q, -0.6, 1, gid);
    F_END
    for (int k = -1; k <= 1; k++) {
        double x0, y0, x1, y1; f_loc(cx, cy, ca, sa, 3.8, 1.3 * k, &x0, &y0); f_loc(cx, cy, ca, sa, 4.5, 1.3 * k + 0.45, &x1, &y1);
        if (fk_inside(F, x1, y1, 0.3)) f_seg(F, x0, y0, x1, y1, 0.45, 0.35, "crowbar gouge");
    }
    fk_take(F, cx, cy, 4.8);
    return "pried-up floor panel";
}

/* ================================================================== infestation */
/* a web of resin cords laid over the deck: spokes, polygon rings, a knot at the middle */
static const char *sig_infestation_resin_web(Fk *F) {
    double R0 = fk_uniform(F, 7.0, 7.8), cx, cy; if (!fk_spot(F, R0 + 0.4, NULL, &cx, &cy)) return NULL;
    double ca = 1, sa = 0, a0 = fk_uniform(F, 0, 6.28), sw = 2 * M_PI / 12; FkWin w = fk_win(F, cx, cy, R0 + 0.4); int id = fk_mat(F, "resin cord");
    F_BEGIN(w)
        double d = hypot(X, Y); if (d >= R0) continue;
        double s = f_pmod(atan2(Y, X) - a0, 2 * M_PI) / sw, fr = s - floor(s), dev = (fr - 0.5) * sw, tgt = 0;
        if (d > 1.3) {
            double dl = fmin(fr, 1 - fr) * sw * d;
            if (dl < 0.5) tgt = 0.35 * f_clip01((0.5 - dl) / 0.2);
            double rp = d * cos(sw / 2) / cos(dev);
            for (int m = 0; m < 4; m++) { double dr = fabs(rp - (1.9 + 1.55 * m)); if (dr < 0.5) tgt = fmax(tgt, 0.3 * f_clip01((0.5 - dr) / 0.2)); }
        } else tgt = 0.45;
        if (d < 0.35) tgt = -0.2;
        if (tgt != 0) { f_blend(F, q, tgt, 1, id); }
        F->free[q] = 0;
    F_END
    return "resin cord web";
}

/* deck plating being overgrown by a lumpy resin front */
static const char *sig_infestation_resin_front(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 7.0, 8.0), 0.25, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 100) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a), base = fk_median(F, m) + 0.15;
    fk_plates(F, m, a, 3.2, 3.6, "deck plate", base, 1, 0);
    double *nz = fk_noise(F, 4.5, 0.9, 2); int id = fk_mat(F, "hive resin");
    FkWin w = fk_win(F, cx, cy, 11.0);
    F_BEGIN(w)
        if (!m[q]) continue;
        double sc = nz[q] + u / 7.0;
        if (sc > 0) f_blend(F, q, base + 0.25 + 0.4 * f_clip01(sc * 1.5) + 0.07 * sin(X * 3.1 + 1.0) * sin(Y * 2.7), sc / 0.15, id);
    F_END
    fk_claim(F, m);
    return "resin front over deck plating";
}

/* a slab of resin riddled with larval galleries */
static const char *sig_infestation_gallery_slab(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 6.2, 7.0), 0.2, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 80) return NULL;
    double b = fk_median(F, m), *e = fk_edt(F, m, NULL); int id = fk_mat(F, "hive resin"); size_t N = (size_t)F->n * F->n;
    for (size_t q = 0; q < N; q++) if (m[q]) f_blend(F, q, b + 0.65, e[q] / 0.7, id);
    int ng = fk_int(F, 4, 7);
    for (int k = 0; k < ng; k++) {
        double an = fk_uniform(F, 0, 6.28), rr = 4.2 * sqrt(fk_uniform(F, 0, 1));
        FkPts p = fk_walk(F, cx + rr * cos(an), cy + rr * sin(an), 10.0, 0.35, 0.3, NAN);
        fk_cut_line(F, p, 1.3, 0.9, "larval gallery", 'u', m);
        int ex = (int)floor((p.x[p.n - 1] + F->R) / F->res + 0.5), ey = (int)floor((p.y[p.n - 1] + F->R) / F->res + 0.5);
        if (ex >= 0 && ex < F->n && ey >= 0 && ey < F->n && e[fk_ix(F, ex, ey)] > 1.2) fk_pit(F, p.x[p.n - 1], p.y[p.n - 1], 0.75, 0.5, "larval gallery", 0);
    }
    fk_claim(F, m);
    return "gallery-riddled resin slab";
}

/* a hatched egg husk: hole with torn petals of shell around it */
static const char *sig_infestation_egg_husk(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.4, NULL, &cx, &cy)) return NULL;
    fk_pit(F, cx, cy, 1.5, 0.7, "hatchling hole", 0);
    double a0 = fk_uniform(F, 0, 6.28);
    for (int k = 0; k < 5; k++) f_arc(F, cx, cy, 2.7, a0 + k * 2 * M_PI / 5 + fk_uniform(F, -0.1, 0.1), 0.95, 1.0, -0.35, "egg shell");
    fk_take(F, cx, cy, 4.4);
    return "hatched egg husk";
}

/* a bite through the deck: two arcs of puncture holes in a dented plate */
static const char *sig_infestation_bite_punctures(Fk *F) {
    double cx, cy; if (!fk_spot(F, 4.4, NULL, &cx, &cy)) return NULL;
    double a = fk_uniform(F, 0, 6.28);
    fk_pit(F, cx, cy, 3.6, 0.2, "dented deck", 0);
    for (int sd = 0; sd < 2; sd++) for (int k = 0; k < 6; k++) {
        double t = a + sd * M_PI - 0.8 + 1.6 * k / 5, x = cx + 2.7 * cos(t), y = cy + 2.7 * sin(t);
        if (fk_inside(F, x, y, 0.4)) fk_pit(F, x, y, 0.34, 0.6, "bite puncture", 0);
    }
    fk_take(F, cx, cy, 4.4);
    return "bite punctures";
}

/* a shallow pool of resin with bubbles frozen on its surface */
static const char *sig_infestation_bubbling_resin(Fk *F) {
    double cx, cy; uint8_t *m;
    if (!fk_patch(F, fk_uniform(F, 2.9, 3.4), 0.2, &cx, &cy, &m)) return NULL;
    f_and_free(F, m);
    if (fk_count(F, m) < 15) return NULL;
    fk_pool(F, m, 0.35, "resin pool", 0, 0);
    int n = fk_int(F, 4, 7), bid = fk_mat(F, "resin bubble");
    for (int k = 0; k < n; k++) {
        double an = fk_uniform(F, 0, 6.28), rr = 1.7 * sqrt(fk_uniform(F, 0, 1)), x = cx + rr * cos(an), y = cy + rr * sin(an), rb = fk_uniform(F, 0.55, 0.85);
        FkWin w = fk_win(F, x, y, rb);
        F_WL(w) {
            size_t q = fk_ix(F, i, j); if (!m[q]) continue;
            double d = hypot(fk_x(F, i) - x, fk_y(F, j) - y) / rb; if (d >= 1) continue;
            f_raise1(F, q, -0.35 + 0.2 + 0.2 * sqrt(1 - d * d), bid);
        }
    }
    return "bubbling resin pool";
}

/* a deck plate heaved up from below, split along the crown */
static const char *sig_infestation_buckled_plate(Fk *F) {
    double cx, cy, R0 = 3.4; if (!fk_spot(F, 4.8, NULL, &cx, &cy)) return NULL;
    FkWin w = fk_win(F, cx, cy, R0 + 0.6); int id = fk_mat(F, "buckled plate");
    F_WL(w) {
        size_t q = fk_ix(F, i, j); if (!F->allow[q]) continue;
        double d = hypot(fk_x(F, i) - cx, fk_y(F, j) - cy) / R0;
        if (d < 1) { F->h[q] += 0.85 * (1 - d * d); if (d < 0.9) F->kind[q] = (uint8_t)id; }
    }
    f_arc(F, cx, cy, R0 + 0.1, 0, 7, 0.5, 0.45, "buckled seam");
    double a0 = fk_uniform(F, 0, 6.28);
    for (int k = 0; k < 3; k++) {
        double a = a0 + k * 2.1 + fk_uniform(F, -0.2, 0.2);
        FkPts p = fk_walk(F, cx + 0.4 * cos(a), cy + 0.4 * sin(a), 3.2, 0.3, 0.3, a);
        fk_cut_line(F, p, 0.5, 0.5, "buckle crack", 'v', NULL);
    }
    fk_take(F, cx, cy, 4.8);
    return "buckled deck plate";
}

/* a resin-stitched seam: bead on both sides, cross stitches */
static const char *sig_infestation_stitch_seam(Fk *F) {
    double cx, cy; if (!fk_spot(F, 5.4, NULL, &cx, &cy)) return NULL;
    double a = f_ang(F), ca = cos(a), sa = sin(a), off = fk_uniform(F, 0, 1.35); FkWin w = fk_win(F, cx, cy, 5.8);
    int bid = fk_mat(F, "resin bead"), sid = fk_mat(F, "resin stitch");
    F_BEGIN(w)
        double av = fabs(v), en = f_clip01((4.6 - fabs(u)) / 0.4); if (en <= 0) continue;
        if (av < 0.225) f_blend(F, q, -0.45, en, sid);
        else if (av > 0.45 && av < 1.45) {
            f_blend(F, q, 0.3 + 0.08 * sin(u * 2.2), fmin(f_clip01((1.45 - av) / 0.3), f_clip01((av - 0.45) / 0.15)) * en, bid);
        }
        if (f_pmod(u + off, 1.35) < 0.4 && av < 1.7 && av > 0.25) f_blend(F, q, -0.2, en, sid);
    F_END
    fk_take(F, cx, cy, 5.4);
    return "resin-stitched seam";
}

const FkDetail FK_SIG_F[] = {
    {"beast_rimstone_terraces", sig_beast_rimstone_terraces}, {"beast_stomach_rugae", sig_beast_stomach_rugae},
    {"beast_gumline_teeth", sig_beast_gumline_teeth}, {"beast_parasite_worm", sig_beast_parasite_worm},
    {"beast_gizzard_stones", sig_beast_gizzard_stones}, {"beast_drip_splash", sig_beast_drip_splash},
    {"beast_sucker_rings", sig_beast_sucker_rings}, {"beast_cilia_swirl", sig_beast_cilia_swirl},
    {"badlands_buried_rail_bed", sig_badlands_buried_rail_bed}, {"badlands_dry_stock_pond", sig_badlands_dry_stock_pond},
    {"badlands_boardwalk", sig_badlands_boardwalk}, {"badlands_sidewinder_track", sig_badlands_sidewinder_track},
    {"badlands_horseshoe", sig_badlands_horseshoe}, {"badlands_prospect_pits", sig_badlands_prospect_pits},
    {"badlands_brand_slab", sig_badlands_brand_slab}, {"badlands_ant_disc", sig_badlands_ant_disc},
    {"highland_lazy_beds", sig_highland_lazy_beds}, {"highland_croft_footing", sig_highland_croft_footing},
    {"highland_burn_bars", sig_highland_burn_bars}, {"highland_cup_and_ring", sig_highland_cup_and_ring},
    {"highland_clapper_slabs", sig_highland_clapper_slabs}, {"highland_lichen_rosettes", sig_highland_lichen_rosettes},
    {"highland_benchmark", sig_highland_benchmark}, {"highland_wrack_line", sig_highland_wrack_line},
    {"maahl_sunken_court", sig_maahl_sunken_court}, {"maahl_fallen_obelisk", sig_maahl_fallen_obelisk},
    {"maahl_split_geode", sig_maahl_split_geode}, {"maahl_star_map", sig_maahl_star_map},
    {"maahl_sand_funnel", sig_maahl_sand_funnel}, {"maahl_faulted_inlay", sig_maahl_faulted_inlay},
    {"maahl_crystal_stumps", sig_maahl_crystal_stumps}, {"maahl_fossil_scorpion", sig_maahl_fossil_scorpion},
    {"corridor_iris_airlock", sig_corridor_iris_airlock}, {"corridor_duct_covers_off", sig_corridor_duct_covers_off},
    {"corridor_monorail_channel", sig_corridor_monorail_channel}, {"corridor_deck_number", sig_corridor_deck_number},
    {"corridor_coolant_leak", sig_corridor_coolant_leak}, {"corridor_door_track", sig_corridor_door_track},
    {"corridor_clamp_socket", sig_corridor_clamp_socket}, {"corridor_tilted_panel", sig_corridor_tilted_panel},
    {"infestation_resin_web", sig_infestation_resin_web}, {"infestation_resin_front", sig_infestation_resin_front},
    {"infestation_gallery_slab", sig_infestation_gallery_slab}, {"infestation_egg_husk", sig_infestation_egg_husk},
    {"infestation_bite_punctures", sig_infestation_bite_punctures}, {"infestation_bubbling_resin", sig_infestation_bubbling_resin},
    {"infestation_buckled_plate", sig_infestation_buckled_plate}, {"infestation_stitch_seam", sig_infestation_stitch_seam},
    {NULL, NULL}
};
