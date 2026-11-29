/* fk_edges.c: laid surfaces (paving, tiles, setts, flags) break up where they meet the ground instead of stopping on
   a hard line (the C of transition.py):
   - stones near the edge go missing (settled soil in the hole) or sink and tilt
   - soil washes over the outer stones in a ragged front: joints filled first, edge stones buried
   - a soil shoulder (1 mm) is heaped against the paving so there is no hard step
   - broken pieces lie scattered just outside, thinning with distance
   Call right after laying a surface in mask (its joints are the "joint" material). */
#include <stdlib.h>
#include <string.h>
#include "fk.h"

void fk_break_edges(Fk *F, const uint8_t *mask, double band) {
    size_t N = (size_t)F->n * F->n, mk = fk_scratch_mark(F); int n = F->n, jid = fk_mat(F, "joint");
    if (band <= 0) band = fk_uniform(F, 2.2, 3.5);
    /* distance from the edge, inside and outside */
    double *din = fk_edt(F, mask, NULL);
    uint8_t *inv = fk_mask(F); for (size_t q = 0; q < N; q++) inv[q] = !mask[q];
    int *near_in; double *dout = fk_edt(F, inv, &near_in);
    /* the ground level outside: median of a ring 0.5-1.5 mm outside */
    uint8_t *ring = fk_mask(F); int rc = 0; for (size_t q = 0; q < N; q++) { ring[q] = !mask[q] && dout[q] > 0.5 && dout[q] < 1.5 && F->allow[q]; rc += ring[q]; }
    double soil = rc ? fk_median(F, ring) : 0;
    /* 1. stones: connected pieces of non-joint cells; those near the edge go missing or sink */
    int *lab = (int *)fk_alloc(F, sizeof(int) * N), *stk = (int *)fk_alloc(F, sizeof(int) * N), nl = 0;
    for (size_t q = 0; q < N; q++) lab[q] = -1;
    double *gx = NULL;
    for (size_t s = 0; s < N; s++) {
        if (!mask[s] || F->kind[s] == jid || lab[s] >= 0) continue;
        int sp = 0, cnt = 0; double sum = 0, sx = 0, sy = 0; stk[sp++] = (int)s; lab[s] = nl;
        int head = 0; (void)head;
        /* flood fill, collecting the piece's cells into stk (reused as the list) */
        int lo = 0, hi = 1; stk[0] = (int)s;
        while (lo < hi) {
            int c = stk[lo++], i = c % n, j = c / n; cnt++; sum += din[c]; sx += fk_x(F, i); sy += fk_y(F, j);
            int nb[4] = { i > 0 ? c - 1 : -1, i < n - 1 ? c + 1 : -1, j > 0 ? c - n : -1, j < n - 1 ? c + n : -1 };
            for (int k = 0; k < 4; k++) { int d = nb[k]; if (d >= 0 && mask[d] && F->kind[d] != jid && lab[d] < 0) { lab[d] = nl; stk[hi++] = d; } }
        }
        double mean = sum / cnt, close = 1 - mean / band; if (close < 0) close = 0;
        double roll = fk_random(&F->rng); int fate = roll < 0.42 * close ? 1 : roll < 0.42 * close + 0.33 * (close > 0) ? 2 : 0;
        if (fate) {
            double cx = sx / cnt, cy = sy / cnt, tx = fk_uniform(F, -0.09, 0.09), ty = fk_uniform(F, -0.09, 0.09);
            int sid = fk_mat(F, "settled soil");
            for (int k = 0; k < hi; k++) {
                int c = stk[k]; double x = fk_x(F, c % n), y = fk_y(F, c / n);
                if (fate == 1) { F->h[c] = soil - 0.15; F->kind[c] = (uint8_t)sid; }
                else F->h[c] += -0.22 + tx * (x - cx) + ty * (y - cy);
            }
            if (fate == 1)          /* the joints round a lost stone go too */
                for (int k = 0; k < hi; k++) { int c = stk[k], i = c % n, j = c / n;
                    for (int dj = -3; dj <= 3; dj++) for (int di = -3; di <= 3; di++) { int ii = i + di, jj = j + dj; if (ii < 0 || jj < 0 || ii >= n || jj >= n) continue; int d = jj * n + ii; if (mask[d] && F->kind[d] == jid) { F->h[d] = soil - 0.15; F->kind[d] = (uint8_t)sid; } } }
        }
        nl++;
    }
    (void)gx;
    /* 2. soil washed over the edge: a ragged front */
    double *nz = fk_noise(F, fk_uniform(F, 3.0, 4.5), 1.0, 1); int wid = fk_mat(F, "washed soil");
    for (size_t q = 0; q < N; q++) {
        if (!mask[q] || din[q] >= band) continue;
        double front = din[q] / band * 1.6 - 0.55;
        if (nz[q] > front) {
            int bury = nz[q] > front + 0.45;
            if (F->kind[q] == jid || F->h[q] < soil) { if (F->h[q] < soil - 0.05) F->h[q] = soil - 0.05; F->kind[q] = (uint8_t)wid; }
            if (bury) { double t = -front; if (t < 0) t = 0; if (t > 1) t = 1; double top = soil + 0.08 + 0.1 * t; if (F->h[q] < top) F->h[q] = top; F->kind[q] = (uint8_t)wid; }
        }
    }
    /* 3. a soil shoulder against the edge, 1 mm wide */
    double top = fk_median(F, mask), edge = soil + 0.7 * (top - soil);          /* one smooth height for the whole edge: no streaks from joints */
    (void)near_in;
    for (size_t q = 0; q < N; q++) {
        if (mask[q] || !F->allow[q] || dout[q] >= 1.0) continue;
        double t = pow(dout[q] / 1.0, 0.7), ramp = edge - (edge - F->h[q]) * t;
        if (ramp > F->h[q]) F->h[q] = ramp;
    }
    /* 4. broken pieces outside, thinning with distance */
    {
        int cnt = 0; for (size_t q = 0; q < N; q++) cnt += !mask[q] && F->allow[q] && F->free[q] && dout[q] > 0.4 && dout[q] < band * 0.9;
        double perim = 0; for (size_t q = 0; q < N; q++) perim += !mask[q] && dout[q] > 0 && dout[q] <= F->res * 1.5; perim *= F->res;
        int k = (int)(perim * 0.12); int fid = fk_mat(F, "paving fragment");
        for (int t = 0; t < k && cnt; t++) {
            int pick = fk_int(F, 0, cnt); size_t q0 = 0;
            for (size_t q = 0; q < N; q++) if (!mask[q] && F->allow[q] && F->free[q] && dout[q] > 0.4 && dout[q] < band * 0.9 && pick-- == 0) { q0 = q; break; }
            if (fk_random(&F->rng) > 1 - dout[q0] / (band * 0.9) + 0.1) continue;          /* fewer further out */
            double cx = fk_x(F, (int)(q0 % n)), cy = fk_y(F, (int)(q0 / n)), r = fk_uniform(F, 0.55, 0.9), a = fk_uniform(F, 0, 6.3); int sides = fk_int(F, 3, 6);
            FkWin w = fk_win(F, cx, cy, r + 0.2); double top = fk_win_median(F, w) + fk_uniform(F, 0.25, 0.35), sec = 2 * M_PI / sides;
            for (int j = w.j0; j < w.j1; j++) for (int i = w.i0; i < w.i1; i++) {
                size_t q = fk_ix(F, i, j); if (mask[q] || !F->allow[q]) continue;
                double X = fk_x(F, i) - cx, Y = fk_y(F, j) - cy, an = atan2(Y, X) - a, pr = hypot(X, Y) * cos(fmod(fmod(an, sec) + sec, sec) - sec / 2) / cos(sec / 2);
                if (pr < r && F->h[q] < top) { F->h[q] = top; F->kind[q] = (uint8_t)fid; }
            }
        }
    }
    fk_scratch_reset(F, mk);
}
