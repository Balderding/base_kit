// tbbcap.cpp: TBB's worker threads for Manifold. The user, 2026-11-23: "use as many threads as we can", "dynamic":
// speed max (the default) = every core (the kit's work runs below normal priority, so a game in front still comes
// first); speed light (KIT_SPEED=light, settings "speed": "light") = half the cores, at most 4. KIT_TBB_THREADS
// overrides. tbb_cap() runs at the first Manifold use (mf_join, mf_simplify, the rocks), after the job set KIT_SPEED.
#include <oneapi/tbb/global_control.h>
#include <thread>
#include <cstdlib>
extern "C" int tbb_cap_budget(void) {
    int c = (int)std::thread::hardware_concurrency(), n; const char *sp = std::getenv("KIT_SPEED");
    if (const char *tc = std::getenv("BBB_TEST_CORES")) { int v = std::atoi(tc); if (v > 0) c = v; }          // a test: another machine size
    if (sp && (sp[0] == 'l' || sp[0] == 'L')) { n = c / 2; if (n > 4) n = 4; } else n = c;
    if (n < 1) n = 1;
    if (const char *e = std::getenv("KIT_TBB_THREADS")) { int v = std::atoi(e); if (v >= 1) n = v; }
    return n;
}
extern "C" void tbb_cap(void) {
    static oneapi::tbb::global_control *gc = nullptr;
    if (gc) return;
    gc = new oneapi::tbb::global_control(oneapi::tbb::global_control::max_allowed_parallelism, (size_t)tbb_cap_budget());
}
// PLAN-threads C: a lower cap while the kit's own threads also run (TBB honours the lowest active global_control)
extern "C" void *tbb_cap_push(int n) { if (n < 1) n = 1; return new oneapi::tbb::global_control(oneapi::tbb::global_control::max_allowed_parallelism, (size_t)n); }
extern "C" void tbb_cap_pop(void *g) { delete (oneapi::tbb::global_control *)g; }
