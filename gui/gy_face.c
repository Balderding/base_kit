/* gy_face.c: bbb_kit's window drawn by GUICy (work\PLAN-guicy-port.md, the A1 pilot), included by bbb_kit.c when it
   is built with BBB_UI=gy (-DBBB_GY). GUICy draws into the kit's own window (gy_attach); the window procedure hands
   every message to gy_event first; the message loop runs a frame whenever GUICy wants one. The kit's state, jobs,
   timers, ini and undo stay in bbb_kit.c: every widget that changes something calls act(kind, idx), the same as a
   click on the GDI+ window, so undo, the log and the saved settings work the same. GUICy is guicy.h from your GUICy checkout (GUICY_DIR),
   read-only from here. The pixel look (L, T, F) is not in this face (the user, 2026-11-23: drop it).
   P0: the frame in the real window. P1: the side panel, its footer, the split. P2: the top line (what is happening, what
   is under the mouse), the strip (views, Parts, our cores, the video card), Models and Help, the keys. P3: the cards
   (pictures, picked tick, what each one is, BUILT / new variant / not built, the COLOUR toggle), the bottom bar
   (picked, Pick all, Clear, More choices, Details, Open folder, Build / Stop) and the Details pane. The live view comes
   in P4: a building card shows its words and the time left. */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
static int gyOn;          /* gy_attach took the window */
static void app_keydown(HWND h, WPARAM w); static void app_char(HWND h, WPARAM w);          /* bbb_kit.c: the keys, both faces */
/* the kit's own GUICy theme (the user, 2026-11-23: "a better theme so the buttons are easy to see", "stop using teal"):
   buttons clearly lighter than the panel, with a visible edge; the chosen thing and the main button green with dark text
   (no teal, never red); headings gold. Checked (work\rest\gy_contrast.py): every text 4.5:1 or more, a button's fill
   against the panel 3:1 or more (it has no edge of its own yet). */
static void gy_kit_theme(void) {
    gy_theme t = *gy_theme_get();
    t.bg = GY_RGB(16, 17, 20); t.panel = GY_RGB(22, 24, 28); t.card = GY_RGB(40, 43, 50); t.border = GY_RGB(118, 124, 138);
    t.text = GY_RGB(236, 238, 242); t.text_dim = GY_RGB(178, 184, 194); t.text_off = GY_RGB(120, 125, 134); t.heading = GY_RGB(232, 192, 92);
    t.button = GY_RGB(98, 103, 114); t.button_hot = GY_RGB(102, 107, 118); t.button_down = GY_RGB(84, 89, 100);
    t.accent = GY_RGB(104, 196, 112); t.accent_hot = GY_RGB(132, 214, 138); t.accent_text = GY_RGB(14, 22, 14);
    t.field = GY_RGB(12, 13, 16); t.field_hot = GY_RGB(20, 22, 26); t.select = GY_RGB(46, 74, 128);
    t.good = GY_RGB(104, 196, 112); t.warn = GY_RGB(232, 192, 92); t.divider = GY_RGB(60, 64, 74); t.divider_hot = GY_RGB(104, 196, 112); t.tip = GY_RGB(58, 62, 72);
    gy_theme_set(&t);
}
static float gySideW = -1;          /* the side panel's width in DIPs (gy_split); from sidew in the ini */
static int gyHk = H_NONE, gyHi = -1;          /* this frame: the click area under the mouse (for the hint at the top) */
static void gy_hint(int kind, int idx) { if (gy_hovered()) { gyHk = kind; gyHi = idx; } }
static void gy_utf8(const WCHAR *w, char *out, int cap) { WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, NULL, NULL); }

static int gy_chip(const char *label, int on) {          /* a choice: a button with its fill at rest; chosen: green AND a tick (not colour alone) */
    char b[200]; const char *e = strstr(label, "##");
    if (!on) return gy_button(label);
    if (e) snprintf(b, sizeof b, "\xE2\x9C\x93 %.*s%s", (int)(e - label), label, e); else snprintf(b, sizeof b, "\xE2\x9C\x93 %s##%s", label, label);          /* the ID stays the label's */
    return gy_select(b, 1);
}
static void gy_cols(int n) { float w[16]; int i; if (n > 16) n = 16; for (i = 0; i < n; i++) w[i] = 0; gy_row(n, w); }          /* n equal columns */
static void gy_choice(const char *title, const char *const *items, int n, int cols, int sel, int kind) {          /* one of n: a click is act(kind, i) */
    int v = sel;
    if (title) gy_section(title);
    gy_cols(cols); gy_id_push(kind);
    for (v = 0; v < n; v++) { gy_id_push(v); if (gy_chip(items[v], v == sel) && v != sel) act(kind, v); gy_hint(kind, v); gy_id_pop(); }          /* each a real button: easy to see */
    gy_id_pop(); gy_row(0, NULL);
}
static void gy_onoff(const char *label, int on, int kind, int idx) { int v = on; gy_id_push(kind * 16 + idx + 1); if (gy_check(label, &v)) act(kind, idx); gy_hint(kind, idx); gy_id_pop(); }
static void gy_sizes(int first, int n, int cols, int kind) {          /* the size chips: one size, or several (each its own switch) */
    int i;
    gy_cols(cols);
    for (i = 0; i < n; i++) {
        int q = first + i, on = sizeMulti ? (int)((sizeMask >> q) & 1u) : selSize == q;
        gy_id_push(q + 1000); if (gy_chip(SIZES[q], on)) act(kind, i); gy_hint(kind, i); gy_id_pop();
    }
    gy_row(0, NULL);
}

/* the size of things: the sizes in words, then one row on one ground line, all to one scale: the base from above (and
   the model's space on it, dashed), a crate, a barrel, then the man from the side (obj_slider in bbb_kit.c) */
static void gy_obj_words(void) {          /* the sizes in words */
    double man = GAMEMM[selScale], mpm = man / 1.8 * OBJM[selObj]; gy_color dim = gy_theme_get()->text_dim;
    if (obj_classic()) gy_text_col(dim, "Map look: things a third of true size, a small scene");
    else gy_text_col(dim, "%s crate %.0f mm, barrel %.0f mm, man %.0f mm", selObj == OBJ_TRUE ? "True:" : selObj < OBJ_TRUE ? "Smaller:" : "Chunkier:", 0.8 * mpm, 0.6 * mpm, man);
}
static void gy_obj_picture(void) {
    double A = atof(SIZES[selSize]), B = A, man = GAMEMM[selScale], mpm = man / 1.8 * OBJM[selObj], rad, hx, hy;
    const char *xx = strchr(SIZES[selSize], 'x'), *mini = selMini ? MINIS[selMini] : "default"; gy_rect r; int wide;
    gy_color ground = GY_RGB(0x5A, 0x52, 0x46), edge = gy_theme_get()->border, dim = gy_theme_get()->text_dim, gold = gy_theme_get()->heading, acc = gy_theme_get()->accent;
    if (xx) B = atof(xx + 1);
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
        if (gy_button("<##theme")) act(H_THEME, -1); gy_hint(H_THEME, -1);
        if (tn) snprintf(b, sizeof b, "%s  (%d of %d)##theme", tn, selTheme, nt); else snprintf(b, sizeof b, "Any of its %d themes##theme", nt);
        if (gy_chip(b, tn != NULL)) act(H_THEME, 0); gy_hint(H_THEME, 0);
        if (gy_button(">##theme")) act(H_THEME, 1); gy_hint(H_THEME, 1);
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
            if (gy_slider_i("##obj", &v, 0, NOBJ - 1) && v != selObj) act(H_OBJ, v);
            gy_hint(H_OBJ, selObj);
            gy_obj_words(); gy_obj_picture();
        }
        gy_choice("STYLE STRENGTH  (2 = BOLDER FOR PAINT)", STRENGTHS, NSTR, 5, selStr, H_STR);
        gy_choice("PRINTER  (GRAIN AND SMALLEST DETAIL)", PRINTERS, 2, 2, selPrinter, H_PRINTER);
        gy_onoff("Also a print plate (one 3MF of all of them)", platePick, H_PLATE, 0);
        gy_section("DESIGN SEED  (EMPTY = NEW EACH TIME)");
        gy_row(2, (float[]){ 0, 70 });
        gy_edit("##seed", seedBuf, sizeof seedBuf); gy_hint(H_SEED, 0);
        if (gy_button("Clear##seed")) act(H_SEED, 1); gy_hint(H_SEED, 1);
        gy_row(0, NULL);
        {   WCHAR p[MAX_PATH]; sets_ini(p);
            gy_section(setSave ? "SAVED SETS  (NOW CLICK A SET TO SAVE INTO)" : "SAVED SETS  (CLICK TO LOAD)");
            gy_cols(4);
            for (k = 0; k < 3; k++) { WCHAR sec[8]; swprintf(sec, 8, L"set%d", k + 1); snprintf(b, sizeof b, GetPrivateProfileIntW(sec, L"saved", 0, p) ? "Set %d##set%d" : "Set %d -##set%d", k + 1, k); if (gy_button(b)) act(H_SET, k); gy_hint(H_SET, k); }
            if (gy_chip(setSave ? "Saving...##set" : "Save to a set##set", setSave)) act(H_SET, 3); gy_hint(H_SET, 3);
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
/* the top of the right pane: what is happening (head), what is under the mouse or what was just done (sub), Models and
   Help; then the strip: our cores, the video card, the three views and Parts */
static void gy_top(void) {
    char hb[260], sb[400], b[80]; int i;
    gy_utf8(head, hb, sizeof hb); gy_utf8(sub, sb, sizeof sb);
    gy_row(3, (float[]){ 0, 90, 90 });
    gy_text("%s", hb);
    if (gy_button("Models##top")) act(H_MODELS, 0); gy_hint(H_MODELS, 0);
    if (gy_button_key("Help  ?##top", GY_KEY_F1)) act(H_HELP, 0); gy_hint(H_HELP, 0);
    gy_row(0, NULL);
    gy_text_col(gy_theme_get()->text_dim, "%s", sb);
    {   float w[8]; int n = 0;
        if (lvCores && ncpu) { w[n++] = 0; }
        if (lvGpu) w[n++] = 200;
        for (i = 0; i < 3; i++) w[n++] = 96;
        w[n++] = 80;
        gy_row(n, w);
        if (lvCores && ncpu) {
            if (!busy && !nthr) gy_text_col(gy_theme_get()->text_dim, "OUR CORES  idle");
            else { snprintf(b, sizeof b, "OUR CORES  %.1f of %d", jobCores, ncpu); gy_text("%s", b); }
            gy_hint(H_PARTS, 11);
        }
        if (lvGpu) { if (gpuV < 0) gy_text_col(gy_theme_get()->text_dim, "VIDEO CARD  not available"); else gy_text("VIDEO CARD  %d%%", (int)(gpuV * 100 + 0.5)); gy_hint(H_PARTS, 12); }
        for (i = 0; i < 3; i++) { gy_id_push(i + 300); if (gy_chip(VIEWS[i], lvView == i) && lvView != i) act(H_VIEW, i); gy_hint(H_VIEW, i); gy_id_pop(); }
        if (gy_chip("Parts##strip", lvParts)) { act(H_PARTS, 0); }
        gy_hint(H_PARTS, 0);
        gy_row(0, NULL);
        if (lvCores && ncpu && (busy || nthr)) gy_progress(ncpu ? jobCores / ncpu : 0);
    }
    if (lvParts) {          /* the five parts of the live view, each its own switch */
        gy_panel_begin(); gy_cols(5);
        for (i = 0; i < 5; i++) gy_onoff(PARTS[i], *part_v(i), H_PARTS, i + 1);
        gy_row(0, NULL); gy_panel_end();
    }
}
/* Help (F1, ?): the same paragraphs as the GDI+ page, over the window; Esc, ? or Close shuts it */
static void gy_help(void) {
    float W = gy_width() / gy_scale(), H = gy_height() / gy_scale();
    if (!showHelp) return;
    gy_popup_open("help");
    if (gy_popup_begin("help", (gy_rect){ 40, 30, W - 80, H - 60 })) {
        gy_row(2, (float[]){ 0, 160 });
        gy_section("Help");
        if (gy_button("Close  (Esc)##help")) act(H_HELP, 0);
        gy_row(0, NULL);
        gy_scroll_begin("helptext", 0);
        paraGy = 1; help_body(0, 0, 0, 0); paraGy = 0;
        gy_scroll_end();
        gy_popup_end();
    } else if (showHelp) showHelp = 0;          /* closed by a click outside it */
}
/* the kit's keys (as in the GDI+ window, without the pixel look's L, T, F): GUICy passes on a key it did not use itself
   (an edit box with the keys, Tab) */
static void gy_keys(void) {
    static const int K[] = { VK_RETURN, VK_F1, VK_OEM_2, VK_ESCAPE, 'A', 'Z', 'Y', 'D', 'M', VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_HOME, VK_END, VK_SPACE, VK_PRIOR, VK_NEXT };
    int i;
    for (i = 0; i < (int)(sizeof K / sizeof K[0]); i++) if (gy_key_pressed(K[i])) { if (K[i] == VK_F1) continue; app_keydown(hMain, (WPARAM)K[i]); }          /* F1: the Help button's own key */
    for (i = 0; i < 10; i++) if (gy_key_pressed('0' + i) || gy_key_pressed(VK_NUMPAD0 + i)) app_char(hMain, (WPARAM)('0' + i));
    if (gy_key_pressed(VK_OEM_PLUS) || gy_key_pressed(VK_ADD)) app_char(hMain, '+');
    if (gy_key_pressed(VK_OEM_MINUS) || gy_key_pressed(VK_SUBTRACT)) app_char(hMain, '-');
    if (gy_key_pressed(VK_OEM_4)) app_char(hMain, '[');
    if (gy_key_pressed(VK_OEM_6)) app_char(hMain, ']');
}
/* ---- the cards ---- */
/* a card's picture: GDI+ only decodes the PNG (Windows' own decoder) into premultiplied BGRA at the size it is shown;
   GUICy draws it. Kept per card and slot (0 the main picture, 1 the small 2D drawing in a built card's corner) and made
   again only when the picture or its size changes. */
typedef struct { const void *src; int id, w, h; float ox, oy, d; } GyPic;
static GyPic gyPic[MAXC][4];
static int gy_pic_cut(int i, int slot, GpImage *im, int pw, int ph, float ox, float oy, float d) {          /* d > 0: the picture d x d at ox,oy in the bitmap (the part of it inside); 0: fills it */
    GyPic *p = &gyPic[i][slot]; GpBitmap *bm = NULL; GpGraphics *g = NULL; BitmapData bd; GpRect rc = { 0, 0, pw, ph }; int id = 0;
    if (!im || pw < 2 || ph < 2) return 0;
    if (p->src == im && p->w == pw && p->h == ph && p->ox == ox && p->oy == oy && p->d == d && p->id) return p->id;
    if (GdipCreateBitmapFromScan0(pw, ph, 0, PixelFormat32bppPARGB, NULL, &bm) != Ok) return 0;
    if (GdipGetImageGraphicsContext((GpImage *)bm, &g) == Ok) {
        GdipSetInterpolationMode(g, InterpolationModeHighQualityBicubic); GdipSetPixelOffsetMode(g, PixelOffsetModeHalf);
        if (d > 0) GdipDrawImageRect(g, im, (REAL)ox, (REAL)oy, (REAL)d, (REAL)d); else GdipDrawImageRectI(g, im, 0, 0, pw, ph);
        GdipDeleteGraphics(g);
        if (GdipBitmapLockBits(bm, &rc, ImageLockModeRead, PixelFormat32bppPARGB, &bd) == Ok) {
            if (bd.Stride == pw * 4) { if (p->id) { if (p->w == pw && p->h == ph && gy_image_update(p->id, bd.Scan0, GY_FMT_BGRA_PM)) id = p->id; else { gy_image_free(p->id); p->id = 0; } }          /* the size first: the old image takes only pixels of its own size */ if (!id) id = gy_image_make(pw, ph, bd.Scan0, GY_FMT_BGRA_PM); }
            GdipBitmapUnlockBits(bm, &bd);
        }
    }
    GdipDisposeImage((GpImage *)bm);
    p->src = im; p->w = pw; p->h = ph; p->ox = ox; p->oy = oy; p->d = d; p->id = id; return id;
}
static int gy_pic_id(int i, int slot, GpImage *im, int pw, int ph) { return gy_pic_cut(i, slot, im, pw, ph, 0, 0, 0); }
static void gy_pic(int i, int slot, GpImage *im, gy_rect r) {          /* the picture fitted into r, its own shape kept */
    UINT iw = 0, ih = 0; float sc = gy_scale(), fw, fh, k; gy_rect d;
    if (!im || GdipGetImageWidth(im, &iw) != Ok || GdipGetImageHeight(im, &ih) != Ok || !iw || !ih) return;
    k = fminf(r.w / iw, r.h / ih); fw = iw * k; fh = ih * k;
    d = (gy_rect){ r.x + (r.w - fw) / 2, r.y + (r.h - fh) / 2, fw, fh };
    { int id = gy_pic_id(i, slot, im, (int)(fw * sc + 0.5f), (int)(fh * sc + 0.5f)); if (id) gy_canvas_image(id, d, 0); }
}
static void gy_canvas_cut(float x, float y, float w, const WCHAR *ws, gy_color c) {          /* one line of text, cut with "..." to w */
    char s[300]; int n;
    gy_utf8(ws, s, sizeof s); n = (int)strlen(s);
    if (gy_text_width(s) > w) { while (n > 0 && gy_text_width(s) > w - gy_text_width("...")) { do n--; while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80); s[n] = 0; } strcat(s, "..."); }
    gy_canvas_text((int)x, (int)y, s, c);
}
static void gy_pill(float x, float y, const char *s, gy_color bg, gy_color ink) {          /* a status label: a filled rounded box */
    float w = gy_text_width(s) + 14, h = gy_line_height() + 2;
    gy_canvas_box((gy_rect){ x, y, w, h }, bg, 0, h / 2, 0); gy_canvas_text((int)(x + 7), (int)(y + 1), s, ink);
}
static void gy_live(int i, int slot, const LiveC *L, gy_rect r);
static void gy_card(int i) {
    Cell *c = &cells[i]; const gy_theme *T = gy_theme_get(); gy_rect r; float pad = 10, lh = gy_line_height(), ih; char b[160];
    gy_color gold = T->warn, ink = GY_RGB(20, 18, 10);
    gy_spacer(); r = gy_last_rect(); ih = r.h - 2 * pad - 2 * lh - 10;
    if (gy_clicked(0) && c->state != ST_PENDING) act(H_CARD, i);
    gy_hint(H_CARD, i);
    if (c->state == ST_PENDING) {          /* a grey card while its picture is drawn */
        gy_canvas_box(r, T->card, T->border, 10, 1);
        gy_canvas_ellipse(r.x + r.w / 2, r.y + pad + ih / 2, fminf(r.w - 2 * pad, ih) / 2, fminf(r.w - 2 * pad, ih) / 2, T->button, 0, 0, 0);
        gy_canvas_text((int)(r.x + pad), (int)(r.y + pad + ih + 6), "drawing ...", T->text_dim);
        return;
    }
    gy_canvas_box(r, gy_hovered() && !busy ? T->button_down : T->card, c->picked ? T->accent : T->border, 10, c->picked ? 3 : 1);
    {   gy_rect pr = { r.x + pad, r.y + pad, r.w - 2 * pad, ih };
        if ((c->state == ST_OK || c->state == ST_VARIANT) && c->img3) {          /* built: the 3D picture, the 2D drawing small in the corner */
            gy_pic(i, 0, c->col && c->img3c ? c->img3c : c->img3, pr);
            if (c->img) { float d = fminf(pr.w, pr.h) * 0.36f; gy_canvas_box((gy_rect){ pr.x - 1, pr.y - 1, d + 2, d + 2 }, T->card, T->border, d / 2, 1); gy_pic(i, 1, c->img, (gy_rect){ pr.x, pr.y, d, d }); }
        } else if (c->img) gy_pic(i, 0, c->img, pr);
        if (c->state == ST_BUILDING) {          /* the live view: the base taking shape; without one, dimmed */
            if (lvView >= 1 && lvShape && c->lv && c->lv->have && (c->lv->plan || c->lv->npoly)) gy_live(i, 2, c->lv, pr);
            else gy_canvas_box(pr, 0xA0101216u, 0, fminf(pr.w, pr.h) / 2, 0);
            if (c->lv && c->lv->have) { WCHAR tl[64]; live_left(c->lv, now_unix(), tl, 64); gy_canvas_cut(pr.x + 6, pr.y + pr.h - lh - 4, pr.w - 12, tl, T->text); }
        }
    }
    if (c->picked) {          /* the tick: green disc, dark tick (not colour alone: the outline is thicker too) */
        float cx = r.x + r.w - 22, cy = r.y + 22, rr = 12; float tk[] = { cx - rr * 0.45f, cy, cx - rr * 0.1f, cy + rr * 0.38f, cx + rr * 0.5f, cy - rr * 0.35f };
        gy_canvas_ellipse(cx, cy, rr, rr, T->accent, 0, 0, 0);
        gy_canvas_line(tk[0], tk[1], tk[2], tk[3], 2.6f, T->accent_text); gy_canvas_line(tk[2], tk[3], tk[4], tk[5], 2.6f, T->accent_text);
    }
    {   float cy = r.y + pad + ih + 6, sy = cy + lh + 2; WCHAR cap[120];
        if (sizeMulti && c->size[0]) swprintf(cap, 120, L"%hs mm  %ls", c->size, c->theme); else wcscpy(cap, c->theme);
        gy_canvas_cut(r.x + pad, cy, r.w - 2 * pad, cap, T->text);
        switch (c->state) {
        case ST_BUILDING: { WCHAR st[120]; if (c->lv && c->lv->have) live_text(c->lv, st, 120); else wcscpy(st, L"building ..."); gy_canvas_cut(r.x + pad, sy, r.w - 2 * pad, st, T->accent); break; }
        case ST_OK: snprintf(b, sizeof b, c->retry == 2 ? "MENDED  %.0f s" : "BUILT  %.0f s", c->secs); gy_pill(r.x + pad, sy, b, T->accent, T->accent_text); break;
        case ST_VARIANT: gy_pill(r.x + pad, sy, "new variant", gold, ink); break;
        case ST_FAIL: gy_pill(r.x + pad, sy, "not built", gold, ink); if (c->why[0]) gy_canvas_cut(r.x + pad + gy_text_width("not built") + 22, sy + 1, r.w - 2 * pad - gy_text_width("not built") - 22, c->why, gold); break;
        default: snprintf(b, sizeof b, "detail %d of 4", c->tier); gy_canvas_text((int)(r.x + pad), (int)sy, b, T->text_dim);
        }
    }
}
/* P4: the live view on GUICy's canvas (the old face's live_pic, rows and big_view). The plan picture goes up as a GUICy
   image (slot 2 on the card, 3 in the Big view), cut to the box it is shown in: GUICy has no clip, so nothing is drawn
   outside that box. Stage colours: no teal. */
static gy_color gy_stagec(int j) {          /* layout, height field, mesh, picture, check */
    const gy_theme *T = gy_theme_get();
    switch (j) { case 0: return GY_RGB(0x5B, 0x7F, 0xC9); case 1: return T->accent; case 2: return GY_RGB(0xA6, 0xD9, 0x86); case 3: return T->warn; default: return GY_RGB(0xB9, 0xA8, 0xE2); }
}
static void gy_live(int i, int slot, const LiveC *L, gy_rect r) {
    const LiveNote *n = &L->nt; const gy_theme *T = gy_theme_get(); double ovr = n->ovl > 0 && n->ovs > 0 ? n->ovl / n->ovs : 1.0; float sc = gy_scale();
    gy_canvas_box(r, GY_RGB(0x10, 0x12, 0x16), 0, 6, 0);
    if (L->plan) {
        float D = (float)(r.w * 1.03 < r.h * 1.03 * ovr ? r.w * 1.03 : r.h * 1.03 * ovr), dx = r.x + (r.w - D) / 2, dy = r.y + (r.h - D) / 2;
        float vx = fmaxf(dx, r.x), vy = fmaxf(dy, r.y), vw = fminf(dx + D, r.x + r.w) - vx, vh = fminf(dy + D, r.y + r.h) - vy; int st = stage_ix(n->stage), k;
        if (vw > 1 && vh > 1) {          /* the plan, the part of it inside r */
            int id = gy_pic_cut(i, slot, L->plan, (int)(vw * sc + 0.5f), (int)(vh * sc + 0.5f), (dx - vx) * sc, (dy - vy) * sc, D * sc);
            if (id) gy_canvas_image(id, (gy_rect){ vx, vy, vw, vh }, 0);
        }
        if (st == 1 && n->ntile && n->pb[2] > n->pb[0]) {          /* the tiles still to do, dimmed, with an edge */
            double sx = D / (n->pb[2] - n->pb[0]), sy = D / (n->pb[3] - n->pb[1]);
            for (k = 0; k < n->ntile; k++) {
                const float *q = n->tile[k]; float ax = (float)(dx + (q[0] - n->pb[0]) * sx), ay = (float)(dy + (n->pb[3] - q[3]) * sy), bx = (float)(ax + (q[2] - q[0]) * sx), by = (float)(ay + (q[3] - q[1]) * sy);
                if (n->tdone[k]) continue;
                ax = fmaxf(ax, r.x); ay = fmaxf(ay, r.y); bx = fminf(bx, r.x + r.w); by = fminf(by, r.y + r.h);
                if (bx - ax < 1 || by - ay < 1) continue;
                gy_canvas_box((gy_rect){ ax, ay, bx - ax, by - ay }, 0xB0101216u, T->border, 0, 1);
            }
        } else if (st == 1 && n->steps_total) {          /* the one-core field: step after step; dim what is still to come */
            float f = (float)n->steps_done / n->steps_total, yy = r.y + r.h * f;
            gy_canvas_rect((gy_rect){ r.x, yy, r.w, r.y + r.h - yy }, 0xA0101216u, 0); gy_canvas_rect((gy_rect){ r.x, yy, r.w, 2 }, T->accent, 0);
        }
    } else if (L->npoly) {          /* the layout so far: the ground, raised pieces light, cuts dark */
        double R = (n->lay_r > 0 ? n->lay_r : 15) + 1, side = r.w < r.h ? r.w : r.h, s = side / (2 * R), cx = r.x + r.w / 2.0, cy = r.y + r.h / 2.0; int k, j; static float xy[128];
        gy_canvas_ellipse((float)cx, (float)cy, (float)(R * s), (float)(R * s), GY_RGB(0x3B, 0x34, 0x2C), 0, 0, 0);
        for (k = 0; k < L->npoly; k++) {
            int a = L->pstart[k], m = (L->pstart[k + 1] - a) / 2; if (m > 64) m = 64; if (m < 3) continue;
            for (j = 0; j < m; j++) { xy[2 * j] = (float)(cx + L->pts[a + 2 * j] * s); xy[2 * j + 1] = (float)(cy - L->pts[a + 2 * j + 1] * s); }
            gy_canvas_poly(xy, m, L->pkind[k] == 'c' ? GY_RGB(0x1B, 0x17, 0x14) : GY_RGB(0xA8, 0x97, 0x7A));
            if (L->pkind[k] != 'c') for (j = 0; j < m; j++) gy_canvas_line(xy[2 * j], xy[2 * j + 1], xy[(2 * j + 2) % (2 * m)], xy[(2 * j + 3) % (2 * m)], 1, GY_RGB(0x6B, 0x5D, 0x49));
        }
    }
}
static float gy_rows_h(int nrw) { return nrw ? 24 + nrw * (gy_line_height() + 2) + 8 : 0; }          /* the key, then one row a line high per base */
static void gy_rows(gy_rect r) {          /* rows over time: one row per base of this build, coloured by what it was doing when */
    static const char *nm[5] = { "laying out", "height field", "mesh", "picture", "check" };
    const gy_theme *T = gy_theme_get(); int i, j, k = 0, most = (int)((r.h - 24) / (gy_line_height() + 2)); float lw = 150, lx = r.x, rh = gy_line_height() + 2, y = r.y; double t = now_unix(), t0 = jobT0, t1 = t;
    if (t1 < t0 + 10) t1 = t0 + 10;
    if (most > 12) most = 12;
    for (j = 0; j < 5; j++) { gy_canvas_rect((gy_rect){ lx, y + 5, 10, 8 }, gy_stagec(j), 2); gy_canvas_text((int)(lx + 14), (int)y, nm[j], T->text_dim); lx += 14 + gy_text_width(nm[j]) + 18; }
    y += 22;
    for (i = 0; i < ncell && k < most; i++) {
        const LiveC *L = cells[i].lv; float ry = y + k * rh, bw = r.w - lw;
        if (!L || !L->nseg) continue;
        gy_canvas_cut(r.x, ry + 1, lw - 8, cells[i].theme, T->text);
        gy_canvas_rect((gy_rect){ r.x + lw, ry + 4, bw, rh - 8 }, T->card, 0);
        for (j = 0; j < L->nseg; j++) {
            double a = L->segT[j], b = j + 1 < L->nseg ? L->segT[j + 1] : (L->tEnd > 0 ? L->tEnd : t);
            float xa = (float)(r.x + lw + (a - t0) / (t1 - t0) * bw), xb = (float)(r.x + lw + (b - t0) / (t1 - t0) * bw);
            gy_canvas_rect((gy_rect){ xa, ry + 4, xb - xa > 1 ? xb - xa : 1, rh - 8 }, gy_stagec(L->segS[j]), 0);
        }
        k++;
    }
}
static gy_rect gy_take(float h) { gy_rect r; gy_row_h((int)h); gy_cols(1); gy_spacer(); r = gy_last_rect(); gy_row_h(0); return r; }          /* a box h high across the pane, for the canvas */
static void gy_big(float h, int nrw) {          /* the Big view: one base building, large, with the words beside it; every card small under it */
    const gy_theme *T = gy_theme_get(); Cell *c = &cells[bigNow]; const LiveC *L = c->lv; double ovr = oval_ratio(), t = now_unix(); WCHAR wb[160]; char b[200];
    gy_rect a = gy_avail(), bx, pr; float gap = 12, cwm, chm, rh = lvRows ? gy_rows_h(nrw) : 0, bh, pw, lh = gy_line_height(); int n = ncell, fit, first, i;
    cwm = n ? (a.w - (n - 1) * gap) / n : a.w; if (cwm > 170) cwm = 170; if (cwm < 104) cwm = 104;
    chm = (float)(ovr > 1.01 ? (cwm - 20) / ovr * 1.08 : cwm - 20) + 20 + 2 * lh + 30;
    bh = h - chm - gap - (rh ? rh + gap : 0); if (bh < 120) bh = 120;
    bx = gy_take(bh);
    pw = (float)(bh * (ovr > 1.01 ? ovr : 1.0)); if (pw > bx.w * 0.66f) pw = bx.w * 0.66f;
    gy_canvas_box(bx, T->card, T->accent, 12, 2);
    pr = (gy_rect){ bx.x + 12, bx.y + 12, pw - 24, bh - 24 };
    if (L && L->have && lvShape && (L->plan || L->npoly)) gy_live(bigNow, 3, L, pr);
    else if (c->img) gy_pic(bigNow, 0, c->img, pr);
    {   float tx = bx.x + pw + 10, tw = bx.w - pw - 26, ty = bx.y + 18;          /* the words beside it */
        gy_canvas_cut(tx, ty, tw, c->theme, T->text); ty += lh + 8;
        snprintf(b, sizeof b, "design %s-%d, detail %d of 4", c->seed, c->n, c->tier); gy_canvas_text((int)tx, (int)ty, b, T->text_dim); ty += lh + 14;
        gy_canvas_text((int)tx, (int)ty, "NOW", T->text_dim); ty += lh + 2;
        if (L && L->have) live_text(L, wb, 160); else WCOPY(wb, L"starting ...");
        gy_canvas_cut(tx, ty, tw, wb, T->accent); ty += lh + 14;
        if (lvTime) {
            double f = live_frac(L, t);
            gy_canvas_text((int)tx, (int)ty, "TIME LEFT", T->text_dim); ty += lh + 2;
            live_left(L, t, wb, 160); gy_canvas_cut(tx, ty, tw, wb, T->text); ty += lh + 6;
            if (f >= 0) { gy_canvas_rect((gy_rect){ tx, ty, tw, 10 }, T->button, 5); gy_canvas_rect((gy_rect){ tx, ty, (float)(tw * (f > 1 ? 1 : f)), 10 }, T->accent, 5); } ty += 24;
        }
        if (L && L->have && L->nt.threads) { snprintf(b, sizeof b, "this base: %d thread%s for the height field and the mesh", L->nt.threads, L->nt.threads == 1 ? "" : "s"); gy_canvas_text((int)tx, (int)ty, b, T->text_dim); }
        swprintf(wb, 160, L"%d of %d bases done. Click another building card to watch it.", doneN, wanted); gy_canvas_cut(tx, bx.y + bh - lh - 14, tw, wb, T->text_dim);
    }
    if (rh) gy_rows(gy_take(rh));
    fit = (int)((a.w + gap) / (cwm + gap)); if (fit < 1) fit = 1; if (fit > n) fit = n;          /* every card of this build, small, in one row (slid so the one shown stays in view) */
    first = bigNow - fit / 2; if (first > n - fit) first = n - fit; if (first < 0) first = 0;
    gy_row_h((int)chm); gy_cols(fit);
    for (i = first; i < first + fit; i++) { gy_id_push(i + 5000); gy_card(i); gy_id_pop(); }
    gy_row_h(0);
}
static void gy_cards(float h) {          /* the grid of cards, scrolled; COLOUR toggles under it for built cards with a colour view */
    gy_rect a = gy_avail(); float cw = 230, chh = 250; int cols = (int)((a.w - 16) / (cw + 8)), i, row;
    if (cols < 1) cols = 1;
    cw = (a.w - 16) / cols - 8; chh = cw * 0.82f + 2 * gy_line_height() + 30;
    gy_scroll_begin("cards", (int)h);
    if (!ncell) gy_text_col(gy_theme_get()->text_dim, "Choose a style and a size on the left, then Show choices.");
    for (row = 0; row * cols < ncell; row++) {
        gy_row_h((int)chh); gy_cols(cols);
        for (i = row * cols; i < ncell && i < (row + 1) * cols; i++) { gy_id_push(i + 5000); gy_card(i); gy_id_pop(); }
        for (; i < (row + 1) * cols; i++) gy_spacer();
        gy_row_h(0);
        {   int any = 0; for (i = row * cols; i < ncell && i < (row + 1) * cols; i++) any |= (cells[i].state == ST_OK || cells[i].state == ST_VARIANT) && cells[i].img3c;
            if (any) { gy_cols(cols); for (i = row * cols; i < (row + 1) * cols; i++) { if (i < ncell && (cells[i].state == ST_OK || cells[i].state == ST_VARIANT) && cells[i].img3c) { gy_id_push(i + 6000); if (gy_chip("COLOUR", cells[i].col)) act(H_COL, i); gy_hint(H_COL, i); gy_id_pop(); } else gy_spacer(); } gy_row(0, NULL); } }
    }
    gy_scroll_end();
}
static void gy_middle(float h) {          /* the cards, or the Big view; the rows over time under the cards while building */
    int nrw = busy == 2 && lvRows ? rows_count() : 0; float rh;
    bigNow = big_choose();
    if (bigNow >= 0) { gy_big(h, nrw); return; }
    rh = gy_rows_h(nrw);
    gy_cards(h - rh);
    if (rh) gy_rows(gy_take(rh));
}
static void gy_bottom(void) {          /* what to do with the picks */
    char b[80]; int np = npicked();
    gy_row(7, (float[]){ 110, 100, 90, 130, 0, 120, 220 });
    if (busy == 2) gy_text_col(gy_theme_get()->accent, "%d to go", wanted - doneN); else gy_text_col(np ? gy_theme_get()->accent : gy_theme_get()->text_dim, np == 1 ? "1 picked" : "%d picked", np);
    if (busy || !ncell) gy_disable_begin(); if (gy_button("Pick all")) act(H_ALL, 0); gy_hint(H_ALL, 0); if (busy || !ncell) gy_disable_end();
    if (busy || !np) gy_disable_begin(); if (gy_button("Clear##picks")) act(H_CLEAR, 0); gy_hint(H_CLEAR, 0); if (busy || !np) gy_disable_end();
    if (busy || !ncell) gy_disable_begin(); if (gy_button("More choices")) act(H_MORE, 0); gy_hint(H_MORE, 0); if (busy || !ncell) gy_disable_end();
    if (gy_button(showDetails ? "Hide details##det" : "Details##det")) act(H_DETAILS, 0); gy_hint(H_DETAILS, 0);
    if (gy_button("Open folder")) act(H_OPEN, 0); gy_hint(H_OPEN, 0);
    if (busy) { if (gy_button("Stop##go")) act(H_STOP, 0); gy_hint(H_STOP, 0); }
    else {
        if (np == 1) snprintf(b, sizeof b, "Build 1 base##go"); else if (np) snprintf(b, sizeof b, "Build %d bases##go", np); else snprintf(b, sizeof b, "Build the picked bases##go");
        if (!np) gy_disable_begin(); if (gy_button_accent(b)) act(H_GO, 0); gy_hint(H_GO, 0); if (!np) gy_disable_end();
    }
    gy_row(0, NULL);
}
static void gy_details(void) {          /* what the kit itself says, newest at the bottom */
    int first = 0, last = -1, k; char line[400];
    gy_scroll_begin("details", 0);
    gy_scroll_rows(nlog, &first, &last);
    for (k = first; k <= last && k < nlog; k++) { gy_utf8(logv[k], line, sizeof line); gy_text_col(gy_theme_get()->text_dim, "%s", line); }
    gy_scroll_end();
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
    gy_top();
    {   static float cardsH = -1; gy_rect r = gy_avail(); float bar = gy_line_height() + 28;
        if (showDetails) {          /* the cards and the bottom bar over Details; the line between them is dragged (detailsh in the ini) */
            if (cardsH < 0) cardsH = r.h - detWant;
            gy_split("details", GY_V, &cardsH, r.h - DET_H0);
            gy_middle(gy_avail().h - bar); gy_bottom();
            gy_pane(); gy_details(); gy_split_end();
            detWant = (int)(r.h - cardsH);          /* saved as detailsh, as before */
        } else { gy_middle(r.h - bar); gy_bottom(); }
    }
    gy_split_end();
    gy_help();
    gy_keys();
    if (gyHk != hovK || gyHi != hovI) { hovK = gyHk; hovI = gyHi; hint_set(gyHk, gyHi); th_hover(hovK == H_THEME && hovI == 0, 0, 0); gy_wake(); }          /* the hint at the top for what is under the mouse */
    gyHk = H_NONE; gyHi = -1;
    if ((int)gySideW != sideWant) sideWant = (int)gySideW;          /* saved as sidew, as before */
}
static void gy_shot_view(const WCHAR *path) {          /* a test (BBB_LIVE_SHOTS): one frame drawn now, as it is, saved */
    char a[MAX_PATH * 3]; gy_utf8(path, a, sizeof a); gy_begin(); gy_ui(); gy_end(); gy_shot(a); alog("GUICy face: live shot %s", a);
}
static void gy_frames(void) {          /* from the message loop: every frame GUICy asked for */
    int n = 0; static int themed;
    if (gyOn && !themed) { themed = 1; gy_kit_theme(); }
    while (gyOn && gy_wants_frame() && n++ < 4) { gy_begin(); gy_ui(); gy_end(); }
    if (gyOn && selftest && n) { static int keyed, moved; char e[64]; int cx, cy;          /* tests: keys (hex VK codes, comma-separated) and a mouse move, posted as a user would */
        if (!moved && GetEnvironmentVariableA("BBB_TEST_GYMOVE", e, sizeof e) && sscanf(e, "%d,%d", &cx, &cy) == 2) { moved = 1; PostMessageW(hMain, WM_MOUSEMOVE, 0, MAKELPARAM(cx, cy)); }
        if (!keyed && GetEnvironmentVariableA("BBB_TEST_GYKEY", e, sizeof e)) { char *t = e; keyed = 1; while (*t) { unsigned vk = (unsigned)strtoul(t, &t, 16); if (vk) { PostMessageW(hMain, WM_KEYDOWN, vk, 0); PostMessageW(hMain, WM_KEYUP, vk, 0xC0000001); alog("test: key 0x%02x posted", vk); } if (*t == ',') t++; else break; } } }
    if (gyOn && selftest && n) { static int wheeled; char e[32]; int cx, cy; if (!wheeled && GetEnvironmentVariableA("BBB_TEST_GYWHEEL", e, sizeof e) && sscanf(e, "%d,%d", &cx, &cy) == 2) {          /* a test: wheel notches down over x */
        POINT pt = { cx, 300 }; wheeled = 1; ClientToScreen(hMain, &pt); PostMessageW(hMain, WM_MOUSEMOVE, 0, MAKELPARAM(cx, 300)); while (cy-- > 0) PostMessageW(hMain, WM_MOUSEWHEEL, MAKEWPARAM(0, (WORD)(short)-120), MAKELPARAM(pt.x, pt.y)); } }
    if (gyOn && selftest && n) { static int clicked; char e[32]; int cx, cy; if (!clicked && GetEnvironmentVariableA("BBB_TEST_GYCLICK", e, sizeof e) && sscanf(e, "%d,%d", &cx, &cy) == 2) {          /* a test: a click posted through the queue, as a mouse would */
        clicked = 1; PostMessageW(hMain, WM_MOUSEMOVE, 0, MAKELPARAM(cx, cy)); PostMessageW(hMain, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cx, cy)); PostMessageW(hMain, WM_LBUTTONUP, 0, MAKELPARAM(cx, cy)); alog("test: click posted at %d,%d (style %d)", cx, cy, selStyle); } }
    if (gyOn && selftest && n) { char sp[MAX_PATH]; if (GetEnvironmentVariableA("BBB_TEST_GYSHOT", sp, sizeof sp)) { gy_shot(sp); alog("GUICy face: shot %s, %dx%d", sp, gy_width(), gy_height()); } }          /* a test: GUICy's own frame */
}
