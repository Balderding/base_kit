/* fk_build.c: one style's floor detail on a floor.
   A base gets its style's always-on details, then ONE main feature (a path, plaza, pool, big inlay: a "major" in the
   style's pool) and supporting details around it (1-2 on 30 mm, more on bigger bases), never the same one twice.
   With a base number (fk_build_ex index >= 0) the combination is the index-th one of a shuffled list of all the
   style's combinations: in one set, every base number gets a different combination (until the list runs out), with
   no shared state between threads. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fk.h"
#include "fk_gen.h"
static int cmp_dbl(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }

extern const FkDetail FK_SIG_A[], FK_SIG_B[], FK_SIG_C[], FK_SIG_D[], FK_SIG_E[], FK_SIG_F[], FK_SIG_G[], FK_SIG_H[];
static const FkDetail *const TABLES[] = { FK_SIG_A, FK_SIG_B, FK_SIG_C, FK_SIG_D, FK_SIG_E, FK_SIG_F, FK_SIG_G, FK_SIG_H };

const FkDetail *fk_find_detail(const char *name) {
    for (size_t t = 0; t < sizeof TABLES / sizeof TABLES[0]; t++) for (int k = 0; TABLES[t][k].name; k++) if (!strcmp(TABLES[t][k].name, name)) return &TABLES[t][k];
    return NULL;
}
int fk_nstyles(void) { return FK_NSTYLES; }
const char *fk_style_name(int k) { return k >= 0 && k < FK_NSTYLES ? FK_STYLES[k].name : NULL; }

static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
/* rule: supporting details by base size: 25 mm 1; 30-70 mm 1-2; 70-110 mm 2-3; bigger 3-4 */
static void ladder(double R, int *klo, int *khi) {
    if (R < 13) { *klo = 1; *khi = 1; } else if (R < 35) { *klo = 1; *khi = 2; } else if (R < 55) { *klo = 2; *khi = 3; } else { *klo = 3; *khi = 4; }
}
static const char *signame(const FkSig *s) { return s->hand ? s->hand : (s->gen >= 0 && s->gen < FK_NGEN ? FK_GEN[s->gen].label : ""); }
static int has_word(const char *s, const char *const *w) { for (int k = 0; w[k]; k++) if (strstr(s, w[k])) return 1; return 0; }
static const char *const RINGY[] = { "ring", "circle", "pentagram", "sigil", "spiral", "rosette", "sunburst", "star", "zodiac", "whorl", "glyph_ring", NULL };
static const char *const WATER[] = { "pool", "puddle", "wallow", "sump", "basin", "seep", "pothole", "bog", "pond", "flooded", NULL };
static const char *const WEAR[] = { "print", "track", "rut", "trail", "dip", "scuff", "worn", "tread", "hoof", "boot", "footstep", NULL };
static const char *const GROWTH[] = { "moss", "leaf", "leaves", "litter", "tuft", "fern", "root", "lichen", "needle", "acorn", "cone", "petal", "fungus", "mycel", "vine", NULL };
static void addlab(char *labels, int lablen, const char *s) {
    if (!labels || lablen <= 0 || !s) return;
    size_t n = strlen(labels); if (n + strlen(s) + 2 >= (size_t)lablen) return;
    if (n) { labels[n++] = '\n'; labels[n] = 0; }
    strcat(labels, s);
}
const char *fk_run_sig(Fk *F, const FkSig *s) {
    size_t mk = fk_scratch_mark(F); const char *r = NULL;
    if (s->hand) { const FkDetail *d = fk_find_detail(s->hand); if (d) r = d->fn(F); }
    else if (s->gen >= 0 && s->gen < FK_NGEN) r = fkg_run(F, &FK_GEN[s->gen]);
    fk_scratch_reset(F, mk);
    return r;
}

/* ---------------------------------------------------------------- combinations */
static uint64_t choose(int n, int k) { if (k < 0 || k > n) return 0; uint64_t r = 1; for (int i = 1; i <= k; i++) r = r * (uint64_t)(n - k + i) / (uint64_t)i; return r; }
static void unrank(uint64_t r, int n, int k, int *out) {          /* the r-th k-subset of 0..n-1 (lexicographic) */
    int x = 0;
    for (int i = 0; i < k; i++) {
        for (;; x++) { uint64_t c = choose(n - x - 1, k - i - 1); if (r < c) break; r -= c; }
        out[i] = x++;
    }
}
static uint64_t mix(uint64_t x) { x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33; return x; }
/* a keyed bijection of 0..S-1: a 4-round Feistel network on the smallest even number of bits that holds S, walked
   until it lands inside 0..S-1 (cycle walking keeps it one-to-one). index -> its place in the shuffled list. */
static uint64_t shuffle(uint64_t i, uint64_t S, uint64_t seed) {
    if (S <= 1) return 0;
    int bits = 2; while (bits < 62 && ((uint64_t)1 << bits) < S) bits += 2;
    int hb = bits / 2; uint64_t mask = ((uint64_t)1 << hb) - 1, x = i % S;
    do {
        uint64_t L = x >> hb, R = x & mask;
        for (int r = 0; r < 4; r++) { uint64_t t = L ^ (mix(R ^ mix(seed + (uint64_t)r * 0x9e3779b97f4a7c15ULL)) & mask); L = R; R = t; }
        x = (L << hb) | R;
    } while (x >= S);
    return x;
}

int fk_build_ex(Fk *F, const char *style, int count, long index, uint64_t set_seed, char *labels, int lablen) {
    const FkStyle *S = NULL; int built = 0;
    if (labels && lablen > 0) labels[0] = 0;
    for (int k = 0; k < FK_NSTYLES; k++) if (!strcmp(FK_STYLES[k].name, style)) S = &FK_STYLES[k];
    if (!S) return 0;
    size_t N = (size_t)F->n * F->n;
    if (S->ndna) {          /* rule: the always-on ground character covers patches (about 25-35% of the ground), never wall to wall */
        uint8_t *keep = (uint8_t *)malloc(N), *region = (uint8_t *)malloc(N);
        if (keep && region) {
            memcpy(keep, F->free, N);
            size_t mk = fk_scratch_mark(F); double *nz = fk_noise(F, 9, 1.0, 2); uint8_t *al = fk_mask(F); int ca = 0;
            for (size_t q = 0; q < N; q++) { al[q] = F->allow[q]; ca += al[q]; }
            double *buf = (double *)fk_alloc(F, sizeof(double) * (size_t)(ca + 1)); int c = 0; for (size_t q = 0; q < N; q++) if (al[q]) buf[c++] = nz[q];
            double cut = 0; if (c) { int k = (int)(c * fk_uniform(F, 0.65, 0.75)); if (k >= c) k = c - 1;          /* this share of the ground stays plain */
                qsort(buf, (size_t)c, sizeof(double), cmpd); cut = buf[k]; }
            for (size_t q = 0; q < N; q++) { region[q] = al[q] && nz[q] > cut; F->free[q] = keep[q] && region[q]; }
            fk_scratch_reset(F, mk);
            for (int k = 0; k < S->ndna; k++) {
                if (!S->dna[k]) continue;
                const FkDetail *d = fk_find_detail(S->dna[k]); if (!d) continue;
                size_t m2 = fk_scratch_mark(F), Nn = N; double *h0 = (double *)fk_alloc(F, sizeof(double) * Nn); memcpy(h0, F->h, sizeof(double) * Nn);
                const char *r = d->fn(F);
                {   /* nothing outside the patches; inside, the change fades in over the last 1 mm (no hard step at a patch edge) */
                    double *ed = fk_edt(F, region, NULL);
                    for (size_t q = 0; q < N; q++) { double t = region[q] ? fmin(1.0, ed[q] / 1.0) : 0.0; t = t * t * (3 - 2 * t); F->h[q] = h0[q] + (F->h[q] - h0[q]) * t; }
                }
                fk_scratch_reset(F, m2);
                if (r) { addlab(labels, lablen, r); built++; }
            }
            for (size_t q = 0; q < N; q++) F->free[q] = keep[q] && (F->free[q] || !region[q]);          /* the rest of the ground stays open */
        }
        free(keep); free(region);
    }
    int maj[64], mnr[64], M = 0, m = 0, n = S->nsig < 64 ? S->nsig : 64;
    for (int k = 0; k < n; k++) { if (S->sig[k].major) maj[M++] = k; else mnr[m++] = k; }
    int klo, khi; ladder(F->R, &klo, &khi);          /* supporting details by size (the main feature comes on top) */
    if (count > 0) klo = khi = count - 1 < 0 ? 0 : count - 1;
    if (khi > m) khi = m; if (klo > khi) klo = khi;
    int pick_major = -1, pick[16], kmin = 0;
    if (index >= 0 && M > 0) {
        uint64_t Ck = 0; for (int k = klo; k <= khi; k++) Ck += choose(m, k);
        uint64_t Stot = (uint64_t)M * (Ck ? Ck : 1), r = shuffle((uint64_t)index, Stot, set_seed);
        pick_major = (int)(r % M); r /= M;
        for (int k = klo; k <= khi; k++) { uint64_t c = choose(m, k); if (r < c || k == khi) { kmin = k; if (r >= c) r %= c ? c : 1; break; } r -= c; }
        if (kmin > 16) kmin = 16;
        unrank(r, m, kmin, pick);
    } else {
        double w[64];
        if (M) { for (int k = 0; k < M; k++) w[k] = S->sig[maj[k]].w; pick_major = fk_pick_weighted(F, w, M); }
        kmin = fk_int(F, klo, khi + 1); if (kmin > 16) kmin = 16;
        for (int k = 0; k < m; k++) w[k] = S->sig[mnr[k]].w;
        for (int t = 0; t < kmin; t++) { int i = fk_pick_weighted(F, w, m); pick[t] = i; w[i] = 0; double s = 0; for (int k = 0; k < m; k++) s += w[k]; if (s <= 0) { kmin = t + 1; break; } }
    }
    /* the main feature first (it needs the room); if it finds none, the next main feature in the list */
    uint64_t fb = mix((uint64_t)(index + 1) * 0x9e3779b97f4a7c15ULL ^ set_seed);          /* where a stand-in comes from, per base */
    double *hb = (double *)malloc(sizeof(double) * N); if (hb) memcpy(hb, F->h, sizeof(double) * N);
    /* rule: one axis per base (paths, paving, plates, grates line up with it) and one downhill side (water collects there) */
    F->axis = fk_uniform(F, 0, M_PI); double down = fk_uniform(F, 0, 2 * M_PI);
    /* rule: the main feature sits off-centre (0.3-0.65 of the radius out), clear of the middle where the miniature stands */
    uint8_t *focus = NULL;
    if (F->R >= 13) { focus = (uint8_t *)malloc(N); if (focus) for (size_t q = 0; q < N; q++) { double r = hypot(fk_x(F, (int)(q % F->n)), fk_y(F, (int)(q / F->n))); focus[q] = F->allow[q] && r > 0.3 * F->R && r < 0.65 * F->R; } }
    F->bias = focus;
    if (pick_major >= 0) for (int t = 0; t < M; t++) {
        int i = t == 0 ? pick_major : (int)((pick_major + 1 + mix(fb + (uint64_t)t) % (uint64_t)(M > 1 ? M - 1 : 1)) % M);
        const char *r = fk_run_sig(F, &S->sig[maj[i]]);
        if (r) { addlab(labels, lablen, r); built++; break; }
    }
    F->bias = NULL; free(focus);
    int ringed = 0;
    /* rule: supporting details go round the main feature: a ring 1.5 mm to max(7 mm, 0.4 R) out from what it changed;
       growth (moss, roots, litter) and wear (prints, ruts) hug its edge (0.5-2.5 mm); water goes to the downhill side;
       on bases of 40 mm and up the last one is a quieter echo on the opposite side */
    uint8_t *bias = NULL, *edge = NULL, *downm = NULL, *echo = NULL;
    double mcx = 0, mcy = 0;
    if (hb) {
        size_t mk = fk_scratch_mark(F); uint8_t *outside = fk_mask(F); int any = 0;
        for (size_t q = 0; q < N; q++) { outside[q] = !(fabs(F->h[q] - hb[q]) > 0.05); any += !outside[q]; }
        if (any) {
            double *d = fk_edt(F, outside, NULL); bias = (uint8_t *)malloc(N);
            double outer = fmax(7.0, 0.4 * F->R); edge = (uint8_t *)malloc(N); double sx = 0, sy = 0; int sc = 0;
            for (size_t q = 0; q < N; q++) if (!outside[q]) { sx += fk_x(F, (int)(q % F->n)); sy += fk_y(F, (int)(q / F->n)); sc++; }
            if (sc) { mcx = sx / sc; mcy = sy / sc; }
            if (bias) for (size_t q = 0; q < N; q++) bias[q] = d[q] > 1.5 && d[q] < outer && F->allow[q];
            if (edge) for (size_t q = 0; q < N; q++) edge[q] = d[q] > 0.5 && d[q] < 2.5 && F->allow[q];
        }
        fk_scratch_reset(F, mk);
    }
    F->bias = bias;
    downm = (uint8_t *)malloc(N);
    if (downm) for (size_t q = 0; q < N; q++) downm[q] = F->allow[q] && fk_x(F, (int)(q % F->n)) * cos(down) + fk_y(F, (int)(q / F->n)) * sin(down) > 0.25 * F->R;
    if (F->R >= 20) {
        double ma = atan2(-mcy, -mcx); echo = (uint8_t *)malloc(N);
        if (echo) for (size_t q = 0; q < N; q++) { double x = fk_x(F, (int)(q % F->n)), y = fk_y(F, (int)(q / F->n)), r = hypot(x, y), da = fabs(remainder(atan2(y, x) - ma, 2 * M_PI));
            echo[q] = F->allow[q] && r > 0.5 * F->R && r < 0.8 * F->R && da < M_PI / 3; }
    }
    ringed = has_word(labels ? labels : "", RINGY);
    double cap = F->R < 30 ? 0.9 : 1e9;          /* rule: on bases under 60 mm, supporting details stay low (+-0.9 mm): one loud feature only */
    double *hs = (double *)malloc(sizeof(double) * N);
    /* then the supporting details; one that finds no room hands over to the next unused one */
    int used[64] = { 0 }; for (int t = 0; t < kmin; t++) used[pick[t]] = 1;
    /* rule: coverage. Stop adding supporting details once about 65% of the ground has detail; if a base is still under
       about 15%, add up to two more (picked per base, so the set's combinations stay apart) */
    int extra_add = 0;
    for (int t = 0; t < kmin + extra_add; t++) {
        if (hb) { int ch = 0, al = 0; for (size_t q = 0; q < N; q++) if (F->allow[q]) { al++; ch += fabs(F->h[q]) > 0.05; } double cov = al ? (double)ch / al : 0;
            if (cov > 0.55 && t >= klo) break;          /* rule: leave bare ground: stop at 55% (never below the planned number) */
            if (F->R >= 39 && t == kmin + extra_add - 1 && cov < 0.15 && extra_add < 2 && t + 1 < 16) { int z = 0, i; do { i = (int)(mix(fb + 31337u * (uint64_t)(extra_add + 1) + (uint64_t)z) % (uint64_t)(m ? m : 1)); z++; } while (used[i] && z < 4 * m); if (!used[i]) { used[i] = 1; pick[kmin + extra_add] = i; extra_add++; } } }
        if (t >= kmin + extra_add) break;
        int i = pick[t];
        for (int tries = 0; tries < m; tries++) {
            const char *nm = signame(&S->sig[mnr[i]]), *r = NULL;
            int ringy = has_word(nm, RINGY);
            if (!(ringy && ringed)) {          /* rule: one ring or circle per base */
                F->bias = has_word(nm, WATER) && downm ? downm : (has_word(nm, GROWTH) || has_word(nm, WEAR)) && edge ? edge
                        : (echo && t == kmin + extra_add - 1 && t > 0) ? echo : bias;
                if (hs) memcpy(hs, F->h, sizeof(double) * N);
                r = fk_run_sig(F, &S->sig[mnr[i]]);
                if (r && hs && cap < 1e8) for (size_t q = 0; q < N; q++) { double dz = F->h[q] - hs[q]; if (dz > cap) F->h[q] = hs[q] + cap; else if (dz < -cap) F->h[q] = hs[q] - cap; }
            }
            if (r) { addlab(labels, lablen, r); built++; if (ringy) ringed = 1; break; }
            {   int z = 0; do { i = (int)(mix(fb + 977u * (uint64_t)(t * 64 + tries) + (uint64_t)z) % (uint64_t)m); z++; } while (used[i] && z < 4 * m); }
            used[i] = 1;
        }
    }
    F->bias = NULL; free(bias); free(hb); free(edge); free(downm); free(echo); free(hs);
    /* rule: every base gets its style's ground over all the open floor, laid around the details */
    if (!fk_skip_ground && fk_ground_mix >= 0.999) fk_ground(F, style, 0.6);          /* bbb_kit "floor_detail_mix" 1 */
    else if (!fk_skip_ground && fk_ground_mix > 0) {          /* bbb_kit "floor_detail_mix" t: the ground on a share t of the open floor,
                                                                in soft noise patches; the rest keeps its height exactly, so the kit's grain still textures it */
        size_t N = (size_t)F->n * F->n, mk = fk_scratch_mark(F), na = 0;
        double *h0 = fk_field(F, 0); memcpy(h0, F->h, sizeof(double) * N);
        fk_ground(F, style, 0.6);
        double *nz = fk_noise(F, fmax(4.0, F->R * 0.45), 1.0, 3), *vals = (double *)fk_alloc(F, sizeof(double) * (N + 1));
        for (size_t q = 0; q < N; q++) if (F->allow[q]) vals[na++] = nz[q];
        if (na) {
            qsort(vals, na, sizeof(double), cmp_dbl);
            double vt = vals[(size_t)(fk_ground_mix * (double)(na - 1))], band = 0.06;          /* the patches' edge: a soft fade */
            for (size_t q = 0; q < N; q++) {
                double u = (vt - nz[q]) / band * 0.5 + 0.5, w = u <= 0 ? 0 : u >= 1 ? 1 : u * u * (3 - 2 * u);
                F->h[q] = w == 1 ? F->h[q] : w == 0 ? h0[q] : h0[q] + (F->h[q] - h0[q]) * w;
            }
        }
        fk_scratch_reset(F, mk);
    }
    return built;
}
_Thread_local int fk_skip_ground;          /* set by the host for each base, on the thread that builds it */
_Thread_local double fk_ground_mix = 1.0;          /* the share of the open floor that gets floorkit's ground (1: all, as v4) */
int fk_build(Fk *F, const char *style, int count, char *labels, int lablen) { return fk_build_ex(F, style, count, -1, 0, labels, lablen); }

/* how many different combinations a style has on a floor of half-width R (for reports) */
double fk_combinations(const char *style, double R) {
    for (int s = 0; s < FK_NSTYLES; s++) if (!strcmp(FK_STYLES[s].name, style)) {
        int M = 0, m = 0; for (int k = 0; k < FK_STYLES[s].nsig; k++) { if (FK_STYLES[s].sig[k].major) M++; else m++; }
        int klo, khi; ladder(R, &klo, &khi); double c = 0;
        for (int k = klo; k <= khi; k++) c += (double)choose(m, k);
        return M * c;
    }
    return 0;
}
