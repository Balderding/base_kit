/* bbb_kit.exe --tool patchgeos <geos-src> <out-dir> [<folder of msvc_stl.h>]: copies GEOS (without .git) to out-dir and points the
   few spots whose results depend on the C++ standard library at msvc_stl.h (Microsoft's versions), so clang +
   libstdc++ builds the same GEOS answers as the MSVC-built geos.dll in shapely's wheel:
     every std::sort / unqualified sort(...begin()...)  -> geos_msvc::sort          (unstable: ties)
     std::hash<double>{} / std::hash<size_t>{}          -> geos_msvc::hash_double / hash_size
     OverlayGraph's node map (iterated: the order of the result rings) -> geos_msvc::unordered_map
   Every change is printed. The source tree itself is never touched. build_geos.cmd runs this first, with
   the bbb_kit.exe beside the repository (an earlier build, or the release download on a fresh clone: GEOS has to
   be built before this source can link a new exe). The msvc_stl.h folder defaults to <kit>\cport\geos_static.
   A changed file is written with plain \n line ends (CRLF and lone CR become \n); every other file is copied
   byte for byte. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int n_files, n_changes;

static void die(const char *what, const char *p) { fprintf(stderr, "patchgeos: %s: %s\n", what, p); exit(1); }

static void rmtree(const char *dir) {
    char pat[MAX_PATH * 2], p[MAX_PATH * 2]; WIN32_FIND_DATAA fd; HANDLE h;
    snprintf(pat, sizeof pat, "%s\\*", dir);
    if ((h = FindFirstFileA(pat, &fd)) != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
            snprintf(p, sizeof p, "%s\\%s", dir, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) rmtree(p);
            else { SetFileAttributesA(p, FILE_ATTRIBUTE_NORMAL); if (!DeleteFileA(p)) die("cannot delete", p); }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    if (!RemoveDirectoryA(dir)) die("cannot remove", dir);
}

static void copytree(const char *src, const char *dst) {
    char pat[MAX_PATH * 2], s[MAX_PATH * 2], d[MAX_PATH * 2]; WIN32_FIND_DATAA fd; HANDLE h;
    if (!CreateDirectoryA(dst, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) die("cannot make", dst);
    snprintf(pat, sizeof pat, "%s\\*", src);
    if ((h = FindFirstFileA(pat, &fd)) == INVALID_HANDLE_VALUE) die("cannot read", src);
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..") || !strcmp(fd.cFileName, ".git")) continue;
        snprintf(s, sizeof s, "%s\\%s", src, fd.cFileName); snprintf(d, sizeof d, "%s\\%s", dst, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) copytree(s, d);
        else if (!CopyFileA(s, d, FALSE)) die("cannot copy", s);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

/* growing output line */
typedef struct { char *b; size_t n, cap; } Str;
static void put(Str *o, const char *s, size_t n) {
    if (o->n + n + 1 > o->cap) { o->cap = (o->n + n + 1) * 2; o->b = realloc(o->b, o->cap); }
    memcpy(o->b + o->n, s, n); o->n += n; o->b[o->n] = 0;
}

static int isw(unsigned char c) { return c == '_' || (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c >= 0x80; }
static int pre_ok_b(const char *ln, size_t i) { return i == 0 || !isw((unsigned char)ln[i - 1]); }   /* \b before a word char */

/* one rule over the whole line, left to right, non-overlapping (as re.sub); returns the new line (malloc) */
static char *rule(const char *ln, int r) {
    Str o = { 0 }; size_t n = strlen(ln), i = 0;
    put(&o, "", 0);
    while (i < n) {
        const char *at = ln + i; size_t mlen = 0; const char *rep = NULL;
        if (r == 0 && !strncmp(at, "std::sort(", 10) && pre_ok_b(ln, i)) { mlen = 10; rep = "geos_msvc::sort("; }
        else if (r == 1 && !strncmp(at, "sort(", 5) && (i == 0 || !(isw((unsigned char)ln[i - 1]) || strchr(":.>~", ln[i - 1])))) {
            const char *semi = strchr(at + 5, ';'), *bg = strstr(at + 5, "begin()");   /* (?=[^;]*begin\(\)) */
            if (bg && (!semi || bg < semi)) { mlen = 5; rep = "geos_msvc::sort("; }
        }
        else if (r == 2 && !strncmp(at, "std::hash<double>{}", 19) && pre_ok_b(ln, i)) { mlen = 19; rep = "geos_msvc::hash_double{}"; }
        else if (r == 3 && pre_ok_b(ln, i)) {
            if (!strncmp(at, "std::hash<size_t>{}", 19)) { mlen = 19; rep = "geos_msvc::hash_size{}"; }
            else if (!strncmp(at, "std::hash<std::size_t>{}", 24)) { mlen = 24; rep = "geos_msvc::hash_size{}"; }
        }
        else if (r == 4 && pre_ok_b(ln, i)) {
            static const char *m = "std::unordered_map<Coordinate, OverlayEdge*, geom::Coordinate::HashCode>";
            if (!strncmp(at, m, strlen(m))) { mlen = strlen(m); rep = "geos_msvc::unordered_map<Coordinate, OverlayEdge*, geom::Coordinate::HashCode>"; }
        }
        if (rep) { put(&o, rep, strlen(rep)); i += mlen; }
        else { put(&o, at, 1); i++; }
    }
    return o.b;
}

static const char *lstrip(const char *s) { while (*s == ' ' || *s == '\t' || *s == '\v' || *s == '\f' || *s == '\r' || *s == '\n') s++; return s; }

static void patch_file(const char *p, const char *rel) {
    FILE *f = fopen(p, "rb"); long n; char *raw, *txt; size_t k = 0;
    if (!f) die("cannot open", p);
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    raw = malloc(n + 1); if (fread(raw, 1, n, f) != (size_t)n) die("cannot read", p); fclose(f); raw[n] = 0;
    txt = malloc(n + 1);                                   /* universal newlines, as Python's text mode reads */
    for (long i = 0; i < n; i++) {
        if (raw[i] == '\r') { txt[k++] = '\n'; if (i + 1 < n && raw[i + 1] == '\n') i++; }
        else txt[k++] = raw[i];
    }
    txt[k] = 0; free(raw);
    if (memchr(txt, 0, k)) { free(txt); return; }          /* no NUL bytes in GEOS sources; leave such a file alone */
    Str out = { 0 }; int changed = 0, line = 0; char *s = txt;
    put(&out, "", 0);
    for (;;) {
        char *e = strchr(s, '\n'); if (e) *e = 0;
        line++;
        const char *st = lstrip(s); char *cur = _strdup(s);
        if (!(st[0] == '/' && st[1] == '/') && st[0] != '*' && !(st[0] == '/' && st[1] == '*'))
            for (int r = 0; r < 5; r++) { char *nw = rule(cur, r); free(cur); cur = nw; }
        if (strcmp(cur, s)) {
            const char *a = lstrip(cur); size_t L = strlen(a);
            while (L && strchr(" \t\v\f\r\n", a[L - 1])) L--;
            printf("%s:%d: %.*s\n", rel, line, (int)L, a);
            changed = 1; n_changes++;
        }
        put(&out, cur, strlen(cur)); free(cur);
        if (!e) break;
        put(&out, "\n", 1); s = e + 1;
    }
    if (changed) {
        n_files++;
        static const char *hd = "#include <geos/msvc_stl.h> // patch_geos.py: MSVC STL sort / hash / unordered_map\n";
        if (!(f = fopen(p, "wb"))) die("cannot write", p);
        fwrite(hd, 1, strlen(hd), f); fwrite(out.b, 1, out.n, f); fclose(f);
    }
    free(out.b); free(txt);
}

static int ends(const char *s, const char *x) { size_t a = strlen(s), b = strlen(x); return a >= b && !strcmp(s + a - b, x); }

static void walk(const char *dir, const char *out) {
    char pat[MAX_PATH * 2], p[MAX_PATH * 2]; WIN32_FIND_DATAA fd; HANDLE h;
    int skip = strstr(dir, "\\vend") != NULL;              /* os.sep + "vend" in the folder path */
    snprintf(pat, sizeof pat, "%s\\*", dir);
    if ((h = FindFirstFileA(pat, &fd)) == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        snprintf(p, sizeof p, "%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) walk(p, out);
        else if (!skip && (ends(fd.cFileName, ".cpp") || ends(fd.cFileName, ".h")) && strcmp(fd.cFileName, "msvc_stl.h"))
            patch_file(p, p + strlen(out) + 1);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

static void fullpath(const char *in, char *o) {
    if (!GetFullPathNameA(in, MAX_PATH * 2, o, NULL)) die("bad path", in);
    size_t n = strlen(o); while (n > 3 && (o[n - 1] == '\\' || o[n - 1] == '/')) o[--n] = 0;
}

/* argv[0] = "patchgeos"; kit = the kit folder (--kit, BBB_KIT or the exe's folder) */
int patchgeos_main(int argc, char **argv, const char *kit) {
    char src[MAX_PATH * 2], out[MAX_PATH * 2], here[MAX_PATH * 2], a[MAX_PATH * 2], b[MAX_PATH * 2];
    if (argc < 3) { printf("usage: bbb_kit.exe --tool patchgeos <geos-src> <out-dir> [<folder of msvc_stl.h>]\n"); return 2; }
    n_files = n_changes = 0;
    fullpath(argv[1], src); fullpath(argv[2], out);
    if (argc > 3) fullpath(argv[3], here);
    else snprintf(here, sizeof here, "%s\\cport\\geos_static", kit);
    if (GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES) rmtree(out);
    copytree(src, out);
    snprintf(a, sizeof a, "%s\\msvc_stl.h", here); snprintf(b, sizeof b, "%s\\include\\geos\\msvc_stl.h", out);
    if (!CopyFileA(a, b, FALSE)) die("cannot copy", a);
    static const char *tops[] = { "src", "include", "capi" };
    for (int t = 0; t < 3; t++) { snprintf(a, sizeof a, "%s\\%s", out, tops[t]); walk(a, out); }
    printf("%d changes in %d files\n", n_changes, n_files);
    return 0;
}
