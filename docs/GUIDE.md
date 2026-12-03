# Balderding's Ballin Base Kit: the guide

Back to the [README](../README.md).

## The window (`bbb_kit.exe`)

Start `bbb_kit.exe` (it is in the release zip; its source is in `gui\` and `cport\`). It needs nothing else: no
Python, no libraries, no download. It runs from any folder and keeps what it makes in `out\` beside it.

**1. Choose, and look at the designs.** Style, size, detail, miniature and the figure size the objects are made for
are one click each on the left; the number box takes 1 to 20. "Show choices" draws that many designs. Click the ones you want: a teal tick marks them.

![Eight graveyard designs, five of them picked](ui_1_picked.png)

**2. Build.** The picked bases are built several at a time. Each is made as an STL and put through the print check;
the line at the top says how far it is.

![Building: two of five done](ui_2_building.png)

**3. What you get.** A built card shows the finished base in 3D, with its 2D drawing small in the corner to check one
against the other. Teal means built and checked. Gold means look here: a picked design that failed the print check
was either replaced by a fresh variant or, after four tries, not built, and the window says so instead of handing
over a bad file. Click a built card to see its STL file; "Open folder" opens the folder with all of them.
The **COLOUR** switch beside a built base shows the same 3D picture coloured as its 2D drawing (the same
colours, taken from straight above), so you can see each part is where the drawing put it. Click it again for the
plain grey picture. Bases built after you switch it on start in colour too.

![Five built and checked](ui_3_built.png)

**Help** is on `?`, F1 or the button at the top right.

![The help page](ui_4_help.png)

Good to know:

- "More choices" adds another batch of the same style and size and keeps your picks.
- "Or build N straight away" draws N designs and builds them all without stopping.
- A picked design that fails the print check is replaced by a fresh variant (gold label "built as a new variant");
  its drawing in the folder is the drawing of the variant, so drawing and STL always match.
- The window is resizable and remembers its size and your last choices (`out\bbb_kit.ini`).
- Keys: Enter = the teal button, Esc = stop, Ctrl+A = pick all, D = details, 0-9 = how many, `?` = help.
- The window runs the kit's job in its own process (the same code as `bbb_kit.exe --job build ...`, which prints
  one JSON record per event: choice, start, built, done). It starts copies of itself as helpers, one per core.
- To build the exe yourself: `cport\geos_static\build_geos.cmd` and `cport\manifold_static\build_manifold.cmd`
  once (GEOS 3.14.1 and Manifold 3.5.4 as static libraries), then `gui\build.cmd` (clang with the MinGW headers).
  The exe imports only Windows' own DLLs.

### The GUICy face (a test build)

`gui\build.cmd` with `BBB_UI=gy` set builds the same window drawn by GUICy, the kit's own GUI library, instead of
GDI+. It needs your GUICy checkout (`GUICY_DIR`; the repo is github.com/Balderding/guicy, and by default the build looks for a
`guicy` folder beside this repo's folder) and takes `guicy.h` from the pinned commit named in
`gui\guicy_pin.txt`. The normal build (GDI+) needs no GUICy, and it is the one in the release zip. What is different
in the GUICy face:

- **Alt+Space opens the window menu** (Restore, Move, Size, Minimize, Maximize, Close), as in other Windows
  programs. Earlier GUICy face builds kept Alt+Space, and no menu opened.
- Alt+F4 closes the window. Any other Alt key, a lone Alt and F10 do nothing (no menu, no beep): the window has no
  menu bar.
- The kit's own keys are the same as in the normal window. The pixel look and its keys L, T and F are not in this
  face, and the chosen things are green, not teal.
- The design seed box has a right-click menu: Undo, Redo, Cut, Copy, Paste, Delete, Select all. Shift+F10 or the
  menu key opens it while the box has the caret.

## The drawing and the finished base

Every base is saved with the drawing the kit laid out (`<name>_2d.png`) beside its STL and its 3D picture. Below:
three bases from the run shown above. Left the drawing, middle the finished STL seen from straight above (the same
way up, so you can find each thing), right the same STL from the side. Colours in the drawing only tell the kinds of
thing apart; the print is one colour.

![The 2D drawing, the STL from above and the STL from the side, for three bases](drawing_vs_base.png)


## 1. What you need

Windows 10 or 11. Nothing else: no Python, no libraries, no download.


## 2. Set it up (once)

Download `bbb_kit_<version>.zip` from the [Releases page](https://github.com/Balderding/base_kit/releases) and unzip it anywhere.

### The model packs (inside the exe)

About 500 details (chests, skulls, tools, bottles, wheels, gravestones ...) are made from ready-made low-poly 3D
models. They are free and in the public domain (Creative Commons Zero, CC0: anyone may use them for any purpose).
`bbb_kit.exe` carries the models it uses inside it, so it downloads nothing. `models\packs.json` lists the packs and their pages.


## 3. Build bases

The window (`bbb_kit.exe`) is the easy way: see [The window](#the-window-bbb_kitexe). The same builds without the window:

```
bbb_kit.exe --job build <style> [--count N] [--size MM] [--detail 1|2|3|4] [--seed word] [--theme name] [--all-new-off]
```

| Command | What you get |
|---|---|
| `bbb_kit.exe --job build urban --count 20` | 20 new 30 mm urban bases |
| `bbb_kit.exe --job build mine --count 5 --size 100 --detail 4` | 5 new 100 mm mine bases, most detailed |
| `bbb_kit.exe --job build swamp --count 5 --size 60 --theme "boat landing"` | 5 new 60 mm swamp bases, all with that theme |
| `bbb_kit.exe --job choices mine --size 60` | The designs to pick from, as the window shows them |
| `bbb_kit.exe --job themes --out themes.json` | Every style's themes as one file (see [Adding or changing a theme](HOW-IT-WORKS.md#adding-or-changing-a-theme)) |

Running `bbb_kit.exe --job` with nothing after it lists every option.

Detail levels:

| `--detail` | What it means |
|---|---|
| `1` | Simplest: the basic layout and a few extras |
| `2` | More features and extras |
| `3` | Detailed |
| `4` | Most detailed |
| `mix` (default) | An even mix: a quarter of the bases at each level |

### Base size

`--size` is the diameter in millimetres. The default is 30. Any size from 20 to 200 works; these are the common
round sizes:

| Size (mm) | Commonly used for |
|---|---|
| 25, 28, 28.5 | Small infantry |
| 30 | Shadows of Brimstone heroes and small enemies |
| 32 | Standard infantry |
| 40 | Large infantry, elites, characters |
| 50 | Very large infantry, small walkers and cavalry |
| 60, 65, 70 | Monsters, small vehicles |
| 80, 90, 100 | Large monsters, big walkers |
| 130, 160 | The largest models |

An oval base is long x short: `--size 90x52` (or `90x52mm`). The common ovals:

| Oval (mm) | Commonly used for |
|---|---|
| 60x35.5 | Cavalry, bikes |
| 75x42 | Large cavalry |
| 90x52 | Monstrous cavalry, chariots |
| 105x70 | Large monsters, flyers |
| 120x92 | Big monsters, small vehicles |
| 150x95, 170x109 | Very large flyers, the largest models |

How size works:
- The base, its sloped edge and all the checks use the size you ask for. One 6 x 2 mm magnet pocket sits in the centre.
- Bigger bases get **more** detail, not just bigger detail: extra pieces (rocks, crates, bones...) stay the same real
  size and there are more of them.
- The ground itself (paving, planks, plates, cracks, pools) also stays the same real size in every theme: a bigger
  base simply shows more of it.
- Big bases take longer: a few seconds at 30 to 100 mm, up to about a minute at 160 mm (see the times below).
  The time limit per base grows with the size.
- Square bases are not supported yet. Ovals are: see "Oval bases" below.

Every base is new, whatever you ask for. Files are numbered in the order asked: `urban_30mm_001.stl`, `urban_30mm_002.stl`...
The report lists each base's detail level.

Other options: `--workers 3` builds 3 bases at the same time (default: half the CPU cores, at most 4); `--seed abc12`
rebuilds exactly the bases of an earlier run (same style, count and size); `--supports on` lets objects overhang.

Expect 2 to 5 seconds per base at 30 and 60 mm, about 8 seconds at 100 mm and 20 to 50 seconds at 160 mm.


## 4. What you get

Each run makes its own folder, so nothing is ever overwritten:

```
out\run_<date>_<time>_<seed>\
    urban\urban_30mm_001.stl         the base, ready for your slicer
    urban\urban_30mm_001_iso.png     a preview picture (3D)
    urban\urban_30mm_001_2d.png      the drawing of the same base from above, to check the 3D against ("drawing_2d" in settings.json)
    urban\urban_30mm_001_plan.json   its scene plan: theme, subject, path, objects (edit it and rebuild with --plan)
    urban\failed\               STLs of attempts that failed a check (kept for reference)
    urban_report.csv            one row per attempt: result, build time, failure reason, what was dropped, theme, plan
    urban_sheet.png             one picture sheet of the whole set
out\built_signatures.txt        fingerprint of every base ever built (keeps bases from repeating; keep this file)
```

## 5. The checks every base must pass

1. **Printable**: the STL is one closed solid (no open edges, no loose pieces), exactly the size asked for, the magnet
   pocket is open, and nothing is taller than the limit.
2. **Not a repeat**: its fingerprint has never been built before (`built_signatures.txt`).
3. **Different enough**: it is compared with the last 10 bases of its theme. If less than 15 % of its detail
   differs from any of them it is rejected and rebuilt.
4. **As tall as designed**: if the finished mesh is less than half as high as the tallest thing in the design, the
   objects were lost on the way and the base is rejected.

A base that fails any check is rebuilt as a new variant, up to 4 attempts.

## 6. Settings (settings.json)

Everything is optional.

The table below is written from `cport\settings_table.c`, the one place every setting is described (its default, its
environment switch, the version it came in): `bbb_kit.exe --tool settings` writes it, and
`bbb_kit.exe --tool settings --check` checks that `settings.json`, the kit's built-in copy of it and the C code say the
same as that file (it prints each mismatch and exits 1). `--all-new-off` on a build (`bbb_kit.exe --job build ...`) or a
proof run (`--tool prove ...`) turns off every newer look at once (the rows marked `new_feature` in that file, such as
`metal_whole`, `natural_shapes` and `subject_clear`): it sets each one's `KIT_<NAME>=0`, exactly as setting them by hand.

<!-- settings table: written by bbb_kit.exe --tool settings from cport\settings_table.c; change it there -->
| Setting | Default | What it does |
|---|---|---|
| `scenes` | true | Every base is one place with a theme. false = details wherever there is room (the kit before scenes) |
| `scenery_scale` | 1 | The figure size the objects are made for: 3 (32 mm), 2.6 (28 mm), 1.4 (15 mm) or 1 (classic: every base a whole small scene). `--scale` wins |
| `figure_scale_from_mm` | 50 | Bases under this size (mm) always get the classic look, whatever figure size is chosen |
| `object_size` | 3 | Size of the things on top: 3 = true size beside a 32 mm figure, 1 or under = the classic sizes, 4.5 = chunky. `--obj` and the window's Size of things on top win |
| `model_room` | 1 | Makes the model's space in the middle of a base of 40 mm and up larger or smaller |
| `objects_amount` | 1 | The share of the things standing on a base that is kept (0.33 = a third); the ground itself is never cut |
| `big_base_height_factor` | 1.5 | Bases of 60 mm and up may carry detail this much taller (3.3 mm x 1.5) |
| `out_folder` | `out` | Where runs are saved |
| `live` | false | true = one base built at a time (as if `workers` were 1). `--workers` wins |
| `workers` | "auto" | Bases built at the same time ("auto" = half the CPU cores, at most 4, in `bbb_kit.exe`; or a number) |
| `below_normal_priority` | true | The building runs below normal priority, so a game or other program in front keeps the CPU; idle cores still go to the kit |
| `cpu_threads` | true | One base's height field and mesh on as many CPU threads as it needs, up to every thread the PC has, in C (a number = that many threads; false = one core, the proven path). The window's CPU threads switch wins |
| `detail_step_mm` | 0.1 | The highest step on a rounded object (barrel, dome, log), in mm: smaller is smoother. 0 = the old coarse steps (up to 18 per object) |
| `smaller_files` | true | Each STL simplified by Manifold (flat parts in fewer triangles, the shape moves no more than `smaller_files_mm`, 0.005). The window's Smaller files switch wins |
| `strict_check` | true | The print check also runs Manifold's own test of a valid closed solid. The window's Strict check switch wins |
| `plate_cover` | 0.97 | A small object on floor plates must be on them for at least this share of its area (else it is not placed there). 0 = off |
| `plate_cover_big` | 0.9 | The same for a centrepiece or second feature: below it, the plates are cut back round it. 0 = off |
| `max_step_mm` | 0.3 | The most step allowed under an object on rough ground (was 1.0) |
| `min_part_mm` | 0.5 | Object parts thinner than this are trimmed (or the object thickened first). 0 = off |
| `min_cut_mm` | 0.3 | Cuts narrower than this are widened. 0 = off |
| `cart_on_track` | true | A cart by a track stands on its rails |
| `mend_thin_faces` | false | When a picked design fails the print check on a mesh fault (not a closed solid, loose pieces), build the same design once more with faces thinner than 0.02 mm given their neighbour's height (no point moves) before making a different variant; the card says MENDED. It mends some failures, not all |
| `speed` | "max" | "max": as many threads as the PC has, decided as the work goes (up to half the cores of bases at once, as many as free memory holds; each base's rocks on the cores free when it starts; Manifold on every core). "light": at most 4 bases at once and 2 rock threads, for playing a game meanwhile. The building work always runs below normal priority, and the bases come out the same either way |
| `layout_threads` | (auto) | The threads one base's organic rocks are built on, by hand (1 = one at a time; at most 8). Left out: decided by `speed`. The bases come out the same either way |
| `print_plate` | false | Also writes `plate.3mf` (and `plate_2.3mf` ...): all the picked bases on the printer's bed, one object each, 3 mm apart (FDM 256 x 256 mm, resin 200 x 125 mm). The STLs are unchanged |
| `feet_pad` | false | A clear spot for the figure's feet where it stands: an oval about 18 x 12 mm for a 32 mm figure (1.5 times for many-legged models, a tank's box for tracked ones) keeps only the ground and its texture; low rails and floors passing under it stay |
| `small_base_cap` | false | On a base under 33 mm at most 4 details (under 27 mm) or 5; the ones laid last go first. The ground, cracks and texture stay |
| `edge_wear` | true | Stone slabs, flagstones, headstones, tombs and steps get a few angular chips out of their edges (about 0.9 mm for FDM, 0.6 mm for resin) |
| `prop_sink_mm` | 0.4 | Things standing on the ground sit in it: their top is this much lower (at most 15 % of their height). 0 = off |
| `story_direction` | true | On a base with a subject (a wreck, a ruin, a crater), the debris lies along lines out from it, as if thrown or fallen from it |
| `style_strength` | 1 | How bold the style is, 0.25 to 2.5: deeper cracks, bolder rocks, coarser ground grain (catch washes and drybrushing). `--strength` and the window's Style strength row win |
| `printer` | `fdm` | The printer the bases are for: `fdm` (filament) or `resin`. FDM: a coarser ground grain (`ground_grain_fdm_mm`, 0.25) deep enough to print in layers, no detail under 3 mm. Resin: the finer grain (`ground_grain_mm`, 0.12), details down to 2 mm. `--printer` and the window's Printer row win |
| `ground_texture` | (by style) | The open ground's texture: `soil`, `mud`, `sand` (a few pebbles), `gravel` (stones packed together) or `ash`. Each style has its own (mine, dungeon, fortress: gravel; badlands, coast, frontier: sand; swamp: mud; cynder, ashveil: ash; the rest soil). Patches of mud, sand or grit get theirs, planks and crates a wood grain along them, slabs and headstones small pits |
| `floor_detail` | false | New in 2.6, off unless you turn it on. Floor detail in the open ground, from the floor kit (`cport\floorkit`, rules in its `RULES.md`): one main feature off-centre (a path, plaza, pool, trench or big inlay) and supporting details round it, from each style's 42-46 (32 laying patterns, cracks, channels, grates, hatches, inlays, pools, ruts, roots lying flat ...), lined up on one axis, with bare ground left. Paving breaks up into the ground at its edges, and a print check keeps everything printable on FDM. Within one set every base number gets a different combination. Only what is cut into, laid in or worn into the ground: nothing stands up. It keeps off water, the tops of objects and their walls, and is made before the grain, times the style strength |
| `floor_detail_mix` | 0 | With `floor_detail` on: how much of the open floor also gets the floor kit's own ground (worn rock, packed earth, flagstones, cobbles, deck plates ... by style), in soft patches. 0 = only the floor details, the kit's grain on the rest (cheapest: about a third more triangles); 0.25 to 0.5 = a good mix; 1 = all of it (about 2.5 times the triangles, the grain mostly gone) |
| `floor_detail_count` | 0 | Floor details per base: 0 = by size (25 mm: a main feature + 1; 30-70 mm: + 1-2; 70-110 mm: + 2-3; bigger: + 3-4) |
| `floor_detail_margin_mm` | 0.6 | How far floor detail keeps from walls, object feet, water and the rim |
| `natural_shapes` | true | Rough, uneven outlines where the kit drew regular stars (splashes, cracks, burst marks): nothing looks cut out with a star punch. False: the old regular stars |
| `blight_look` | true | Blight as every other world gone rotten: wet, rusty colours; the floor kit's decayed real floors (rotten duckboards, sunken rails and cobbles, rusted grates and lids, burst pipes, flooded ruts) and its wet sludge in half the open ground, even with `floor_detail` off; no rune circles, rune stones, eyes or ritual pieces (a rune ring becomes a fetid pool, the "rune circle" theme a sunken wreck). False: blight as before |
| `ground_grain` | true | Grain on the open ground and ground-like patches (mud, earth, sand ...), times the style strength. Water stays smooth, and objects keep their own tops (`grain_by_ground`: false grains every flat top) |
| `organic_rocks` | true | Rocks shaped as real stone: rounded, chipped, layered or split, with chips and pits; about half lean |
| `outcrops` | true | From 50 mm up, 1 to 3 outcrops of stone or crystal stand at the rim, outside the model's space. false = none |
| `smooth_details` | false | Rounded objects made as smooth shells (`cport\smooth3d.c`) and joined into the base. `--smooth` wins |
| `track_by_size` | true | Bigger bases get the bigger real track a place that size would have, still at true size: the 18 in tub track under 80 mm, a 2 ft line from 80 mm (mine), a 3 ft main line on heavier rail from 130 mm (every style). False: the same track on every size, as before |
| `metal_whole` | true | A narrow piece of metal on the top (a rail, a pipe, a girder walk) is never cut in half by something else: a big piece in its way is cut back round it (by the whole track width where it stands high over a rail, like a doorway), a small loose one is taken away. False: the metal is cut round the other pieces, as before |
| `veins_whole` | true | A vein, tendril or root path on a deck (infestation's hex plates) is laid in one piece, not cut at every plate edge into steps and notches. It still keeps clear of the pool and the subject |
| `veins_round` | true | A vein path is three tiers, each narrower than the one under it, so it is round on top instead of one flat slab |
| `paths_whole` | true | Boards, stepping stones, a paved way and cables on a deck or tiled floor are laid in one piece, up to the highest plate under them, not cut at every plate edge into steps and notches |
| `subject_clear` | true | The theme's subject (a log, a skeleton, a dais) is placed clear of the miniature's spot, instead of landing in it and being taken away. If no subject fits clear, it is placed as before |
| `subject_ring` | false | The theme's subject is also tried in the free ring between the miniature's spot and the rim (smaller if it must be). If it fits nowhere, the style's other themes are tried, smallest subject first; if none fits, a low subject may still stand in the spot as before, only when it lasts there; otherwise the base has props only, never a subject placed and then taken away |
| `drawing_2d` | true | The drawing of each base from above (`_2d.png` beside its STL), to check the 3D against |
| `side_picture` | true | A level side view of each picked base (`_side.png` beside its STL): the real edge and how tall things stand |
| `file_name` | `{style}_{size}mm_{theme}_{seed}_{n}` | The picked files' names. Also `{date}`. Only letters, digits, - and _ are kept. `--name` wins |
| `allow_supports` | false | Things may hang over (rounder barrels, arching ribs); the print then needs supports. false = every base prints without supports. `--supports` and the window's Allow overhangs switch win |
| `supports_join` | true | With supports on, the objects are joined into the base as one solid (Manifold), pieces in the air left out. false = each object its own shell. The window's Join switch wins |
| `video_card` | true | 3D pictures drawn by the video card (Direct3D 11; Windows' software renderer if there is no card). false = drawn without the video card. The window's Video card switch wins |
| `max_attempts` | 4 | Tries per base before it is flagged |
| `max_detail_height_mm` | 0 | Tallest detail above the 4 mm base. 0 = no limit |
| `max_slenderness` | 3.0 | A part may be this many times taller than it is thick. 0 = no such limit |
| `miniature` | `biped` | The kind of miniature the bases are for; see [The miniature](HOW-IT-WORKS.md#the-miniature) |
| `min_difference_pct` | 15 | A new base must differ at least this much from each of the last `compare_last`. 0 turns the check off |
| `compare_last` | 10 | How many earlier bases of the theme each new one is compared with |
| `extra_details` | true | Add random extras from the detail library (about 30 per theme) |
| `style_details` | true | The style's own extra details are added |
| `style_details_amount` | 0.5 | How many of the style's own details a base gets (more with a higher number) |
| `no_bare_ground` | true | Bare open ground is filled with small rocks and rubble, so no top is left bare |
| `random_mix` | true | Random layout and feature mix per base. false = fixed mix per number |
| `always_new` | true | Fresh seed and folder every run. false = the same designs every time |
| `chamfer_rocks` | true | Chamfered tops on rocks, slabs and mounds |
| `chamfer_grates` | true | Small chamfer on grate slots |
| `base_first` | true | The base is built first and the details on it. false = the older order: the top trimmed at the rim last (see `true_circle_rim`) |
| `true_circle_rim` | true | With `base_first` false: the top is trimmed at the rim by a true circle |
| `group_pieces` | true | Pieces of the same kind are built together as one group. false = each piece on its own |
| `sketch_tolerance_mm` | 0.03 | How far an outline may move when it is simplified for the build, in mm |
| `touching_tolerance_mm` | 0.005 | The same for an outline that touches another piece, in mm |
| `step_limit_secs` | 15 | Only shown in the run's log; the C kit applies no limit per step |
| `base_limit_secs` | 180 | A build that runs longer is stopped and retried |
| `mesh_keep_running` | true | Not read: no effect since the kit is in C (2.0). It was: the builder stays running between bases; false = one process per base |
| `batch_limit_mins` | 300 | A whole run stops after this long |
| `stop_if_fail_fraction` | 0.25 | A run stops early if this share of bases is flagged |
| `max_dropped_pieces` | 4 | More dropped pieces than this fails the attempt |
| `designer` | (object) | Not read: the old Python kit's planner settings (an object). Kept in settings.json so files that have it still load |
| `solidcraft_cli` | `solidcraft-cli` | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `slow_step_secs` | 60 | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `step_limit_per_command_secs` | 1.5 | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `trim_limit_secs` | 10 | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `chamfer_budget_secs` | 45 | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `merge_joins` | true | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `merge_chunk` | 12 | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `join_on_parent` | true | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `engine` | `mesh` | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
| `models_download` | true | Not read: a setting of the old Python kit. Kept in the built-in copy so settings files that have it still load |
<!-- end of the settings table -->


## 7. If something goes wrong

| What you see | What to do |
|---|---|
| `STOPPING: too many failures` | Something systematic is wrong. Check the reasons in the report; try `--workers 1` |
| Builds are very slow | Lower `--workers` (too many at once fight for the CPU) |
| Many `FLAG` lines | Send the `_report.csv`; the failure reason column says what broke |
| Slicer says a model needs repair | Let it repair, or delete that base and build another |


## 8. The files

| File | What it is |
|---|---|
| `bbb_kit.exe` | The kit: the window, the builds (`--job`), the tools (`--tool`). In the release zip; built by `gui\build.cmd` |
| `VERSION` | The kit's version number |
| `settings.json` | Your settings |
| `gui\` | The window's source and its build script (`build.cmd`) |
| `cport\` | The kit in C: layouts, scenes, details, the builder, the checks, the pictures, the tools |
| `models\packs.json`, `models\SOURCES.md` | The model packs the details are made from, their pages and licences |
| `examples\` | The example pictures in this README |

The tools, all inside the exe:

| Command | What it does |
|---|---|
| `bbb_kit.exe --tool release` | The zip for the Releases page: the last commit's files and the exe (runs `statics` first) |
| `bbb_kit.exe --tool gallery` | Fresh example pictures built by this exe, the EXAMPLES table below and `examples\sheet_<version>.png` |
| `bbb_kit.exe --tool themes --readme` | Writes the theme table in this README from the kit's own themes |
| `bbb_kit.exe --tool statics` | Checks the code the worker threads run for shared state they could race on |
| `bbb_kit.exe --tool scan` | Searches every file going into the repo for words that must not be in it (its word lists stay on the maker's PC) |
| `bbb_kit.exe --tool patchgeos <geos-src> <out>` | The GEOS build's first step (run by `cport\geos_static\build_geos.cmd`): copies the GEOS source and points its sort, hash and map order at `msvc_stl.h` |
| `bbb_kit.exe --tool packmodels [--models <folder>]` | Packs the model files `gui\used_models.json` lists (from `models\` or the folder given) into `gui\models.bin`, which the exe build puts inside the exe |
| `bbb_kit.exe --tool styles [--json]` | The style ids, one a line with a tab and the display name (or a JSON list), from the kit itself |
| `bbb_kit.exe --tool prove --name <run> [--set classic\|quick\|full] [--base <earlier run>] [--all-new-off]` | Builds a fixed set of bases hidden (classic: 12; quick: every style at 60 mm; full: every style at 30, 60 and 100 mm, three seeds) and writes each STL's SHA-256 to `out\proof\<run>.tsv`, with three scene checks per base (the theme's subject lost, a metal piece cut through, a path cut into steps); with `--base` it says which bases are byte for byte the same as in an earlier run; `--all-new-off` builds them with every newer look off |
| `bbb_kit.exe --tool settings [--check]` | Writes the settings table in this guide from `cport\settings_table.c`; `--check` compares that table with `settings.json`, the built-in copy and the C code, and exits 1 on any mismatch |
| `bbb_kit.exe --tool importmodels --inbox <folder>` | Checks downloaded models before they come into the kit: licence exactly CC0, a source site on the allowlist, a style the kit has, no protected names, every file's size and SHA-256 as its manifest says. Writes `bbb_accepted.tsv`, `bbb_rejected.tsv` and `bbb_ai_review.tsv` (AI-made models, for you to decide) in the inbox |
| `bbb_kit.exe --tool convertmodels --inbox <folder> --picks <tsv> --out <folder> [--date YYYY-MM-DD] [--max-tris <n>] [--sheet <folder>]` | Makes the picked inbox models ready for the kit. The picks file has the columns `style folder file size_m kind class [name]`. Every pick's folder must first pass the `importmodels` checks; if one is rejected, nothing is written. Each model is scaled to its real size in metres (largest side) and thinned to 4000 triangles or fewer by vertex clustering. It goes out as a plain OBJ in `<out>\obj\<file>.obj`, with its SOURCE, licence and manifest kept in `<out>\src\<file>\`. The tool also writes `rows.txt` (the model-table rows for `cport\bld_sd_models.c`), `rels.txt` (the lines for `gui\used_models.json`) and `sizes.txt` (the real sizes for `cport\features.c`). With `--sheet <folder>` it draws each model of that folder beside the new one, as the Models preview draws them, into `<out>\sheet_<n>.png`. Then copy the files into `models\` and run `packmodels` |
