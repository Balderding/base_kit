/* kittools.c (2026-11-29, the user: "drop all the python we are moving only to C" ... "convert it to C"): the kit's
   own tools, as bbb_kit.exe --tool <name> ... (one exe: Windows' rules block new exes), in place of the Python scripts
   that were in tools\ and work\rel\:
     --tool scan [--root <folder>] [files...]   every file going into the repo (git ls-files) or under a folder (an
                                                unpacked release zip), searched for the patterns the kit must never
                                                carry; prints only file names and line numbers, never the matched text;
                                                exit 1 on any hit, 2 when a pattern file is missing
     --tool statics                             shared mutable statics in the code the worker threads run (exit 1 on a new one)
     --tool release                             release\bbb_kit_<version>.zip of the last commit (HEAD) + bbb_kit.exe; runs statics first
     --tool themes [--readme]                   the theme table (printed, or written between the markers in docs\HOW-IT-WORKS.md)
     --tool gallery                             fresh example pictures built by this exe, the README's EXAMPLES table, examples\sheet_<version>.png
     --tool settings [--check]                  docs\GUIDE.md's settings table from cport\settings_table.c; --check: the table against the sources
   The scan's patterns are NOT in this file (a repo scan would find them here): they are read at run time from the
   git-ignored work folder: work\name_out.py (the name pattern), work\rel\scan_fixed.txt ("what<TAB>regex" lines),
   work\rel\scan_words.txt (one regex a line). --words <folder> reads the two .txt files from another folder.
   Every child process runs hidden: no window, below-normal priority; the gallery's builds on a desktop of their own.
   The kit folder is the exe's folder, or --kit <folder> / BBB_KIT. */
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <time.h>
#include "draw2d.h"
#include "kinds.h"
#include "settings_table.h"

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
/* the scan's patterns, from the git-ignored files in words_dir (name, the fixed ones, the setting names): 0 read, 2 missing */
static int load_pats(const char *words_dir, Pat *P, int *pnp) {
    char p[MAX_PATH * 3]; size_t n; unsigned char *src; int np = 0;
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
    *pnp = np; return 0;
}
/* the first pattern that hits text (b, n): its kind ("name", "setting name"...), never the matched text; NULL none */
static const char *text_hit(Pat *P, int np, const unsigned char *b, long n) {
    int q; for (q = 0; q < np; q++) { long ma, mb; int slow = 0; if (re_next(&P[q].g, b, n, 0, &ma, &mb, &slow)) return P[q].what; }
    return NULL;
}
static int tool_scan(int argc, char **argv) {
    char words_dir[MAX_PATH * 3], *root = NULL; Pat P[8]; int np = 0, i, nf = 0, cap = 0, hits = 0, lp; char **files = NULL; size_t n;
    const char *env = getenv("SCAN_ROOT");
    snprintf(words_dir, sizeof words_dir, "%s\\work\\rel", KT_KIT);
    if (env && *env) root = _strdup(env);
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--root") && i + 1 < argc) { free(root); root = _strdup(argv[++i]); }
        else if (!strcmp(argv[i], "--words") && i + 1 < argc) snprintf(words_dir, sizeof words_dir, "%s", argv[++i]);
    }
    if ((lp = load_pats(words_dir, P, &np)) != 0) return lp;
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
        snprintf(p, sizeof p, "%s\\docs\\HOW-IT-WORKS.md", KT_KIT); s = (char *)read_all(p, &n);          /* the theme table moved out of README.md */
        if (!s) { say("themes: no docs\\HOW-IT-WORKS.md\n"); return 1; }
        for (r = w = 0; r < n; r++) if (!(s[r] == '\r' && r + 1 < n && s[r + 1] == '\n')) s[w++] = s[r];          /* read as text: \r\n -> \n */
        s[w] = 0;
        a = strstr(s, A); b = a ? strstr(a, B) : NULL;
        if (!a || !b) { say("docs\\HOW-IT-WORKS.md has no theme table markers\n"); free(s); return 1; }
        b_add(&o, s, (size_t)(a - s) + strlen(A)); b_str(&o, "\n"); b_add(&o, t.s, t.n); b_str(&o, "\n"); b_str(&o, b);
        if (!write_all(p, o.s, o.n)) { say("themes: docs\\HOW-IT-WORKS.md could not be written\n"); return 1; }
        say("docs\\HOW-IT-WORKS.md: %d themes written\n", rows); free(s); free(o.s); free(t.s);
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

/* ---------------------------------------------------------------- --tool styles (2026-12-02, for pixelhunter: the style
   list comes from the kit, never hard-coded): one style id a line, a tab and its display name; --json: a JSON list */
static int tool_styles(int argc, char **argv) {
    int i, json = argc > 0 && !strcmp(argv[0], "--json");
    kinds_init();
    if (json) say("[");
    for (i = 0; i < KD.nstyles; i++) {
        const KStyle *s = &KD.styles[i]; char t[128];
        if (s->title && *s->title) snprintf(t, sizeof t, "%s", s->title); else { snprintf(t, sizeof t, "%s", s->name); if (t[0] >= 'a' && t[0] <= 'z') t[0] = (char)(t[0] - 32); }
        if (json) say("%s{\"id\": \"%s\", \"name\": \"%s\"}", i ? ", " : "", s->name, t); else say("%s\t%s\n", s->name, t);
    }
    if (json) say("]\n");
    return 0;
}

/* ---------------------------------------------------------------- --tool importmodels (2026-12-02, plan item 0.9)
   The checks every model from pixelhunter passes before it may come into the kit. Reads, never writes, pixelhunter's
   files; writes bbb_accepted.tsv, bbb_rejected.tsv and bbb_ai_review.tsv in the inbox. A model folder is one holding
   pixelhunter_manifest.tsv (the source of truth; spec in pixelhunter's PLAN-capable.md item 1); a folder without one
   is checked from the inbox's INDEX.tsv (the 12-01 format), with no file hashes and its AI status unknown.
   Rejected: a licence not exactly "CC0"; a source host not in IMP_HOSTS (printables.com only with licence id 7 in its
   evidence); a style the kit does not have; a scan-pattern hit (trademark, setting or name words) in the manifest,
   SOURCE and LICENSE texts, file names or page; a missing file, or a size or SHA-256 not as the manifest says; a folder
   not in any pixelhunter_sent_*.tsv or with another manifest_sha256 there; a sent row whose folder is missing.
   Listed for the user, not accepted: ai_made 1 (AI-generated) or 2 (made with AI-assisted tools), or unknown.
   Skipped, not read: a folder whose name starts with '.', or holding a PIXELHUNTER_INCOMPLETE marker.
   bbb_kit.exe --tool importmodels --inbox <folder> [--words <folder>]; exit 0 all accepted or for review, 1 any
   rejected, 2 the inbox or the patterns could not be read. Converting accepted models for the kit is a later step. */
typedef struct { const char *host; int need_id7; const char *owner; } ImpHost;          /* owner: a host shared by many owners is allowed only under this path (the page URL must start with it) */
static const ImpHost IMP_HOSTS[] = { { "grab3d.com", 0, NULL }, { "polyhaven.com", 0, NULL }, { "kenney.nl", 0, NULL }, { "printables.com", 1, NULL },
    { "raw.githubusercontent.com", 0, "/KayKit-Game-Assets/" } };          /* KayKit's CC0 packs only, never the whole host */
/* the path of a URL after its host ("/owner/repo/..."), or "" */
static const char *url_path(const char *u) { const char *p = strstr(u, "://"); p = p ? p + 3 : u; while (*p && *p != '/') p++; return p; }
static int owner_ok(const ImpHost *ho, const char *page) { return !ho->owner || (page && *page && !_strnicmp(url_path(page), ho->owner, strlen(ho->owner))); }
static int sha256_hex(const unsigned char *d, size_t n, char out[65]) {
    BCRYPT_ALG_HANDLE a = NULL; BCRYPT_HASH_HANDLE h = NULL; unsigned char md[32]; int i, ok = 0;
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) return 0;
    if (BCryptCreateHash(a, &h, NULL, 0, NULL, 0, 0) == 0) {
        size_t o = 0; ok = 1;
        while (o < n && ok) { ULONG k = (ULONG)(n - o > 0x40000000 ? 0x40000000 : n - o); if (BCryptHashData(h, (PUCHAR)d + o, k, 0) != 0) ok = 0; o += k; }
        if (ok && BCryptFinishHash(h, md, 32, 0) != 0) ok = 0;
        BCryptDestroyHash(h);
    }
    BCryptCloseAlgorithmProvider(a, 0);
    if (ok) { for (i = 0; i < 32; i++) sprintf(out + 2 * i, "%02x", md[i]); out[64] = 0; }          /* safestr-ok: 2 hex digits into a 65-byte buffer */
    return ok;
}
/* a TSV text as rows of cells (tabs and line ends cut in place); rows[0] the header */
typedef struct { char **c; int n; } TRow;
static int tsv_rows(char *t, TRow **rows) {
    int nr = 0, cap = 0; char *l = t;
    *rows = NULL;
    while (l && *l) {
        char *e = strchr(l, '\n'), *c; TRow r = { NULL, 0 }; int cc = 0;
        if (e) *e = 0; { size_t k = strlen(l); if (k && l[k - 1] == '\r') l[k - 1] = 0; }
        if (*l) {
            for (c = l;;) { char *tb = strchr(c, '\t'); if (r.n == cc) { cc = cc ? cc * 2 : 16; r.c = realloc(r.c, sizeof(char *) * (size_t)cc); } r.c[r.n++] = c; if (!tb) break; *tb = 0; c = tb + 1; }
            if (nr == cap) { cap = cap ? cap * 2 : 64; *rows = realloc(*rows, sizeof(TRow) * (size_t)cap); } (*rows)[nr++] = r;
        }
        l = e ? e + 1 : NULL;
    }
    return nr;
}
static int tsv_col(const TRow *h, const char *name) { int i; for (i = 0; i < h->n; i++) if (!strcmp(h->c[i], name)) return i; return -1; }
static const char *cell(const TRow *r, int i) { return i >= 0 && i < r->n ? r->c[i] : ""; }
static void tsv_free(TRow *rows, int n) { int i; for (i = 0; i < n; i++) free(rows[i].c); free(rows); }
static void tsv_clean(KtBuf *b, const char *s) { for (; *s; s++) { char c = *s == '\t' || *s == '\n' || *s == '\r' ? ' ' : *s; b_add(b, &c, 1); } }
static const ImpHost *imp_host(const char *h) {
    size_t i; char t[256]; snprintf(t, sizeof t, "%s", h); for (i = 0; t[i]; i++) t[i] = (char)lc((unsigned char)t[i]);
    if (!strncmp(t, "www.", 4)) memmove(t, t + 4, strlen(t + 4) + 1);
    for (i = 0; i < sizeof IMP_HOSTS / sizeof IMP_HOSTS[0]; i++) if (!strcmp(t, IMP_HOSTS[i].host)) return &IMP_HOSTS[i];
    return NULL;
}
static const char *url_host(const char *u, char *out, size_t cap) {
    const char *p = strstr(u, "://"), *e; size_t k; p = p ? p + 3 : u; e = p; while (*e && *e != '/' && *e != '?' && *e != '#') e++;
    k = (size_t)(e - p); if (k >= cap) k = cap - 1; memcpy(out, p, k); out[k] = 0; return out;
}
static RProg ID7; static int ID7_OK;
static int has_id7(const char *ev) {          /* the evidence names licence id 7 (CC0 on that site) */
    long a, b; int slow = 0;
    if (!ID7_OK) ID7_OK = re_compile("licen[cs]e[ _-]?id\\W{0,3}7\\b", &ID7) ? 1 : -1;
    return ID7_OK > 0 && re_next(&ID7, (const unsigned char *)ev, (long)strlen(ev), 0, &a, &b, &slow);
}
typedef struct { KtBuf acc, rej, ai; int nacc, nrej, nai, nskip; Pat *P; int np; int last; char lastwhy[600], laststyle[128], lastmodel[256]; } Imp;          /* last*: the verdict imp_out gave last (convertmodels reads it) */
static void imp_out(Imp *im, int what, const char *folder, const char *style, const char *model, const char *why) {
    KtBuf *b = what == 0 ? &im->acc : what == 1 ? &im->rej : &im->ai; int *c = what == 0 ? &im->nacc : what == 1 ? &im->nrej : &im->nai;
    tsv_clean(b, folder); b_str(b, "\t"); tsv_clean(b, style); b_str(b, "\t"); tsv_clean(b, model); b_str(b, "\t"); tsv_clean(b, why); b_str(b, "\n"); (*c)++;
    im->last = what; snprintf(im->lastwhy, sizeof im->lastwhy, "%s", why); snprintf(im->laststyle, sizeof im->laststyle, "%s", style); snprintf(im->lastmodel, sizeof im->lastmodel, "%s", model);
}
static const char *imp_text_hit(Imp *im, const char *s) { return text_hit(im->P, im->np, (const unsigned char *)s, (long)strlen(s)); }
/* SOURCE* / LICENSE* text files in a folder: the first scan-pattern hit, or NULL */
static const char *imp_source_hit(Imp *im, const char *dir) {
    char pat[MAX_PATH * 3]; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w; const char *hit = NULL;
    snprintf(pat, sizeof pat, "%s\\*", dir); w = wide(pat); h = FindFirstFileW(w, &fd); free(w);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    do { char *nm = narrow(fd.cFileName);
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (!_strnicmp(nm, "SOURCE", 6) || !_strnicmp(nm, "LICENSE", 7) || !_strnicmp(nm, "LICENCE", 7))) {
            char full[MAX_PATH * 3]; size_t n; unsigned char *b; snprintf(full, sizeof full, "%s\\%s", dir, nm); b = read_all(full, &n);
            if (b) { hit = text_hit(im->P, im->np, b, (long)n); free(b); }
        }
        free(nm);
    } while (!hit && FindNextFileW(h, &fd));
    FindClose(h); return hit;
}
typedef struct { char folder[MAX_PATH]; char sha[80]; int seen; } SentRow;
/* one model folder with a manifest: 0 accepted, 1 rejected, 2 for the user (AI) */
static void imp_folder(Imp *im, const char *inbox, const char *rel, SentRow *sent, int nsent) {
    char dir[MAX_PATH * 3], mp[MAX_PATH * 3], why[600] = "", sha[65], style[128] = "", model[256] = ""; size_t n; unsigned char *m; TRow *R = NULL; int nr, i, ai = 0;
    snprintf(dir, sizeof dir, "%s\\%s", inbox, rel); snprintf(mp, sizeof mp, "%s\\pixelhunter_manifest.tsv", dir);
    m = read_all(mp, &n);
    if (!m) { imp_out(im, 1, rel, "", "", "manifest unreadable"); return; }
    if (!sha256_hex(m, n, sha)) { free(m); imp_out(im, 1, rel, "", "", "manifest could not be hashed"); return; }
    {   int k, found = 0; for (k = 0; k < nsent; k++) if (!_stricmp(sent[k].folder, rel)) { found = 1; sent[k].seen = 1; if (_stricmp(sent[k].sha, sha)) snprintf(why, sizeof why, "manifest_sha256 differs from its pixelhunter_sent row"); }
        if (!found) snprintf(why, sizeof why, "not in any pixelhunter_sent_*.tsv"); }
    if (!why[0]) { const char *h = text_hit(im->P, im->np, m, (long)n); if (h) snprintf(why, sizeof why, "the manifest has a %s pattern", h); }
    nr = tsv_rows((char *)m, &R);
    if (!why[0] && nr < 2) snprintf(why, sizeof why, "the manifest has no rows");
    if (!why[0]) {
        const TRow *H = &R[0]; int cv = tsv_col(H, "format_version"), cm = tsv_col(H, "model"), cs = tsv_col(H, "style"), cf = tsv_col(H, "file"), csh = tsv_col(H, "sha256"), cb = tsv_col(H, "bytes"),
            cp = tsv_col(H, "page_url"), ch = tsv_col(H, "source_host"), cl = tsv_col(H, "licence"), ce = tsv_col(H, "evidence"), ca = tsv_col(H, "ai_made");
        if (cv < 0 || cm < 0 || cs < 0 || cf < 0 || csh < 0 || cb < 0 || ch < 0 || cl < 0 || ca < 0) snprintf(why, sizeof why, "the manifest lacks a column of the spec");
        for (i = 1; i < nr && !why[0]; i++) {
            const TRow *r = &R[i]; const ImpHost *ho; char fp[MAX_PATH * 3], fs[65]; size_t fn; unsigned char *fd; const char *h;
            if (strcmp(cell(r, cv), "1")) { snprintf(why, sizeof why, "format_version %s, not 1", cell(r, cv)); break; }
            if (i == 1) { snprintf(style, sizeof style, "%s", cell(r, cs)); snprintf(model, sizeof model, "%s", cell(r, cm)); }
            if (strcmp(cell(r, cl), "CC0")) { snprintf(why, sizeof why, "licence \"%s\", not exactly CC0 (%s)", cell(r, cl), cell(r, cf)); break; }
            if (!(ho = imp_host(cell(r, ch)))) { snprintf(why, sizeof why, "source host %s is not on the allowlist", cell(r, ch)); break; }
            if (ho->need_id7 && !has_id7(cell(r, ce))) { snprintf(why, sizeof why, "%s without licence id 7 in its evidence", ho->host); break; }
            if (!owner_ok(ho, cp >= 0 ? cell(r, cp) : "")) { snprintf(why, sizeof why, "%s is allowed only under %s", ho->host, ho->owner); break; }
            if (cp >= 0 && *cell(r, cp)) { char uh[256]; url_host(cell(r, cp), uh, sizeof uh); if (imp_host(uh) != ho) { snprintf(why, sizeof why, "page_url's host is not its source_host"); break; } }
            if (!kd_style(cell(r, cs))) { snprintf(why, sizeof why, "style \"%s\" is not a style of the kit", cell(r, cs)); break; }
            if ((h = imp_text_hit(im, cell(r, cf))) != NULL) { snprintf(why, sizeof why, "a file name has a %s pattern", h); break; }
            if (strchr(cell(r, cf), '\\') || strchr(cell(r, cf), '/') || strstr(cell(r, cf), "..")) { snprintf(why, sizeof why, "file %s is not a plain name in the folder", cell(r, cf)); break; }
            snprintf(fp, sizeof fp, "%s\\%s", dir, cell(r, cf)); fd = read_all(fp, &fn);
            if (!fd) { snprintf(why, sizeof why, "file %s is missing", cell(r, cf)); break; }
            if ((unsigned long long)fn != strtoull(cell(r, cb), NULL, 10)) snprintf(why, sizeof why, "file %s is %llu bytes, the manifest says %s", cell(r, cf), (unsigned long long)fn, cell(r, cb));
            else if (!sha256_hex(fd, fn, fs) || _stricmp(fs, cell(r, csh))) snprintf(why, sizeof why, "file %s's SHA-256 is not the manifest's", cell(r, cf));
            free(fd);
            if (strcmp(cell(r, ca), "0")) ai = ai ? ai : (!strcmp(cell(r, ca), "1") ? 1 : !strcmp(cell(r, ca), "2") ? 2 : 3);
        }
    }
    if (!why[0]) { const char *h = imp_source_hit(im, dir); if (h) snprintf(why, sizeof why, "a SOURCE or LICENSE file has a %s pattern", h); }
    if (why[0]) imp_out(im, 1, rel, style, model, why);
    else if (ai) imp_out(im, 2, rel, style, model, ai == 1 ? "ai_made 1: AI-generated" : ai == 2 ? "ai_made 2: made with AI-assisted tools" : "ai_made not 0, 1 or 2");
    else imp_out(im, 0, rel, style, model, "ok");
    tsv_free(R, nr); free(m);
}
static int imp_has(const char *dir, const char *name) { char p[MAX_PATH * 3]; snprintf(p, sizeof p, "%s\\%s", dir, name); return exists(p); }
/* the folders under inbox\rel: model folders (with a manifest) checked, the rest walked; '.' folders and INCOMPLETE ones skipped */
static void imp_walk(Imp *im, const char *inbox, const char *rel, SentRow *sent, int nsent, char ***nomf, int *nn, int *nc) {
    char pat[MAX_PATH * 3], dir[MAX_PATH * 3]; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w;
    snprintf(dir, sizeof dir, "%s%s%s", inbox, *rel ? "\\" : "", rel);
    snprintf(pat, sizeof pat, "%s\\*", dir); w = wide(pat); h = FindFirstFileW(w, &fd); free(w);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char *nm = narrow(fd.cFileName), sub[MAX_PATH * 3], subrel[MAX_PATH];
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && strcmp(nm, ".") && strcmp(nm, "..")) {
            snprintf(sub, sizeof sub, "%s\\%s", dir, nm); snprintf(subrel, sizeof subrel, "%s%s%s", rel, *rel ? "\\" : "", nm);
            if (nm[0] == '.') { say("skipped (a '.' folder): %s\n", subrel); im->nskip++; }
            else if (imp_has(sub, "PIXELHUNTER_INCOMPLETE")) { say("skipped (PIXELHUNTER_INCOMPLETE): %s\n", subrel); im->nskip++; }
            else if (imp_has(sub, "pixelhunter_manifest.tsv")) imp_folder(im, inbox, subrel, sent, nsent);
            else { int before = *nn; imp_walk(im, inbox, subrel, sent, nsent, nomf, nn, nc);
                   if (*nn == before && *rel) { WIN32_FIND_DATAW f2; HANDLE h2; char p2[MAX_PATH * 3]; int files = 0; wchar_t *w2;          /* a leaf with files and no manifest: INDEX.tsv's to check */
                       snprintf(p2, sizeof p2, "%s\\*", sub); w2 = wide(p2); h2 = FindFirstFileW(w2, &f2); free(w2);
                       if (h2 != INVALID_HANDLE_VALUE) { do { if (!(f2.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) files = 1; } while (!files && FindNextFileW(h2, &f2)); FindClose(h2); }
                       if (files) { if (*nn == *nc) { *nc = *nc ? *nc * 2 : 32; *nomf = realloc(*nomf, sizeof(char *) * (size_t)*nc); } (*nomf)[(*nn)++] = _strdup(subrel); } } }
        }
        free(nm);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
/* the sent indexes (pixelhunter_sent_*.tsv in the inbox): folder -> manifest_sha256; the row count */
static int imp_sent_load(const char *inbox, SentRow **psent) {
    char p[MAX_PATH * 3]; int nsent = 0, scap = 0; SentRow *sent = NULL; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w;
    snprintf(p, sizeof p, "%s\\pixelhunter_sent_*.tsv", inbox); w = wide(p); h = FindFirstFileW(w, &fd); free(w);
    if (h != INVALID_HANDLE_VALUE) { do { char *nm = narrow(fd.cFileName), full[MAX_PATH * 3]; size_t n; unsigned char *t; TRow *R; int nr, cf, cs, k;
        snprintf(full, sizeof full, "%s\\%s", inbox, nm); t = read_all(full, &n);
        if (t) { nr = tsv_rows((char *)t, &R); cf = nr ? tsv_col(&R[0], "folder") : -1; cs = nr ? tsv_col(&R[0], "manifest_sha256") : -1;
            if (cf < 0 || cs < 0) say("importmodels: %s lacks the folder or manifest_sha256 column; its rows are not used\n", nm);
            else for (k = 1; k < nr; k++) { if (nsent == scap) { scap = scap ? scap * 2 : 128; sent = realloc(sent, sizeof(SentRow) * (size_t)scap); }
                snprintf(sent[nsent].folder, sizeof sent[nsent].folder, "%s", cell(&R[k], cf)); { char *c; for (c = sent[nsent].folder; *c; c++) if (*c == '/') *c = '\\'; }
                snprintf(sent[nsent].sha, sizeof sent[nsent].sha, "%s", cell(&R[k], cs)); sent[nsent].seen = 0; nsent++; }
            tsv_free(R, nr); free(t); }
        free(nm); } while (FindNextFileW(h, &fd)); FindClose(h); }
    *psent = sent; return nsent;
}
/* one folder without a manifest, checked from the inbox's INDEX.tsv (rows R, nr of them, R[0] the header) */
static void imp_index_one(Imp *im, const char *inbox, TRow *R, int nr, const char *rel) {
    int cs = nr ? tsv_col(&R[0], "style") : -1, cn = nr ? tsv_col(&R[0], "name") : -1, cf = nr ? tsv_col(&R[0], "file") : -1, cp = nr ? tsv_col(&R[0], "source_page") : -1, cl = nr ? tsv_col(&R[0], "licence") : -1, k;
    const TRow *r = NULL; char why[400] = "", uh[256]; const ImpHost *ho; const char *h;
    for (k = 1; k < nr && !r && cf >= 0; k++) { char d[MAX_PATH]; char *s; snprintf(d, sizeof d, "%s", cell(&R[k], cf)); s = strrchr(d, '\\'); if (s) *s = 0; if (!_stricmp(d, rel)) r = &R[k]; }
    if (!r) snprintf(why, sizeof why, "no manifest and no INDEX.tsv row");
    else if (strcmp(cell(r, cl), "CC0")) snprintf(why, sizeof why, "licence \"%s\", not exactly CC0", cell(r, cl));
    else if (!(ho = imp_host(url_host(cell(r, cp), uh, sizeof uh)))) snprintf(why, sizeof why, "source host %s is not on the allowlist", uh);
    else if (ho->need_id7) snprintf(why, sizeof why, "%s needs a manifest with licence id 7 evidence", ho->host);
    else if (!owner_ok(ho, cell(r, cp))) snprintf(why, sizeof why, "%s is allowed only under %s", ho->host, ho->owner);
    else if (!kd_style(cell(r, cs))) snprintf(why, sizeof why, "style \"%s\" is not a style of the kit", cell(r, cs));
    else if ((h = imp_text_hit(im, cell(r, cn))) != NULL || (h = imp_text_hit(im, cell(r, cf))) != NULL || (h = imp_text_hit(im, cell(r, cp))) != NULL) snprintf(why, sizeof why, "the INDEX row has a %s pattern", h);
    else { char d[MAX_PATH * 3]; snprintf(d, sizeof d, "%s\\%s", inbox, rel); if ((h = imp_source_hit(im, d)) != NULL) snprintf(why, sizeof why, "a SOURCE or LICENSE file has a %s pattern", h); }
    if (why[0]) imp_out(im, 1, rel, r ? cell(r, cs) : "", r ? cell(r, cn) : "", why);
    else imp_out(im, 2, rel, cell(r, cs), cell(r, cn), "no manifest: AI status unknown");
}
/* convertmodels (convmodels.c): importmodels' checks for the given folders of an inbox (rels relative to it), each as
   importmodels judges it: verdict[i] 0 accepted, 1 rejected, 2 for the user (AI); why/style/model as its TSV line
   (each a malloc'd text the caller frees). A folder that is not a model folder (no manifest, and files of its own) is
   checked from INDEX.tsv as importmodels does. Returns 0, or 2 when the scan patterns could not be read. */
int kt_import_checks(const char *inbox, const char *words_dir, int n, const char *const *rels, int *verdict, char **why, char **style, char **model) {
    Pat P[8]; int np = 0, nsent, i, nr = 0; Imp im; SentRow *sent = NULL; char p[MAX_PATH * 3]; size_t tn; unsigned char *t; TRow *R = NULL;
    if (load_pats(words_dir, P, &np) != 0) return 2;
    kinds_init();
    memset(&im, 0, sizeof im); im.P = P; im.np = np;
    nsent = imp_sent_load(inbox, &sent);
    snprintf(p, sizeof p, "%s\\INDEX.tsv", inbox); t = read_all(p, &tn); if (t) nr = tsv_rows((char *)t, &R);
    for (i = 0; i < n; i++) {
        char d[MAX_PATH * 3];
        snprintf(d, sizeof d, "%s\\%s", inbox, rels[i]);
        if (!exists(d)) imp_out(&im, 1, rels[i], "", "", "the folder is missing");
        else if (imp_has(d, "PIXELHUNTER_INCOMPLETE")) imp_out(&im, 1, rels[i], "", "", "the folder has a PIXELHUNTER_INCOMPLETE marker");
        else if (imp_has(d, "pixelhunter_manifest.tsv")) imp_folder(&im, inbox, rels[i], sent, nsent);
        else imp_index_one(&im, inbox, R, nr, rels[i]);
        verdict[i] = im.last; why[i] = _strdup(im.lastwhy); style[i] = _strdup(im.laststyle); model[i] = _strdup(im.lastmodel);
    }
    if (R) tsv_free(R, nr); free(t); free(sent); free(im.acc.s); free(im.rej.s); free(im.ai.s);
    return 0;
}
static int tool_importmodels(int argc, char **argv) {
    char inbox[MAX_PATH * 3] = "", words_dir[MAX_PATH * 3], p[MAX_PATH * 3]; Pat P[8]; int np = 0, i, lp, nsent = 0, nn = 0, nc = 0; Imp im; SentRow *sent = NULL; char **nomf = NULL;
    snprintf(words_dir, sizeof words_dir, "%s\\work\\rel", KT_KIT);
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--inbox") && i + 1 < argc) snprintf(inbox, sizeof inbox, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--words") && i + 1 < argc) snprintf(words_dir, sizeof words_dir, "%s", argv[++i]);
    }
    if (!inbox[0] || !exists(inbox)) { say("importmodels: give --inbox <folder> (an existing folder)\n"); return 2; }
    if ((lp = load_pats(words_dir, P, &np)) != 0) return 2;
    kinds_init();
    memset(&im, 0, sizeof im); im.P = P; im.np = np;
    b_str(&im.acc, "folder\tstyle\tmodel\tnote\n"); b_str(&im.rej, "folder\tstyle\tmodel\twhy\n"); b_str(&im.ai, "folder\tstyle\tmodel\tai\n");
    nsent = imp_sent_load(inbox, &sent);
    imp_walk(&im, inbox, "", sent, nsent, &nomf, &nn, &nc);
    for (i = 0; i < nsent; i++) if (!sent[i].seen) {          /* listed as sent, no manifest folder found there */
        char d[MAX_PATH * 3]; snprintf(d, sizeof d, "%s\\%s", inbox, sent[i].folder);
        if (sent[i].folder[0] == '.' || !exists(d)) imp_out(&im, 1, sent[i].folder, "", "", "in a pixelhunter_sent index, but the folder is missing");
    }
    if (nn) {          /* folders without a manifest: the 12-01 INDEX.tsv */
        size_t n; unsigned char *t; TRow *R = NULL; int nr = 0, j;
        snprintf(p, sizeof p, "%s\\INDEX.tsv", inbox); t = read_all(p, &n);
        if (t) nr = tsv_rows((char *)t, &R);
        for (j = 0; j < nn; j++) { imp_index_one(&im, inbox, R, nr, nomf[j]); free(nomf[j]); }
        tsv_free(R, nr); free(t); free(nomf);
    }
    snprintf(p, sizeof p, "%s\\bbb_accepted.tsv", inbox); if (!write_all(p, im.acc.s, im.acc.n)) say("importmodels: %s could not be written\n", p);
    snprintf(p, sizeof p, "%s\\bbb_rejected.tsv", inbox); if (!write_all(p, im.rej.s, im.rej.n)) say("importmodels: %s could not be written\n", p);
    snprintf(p, sizeof p, "%s\\bbb_ai_review.tsv", inbox); if (!write_all(p, im.ai.s, im.ai.n)) say("importmodels: %s could not be written\n", p);
    say("importmodels: %d accepted, %d rejected, %d for the user (AI), %d skipped; bbb_accepted.tsv, bbb_rejected.tsv, bbb_ai_review.tsv in %s\n", im.nacc, im.nrej, im.nai, im.nskip, inbox);
    free(im.acc.s); free(im.rej.s); free(im.ai.s); free(sent);
    return im.nrej ? 1 : 0;
}

/* ---------------------------------------------------------------- --tool prove (2026-12-02, in place of work\rest\proof_set.py)
   A fixed set of bases built hidden, one after another, by this exe (or --exe), each STL's SHA-256 written to
   out\proof\<name>.tsv; with --base <name> each base is compared with that earlier run (SAME / DIFFERENT).
   Sets: classic (the old proof set: 25sq 40 100 160 x urban badlands graveyard, seed pf7k2), quick (25 styles x 60 mm
   x seed pf7k2), full (25 styles x 30 60 100 mm x seeds pf7k2 rv1 k3m9q). The environment passes to every build, so
   KIT_* switches can be set for a run; --all-new-off sets KIT_<NAME>=0 for every newer look (settings_table.c). Exit 0 all built (and all SAME with --base), 1 a build failed or differed, 2 usage. */
static const char *PROVE_SEEDS[] = { "pf7k2", "rv1", "k3m9q" };
/* the scene checks of a build: the last line of its audit file (BBB_AUDIT), key -> count; -1 when not found */
static int audit_val(const char *line, const char *key) { char k[64]; const char *p; snprintf(k, sizeof k, "\"%s\": ", key); p = line ? strstr(line, k) : NULL; return p ? atoi(p + strlen(k)) : -1; }
static int tool_prove(int argc, char **argv) {
    const char *set = "quick", *name = NULL, *base = NULL; int all_new_off = 0; char exe[MAX_PATH * 3], dir[MAX_PATH * 3], p[MAX_PATH * 3]; int i, s, z, q, nb = 0, bad = 0, same = 0, cmp = 0;
    const char *SZ[4]; int nsz = 0, nseed = 1, nst = 0, tot_sg = 0, tot_mc = 0, tot_ps = 0, tot_po[4] = { 0 }, tot_ki[4] = { 0 }; const char *ST[64]; KtBuf out = { 0 }; TRow *B = NULL; int nbr = 0; unsigned char *bt = NULL; size_t bn;
    { wchar_t we[MAX_PATH]; char *e; GetModuleFileNameW(NULL, we, MAX_PATH); e = narrow(we); snprintf(exe, sizeof exe, "%s", e); free(e); }
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--set") && i + 1 < argc) set = argv[++i];
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) name = argv[++i];
        else if (!strcmp(argv[i], "--base") && i + 1 < argc) base = argv[++i];
        else if (!strcmp(argv[i], "--exe") && i + 1 < argc) snprintf(exe, sizeof exe, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--all-new-off")) all_new_off = 1;          /* every newer look off (settings_table.c): KIT_<NAME>=0 for each, passed to every build as if set by hand */
        else { say("prove: unknown option %s\n", argv[i]); return 2; }
    }
    if (!name) { say("bbb_kit.exe --tool prove --name <run> [--set classic|quick|full] [--base <earlier run>] [--exe <bbb_kit.exe>] [--all-new-off]\n"); return 2; }
    kinds_init();
    if (!strcmp(set, "classic")) { static const char *C[] = { "urban", "badlands", "graveyard" }; SZ[0] = "25sq"; SZ[1] = "40"; SZ[2] = "100"; SZ[3] = "160"; nsz = 4; for (i = 0; i < 3; i++) ST[nst++] = C[i]; }
    else if (!strcmp(set, "quick") || !strcmp(set, "full")) {
        for (i = 0; i < KD.nstyles && nst < 64; i++) ST[nst++] = KD.styles[i].name;
        if (!strcmp(set, "quick")) { SZ[0] = "60"; nsz = 1; } else { SZ[0] = "30"; SZ[1] = "60"; SZ[2] = "100"; nsz = 3; nseed = 3; }
    } else { say("prove: --set is classic, quick or full\n"); return 2; }
    snprintf(dir, sizeof dir, "%s\\out\\proof", KT_KIT); mkdirs(dir);
    if (all_new_off) { char t[512]; settings_all_new_off(); say("prove %s: --all-new-off: %s\n", name, settings_all_new_off_text(t, (int)sizeof t)); }
    if (base) { snprintf(p, sizeof p, "%s\\%s.tsv", dir, base); bt = read_all(p, &bn); if (!bt) { say("prove: no earlier run %s\n", p); return 2; } nbr = tsv_rows((char *)bt, &B); }
    b_str(&out, "style\tsize\tseed\tsha256\tsecs\tsubject_gone\tmetal_cut\tpath_steps\tprops_only\tkept_inside\n");
    say("prove %s: set %s, %d bases, exe %s%s%s\n", name, set, nst * nsz * nseed, exe, base ? ", against " : "", base ? base : "");
    for (q = 0; q < nseed; q++) for (z = 0; z < nsz; z++) for (s = 0; s < nst; s++) {
        const char *seed = !strcmp(set, "classic") ? "pf7k2" : PROVE_SEEDS[q]; char od[MAX_PATH * 3], cmd[MAX_PATH * 4], sh[65] = "NO-STL"; DWORD t0 = GetTickCount(); int rc;
        snprintf(od, sizeof od, "%s\\%s\\%s_%s_%s", dir, name, ST[s], SZ[z], seed); mkdirs(od);
        SetEnvironmentVariableA("BBB_OUT_ROOT", od);
        { char af[MAX_PATH * 3]; snprintf(af, sizeof af, "%s\\audit.jsonl", od); SetEnvironmentVariableA("BBB_AUDIT", af); }          /* the scene checks: the audit's last line is this build's */
        { char lf[MAX_PATH * 3]; snprintf(lf, sizeof lf, "%s\\subj.log", od); SetEnvironmentVariableA("BBB_SUBJ_LOG", lf); }          /* subject_ring's notes for this base (written only with it on) */
        snprintf(cmd, sizeof cmd, "\"%s\" --job build %s --size %s --picks %s:1", exe, ST[s], SZ[z], seed);
        rc = run_cap(cmd, NULL, 0, NULL);
        {   /* the STL under od\picked_*: the newest one */
            char pat[MAX_PATH * 3], best[MAX_PATH * 3] = ""; WIN32_FIND_DATAW fd; HANDLE h; wchar_t *w; snprintf(pat, sizeof pat, "%s\\picked_*", od); w = wide(pat); h = FindFirstFileW(w, &fd); free(w);
            if (h != INVALID_HANDLE_VALUE) { do { char *nm = narrow(fd.cFileName); if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { char sp[MAX_PATH * 3]; WIN32_FIND_DATAW f2; HANDLE h2; wchar_t *w2;
                    snprintf(sp, sizeof sp, "%s\\%s\\*.stl", od, nm); w2 = wide(sp); h2 = FindFirstFileW(w2, &f2); free(w2);
                    if (h2 != INVALID_HANDLE_VALUE) { char *n2 = narrow(f2.cFileName); snprintf(best, sizeof best, "%s\\%s\\%s", od, nm, n2); free(n2); FindClose(h2); } }
                free(nm); } while (FindNextFileW(h, &fd)); FindClose(h); }
            if (best[0]) { size_t n; unsigned char *d = read_all(best, &n); if (d) { if (!sha256_hex(d, n, sh)) snprintf(sh, sizeof sh, "NO-HASH"); free(d); } }
        }
        {   double secs = (GetTickCount() - t0) / 1000.0; const char *was = NULL; int k, sg = -1, mc = -1, ps = -1, po = -1, ki = -1;
            {   char af[MAX_PATH * 3]; size_t an; unsigned char *at; snprintf(af, sizeof af, "%s\\audit.jsonl", od); at = read_all(af, &an);
                if (at) { char *last = NULL, *l = (char *)at; while (l && *l) { char *e = strchr(l, '\n'); if (e) *e = 0; if (*l == '{') last = l; l = e ? e + 1 : NULL; }
                    sg = audit_val(last, "subject_gone"); mc = audit_val(last, "metal_cut"); ps = audit_val(last, "path_steps"); po = audit_val(last, "props_only"); ki = audit_val(last, "kept_inside"); free(at); } }
            if (sg > 0) tot_sg++; if (mc > 0) tot_mc += mc; if (ps > 0) tot_ps += ps; if (po > 0) tot_po[z]++; if (ki > 0) tot_ki[z]++;
            if (!strcmp(sh, "NO-STL") || !strcmp(sh, "NO-HASH")) bad++;
            b_fmt(&out, "%s\t%s\t%s\t%s\t%.1f\t%d\t%d\t%d\t%d\t%d\n", ST[s], SZ[z], seed, sh, secs, sg, mc, ps, po, ki); nb++;
            for (k = 1; k < nbr && !was; k++) if (!strcmp(cell(&B[k], 0), ST[s]) && !strcmp(cell(&B[k], 1), SZ[z]) && !strcmp(cell(&B[k], 2), seed)) was = cell(&B[k], 3);
            if (base) { cmp++; if (was && !strcmp(was, sh)) same++; else bad++; }
            say("%-12s %-5s %-6s %.12s %5.1fs exit %d  subject_gone %d metal_cut %d path_steps %d props_only %d kept_inside %d%s\n", ST[s], SZ[z], seed, sh, secs, rc, sg, mc, ps, po, ki, base ? (was ? (!strcmp(was, sh) ? "  SAME" : "  DIFFERENT") : "  (not in the earlier run)") : "");
        }
    }
    SetEnvironmentVariableA("BBB_OUT_ROOT", NULL); SetEnvironmentVariableA("BBB_AUDIT", NULL); SetEnvironmentVariableA("BBB_SUBJ_LOG", NULL);
    say("prove %s: scene checks: %d bases lost their subject, %d metal pieces cut, %d path steps\n", name, tot_sg, tot_mc, tot_ps);
    {   int tp = 0; for (z = 0; z < nsz; z++) tp += tot_po[z];          /* bases with no theme's subject laid (the audit's props_only), by size */
        say("prove %s: props only: %d bases", name, tp); for (z = 0; z < nsz; z++) say("%s%s mm %d", z ? ", " : " (", SZ[z], tot_po[z]); say(")\n");
        tp = 0; for (z = 0; z < nsz; z++) tp += tot_ki[z];          /* subject_ring: subjects kept inside the model space by the old fallback, by size */
        say("prove %s: kept inside the model space: %d bases", name, tp); for (z = 0; z < nsz; z++) say("%s%s mm %d", z ? ", " : " (", SZ[z], tot_ki[z]); say(")\n"); }
    snprintf(p, sizeof p, "%s\\%s.tsv", dir, name); if (!write_all(p, out.s, out.n)) { say("prove: %s could not be written\n", p); bad++; }
    if (base) say("prove %s: %d/%d byte-identical with %s\n", name, same, cmp, base);
    say("prove %s: %d bases -> %s\n", name, nb, p);
    free(out.s); if (B) tsv_free(B, nbr); free(bt);
    return bad ? 1 : 0;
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
    if (ac < 1) say("bbb_kit.exe --tool scan|statics|release|themes|gallery|patchgeos|packmodels|version|styles|importmodels|convertmodels|prove|settings [--kit <folder>] ...\n");
    else if (!strcmp(av[0], "scan")) code = tool_scan(ac - 1, av + 1);
    else if (!strcmp(av[0], "statics")) code = statics_check();
    else if (!strcmp(av[0], "release")) code = tool_release();
    else if (!strcmp(av[0], "themes")) code = tool_themes(ac > 1 && !strcmp(av[1], "--readme"));
    else if (!strcmp(av[0], "gallery")) code = tool_gallery();
    else if (!strcmp(av[0], "patchgeos")) { extern int patchgeos_main(int, char **, const char *); code = patchgeos_main(ac, av, KT_KIT); }
    else if (!strcmp(av[0], "packmodels")) code = tool_packmodels(ac - 1, av + 1);
    else if (!strcmp(av[0], "version")) { say("bbb_kit %s (commit %s)\n", KIT_VERSION, KIT_COMMIT); code = 0; }
    else if (!strcmp(av[0], "styles")) code = tool_styles(ac - 1, av + 1);
    else if (!strcmp(av[0], "importmodels")) code = tool_importmodels(ac - 1, av + 1);
    else if (!strcmp(av[0], "convertmodels")) { extern int convertmodels_main(int, char **, const char *); code = convertmodels_main(ac - 1, av + 1, KT_KIT); }          /* convmodels.c */
    else if (!strcmp(av[0], "prove")) code = tool_prove(ac - 1, av + 1);
    else if (!strcmp(av[0], "settings")) code = settings_tool(ac - 1, av + 1, KT_KIT);          /* the settings table: the GUIDE's section 6, --check */
    else say("no such tool: %s (scan, statics, release, themes, gallery, patchgeos, packmodels, version, styles, importmodels, convertmodels, prove, settings)\n", av[0]);
    fflush(stdout);
    if (HIDDEN_DESK) CloseDesktop(HIDDEN_DESK);
    return code;
}
