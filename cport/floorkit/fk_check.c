/* fk_check.c: the print check, run on every floor before it goes onto the mesh (FDM, 0.4 mm nozzle).
   - a groove narrower than 2 x gr (0.4 mm) is filled: grey-scale closing of the height with a disc of radius gr
   - a raised part narrower than 2 x rr (0.8 mm) is smoothed away: grey-scale opening with a disc of radius rr
   - a groove made shallower than 0.2 mm by a low style strength is cut back to 0.2 mm
   Works only on allowed ground. Returns the number of cells it changed. */
#include <stdlib.h>
#include <string.h>
#include "fk.h"

typedef struct { int n; int *di, *dj; } Disc;
static Disc disc_of(Fk *F, double r) {
    int k = (int)(r / F->res); Disc D; D.n = 0; D.di = (int *)fk_alloc(F, sizeof(int) * (size_t)(2 * k + 1) * (2 * k + 1)); D.dj = (int *)fk_alloc(F, sizeof(int) * (size_t)(2 * k + 1) * (2 * k + 1));
    for (int j = -k; j <= k; j++) for (int i = -k; i <= k; i++) if (hypot(i, j) * F->res <= r + 1e-9) { D.di[D.n] = i; D.dj[D.n] = j; D.n++; }
    return D;
}
/* out = max (dilate) or min (erode) of in over the disc; cells off the allowed ground count as the cell itself */
static void morph(Fk *F, const double *in, double *out, Disc D, int dilate) {
    int n = F->n;
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
        size_t q = (size_t)j * n + i; double v = in[q];
        if (!F->allow[q]) { out[q] = v; continue; }
        for (int k = 0; k < D.n; k++) {
            int ii = i + D.di[k], jj = j + D.dj[k]; if (ii < 0 || jj < 0 || ii >= n || jj >= n) continue;
            size_t p = (size_t)jj * n + ii; if (!F->allow[p]) continue;
            double w = in[p]; if (dilate ? w > v : w < v) v = w;
        }
        out[q] = v;
    }
}
int fk_print_check(Fk *F, double gr, double rr, const double *before_strength, double strength) {
    size_t N = (size_t)F->n * F->n, mk = fk_scratch_mark(F); int changed = 0;
    double *a = fk_field(F, 0), *b = fk_field(F, 0);
    if (gr > 0) {          /* closing: dilate then erode; where it rises by > 0.1 mm a groove was too narrow */
        Disc D = disc_of(F, gr); morph(F, F->h, a, D, 1); morph(F, a, b, D, 0);
        for (size_t q = 0; q < N; q++) if (F->allow[q] && b[q] - F->h[q] > 0.1) { F->h[q] = b[q]; changed++; }
    }
    if (rr > 0) {          /* opening: erode then dilate; where it drops by > 0.1 mm a raised part was too thin */
        Disc D = disc_of(F, rr); morph(F, F->h, a, D, 0); morph(F, a, b, D, 1);
        for (size_t q = 0; q < N; q++) if (F->allow[q] && F->h[q] - b[q] > 0.1) { F->h[q] = b[q]; changed++; }
    }
    if (before_strength && strength < 1)          /* a low style strength: keep cut detail at least 0.2 mm deep */
        for (size_t q = 0; q < N; q++) if (F->allow[q] && before_strength[q] < -0.2 && F->h[q] > -0.2) { F->h[q] = -0.2; changed++; }
    fk_scratch_reset(F, mk);
    return changed;
}
