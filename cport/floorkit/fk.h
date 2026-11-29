/* fk.h: the floor kit in C. Floor detail for a base's ground: everything cut into, laid flat in or worn into the
   ground (paving, cracks, channels, grates, inlays, pools, ruts, roots lying flat). Nothing that stands on the base.

   Works on one height raster over the base (h, mm, a change to the ground: + raised, - cut in) and a material
   raster (kind, an index into names). The host (bbb_kit) builds its base as before; fk_floor_mesh() then adds the
   floor detail to the open ground of its mesh (see fk_mesh.c). Plain C99, no dependencies.

   Sizes are for FDM prints: grooves 0.3-0.6 mm wide, raised details >= 0.9 mm across and >= 0.2 mm tall.
   The C is the source of truth (the Python floorkit was the prototype). */
#ifndef FK_H
#define FK_H
#include <stdint.h>
#include <stddef.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_SQRT2
#define M_SQRT2 1.41421356237309504880
#endif
#ifndef M_SQRT1_2
#define M_SQRT1_2 0.70710678118654752440
#endif

/* thread-local storage: bbb_kit builds several bases at once on worker threads */
#if defined(_MSC_VER) && !defined(__clang__)
#define FK_TLS __declspec(thread)
#else
#define FK_TLS __thread
#endif

/* ------------------------------------------------------------------ random numbers: xoshiro256** */
typedef struct { uint64_t s[4]; int has_g; double g; } FkRng;
void fk_rng_seed(FkRng *r, uint64_t seed);
double fk_random(FkRng *r);                         /* [0, 1) */

/* ------------------------------------------------------------------ scratch memory: freed after each detail */
typedef struct FkArena { unsigned char *buf; size_t cap, used; struct FkArena *next; } FkArena;

/* ------------------------------------------------------------------ the floor */
#define FK_MAXMAT 250
typedef struct {
    int n;                    /* raster is n x n */
    double R, res, cx, cy;    /* half width (mm), cell size (mm), centre of the raster in the host's coordinates */
    double *h;                /* height change, mm, n*n, row j = y, col i = x */
    uint8_t *kind;            /* material per cell (0 = "ground") */
    uint8_t *free;            /* 1 = not yet taken by a detail */
    uint8_t *allow;           /* 1 = open ground the host lets us work on (the "disc"); never changes */
    int nmat; char *names[FK_MAXMAT];
    FkRng rng;
    FkArena arena;
    int strength_pct;         /* unused by details; 100 = normal */
    const uint8_t *bias;      /* where the next detail should go (fk_spot aims there 70% of the time); NULL = anywhere */
    double axis;              /* the base's axis (radians): paths, paving, plates and grates line up with it; NAN = none */
} Fk;

/* x, y of cell (i, j) relative to the raster centre (mm). Details work in these local coordinates. */
static inline double fk_x(const Fk *F, int i) { return -F->R + i * F->res; }
static inline double fk_y(const Fk *F, int j) { return -F->R + j * F->res; }
static inline size_t fk_ix(const Fk *F, int i, int j) { return (size_t)j * F->n + i; }

int  fk_init(Fk *F, double R, double res, uint64_t seed);   /* allow = the disc of radius R; 1 = ok */
void fk_free(Fk *F);
int  fk_mat(Fk *F, const char *name);                       /* index of a material name (added if new) */

/* scratch */
void  *fk_alloc(Fk *F, size_t bytes);                       /* zeroed, lives until fk_scratch_reset */
size_t fk_scratch_mark(Fk *F);
void   fk_scratch_reset(Fk *F, size_t mark);
uint8_t *fk_mask(Fk *F);                                    /* a zeroed n*n mask (scratch) */
double  *fk_field(Fk *F, double fill);                      /* an n*n field (scratch) */

/* rng helpers (numpy-like: fk_int's hi is exclusive) */
double fk_uniform(Fk *F, double a, double b);
int    fk_int(Fk *F, int lo, int hi_excl);
double fk_normal(Fk *F, double mu, double sd);
int    fk_pick_weighted(Fk *F, const double *w, int n);

/* ------------------------------------------------------------------ point lists (scratch) */
typedef struct { int n; double *x, *y; } FkPts;
FkPts fk_pts(Fk *F, int n);
FkPts fk_curve(Fk *F, double angle /* NAN = random */, double offset, double bend);   /* across the base, ends past the rim */
FkPts fk_walk(Fk *F, double sx, double sy, double length, double step, double turn, double heading /* NAN = random */);
FkPts fk_line(Fk *F, double x0, double y0, double x1, double y1, int n);
FkPts fk_offset(Fk *F, FkPts p, double off);                /* the line moved sideways by off (along its normals) */
FkPts fk_concat(Fk *F, FkPts a, FkPts b);
double fk_pts_length(FkPts p);
void   fk_pts_normal(FkPts p, int k, double *nx, double *ny);   /* unit normal at point k */
void   fk_pts_tangent(FkPts p, int k, double *tx, double *ty);  /* unit tangent */
void   fk_pts_at(FkPts p, double s, double *x, double *y, int *k);  /* the point at arc length s */

/* ------------------------------------------------------------------ distance fields (scratch) */
/* distance (mm) from every cell to the polyline; beyond maxd = INFINITY. arc (may be NULL): arc length of the nearest point. */
double *fk_dist_to(Fk *F, FkPts p, double maxd, double **arc);
/* distance (mm) from every cell inside mask to the nearest cell outside it (0 outside), like scipy's
   distance_transform_edt(mask) * res. idx (may be NULL): index (j*n+i) of that nearest outside cell. */
double *fk_edt(Fk *F, const uint8_t *mask, int **idx);

/* ------------------------------------------------------------------ masks */
uint8_t *fk_disc(Fk *F);                                    /* a copy of allow */
uint8_t *fk_blob(Fk *F, double cx, double cy, double r, double wobble, int lobes);
void fk_claim(Fk *F, const uint8_t *m);                     /* free &= ~m */
void fk_take(Fk *F, double cx, double cy, double r);        /* claim a circle */
void fk_paint(Fk *F, const uint8_t *m, const char *name);
int  fk_count(Fk *F, const uint8_t *m);
void fk_and(Fk *F, uint8_t *a, const uint8_t *b);
void fk_andnot(Fk *F, uint8_t *a, const uint8_t *b);
void fk_or(Fk *F, uint8_t *a, const uint8_t *b);
double fk_median(Fk *F, const uint8_t *m);                  /* median height over a mask (0 if empty) */

/* a window of cells around a point: loop j = j0..j1-1, i = i0..i1-1 */
typedef struct { int i0, i1, j0, j1; } FkWin;
FkWin  fk_win(const Fk *F, double cx, double cy, double r);
double fk_win_median(Fk *F, FkWin w);                       /* median height in the window */

int fk_inside(Fk *F, double x, double y, double margin);   /* on allowed ground, more than margin mm from its edge */
void fk_rim_forget(void);                                   /* call after changing F->allow */
/* an angle that lines up with the base's axis: the axis itself, square to it, or (30%) at 45 degrees, +-8 degrees; random when there is no axis */
double fk_axis_angle(Fk *F);
/* the print check (fk_check.c): fills grooves narrower than 2 gr, smooths raised parts thinner than 2 rr */
/* the style's ground (fk_ground.c): natural ground or laid floor over all open floor, around what is already built */
int fk_ground(Fk *F, const char *style, double fade);
int fk_print_check(Fk *F, double gr, double rr, const double *before_strength, double strength);
/* a free place with room r (shrinks the room if none), inside the rim; where may be NULL. 0 = none found */
int fk_spot(Fk *F, double r, const uint8_t *where, double *cx, double *cy);
/* a blob of radius r at a spot (clipped to the disc, 0.8 mm off the rim). 0 = no room. */
int fk_patch(Fk *F, double r, double wobble, double *cx, double *cy, uint8_t **m);

/* ------------------------------------------------------------------ noise */
double *fk_noise(Fk *F, double scale, double amp, int octaves);   /* smooth value noise field, about -amp..amp */

/* ------------------------------------------------------------------ primitives (all work on F->h / F->kind) */
/* stones/tiles: label + distance to the joint centre line -> raised stones with chamfer, joints cut */
void fk_apply_stones(Fk *F, const uint8_t *mask, const int *label, const double *edge, const double *cell_h, int ncell,
                     const char *name, double joint_w, double joint_d, double chamfer);
void fk_terrain(Fk *F, const uint8_t *mask, double scale, double amp, const char *name, double base);
void fk_voronoi(Fk *F, const uint8_t *mask, int ncell, const char *name, double base, double jitter, double joint_w, double joint_d, double chamfer, double tilt);
void fk_bond(Fk *F, const uint8_t *mask, double angle, double length, double width, const char *name, double base,
             double stagger, double jitter, double joint_w, double joint_d, double chamfer, int random_rows);
void fk_planks(Fk *F, const uint8_t *mask, double angle, const char *name, double width, double length, double base);
void fk_hexes(Fk *F, const uint8_t *mask, double size, const char *name, double base, double jitter);
void fk_plates(Fk *F, const uint8_t *mask, double angle, double w, double l, const char *name, double base, int rivets, int diamond);
void fk_herring(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base);
void fk_basket(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base, int nsplit);
void fk_fan(Fk *F, const uint8_t *mask, double angle, double a, const char *name, double base, double sett);
void fk_scales(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_sunburst(Fk *F, const uint8_t *mask, double cx, double cy, int wedges, const char *name, double base, double ring);
void fk_tris(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_perforated(Fk *F, const uint8_t *mask, double angle, const char *name, double base);
void fk_corrugated(Fk *F, const uint8_t *mask, double angle, const char *name, double base);
void fk_ripples(Fk *F, const uint8_t *mask, double angle, double spacing, double amp, const char *name);
/* new patterns (fk_patterns.c) */
void fk_pinwheel(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_hopscotch(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_ashlar(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_stack(Fk *F, const uint8_t *mask, double angle, double l, double w, const char *name, double base);
void fk_flemish(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base);
void fk_parquet(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base);
void fk_chevron(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base);
void fk_octdot(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_trihex(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_zigzag_pavers(Fk *F, const uint8_t *mask, double angle, double W, const char *name, double base);
void fk_rings(Fk *F, const uint8_t *mask, double cx, double cy, double ring, double sett, const char *name, double base);
void fk_spiral(Fk *F, const uint8_t *mask, double cx, double cy, double pitch, double sett, const char *name, double base);
void fk_crazy(Fk *F, const uint8_t *mask, double cell, const char *name, double base);
void fk_versailles(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_diamonds(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_weave(Fk *F, const uint8_t *mask, double angle, double w, const char *name, double base);
void fk_brickgrid_border(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);
void fk_cobble_rows(Fk *F, const uint8_t *mask, double angle, double s, const char *name, double base);

void fk_cut_line(Fk *F, FkPts p, double width, double depth, const char *name, char profile /* 'v','u','f' */, const uint8_t *mask);
void fk_tube(Fk *F, FkPts p, double dia, const char *name, double sink);
void fk_pit(Fk *F, double cx, double cy, double r, double depth, const char *name, double lip);
void fk_pool(Fk *F, const uint8_t *mask, double depth, const char *name, int has_level, double level);
void fk_track(Fk *F, FkPts p, double gauge, double rail_w, double rail_h, double sl_w, double sl_len, double sl_h, double pitch, int ballast);
void fk_cracks(Fk *F, int n, const uint8_t *mask, double len0, double len1, double width, double depth);
void fk_glyph_ring(Fk *F, double cx, double cy, double r, double w, double depth, const char *name, int spokes);
void fk_slots(Fk *F, const uint8_t *mask, double angle, double pitch, double slot_w, double depth, const char *name, double frame);
void fk_pebbles(Fk *F, int n, const uint8_t *mask, double r0, double r1, double h0, double h1, const char *name);

/* helpers from the round-2 details (signatures2.py) used by many details */
void fk_poly_cracks(Fk *F, const uint8_t *mask, double cell, double w, double depth, const char *name, double lift);
void fk_scatter(Fk *F, const uint8_t *mask, int n, double s0, double s1, double h0, double h1, const char *shape /* chip leaf dot needle */, const char *name);
void fk_lid(Fk *F, double cx, double cy, double r, const char *name, int square, int cross, int bolts);
void fk_slot_plate(Fk *F, double cx, double cy, double L, double W, const char *name, double slot, double pitch, double depth);
void fk_ring_of_stones(Fk *F, double cx, double cy, double r, int n, double size, const char *name, double dish);
FkPts fk_rills(Fk *F, double sx, double sy, double length, double w, double depth, int branches, const char *name, double heading);
void fk_trail(Fk *F, double step, double s0, double s1, double depth, const char *name, int pair);
/* raise cells in a window to top where top is higher (raise_to); cut = lower by depth */
void fk_raise_to(Fk *F, FkWin w, const uint8_t *wmask /* n*n, NULL = all */, double top, const char *name);

/* ------------------------------------------------------------------ details */
typedef const char *(*FkDetailFn)(Fk *F);          /* returns its label when it built something, NULL if it found no room */
typedef struct { const char *name; FkDetailFn fn; } FkDetail;
const FkDetail *fk_find_detail(const char *name);  /* the hand-made details (fk_sig_*.c) and the generic ones */

/* style tables (fk_styles.c) */
int fk_nstyles(void);
const char *fk_style_name(int k);
/* build the floor detail for one style: picks count details (0 = by size: 2-3 on 30 mm, more on bigger bases).
   labels (may be NULL): the names of what was built, one per line. returns how many were built. */
int fk_build(Fk *F, const char *style, int count, char *labels, int lablen);
/* the same with a base number: index >= 0 = the index-th combination of the set's shuffled list (set_seed), so every
   base number of one set gets a different combination; -1 = random. */
int fk_build_ex(Fk *F, const char *style, int count, long index, uint64_t set_seed, char *labels, int lablen);
double fk_combinations(const char *style, double R);          /* how many different combinations a style has at this size */
/* laid surfaces breaking up into the ground at their edges (fk_edges.c) */
void fk_break_edges(Fk *F, const uint8_t *mask, double band);

/* 1: fk_build_ex lays no ground (fk_ground) after the details; the host's own texture covers the rest. Per thread. */
extern _Thread_local int fk_skip_ground;
/* the share (0..1) of the open floor that gets the ground, in soft noise patches; 1 = all of it (v4). Per thread. */
extern _Thread_local double fk_ground_mix;
/* ------------------------------------------------------------------ the host side: bbb_kit's mesh (fk_mesh.c) */
typedef struct {
    const unsigned char *mask; int mw, mh; double mx0, my0, mstep;   /* grain.c's ground mask (GT_*), may be NULL */
    int smooth_code;           /* the mask value that means "not ground" (GT_SMOOTH = 255) */
    double margin;             /* mm kept clear of objects / water / walls (default 0.8) */
    double res;                /* raster cell, mm (0 = by base size) */
    double split;              /* longest edge on detailed ground, mm (0 = by base size) */
    int count;                 /* details per base (0 = by size) */
    double strength;           /* 1 = normal; heights times this (0.5 .. 2) */
    int base_number;           /* 0 = pick at random; n >= 1 = base n of a set: no two base numbers of a set get the same combination */
    uint64_t set_seed;         /* the set's own shuffle (with base_number) */
} FkMeshOpt;
/* add floor detail to the flat, upward ground faces of a closed mesh (v: nv x 3 doubles, f: nt x 3 ints, realloc'd).
   The mesh stays closed: split edges are shared, points on a face that is not open ground never move.
   Returns the number of details built (>= 0), or -1 when out of memory (the mesh is then still whole). */
int fk_floor_mesh(double **v, int *nv, int **f, int *nt, const char *style, uint64_t seed, const FkMeshOpt *o,
                  char *labels, int lablen);
#endif
