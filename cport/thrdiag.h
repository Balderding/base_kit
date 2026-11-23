/* PLAN-threads step 0 (2026-11-23): time accounting for the layout, read by pipeline.c (BBB_THREADS_DIAG) */
typedef struct { double setup, make, final_, pre, shells_s3, shells_smooth, shells_ork, chain_max, d2, bare_buf, bare_near, bare_total; long bare_calls; long finds, tries, accepted, acc_hist[12], chains, cl_tries, cl_finds, cl_acc; } ThrDiag;
extern ThrDiag thr_diag;
/* the scene's phases (compose_body): a name and its milliseconds, in the order first seen */
typedef struct { const char *name[32]; double ms[32]; int n; double last; } ThrPhases;
extern ThrPhases thr_ph;
void thr_ph_mark(const char *name);
double thr_ms(void);
