/* the UI check (2026-11-20), part of bbb_kit.c's --resizetest when BBB_TEST_UICHECK is set: at the size the window has now,
   every click area is checked (two that overlap, one cut off by the window's edge), then every safe one is clicked where it
   is drawn and the window's state is compared before and after (each must change something), and put back. Clicks that
   start a job or open a folder are not made (Show, Build, Quick, More, Stop, Open folder). Writes <shot>.<tag>.uicheck.txt. */
static void ui_state(char *s, size_t n) {
    int i, pk = 0; for (i = 0; i < ncell; i++) pk += cells[i].picked;
    snprintf(s, n, "st%d sz%d de%d mi%d n%d sup%d join%d sc%d obj%d mf%d%d%d%d thr%d gpu%d pix%d tex%d font%d view%d parts%d p%d%d%d%d%d det%d help%d picks%d col%d th%d str%d seed%d multi%u/%u save%d pr%d",
             selStyle, selSize, selDetail, selMini, selCount, selSup, selJoin, selScale, selObj, mfOn[0], mfOn[1], mfOn[2], mfOn[3], spThr, spGpu, lookPix, lookTex, lookFont,
             lvView, lvParts, lvCores, lvGpu, lvShape, lvTime, lvRows, showDetails, showHelp, pk, ncell > 0 ? cells[0].col : 0, selTheme, selStr, seedEdit * 1000 + (int)strlen(seedBuf), sizeMulti, sizeMask, setSave, selPrinter);
}
static const char *KN[] = { "none", "style", "size", "detail", "mini", "count", "overhangs", "show", "more", "all", "clear", "go", "stop", "open", "details", "card", "help", "quick", "scale", "oval", "look", "speed", "view", "parts", "colour", "join", "manifold", "objsize", "models", "theme", "seed", "strength", "several", "set", "printer", "square", "fold", "plate", "mend" };
static void ui_check(const WCHAR *tag) {
    WCHAR p[MAX_PATH]; FILE *f; RECT c; int i, j, nh, bad = 0, nclick = 0, nnochange = 0; struct { RECT r; int kind, idx; } H[400]; char a[400], b[400];
    swprintf(p, MAX_PATH, L"%ls.%ls.uicheck.txt", stShot, tag); f = _wfopen(p, L"w"); if (!f) return;
    capture(NULL); GetClientRect(hMain, &c);
    nh = nhit; for (i = 0; i < nh; i++) { H[i].r = hits[i].r; H[i].kind = hits[i].kind; H[i].idx = hits[i].idx; }
    fprintf(f, "window %dx%d scale %.2f font %d side_max %d click_areas %d side_need_at_1 %.0f tight %d\n", (int)c.right, (int)c.bottom, SC, FS, sideMax, nh, sideNeed / SC, sideTight);
    for (i = 0; i < nh; i++) {          /* cut off, or overlapping another */
        RECT x;
        if (H[i].kind == H_CARD) continue;
        if (H[i].r.left < 0 || H[i].r.right > c.right + 1 || H[i].r.bottom > c.bottom + 1 || H[i].r.top < -1) {
            if (!(H[i].r.left < S(SIDE_W) && sideMax > 0)) { fprintf(f, "CUT %s %d at %ld,%ld-%ld,%ld\n", KN[H[i].kind], H[i].idx, H[i].r.left, H[i].r.top, H[i].r.right, H[i].r.bottom); bad++; }
        }
        for (j = i + 1; j < nh; j++) if (H[j].kind != H_CARD && IntersectRect(&x, &H[i].r, &H[j].r) && (x.right - x.left) * (x.bottom - x.top) > 4 && !(H[i].kind == H[j].kind && H[i].idx == H[j].idx)) {
            fprintf(f, "OVERLAP %s %d and %s %d\n", KN[H[i].kind], H[i].idx, KN[H[j].kind], H[j].idx); bad++;
        }
    }
    for (i = 0; i < nh; i++) {          /* click each safe one where it is drawn: it must change the state; then put it back */
        int k = H[i].kind, cx = (H[i].r.left + H[i].r.right) / 2, cy = (H[i].r.top + H[i].r.bottom) / 2, keep[40], m = 0, *V[] = { &selStyle, &selSize, &selDetail, &selMini, &selCount, &selSup, &selJoin, &selScale, &selObj, &mfOn[0], &mfOn[1], &mfOn[2], &mfOn[3], &spThr, &spGpu, &lookPix, &lookTex, &lookFont, &lvView, &lvParts, &lvCores, &lvGpu, &lvShape, &lvTime, &lvRows, &showDetails, &showHelp,
                                                                                                                       &selTheme, &selStr, &seedEdit, &sizeMulti, &setSave, &selPrinter, &moreOpen, &platePick, &mendThin };          /* review P2-5: the plan B rows put back too */
        int nv = (int)(sizeof V / sizeof V[0]), pk[MAXC], q; unsigned kmask = sizeMask; char kseed[16]; SCOPY(kseed, seedBuf);
        if (k == H_SHOW || k == H_GO || k == H_QUICK || k == H_MORE || k == H_FOLD || k == H_STOP || k == H_OPEN || k == H_NONE || k == H_MODELS) continue;
        if (cy < 0 || cy >= c.bottom || cx < 0 || cx >= c.right) continue;
        for (m = 0; m < nv; m++) keep[m] = *V[m]; for (q = 0; q < ncell; q++) pk[q] = cells[q].picked;
        if (k == H_SET && H[i].idx < 3) {          /* a set: first save one that differs (strength), so loading it must change something */
            int ks = selStr; setSave = 0; selStr = (selStr + 1) % NSTR; set_io(H[i].idx, 1); selStr = ks;
        }
        ui_state(a, sizeof a);
        SendMessageW(hMain, WM_MOUSEMOVE, 0, MAKELPARAM(cx, cy)); SendMessageW(hMain, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cx, cy)); SendMessageW(hMain, WM_LBUTTONUP, 0, MAKELPARAM(cx, cy));
        ui_state(b, sizeof b); nclick++;
        if (!strcmp(a, b)) {          /* nothing changed: fine only for a choice already chosen, or count at its end */
            int chosen = (k == H_THEME && H[i].idx == 0 && selTheme == 0) || (k == H_STR && H[i].idx == selStr) || (k == H_PRINTER && H[i].idx == selPrinter) || (k == H_SEED && H[i].idx == 1 && !seedBuf[0] && !seedEdit) || (k == H_STYLE && H[i].idx == selStyle) || (k == H_SIZE && H[i].idx == selSize) || (k == H_OVAL && H[i].idx + NROUND == selSize) || (k == H_SQ && H[i].idx + NROUND + NOVAL == selSize) || (k == H_DETAIL && H[i].idx == selDetail) || (k == H_MINI && H[i].idx == selMini) ||
                         (k == H_SCALE && H[i].idx == selScale) || (k == H_OBJ && H[i].idx == selObj) || (k == H_VIEW && H[i].idx == lvView) || (k == H_COUNT && (H[i].idx == 0 || (H[i].idx < 0 && selCount == 1) || (H[i].idx > 0 && selCount == 20)));
            if (!chosen) { fprintf(f, "NO CHANGE %s %d (clicked at %d,%d)\n", KN[k], H[i].idx, cx, cy); nnochange++; }
        }
        for (m = 0; m < nv; m++) *V[m] = keep[m]; for (q = 0; q < ncell; q++) cells[q].picked = pk[q]; sizeMask = kmask; SCOPY(seedBuf, kseed);
        speed_env(); capture(NULL);
    }
    fprintf(f, "clicked %d, no change %d, layout problems %d\n", nclick, nnochange, bad);
    fclose(f);
}
/* the Alt+Space check (2026-12-03), part of --resizetest when BBB_TEST_ALTSPACE is set: Alt+Space must reach DefWindowProc, which
   opens the window's own menu (Restore, Move, Size, Minimize, Maximize, Close). GUICy before a8db1dc took WM_SYSKEYDOWN and
   WM_SYSCHAR itself, so the menu never opened in the GUICy face. Hidden: the keys are sent to the kit's own test window (off
   screen, never shown active) with SendMessage: no SendInput, no real keyboard, no focus or foreground change. The window menu
   itself is not opened (it is a modal loop): the test's default procedure counts SC_KEYMENU and stops there. In the GUICy face
   the window has GUICy on it (gy_attach) and every key goes through gy_event first, as in use. Writes <shot>.altspace.txt;
   exit 0 when all pass, 1 when not. */
static int asKey, asChar, asMenu, asOther;
static LRESULT WINAPI as_def(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_SYSKEYDOWN && w == VK_SPACE) asKey++;
    else if (m == WM_SYSCHAR && w == ' ') asChar++;
    else if (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_KEYMENU) { if (l == ' ') asMenu++; else asOther++; return 0; }          /* the window menu would open here */
    return DefWindowProcW(h, m, w, l);
}
static int altspace_check(void) {
    WCHAR p[MAX_PATH]; FILE *f; int ok, face = 0; LPARAM lp = 0x20390001;          /* repeat 1, scan code 0x39 (Space), Alt held (bit 29) */
    HWND fg0 = GetForegroundWindow(), fg1;
#ifdef BBB_GY
    face = gyOn;
#endif
    defProc = as_def;
    SendMessageW(hMain, WM_SYSKEYDOWN, VK_SPACE, lp);
    SendMessageW(hMain, WM_SYSCHAR, ' ', lp);          /* what TranslateMessage makes of the key down */
    SendMessageW(hMain, WM_SYSKEYUP, VK_SPACE, lp | (LPARAM)0xC0000000);
    defProc = DefWindowProcW;
    fg1 = GetForegroundWindow();
    ok = asKey == 1 && asChar == 1 && asMenu == 1 && fg1 != hMain;
    swprintf(p, MAX_PATH, L"%ls.altspace.txt", stShot); f = _wfopen(p, L"w");
    if (f) {
        fprintf(f, "face %s\n", face ? "GUICy (attached)" : "GDI+");
        fprintf(f, "%s DefWindowProc got WM_SYSKEYDOWN VK_SPACE (%d)\n", asKey == 1 ? "PASS" : "FAIL", asKey);
        fprintf(f, "%s DefWindowProc got WM_SYSCHAR ' ' (%d)\n", asChar == 1 ? "PASS" : "FAIL", asChar);
        fprintf(f, "%s DefWindowProc got WM_SYSCOMMAND SC_KEYMENU ' ', the window menu (%d; other SC_KEYMENU %d)\n", asMenu == 1 ? "PASS" : "FAIL", asMenu, asOther);
        fprintf(f, "%s the window never came to the front (foreground before %s, after %s)\n", fg1 != hMain ? "PASS" : "FAIL", fg0 == hMain ? "ours" : "not ours", fg1 == hMain ? "ours" : "not ours");
        fprintf(f, "%s\n", ok ? "ALL PASS" : "SOME FAIL"); fclose(f);
    }
    return ok ? 0 : 1;
}
