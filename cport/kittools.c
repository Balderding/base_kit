/* kittools.c (2026-11-29, the user: "drop all the python we are moving only to C" ... "convert it to C"): the kit's
   own tools, as bbb_kit.exe --tool <name> ... (one exe: Windows' rules block new exes), in place of the Python scripts
   that were in tools\ and work\rel\:
     --tool scan [--root <folder>] [files...]   every file going into the repo (git ls-files) or under a folder (an
                                                unpacked release zip), searched for the patterns the kit must never
                                                carry; prints only file names and line numbers, never the matched text;
                                                exit 1 on any hit, 2 when a pattern file is missing
     --tool statics                             shared mutable statics in the code the worker threads run (exit 1 on a new one)
     --tool release                             release\bbb_kit_<version>.zip of the last commit (HEAD) + bbb_kit.exe; runs statics first
     --tool themes [--readme]                   the theme table (printed, or written between the README's markers)
     --tool gallery                             fresh example pictures built by this exe, the README's EXAMPLES table, examples\sheet_<version>.png
   The scan's patterns are NOT in this file (a repo scan would find them here): they are read at run time from the
   git-ignored work folder: work\name_out.py (the name pattern), work\rel\scan_fixed.txt ("what<TAB>regex" lines),
   work\rel\scan_words.txt (one regex a line). --words <folder> reads the two .txt files from another folder.
   Every child process runs hidden: no window, below-normal priority; the gallery's builds on a desktop of their own.
   The kit folder is the exe's folder, or --kit <folder> / BBB_KIT. */
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <time.h>
#include "draw2d.h"
#include "kinds.h"

static char KT_KIT[MAX_PATH * 3];

/* ---------------------------------------------------------------- small helpers */
static void say(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); fflush(stdout); }
static wchar_t *wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0); wchar_t *w = malloc((size_t)(n > 0 ? n : 1) * sizeof(wchar_t));
    if (w) { if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n); else w[0] = 0; }
    return w;
}
static char *narrow(const wchar_t *w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL); char *s = malloc((size_t)(n > 0 ? n : 1));
    if (s) { if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL); else s[0] = 0; }
    return s;
}
static unsigned char *read_all(const char *path, size_t *n) {
    wchar_t *w = wide(path); FILE *f = w ? _wfopen(w, L"rb") : NULL; unsigned char *b = NULL; long sz; free(w); *n = 0;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (sz = ftell(f)) >= 0 && fseek(f, 0, SEEK_SET) == 0 && (b = malloc((size_t)sz + 1))) {
        if (fread(b, 1, (size_t)sz, f) == (size_t)sz) { b[sz] = 0; *n = (size_t)sz; } else { free(b); b = NULL; }
    }
    fclose(f); return b;
}
static int write_all(const char *path, const void *d, size_t n) {
    wchar_t *w = wide(path); FILE *f = w ? _wfopen(w, L"wb") : NULL; int ok; free(w);
    if (!f) return 0;
    ok = fwrite(d, 1, n, f) == n; if (fclose(f) != 0) ok = 0; return ok;
}
static int exists(const char *path) { wchar_t *w = wide(path); DWORD a = w ? GetFileAttributesW(w) : INVALID_FILE_ATTRIBUTES; free(w); return a != INVALID_FILE_ATTRIBUTES; }
static int64_t mtime(const char *path) {
    WIN32_FILE_ATTRIBUTE_DATA d; wchar_t *w = wide(path); int ok = w && GetFileAttributesExW(w, GetFileExInfoStandard, &d); free(w);
    return ok ? (int64_t)(((uint64_t)d.ftLastWriteTime.dwHighDateTime << 32) | d.ftLastWriteTime.dwLowDateTime) : -1;
}
static void mkdirs(const char *path) {
    char p[MAX_PATH * 3]; size_t i, n = strlen(path); if (n >= sizeof p) return; memcpy(p, path, n + 1);
    for (i = 3; i <= n; i++) if (p[i] == '\\' || p[i] == '/' || p[i] == 0) { char c = p[i]; p[i] = 0; { wchar_t *w = wide(p); if (w) CreateDirectoryW(w, NULL); free(w); } p[i] = c; }
}
typedef struct { char *s; size_t n, cap; } KtBuf;
static void b_add(KtBuf *b, const void *d, size_t n) {
    if (b->n + n + 1 > b->cap) { size_t c = b->cap ? b->cap : 4096; while (c < b->n + n + 1) c *= 2; b->s = realloc(b->s, c); b->cap = c; }
    memcpy(b->s + b->n, d, n); b->n += n; b->s[b->n] = 0;
}
static void b_str(KtBuf *b, const char *s) { b_add(b, s, strlen(s)); }
static void b_fmt(KtBuf *b, const char *fmt, ...) { char t[4096]; va_list a; int k; va_start(a, fmt); k = vsnprintf(t, sizeof t, fmt, a); va_end(a); if (k > 0) b_add(b, t, (size_t)(k < (int)sizeof t ? k : (int)sizeof t - 1)); }

/* ---------------------------------------------------------------- child processes, hidden */
static HDESK HIDDEN_DESK;
/* run cmd (in dir; NULL = the kit), its stdout into *out; stdin_data (may be NULL) written to it first. Exit code, -1 = could not start */
static int run_cap(const char *cmd, const char *dir, int own_desktop, KtBuf *out) {
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE }; HANDLE rd, wr, nul; STARTUPINFOW si; PROCESS_INFORMATION pi; DWORD code = (DWORD)-1, got; char t[65536];
    wchar_t *wc = wide(cmd), *wd = wide(dir ? dir : KT_KIT); int ok;
    if (!CreatePipe(&rd, &wr, &sa, 0)) { free(wc); free(wd); return -1; }
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
    memset(&si, 0, sizeof si); si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    si.hStdInput = nul; si.hStdOutput = wr; si.hStdError = nul;
    if (own_desktop) {
        if (!HIDDEN_DESK) HIDDEN_DESK = CreateDesktopW(L"bbb_kit_tools", NULL, NULL, 0, GENERIC_ALL, NULL);
        if (HIDDEN_DESK) si.lpDesktop = L"bbb_kit_tools";
    }
    ok = CreateProcessW(NULL, wc, NULL, NULL, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, NULL, wd, &si, &pi);
    CloseHandle(wr); free(wc); free(wd);
    if (!ok) { CloseHandle(rd); CloseHandle(nul); return -1; }
    while (ReadFile(rd, t, sizeof t, &got, NULL) && got) if (out) b_add(out, t, got);
    WaitForSingleObject(pi.hProcess, INFINITE); GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread); CloseHandle(rd); CloseHandle(nul);
    return (int)code;
}
/* git cat-file --batch: one process for every blob of a release */
typedef struct { HANDLE in, out; PROCESS_INFORMATION pi; } Batch;
static int batch_open(Batch *b) {
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE }; HANDLE ir, iw, or_, ow, nul; STARTUPINFOW si; wchar_t *wd = wide(KT_KIT); wchar_t cmd[] = L"git cat-file --batch"; int ok;
    if (!CreatePipe(&ir, &iw, &sa, 0)) { free(wd); return 0; }
    if (!CreatePipe(&or_, &ow, &sa, 0)) { CloseHandle(ir); CloseHandle(iw); free(wd); return 0; }
    SetHandleInformation(iw, HANDLE_FLAG_INHERIT, 0); SetHandleInformation(or_, HANDLE_FLAG_INHERIT, 0);
    nul = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
    memset(&si, 0, sizeof si); si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = ir; si.hStdOutput = ow; si.hStdError = nul;
    ok = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, NULL, wd, &si, &b->pi);
    CloseHandle(ir); CloseHandle(ow); CloseHandle(nul); free(wd);
    if (!ok) { CloseHandle(iw); CloseHandle(or_); return 0; }
    b->in = iw; b->out = or_; return 1;
}
static int rd_exact(HANDLE h, void *d, size_t n) { size_t o = 0; DWORD got; while (o < n) { if (!ReadFile(h, (char *)d + o, (DWORD)(n - o > 1 << 20 ? 1 << 20 : n - o), &got, NULL) || !got) return 0; o += got; } return 1; }
static unsigned char *batch_blob(Batch *b, const char *spec, size_t *n) {
    char line[1024], c; size_t k = 0; DWORD w; unsigned char *d; unsigned long long sz;
    char req[MAX_PATH * 3 + 8]; int rl = snprintf(req, sizeof req, "%s\n", spec);
    *n = 0;
    if (rl <= 0 || !WriteFile(b->in, req, (DWORD)rl, &w, NULL)) return NULL;
    while (k + 1 < sizeof line) { if (!rd_exact(b->out, &c, 1)) return NULL; if (c == '\n') break; line[k++] = c; }
    line[k] = 0;
    { char *sp = strrchr(line, ' '); if (!sp || !strstr(line, " blob ")) return NULL; sz = strtoull(sp + 1, NULL, 10); }
    d = malloc((size_t)sz + 1); if (!d) return NULL;
    if (!rd_exact(b->out, d, (size_t)sz) || !rd_exact(b->out, &c, 1)) { free(d); return NULL; }
    d[sz] = 0; *n = (size_t)sz; return d;
}
static void batch_close(Batch *b) { CloseHandle(b->in); WaitForSingleObject(b->pi.hProcess, 10000); CloseHandle(b->out); CloseHandle(b->pi.hProcess); CloseHandle(b->pi.hThread); }

/* ---------------------------------------------------------------- a small regex (what the scan's patterns use)
   bytes, ASCII case-insensitive (Python's re.I on bytes): literals, . (not newline), [classes], \b \B \d \w \s \D \W \S,
   ( ) (?: ) (?! ), |, ? * + {m,n} (greedy, or lazy with a trailing ?). Leftmost-first, as Python matches. */
enum { RI_CHAR, RI_ANY, RI_SET, RI_SPLIT, RI_JMP, RI_MATCH, RI_WB, RI_NWB, RI_NOT };
typedef struct { int op, x, y; unsigned char set[32]; } RIns;
typedef struct { RIns *p; int n, cap; } RProg;
enum { N_CHAR, N_ANY, N_SET, N_WB, N_NWB, N_ALT, N_SEQ, N_NOT };
typedef struct RNode { int t, c, qmin, qmax, lazy, nk; unsigned char set[32]; struct RNode **k; } RNode;
typedef struct { const char *p; int err; } RPar;
static int lc(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int wordc(int c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static RNode *nnew(int t) { RNode *n = calloc(1, sizeof *n); n->t = t; n->qmin = n->qmax = 1; return n; }
static void nkid(RNode *n, RNode *k) { n->k = realloc(n->k, sizeof(RNode *) * (size_t)(n->nk + 1)); n->k[n->nk++] = k; }
static void nfree(RNode *n) { int i; if (!n) return; for (i = 0; i < n->nk; i++) nfree(n->k[i]); free(n->k); free(n); }
static void sset(unsigned char *s, int c) { s[c >> 3] |= (unsigned char)(1 << (c & 7)); if (c >= 'a' && c <= 'z') sset(s, c - 32); else if (c >= 'A' && c <= 'Z') { int u = c + 32; s[u >> 3] |= (unsigned char)(1 << (u & 7)); } }
static void sclass(unsigned char *s, int e) {          /* \d \w \s into s */
    int c;
    for (c = 0; c < 256; c++) if ((e == 'd' && c >= '0' && c <= '9') || (e == 'w' && wordc(c)) || (e == 's' && (c == ' ' || (c >= 9 && c <= 13)))) s[c >> 3] |= (unsigned char)(1 << (c & 7));
}
static RNode *p_alt(RPar *r);
static RNode *p_atom(RPar *r) {
    RNode *n; int c = (unsigned char)*r->p;
    if (c == '(') {
        int neg = 0; r->p++;
        if (r->p[0] == '?') { if (r->p[1] == ':') r->p += 2; else if (r->p[1] == '!') { r->p += 2; neg = 1; } else { r->err = 1; return NULL; } }
        n = p_alt(r); if (!n || *r->p != ')') { r->err = 1; nfree(n); return NULL; } r->p++;
        if (neg) { RNode *x = nnew(N_NOT); nkid(x, n); return x; }
        return n;
    }
    if (c == '.') { r->p++; return nnew(N_ANY); }
    if (c == '[') {
        int neg = 0, first = 1, i; n = nnew(N_SET); r->p++;
        if (*r->p == '^') { neg = 1; r->p++; }
        while (*r->p && (*r->p != ']' || first)) {
            int a = (unsigned char)*r->p++, b2; first = 0;
            if (a == '\\') { int e = (unsigned char)*r->p++; if (e == 'd' || e == 'w' || e == 's') { sclass(n->set, e); continue; } a = e == 'n' ? '\n' : e == 't' ? '\t' : e == 'r' ? '\r' : e; }
            if (r->p[0] == '-' && r->p[1] && r->p[1] != ']') { r->p++; b2 = (unsigned char)*r->p++; if (b2 == '\\') b2 = (unsigned char)*r->p++; for (i = a; i <= b2; i++) sset(n->set, i); }
            else sset(n->set, a);
        }
        if (*r->p != ']') { r->err = 1; nfree(n); return NULL; } r->p++;
        if (neg) for (i = 0; i < 32; i++) n->set[i] = (unsigned char)~n->set[i];
        return n;
    }
    if (c == '\\') {
        int e = (unsigned char)r->p[1]; r->p += 2;
        if (!e) { r->err = 1; return NULL; }
        if (e == 'b') return nnew(N_WB);
        if (e == 'B') return nnew(N_NWB);
        if (e == 'd' || e == 'w' || e == 's' || e == 'D' || e == 'W' || e == 'S') {
            int i; n = nnew(N_SET); sclass(n->set, lc(e)); if (e < 'a') for (i = 0; i < 32; i++) n->set[i] = (unsigned char)~n->set[i]; return n;
        }
        n = nnew(N_CHAR); n->c = lc(e == 'n' ? '\n' : e == 't' ? '\t' : e == 'r' ? '\r' : e); return n;
    }
    if (c == '^' || c == '$' || c == ')' || c == '|' || c == '?' || c == '*' || c == '+' || c == '{' || !c) { r->err = 1; return NULL; }
    r->p++; n = nnew(N_CHAR); n->c = lc(c); return n;
}
static RNode *p_seq(RPar *r) {
    RNode *s = nnew(N_SEQ);
    while (*r->p && *r->p != '|' && *r->p != ')') {
        RNode *a = p_atom(r); if (!a) { nfree(s); return NULL; }
        if (*r->p == '?') { a->qmin = 0; a->qmax = 1; r->p++; }
        else if (*r->p == '*') { a->qmin = 0; a->qmax = -1; r->p++; }
        else if (*r->p == '+') { a->qmin = 1; a->qmax = -1; r->p++; }
        else if (*r->p == '{') { char *e; long m = strtol(r->p + 1, &e, 10), x = m; if (*e == ',') { if (e[1] == '}') { x = -1; e++; } else x = strtol(e + 1, &e, 10); } if (*e != '}' || m < 0 || (x >= 0 && x < m) || m > 1000 || x > 1000) { r->err = 1; nfree(a); nfree(s); return NULL; } a->qmin = (int)m; a->qmax = (int)x; r->p = e + 1; }
        else { nkid(s, a); continue; }
        if (*r->p == '?') { a->lazy = 1; r->p++; }
        nkid(s, a);
    }
    return s;
}
static RNode *p_alt(RPar *r) {
    RNode *a = nnew(N_ALT), *s = p_seq(r); if (!s) { nfree(a); return NULL; } nkid(a, s);
    while (*r->p == '|') { r->p++; s = p_seq(r); if (!s) { nfree(a); return NULL; } nkid(a, s); }
    return a;
}
static int emit(RProg *g, int op, int x, int y) {
    if (g->n == g->cap) { g->cap = g->cap ? g->cap * 2 : 64; g->p = realloc(g->p, sizeof(RIns) * (size_t)g->cap); }
    memset(&g->p[g->n], 0, sizeof(RIns)); g->p[g->n].op = op; g->p[g->n].x = x; g->p[g->n].y = y; return g->n++;
}
static void gen(RProg *g, const RNode *n);
static void gen_one(RProg *g, const RNode *n) {
    int i, s, j;
    switch (n->t) {
    case N_CHAR: emit(g, RI_CHAR, n->c, 0); break;
    case N_ANY: emit(g, RI_ANY, 0, 0); break;
    case N_SET: i = emit(g, RI_SET, 0, 0); memcpy(g->p[i].set, n->set, 32); break;
    case N_WB: emit(g, RI_WB, 0, 0); break;
    case N_NWB: emit(g, RI_NWB, 0, 0); break;
    case N_SEQ: for (i = 0; i < n->nk; i++) gen(g, n->k[i]); break;
    case N_NOT: s = emit(g, RI_NOT, 0, 0); g->p[s].x = g->n; gen(g, n->k[0]); emit(g, RI_MATCH, 0, 0); g->p[s].y = g->n; break;
    case N_ALT: {
        int *jm = calloc((size_t)n->nk, sizeof(int));
        for (i = 0; i < n->nk - 1; i++) { s = emit(g, RI_SPLIT, 0, 0); g->p[s].x = g->n; gen(g, n->k[i]); jm[i] = emit(g, RI_JMP, 0, 0); g->p[s].y = g->n; }
        gen(g, n->k[n->nk - 1]);
        for (j = 0; j < n->nk - 1; j++) g->p[jm[j]].x = g->n;
        free(jm); break; }
    }
}
static void gen(RProg *g, const RNode *n) {          /* n with its quantifier */
    int i, s;
    for (i = 0; i < n->qmin; i++) gen_one(g, n);
    if (n->qmax < 0) {
        int top = emit(g, RI_SPLIT, 0, 0); gen_one(g, n); emit(g, RI_JMP, top, 0);
        if (n->lazy) { g->p[top].x = g->n; g->p[top].y = top + 1; } else { g->p[top].x = top + 1; g->p[top].y = g->n; }
    } else for (i = n->qmin; i < n->qmax; i++) {
        s = emit(g, RI_SPLIT, 0, 0); gen_one(g, n);
        if (n->lazy) { g->p[s].x = g->n; g->p[s].y = s + 1; } else { g->p[s].x = s + 1; g->p[s].y = g->n; }
    }
}
static int re_compile(const char *pat, RProg *g) {
    RPar r = { pat, 0 }; RNode *n = p_alt(&r);
    memset(g, 0, sizeof *g);
    if (!n || r.err || *r.p) { nfree(n); return 0; }
    gen(g, n); emit(g, RI_MATCH, 0, 0); nfree(n); return 1;
}
enum { RE_STEPS = 2000000 };
/* anchored at sp: the end of the match, -1 none, -2 too many steps */
static long re_run(const RIns *P, int pc, const unsigned char *s, long len, long sp, long *steps) {
    struct T { int pc; long sp; } *st = NULL; int n = 0, cap = 0; long r;
    for (;;) {
        const RIns *I = &P[pc];
        if (++*steps > RE_STEPS) { free(st); return -2; }
        switch (I->op) {
        case RI_CHAR: if (sp < len && lc(s[sp]) == I->x) { pc++; sp++; continue; } goto fail;
        case RI_ANY: if (sp < len && s[sp] != '\n') { pc++; sp++; continue; } goto fail;
        case RI_SET: if (sp < len && (I->set[s[sp] >> 3] >> (s[sp] & 7) & 1)) { pc++; sp++; continue; } goto fail;
        case RI_WB: case RI_NWB: { int a = sp > 0 && wordc(s[sp - 1]), b = sp < len && wordc(s[sp]); if ((a != b) == (I->op == RI_WB)) { pc++; continue; } goto fail; }
        case RI_SPLIT: if (n == cap) { cap = cap ? cap * 2 : 32; st = realloc(st, sizeof *st * (size_t)cap); } st[n].pc = I->y; st[n].sp = sp; n++; pc = I->x; continue;
        case RI_JMP: pc = I->x; continue;
        case RI_MATCH: free(st); return sp;
        case RI_NOT: r = re_run(P, pc + 1, s, len, sp, steps); if (r == -2) { free(st); return -2; } if (r >= 0) goto fail; pc = I->y; continue;
        }
    fail:
        if (!n) { free(st); return -1; }
        n--; pc = st[n].pc; sp = st[n].sp;
    }
}
/* the next match at or after from (Python's finditer): 1 found ([*a, *b)), 0 none; *slow set when a try ran out of steps */
static int re_next(const RProg *g, const unsigned char *s, long len, long from, long *a, long *b, int *slow) {
    long p, e, steps;
    for (p = from; p <= len; p++) {
        steps = 0; e = re_run(g->p, 0, s, len, p, &steps);
        if (e == -2) { *slow = 1; *a = p; *b = p + 1; return 1; }          /* never let a slow pattern pass silently: report it */
        if (e >= 0) { *a = p; *b = e; return 1; }
    }
    return 0;
}

/* ---------------------------------------------------------------- --tool scan */
typedef struct { char what[64]; RProg g; } Pat;
static int add_pat(Pat *P, int *np, const char *what, const char *re) {
    if (*np >= 8) return 0;
    snprintf(P[*np].what, sizeof P[*np].what, "%s", what);
    if (!re_compile(re, &P[*np].g)) { say("scan: the %s pattern could not be read\n", what); return 0; }
    (*np)++; return 1;
}
static void walk(const char *dir, char ***files, int *n, int *cap) {
    char pat[MAX_PATH * 3]; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w;
    snprintf(pat, sizeof pat, "%s\\*", dir); w = wide(pat); h = FindFirstFileW(w, &fd); free(w);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char *nm = narrow(fd.cFileName), full[MAX_PATH * 3];
        if (strcmp(nm, ".") && strcmp(nm, "..")) {
            snprintf(full, sizeof full, "%s\\%s", dir, nm);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) walk(full, files, n, cap);
            else { if (*n == *cap) { *cap = *cap ? *cap * 2 : 256; *files = realloc(*files, sizeof(char *) * (size_t)*cap); } (*files)[(*n)++] = _strdup(full); }
        }
        free(nm);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
static int ends_with_ci(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a >= b && !_stricmp(s + a - b, e); }
static int tool_scan(int argc, char **argv) {
    char words_dir[MAX_PATH * 3], p[MAX_PATH * 3], *root = NULL; Pat P[8]; int np = 0, i, nf = 0, cap = 0, hits = 0; char **files = NULL; size_t n;
    unsigned char *src; const char *env = getenv("SCAN_ROOT");
    snprintf(words_dir, sizeof words_dir, "%s\\work\\rel", KT_KIT);
    if (env && *env) root = _strdup(env);
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--root") && i + 1 < argc) { free(root); root = _strdup(argv[++i]); }
        else if (!strcmp(argv[i], "--words") && i + 1 < argc) snprintf(words_dir, sizeof words_dir, "%s", argv[++i]);
    }
    /* the patterns, from the git-ignored files */
    snprintf(p, sizeof p, "%s\\..\\name_out.py", words_dir); src = read_all(p, &n);          /* work\name_out.py: beside the words folder */
    { const char *k = src ? strstr((char *)src, "pat = re.compile(rb\"") : NULL, *e = k ? strstr(k + 20, "\")") : NULL;
      if (!e) { say("scan: no name pattern in %s; stopped\n", p); return 2; }
      { char *re = malloc((size_t)(e - (k + 20)) + 1); memcpy(re, k + 20, (size_t)(e - (k + 20))); re[e - (k + 20)] = 0; if (!add_pat(P, &np, "name", re)) return 2; free(re); } }
    free(src);
    snprintf(p, sizeof p, "%s\\scan_fixed.txt", words_dir); src = read_all(p, &n);
    if (!src) { say("scan: %s is missing; stopped\n", p); return 2; }
    { char *l = strtok((char *)src, "\r\n");
      for (; l; l = strtok(NULL, "\r\n")) { char *t = strchr(l, '\t'); if (l[0] == '#' || !t) continue; *t = 0; if (!add_pat(P, &np, l, t + 1)) return 2; } }
    free(src);
    snprintf(p, sizeof p, "%s\\scan_words.txt", words_dir); src = read_all(p, &n);
    if (!src) { say("scan: %s is missing; stopped\n", p); return 2; }
    { KtBuf alt = { 0 }; char *l = strtok((char *)src, "\r\n");
      for (; l; l = strtok(NULL, "\r\n")) { while (*l == ' ' || *l == '\t') l++; if (!*l || *l == '#') continue; { size_t k = strlen(l); while (k && (l[k - 1] == ' ' || l[k - 1] == '\t')) l[--k] = 0; }
        if (alt.n) b_str(&alt, "|"); b_str(&alt, "(?:"); b_str(&alt, l); b_str(&alt, ")"); }
      if (!alt.n || !add_pat(P, &np, "setting name", alt.s)) { say("scan: no setting-name patterns; stopped\n"); return 2; }
      free(alt.s); }
    free(src);
    if (np < 4) { say("scan: scan_fixed.txt must give the email and trademark patterns; stopped\n"); return 2; }
    /* the files */
    if (root) walk(root, &files, &nf, &cap);
    else {
        KtBuf o = { 0 }; size_t a = 0;
        if (run_cap("git ls-files -z --cached --others --exclude-standard", NULL, 0, &o) != 0) { say("scan: git ls-files failed; stopped\n"); return 2; }
        while (a < o.n) { size_t k = strlen(o.s + a); if (k) { char full[MAX_PATH * 3]; snprintf(full, sizeof full, "%s\\%s", KT_KIT, o.s + a); if (exists(full)) { if (nf == cap) { cap = cap ? cap * 2 : 256; files = realloc(files, sizeof(char *) * (size_t)cap); } files[nf++] = _strdup(full); } } a += k + 1; }
        free(o.s);
    }
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--root") || !strcmp(argv[i], "--words")) { i++; continue; }
        if (nf == cap) { cap = cap ? cap * 2 : 256; files = realloc(files, sizeof(char *) * (size_t)cap); } files[nf++] = _strdup(argv[i]);
    }
    for (i = 0; i < nf; i++) {
        unsigned char *b = read_all(files[i], &n); int binary, q;
        if (!b) { say("HIT unreadable: %s\n", files[i]); hits++; continue; }
        binary = memchr(b, 0, n < 4096 ? n : 4096) != NULL || ends_with_ci(files[i], ".png") || ends_with_ci(files[i], ".bin") || ends_with_ci(files[i], ".exe") || ends_with_ci(files[i], ".dll") || ends_with_ci(files[i], ".zip") || ends_with_ci(files[i], ".glb");
        for (q = 0; q < np; q++) {
            long r0 = 0, r1 = (long)n;
            while (r0 < (long)n) {
                long from = 0, ma, mb, line; int slow = 0;
                if (binary) { while (r0 < (long)n && !(b[r0] >= 32 && b[r0] <= 126)) r0++; r1 = r0; while (r1 < (long)n && b[r1] >= 32 && b[r1] <= 126) r1++; if (r1 - r0 < 8) { r0 = r1; continue; } }
                while (re_next(&P[q].g, b + r0, r1 - r0, from, &ma, &mb, &slow)) {
                    if (binary) say("HIT %s: %s offset %ld%s\n", P[q].what, files[i], r0 + ma, slow ? " (pattern too slow here)" : "");
                    else { long k; line = 1; for (k = 0; k < ma; k++) if (b[k] == '\n') line++; say("HIT %s: %s line %ld%s\n", P[q].what, files[i], line, slow ? " (pattern too slow here)" : ""); }
                    hits++; from = mb > ma ? mb : ma + 1; slow = 0;
                }
                r0 = r1;
                if (!binary) break;
            }
        }
        free(b);
    }
    say("%d files scanned, %d hits\n", nf, hits);
    return hits ? 1 : 0;
}

/* ---------------------------------------------------------------- --tool statics */
static const char *ST_FILES[] = { "runner.c", "grain.c", "mfjoin.c", "audit.c", "shot.c", "plate3mf.c", "draw2d.c", "pyx.c", "pyexact.c", "pyrandom.c",
    "floorkit\\fk_core.c", "floorkit\\fk_patterns.c", "floorkit\\fk_gen.c", "floorkit\\fk_tables.c", "floorkit\\fk_build.c", "floorkit\\fk_edges.c", "floorkit\\fk_check.c",
    "floorkit\\fk_mesh.c", "floorkit\\fk_ground.c", "floorkit\\fk_sig_a.c", "floorkit\\fk_sig_b.c", "floorkit\\fk_sig_c.c", "floorkit\\fk_sig_d.c", "floorkit\\fk_sig_e.c",
    "floorkit\\fk_sig_f.c", "floorkit\\fk_sig_g.c", "floorkit\\fk_sig_h.c" };          /* a file not there yet (another branch) is skipped */
static const char *ST_ALLOWED[] = {          /* each checked: safe with the runner's worker threads (the reasons were in tools/check_statics.py) */
    "on", "KIT", "CFG", "CFG_DEF", "done", "SUP_CLI", "JOIN_CLI", "SMALL_CLI", "STRICT_CLI", "SMOOTH_CLI", "STRENGTH_CLI", "ROCKS_CLI", "MEND_CLI",
    "runner_child_class", "o", "OUTF", "OUTC", "OUTL", "OUTL_ready", "SPAWN", "thc", "CB_R", "CB_N", "LIVE_DIR", "calls", "z_crc_tab", "u_sin", "u_hypot" };
static int idc(int c) { return wordc(c); }
static int word_at(const char *s, const char *w) { size_t k = strlen(w); return !strncmp(s, w, k) && !idc((unsigned char)s[k]); }
static int statics_check(void) {
    int bad = 0; size_t f;
    for (f = 0; f < sizeof ST_FILES / sizeof *ST_FILES; f++) {
        char p[MAX_PATH * 3]; size_t n; char *s; const char *q;
        snprintf(p, sizeof p, "%s\\cport\\%s", KT_KIT, ST_FILES[f]); s = (char *)read_all(p, &n); if (!s) continue;
        for (q = s; *q; ) {          /* ^[ \t]*static\s+(?!const\b)(?!inline\b)(?!_Thread_local\b)([^;(]*?); (re.M) */
            const char *l = q, *d, *e; while (*l == ' ' || *l == '\t') l++;
            if (word_at(l, "static") && (l[6] == ' ' || l[6] == '\t' || l[6] == '\n' || l[6] == '\r' || l[6] == '\f' || l[6] == '\v')) {
                d = l + 6; while (*d == ' ' || *d == '\t' || *d == '\n' || *d == '\r' || *d == '\f' || *d == '\v') d++;
                if (!word_at(d, "const") && !word_at(d, "inline") && !word_at(d, "_Thread_local")) {
                    for (e = d; *e && *e != ';' && *e != '('; e++) ;
                    if (*e == ';') {
                        const char *a = d;
                        while (a <= e) {          /* each declarator (split on ','): its last identifier, after dropping [..] and "= .." */
                            const char *z = a; char part[2048]; size_t pn = 0; const char *u; char name[256] = ""; int sq = 0;
                            while (z < e && *z != ',') z++;
                            for (u = a; u < z && *u != '=' && pn + 1 < sizeof part; u++) { if (*u == '[') sq = 1; if (!sq) part[pn++] = *u; if (*u == ']') sq = 0; }
                            part[pn] = 0;
                            { size_t i = 0; while (i < pn) { if (idc((unsigned char)part[i])) { size_t j = i; while (j < pn && idc((unsigned char)part[j])) j++; if (j - i < sizeof name) { memcpy(name, part + i, j - i); name[j - i] = 0; } i = j; } else i++; } }
                            if (name[0]) {
                                size_t k; int ok = 0; for (k = 0; k < sizeof ST_ALLOWED / sizeof *ST_ALLOWED; k++) if (!strcmp(name, ST_ALLOWED[k])) ok = 1;
                                if (!ok) { int line = 1; const char *c; char head[81]; size_t hn = (size_t)(e + 1 - l) < 80 ? (size_t)(e + 1 - l) : 80; for (c = s; c < l; c++) if (*c == '\n') line++; memcpy(head, l, hn); head[hn] = 0; for (k = 0; k < hn; k++) if (head[k] == '\n' || head[k] == '\r') head[k] = ' ';
                                    say("NEW SHARED STATIC: cport/%s:%d  %s   (%s)\n", ST_FILES[f], line, name, head); bad++; }
                            }
                            a = z + 1;
                        }
                    }
                }
            }
            while (*q && *q != '\n') q++;
            if (*q) q++;
        }
        free(s);
    }
    say(bad ? "check_statics: %d new shared statics\n" : "check_statics: OK, nothing shared that is not on the checked list\n", bad);
    return bad ? 1 : 0;
}

/* ---------------------------------------------------------------- --tool release */
static uint32_t crc32b(const unsigned char *p, size_t n, const uint32_t *T) { uint32_t c = 0xFFFFFFFFu; size_t i; for (i = 0; i < n; i++) c = T[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xFFFFFFFFu; }
static void u16(KtBuf *b, unsigned v) { unsigned char x[2] = { (unsigned char)v, (unsigned char)(v >> 8) }; b_add(b, x, 2); }
static void u32(KtBuf *b, uint32_t v) { unsigned char x[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) }; b_add(b, x, 4); }
typedef struct { KtBuf z, cd; int n; uint32_t T[256]; unsigned dt, dd; } Zip;
static void zip_init(Zip *z) {
    uint32_t i; int j; time_t t = time(NULL); struct tm *m = localtime(&t);
    memset(z, 0, sizeof *z);
    for (i = 0; i < 256; i++) { uint32_t k = i; for (j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; z->T[i] = k; }
    z->dt = (unsigned)(m->tm_hour << 11 | m->tm_min << 5 | m->tm_sec / 2); z->dd = (unsigned)((m->tm_year - 80) << 9 | (m->tm_mon + 1) << 5 | m->tm_mday);
}
static void zip_add(Zip *z, const char *name, const unsigned char *d, size_t n) {
    size_t cn = 0, nl = strlen(name); unsigned char *c = n ? d2_deflate_raw(d, n, &cn) : NULL; uint32_t crc = crc32b(d, n, z->T), off = (uint32_t)z->z.n;
    int defl = c && cn < n; const unsigned char *w = defl ? c : d; size_t wn = defl ? cn : n;
    u32(&z->z, 0x04034b50u); u16(&z->z, 20); u16(&z->z, 0x800); u16(&z->z, defl ? 8 : 0); u16(&z->z, z->dt); u16(&z->z, z->dd);
    u32(&z->z, crc); u32(&z->z, (uint32_t)wn); u32(&z->z, (uint32_t)n); u16(&z->z, (unsigned)nl); u16(&z->z, 0); b_add(&z->z, name, nl); if (wn) b_add(&z->z, w, wn);
    u32(&z->cd, 0x02014b50u); u16(&z->cd, 20); u16(&z->cd, 20); u16(&z->cd, 0x800); u16(&z->cd, defl ? 8 : 0); u16(&z->cd, z->dt); u16(&z->cd, z->dd);
    u32(&z->cd, crc); u32(&z->cd, (uint32_t)wn); u32(&z->cd, (uint32_t)n); u16(&z->cd, (unsigned)nl); u16(&z->cd, 0); u16(&z->cd, 0); u16(&z->cd, 0); u16(&z->cd, 0); u32(&z->cd, 0); u32(&z->cd, off); b_add(&z->cd, name, nl);
    z->n++; free(c);
}
static int zip_write(Zip *z, const char *path) {
    uint32_t cdo = (uint32_t)z->z.n; int ok;
    b_add(&z->z, z->cd.s, z->cd.n);
    u32(&z->z, 0x06054b50u); u16(&z->z, 0); u16(&z->z, 0); u16(&z->z, (unsigned)z->n); u16(&z->z, (unsigned)z->n); u32(&z->z, (uint32_t)z->cd.n); u32(&z->z, cdo); u16(&z->z, 0);
    ok = write_all(path, z->z.s, z->z.n); free(z->z.s); free(z->cd.s); return ok;
}
#ifndef KIT_COMMIT
#define KIT_COMMIT "?"
#endif
#ifndef KIT_VERSION
#define KIT_VERSION "?"
#endif
static const char *const KT_COMMIT = KIT_COMMIT;          /* gui\build.cmd: git's short HEAD, "+changes" when the tree had changes */
static int tool_release(void) {
    Batch bt; KtBuf o = { 0 }, st = { 0 }; Zip z; size_t n, a = 0; unsigned char *v; char ver[64], zp[MAX_PATH * 3], rel[MAX_PATH * 3], exe[MAX_PATH * 3], gc[MAX_PATH * 3]; int nfiles = 0;
    if (statics_check() != 0) { say("release: --tool statics found shared state the worker threads could race on; fix it or add it, checked, to its allowed list\n"); return 1; }
    if (!batch_open(&bt)) { say("release: git did not start\n"); return 1; }
    v = batch_blob(&bt, "HEAD:VERSION", &n); if (!v) { say("release: no VERSION in HEAD\n"); batch_close(&bt); return 1; }
    { size_t k = n; while (k && (v[k - 1] == '\n' || v[k - 1] == '\r' || v[k - 1] == ' ')) k--; if (k >= sizeof ver) k = sizeof ver - 1; memcpy(ver, v, k); ver[k] = 0; free(v); }
    run_cap("git status --porcelain", NULL, 0, &st);
    { char *l = st.s; int head = 0; while (l && *l) { char *e = strchr(l, '\n'); if (strncmp(l, "??", 2)) { if (!head) { say("release: refused, these have changes not committed (commit them first):\n"); head = 1; } say("%.*s\n", (int)(e ? e - l : (long)strlen(l)), l); } l = e ? e + 1 : NULL; }
      free(st.s); if (head) { batch_close(&bt); return 1; } }          /* 2.7.1: a release is made from a clean tree only */
    if (run_cap("git ls-tree -r -z --name-only HEAD", NULL, 0, &o) != 0) { say("release: git ls-tree failed\n"); batch_close(&bt); return 1; }
    zip_init(&z);
    while (a < o.n) {
        const char *f = o.s + a; size_t k = strlen(f); a += k + 1;
        if (!k || !strcmp(f, ".gitignore")) continue;
        if (!strncmp(f, "models/", 7)) { int sl = 0; const char *c; for (c = f; *c; c++) if (*c == '/') sl++; if (sl > 1) continue; }
        { char spec[MAX_PATH * 3]; unsigned char *d; snprintf(spec, sizeof spec, "HEAD:%s", f); d = batch_blob(&bt, spec, &n);
          if (!d) { say("release: %s could not be read from HEAD; stopped\n", f); batch_close(&bt); return 1; }
          snprintf(rel, sizeof rel, "bbb_kit/%s", f); zip_add(&z, rel, d, n); free(d); nfiles++; }
    }
    batch_close(&bt); free(o.s);
    snprintf(exe, sizeof exe, "%s\\bbb_kit.exe", KT_KIT); snprintf(gc, sizeof gc, "%s\\gui\\bbb_kit.c", KT_KIT);
    {   KtBuf h = { 0 }; wchar_t we[MAX_PATH]; char *me; int same; (void)gc;          /* 2.7.1: the zip's exe is the one running, built from HEAD with no changes (its KIT_COMMIT), not picked by file date */
        GetModuleFileNameW(NULL, we, MAX_PATH); me = narrow(we); same = !_stricmp(me, exe); free(me);
        run_cap("git rev-parse --short HEAD", NULL, 0, &h); while (h.n && (h.s[h.n - 1] == '\n' || h.s[h.n - 1] == '\r')) h.s[--h.n] = 0;
        if (!same || !exists(exe) || !h.s || strcmp(h.s, KT_COMMIT)) { say("release: refused, the zip's exe must be this exe (%s), built from HEAD %s with no changes; this exe says commit %s. Run gui\\build.cmd, then this tool from that exe.\n", exe, h.s ? h.s : "?", KT_COMMIT); free(h.s); return 1; }
        free(h.s);
        { unsigned char *d = read_all(exe, &n); if (!d) { say("release: %s could not be read\n", exe); return 1; } zip_add(&z, "bbb_kit/bbb_kit.exe", d, n); free(d); nfiles++; } }
    snprintf(zp, sizeof zp, "%s\\release", KT_KIT); mkdirs(zp);
    snprintf(zp, sizeof zp, "%s\\release\\bbb_kit_%s.zip", KT_KIT, ver);
    if (!zip_write(&z, zp)) { say("release: %s could not be written\n", zp); return 1; }
    { KtBuf h = { 0 }; size_t zn; unsigned char *zd = read_all(zp, &zn); run_cap("git rev-parse --short HEAD", NULL, 0, &h); while (h.n && (h.s[h.n - 1] == '\n' || h.s[h.n - 1] == '\r')) h.s[--h.n] = 0;
      say("version %s, commit %s: %d files, %.1f MB -> %s\n", ver, h.s ? h.s : "?", nfiles, zn / 1e6, zp); free(zd); free(h.s); }
    return 0;
}

/* ---------------------------------------------------------------- --tool themes */
static const char *SUBJ[][2] = { { "wall", "ruined wall" }, { "dais_brazier", "platform with a brazier" }, { "dais_column", "platform with a column" }, { "dais_altar", "platform with an altar" },
    { "skeleton", "giant skeleton" }, { "crater", "crater" }, { "colonnade", "colonnade" }, { "hull", "wreck" }, { "vehicle", "wrecked vehicle" },{ "tree", "great stump" }, { "circle", "ritual circle" }, { "ruin", "ruined building" },
    { "pool", "pool" }, { "nest", "great nest" }, { "spires", "spires" }, { "tentacles", "tentacle pit" }, { "portal", "doorway on the rim" }, { "shaft", "shaft with windlass" },
    { "camp", "camp fire and bedrolls" }, { "depot", "stacked crates and barrels" }, { "graves", "row of graves" }, { "wagon", "broken wagon" }, { "corral", "fenced ring" }, { "machine", "machine" },
    { "emplacement", "sandbagged gun pit" }, { "tent", "tent" }, { "log", "fallen giant tree" }, { "well", "well" }, { "statue", "plinth and fallen statue" }, { "organ", "great organ with veins" },
    { "bridge", "stream with a crossing" }, { "blight_thorns", "cluster of twisted thorns" }, { "blight_rift", "rift torn in the ground" }, { "blight_runes", "cracked rune ring" } };
static const char *PATHN[][2] = { { "ruts", "wagon ruts" }, { "trail", "footpath" }, { "track", "rail track" }, { "boards", "boardwalk" }, { "stream", "stream" }, { "stones", "stepping stones" },
    { "way", "paved way" }, { "pipe", "pipe run" }, { "cable", "cables" }, { "veins", "vein or root" }, { "none", "none" } };
static const char *look(const char *(*T)[2], size_t n, const char *k) { size_t i; for (i = 0; i < n; i++) if (!strcmp(T[i][0], k)) return T[i][1]; return k; }
static int tool_themes(int readme) {
    KtBuf t = { 0 }; int i, j, rows = 0;
    kinds_init();
    b_str(&t, "| Style | Theme | Subject | Path | Belongs to it |\n|---|---|---|---|---|");
    for (i = 0; i < KD.nstyles; i++) {
        const KVal *L = KD.styles[i].themes; if (!L || L->t != KV_LIST) continue;
        for (j = 0; j < L->n; j++) {
            const KVal *th = L->v[j]; const char *nm = kv_s(th, "theme"), *sj = kv_s(th, "subject"), *pa = kv_s(th, "path"), *pr = kv_s(th, "props");
            char k[64] = "", r[64] = ""; char props[64][64]; int np = 0, q; KtBuf line = { 0 };
            if (!nm || !sj || !pa || !pr) continue;
            { const char *c = strchr(pa, ':'); size_t kn = c ? (size_t)(c - pa) : strlen(pa); if (kn >= sizeof k) kn = sizeof k - 1; memcpy(k, pa, kn); k[kn] = 0; if (c) snprintf(r, sizeof r, "%s", c + 1); }
            { const char *w = pr; while (*w) { const char *e, *c, *x; char nmp[64]; size_t ln; while (*w == ' ') w++; if (!*w) break; e = w; while (*e && *e != ' ') e++;
                c = memchr(w, ':', (size_t)(e - w)); if (c) { c++; x = memchr(c, '*', (size_t)(e - c)); if (!x) x = e; ln = (size_t)(x - c); if (ln >= sizeof nmp) ln = sizeof nmp - 1; memcpy(nmp, c, ln); nmp[ln] = 0;
                    q = 0; while (q < np && strcmp(props[q], nmp)) q++;
                    if (q == np && np < 64) snprintf(props[np++], 64, "%s", nmp); }
                w = e; } }
            b_fmt(&line, "\n| `%s` | %s | %s | %s", KD.styles[i].name, nm, look(SUBJ, sizeof SUBJ / sizeof *SUBJ, sj), look(PATHN, sizeof PATHN / sizeof *PATHN, k));
            if (strcmp(k, "none") && strcmp(sj, "bridge")) b_str(&line, !strcmp(r, "to") ? ", to it" : ", past it");
            b_str(&line, " | "); for (q = 0; q < np; q++) { if (q) b_str(&line, ", "); b_str(&line, props[q]); } b_str(&line, " |");
            b_add(&t, line.s, line.n); free(line.s); rows++;
        }
    }
    if (!readme) { say("%s\n", t.s); free(t.s); return 0; }
    {   char p[MAX_PATH * 3]; size_t n; char *s, *a, *b; KtBuf o = { 0 }; const char *A = "<!-- themes:start -->", *B = "<!-- themes:end -->"; size_t r, w;
        snprintf(p, sizeof p, "%s\\README.md", KT_KIT); s = (char *)read_all(p, &n);
        if (!s) { say("themes: no README.md\n"); return 1; }
        for (r = w = 0; r < n; r++) if (!(s[r] == '\r' && r + 1 < n && s[r + 1] == '\n')) s[w++] = s[r];          /* read as text: \r\n -> \n */
        s[w] = 0;
        a = strstr(s, A); b = a ? strstr(a, B) : NULL;
        if (!a || !b) { say("README.md has no theme table markers\n"); free(s); return 1; }
        b_add(&o, s, (size_t)(a - s) + strlen(A)); b_str(&o, "\n"); b_add(&o, t.s, t.n); b_str(&o, "\n"); b_str(&o, b);
        if (!write_all(p, o.s, o.n)) { say("themes: README.md could not be written\n"); return 1; }
        say("README.md: %d themes written\n", rows); free(s); free(o.s); free(t.s);
    }
    return 0;
}

/* ---------------------------------------------------------------- --tool gallery */
static uint64_t RS;
static uint32_t rnd32(void) { RS ^= RS << 13; RS ^= RS >> 7; RS ^= RS << 17; return (uint32_t)(RS >> 16); }
static const char *GSTYLES[] = { "badlands", "highland", "maahl", "corridor", "infestation", "urban", "mine", "swamp", "cynder", "targa", "trederra", "fortress", "beast", "frontier", "graveyard", "forest",
    "dungeon", "temple", "coast", "sundered", "ashveil", "ferrum", "thornwild", "obelis", "blight" };
/* the last (sorted) picked_*\*_3d_color.png under out, into pic */
static int find_pic(const char *out, char *pic, size_t np) {
    char pat[MAX_PATH * 3], best[MAX_PATH * 3] = ""; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w;
    snprintf(pat, sizeof pat, "%s\\picked_*", out); w = wide(pat); h = FindFirstFileW(w, &fd); free(w);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            char *d = narrow(fd.cFileName), p2[MAX_PATH * 3]; WIN32_FIND_DATAW f2; HANDLE h2;
            snprintf(p2, sizeof p2, "%s\\%s\\*_3d_color.png", out, d); w = wide(p2); h2 = FindFirstFileW(w, &f2); free(w);
            if (h2 != INVALID_HANDLE_VALUE) { do { char *f = narrow(f2.cFileName), full[MAX_PATH * 3]; snprintf(full, sizeof full, "%s\\%s\\%s", out, d, f); if (strcmp(full, best) > 0) snprintf(best, sizeof best, "%s", full); free(f); } while (FindNextFileW(h2, &f2)); FindClose(h2); }
            free(d);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (!best[0]) return 0;
    snprintf(pic, np, "%s", best); return 1;
}
typedef struct { char st[32], png[64], theme[128], label[200], pic[MAX_PATH * 3]; int mm, ok; } GShot;
static int tool_gallery(void) {
    static const int SIZES[] = { 30, 40, 50, 60, 80, 100, 130, 160 };
    GShot G[16]; int ng = 0, i, k, pool[32], npool = 0, nshots = 0; char exe[MAX_PATH * 3], ex[MAX_PATH * 3], work[MAX_PATH * 3], ver[64] = "?";
    { wchar_t we[MAX_PATH]; GetModuleFileNameW(NULL, we, MAX_PATH); { char *e = narrow(we); snprintf(exe, sizeof exe, "%s", e); free(e); } }
    snprintf(ex, sizeof ex, "%s\\examples", KT_KIT); snprintf(work, sizeof work, "%s\\work\\gallery", KT_KIT); mkdirs(ex); mkdirs(work);
    { char p[MAX_PATH * 3]; size_t n; unsigned char *v; snprintf(p, sizeof p, "%s\\VERSION", KT_KIT); v = read_all(p, &n); if (v) { while (n && (v[n - 1] == '\n' || v[n - 1] == '\r' || v[n - 1] == ' ')) n--; if (n >= sizeof ver) n = sizeof ver - 1; memcpy(ver, v, n); ver[n] = 0; free(v); } }
    RS = (uint64_t)time(NULL) * 2654435761u ^ GetTickCount64() ^ ((uint64_t)GetCurrentProcessId() << 32); if (!RS) RS = 88172645463325252ull;
    for (i = 0; i < 8; i++) for (k = 1; k <= 2; k++) {
        GShot *g = &G[ng++]; char seed[8], out[MAX_PATH * 3], cmd[MAX_PATH * 4]; KtBuf o = { 0 }; int q;
        memset(g, 0, sizeof *g); g->mm = SIZES[i];
        /* three fixed slots show 2.6's new looks every time (MCP, 2026-11-29): a blight base, a rail track at 100 mm
           (track_by_size's 2 ft line), the ferrum pipe run kept whole (metal_whole); the rest random, never those styles */
        const char *fst = NULL, *fth = NULL;
        if (g->mm == 60 && k == 1) fst = "blight";
        else if (g->mm == 100 && k == 1) { fst = "mine"; fth = "ore siding"; }
        else if (g->mm == 130 && k == 1) { fst = "ferrum"; fth = "vent stack"; }
        if (fst) snprintf(g->st, sizeof g->st, "%s", fst);
        else for (;;) {
            if (!npool) { for (q = 0; q < 25; q++) pool[q] = q; npool = 25; for (q = npool - 1; q > 0; q--) { int j = (int)(rnd32() % (uint32_t)(q + 1)), t = pool[q]; pool[q] = pool[j]; pool[j] = t; } }
            snprintf(g->st, sizeof g->st, "%s", GSTYLES[pool[--npool]]);
            if (strcmp(g->st, "blight") && strcmp(g->st, "mine") && strcmp(g->st, "ferrum")) break;
        }
        seed[0] = 'g'; for (q = 1; q < 6; q++) seed[q] = "abcdefghjkmnpqrstuvwxyz23456789"[rnd32() % 31]; seed[6] = 0;
        snprintf(out, sizeof out, "%s\\%d_%d_%s", work, g->mm, k, g->st); mkdirs(out);
        { wchar_t *w = wide(out); SetEnvironmentVariableW(L"BBB_OUT_ROOT", w); free(w); }
        if (fth) snprintf(cmd, sizeof cmd, "\"%s\" --job build %s --size %d --picks %s:1 --theme \"%s\"", exe, g->st, g->mm, seed, fth);
        else snprintf(cmd, sizeof cmd, "\"%s\" --job build %s --size %d --picks %s:1", exe, g->st, g->mm, seed);
        run_cap(cmd, KT_KIT, 1, &o);
        g->ok = o.s && strstr(o.s, "\"ok\": 1") && find_pic(out, g->pic, sizeof g->pic);
        free(o.s);
        say("%d mm %s (%s): %s\n", g->mm, g->st, seed, g->ok ? "built" : "did not build");
        if (!g->ok) continue;
        {   const char *b = strrchr(g->pic, '\\'), *m = b ? strstr(b, "mm_") : NULL; char tail[64]; const char *e; size_t ln;
            snprintf(tail, sizeof tail, "_%s_", seed);
            if (m) { m += 3; e = NULL; { const char *s2 = m; while ((s2 = strstr(s2, tail))) { e = s2; s2++; } } if (!e) e = m + strlen(m); ln = (size_t)(e - m); if (ln >= sizeof g->theme) ln = sizeof g->theme - 1; memcpy(g->theme, m, ln); g->theme[ln] = 0; for (q = 0; g->theme[q]; q++) if (g->theme[q] == '_') g->theme[q] = ' '; }
        }
        snprintf(g->png, sizeof g->png, "%03dmm_%d_%s.png", g->mm, k, g->st);
        { char dst[MAX_PATH * 3]; wchar_t *a, *b2; snprintf(dst, sizeof dst, "%s\\%s", ex, g->png); a = wide(g->pic); b2 = wide(dst); CopyFileW(a, b2, FALSE); free(a); free(b2); }
        snprintf(g->label, sizeof g->label, "%s %d mm: %s", g->st, g->mm, g->theme); nshots++;
    }
    SetEnvironmentVariableW(L"BBB_OUT_ROOT", NULL);
    {   KtBuf tab = { 0 }; char p[MAX_PATH * 3]; size_t n; char *s, *a, *b; const char *A = "<!-- EXAMPLES -->", *B = "<!-- /EXAMPLES -->";
        b_str(&tab, "| Size | | |\n|---|---|---|");
        for (i = 0; i < ng; i += 2) {
            b_fmt(&tab, "\n| **%d mm** | ", G[i].mm);
            for (k = 0; k < 2; k++) { GShot *g = &G[i + k]; if (k) b_str(&tab, " | "); if (g->ok) b_fmt(&tab, "![%s %d mm](examples/%s)<br>%s: \"%s\"", g->st, g->mm, g->png, g->st, g->theme); else b_fmt(&tab, "%s: did not build", g->st); }
            b_str(&tab, " |");
        }
        snprintf(p, sizeof p, "%s\\README.md", KT_KIT); s = (char *)read_all(p, &n);
        a = s ? strstr(s, A) : NULL; b = a ? strstr(a, B) : NULL;
        if (a && b) { KtBuf o = { 0 }; b_add(&o, s, (size_t)(a - s) + strlen(A)); b_str(&o, "\n"); b_add(&o, tab.s, tab.n); b_str(&o, "\n"); b_str(&o, b); if (write_all(p, o.s, o.n)) say("README table written\n"); free(o.s); }
        free(s); free(tab.s);
    }
    {   /* the sheet: 4 across, each 360 x (360 + 24), the label above the picture (GDI draws the text) */
        enum { T = 360, COLS = 4 }; int rows = (nshots + COLS - 1) / COLS, W = COLS * T, H = (rows ? rows : 1) * (T + 24), x, y, idx = 0;
        BITMAPINFO bi; unsigned char *bits = NULL, *rgb; HDC dc = CreateCompatibleDC(NULL); HBITMAP bm; HGDIOBJ old; char sp[MAX_PATH * 3];
        memset(&bi, 0, sizeof bi); bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0); old = SelectObject(dc, bm);
        for (i = 0; i < W * H; i++) { bits[i * 4] = 32; bits[i * 4 + 1] = 26; bits[i * 4 + 2] = 24; bits[i * 4 + 3] = 255; }
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(232, 220, 190)); SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
        for (i = 0; i < ng; i++) {
            GShot *g = &G[i]; int w, h, nw, nh, px, py; unsigned char *im, *r3, *sm;
            if (!g->ok) continue;
            x = (idx % COLS) * T; y = (idx / COLS) * (T + 24); idx++;
            im = d2_png_read_rgba(g->pic, &w, &h); if (!im) continue;
            r3 = malloc((size_t)w * h * 3); for (px = 0; px < w * h; px++) { r3[px * 3] = im[px * 4]; r3[px * 3 + 1] = im[px * 4 + 1]; r3[px * 3 + 2] = im[px * 4 + 2]; } free(im);
            if (w > T || h > T) { if (w >= h) { nw = T; nh = (int)((double)h * T / w + 0.5); } else { nh = T; nw = (int)((double)w * T / h + 0.5); } if (nw < 1) nw = 1; if (nh < 1) nh = 1; sm = d2_resize(r3, w, h, 3, nw, nh); free(r3); }
            else { nw = w; nh = h; sm = r3; }
            for (py = 0; py < nh; py++) for (px = 0; px < nw; px++) { int X = x + (T - nw) / 2 + px, Y = y + 22 + py; unsigned char *d = bits + ((size_t)Y * W + X) * 4; const unsigned char *s2 = sm + ((size_t)py * nw + px) * 3; if (X < W && Y < H) { d[0] = s2[2]; d[1] = s2[1]; d[2] = s2[0]; } }
            free(sm);
            TextOutA(dc, x + 6, y + 5, g->label, (int)strlen(g->label));
        }
        GdiFlush();
        rgb = malloc((size_t)W * H * 3); for (i = 0; i < W * H; i++) { rgb[i * 3] = bits[i * 4 + 2]; rgb[i * 3 + 1] = bits[i * 4 + 1]; rgb[i * 3 + 2] = bits[i * 4]; }
        snprintf(sp, sizeof sp, "%s\\sheet_%s.png", ex, ver);
        say(d2_png_write(sp, rgb, W, H, 3) ? "sheet examples/sheet_%s.png %d bases\n" : "sheet could not be written (%s, %d bases)\n", ver, nshots);
        free(rgb); SelectObject(dc, old); DeleteObject(bm); DeleteDC(dc);
    }
    return nshots ? 0 : 1;
}

/* ---------------------------------------------------------------- packmodels
   bbb_kit.exe --tool packmodels [--models <folder>]: gui\models.bin (the MODELS_BIN resource) packed again from the
   files gui\used_models.json lists (a JSON list of paths under the models folder; default <kit>\models), with cport\models.c's mdl_pack. */
#include "models.h"
static int tool_packmodels(int argc, char **argv) {
    char root[MAX_PATH * 2], lp[MAX_PATH * 2], outp[MAX_PATH * 2]; FILE *f; long n; char *t, *s; int nr = 0, cap = 0, rc; char **rels = NULL;
    size_t raw = 0, packed = 0;
    snprintf(root, sizeof root, "%s\\models", KT_KIT);
    for (int i = 0; i + 1 < argc; i++) if (!strcmp(argv[i], "--models")) snprintf(root, sizeof root, "%s", argv[i + 1]);
    snprintf(lp, sizeof lp, "%s\\gui\\used_models.json", KT_KIT); snprintf(outp, sizeof outp, "%s\\gui\\models.bin", KT_KIT);
    if (!(f = fopen(lp, "rb"))) { say("no %s\n", lp); return 2; }
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET); t = malloc((size_t)n + 1);
    if (fread(t, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(t); say("cannot read %s\n", lp); return 2; }
    fclose(f); t[n] = 0;
    for (s = t; (s = strchr(s, '"')); ) {          /* every "..." in the list is one path (no escapes in them) */
        char *e = strchr(s + 1, '"'); if (!e) break; *e = 0;
        if (nr == cap) { cap = cap ? cap * 2 : 512; rels = realloc(rels, sizeof(char *) * (size_t)cap); }
        rels[nr++] = s + 1; s = e + 1;
    }
    rc = mdl_pack(root, (const char *const *)rels, nr, outp, &raw, &packed);
    if (rc) say("packmodels: error %d (a listed file missing under %s?)\n", rc, root);
    else say("packmodels: %d files, %.1f MB -> %.1f MB, %s\n", nr, raw / 1048576.0, packed / 1048576.0, outp);
    free(rels); free(t);
    return rc ? 1 : 0;
}

/* ---------------------------------------------------------------- bbb_kit.exe --tool <name> ... */
int kit_tool_main(void) {
    int n = 0, i, ac = 0, code = 2; LPWSTR *wa = CommandLineToArgvW(GetCommandLineW(), &n); char **av = calloc((size_t)n + 1, sizeof(char *));
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!h || h == INVALID_HANDLE_VALUE || GetFileType(h) == FILE_TYPE_UNKNOWN) { if (AttachConsole(ATTACH_PARENT_PROCESS)) { freopen("CONOUT$", "w", stdout); } }          /* run from a console: write to it */
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    if (n >= 2 && !wcscmp(wa[1], L"--version")) { say("bbb_kit %s (commit %s)\n", KIT_VERSION, KIT_COMMIT); fflush(stdout); return 0; }          /* bbb_kit.exe --version */
    for (i = 2; i < n; i++) av[ac++] = narrow(wa[i]);
    {   wchar_t we[MAX_PATH]; char *e, *sl; const char *env = getenv("BBB_KIT");
        GetModuleFileNameW(NULL, we, MAX_PATH); e = narrow(we); sl = strrchr(e, '\\'); if (sl) *sl = 0; snprintf(KT_KIT, sizeof KT_KIT, "%s", e); free(e);
        if (env && *env) snprintf(KT_KIT, sizeof KT_KIT, "%s", env);
        for (i = 0; i + 1 < ac; i++) if (!strcmp(av[i], "--kit")) { snprintf(KT_KIT, sizeof KT_KIT, "%s", av[i + 1]); memmove(av + i, av + i + 2, sizeof(char *) * (size_t)(ac - i - 2)); ac -= 2; break; }
    }
    if (ac < 1) say("bbb_kit.exe --tool scan|statics|release|themes|gallery|patchgeos|packmodels [--kit <folder>] ...\n");
    else if (!strcmp(av[0], "scan")) code = tool_scan(ac - 1, av + 1);
    else if (!strcmp(av[0], "statics")) code = statics_check();
    else if (!strcmp(av[0], "release")) code = tool_release();
    else if (!strcmp(av[0], "themes")) code = tool_themes(ac > 1 && !strcmp(av[1], "--readme"));
    else if (!strcmp(av[0], "gallery")) code = tool_gallery();
    else if (!strcmp(av[0], "patchgeos")) { extern int patchgeos_main(int, char **, const char *); code = patchgeos_main(ac, av, KT_KIT); }
    else if (!strcmp(av[0], "packmodels")) code = tool_packmodels(ac - 1, av + 1);
    else if (!strcmp(av[0], "version")) { say("bbb_kit %s (commit %s)\n", KIT_VERSION, KIT_COMMIT); code = 0; }
    else say("no such tool: %s (scan, statics, release, themes, gallery, patchgeos, packmodels)\n", av[0]);
    fflush(stdout);
    if (HIDDEN_DESK) CloseDesktop(HIDDEN_DESK);
    return code;
}
