/* gy_face.c: bbb_kit's window drawn by GUICy (work\PLAN-guicy-port.md, the A1 pilot), included by bbb_kit.c when it
   is built with BBB_UI=gy (-DBBB_GY). GUICy draws into the kit's own window (gy_attach); the window procedure hands
   every message to gy_event first; the message loop runs a frame whenever GUICy wants one. The kit's state, jobs,
   timers, ini and undo stay in bbb_kit.c. GUICy is guicy.h from your GUICy checkout (GUICY_DIR), read-only from here.
   P0: an empty frame in the real window. */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
static int gyOn;          /* gy_attach took the window */
static void gy_ui(void) {
    gy_section("Balderding's Ballin Base Kit on GUICy");
    gy_text("P0: GUICy draws in the kit's own window. The settings, cards and jobs come in the next steps.");
}
static void gy_frames(void) {          /* from the message loop: every frame GUICy asked for */
    int n = 0;
    while (gyOn && gy_wants_frame() && n++ < 4) { gy_begin(); gy_ui(); gy_end(); }
    if (gyOn && selftest && n) { char sp[MAX_PATH]; if (GetEnvironmentVariableA("BBB_TEST_GYSHOT", sp, sizeof sp)) { gy_shot(sp); alog("GUICy face: shot %s, %dx%d", sp, gy_width(), gy_height()); } }          /* a test: GUICy's own frame */
}
