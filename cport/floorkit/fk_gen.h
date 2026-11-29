/* fk_gen.h: one generic floor detail = a routine + its numbers (see fk_gen.c for each routine's p[] order). */
#ifndef FK_GEN_H
#define FK_GEN_H
#include "fk.h"
enum { G_LID = 1, G_GRATE, G_PATTERN, G_CRACKS, G_RILLS, G_SCATTER, G_RING, G_PITS, G_CHANNEL, G_GLYPHRING, G_TUBES, G_PRINTS,
       G_SLAB, G_STEPS, G_BAND, G_DIP, G_POOL, G_DOMES, G_RIDGES, G_STONES_LINE, G_BOARDS, G_RAILS, G_IMPACT, G_DRAWING,
       G_RIVETS, G_CRATER, G_FISSURE, G_TILES_INLAY, G_WORN_PATH, G_LEDGE };
typedef struct { const char *label; int gen; double p[16]; const char *s; } FkGen;
const char *fkg_run(Fk *F, const FkGen *g);          /* label when built, NULL when no room */

/* a style: always-on details (dna) and its pool of signature details (hand-made by name, or generic by index) */
typedef struct { double w; const char *hand; int gen; int major; } FkSig;          /* hand != NULL: a hand-made detail; else FK_GEN[gen]. major: a base's main feature (a path, plaza, pool, big inlay) */
typedef struct { const char *name; const char *const *dna; int ndna; const FkSig *sig; int nsig; } FkStyle;
const char *fk_run_sig(Fk *F, const FkSig *s);          /* one detail of a style's pool (scratch reset after) */
extern const FkGen FK_GEN[]; extern const int FK_NGEN;
extern const FkStyle FK_STYLES[]; extern const int FK_NSTYLES;
#endif
