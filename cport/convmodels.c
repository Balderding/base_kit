/* convmodels.c: bbb_kit.exe --tool convertmodels (2026-12-02), work\models_sheet\prep.py in C: the last Python step in
   bringing new models into the kit. For each pick (a TSV, below) it
     1. checks the pick's inbox folder exactly as --tool importmodels does (kittools.c kt_import_checks); one rejected
        folder and nothing is written;
     2. loads the folder's model as prep.py's trimesh.load(force="scene", process=False) + dump(concatenate=True) gave it
        (models.c mdl_trimesh_load: trimesh's OBJ and GLB loading copied; the first .obj in the folder, else the first .glb,
        in the folder's listing order as os.listdir gives it);
     3. makes it real size in metres: shifted to 0, its largest side scaled to the pick's size;
     4. thins it to max_tris triangles at most by vertex clustering (prep.py's cluster(): a grid of `cells` cells along
        the largest side, 400 first, then 80 % of that while too many and cells >= 24; each cell's vertices averaged in
        their order, faces that collapse or repeat dropped, the first of each kept);
     5. writes a plain OBJ (v + f, 5 decimals, "\n" ends) <out>\obj\<file>.obj and keeps the folder's SOURCE*, LICENSE*,
        LICENCE* and pixelhunter_manifest.tsv in <out>\src\<file>\;
     6. writes the model-table rows for bld_sd_models.c (rows.txt; 6 mm a metre classic as the table has them, the kit
        makes them true x3), the files for gui\used_models.json (rels.txt) and the real-size lines for features.c's
        SDR_BUILTIN (sizes.txt).
   A file name two picks share is made once (from the first; the later rows use it), as prep.py did.
   The picks TSV (a header line, tab-separated; '#' lines skipped):
     style  folder  file  size_m  kind  class  [name]
   folder: the model's folder in the inbox (e.g. obelis\obelisk); file: the OBJ's name, without .obj; size_m: the
   largest side in metres; kind, class: the row's material kind and class (debris rows get the 0.3 sink); name: the
   row's model name without m_ (default: file).
   --sheet <folder>: also pictures, each model of that folder (<file>.obj, e.g. the earlier conversion) beside the one
   made now, drawn by the kit's own model-preview shot (shot.c, as --job models draws them), into <out>\sheet_<n>.png.
   bbb_kit.exe --tool convertmodels --inbox <folder> --picks <tsv> --out <folder> [--words <folder>] [--pack <name>]
                [--date YYYY-MM-DD] [--max-tris <n>] [--sheet <folder>]
   Exit 0 all made; 1 a pick rejected or a model not made; 2 usage or unreadable input. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include "models.h"
#include "shot.h"
#include "draw2d.h"

int kt_import_checks(const char *inbox, const char *words_dir, int n, const char *const *rels, int *verdict, char **why, char **style, char **model);          /* kittools.c */

static void say(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); fflush(stdout); }
static wchar_t *cm_wide(const char *s) { int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0); wchar_t *w = malloc(sizeof(wchar_t) * (size_t)(n > 0 ? n : 1)); if (w) { if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n); else w[0] = 0; } return w; }
static char *cm_narrow(const wchar_t *w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL); char *s = malloc((size_t)(n > 0 ? n : 1)); if (s) { if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL); else s[0] = 0; } return s; }
static unsigned char *cm_read(const char *path, size_t *n) {
    wchar_t *w = cm_wide(path); FILE *f = w ? _wfopen(w, L"rb") : NULL; long k; unsigned char *b; free(w);
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); k = ftell(f); fseek(f, 0, SEEK_SET);
    b = k >= 0 ? malloc((size_t)k + 1) : NULL;
    if (!b || fread(b, 1, (size_t)k, f) != (size_t)k) { fclose(f); free(b); return NULL; }
    fclose(f); b[k] = 0; *n = (size_t)k; return b;
}
static int cm_write(const char *path, const void *d, size_t n) {
    wchar_t *w = cm_wide(path); FILE *f = w ? _wfopen(w, L"wb") : NULL; int ok; free(w);
    if (!f) return 0;
    ok = fwrite(d, 1, n, f) == n; if (fclose(f)) ok = 0; return ok;
}
static int cm_exists(const char *path) { wchar_t *w = cm_wide(path); DWORD a = w ? GetFileAttributesW(w) : INVALID_FILE_ATTRIBUTES; free(w); return a != INVALID_FILE_ATTRIBUTES; }
static void cm_mkdirs(const char *path) {
    char t[MAX_PATH * 3]; size_t i; snprintf(t, sizeof t, "%s", path);
    for (i = 3; t[i]; i++) if (t[i] == '\\' || t[i] == '/') { char c = t[i]; wchar_t *w; t[i] = 0; w = cm_wide(t); CreateDirectoryW(w, NULL); free(w); t[i] = c; }
    { wchar_t *w = cm_wide(t); CreateDirectoryW(w, NULL); free(w); }
}
static int cm_copy(const char *from, const char *to) { wchar_t *a = cm_wide(from), *b = cm_wide(to); int ok = a && b && CopyFileW(a, b, FALSE); free(a); free(b); return ok; }

/* a growing text */
typedef struct { char *s; size_t n, cap; } CmBuf;
static void cb_add(CmBuf *b, const char *d, size_t n) {
    if (b->n + n + 1 > b->cap) { size_t c = b->cap ? b->cap : 4096; while (c < b->n + n + 1) c *= 2; b->s = realloc(b->s, c); b->cap = c; }
    memcpy(b->s + b->n, d, n); b->n += n; b->s[b->n] = 0;
}
static void cb_fmt(CmBuf *b, const char *fmt, ...) { char t[4096]; va_list a; int k; va_start(a, fmt); k = vsnprintf(t, sizeof t, fmt, a); va_end(a); if (k > 0) cb_add(b, t, (size_t)(k < (int)sizeof t ? k : (int)sizeof t - 1)); }

/* f"{x:.5f}" exactly as Python writes it: the binary value rounded to 5 decimals, ties to even (no reliance on the C
   runtime's printf rounding) */
static void cm_f5(CmBuf *b, double x) {
    uint64_t bits, m; int neg, ex, e; char t[64];
    memcpy(&bits, &x, 8); neg = (int)(bits >> 63); ex = (int)((bits >> 52) & 0x7ff); m = bits & ((1ULL << 52) - 1);
    if (ex == 0x7ff || fabs(x) >= 1e12) { snprintf(t, sizeof t, "%.5f", x); cb_add(b, t, strlen(t)); return; }          /* never met: models are metres */
    if (ex == 0) ex = 1; else m |= 1ULL << 52;
    e = ex - 1075;          /* |x| = m * 2^e */
    {   unsigned __int128 N = (unsigned __int128)m * 100000u, Q;
        if (e >= 0) Q = N << e;
        else if (-e >= 127) Q = 0;
        else { int s = -e; unsigned __int128 R, half; Q = N >> s; R = N - (Q << s); half = (unsigned __int128)1 << (s - 1); if (R > half || (R == half && (Q & 1))) Q += 1; }
        {   unsigned long long q = (unsigned long long)Q; snprintf(t, sizeof t, "%s%llu.%05llu", neg ? "-" : "", q / 100000ULL, q % 100000ULL); cb_add(b, t, strlen(t)); }
    }
}

/* ---------------------------------------------------------------- prep.py's cluster(V, F, cells) */
typedef struct { const int64_t *key; int64_t i; } CmKey;
static int cmp_key3(const void *a, const void *b) {
    const CmKey *x = (const CmKey *)a, *y = (const CmKey *)b; int k;
    for (k = 0; k < 3; k++) if (x->key[k] != y->key[k]) return x->key[k] < y->key[k] ? -1 : 1;
    return x->i < y->i ? -1 : x->i > y->i;
}
/* V: nv x 3, F: nf x 3. Out: the clustered vertices (only those the kept faces use, by cell order) and faces. 1 ok. */
static int cm_cluster(const double *V, int64_t nv, const int64_t *F, int64_t nf, int cells, double **oV, int64_t *onv, int64_t **oF, int64_t *onf) {
    double lo[3], hi[3], ext = 0, g; int64_t i, k, ng = 0, nk = 0, nu = 0; int64_t *key = malloc(sizeof(int64_t) * 3 * (size_t)(nv ? nv : 1)), *inv = malloc(sizeof(int64_t) * (size_t)(nv ? nv : 1));
    CmKey *ord = malloc(sizeof(CmKey) * (size_t)(nv > nf ? (nv ? nv : 1) : (nf ? nf : 1))); int64_t *cnt, *NF, *remap, *srt; double *S; unsigned char *keep;
    if (!key || !inv || !ord) { free(key); free(inv); free(ord); return 0; }
    for (k = 0; k < 3; k++) { lo[k] = V[k]; hi[k] = V[k]; }
    for (i = 1; i < nv; i++) for (k = 0; k < 3; k++) { double v = V[3 * i + k]; if (v < lo[k]) lo[k] = v; if (v > hi[k]) hi[k] = v; }          /* V.min(0), V.max(0) */
    for (k = 0; k < 3; k++) if (hi[k] - lo[k] > ext) ext = hi[k] - lo[k];          /* (V.max(0) - lo).max() */
    g = ext / (double)cells;
    for (i = 0; i < nv; i++) for (k = 0; k < 3; k++) key[3 * i + k] = (int64_t)floor((V[3 * i + k] - lo[k]) / g);          /* np.floor((V - lo) / g).astype(int64) */
    /* np.unique(key, axis=0, return_inverse=True): the cells in row order (x, then y, then z), each vertex's cell */
    for (i = 0; i < nv; i++) { ord[i].key = key + 3 * i; ord[i].i = i; }
    qsort(ord, (size_t)nv, sizeof *ord, cmp_key3);
    for (i = 0; i < nv; i++) { if (i && memcmp(ord[i].key, ord[i - 1].key, 3 * sizeof(int64_t))) ng++; inv[ord[i].i] = ng; }
    ng = nv ? ng + 1 : 0;
    /* cnt = bincount(inv); NV[:, k] = bincount(inv, V[:, k]) / cnt: summed in vertex order */
    cnt = calloc((size_t)(ng ? ng : 1), sizeof(int64_t)); S = calloc((size_t)(ng ? ng : 1) * 3, sizeof(double));
    for (i = 0; i < nv; i++) { cnt[inv[i]]++; for (k = 0; k < 3; k++) S[3 * inv[i] + k] += V[3 * i + k]; }
    for (i = 0; i < ng; i++) for (k = 0; k < 3; k++) S[3 * i + k] = S[3 * i + k] / (double)cnt[i];
    /* NF = inv[F]; faces with two corners in one cell dropped; of faces with the same three cells, the first kept */
    NF = malloc(sizeof(int64_t) * 3 * (size_t)(nf ? nf : 1)); srt = malloc(sizeof(int64_t) * 3 * (size_t)(nf ? nf : 1)); keep = calloc((size_t)(nf ? nf : 1), 1);
    for (i = 0; i < nf; i++) {
        int64_t a = inv[F[3 * i]], b = inv[F[3 * i + 1]], c = inv[F[3 * i + 2]], t;
        if (a == b || b == c || a == c) continue;
        NF[3 * nk] = a; NF[3 * nk + 1] = b; NF[3 * nk + 2] = c;
        if (a > b) { t = a; a = b; b = t; } if (b > c) { t = b; b = c; c = t; } if (a > b) { t = a; a = b; b = t; }
        srt[3 * nk] = a; srt[3 * nk + 1] = b; srt[3 * nk + 2] = c; nk++;
    }
    for (i = 0; i < nk; i++) { ord[i].key = srt + 3 * i; ord[i].i = i; }
    qsort(ord, (size_t)nk, sizeof *ord, cmp_key3);          /* ties by position: the first of each */
    for (i = 0; i < nk; i++) if (!i || memcmp(ord[i].key, ord[i - 1].key, 3 * sizeof(int64_t))) keep[ord[i].i] = 1;
    /* used = np.unique(NF): the cells the kept faces use, in cell order, renumbered from 0 */
    remap = malloc(sizeof(int64_t) * (size_t)(ng ? ng : 1)); for (i = 0; i < ng; i++) remap[i] = -1;
    for (i = 0; i < nk; i++) if (keep[i]) for (k = 0; k < 3; k++) remap[NF[3 * i + k]] = 0;
    *oV = malloc(sizeof(double) * 3 * (size_t)(ng ? ng : 1));
    for (i = 0; i < ng; i++) if (remap[i] == 0) { remap[i] = nu; for (k = 0; k < 3; k++) (*oV)[3 * nu + k] = S[3 * i + k]; nu++; }
    *oF = malloc(sizeof(int64_t) * 3 * (size_t)(nk ? nk : 1)); *onf = 0;
    for (i = 0; i < nk; i++) if (keep[i]) { for (k = 0; k < 3; k++) (*oF)[3 * *onf + k] = remap[NF[3 * i + k]]; (*onf)++; }
    *onv = nu;
    free(key); free(inv); free(ord); free(cnt); free(S); free(NF); free(srt); free(keep); free(remap);
    return 1;
}

/* the first .obj in the folder's listing (FindFirstFile order, as os.listdir), else the first .glb; 1 found */
static int cm_model_file(const char *dir, char *name, size_t cap) {
    char pat[MAX_PATH * 3], glb[MAX_PATH] = ""; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w; int found = 0;
    snprintf(pat, sizeof pat, "%s\\*", dir); w = cm_wide(pat); h = FindFirstFileW(w, &fd); free(w);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do { char *nm = cm_narrow(fd.cFileName); size_t k = strlen(nm);
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && k > 4) {
            if (!_stricmp(nm + k - 4, ".obj")) { snprintf(name, cap, "%s", nm); found = 1; }
            else if (!_stricmp(nm + k - 4, ".glb") && !glb[0]) snprintf(glb, sizeof glb, "%s", nm);
        }
        free(nm);
    } while (!found && FindNextFileW(h, &fd));
    FindClose(h);
    if (!found && glb[0]) { snprintf(name, cap, "%s", glb); found = 1; }
    return found;
}
/* the folder's SOURCE*, LICENSE*, LICENCE* files and its manifest into dst; the count copied, -1 a copy failed */
static int cm_keep_src(const char *dir, const char *dst) {
    char pat[MAX_PATH * 3]; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w; int n = 0;
    snprintf(pat, sizeof pat, "%s\\*", dir); w = cm_wide(pat); h = FindFirstFileW(w, &fd); free(w);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do { char *nm = cm_narrow(fd.cFileName);
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (!_strnicmp(nm, "SOURCE", 6) || !_strnicmp(nm, "LICENSE", 7) || !_strnicmp(nm, "LICENCE", 7) || !_stricmp(nm, "pixelhunter_manifest.tsv"))) {
            char a[MAX_PATH * 3], b[MAX_PATH * 3]; snprintf(a, sizeof a, "%s\\%s", dir, nm); snprintf(b, sizeof b, "%s\\%s", dst, nm);
            if (cm_copy(a, b)) n++; else n = -1000000;
        }
        free(nm);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n < 0 ? -1 : n;
}

/* ---------------------------------------------------------------- the picks */
typedef struct { char style[64], folder[MAX_PATH], file[128], name[128], kind[64], cls[64], size_txt[32]; double size; int chk; } CmPick;
typedef struct { char file[128]; int ok; int64_t t0, nv, nf; double size; } CmDone;
static int cm_word(const char *s) { if (!*s) return 0; for (; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '_' || *s == '-')) return 0; return 1; }
static int cm_picks(const char *path, CmPick **out) {
    size_t n; char *t = (char *)cm_read(path, &n), *l, *e; int np = 0, cap = 0, col[7], hdr = 0, line = 0, i, bad = 0;
    static const char *COLS[7] = { "style", "folder", "file", "size_m", "kind", "class", "name" };
    *out = NULL;
    if (!t) { say("convertmodels: cannot read the picks %s\n", path); return -1; }
    for (i = 0; i < 7; i++) col[i] = -1;
    for (l = t; l && *l; l = e) {
        char *c[16]; int nc = 0; size_t k;
        e = strchr(l, '\n'); if (e) *e++ = 0;
        line++; k = strlen(l); if (k && l[k - 1] == '\r') l[--k] = 0;
        if (!k || l[0] == '#') continue;
        for (c[nc++] = l; nc < 16; ) { char *tb = strchr(c[nc - 1], '\t'); if (!tb) break; *tb = 0; c[nc++] = tb + 1; }
        if (!hdr) { int j; for (j = 0; j < nc; j++) for (i = 0; i < 7; i++) if (!strcmp(c[j], COLS[i])) col[i] = j;
            for (i = 0; i < 6; i++) if (col[i] < 0) { say("convertmodels: the picks have no %s column (header: style folder file size_m kind class [name])\n", COLS[i]); free(t); return -1; }
            hdr = 1; continue; }
        {   CmPick p; char *q; memset(&p, 0, sizeof p);
            #define CM_CELL(i) (col[i] >= 0 && col[i] < nc ? c[col[i]] : "")
            snprintf(p.style, sizeof p.style, "%s", CM_CELL(0)); snprintf(p.folder, sizeof p.folder, "%s", CM_CELL(1)); snprintf(p.file, sizeof p.file, "%s", CM_CELL(2));
            snprintf(p.size_txt, sizeof p.size_txt, "%s", CM_CELL(3)); snprintf(p.kind, sizeof p.kind, "%s", CM_CELL(4)); snprintf(p.cls, sizeof p.cls, "%s", CM_CELL(5));
            snprintf(p.name, sizeof p.name, "%s", *CM_CELL(6) ? CM_CELL(6) : p.file);
            #undef CM_CELL
            for (q = p.folder; *q; q++) if (*q == '/') *q = '\\';
            p.size = strtod(p.size_txt, &q);
            if (*q || !(p.size > 0) || !cm_word(p.style) || !cm_word(p.file) || !cm_word(p.name) || !cm_word(p.kind) || !cm_word(p.cls) || !p.folder[0] || strstr(p.folder, "..") || p.folder[0] == '\\' || strchr(p.folder, ':')) {
                say("convertmodels: picks line %d is not style, folder (in the inbox), file, size in metres, kind, class [, name]\n", line); bad = 1; continue; }
            if (np == cap) { cap = cap ? cap * 2 : 64; *out = realloc(*out, sizeof(CmPick) * (size_t)cap); }
            (*out)[np++] = p;
        }
    }
    free(t);
    return bad ? -1 : np;
}

/* ---------------------------------------------------------------- the picture sheet (--sheet) */
/* one model (metres, y up) as --job models draws it: z up (x, -z, y), true size (18 mm a metre), on a square of ground */
static unsigned char *cm_shot(const double *V, int64_t nv, const int64_t *F, int64_t nf, double real_m, char *err, size_t errn) {
    double lo[3] = { 1e300, 1e300, 1e300 }, hi[3] = { -1e300, -1e300, -1e300 }, longest, s, gr, *v; int *f, k, n, b0 = (int)nv, t0 = (int)nf, nvv = (int)nv + 8, ntt = (int)nf + 12;
    static const int BF[12][3] = { { 0, 2, 1 }, { 0, 3, 2 }, { 4, 5, 6 }, { 4, 6, 7 }, { 0, 1, 5 }, { 0, 5, 4 }, { 1, 2, 6 }, { 1, 6, 5 }, { 2, 3, 7 }, { 2, 7, 6 }, { 3, 0, 4 }, { 3, 4, 7 } };
    unsigned char *rgb; char dev[160]; const char *e = getenv("KIT_GPU"); int mode = e && !strcmp(e, "0") ? 2 : 1;
    v = malloc(sizeof(double) * 3 * (size_t)nvv); f = malloc(sizeof(int) * 3 * (size_t)ntt); rgb = malloc(320 * 320 * 3);
    if (!v || !f || !rgb) { free(v); free(f); free(rgb); snprintf(err, errn, "out of memory"); return NULL; }
    for (k = 0; k < (int)nv; k++) { v[3 * k] = V[3 * k]; v[3 * k + 1] = -V[3 * k + 2]; v[3 * k + 2] = V[3 * k + 1]; }
    for (k = 0; k < (int)nv; k++) for (n = 0; n < 3; n++) { if (v[3 * k + n] < lo[n]) lo[n] = v[3 * k + n]; if (v[3 * k + n] > hi[n]) hi[n] = v[3 * k + n]; }
    longest = fmax(hi[0] - lo[0], fmax(hi[1] - lo[1], hi[2] - lo[2])); if (!(longest > 0)) longest = 1;
    s = real_m * 18.0 / longest; gr = 0.75 * fmax(fmax(hi[0] - lo[0], hi[1] - lo[1]), (hi[2] - lo[2]) * 1.3) * s + 1.0;
    for (k = 0; k < (int)nv; k++) { v[3 * k] = (v[3 * k] - (lo[0] + hi[0]) / 2) * s; v[3 * k + 1] = (v[3 * k + 1] - (lo[1] + hi[1]) / 2) * s; v[3 * k + 2] = (v[3 * k + 2] - lo[2]) * s; }
    for (k = 0; k < 3 * (int)nf; k++) f[k] = (int)F[k];
    for (k = 0; k < 8; k++) { v[3 * (b0 + k)] = (k % 4 == 1 || k % 4 == 2) ? gr : -gr; v[3 * (b0 + k) + 1] = (k % 4 >= 2) ? gr : -gr; v[3 * (b0 + k) + 2] = k < 4 ? -1.0 : -0.02; }
    for (k = 0; k < 12; k++) for (n = 0; n < 3; n++) f[3 * (t0 + k) + n] = b0 + BF[k][n];
    if (!shot_render(v, nvv, f, ntt, 320, 320, 30, -60, mode, rgb, dev, sizeof dev, err, (int)errn)) { free(rgb); rgb = NULL; }
    free(v); free(f);
    return rgb;
}
typedef struct { char label[200]; unsigned char *a, *b; } CmCell;
static int cm_sheet_write(const char *path, CmCell *C, int nc) {
    enum { T = 320, COLS = 3, PAIR = 2 * T + 16, LAB = 40 };
    int rows = (nc + COLS - 1) / COLS, W = COLS * PAIR, H = (rows ? rows : 1) * (T + LAB), i, px, py, ok;
    BITMAPINFO bi; unsigned char *bits = NULL, *rgb; HDC dc = CreateCompatibleDC(NULL); HBITMAP bm; HGDIOBJ old;
    memset(&bi, 0, sizeof bi); bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0); if (!bm) { DeleteDC(dc); return 0; } old = SelectObject(dc, bm);
    for (i = 0; i < W * H; i++) { bits[i * 4] = 32; bits[i * 4 + 1] = 26; bits[i * 4 + 2] = 24; bits[i * 4 + 3] = 255; }
    SetBkMode(dc, TRANSPARENT); SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    for (i = 0; i < nc; i++) {
        int x = (i % COLS) * PAIR, y = (i / COLS) * (T + LAB), s;
        for (s = 0; s < 2; s++) { const unsigned char *im = s ? C[i].b : C[i].a; int X0 = x + s * T;
            if (im) for (py = 0; py < T; py++) for (px = 0; px < T; px++) { unsigned char *d = bits + ((size_t)(y + LAB + py) * W + X0 + px) * 4; const unsigned char *q = im + ((size_t)py * T + px) * 3; d[0] = q[2]; d[1] = q[1]; d[2] = q[0]; } }
        SetTextColor(dc, RGB(232, 220, 190)); TextOutA(dc, x + 6, y + 4, C[i].label, (int)strlen(C[i].label));
        SetTextColor(dc, RGB(200, 200, 200)); TextOutA(dc, x + 6, y + 22, "Python (earlier)", 16); TextOutA(dc, x + T + 6, y + 22, "C (convertmodels)", 17);
    }
    GdiFlush();
    rgb = malloc((size_t)W * H * 3); for (i = 0; i < W * H; i++) { rgb[i * 3] = bits[i * 4 + 2]; rgb[i * 3 + 1] = bits[i * 4 + 1]; rgb[i * 3 + 2] = bits[i * 4]; }
    ok = d2_png_write(path, rgb, W, H, 3);
    free(rgb); SelectObject(dc, old); DeleteObject(bm); DeleteDC(dc);
    return ok;
}

/* ---------------------------------------------------------------- the tool */
int convertmodels_main(int argc, char **argv, const char *kit) {
    char inbox[MAX_PATH * 3] = "", picks[MAX_PATH * 3] = "", out[MAX_PATH * 3] = "", words[MAX_PATH * 3], pack[64] = "cc0-more", date[16] = "", sheet[MAX_PATH * 3] = "", p[MAX_PATH * 3];
    int maxt = 4000, i, j, np, nf_ = 0, nd = 0, bad = 0, nrej = 0, nai = 0; CmPick *P = NULL; char **rels, **why, **sty, **mdl; int *verdict, *pick_folder; CmDone *D; CmBuf rows = { 0 }, relb = { 0 }, sizes = { 0 };
    snprintf(words, sizeof words, "%s\\work\\rel", kit);
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--inbox") && i + 1 < argc) snprintf(inbox, sizeof inbox, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--picks") && i + 1 < argc) snprintf(picks, sizeof picks, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) snprintf(out, sizeof out, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--words") && i + 1 < argc) snprintf(words, sizeof words, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--pack") && i + 1 < argc) snprintf(pack, sizeof pack, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--date") && i + 1 < argc) snprintf(date, sizeof date, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--max-tris") && i + 1 < argc) maxt = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sheet") && i + 1 < argc) snprintf(sheet, sizeof sheet, "%s", argv[++i]);
        else { say("convertmodels: unknown option %s\n", argv[i]); bad = 2; }
    }
    if (bad || !inbox[0] || !picks[0] || !out[0] || maxt < 1 || !cm_word(pack)) {
        say("bbb_kit.exe --tool convertmodels --inbox <folder> --picks <tsv> --out <folder> [--words <folder>] [--pack <name>] [--date YYYY-MM-DD] [--max-tris <n>] [--sheet <folder>]\n");
        return 2;
    }
    if (!cm_exists(inbox)) { say("convertmodels: no inbox %s\n", inbox); return 2; }
    if (!date[0]) { time_t t = time(NULL); struct tm *g = gmtime(&t); if (g) strftime(date, sizeof date, "%Y-%m-%d", g); }
    if ((np = cm_picks(picks, &P)) <= 0) { if (!np) say("convertmodels: no picks in %s\n", picks); free(P); return 2; }
    /* 1. every pick's folder checked as --tool importmodels checks it; nothing is written while one is rejected */
    rels = calloc((size_t)np, sizeof(char *)); pick_folder = calloc((size_t)np, sizeof(int));
    for (i = 0; i < np; i++) { for (j = 0; j < nf_ && _stricmp(rels[j], P[i].folder); j++) {} if (j == nf_) rels[nf_++] = P[i].folder; pick_folder[i] = j; }
    verdict = calloc((size_t)nf_, sizeof(int)); why = calloc((size_t)nf_, sizeof(char *)); sty = calloc((size_t)nf_, sizeof(char *)); mdl = calloc((size_t)nf_, sizeof(char *));
    if (kt_import_checks(inbox, words, nf_, (const char *const *)rels, verdict, why, sty, mdl) != 0) { say("convertmodels: the importmodels checks could not run (scan patterns in %s)\n", words); return 2; }
    for (j = 0; j < nf_; j++) {
        say("check %-40s %s: %s\n", rels[j], verdict[j] == 0 ? "accepted" : verdict[j] == 1 ? "REJECTED" : "for the user", why[j]);
        if (verdict[j] == 1) nrej++; else if (verdict[j] == 2) nai++;
    }
    for (i = 0; i < np && !nrej; i++) if (strcmp(sty[pick_folder[i]], P[i].style) && sty[pick_folder[i]][0]) say("note: pick %s (%s) is for style %s, its folder says %s\n", P[i].file, P[i].folder, P[i].style, sty[pick_folder[i]]);
    if (nrej) { say("convertmodels: %d folder(s) rejected by the importmodels checks; nothing written\n", nrej); return 1; }
    /* 2. the models, a file name once */
    snprintf(p, sizeof p, "%s\\obj", out); cm_mkdirs(p); snprintf(p, sizeof p, "%s\\src", out); cm_mkdirs(p);
    D = calloc((size_t)np, sizeof(CmDone));
    for (i = 0; i < np; i++) {
        CmPick *k = &P[i]; int d; const char *nm = mdl[pick_folder[i]];
        for (d = 0; d < nd && strcmp(D[d].file, k->file); d++) {}
        if (d == nd) {
            char dir[MAX_PATH * 3], mf[MAX_PATH], path[MAX_PATH * 3]; MdlMesh M; int rc, cells = 400; int64_t t0, a, nv, nf; double lo[3], mx = 0, s; double *V; int64_t *F; double *V2 = NULL; int64_t *F2 = NULL, nv2 = 0, nf2 = 0; CmBuf ob = { 0 };
            CmDone *dn = &D[nd++]; snprintf(dn->file, sizeof dn->file, "%s", k->file); dn->size = k->size;
            snprintf(dir, sizeof dir, "%s\\%s", inbox, k->folder);
            if (!cm_model_file(dir, mf, sizeof mf)) { say("%-12s %-22s no .obj or .glb in %s\n", k->style, k->file, k->folder); bad = 1; continue; }
            snprintf(path, sizeof path, "%s\\%s", dir, mf);
            if ((rc = mdl_trimesh_load(path, &M)) != MDL_OK || M.nv < 1 || M.nf < 1) { say("%-12s %-22s %s could not be loaded (error %d, models.c line %d)\n", k->style, k->file, mf, rc, mdl_unsupported_line()); mdl_free(&M); bad = 1; continue; }
            V = M.v; F = M.f; nv = M.nv; nf = M.nf;
            /* V = V - V.min(0); V *= size / V.max(0).max() */
            for (a = 0; a < 3; a++) lo[a] = V[a];
            for (j = 1; j < nv; j++) for (a = 0; a < 3; a++) if (V[3 * j + a] < lo[a]) lo[a] = V[3 * j + a];
            for (j = 0; j < nv; j++) for (a = 0; a < 3; a++) { V[3 * j + a] = V[3 * j + a] - lo[a]; if (V[3 * j + a] > mx) mx = V[3 * j + a]; }
            s = k->size / mx;
            for (j = 0; j < 3 * nv; j++) V[j] *= s;
            /* thinned while too many triangles: 400 cells, then 80 % of that (cells >= 24); none small enough: the last */
            t0 = nf;
            while (nf > maxt && cells >= 24) {
                free(V2); free(F2); V2 = NULL; F2 = NULL;
                if (!cm_cluster(V, nv, F, nf, cells, &V2, &nv2, &F2, &nf2)) { say("%-12s %-22s out of memory\n", k->style, k->file); bad = 1; break; }
                if (nf2 <= maxt) break;
                cells = (int)(cells * 0.8);
            }
            if (nf > maxt && V2) { free(V); free(F); V = V2; F = F2; nv = nv2; nf = nf2; V2 = NULL; F2 = NULL; }
            free(V2); free(F2);
            for (j = 0; j < nv; j++) { cb_add(&ob, "v ", 2); cm_f5(&ob, V[3 * j]); cb_add(&ob, " ", 1); cm_f5(&ob, V[3 * j + 1]); cb_add(&ob, " ", 1); cm_f5(&ob, V[3 * j + 2]); cb_add(&ob, "\n", 1); }
            for (j = 0; j < nf; j++) cb_fmt(&ob, "f %lld %lld %lld\n", (long long)F[3 * j] + 1, (long long)F[3 * j + 1] + 1, (long long)F[3 * j + 2] + 1);
            snprintf(path, sizeof path, "%s\\obj\\%s.obj", out, k->file);
            if (!cm_write(path, ob.s ? ob.s : "", ob.n)) { say("%-12s %-22s cannot write %s\n", k->style, k->file, path); bad = 1; }
            else {
                char sd[MAX_PATH * 3]; int nk; snprintf(sd, sizeof sd, "%s\\src\\%s", out, k->file); cm_mkdirs(sd);
                nk = cm_keep_src(dir, sd);
                if (nk < 2) { say("%-12s %-22s its SOURCE / licence / manifest could not be kept (%d files)\n", k->style, k->file, nk); bad = 1; }
                else { dn->ok = 1; dn->t0 = t0; dn->nv = nv; dn->nf = nf; cb_fmt(&relb, "%s/obj/%s.obj\n", pack, k->file); }
            }
            free(ob.s); free(V); free(F);
            if (dn->ok) say("%-12s %-22s %7lld -> %5lld tris, %6lld vertices  %s\n", k->style, k->file, (long long)t0, (long long)nf, (long long)nv, mf);
        }
        if (!D[d].ok) continue;
        {   /* the model-table row: prep.py's, at 6 mm a metre (the classic scale the table's rows use; the kit makes it true x3) */
            char red[96] = "", lname[256]; size_t q;
            if (D[d].nf != D[d].t0) snprintf(red, sizeof red, "; reduced %lld -> %lld tris", (long long)D[d].t0, (long long)D[d].nf);
            snprintf(lname, sizeof lname, "%s", nm); for (q = 0; lname[q]; q++) if (lname[q] >= 'A' && lname[q] <= 'Z') lname[q] = (char)(lname[q] + 32);
            cb_fmt(&rows, "    {\"%s\", \"m_%s\", \"%s/obj/%s.obj\", \"%s\", %g, %g, \"s\", \"%s\", 0.0, %s, 0.22, 0.0, 0, 0, {}},          /* %s, %g m (CC0, %s)%s */\n",
                   k->style, k->name, pack, k->file, k->kind, 6.0 * 0.92, 6.0 * 1.08, k->cls, !strcmp(k->cls, "debris") ? "0.3" : "0.0", lname, k->size, date, red);          /* CC0: the checks pass no other licence */
            cb_fmt(&sizes, "    \"%s\\tm_%s\\t%g\\t%g\\n\"\n", k->style, k->name, k->size, k->size * 6.0);          /* features.c SDR_BUILTIN: style, name, real m, drawn mm = real x 6 */
        }
    }
    snprintf(p, sizeof p, "%s\\rows.txt", out); if (!cm_write(p, rows.s ? rows.s : "", rows.n)) { say("convertmodels: cannot write %s\n", p); bad = 1; }
    snprintf(p, sizeof p, "%s\\rels.txt", out); if (!cm_write(p, relb.s ? relb.s : "", relb.n)) { say("convertmodels: cannot write %s\n", p); bad = 1; }
    snprintf(p, sizeof p, "%s\\sizes.txt", out); if (!cm_write(p, sizes.s ? sizes.s : "", sizes.n)) { say("convertmodels: cannot write %s\n", p); bad = 1; }
    /* 3. --sheet: the earlier conversion's model beside this one, each drawn as the Models preview draws it */
    if (sheet[0]) {
        CmCell *C = calloc((size_t)(nd ? nd : 1), sizeof(CmCell)); int nc = 0, page = 0, d;
        for (d = 0; d < nd; d++) {
            char a[MAX_PATH * 3], b[MAX_PATH * 3], err[200] = ""; MdlMesh A, B; int ra, rb;
            if (!D[d].ok) continue;
            snprintf(a, sizeof a, "%s\\%s.obj", sheet, D[d].file); snprintf(b, sizeof b, "%s\\obj\\%s.obj", out, D[d].file);
            ra = mdl_trimesh_load(a, &A); rb = mdl_trimesh_load(b, &B);
            snprintf(C[nc].label, sizeof C[nc].label, "%s  (%g m)   earlier %d v %d t   now %d v %d t", D[d].file, D[d].size, ra ? -1 : A.nv, ra ? -1 : A.nf, rb ? -1 : B.nv, rb ? -1 : B.nf);
            if (!ra) C[nc].a = cm_shot(A.v, A.nv, A.f, A.nf, D[d].size, err, sizeof err);
            if (!rb) C[nc].b = cm_shot(B.v, B.nv, B.f, B.nf, D[d].size, err, sizeof err);
            if ((!ra && !C[nc].a) || (!rb && !C[nc].b)) say("sheet: %s not drawn (%s)\n", D[d].file, err);
            mdl_free(&A); mdl_free(&B); nc++;
            if (nc == 18 || d == nd - 1) {
                char sp[MAX_PATH * 3]; snprintf(sp, sizeof sp, "%s\\sheet_%d.png", out, ++page);
                if (cm_sheet_write(sp, C, nc)) say("sheet %s: %d models\n", sp, nc); else { say("sheet %s could not be written\n", sp); bad = 1; }
                for (j = 0; j < nc; j++) { free(C[j].a); free(C[j].b); } memset(C, 0, sizeof(CmCell) * (size_t)nc); nc = 0;
            }
        }
        free(C);
    }
    {   int made = 0, d; for (d = 0; d < nd; d++) made += D[d].ok;
        say("convertmodels: %d picks, %d files made of %d, %d folders for the user (AI-made or unknown), rows.txt rels.txt sizes.txt in %s\n", np, made, nd, nai, out); }
    for (j = 0; j < nf_; j++) { free(why[j]); free(sty[j]); free(mdl[j]); }
    free(why); free(sty); free(mdl); free(verdict); free(rels); free(pick_folder); free(D); free(P); free(rows.s); free(relb.s); free(sizes.s);
    return bad ? 1 : 0;
}
