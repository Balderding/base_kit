/* gy_face.c: bbb_kit's window drawn by GUICy (work\PLAN-guicy-port.md, the A1 pilot), included by bbb_kit.c when it
   is built with BBB_UI=gy (-DBBB_GY). GUICy draws into the kit's own window (gy_attach); the window procedure hands
   every message to gy_event first; the message loop runs a frame whenever GUICy wants one. The kit's state, jobs,
   timers, ini and undo stay in bbb_kit.c: every widget that changes something calls act(kind, idx), the same as a
   click on the GDI+ window, so undo, the log and the saved settings work the same. GUICy is guicy.h from your GUICy checkout (GUICY_DIR),
   read-only from here. The pixel look (L, T, F) is not in this face (the user, 2026-11-23: drop it).
   P0: the frame in the real window. P1: the side panel, its footer, the split. */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
static int gyOn;          /* gy_attach took the window */
/* the kit's own GUICy theme (the user, 2026-11-23: "a better theme so the buttons are easy to see", "stop using teal"):
   buttons clearly lighter than the panel, with a visible edge; the chosen thing and the main button green with dark text
   (no teal, never red); headings gold. Every text pair passes 4.5:1. */
static void gy_kit_theme(void) {
    gy_theme t = *gy_theme_get();
    t.bg = GY_RGB(26, 28, 33); t.panel = GY_RGB(34, 37, 43); t.card = GY_RGB(46, 50, 58); t.border = GY_RGB(118, 124, 138);
    t.text = GY_RGB(236, 238, 242); t.text_dim = GY_RGB(178, 184, 194); t.text_off = GY_RGB(120, 125, 134); t.heading = GY_RGB(232, 192, 92);
    t.button = GY_RGB(70, 75, 86); t.button_hot = GY_RGB(92, 98, 112); t.button_down = GY_RGB(56, 60, 70);
    t.accent = GY_RGB(104, 196, 112); t.accent_hot = GY_RGB(132, 214, 138); t.accent_text = GY_RGB(14, 22, 14);
    t.field = GY_RGB(20, 22, 26); t.field_hot = GY_RGB(28, 31, 36); t.select = GY_RGB(46, 74, 128);
    t.good = GY_RGB(104, 196, 112); t.warn = GY_RGB(232, 192, 92); t.divider = GY_RGB(60, 64, 74); t.divider_hot = GY_RGB(104, 196, 112); t.tip = GY_RGB(58, 62, 72);
    gy_theme_set(&t);
}
static float gySideW = -1;          /* the side panel's width in DIPs (gy_split); from sidew in the ini */

static int gy_chip(const char *label, int on) { return on ? gy_select(label, 1) : gy_button(label); }          /* a choice: a button with its fill at rest, green when chosen */
static void gy_cols(int n) { float w[16]; int i; if (n > 16) n = 16; for (i = 0; i < n; i++) w[i] = 0; gy_row(n, w); }          /* n equal columns */
static void gy_choice(const char *title, const char *const *items, int n, int cols, int sel, int kind) {          /* one of n: a click is act(kind, i) */
    int v = sel;
    if (title) gy_section(title);
    gy_cols(cols); gy_id_push(kind);
    for (v = 0; v < n; v++) { gy_id_push(v); if (gy_chip(items[v], v == sel) && v != sel) act(kind, v); gy_id_pop(); }          /* each a real button: easy to see */
    gy_id_pop(); gy_row(0, NULL);
}
static void gy_onoff(const char *label, int on, int kind, int idx) { int v = on; gy_id_push(kind * 16 + idx + 1); if (gy_check(label, &v)) act(kind, idx); gy_id_pop(); }
static void gy_sizes(int first, int n, int cols, int kind) {          /* the size chips: one size, or several (each its own switch) */
    int i;
    gy_cols(cols);
    for (i = 0; i < n; i++) {
        int q = first + i, on = sizeMulti ? (int)((sizeMask >> q) & 1u) : selSize == q;
        gy_id_push(q + 1000); if (gy_chip(SIZES[q], on)) act(kind, i); gy_id_pop();
    }
    gy_row(0, NULL);
}

/* the size of things: the sizes in words, then one row on one ground line, all to one scale: the base from above (and
   the model's space on it, dashed), a crate, a barrel, then the man from the side (obj_slider in bbb_kit.c) */
static void gy_obj_words(void) {          /* inside the scroll: the sizes in words (the picture needs gap 6) */
    double man = GAMEMM[selScale], mpm = man / 1.8 * OBJM[selObj]; gy_color dim = gy_theme_get()->text_dim;
    if (obj_classic()) gy_text_col(dim, "Map look: things a third of true size, a small scene");
    else gy_text_col(dim, "%s crate %.0f mm, barrel %.0f mm, man %.0f mm", selObj == OBJ_TRUE ? "True:" : selObj < OBJ_TRUE ? "Smaller:" : "Chunkier:", 0.8 * mpm, 0.6 * mpm, man);
}
static void gy_obj_picture(void) {
    double A = atof(SIZES[selSize]), B = A, man = GAMEMM[selScale], mpm = man / 1.8 * OBJM[selObj], rad, hx, hy;
    const char *xx = strchr(SIZES[selSize], 'x'), *mini = selMini ? MINIS[selMini] : "default"; gy_rect r; int wide;
    gy_color ground = GY_RGB(0x5A, 0x52, 0x46), edge = gy_theme_get()->border, dim = gy_theme_get()->text_dim, gold = gy_theme_get()->heading, acc = gy_theme_get()->accent;
    if (xx) B = atof(xx + 1);
    if (obj_classic()) gy_text_col(dim, "Map look: things a third of true size, a small scene");
    else gy_text_wrap(selObj == OBJ_TRUE ? "True size." : selObj < OBJ_TRUE ? "Smaller than true size." : "Chunkier than true size.");
    gy_text_col(dim, "crate %.0f mm, barrel %.0f mm, man %.0f mm", 0.8 * mpm, 0.6 * mpm, man);
    gy_row_h(128); gy_spacer(); r = gy_last_rect(); gy_row_h(0);
    gy_canvas_box(r, gy_theme_get()->bg, edge, 6, 1);
    {   double g = 2.0, cm = 0.8 * mpm, bm = 0.6 * mpm, mwm = man * 0.3, tot = A + g * 3 + cm + bm + mwm, gl = r.y + r.h - 10, pk, bw, bh, bx, by, cx, cy, px;
        pk = fmin((r.w - 16) / tot, (r.h - 30) / fmax(B, man));
        bw = A * pk; bh = B * pk; bx = r.x + 8; by = gl - bh; cx = bx + bw / 2; cy = by + bh / 2;
        gy_canvas_ellipse((float)cx, (float)cy, (float)(bw / 2), (float)(bh / 2), ground, edge, 1, 0);          /* the base, from above */
        wide = ms_space(A, A / 2, mini, &rad, &hx, &hy);          /* the model's space, dashed (40 mm and up, as on the base) */
        if (A >= 39.9) { if (wide) gy_canvas_ellipse((float)cx, (float)cy, (float)(hx * pk), (float)(hy * pk * B / A), 0, gold, 1, 4); else gy_canvas_ellipse((float)cx, (float)cy, (float)(rad * pk), (float)(rad * pk * B / A), 0, gold, 1, 4); }
        px = bx + bw + g * pk;
        gy_canvas_box((gy_rect){ (float)px, (float)(gl - cm * pk), (float)(cm * pk), (float)(cm * pk) }, GY_RGB(0x8A, 0x6A, 0x44), edge, 1, 1); px += cm * pk + g * pk;          /* a crate */
        gy_canvas_box((gy_rect){ (float)px, (float)(gl - 1.3 * bm * pk), (float)(bm * pk), (float)(1.3 * bm * pk) }, GY_RGB(0x6E, 0x5A, 0x48), edge, (float)(bm * pk / 3), 1); px += bm * pk + g * pk;          /* a barrel */
        gy_canvas_box((gy_rect){ (float)px, (float)(gl - man * pk * 0.86), (float)(mwm * pk), (float)(man * pk * 0.86) }, acc, 0, (float)(mwm * pk / 2), 0);          /* the man: a body */
        gy_canvas_ellipse((float)(px + mwm * pk / 2), (float)(gl - man * pk * 0.93), (float)(mwm * pk * 0.32), (float)(man * pk * 0.07), acc, 0, 0, 0);          /* and a head */
        gy_canvas_line((float)(r.x + 4), (float)gl, (float)(r.x + r.w - 4), (float)gl, 1, dim);          /* the ground line */
    }
}
static void gy_side(void) {
    char b[160]; int k;
    gy_section("Balderding's Ballin Base Kit");
    gy_text_col(gy_theme_get()->accent, "Save time and money.");
    gy_choice("STYLE", STYLES, NSTYLES, 3, selStyle, H_STYLE);
    {   /* the theme: any, or one of the style's own (< and > step through them; the middle goes back to any) */
        int nt = theme_count(); const char *tn = theme_name();
        gy_section("THEME  (ANY, OR PICK ONE)");
        gy_row(3, (float[]){ 34, 0, 34 });
        if (gy_button("<##theme")) act(H_THEME, -1);
        if (tn) snprintf(b, sizeof b, "%s  (%d of %d)##theme", tn, selTheme, nt); else snprintf(b, sizeof b, "Any of its %d themes##theme", nt);
        if (gy_chip(b, tn != NULL)) act(H_THEME, 0);
        if (gy_button(">##theme")) act(H_THEME, 1);
        gy_row(0, NULL);
    }
    gy_section(sizeMulti ? "BASE SIZES, MM  (EACH ONE, FOR BUILD STRAIGHT AWAY)" : "BASE SIZE, MM  (ROUND, OVAL, THEN SQUARE)");
    gy_sizes(0, NROUND, 6, H_SIZE);
    gy_sizes(NROUND, NOVAL, 4, H_OVAL);
    gy_sizes(NROUND + NOVAL, NSQ, 3, H_SQ);
    gy_onoff("Several sizes at once", sizeMulti, H_MULTI, 0);
    gy_choice("DETAIL  (1 SIMPLE ... 4 MOST)", DETAILL, 5, 5, selDetail, H_DETAIL);
    {   int v = selCount;
        gy_section("HOW MANY BASES  (1 TO 20)");
        if (gy_number_i("How many##count", &v, 1, 20) && v != selCount) act(H_COUNT, v - selCount);
    }
    if (gy_chip(moreOpen ? "Fewer settings  (M)##fold" : "More settings  (M)##fold", moreOpen)) act(H_FOLD, 0);          /* U2: the fold */
    if (moreOpen) {
        gy_choice("THE MINIATURE IT IS FOR", MINIS, 13, 3, selMini, H_MINI);
        gy_choice("GAME SCALE  (HOW TALL A MAN IS)", SCALES, 3, 3, selScale, H_SCALE);
        {   int v = selObj;
            gy_section("SIZE OF THINGS ON TOP");
            if (gy_slider_i("##obj", &v, 0, NOBJ - 1) && v != selObj) act(H_OBJ, v);          /* the picture stays out of the scroll until GUICy gap 6 */
            gy_obj_words();
        }
        gy_choice("STYLE STRENGTH  (2 = BOLDER FOR PAINT)", STRENGTHS, NSTR, 5, selStr, H_STR);
        gy_choice("PRINTER  (GRAIN AND SMALLEST DETAIL)", PRINTERS, 2, 2, selPrinter, H_PRINTER);
        gy_onoff("Also a print plate (one 3MF of all of them)", platePick, H_PLATE, 0);
        gy_section("DESIGN SEED  (EMPTY = NEW EACH TIME)");
        gy_row(2, (float[]){ 0, 70 });
        gy_edit("##seed", seedBuf, sizeof seedBuf);
        if (gy_button("Clear##seed")) act(H_SEED, 1);
        gy_row(0, NULL);
        {   WCHAR p[MAX_PATH]; sets_ini(p);
            gy_section(setSave ? "SAVED SETS  (NOW CLICK A SET TO SAVE INTO)" : "SAVED SETS  (CLICK TO LOAD)");
            gy_cols(4);
            for (k = 0; k < 3; k++) { WCHAR sec[8]; swprintf(sec, 8, L"set%d", k + 1); snprintf(b, sizeof b, GetPrivateProfileIntW(sec, L"saved", 0, p) ? "Set %d##set%d" : "Set %d -##set%d", k + 1, k); if (gy_button(b)) act(H_SET, k); }
            if (gy_chip(setSave ? "Saving...##set" : "Save to a set##set", setSave)) act(H_SET, 3);
            gy_row(0, NULL);
        }
        gy_onoff("Allow overhangs (needs supports)", selSup, H_SUP, 0);
        if (selSup) gy_onoff("Join into one solid (Manifold)", selJoin, H_JOIN, 0);
        gy_section("MANIFOLD");
        gy_cols(2); for (k = 0; k < MF_N; k++) gy_onoff(MFN[k], mfOn[k], H_MF, k); gy_row(0, NULL);
        gy_onoff("Mend a failed design (same design)", mendThin, H_MEND, 0);
        gy_section("SPEED");
        gy_cols(2); gy_onoff("CPU threads", spThr, H_SPEED, 0); gy_onoff("Video card", spGpu, H_SPEED, 1); gy_row(0, NULL);
    }
}
static void gy_side_foot(void) {          /* R4: Show and Build straight away stay in sight under the rows */
    char b[120]; int np = npicked(), ns = 0, q;
    (void)np;
    for (q = 0; q < NSIZES; q++) ns += (sizeMask >> q) & 1u;
    if (busy) gy_disable_begin();
    snprintf(b, sizeof b, ncell ? "Show %d new choices##show" : "Show %d choices##show", selCount);
    if (gy_button_accent(b)) act(H_SHOW, 0);
    if (sizeMulti && ns > 1) snprintf(b, sizeof b, "Or build %d of each of %d sizes straight away##quick", selCount, ns);
    else snprintf(b, sizeof b, selCount == 1 ? "Or build 1 straight away##quick" : "Or build %d straight away##quick", selCount);
    if (gy_button(b)) act(H_QUICK, 0);
    if (busy) gy_disable_end();
}
static void gy_ui(void) {
    static float foot = 0; gy_rect a, f0, f1;
    if (gySideW < 0) gySideW = (float)sideWant;
    gy_split("side", GY_H, &gySideW, (float)SIDE_W0);
    a = gy_avail(); if (foot <= 0) foot = 3 * gy_line_height() + 24;
    gy_scroll_begin("rows", (int)(a.h - foot)); gy_side(); gy_scroll_end();
    f0 = gy_avail(); gy_side_foot(); f1 = gy_last_rect();
    { float need = f1.y + f1.h - f0.y + 4; if (need > 0 && (need > foot + 0.5f || need < foot - 0.5f)) { foot = need; gy_wake(); } }          /* the footer's real height: measured, so the rows and the footer fill the pane exactly */
    gy_pane();
    gy_section("The designs");
    gy_text("P1: the side panel is on GUICy. The cards, the top line and Details come in P2 and P3.");
    gy_split_end();
    if ((int)gySideW != sideWant) sideWant = (int)gySideW;          /* saved as sidew, as before */
}
static void gy_frames(void) {          /* from the message loop: every frame GUICy asked for */
    int n = 0; static int themed;
    if (gyOn && !themed) { themed = 1; gy_kit_theme(); }
    while (gyOn && gy_wants_frame() && n++ < 4) { gy_begin(); gy_ui(); gy_end(); }
    if (gyOn && selftest && n) { static int wheeled; char e[32]; int cx, cy; if (!wheeled && GetEnvironmentVariableA("BBB_TEST_GYWHEEL", e, sizeof e) && sscanf(e, "%d,%d", &cx, &cy) == 2) {          /* a test: wheel notches down over x */
        POINT pt = { cx, 300 }; wheeled = 1; ClientToScreen(hMain, &pt); PostMessageW(hMain, WM_MOUSEMOVE, 0, MAKELPARAM(cx, 300)); while (cy-- > 0) PostMessageW(hMain, WM_MOUSEWHEEL, MAKEWPARAM(0, (WORD)(short)-120), MAKELPARAM(pt.x, pt.y)); } }
    if (gyOn && selftest && n) { static int clicked; char e[32]; int cx, cy; if (!clicked && GetEnvironmentVariableA("BBB_TEST_GYCLICK", e, sizeof e) && sscanf(e, "%d,%d", &cx, &cy) == 2) {          /* a test: a click posted through the queue, as a mouse would */
        clicked = 1; PostMessageW(hMain, WM_MOUSEMOVE, 0, MAKELPARAM(cx, cy)); PostMessageW(hMain, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cx, cy)); PostMessageW(hMain, WM_LBUTTONUP, 0, MAKELPARAM(cx, cy)); alog("test: click posted at %d,%d (style %d)", cx, cy, selStyle); } }
    if (gyOn && selftest && n) { char sp[MAX_PATH]; if (GetEnvironmentVariableA("BBB_TEST_GYSHOT", sp, sizeof sp)) { gy_shot(sp); alog("GUICy face: shot %s, %dx%d", sp, gy_width(), gy_height()); } }          /* a test: GUICy's own frame */
}
