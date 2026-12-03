/* settings_table.c: the kit's settings, one row each (settings_table.h says what the columns are). This table is the one
   place a setting is described: docs\GUIDE.md section 6 is written from it (--tool settings), and --tool settings --check
   proves that settings.json, the built-in copy in runner.c (DEFAULT_SETTINGS) and the fallbacks and env names in the C
   sources say the same as this table. The code itself still reads its settings where it always did; nothing here
   changes a default or a base.
   Where today's sources disagree with each other (a key missing from the built-in copy, a code fallback that differs
   from settings.json), the row records each value as it is, and its note says so; the default a user gets is the one
   in settings.json, then the built-in copy, then the code's fallback, in that order.
   Rows with a GUIDE text are written to the GUIDE in this order; the rest are the kit's own knobs and settings the
   C kit no longer reads. */
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings_table.h"
#include "runner.h"

const KitSetting KIT_SETTINGS[] = {
    { "scenes", 'b', "true", "KIT_SCENES", "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Every base is one place with a theme. false = details wherever there is room (the kit before scenes)",
      "the code's fallback was 0 until 2026-12-02 (never reached: both files have the key); now true as they are" },
    { "scenery_scale", 'n', "1", NULL, "1.4", 1, 0, 1, "1", "1", "1.0", NULL,
      "The figure size the objects are made for: 3 (32 mm), 2.6 (28 mm), 1.4 (15 mm) or 1 (classic: every base a whole small scene). `--scale` wins",
      NULL },
    { "figure_scale_from_mm", 'n', "50", NULL, "1.4", 1, 0, 1, NULL, NULL, "50", NULL,
      "Bases under this size (mm) always get the classic look, whatever figure size is chosen",
      NULL },
    { "object_size", 'n', "3", NULL, "2.2", 1, 0, 1, "3", "3", "3.0", NULL,
      "Size of the things on top: 3 = true size beside a 32 mm figure, 1 or under = the classic sizes, 4.5 = chunky. `--obj` and the window's Size of things on top win",
      "--obj wins; it reaches the helpers as KIT_OBJ (the size worked out, not this setting)" },
    { "model_room", 'n', "1", NULL, "2.2", 1, 0, 1, "1", "1", "1.0", NULL,
      "Makes the model's space in the middle of a base of 40 mm and up larger or smaller",
      NULL },
    { "objects_amount", 'n', "1", "KIT_OBJECTS", "1.5", 1, 0, 1, "1", "1", NULL, NULL,
      "The share of the things standing on a base that is kept (0.33 = a third); the ground itself is never cut",
      "read as text (no literal fallback): left out = every object kept" },
    { "big_base_height_factor", 'n', "1.5", NULL, "<=1.4", 1, 0, 1, "1.5", "1.5", "1.5", NULL,
      "Bases of 60 mm and up may carry detail this much taller (3.3 mm x 1.5)",
      NULL },
    { "out_folder", 's', "\"out\"", NULL, "<=1.4", 0, 0, 1, "\"out\"", "\"out\"", "\"out\"", NULL,
      "Where runs are saved",
      NULL },
    { "live", 'b', "false", NULL, "<=1.4", 0, 0, 1, "false", "false", "0", NULL,
      "true = one base built at a time (as if `workers` were 1). `--workers` wins",
      NULL },
    { "workers", 's', "\"auto\"", NULL, "<=1.4", 0, 0, 1, "\"auto\"", "\"auto\"", NULL, "\"auto\"",
      "Bases built at the same time (\"auto\" = half the CPU cores, at most 4, in `bbb_kit.exe`; or a number)",
      "read without a literal fallback: left out = auto" },
    { "below_normal_priority", 'b', "true", NULL, "2.4", 0, 0, 1, "true", "true", "1", NULL,
      "The building runs below normal priority, so a game or other program in front keeps the CPU; idle cores still go to the kit",
      NULL },
    { "cpu_threads", 'b', "true", "KIT_THREADS", "1.5", 0, 0, 1, "true", "true", NULL, NULL,
      "One base's height field and mesh on as many CPU threads as it needs, up to every thread the PC has, in C (a number = that many threads; false = one core, the proven path). The window's CPU threads switch wins",
      "read without a literal fallback: left out = every thread; also a number" },
    { "detail_step_mm", 'n', "0.1", "KIT_DETAIL_STEP", "2.1", 1, 0, 1, NULL, NULL, "0.1", NULL,
      "The highest step on a rounded object (barrel, dome, log), in mm: smaller is smoother. 0 = the old coarse steps (up to 18 per object)",
      NULL },
    { "smaller_files", 'b', "true", NULL, "2.1", 0, 0, 1, NULL, NULL, "1", NULL,
      "Each STL simplified by Manifold (flat parts in fewer triangles, the shape moves no more than `smaller_files_mm`, 0.005). The window's Smaller files switch wins",
      "--smaller on|off wins" },
    { "strict_check", 'b', "true", NULL, "2.1", 0, 0, 1, NULL, NULL, "1", NULL,
      "The print check also runs Manifold's own test of a valid closed solid. The window's Strict check switch wins",
      "--strict on|off wins" },
    { "plate_cover", 'n', "0.97", NULL, "2.2", 1, 0, 1, NULL, NULL, "0.97", NULL,
      "A small object on floor plates must be on them for at least this share of its area (else it is not placed there). 0 = off",
      NULL },
    { "plate_cover_big", 'n', "0.9", NULL, "2.2", 1, 0, 1, NULL, NULL, "0.9", NULL,
      "The same for a centrepiece or second feature: below it, the plates are cut back round it. 0 = off",
      NULL },
    { "max_step_mm", 'n', "0.3", NULL, "2.2", 1, 0, 1, NULL, NULL, "0.3", NULL,
      "The most step allowed under an object on rough ground (was 1.0)",
      NULL },
    { "min_part_mm", 'n', "0.5", NULL, "2.2", 1, 0, 1, NULL, NULL, "0.5", NULL,
      "Object parts thinner than this are trimmed (or the object thickened first). 0 = off",
      NULL },
    { "min_cut_mm", 'n', "0.3", NULL, "2.2", 1, 0, 1, NULL, NULL, "0.3", NULL,
      "Cuts narrower than this are widened. 0 = off",
      NULL },
    { "cart_on_track", 'b', "true", NULL, "2.2", 1, 0, 1, NULL, NULL, "1", NULL,
      "A cart by a track stands on its rails",
      NULL },
    { "mend_thin_faces", 'b', "false", "KIT_MEND", "2.4", 0, 0, 1, NULL, NULL, "0", NULL,
      "When a picked design fails the print check on a mesh fault (not a closed solid, loose pieces), build the same design once more with faces thinner than 0.02 mm given their neighbour's height (no point moves) before making a different variant; the card says MENDED. It mends some failures, not all",
      "--mend wins" },
    { "speed", 's', "\"max\"", "KIT_SPEED", "2.3", 0, 0, 1, NULL, NULL, "\"max\"", "\"max\"",
      "\"max\": as many threads as the PC has, decided as the work goes (up to half the cores of bases at once, as many as free memory holds; each base's rocks on the cores free when it starts; Manifold on every core). \"light\": at most 4 bases at once and 2 rock threads, for playing a game meanwhile. The building work always runs below normal priority, and the bases come out the same either way",
      "anything but \"light\" (or left out) = max" },
    { "layout_threads", 'n', NULL, "BBB_LAYOUT_THREADS", "2.5", 0, 0, 1, NULL, NULL, "ork_req_threads", "(auto)",
      "The threads one base's organic rocks are built on, by hand (1 = one at a time; at most 8). Left out: decided by `speed`. The bases come out the same either way",
      "no fixed default: left out, the helper's own thread count from the runner's request is used" },
    { "print_plate", 'b', "false", NULL, "2.4", 0, 0, 1, NULL, NULL, "0", NULL,
      "Also writes `plate.3mf` (and `plate_2.3mf` ...): all the picked bases on the printer's bed, one object each, 3 mm apart (FDM 256 x 256 mm, resin 200 x 125 mm). The STLs are unchanged",
      NULL },
    { "feet_pad", 'b', "false", "KIT_FEET_PAD", "2.4", 1, 0, 1, NULL, NULL, "0", NULL,
      "A clear spot for the figure's feet where it stands: an oval about 18 x 12 mm for a 32 mm figure (1.5 times for many-legged models, a tank's box for tracked ones) keeps only the ground and its texture; low rails and floors passing under it stay",
      NULL },
    { "small_base_cap", 'b', "false", "KIT_SMALL_CAP", "2.4", 1, 0, 1, NULL, NULL, "0", NULL,
      "On a base under 33 mm at most 4 details (under 27 mm) or 5; the ones laid last go first. The ground, cracks and texture stay",
      NULL },
    { "edge_wear", 'b', "true", NULL, "2.3", 1, 0, 1, NULL, NULL, "1", NULL,
      "Stone slabs, flagstones, headstones, tombs and steps get a few angular chips out of their edges (about 0.9 mm for FDM, 0.6 mm for resin)",
      "no env override" },
    { "prop_sink_mm", 'n', "0.4", NULL, "2.3", 1, 0, 1, NULL, NULL, "0.4", NULL,
      "Things standing on the ground sit in it: their top is this much lower (at most 15 % of their height). 0 = off",
      "no env override" },
    { "story_direction", 'b', "true", NULL, "2.3", 1, 0, 1, NULL, NULL, "1", NULL,
      "On a base with a subject (a wreck, a ruin, a crater), the debris lies along lines out from it, as if thrown or fallen from it",
      "no env override" },
    { "style_strength", 'n', "1", "KIT_STRENGTH", "2.3", 1, 0, 1, NULL, NULL, "1.0", NULL,
      "How bold the style is, 0.25 to 2.5: deeper cracks, bolder rocks, coarser ground grain (catch washes and drybrushing). `--strength` and the window's Style strength row win",
      "--strength wins, then KIT_STRENGTH set by hand (passed on to the helpers since 2026-12-02; before, the runner replaced it)" },
    { "printer", 's', "\"fdm\"", "KIT_PRINTER", "2.3", 1, 0, 1, NULL, NULL, "\"fdm\"", NULL,
      "The printer the bases are for: `fdm` (filament) or `resin`. FDM: a coarser ground grain (`ground_grain_fdm_mm`, 0.25) deep enough to print in layers, no detail under 3 mm. Resin: the finer grain (`ground_grain_mm`, 0.12), details down to 2 mm. `--printer` and the window's Printer row win",
      "--printer wins, then KIT_PRINTER set by hand (kept since 2026-12-02; before, the runner replaced it)" },
    { "ground_texture", 's', "\"\"", NULL, "2.3", 1, 0, 1, NULL, NULL, "\"\"", "(by style)",
      "The open ground's texture: `soil`, `mud`, `sand` (a few pebbles), `gravel` (stones packed together) or `ash`. Each style has its own (mine, dungeon, fortress: gravel; badlands, coast, frontier: sand; swamp: mud; cynder, ashveil: ash; the rest soil). Patches of mud, sand or grit get theirs, planks and crates a wood grain along them, slabs and headstones small pits",
      "empty = the style's own texture" },
    { "floor_detail", 'b', "false", "KIT_FLOOR_DETAIL", "2.6", 1, 1, 1, "false", "false", "0", NULL,
      "New in 2.6, off unless you turn it on. Floor detail in the open ground, from the floor kit (`cport\\floorkit`, rules in its `RULES.md`): one main feature off-centre (a path, plaza, pool, trench or big inlay) and supporting details round it, from each style's 42-46 (32 laying patterns, cracks, channels, grates, hatches, inlays, pools, ruts, roots lying flat ...), lined up on one axis, with bare ground left. Paving breaks up into the ground at its edges, and a print check keeps everything printable on FDM. Within one set every base number gets a different combination. Only what is cut into, laid in or worn into the ground: nothing stands up. It keeps off water, the tops of objects and their walls, and is made before the grain, times the style strength",
      "off by default; on the --all-new-off list so it is off there too; KIT_FLOOR_DETAIL added with this table" },
    { "floor_detail_mix", 'n', "0", NULL, "2.6", 1, 0, 1, "0", "0", "0", NULL,
      "With `floor_detail` on: how much of the open floor also gets the floor kit's own ground (worn rock, packed earth, flagstones, cobbles, deck plates ... by style), in soft patches. 0 = only the floor details, the kit's grain on the rest (cheapest: about a third more triangles); 0.25 to 0.5 = a good mix; 1 = all of it (about 2.5 times the triangles, the grain mostly gone)",
      NULL },
    { "floor_detail_count", 'n', "0", NULL, "2.6", 1, 0, 1, "0", "0", "0", NULL,
      "Floor details per base: 0 = by size (25 mm: a main feature + 1; 30-70 mm: + 1-2; 70-110 mm: + 2-3; bigger: + 3-4)",
      NULL },
    { "floor_detail_margin_mm", 'n', "0.6", NULL, "2.6", 1, 0, 1, "0.6", "0.6", "0.6", NULL,
      "How far floor detail keeps from walls, object feet, water and the rim",
      NULL },
    { "natural_shapes", 'b', "true", "KIT_NATURAL", "2.6", 1, 1, 1, "true", "true", "1", NULL,
      "Rough, uneven outlines where the kit drew regular stars (splashes, cracks, burst marks): nothing looks cut out with a star punch. False: the old regular stars",
      "the env name is KIT_NATURAL, not KIT_NATURAL_SHAPES" },
    { "blight_look", 'b', "true", "KIT_BLIGHT_LOOK", "2.6", 1, 1, 1, "true", "true", "1", NULL,
      "Blight as every other world gone rotten: wet, rusty colours; the floor kit's decayed real floors (rotten duckboards, sunken rails and cobbles, rusted grates and lids, burst pipes, flooded ruts) and its wet sludge in half the open ground, even with `floor_detail` off; no rune circles, rune stones, eyes or ritual pieces (a rune ring becomes a fetid pool, the \"rune circle\" theme a sunken wreck). False: blight as before",
      NULL },
    { "ground_grain", 'b', "true", NULL, "2.3", 1, 0, 1, NULL, NULL, "1", NULL,
      "Grain on the open ground and ground-like patches (mud, earth, sand ...), times the style strength. Water stays smooth, and objects keep their own tops (`grain_by_ground`: false grains every flat top)",
      NULL },
    { "organic_rocks", 'b', "true", "KIT_ROCKS", "2.1", 1, 0, 1, NULL, "true", "1", NULL,
      "Rocks shaped as real stone: rounded, chipped, layered or split, with chips and pits; about half lean",
      "--rocks on|off wins, then KIT_ROCKS set by hand (the runner's own read takes it too since 2026-12-02)" },
    { "outcrops", 'b', "true", NULL, "2.2", 1, 0, 1, NULL, NULL, "1", NULL,
      "From 50 mm up, 1 to 3 outcrops of stone or crystal stand at the rim, outside the model's space. false = none",
      NULL },
    { "smooth_details", 'b', "false", "KIT_SMOOTH", "2.1", 1, 0, 1, NULL, "false", "0", NULL,
      "Rounded objects made as smooth shells (`cport\\smooth3d.c`) and joined into the base. `--smooth` wins",
      "--smooth on|off wins, then KIT_SMOOTH set by hand (the runner's own read takes it too since 2026-12-02)" },
    { "track_by_size", 'b', "true", "KIT_TRACK_BY_SIZE", "2.6", 1, 1, 1, "true", "true", "1", NULL,
      "Bigger bases get the bigger real track a place that size would have, still at true size: the 18 in tub track under 80 mm, a 2 ft line from 80 mm (mine), a 3 ft main line on heavier rail from 130 mm (every style). False: the same track on every size, as before",
      NULL },
    { "metal_whole", 'b', "true", "KIT_METAL_WHOLE", "2.6", 1, 1, 1, "true", "true", "1", NULL,
      "A narrow piece of metal on the top (a rail, a pipe, a girder walk) is never cut in half by something else: a big piece in its way is cut back round it (by the whole track width where it stands high over a rail, like a doorway), a small loose one is taken away. False: the metal is cut round the other pieces, as before",
      NULL },
    { "veins_whole", 'b', "true", "KIT_VEINS_WHOLE", "2.7.1", 1, 1, 1, "true", "true", "1", NULL,
      "A vein, tendril or root path on a deck (infestation's hex plates) is laid in one piece, not cut at every plate edge into steps and notches. It still keeps clear of the pool and the subject",
      NULL },
    { "veins_round", 'b', "true", "KIT_VEINS_ROUND", "2.7.1", 1, 1, 1, "true", "true", "1", NULL,
      "A vein path is three tiers, each narrower than the one under it, so it is round on top instead of one flat slab",
      NULL },
    { "paths_whole", 'b', "true", "KIT_PATHS_WHOLE", "2.7.1", 1, 1, 1, "true", "true", "1", NULL,
      "Boards, stepping stones, a paved way and cables on a deck or tiled floor are laid in one piece, up to the highest plate under them, not cut at every plate edge into steps and notches",
      NULL },
    { "subject_clear", 'b', "true", "KIT_SUBJECT_CLEAR", "2.7.1", 1, 1, 1, "true", "true", "1", NULL,
      "The theme's subject (a log, a skeleton, a dais) is placed clear of the miniature's spot, instead of landing in it and being taken away. If no subject fits clear, it is placed as before",
      NULL },
    { "subject_ring", 'b', "false", "KIT_SUBJECT_RING", "next", 1, 1, 1, "false", "false", "0", NULL,
      "The theme's subject is also tried in the free ring between the miniature's spot and the rim (smaller if it must be). If it fits nowhere, the style's other themes are tried, smallest subject first; if none fits, a low subject may still stand in the spot as before, only when it lasts there; otherwise the base has props only, never a subject placed and then taken away",
      "off by default; on the --all-new-off list so it is off there too" },
    { "drawing_2d", 'b', "true", NULL, "<=1.4", 0, 0, 1, "true", "true", "1", NULL,
      "The drawing of each base from above (`_2d.png` beside its STL), to check the 3D against",
      NULL },
    { "side_picture", 'b', "true", NULL, "2.3", 0, 0, 1, NULL, NULL, "1", NULL,
      "A level side view of each picked base (`_side.png` beside its STL): the real edge and how tall things stand",
      NULL },
    { "file_name", 's', "\"{style}_{size}mm_{theme}_{seed}_{n}\"", NULL, "2.3", 0, 0, 1, NULL, NULL, "\"{style}_{size}mm_{theme}_{seed}_{n}\"", NULL,
      "The picked files' names. Also `{date}`. Only letters, digits, - and _ are kept. `--name` wins",
      "--name wins" },
    { "allow_supports", 'b', "false", "KIT_SUPPORTS", "<=1.4", 1, 0, 1, NULL, "false", "0", NULL,
      "Things may hang over (rounder barrels, arching ribs); the print then needs supports. false = every base prints without supports. `--supports` and the window's Allow overhangs switch win",
      "--supports on|off wins, then KIT_SUPPORTS set by hand (the runner's own read takes it too since 2026-12-02)" },
    { "supports_join", 'b', "true", NULL, "2.1", 0, 0, 1, NULL, NULL, "1", NULL,
      "With supports on, the objects are joined into the base as one solid (Manifold), pieces in the air left out. false = each object its own shell. The window's Join switch wins",
      "--join on|off wins" },
    { "video_card", 'b', "true", "KIT_GPU", "1.5", 0, 0, 1, "true", "true", "1", NULL,
      "3D pictures drawn by the video card (Direct3D 11; Windows' software renderer if there is no card). false = drawn without the video card. The window's Video card switch wins",
      NULL },
    { "max_attempts", 'n', "4", NULL, "<=1.4", 0, 0, 1, "4", "4", "4", NULL,
      "Tries per base before it is flagged",
      NULL },
    { "max_detail_height_mm", 'n', "0", NULL, "<=1.4", 1, 0, 1, "0", "0", "0", NULL,
      "Tallest detail above the 4 mm base. 0 = no limit",
      "the code's fallback was 3.3 until 2026-12-02 (never reached: both files have the key); now 0 as they are" },
    { "max_slenderness", 'n', "3.0", NULL, "<=1.4", 1, 0, 1, "3.0", "3.0", "3.0", NULL,
      "A part may be this many times taller than it is thick. 0 = no such limit",
      NULL },
    { "miniature", 's', "\"biped\"", NULL, "<=1.4", 1, 0, 1, "\"biped\"", "\"biped\"", NULL, NULL,
      "The kind of miniature the bases are for; see [The miniature](HOW-IT-WORKS.md#the-miniature)",
      "read as text (no literal fallback); --mini wins (passed to the helpers as KIT_MINI)" },
    { "min_difference_pct", 'n', "15", NULL, "<=1.4", 0, 0, 1, "15", "15", "15", NULL,
      "A new base must differ at least this much from each of the last `compare_last`. 0 turns the check off",
      NULL },
    { "compare_last", 'n', "10", NULL, "<=1.4", 0, 0, 1, "10", "10", "10", NULL,
      "How many earlier bases of the theme each new one is compared with",
      NULL },
    { "extra_details", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Add random extras from the detail library (about 30 per theme)",
      NULL },
    { "style_details", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "The style's own extra details are added",
      NULL },
    { "style_details_amount", 'n', "0.5", NULL, "<=1.4", 1, 0, 1, "0.5", "0.5", "0.5", NULL,
      "How many of the style's own details a base gets (more with a higher number)",
      NULL },
    { "no_bare_ground", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Bare open ground is filled with small rocks and rubble, so no top is left bare",
      NULL },
    { "random_mix", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Random layout and feature mix per base. false = fixed mix per number",
      NULL },
    { "always_new", 'b', "true", NULL, "<=1.4", 0, 0, 1, "true", "true", "1", NULL,
      "Fresh seed and folder every run. false = the same designs every time",
      NULL },
    { "chamfer_rocks", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Chamfered tops on rocks, slabs and mounds",
      NULL },
    { "chamfer_grates", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Small chamfer on grate slots",
      NULL },
    { "base_first", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "The base is built first and the details on it. false = the older order: the top trimmed at the rim last (see `true_circle_rim`)",
      NULL },
    { "true_circle_rim", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "With `base_first` false: the top is trimmed at the rim by a true circle",
      "has an effect only with base_first false" },
    { "group_pieces", 'b', "true", NULL, "<=1.4", 1, 0, 1, "true", "true", "1", NULL,
      "Pieces of the same kind are built together as one group. false = each piece on its own",
      NULL },
    { "sketch_tolerance_mm", 'n', "0.03", NULL, "<=1.4", 1, 0, 1, "0.03", "0.03", "0.03", NULL,
      "How far an outline may move when it is simplified for the build, in mm",
      NULL },
    { "touching_tolerance_mm", 'n', "0.005", NULL, "<=1.4", 1, 0, 1, "0.005", "0.005", "0.005", NULL,
      "The same for an outline that touches another piece, in mm",
      NULL },
    { "step_limit_secs", 'n', "15", NULL, "<=1.4", 0, 0, 1, "15", "15", "\"15\"", NULL,
      "Only shown in the run's log; the C kit applies no limit per step",
      "only shown in the run's log line; no limit per step is applied (the log's fallback text was 12 until 2026-12-02)" },
    { "base_limit_secs", 'n', "180", NULL, "<=1.4", 0, 0, 1, "180", "180", "180", NULL,
      "A build that runs longer is stopped and retried",
      "the code's fallback was 120 until 2026-12-02 (never reached: both files have the key)" },
    { "mesh_keep_running", 'b', "true", NULL, "<=1.4", 0, 0, 0, NULL, "true", NULL, NULL,
      "Not read: no effect since the kit is in C (2.0). It was: the builder stays running between bases; false = one process per base",
      "in the built-in copy and the GUIDE, but the C kit never reads it" },
    { "batch_limit_mins", 'n', "300", NULL, "<=1.4", 0, 0, 1, "300", "300", "300", NULL,
      "A whole run stops after this long",
      "the code's fallbacks were 45 until 2026-12-02 (never reached: both files have the key)" },
    { "stop_if_fail_fraction", 'n', "0.25", NULL, "<=1.4", 0, 0, 1, "0.25", "0.25", "0.25", NULL,
      "A run stops early if this share of bases is flagged",
      NULL },
    { "max_dropped_pieces", 'n', "4", NULL, "<=1.4", 0, 0, 1, "4", "4", "4", NULL,
      "More dropped pieces than this fails the attempt",
      NULL },
    { "c_rocks", 'b', "true", "KIT_CROCKS", "1.6", 0, 0, 1, NULL, NULL, "1", NULL,
      NULL,
      "not in the GUIDE; KIT_CROCKS=0 turns it off, KIT_CROCKS=1 does not force it on; the same rocks either way" },
    { "clear_middle", 'n', "0.45", NULL, "1.4", 1, 0, 1, NULL, NULL, "0.45", NULL,
      NULL,
      "not in the GUIDE" },
    { "grain_by_ground", 'b', "true", NULL, "2.3", 1, 0, 1, NULL, NULL, "1", NULL,
      NULL,
      "not in the GUIDE (named in the ground_grain row)" },
    { "ground_grain_mm", 'n', "0.12", NULL, "2.3", 1, 0, 1, NULL, NULL, "0.12", NULL,
      NULL,
      "not in the GUIDE (named in the printer row)" },
    { "ground_grain_fdm_mm", 'n', "0.25", NULL, "2.3", 1, 0, 1, NULL, NULL, "0.25", NULL,
      NULL,
      "not in the GUIDE (named in the printer row)" },
    { "smaller_files_mm", 'n', "0.005", NULL, "2.1", 0, 0, 1, NULL, NULL, "0.005", NULL,
      NULL,
      "not in the GUIDE (named in the smaller_files row)" },
    { "smooth_grid_mm", 'n', "0.08", NULL, "2.1", 1, 0, 1, NULL, NULL, "0.08", NULL,
      NULL,
      "not in the GUIDE" },
    { "landmarks", 'b', "true", NULL, "<=1.4", 1, 0, 1, NULL, NULL, "1", NULL,
      NULL,
      "not in the GUIDE" },
    { "set_pieces", 'b', "true", NULL, "<=1.4", 1, 0, 1, NULL, NULL, "1", NULL,
      NULL,
      "not in the GUIDE" },
    { "new_details", 'b', "true", NULL, "<=1.4", 1, 0, 1, NULL, NULL, "1", NULL,
      NULL,
      "not in the GUIDE" },
    { "outcrop_cracks", 'b', "false", NULL, "<=1.4", 1, 0, 1, NULL, NULL, "0", NULL,
      NULL,
      "not in the GUIDE" },
    { "split_cuts", 'b', "true", NULL, "<=1.4", 1, 0, 1, NULL, NULL, "1", NULL,
      NULL,
      "not in the GUIDE" },
    { "rim_gap", 'n', "0.02", NULL, "<=1.4", 1, 0, 1, NULL, NULL, "0.02", NULL,
      NULL,
      "not in the GUIDE" },
    { "designer", 'o', NULL, NULL, "<=1.4", 0, 0, 0, "{...}", NULL, NULL, "(object)",
      "Not read: the old Python kit's planner settings (an object). Kept in settings.json so files that have it still load",
      "the nested designer object (a language-model planner) of the Python kit: one row, checked only for its presence; the C kit never reads it" },
    { "solidcraft_cli", 's', "\"solidcraft-cli\"", NULL, "<=1.4", 0, 0, 0, NULL, "\"solidcraft-cli\"", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "slow_step_secs", 'n', "60", NULL, "<=1.4", 0, 0, 0, NULL, "60", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "step_limit_per_command_secs", 'n', "1.5", NULL, "<=1.4", 0, 0, 0, NULL, "1.5", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "trim_limit_secs", 'n', "10", NULL, "<=1.4", 0, 0, 0, NULL, "10", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "chamfer_budget_secs", 'n', "45", NULL, "<=1.4", 0, 0, 0, NULL, "45", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "merge_joins", 'b', "true", NULL, "<=1.4", 0, 0, 0, NULL, "true", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "merge_chunk", 'n', "12", NULL, "<=1.4", 0, 0, 0, NULL, "12", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "join_on_parent", 'b', "true", NULL, "<=1.4", 0, 0, 0, NULL, "true", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "engine", 's', "\"mesh\"", NULL, "<=1.4", 0, 0, 0, NULL, "\"mesh\"", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
    { "models_download", 'b', "true", NULL, "<=1.4", 0, 0, 0, NULL, "true", NULL, NULL,
      "Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load",
      "built-in copy only; the C kit never reads it" },
};
const int KIT_NSETTINGS = (int)(sizeof KIT_SETTINGS / sizeof KIT_SETTINGS[0]);

/* ---------------------------------------------------------------- --all-new-off */
int settings_all_new_off(void) {
    int i, n = 0;
    for (i = 0; i < KIT_NSETTINGS; i++) if (KIT_SETTINGS[i].new_feature && KIT_SETTINGS[i].env) { _putenv_s(KIT_SETTINGS[i].env, "0"); n++; }
    return n;
}
const char *settings_all_new_off_text(char *buf, int cap) {
    int i, k = 0;
    if (cap > 0) buf[0] = 0;
    for (i = 0; i < KIT_NSETTINGS && k < cap; i++) if (KIT_SETTINGS[i].new_feature && KIT_SETTINGS[i].env) {
        int w = snprintf(buf + k, (size_t)(cap - k), "%s%s=0", k ? " " : "", KIT_SETTINGS[i].env);
        if (w < 0) break;
        k += w;
    }
    return buf;
}

/* ---------------------------------------------------------------- small helpers */
static void st_say(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); fflush(stdout); }
static char *st_read(const char *path) {
    WCHAR w[MAX_PATH * 2]; FILE *f; long n; char *b; size_t got;
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH * 2)) return NULL;
    f = _wfopen(w, L"rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0 || !(b = malloc((size_t)n + 1))) { fclose(f); return NULL; }
    got = fread(b, 1, (size_t)n, f); fclose(f); b[got] = 0;
    return b;
}
static int st_write(const char *path, const char *d, size_t n) {
    WCHAR w[MAX_PATH * 2]; FILE *f; int ok;
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH * 2)) return 0;
    f = _wfopen(w, L"wb"); if (!f) return 0;
    ok = fwrite(d, 1, n, f) == n; if (fclose(f) != 0) ok = 0;
    return ok;
}
typedef struct { char *s; size_t n, cap; } StBuf;
static void sb_put(StBuf *b, const char *d, size_t n) {
    if (b->n + n + 1 > b->cap) { size_t c = b->cap ? b->cap : 4096; while (c < b->n + n + 1) c *= 2; b->s = realloc(b->s, c); b->cap = c; }
    memcpy(b->s + b->n, d, n); b->n += n; b->s[b->n] = 0;
}
static void sb_str(StBuf *b, const char *s) { sb_put(b, s, strlen(s)); }
static int st_row(const char *name) { int i; for (i = 0; i < KIT_NSETTINGS; i++) if (!strcmp(KIT_SETTINGS[i].name, name)) return i; return -1; }
/* a value as text without its quotes ("auto" -> auto), trimmed */
static void st_unq(const char *s, char *o, size_t cap) {
    size_t n;
    while (*s == ' ' || *s == '\t') s++;
    n = strlen(s); while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) n--;
    if (n >= 2 && s[0] == '"' && s[n - 1] == '"') { s++; n -= 2; }
    if (n >= cap) n = cap - 1;
    memcpy(o, s, n); o[n] = 0;
}
static int st_num(const char *s, double *v) { char *e; if (!*s) return 0; *v = strtod(s, &e); return *e == 0; }
static int st_literal(const char *s) { double v; char u[512]; if (!s) return 0; if (*s == '"') return 1; st_unq(s, u, sizeof u); return st_num(u, &v) || !strcmp(u, "true") || !strcmp(u, "false"); }
/* the same value? true = 1, false = 0 for a 'b' row; numbers by value for an 'n' row; else the text */
static int st_same(char type, const char *a, const char *b) {
    char x[512], y[512]; double p, q;
    if (!a || !b) return a == b;
    if (type == 'o') return 1;
    st_unq(a, x, sizeof x); st_unq(b, y, sizeof y);
    if (type == 'b') {
        int u1 = !strcmp(x, "true") || !strcmp(x, "1"), u0 = !strcmp(x, "false") || !strcmp(x, "0");
        int v1 = !strcmp(y, "true") || !strcmp(y, "1"), v0 = !strcmp(y, "false") || !strcmp(y, "0");
        if ((u1 || u0) && (v1 || v0)) return u1 == v1;
    }
    if (type == 'n' && st_num(x, &p) && st_num(y, &q)) return p == q;
    return !strcmp(x, y);
}

/* ---------------------------------------------------------------- settings.json and the built-in copy: the top-level keys */
typedef struct { char key[96]; char val[512]; } StKv;
static int st_json_top(const char *t, StKv *kv, int cap) {
    const char *p = t; int n = 0;
    if ((unsigned char)p[0] == 0xef && (unsigned char)p[1] == 0xbb && (unsigned char)p[2] == 0xbf) p += 3;
    while (*p && *p != '{') p++;
    if (!*p) return -1;
    p++;
    for (;;) {
        const char *k0, *v0; size_t kn, vn; int depth = 0;
        while (*p && strchr(" \t\r\n,", *p)) p++;
        if (!*p || *p == '}') break;
        if (*p != '"') return -1;
        k0 = ++p; while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
        if (!*p) return -1;
        kn = (size_t)(p - k0); p++;
        while (*p && strchr(" \t\r\n", *p)) p++;
        if (*p != ':') return -1;
        p++; while (*p && strchr(" \t\r\n", *p)) p++;
        v0 = p;
        while (*p) {
            if (*p == '"') { p++; while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; } if (*p) p++; continue; }
            if (*p == '{' || *p == '[') depth++;
            else if (*p == '}' || *p == ']') { if (!depth) break; depth--; }
            else if (*p == ',' && !depth) break;
            p++;
        }
        vn = (size_t)(p - v0); while (vn && strchr(" \t\r\n", v0[vn - 1])) vn--;
        if (n < cap) { snprintf(kv[n].key, sizeof kv[n].key, "%.*s", (int)kn, k0); snprintf(kv[n].val, sizeof kv[n].val, "%.*s", (int)vn, v0); n++; }
    }
    return n;
}
static const StKv *st_kv(const StKv *kv, int n, const char *key) { int i; for (i = n - 1; i >= 0; i--) if (!strcmp(kv[i].key, key)) return &kv[i]; return NULL; }          /* the last of a repeated key, as the runner reads it */

/* ---------------------------------------------------------------- the GUIDE's table */
#define ST_START "<!-- settings table: written by bbb_kit.exe --tool settings from cport\\settings_table.c; change it there -->"
#define ST_END "<!-- end of the settings table -->"
static void st_guide_block(StBuf *b, const char *eol, int *rows) {
    int i; *rows = 0;
    sb_str(b, ST_START); sb_str(b, eol);
    sb_str(b, "| Setting | Default | What it does |"); sb_str(b, eol);
    sb_str(b, "|---|---|---|"); sb_str(b, eol);
    for (i = 0; i < KIT_NSETTINGS; i++) {
        const KitSetting *s = &KIT_SETTINGS[i]; char u[512];
        if (!s->guide) continue;
        sb_str(b, "| `"); sb_str(b, s->name); sb_str(b, "` | ");
        if (s->shown) sb_str(b, s->shown);
        else if (s->def && s->type == 's') { st_unq(s->def, u, sizeof u); sb_str(b, "`"); sb_str(b, u); sb_str(b, "`"); }
        else if (s->def) sb_str(b, s->def);
        sb_str(b, " | "); sb_str(b, s->guide); sb_str(b, " |"); sb_str(b, eol);
        (*rows)++;
    }
    sb_str(b, ST_END);
}
/* the GUIDE with its settings table written from this table; NULL when the place for it is not found */
static char *st_guide_new(const char *g, int *rows) {
    const char *eol = strstr(g, "\r\n") ? "\r\n" : "\n", *a, *z; StBuf b = { 0 }, blk = { 0 };
    const char *ms = strstr(g, "<!-- settings table:"), *me = ms ? strstr(ms, ST_END) : NULL;
    if (ms && me) {          /* between the markers */
        a = ms; while (a > g && a[-1] != '\n') a--;
        z = me + strlen(ST_END);
    } else {          /* the first time: the table under "## 6. Settings" */
        const char *h = strstr(g, "\n## 6. Settings"), *t = h ? strstr(h, "\n| Setting |") : NULL;
        if (!t) return NULL;
        a = t + 1; z = a;
        while (*z == '|') { const char *e = strchr(z, '\n'); if (!e) { z += strlen(z); break; } z = e + 1; }
        while (z > a && (z[-1] == '\n' || z[-1] == '\r')) z--;          /* the last row's line end stays */
    }
    st_guide_block(&blk, eol, rows);
    sb_put(&b, g, (size_t)(a - g)); sb_put(&b, blk.s, blk.n); sb_str(&b, z);
    free(blk.s);
    return b.s;
}

/* ---------------------------------------------------------------- the C sources: where a setting is read */
typedef struct {
    int sites, args, env_near, lit_args;
    char arg[160]; int arg_bad;
    char nolit[64];          /* a site without the row's env near it (file:line), for the notes */
} StRead;
static void st_scan_file(const char *path, const char *shortname, StRead *R, int *bad) {
    char *t = st_read(path), **L = NULL; int nl = 0, cap = 0, i;
    if (!t) return;
    {   char *p = t;
        while (*p) { char *e = strchr(p, '\n'); if (nl == cap) { cap = cap ? 2 * cap : 1024; L = realloc(L, sizeof(char *) * (size_t)cap); } L[nl++] = p; if (!e) break; *e = 0; if (e > p && e[-1] == '\r') e[-1] = 0; p = e + 1; }
    }
    for (i = 0; i < nl; i++) {
        const char *m = L[i];
        while ((m = strstr(m, "cfg_")) != NULL) {
            static const char *const KINDS[] = { "bool(\"", "num_i(\"", "num(\"", "str(\"", "get(\"", "has(\"", "text(\"" };
            const char *m0 = m, *k = m + 4, *q; char key[96], arg[160] = ""; int kind = -1, j, r, has_arg = 0; size_t kn;
            for (j = 0; j < 7; j++) if (!strncmp(k, KINDS[j], strlen(KINDS[j]))) { kind = j; k += strlen(KINDS[j]); break; }
            m += 4;
            if (kind < 0) continue;
            q = strchr(k, '"'); if (!q) continue;
            kn = (size_t)(q - k); if (kn >= sizeof key) continue;
            memcpy(key, k, kn); key[kn] = 0; q++;
            if (kind == 4 && m0 - L[i] >= 6 && !strncmp(m0 - 6, "jtext(", 6) && q[0] == ')' && q[1] == ',') q++;          /* jtext(cfg_get("k"), "x"): x is its fallback text */
            if (*q == ',') {          /* the fallback: up to its ')' */
                const char *s = q + 1; int depth = 0, inq = 0; size_t an = 0;
                while (*s == ' ') s++;
                while (*s && an + 1 < sizeof arg) { if (*s == '"') inq = !inq; else if (!inq && *s == '(') depth++; else if (!inq && *s == ')') { if (!depth) break; depth--; } arg[an++] = *s++; }
                while (an && arg[an - 1] == ' ') an--;
                arg[an] = 0; has_arg = an > 0;
            }
            r = st_row(key);
            if (r < 0) { st_say("  FAIL  %s: read in %s:%d, but not in the table\n", key, shortname, i + 1); (*bad)++; continue; }
            R[r].sites++;
            if (has_arg) {
                const KitSetting *s = &KIT_SETTINGS[r];
                R[r].args++;
                if (st_literal(arg)) R[r].lit_args++;
                if (!R[r].arg[0]) snprintf(R[r].arg, sizeof R[r].arg, "%s", arg);
                if (!s->code || !st_same(s->type, s->code, arg)) { st_say("  FAIL  %s: %s:%d falls back to %s, the table says %s\n", key, shortname, i + 1, arg, s->code ? s->code : "(none)"); (*bad)++; R[r].arg_bad = 1; }
            }
            {   /* env: a KIT_ name on the same line must be the row's; the row's env must be on the line or up to 3 lines above */
                const KitSetting *s = &KIT_SETTINGS[r]; const char *e = L[i]; int nb2 = 0, b2;
                while ((e = strstr(e, "\"KIT_")) != NULL) {
                    char nm[64]; size_t n2 = 0; e++;
                    while (e[n2] && e[n2] != '"' && n2 + 1 < sizeof nm) { nm[n2] = e[n2]; n2++; }
                    nm[n2] = 0; e += n2;
                    if (!s->env || strcmp(nm, s->env)) { st_say("  FAIL  %s: %s:%d reads it beside %s, the table says %s\n", key, shortname, i + 1, nm, s->env ? s->env : "no env"); (*bad)++; }
                }
                if (s->env) {
                    char pat[80]; snprintf(pat, sizeof pat, "\"%s\"", s->env);
                    for (b2 = i; b2 >= 0 && b2 >= i - 3 && !nb2; b2--) if (strstr(L[b2], pat)) nb2 = 1;
                    if (nb2) R[r].env_near++;
                    else if (!R[r].nolit[0]) snprintf(R[r].nolit, sizeof R[r].nolit, "%s:%d", shortname, i + 1);
                }
            }
        }
    }
    free(L); free(t);
}
static int st_scan_dir(const char *kit, const char *sub, StRead *R, int *bad) {
    char pat[MAX_PATH * 3], p[MAX_PATH * 3], sn[MAX_PATH]; WIN32_FIND_DATAA fd; HANDLE h; int n = 0;
    snprintf(pat, sizeof pat, "%s\\%s\\*.c", kit, sub);
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!_stricmp(fd.cFileName, "settings_table.c")) continue;          /* this table itself */
        snprintf(p, sizeof p, "%s\\%s\\%s", kit, sub, fd.cFileName); snprintf(sn, sizeof sn, "%s\\%s", sub, fd.cFileName);
        st_scan_file(p, sn, R, bad); n++;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}

/* ---------------------------------------------------------------- --tool settings --check */
static int st_check(const char *kit) {
    int bad = 0, notes = 0, i, nj, nb, nfiles; char p[MAX_PATH * 3]; char *t; StKv *J = calloc(512, sizeof(StKv)), *B = calloc(512, sizeof(StKv));
    StRead *R = calloc((size_t)KIT_NSETTINGS, sizeof(StRead));
    /* the table itself */
    for (i = 0; i < KIT_NSETTINGS; i++) {
        const KitSetting *s = &KIT_SETTINGS[i];
        if (st_row(s->name) != i) { st_say("  FAIL  %s: two rows\n", s->name); bad++; }
        if (s->new_feature && (!s->env || !s->look_changer)) { st_say("  FAIL  %s: new_feature needs an env and look_changer 1\n", s->name); bad++; }
    }
    /* settings.json */
    snprintf(p, sizeof p, "%s\\settings.json", kit); t = st_read(p);
    nj = t ? st_json_top(t, J, 512) : -1; free(t);
    if (nj < 0) { st_say("  FAIL  settings.json: not found or not readable (%s)\n", p); bad++; nj = 0; }
    for (i = 0; i < nj; i++) if (st_row(J[i].key) < 0) { st_say("  FAIL  %s: in settings.json, not in the table\n", J[i].key); bad++; }
    /* the built-in copy */
    nb = st_json_top(runner_default_settings(), B, 512);
    if (nb < 0) { st_say("  FAIL  DEFAULT_SETTINGS: not readable\n"); bad++; nb = 0; }
    for (i = 0; i < nb; i++) if (st_row(B[i].key) < 0) { st_say("  FAIL  %s: in DEFAULT_SETTINGS, not in the table\n", B[i].key); bad++; }
    /* the C sources */
    nfiles = st_scan_dir(kit, "cport", R, &bad) + st_scan_dir(kit, "cport\\floorkit", R, &bad) + st_scan_dir(kit, "gui", R, &bad);
    if (!nfiles) { st_say("  FAIL  no C sources under %s\\cport\n", kit); bad++; }
    for (i = 0; i < KIT_NSETTINGS; i++) {
        const KitSetting *s = &KIT_SETTINGS[i]; const StKv *j = st_kv(J, nj, s->name), *b = st_kv(B, nb, s->name); const char *layered;
        if (!s->json != !j) { st_say("  FAIL  %s: the table says it is %sin settings.json, it is %s\n", s->name, s->json ? "" : "not ", j ? "there" : "not"); bad++; }
        else if (j && !st_same(s->type, s->json, j->val)) { st_say("  FAIL  %s: settings.json has %s, the table says %s\n", s->name, j->val, s->json); bad++; }
        if (!s->builtin != !b) { st_say("  FAIL  %s: the table says it is %sin DEFAULT_SETTINGS, it is %s\n", s->name, s->builtin ? "" : "not ", b ? "there" : "not"); bad++; }
        else if (b && !st_same(s->type, s->builtin, b->val)) { st_say("  FAIL  %s: DEFAULT_SETTINGS has %s, the table says %s\n", s->name, b->val, s->builtin); bad++; }
        if (s->read != (R[i].sites > 0)) { st_say("  FAIL  %s: the table says the code %s it, %d places read it\n", s->name, s->read ? "reads" : "never reads", R[i].sites); bad++; }
        if (s->code && !R[i].args && nfiles) { st_say("  FAIL  %s: the table gives the code's fallback %s, but no place reads it with one\n", s->name, s->code); bad++; }
        if (s->env && s->read && !R[i].env_near) { st_say("  FAIL  %s: %s is not read next to it anywhere\n", s->name, s->env); bad++; }
        /* the default: settings.json, else the built-in copy, else the code's literal fallback */
        layered = s->json ? s->json : s->builtin ? s->builtin : st_literal(s->code) ? s->code : NULL;
        if (s->type != 'o') {
            if (layered && !st_same(s->type, s->def, layered)) { st_say("  FAIL  %s: default %s, but the sources give %s\n", s->name, s->def ? s->def : "(none)", layered); bad++; }
            if (!layered && s->def) { st_say("  note  %s: default %s not written in any source (the code's own logic)\n", s->name, s->def); notes++; }
        }
        /* the disagreements today's sources have: kept as they are, listed */
        if (s->json && s->builtin && !st_same(s->type, s->json, s->builtin)) { st_say("  note  %s: settings.json %s, DEFAULT_SETTINGS %s\n", s->name, s->json, s->builtin); notes++; }
        if (s->json && !s->builtin && s->read) { st_say("  note  %s: in settings.json (%s), not in DEFAULT_SETTINGS; without settings.json the code's fallback %s is used\n", s->name, s->json, s->code ? s->code : "(none)"); notes++; }
        if ((s->json || s->builtin) && st_literal(s->code) && !st_same(s->type, s->json ? s->json : s->builtin, s->code)) { st_say("  note  %s: the code falls back to %s, settings.json / DEFAULT_SETTINGS say %s\n", s->name, s->code, s->json ? s->json : s->builtin); notes++; }
        /* a setting the C kit never reads stays in the files (users' files keep it), and its GUIDE row must say so */
        if (!s->read && (!s->guide || strncmp(s->guide, "Not read", 8))) { st_say("  FAIL  %s: the C kit never reads it, but its GUIDE row does not start with \"Not read\"\n", s->name); bad++; }
        if (s->read && s->guide && !strncmp(s->guide, "Not read", 8)) { st_say("  FAIL  %s: the C kit reads it, but its GUIDE row says \"Not read\"\n", s->name); bad++; }
        if (s->env && R[i].nolit[0]) { st_say("  note  %s: %s reads it without %s\n", s->name, R[i].nolit, s->env); notes++; }
    }
    /* the GUIDE: its table is the one this table writes */
    {   char *g; int rows; snprintf(p, sizeof p, "%s\\docs\\GUIDE.md", kit); g = st_read(p);
        if (!g) { st_say("  FAIL  docs\\GUIDE.md: not found\n"); bad++; }
        else { char *n = st_guide_new(g, &rows); if (!n) { st_say("  FAIL  docs\\GUIDE.md: no settings table found\n"); bad++; } else if (strcmp(n, g)) { st_say("  FAIL  docs\\GUIDE.md: its settings table is not this table's (run --tool settings)\n"); bad++; } free(n); free(g); }
    }
    st_say("settings --check: %d settings, %d source files, %d mismatches, %d notes\n", KIT_NSETTINGS, nfiles, bad, notes);
    free(J); free(B); free(R);
    return bad ? 1 : 0;
}

/* ---------------------------------------------------------------- --tool settings: the GUIDE's table */
static int st_write_guide(const char *kit) {
    char p[MAX_PATH * 3], *g, *n; int rows;
    snprintf(p, sizeof p, "%s\\docs\\GUIDE.md", kit);
    g = st_read(p); if (!g) { st_say("settings: %s not found\n", p); return 2; }
    n = st_guide_new(g, &rows);
    if (!n) { st_say("settings: no settings table under \"## 6. Settings\" in %s\n", p); free(g); return 2; }
    if (!strcmp(n, g)) st_say("settings: %s: %d rows, unchanged\n", p, rows);
    else if (!st_write(p, n, strlen(n))) { st_say("settings: %s could not be written\n", p); free(g); free(n); return 1; }
    else st_say("settings: %s: %d rows written\n", p, rows);
    free(g); free(n);
    return 0;
}
int settings_tool(int argc, char **argv, const char *kit) {
    int i, check = 0;
    for (i = 0; i < argc; i++) {
        if (!strcmp(argv[i], "--check")) check = 1;
        else { st_say("settings: unknown option %s\nbbb_kit.exe --tool settings [--check]\n", argv[i]); return 2; }
    }
    return check ? st_check(kit) : st_write_guide(kit);
}
