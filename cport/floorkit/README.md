# floorkit: floor detail for bbb_kit bases (C)

The rules it follows are in `RULES.md`.

Floor detail is everything **cut into, laid flat in or worn into the ground**: paving and laying patterns, cracks,
channels, grates, hatches, inlays, pools, ruts, rails, roots and cables lying flat. Nothing that stands up off the
base (that stays bbb_kit's objects). All sizes are for FDM: grooves 0.3-0.6 mm wide, raised parts at least 0.9 mm
across and 0.2 mm tall.

## How it plugs in
`runner.c` builds the base as before. Right after `mesh_merge` and before `grain_apply` it calls

    fk_floor_mesh(&m.v, &m.nv, &m.f, &m.nt, style, seed, &opt, labels, sizeof labels);

1. Open ground = flat, upward faces not on a `GT_SMOOTH` cell of grain's own mask (`grain_mask`: water, object
   tops). It is drawn into a raster and kept `floor_detail_margin_mm` (0.6) clear of walls, object feet, water and rim.
2. The style's details are built on that raster (a height change per cell, `fk_build_ex`): its always-on details,
   then **one main feature** (a path, plaza, pool or big inlay: the pool's "majors", measured by how much ground
   each covers) and **supporting details** around it (1-2 on 30 mm, more on bigger bases).
   - Laid surfaces come as an island, a **path** running across the base, or an **area from the rim**.
   - Paving **breaks up into the ground** at its edges (`fk_edges.c`): stones missing or sunk, soil washed over the
     joints in a ragged front, a soil shoulder, broken pieces lying outside.
   - **No repeats in a set:** base number n gets the n-th combination of a keyed shuffle (a Feistel permutation) of
     all the style's combinations, so different base numbers get different combinations with no shared state
     between threads. A detail that finds no room hands over to a stand-in picked per base.
3. Ground faces are split where the surface bends (shared edge midpoints as grain.c, so the mesh stays closed;
   error-driven, so flat tops and straight slopes stay coarse).
4. Points of open ground move by the raster; points on any other face never move, with a 0.3 mm fade from them.

Grain then textures what is left flat. Settings: `floor_detail` (false: off unless turned on), `floor_detail_mix` (0: details only; up to 1: the ground below on that share of the floor), `floor_detail_count` (0 = by size),
`floor_detail_margin_mm` (0.6). Style strength scales the heights. The runner seeds each floor from the run's salt +
the base's name + the attempt (new every run and every retry) and each set's shuffle from salt + style + size.

Different combinations per style: 25 mm about 460, 30-60 mm 5,400-7,400 (about 6,200), 100 mm 38,000-69,000.
Every one is then placed, sized, turned and shaped afresh, so no two bases come out alike.
`BBB_FLOOR_LOG=path` logs what each base got.

## Ground (v4)
`fk_ground.c` lays each style's ground over all open floor after the details: natural ground (rock, packed earth, mud, sand, snow, ash, turf, leaf litter, flesh, resin) or laid floor (flagstones, ashlar, cobbles, deck plates, gothic tiles, alien hexes), often in two zones with a broken edge. It is called at the end of `fk_build_ex`, so `fk_floor_mesh` and bbb_kit get it with no change. See RULES.md, A–E.

## What is in it
| File | |
|---|---|
| `fk.h` | the API |
| `fk_core.c` | raster, scratch memory, xoshiro rng, masks, curves, distance fields, noise, the floor primitives |
| `fk_patterns.c` | 18 newer laying patterns: pinwheel, hopscotch, random ashlar, stack, Flemish, parquet, chevron, octagon-and-dot, tumbling blocks, zigzag pavers, ring setts, spiral setts, crazy paving, Versailles, harlequin, woven planks, bordered slabs, cobble rows |
| `fk_gen.c/.h` | 30 adjustable shape routines (lids, grates, pattern patches, crack networks, rills, scatters, rings, pits, channels, inlays, tubes, prints, slabs, steps, bands, dips, pools, domes, ridges, stepping stones, boards, rails, impacts, line drawings, rivets, craters, fissures, tile inlays, worn paths, ledges) |
| `fk_tables.c` | 700 generic details and every style's pool (42-46 each, 25 styles) |
| `fk_sig_a.c` .. `fk_sig_h.c` | 372 hand-made details (e-h: 8 new per style) |
| `fk_build.c` | picks a style's details for one floor: main feature + supporting, the no-repeat shuffle |
| `fk_edges.c` | paving breaking up into the ground |
| `fk_check.c` | the print check (narrow grooves filled, thin raised parts smoothed) |
| `fk_mesh.c` | the mesh pass above |

Older laying patterns are in `fk_core.c` too: running bond, voronoi flags, planks, hexes, plates, herringbone,
basketweave, fan setts, scales, sunburst, triangles, perforated, corrugated, ripples.

## Adding details and patterns
- **A detail from a shape routine:** add a row to `FK_GEN` in `fk_tables.c` (routine, numbers in the order in the
  comment above that routine in `fk_gen.c`, a word), then its index to the style's `SIG_` list with a weight.
- **A new laying pattern:** a function in `fk_patterns.c` (label + distance-to-joint per cell, then
  `fk_apply_stones`), a name in `g_pattern` in `fk_gen.c`, then `G_PATTERN` rows that use it.
- **A hand-made detail:** a `static const char *sig_x(Fk *F)` in a `fk_sig_*.c` and a line in its table.

## Proven here (Linux, gcc 13 and clang 18 with `-O2 -ffp-contract=off -fno-fast-math`, no warnings)
- `./run_test.sh fk_sig_X.c FK_SIG_X` for a-h: 372 hand-made details, 0 failing. `test_gen`: 700 generic details, 0 failing.
- `fkmesh_test`: coarse fan-top bases with a crate and a grain mask, all 25 styles at 30 and 60 mm, 2 seeds each:
  100 of 100 closed and oriented; crate top untouched; up to 1.2 s a base; 17k-206k triangles.
- `uniq`: 200 base numbers of one set for each of the 25 styles (5,000 bases): 19 repeated combinations (0.4%), where a
  detail found no room or a rule (one ring, the 55% stop) replaced it.
- 8 floors on 8 threads give exactly the same results as one after another; `bbb_kit.exe --tool statics` scans these files.
- Not yet run inside `bbb_kit.exe` (Windows build).
