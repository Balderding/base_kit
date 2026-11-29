/* fk_patterns.c: more laying patterns (round 3). Each computes, per cell inside mask, which stone/tile it is on
   (a label) and its distance to the nearest joint (edge), then fk_apply_stones raises the stones and cuts the joints.
   All joints 0.35 mm wide, 0.4 mm deep (FDM). */
#include <stdlib.h>
#include <string.h>
#include "fk.h"

static long pm(long a, long m) { long r = a % m; return r < 0 ? r + m : r; }
static double fm(double a, double m) { double r = fmod(a, m); return r < 0 ? r + m : r; }
static double redge(double u, double v, double x0, double y0, double x1, double y1) { return fmin(fmin(u - x0, x1 - u), fmin(v - y0, y1 - v)); }

#define NC 65521
typedef struct { size_t mk; int *lab; double *edge, *ch, ca, sa; } Til;
static Til til_begin(Fk *F, double angle, double base, double jitter) {
    Til t; size_t N = (size_t)F->n * F->n; t.mk = fk_scratch_mark(F);
    t.lab = (int *)fk_alloc(F, sizeof(int) * N); t.edge = fk_field(F, 0); t.ch = (double *)fk_alloc(F, sizeof(double) * NC);
    for (int k = 0; k < NC; k++) t.ch[k] = base + fk_uniform(F, -jitter, jitter);
    t.ca = cos(angle); t.sa = sin(angle); return t;
}
static void til_end(Fk *F, Til *t, const uint8_t *mask, const char *name, double dome, double dome_w) {
    fk_apply_stones(F, mask, t->lab, t->edge, t->ch, NC, name, 0.35, 0.4, 0.25);
    if (dome > 0) {          /* rounded tops (cobbles): rise towards the middle of each stone */
        size_t N = (size_t)F->n * F->n; int jid = fk_mat(F, "joint");
        for (size_t q = 0; q < N; q++) if (mask[q] && F->kind[q] != jid) { double s = t->edge[q] / dome_w; if (s > 1) s = 1; if (s < 0) s = 0; F->h[q] += dome * sqrt(s); }
    }
    fk_scratch_reset(F, t->mk);
}
#define LOOP(T) for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) { size_t q = fk_ix(F, i, j); if (!mask[q]) continue; \
    double x_ = fk_x(F, i), y_ = fk_y(F, j), u = x_ * (T).ca + y_ * (T).sa, v = -x_ * (T).sa + y_ * (T).ca; (void)u; (void)v;
#define ENDLOOP }
#define SET(L, E) do { t.lab[q] = (int)pm((long)(L), NC); t.edge[q] = (E); } while (0)

/* pinwheel: four a x 2a rectangles turning round an a x a square, cell 3a */
void fk_pinwheel(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.12); double a = s, b = 2 * s, P = 3 * s;
    LOOP(t)
        long cx = (long)floor(u / P), cy = (long)floor(v / P); double lu = u - cx * P, lv = v - cy * P; int k; double e;
        if (lv < a && lu < b) { k = 0; e = redge(lu, lv, 0, 0, b, a); }
        else if (lu >= b) { k = 1; e = redge(lu, lv, b, 0, P, b); }
        else if (lv >= b) { k = 2; e = redge(lu, lv, a, b, P, P); }
        else if (lu < a) { k = 3; e = redge(lu, lv, 0, a, a, P); }
        else { k = 4; e = redge(lu, lv, a, a, b, b); }
        SET(cx * 7919 + cy * 104729 + k, e);
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* hopscotch: big squares B and small squares s on the lattice (B, s), (-s, B) */
void fk_hopscotch(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.12); double B = 2 * s, S = s, det = B * B + S * S;
    LOOP(t)
        double n1f = (u * B + v * S) / det, n2f = (-u * S + v * B) / det; long b1 = (long)floor(n1f), b2 = (long)floor(n2f); int done = 0;
        for (int d1 = -1; d1 <= 1 && !done; d1++) for (int d2 = -1; d2 <= 1 && !done; d2++) {
            long n1 = b1 + d1, n2 = b2 + d2; double ox = n1 * B - n2 * S, oy = n1 * S + n2 * B, lu = u - ox, lv = v - oy;
            if (lu >= 0 && lu < B && lv >= 0 && lv < B) { SET(n1 * 7919 + n2 * 104729, redge(lu, lv, 0, 0, B, B)); done = 1; }
            else if (lu >= B && lu < B + S && lv >= 0 && lv < S) { SET(n1 * 7919 + n2 * 104729 + 1, redge(lu, lv, B, 0, B + S, S)); done = 1; }
        }
        if (!done) SET(0, 0);
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* random ashlar: courses of two heights, each course its own block length and offset */
void fk_ashlar(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.15); const int NR = 512;
    double *y0 = (double *)fk_alloc(F, sizeof(double) * (NR + 1)), *len = (double *)fk_alloc(F, sizeof(double) * NR), *off = (double *)fk_alloc(F, sizeof(double) * NR);
    y0[0] = -F->R * 1.5; for (int r = 0; r < NR; r++) { y0[r + 1] = y0[r] + s * (fk_random(&F->rng) < 0.5 ? 1.0 : 1.6); len[r] = s * fk_uniform(F, 1.4, 3.2); off[r] = fk_uniform(F, 0, len[r]); }
    LOOP(t)
        int lo = 0, hi = NR; while (hi - lo > 1) { int mid = (lo + hi) / 2; if (y0[mid] <= v) lo = mid; else hi = mid; }
        double uu = u + off[lo], L = len[lo]; long c = (long)floor(uu / L);
        SET(lo * 7919 + c * 104729, fmin(fmin(v - y0[lo], y0[lo + 1] - v), fmin(uu - c * L, (c + 1) * L - uu)));
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
void fk_stack(Fk *F, const uint8_t *mask, double angle, double l, double w, const char *name, double base) {
    fk_bond(F, mask, angle, l, w, name, base, 0.0, 0.1, 0.35, 0.4, 0.25, 0);
}
/* flemish bond: stretcher (2W) and header (W) alternating, courses shifted so headers sit on stretchers */
void fk_flemish(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.12); double P = 3 * W;
    LOOP(t)
        long row = (long)floor(v / W); double uu = u + pm(row, 2) * 1.5 * W; long c = (long)floor(uu / P); double lu = uu - c * P; int hd = lu >= 2 * W;
        double x0 = hd ? 2 * W : 0, x1 = hd ? P : 2 * W, ev = fmin(v - row * W, (row + 1) * W - v);
        SET(row * 7919 + c * 104729 + hd, fmin(ev, fmin(lu - x0, x1 - lu)));
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* parquet: squares of four strips, turning 90 deg like a chequerboard, with wood grain */
void fk_parquet(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base) {
    fk_basket(F, mask, angle, W, name, base, 4);
    double ca = cos(angle), sa = sin(angle), S = 4 * W;
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q]) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa + 1000, v = -x * sa + y * ca + 1000; long bx = (long)floor(u / S), by = (long)floor(v / S);
        double along = pm(bx + by, 2) == 0 ? fm(v, W) : fm(u, W);
        if (fabs(along - W * 0.5) < 0.11 && F->h[q] > base - 0.1) F->h[q] -= 0.12;          /* a grain line down each strip */
    }
}
/* chevron: columns of slanted boards, alternate columns slanted the other way, meeting in a V */
void fk_chevron(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.08); double C = 3.2 * W;
    LOOP(t)
        long k = (long)floor(u / C); double lu = u - k * C, sg = pm(k, 2) ? -1 : 1, tt = (v + sg * lu) * M_SQRT1_2; long b = (long)floor(tt / W);
        double eb = fmin(tt - b * W, (b + 1) * W - tt), ec = fmin(lu, C - lu);
        SET(k * 7919 + b * 104729, fmin(eb, ec));
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* octagons with small square "dots" at their corners */
void fk_octdot(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.1); double h = s / 2, c = s / (2 + M_SQRT2), lim = 2 * h - c;
    LOOP(t)
        long cx = (long)floor(u / s), cy = (long)floor(v / s); double lu = u - (cx + 0.5) * s, lv = v - (cy + 0.5) * s, au = fabs(lu), av = fabs(lv);
        if (au + av <= lim) SET(cx * 7919 + cy * 104729, fmin(fmin(h - au, h - av), (lim - au - av) * M_SQRT1_2));
        else { long kx = cx + (lu > 0), ky = cy + (lv > 0); SET(kx * 7919 + ky * 104729 + 7, (au + av - lim) * M_SQRT1_2); }
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* tumbling blocks: each hexagon split into three rhombi (the cube pattern) */
void fk_trihex(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.12);
    LOOP(t)
        /* nearest hex centre on a pointy-top lattice of radius s, and the second nearest */
        double qf = (M_SQRT2 * 0 + (sqrt(3.0) / 3 * u - 1.0 / 3 * v)) / s, rf = (2.0 / 3 * v) / s;
        long bq = (long)floor(qf), br = (long)floor(rf); double d1 = 1e300, d2 = 1e300, cxh = 0, cyh = 0; long kq = 0, kr = 0;
        for (int a = -1; a <= 2; a++) for (int b = -1; b <= 2; b++) {
            long qq = bq + a, rr = br + b; double hx = s * sqrt(3.0) * (qq + rr / 2.0), hy = s * 1.5 * rr, d = hypot(u - hx, v - hy);
            if (d < d1) { d2 = d1; d1 = d; cxh = hx; cyh = hy; kq = qq; kr = rr; } else if (d < d2) d2 = d;
        }
        double eh = (d2 - d1) / 2, X = u - cxh, Y = v - cyh, a = fm(atan2(Y, X) - M_PI / 2, 2 * M_PI); int sec = (int)(a / (2 * M_PI / 3)); if (sec > 2) sec = 2;
        double es = 1e300; for (int k = 0; k < 3; k++) { double th = M_PI / 2 + k * 2 * M_PI / 3, px = cos(th), py = sin(th), along = X * px + Y * py; if (along > 0) es = fmin(es, fabs(-X * py + Y * px)); }
        SET(kq * 7919 + kr * 104729 + sec, fmin(eh, es));
        t.ch[pm(kq * 7919 + kr * 104729 + sec, NC)] = base + 0.12 * (sec - 1);          /* the three faces at three heights */
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* interlocking zigzag pavers: running bond whose end joints zigzag */
void fk_zigzag_pavers(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.1); double L = 2 * W, amp = 0.3 * W;
    LOOP(t)
        long row = (long)floor(v / W); double lv = v - row * W, z = amp * (fabs(fm(lv, W / 2) - W / 4) * 4 / W - 0.5) * 2;
        double uu = u + pm(row, 2) * W + z; long c = (long)floor(uu / L);
        double eu = fmin(uu - c * L, (c + 1) * L - uu) * 0.8, ev = fmin(lv, W - lv);
        SET(row * 7919 + c * 104729, fmin(eu, ev));
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* concentric rings of setts round a centre (a circle or whorl), joints staggered ring to ring */
void fk_rings(Fk *F, const uint8_t *mask, double cx, double cy, double ring, double sett, const char *name, double base) {
    Til t = til_begin(F, 0, base, 0.1);
    LOOP(t)
        double X = x_ - cx, Y = y_ - cy, d = hypot(X, Y); long r = (long)floor(d / ring);
        if (r == 0) { SET(0, ring - d); continue; }
        double rm = (r + 0.5) * ring, nseg = floor(2 * M_PI * rm / sett); if (nseg < 3) nseg = 3;
        double ph = fm(atan2(Y, X), 2 * M_PI) / (2 * M_PI) * nseg + (r % 2) * 0.5; long sg = (long)floor(ph);
        double et = (0.5 - fabs(fm(ph, 1) - 0.5)) * 2 * M_PI * d / nseg, er = fmin(d - r * ring, (r + 1) * ring - d);
        SET(r * 997 + sg, fmin(et, er));
    ENDLOOP
    til_end(F, &t, mask, name, 0.12, 0.8);
}
/* one long spiral course of setts winding out from the centre */
void fk_spiral(Fk *F, const uint8_t *mask, double cx, double cy, double pitch, double sett, const char *name, double base) {
    Til t = til_begin(F, 0, base, 0.1);
    LOOP(t)
        double X = x_ - cx, Y = y_ - cy, d = hypot(X, Y), a = fm(atan2(Y, X), 2 * M_PI), w = d - pitch * a / (2 * M_PI);
        long turn = (long)floor(w / pitch); double lw = w - turn * pitch, arc = (turn + a / (2 * M_PI)) * 2 * M_PI * fmax(d, pitch);
        long sg = (long)floor(arc / sett); double et = fmin(arc - sg * sett, (sg + 1) * sett - arc), er = fmin(lw, pitch - lw);
        SET(turn * 997 + sg, d < pitch * 0.8 ? pitch * 0.8 - d : fmin(et, er));
    ENDLOOP
    til_end(F, &t, mask, name, 0.1, 0.8);
}
/* crazy paving: irregular flat flags, wide joints */
void fk_crazy(Fk *F, const uint8_t *mask, double cell, const char *name, double base) {
    int n = (int)(4 * F->R * F->R / (cell * cell)); if (n < 6) n = 6;
    fk_voronoi(F, mask, n, name, base, 0.18, 0.5, 0.45, 0.3, 0.07);
}
/* Versailles / French pattern: a 6x6 module of four tile sizes, rows of modules shifted */
void fk_versailles(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.12); double P = 6 * s;
    static const double T[][4] = { {0, 0, 4, 4}, {4, 0, 6, 2}, {4, 2, 6, 4}, {0, 4, 2, 6}, {2, 4, 6, 6} };
    LOOP(t)
        long my = (long)floor(v / P); double uu = u + pm(my, 2) * 3 * s; long mx = (long)floor(uu / P); double lu = (uu - mx * P) / s, lv = (v - my * P) / s;
        int k = 0; for (int z = 0; z < 5; z++) if (lu >= T[z][0] && lu < T[z][2] && lv >= T[z][1] && lv < T[z][3]) { k = z; break; }
        SET(mx * 7919 + my * 104729 + k, redge(lu, lv, T[k][0], T[k][1], T[k][2], T[k][3]) * s);
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* harlequin diamonds: squares set on the diagonal, alternate ones a touch higher */
void fk_diamonds(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle + M_PI / 4, base, 0.05);
    LOOP(t)
        long a = (long)floor(u / s), b = (long)floor(v / s);
        SET(a * 7919 + b * 104729, redge(u, v, a * s, b * s, (a + 1) * s, (b + 1) * s));
        t.ch[pm(a * 7919 + b * 104729, NC)] = base + (pm(a + b, 2) ? 0.15 : 0.0);
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* woven planks: three-strip squares turning like basketweave, each strip dipping at its ends (over and under) */
void fk_weave(Fk *F, const uint8_t *mask, double angle, double w, const char *name, double base) {
    fk_basket(F, mask, angle, w, name, base, 3);
    double ca = cos(angle), sa = sin(angle), S = 3 * w; int jid = fk_mat(F, "joint");
    for (int j = 0; j < F->n; j++) for (int i = 0; i < F->n; i++) {
        size_t q = fk_ix(F, i, j); if (!mask[q] || F->kind[q] == jid) continue;
        double x = fk_x(F, i), y = fk_y(F, j), u = x * ca + y * sa + 1000, v = -x * sa + y * ca + 1000; long bx = (long)floor(u / S), by = (long)floor(v / S);
        double along = pm(bx + by, 2) == 0 ? (u - bx * S) : (v - by * S);
        F->h[q] += 0.16 * sin(M_PI * along / S);
    }
}
/* square slabs, each framed by a border of small bricks */
void fk_brickgrid_border(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.1); double P = 5 * s, bw = s * 0.9;
    LOOP(t)
        long cx = (long)floor(u / P), cy = (long)floor(v / P); double lu = u - cx * P, lv = v - cy * P;
        if (lu >= bw && lu < P - bw && lv >= bw && lv < P - bw) { SET(cx * 7919 + cy * 104729, redge(lu, lv, bw, bw, P - bw, P - bw)); t.ch[pm(cx * 7919 + cy * 104729, NC)] = base + 0.1; }
        else {
            int side = lv < bw || lv >= P - bw; double along = side ? lu : lv, acr = side ? (lv < bw ? lv : lv - (P - bw)) : (lu < bw ? lu : lu - (P - bw));
            long b = (long)floor(along / (2 * bw)); SET(cx * 7919 + cy * 104729 + 1 + side * 97 + b * 13 + (side ? (lv < bw) : (lu < bw)) * 7, fmin(fmin(along - b * 2 * bw, (b + 1) * 2 * bw - along), fmin(acr, bw - acr)));
        }
    ENDLOOP
    til_end(F, &t, mask, name, 0, 0);
}
/* rows of rounded cobbles */
void fk_cobble_rows(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base) {
    Til t = til_begin(F, angle, base, 0.12); const int NR = 1024; double *ofs = (double *)fk_alloc(F, sizeof(double) * NR), *ln = (double *)fk_alloc(F, sizeof(double) * NR);
    for (int r = 0; r < NR; r++) { ofs[r] = fk_uniform(F, 0, s); ln[r] = s * fk_uniform(F, 0.9, 1.3); }
    LOOP(t)
        long row = (long)floor(v / s); int r = (int)pm(row, NR); double uu = u + ofs[r]; long c = (long)floor(uu / ln[r]);
        SET(row * 7919 + c * 104729, fmin(fmin(uu - c * ln[r], (c + 1) * ln[r] - uu), fmin(v - row * s, (row + 1) * s - v)));
    ENDLOOP
    til_end(F, &t, mask, name, 0.22, s * 0.45);
}
