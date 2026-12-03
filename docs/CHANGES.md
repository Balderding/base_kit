# Balderding's Ballin Base Kit: what is new

Back to the [README](../README.md).

## Not yet released (draft)

- **`subject_ring`, off by default: an experiment waiting on the sheet.** The subject is tried in the ring between the
  miniature's spot and the rim, then another theme's subject by true size, else the base keeps props only. With it on,
  no base in the proof set loses its subject; it stays off until the before/after sheet is picked, and the trails it
  brings onto deck plates are fixed.
- The same seed gives the same base under any load and on any number of cores.
- The proof's `path_steps` no longer counts a subject's own tiers or a boardwalk's two rails as steps (no base
  changes).


## What is new in 2.7.1: the new models in every style, fewer subjects lost, paths in one piece

- **The 2.7 models in every style they fit.** Skull piles, bone piles, skulls and deer skulls are in all 25 styles;
  columns, ruins, stumps, barrels, crates, pipes and the rest wherever they suit the theme (604 new rows).
- **The theme's subject stays on more bases.** It was placed on the miniature's spot and then taken away, so many bases
  lost their log, skeleton or dais. It is now placed clear of that spot (`subject_clear`), and fewer bases lose it than
  before, but not none yet: in the full proof set of 225 bases, 63 still lose their subject.
- **Paths in one piece on decks and tiled floors.** Veins, tendrils, roots, boards, stepping stones, paved ways and
  cables were cut at every plate edge into steps and notches. They are now laid whole (`veins_whole`, `paths_whole`),
  and veins are round on top (`veins_round`).
- Each fix has its own setting, on by default; with all four off, bases come out as with the models alone.


## What is new in 2.7: more models for the thinnest styles, one exe all the way down

- **72 new public-domain (CC0) models, 67 new details**, for the six styles that had the fewest. Obelis gets
  obelisks, a tomb, a sarcophagus, columns (papyrus, classical, Corinthian), broken pillars and a gargoyle. Infestation
  gets eggs, skull and bone piles, a deer skull, a spiked barricade and a spiny shell. Thornwild gets stumps, root
  clusters, dead branches, a fallen log and mushrooms. Ashveil gets barrels, carts, a mine cart, plank bundles, a
  plank bridge, beams and ruined walls, an arch and stairs. Blight and ferrum get drums, pipes, valves, flanges,
  tanks, a boiler, gears, crates, a cable spool, a fan and a silo.
- Every new model is at its real size (18 mm a metre, 1:56 beside a 32 mm figure) and thinned to a few thousand
  triangles: far more than prints at that size.
- **One exe all the way down.** Building GEOS and packing the models are `bbb_kit.exe --tool patchgeos` and
  `--tool packmodels`: no second program and no Python anywhere.
- Bases of every other style come out byte for byte as in 2.6.

## What is new in 2.6: metal kept whole, a rotten blight, natural shapes, floor detail, C only

- **Metal is never cut in half.** A rail, a pipe or a girder walk on the top of a base stays one whole piece: a big
  piece in its way is cut back round it (by the whole track width where it stands high over a rail, like a doorway),
  a small loose one is taken away. Before, wood lying over a rail could cut the rail in two (`metal_whole`).
- **Track by size.** Bigger bases get the bigger real track a place that size would have: the 18 in tub track under
  80 mm, a 2 ft line from 80 mm, a 3 ft main line on heavier rail from 130 mm (`track_by_size`).
- **Natural shapes.** Splashes, cracks and burst marks have rough, uneven outlines: no more regular stars that look
  punched into the ground (`natural_shapes`).
- **Blight is every other world gone rotten.** Wet, rusty colours; decayed real floors (rotten duckboards, sunken
  rails and cobbles, rusted grates and lids, burst pipes, flooded ruts) in wet sludge with boils and blisters; no
  rune circles, rune stones, eyes or ritual pieces (`blight_look`).
- **Floor detail, off unless you turn it on.** Detail cut into, laid in or worn into the open ground: one main
  feature (a path, plaza, pool, trench or big inlay) and supporting details round it, from each style's own set
  (`floor_detail`, with `floor_detail_mix` for how much of the floor also gets its ground: 0 by default, details
  only). The floor-detail module (`cport\floorkit`) came from the author's own earlier work and is under this kit's
  licence.
- **C only.** The old Python kit and its tools are no longer in the repository. Everything is in `bbb_kit.exe`: the
  window, the builds (`--job`) and the tools (`--tool release|gallery|themes|statics|scan|patchgeos|packmodels|version|styles|importmodels|prove`, and `--version`).
- The four new looks are on by default; each has its setting (see [Settings](GUIDE.md#6-settings-settingsjson)) to turn it off.

## What is new in 2.5: no more freezes or crashes while building, faster layouts

![Sixteen bases built by 2.5, two of every size from 30 to 160 mm](../examples/sheet_2.5.0.png)

*Sixteen bases freshly built by 2.5 with the default settings: two of every size from 30 to 160 mm.*

**Fixed.**
- The window froze after "More settings" was opened: the hint of "Also a print plate" was too long for its space and
  overwrote the window's own handle, so it stopped redrawing while clicks still worked. Every hint now fits, and the
  build refuses code that could copy text past the end of its space.
- The window went sluggish while bases were built: a job lowered the whole program's priority, the window too, for
  good. Now only the building work runs low and the window stays quick, also with a game in front.
- Crashes while several bases were built at once, and a base sometimes getting another base's ground grain: bases
  building side by side shared some working memory. Each has its own now; four bases built together come out byte for
  byte the same as each built alone.
- `--workers N` on the command line is obeyed for builds.

**Faster.** The layout is about a quarter quicker (the "never bare" check remembers its answer for shapes that did not
change; up to 12 s less on a 160 mm base). Organic rocks are built on 2 threads a base, about a third quicker
(`layout_threads` in settings.json: 1 = the old way, 3 = more speed).

**A log for when something goes wrong.** `out\logs` holds one log a session: clicks, jobs, how the window closed, a
heartbeat; a crash or a hang is written there with where in the code it happened, and a dump file.

A base built on its own comes out exactly as in 2.4 (checked byte for byte).

## What is new in 2.4: faster, a print plate, keys for everything, a window you can arrange

![Sixteen bases built by 2.4, two of every size from 30 to 160 mm](../examples/sheet_2.4.0.png)

*Sixteen bases freshly built by 2.4 with the default settings: two of every size from 30 to 160 mm.*

**The 2.3.0 stop is fixed.** The urban style at 25 mm square no longer stops while drawing its choices.

**Faster, and kinder to a game in front.** A 160 mm base builds in about 20-50 s instead of 70-115 s, and eight choice
cards draw in a few seconds. Every base comes out byte for byte the same as before. The building runs at below-normal
priority, at most 4 bases at once (half the cores), and the joining uses up to 4 cores. Sitting idle, the window uses no
CPU at all.

**A window you can arrange.**
- Drag the line between the settings and the cards, or the line above Details; double-click a line to put it back.
  The window remembers both.
- Everything fits the width: long labels end in "..." and show their whole text when the mouse rests on them.
- Show and Build straight away always stay in sight at the bottom of the side panel.
- "More settings (M)" folds away the less used rows (miniature, game scale, size of things, strength, printer, seed,
  saved sets, overhangs, Manifold, speed), so the main choices fit without scrolling.

**Fewer clicks: keys for everything.**

| Key | Does |
|---|---|
| Arrows, Home, End | move over the designs (a gold ring) |
| Space | pick the design the ring is on |
| Page Up / Down | the style |
| [ and ] | the base size |
| M | more settings, or fewer |
| Ctrl+Z, Ctrl+Y | undo or redo a setting or a pick (built files are never touched) |

The keys that were there before still work: Enter, Esc, Ctrl+A, D, L, T, F, digits, + and -, F1 or ?.

**Easier to read.**
- Every text passes a contrast check (WCAG AA).
- A selected chip has a small dark square in its corner, not only a colour.
- A card that could not be built says why on the card. So does one the kit had to rebuild as a new variant.

**A picture of a theme.** Rest the mouse on the chosen theme: a drawing of one base of that theme appears. It is made
once and kept in `out\theme_samples`.

**A print plate: one 3MF of all the picked bases.** Under "More settings", "Also a print plate" (or `print_plate` in
settings.json, `--plate on` on the command line) writes `plate.3mf` beside the STLs. Each base is its own object, laid
out on the printer's bed 3 mm apart (FDM 256 x 256 mm, resin 200 x 125 mm, from the Printer setting); what does not fit
goes on `plate_2.3mf` and on. Open it in the slicer: one object per base. The STLs are not changed. Off by default.

**Two new ground settings, OFF by default** (see the settings table). They are waiting for the printed look before they
could become defaults:
- `feet_pad`: a clear spot of plain textured ground for the figure's feet.
- `small_base_cap`: at most 4-5 details on a base under 33 mm.

**Mend a failed design (OFF by default).** When a picked design fails the print check on a mesh fault, the kit can first
build the same design again with paper-thin faces cleaned up, before it makes a different variant. It saves about 1 in 5
such bases, so it stays off; turn it on under "More settings" if you would rather keep your pick more often.

With every new setting off, each base comes out byte for byte the same as in 2.3.

## What is new in 2.3 (and 2.3.1): square bases, a window that fits your screen, textured ground

![Sixteen bases built by 2.3, two of every size from 30 to 160 mm](../examples/sheet_2.3.0.png)

*Sixteen bases freshly built by this version: two of every size from 30 to 160 mm, each in a different style.*

![A 100x50 mm rectangle and a 25 mm square base, built by 2.3](../examples/rect_100x50_graveyard.png)
![A 25 mm square base](../examples/square_25_highland.png)

*New: square and rectangle bases (a 100x50 mm graveyard and a 25 mm highland square).*

**Square and rectangle bases.** A new row of sizes in the window: 20, 25, 40 and 50 mm squares and 25x50 and 50x100 mm rectangles, with 1.5 mm rounded corners. The edge, the height and the magnet pockets are the same as on round bases. Details reach right into the corners. On the command line: `--size 25sq` or `--size 25x50r`.

**The window fits your screen.** Everything scales with the window, from small laptop screens up to 4K (1080p is the normal size, 1440p 1.35x, 4K about 2x). The side panel scrolls for what does not fit.

**Textured ground everywhere.** Every flat top gets a fine grain that suits its ground: soil, mud, sand, gravel, ash, planks and stone each have their own texture.

**A Printer setting: FDM or Resin.** FDM gets a coarser grain that a nozzle can print and drops details too small for it. Resin keeps the finer grain and smaller details.

**More natural scenes.**
- Organic rocks, on by default, come in four shapes: rounded, chipped, layered and split. About half of them lean.
- Models settle on their steadiest face, with a little soil banked around them.
- Things on the ground sit slightly into it instead of standing on top.
- Stone slabs, headstones, tombs and steps get angular chips out of their edges.
- Debris lies along lines out from the base's subject, so each base tells one story.

**New in the window.**
- A theme picker: any of the style's themes, or one you choose.
- **Style strength**, from 0.5 to 2. 2 makes bolder details that are easier to paint.
- A design seed box, to build the same design again.
- Three saved sets of settings.
- **Several sizes**: build a batch in several sizes at once. Each size keeps its own cards and labels, and the whole batch goes into one folder.

**Other changes.**
- A side picture of every picked base (`_side.png`) shows the real edge and how tall things stand.
- A file-name template (`file_name` in settings.json, or `--name`).
- Your own themes in `themes.json` beside the exe are checked theme by theme, and the note says what was wrong and where.
- Typing a design seed no longer triggers the window's shortcuts.

**2.3.1:** fixed a stop while drawing choices: with some settings (urban at 25 mm square) one card never arrived, because the step that finds a model's steadiest face never finished. It now gives up cleanly, and that model stands upright. Every other base is unchanged.

Download `bbb_kit.exe`, or the zip with everything, and run it from any folder. Nothing needs installing.

## What is new in 2.2: true-size bases, room for the model, outcrops, an icon

![Sixteen bases built by 2.2](../examples/sheet_2.2.0.png)

- **An icon for the exe**: a 1950s badge (the kit's title card) where it is big, BBB in front of a red disc where
  it is small (taskbar, title bar). `tools\make_icon.py` makes it.
- **A bigger pixel font in the window** (twice the size, on the art grid). The side panel, the buttons and the
  window's smallest size grew so every label fits.

- **Things on top are their real size, on every base (the new default).** A crate is 14 mm, a barrel 11 mm and a
  skull about 4 mm beside a 32 mm man (1:56, which fits 28 and 32 mm games), whatever the base size. The base is laid
  out at its own size, so cracks and paving keep their normal size; only the objects are true to the man. In the
  window: **Game scale** (how tall a man is: 32, 28 or 15 mm) and the slider **Size of things on top**, from Map (the
  old classic look, a whole small scene) through True to Chunky, with a picture under it of the base from above, the
  model's space, a crate, a barrel and a rock at that size and the man. Command line: `--obj 3` (true at 32 mm; 1 =
  the classic look, 4.5 = chunky) and `--figure 32` (the man's height for the picture); `settings.json`:
  `"object_size"` (default 3).
- **A bigger base is for a bigger model, and keeps room for it.** From 40 mm up the middle of the base is the model's
  space (web research on real bases: a model covers about 40 % of a 40-50 mm base, 50 % at 60-80 mm, 60 % from 90 mm
  up). It is a long box for a tank or other wide model (`--mini tracked`, wide, hover, quad, many, or the default
  from 90 mm up) and a disc for the rest. In it the ground is one level (no split level, no plate edge under the
  tracks); low things stay (cracks, plates, thin rubble), anything standing more than 2 mm is moved out to the side
  as a framing piece, or left out when there is no room. Loose debris and the bare-ground fill are fewer and larger
  on big bases (rubble chunks, not grit). The 3D picture marks the model's space with a dashed line floating over it.
  `"model_room"` in `settings.json` makes that space larger or smaller (default 1).
- **Big outcrops of stone or crystal frame a big base.** From 50 mm up, 1 to 3 outcrops stand at the rim, outside the
  model's space: a cluster of big rounded boulders in the style's own stone, or (about one time in three, where the
  style has a gem material) a cluster of pointed crystal spires growing from low rocks. The tallest piece stands at
  the back, toward the rim, and the rest step down toward the model. They grow with the base: about 8 mm across on a
  60 mm base (the ring round the model is narrow there), 15 to 20 mm across and as tall on 100 to 160 mm bases.
  `"outcrops": false` in `settings.json` turns them off.

- **One level under every object.** A small object on a floor plate stands fully on it, never half over a lower
  surface; on rough ground it has no more than 0.3 mm of step under it (was 1 mm). A centrepiece or second feature
  that is only partly on the plates or on raised ground (bedrock, dunes) gets the plates cut back round it, so it
  stands on one level (the tank across Ferrum's plate edge, the statue across two pavings). Joints between tiles do
  not count as a step.
- **The mine cart stands on its rails**, along the track, wherever a theme puts a cart by a track (mine, Cynder,
  Corridor, Ferrum, Badlands).
- **Readable details.** Parts of an object thinner than 0.5 mm are trimmed off (corners stay sharp); objects that are
  thin all over (spiky shrubs, roots, rope) are thickened a little first. Cuts narrower than 0.3 mm (plate seams,
  paving joints) are widened.
- **Themes that fit their style.** No more wooden boats in the grim-dark sci-fi styles: Targa's crashed pod,
  Infestation's cocooned wreck and Beast's swallowed wreck are a wrecked tank or truck (no anchor or chest in the
  flesh world), and so is the big-base wreck in Corridor, Urban, Targa, Trederra and Infestation. Vehicles are always
  metal. Swamp's hunters' hide no longer gets a rowboat.
- **A check of every base** (`BBB_AUDIT=<file>` in the environment): one line per laid-out base counting objects that
  straddle two levels, cut into each other, are too thin or too low, cuts too narrow, objects in water and very tall
  ones. Over 25 styles x 4 sizes x 2 seeds it took straddles from 448 to about 150, thin parts from 1124 to 10 and
  narrow cuts from 2600 to about 430.


- **Wrecked tanks and trucks.** The grim-dark sci-fi styles no longer show a wrecked boat. Ashveil's *buried
  transport*, Ferrum's *fallen work-machine* and Thornwild's *overgrown wreck*, and the big-base wreck landmark in
  Ashveil, Ferrum, Sundered and Thornwild, are now a wrecked tank or truck. A tank has track runs with cut links,
  one track broken, an engine grille and a turret that is still on or blown off beside it. A truck has tyres, a
  bonnet, a cab and a flatbed with torn rails. All metal, with no overhangs.
- **Join into one solid (Manifold).** With *Allow overhangs* on, a second switch appears: *Join into one solid*
  (on by default). The objects that may overhang are then joined into the base with the Manifold library, so the
  STL is one clean solid instead of the base with each object as its own shell sunk into it. Any piece that would
  hang in the air, touching nothing, is left out, and the thin slivers a join can leave are cleaned off. The print
  check expects one solid again. Off: the old way, each object its own shell for the slicer to join.
  Command line: `bbb_kit.exe --job build ... --supports on --join on|off`; `settings.json`: `"supports_join"`.
- **A MANIFOLD row in the window**, one switch per job Manifold does for each base:
  - **Smaller files** (on): the flat parts of each base are drawn with fewer, bigger triangles; the shape moves no
    more than 0.005 mm. STLs come out 20 to 38% smaller and load faster; it costs about 0.1 s a base.
  - **Strict check** (on): the print check also asks Manifold whether the base is a valid closed solid, and builds a
    fresh variant if it is not.
  Command line: `--smaller on|off`, `--strict on|off`; `settings.json`: `"smaller_files"`, `"strict_check"`.
- **Finer steps on tall rounded objects.** A barrel, dome or log is built as stacked slices; the exe now makes them
  0.1 mm high at most (up to 60 per object, was 18), finer than a print layer. `settings.json`:
  `"detail_step_mm"` (0 = the old steps). Bases cost no more time and about 1 to 13% more triangles.
- From 2.1 the exe's bases are no longer the same byte for byte as the Python kit's (the finer steps, the join and the
  vehicles); the Python kit is unchanged and still has the boat.
- Still being tested, so not in the window yet: *smooth details* (rounded objects as true smooth shapes) and *organic
  rocks* (rocks as lumpy natural shapes), both joined into the base. They are off unless you ask for them on the command
  line: `--smooth on`, `--rocks on`.

## What is new in 2.0.1

- **Supports on keeps every round bar.** About 7% of ribs, bones, roots and horns were dropped from bases built with
  supports on (the arch's far end rounded a hair below zero, which made its height invalid). They are kept now.

## What is new in 2.0: one exe, all in C, nothing to install

- **`bbb_kit.exe` is the whole kit.** Every part of it is written again in C and built into the one exe: the styles
  and themes, the layouts, every detail, the height field, the mesh, the checks, the pictures and the report. It
  never starts Python, needs nothing installed, carries the model packs inside it and runs from any folder: copy
  `bbb_kit.exe` anywhere and start it. What it makes goes into `out\` beside it.
- **The same bases as the Python kit, byte for byte.** Each C part was checked against the Python it replaces, call
  by call (millions of cases in all), and then whole jobs: all 25 styles at 30, 60, 100 mm and 90x52, the classic
  look and figure scale, with supports off and on. The STL files and pictures come out identical. The Python kit
  stays in the folder and still works as before.
- **About 2 to 3 times faster per base**, and the choices are drawn on all but one of your cores.
- **A colour view of the finished base.** The **COLOUR** switch beside a built base shows its 3D picture coloured as
  its 2D drawing, so you can see each part is where the drawing put it. It is saved too, as `_3d_color.png`.
- **Six new styles** (sundered, ashveil, ferrum, thornwild, obelis, blight), five themes each, every base size: 25
  styles and 125 themes in all.
- **Small bases keep their detail.** Under 50 mm the kit always uses the classic look (a whole small scene), because
  objects at true figure scale are too small to show there. Big bases keep detail on the top: rough ground stays off
  the floors.
- **Errors say exactly what went wrong.** Every error the kit catches and works round is written to
  `out\kit_errors.log` with the base, the step, the file and line; the report has an "errors caught" column.
- **Supports on** (true 3D solids for overhanging objects) works in the exe too.
- **Licences:** `bbb_kit.exe` contains the GEOS geometry library and parts written after Pillow, trimesh, CPython and
  others; see [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and the `licenses` folder.

## What is new in 1.6: watch it build, rocks in C, faster choices

- **Watch it build.** A strip under the window's top shows the kit's own work: a bar for each of its threads that is
  working (other programs are not counted, idle threads are not shown) with how many of the PC's cores that is, and
  how much of the video card is in use. Read twice a second. Three views, picked at the right of the strip:
  - **Small:** each building card says in words what is being done, with a time-left bar.
  - **Live card:** the building card shows the base taking shape. While the scene is laid out, the pieces appear as
    they are placed. Then the base's drawing from above appears, with the height field's tiles over it, each one dimmed
    until a thread has finished it.
  - **Big view:** the base being built fills the middle, with what is being done, the time left and its thread count
    beside it, and every card of the build small in a row below. When the base is done it shrinks back into its card
    and the next one building takes its place. Click a building card to watch that one.
  - **Parts** gives each piece its own switch: Core bars, Video card meter, Base taking shape, Time left and Rows over
    time (one row per base, coloured by what it was doing when).
  - Time left comes from your earlier builds of the same style, size and detail (`out\live_times.txt`, written as
    bases finish). It never goes back up. Until there is a build to go by, it says "estimating ...".
  - The build writes small progress notes into `out\.live` only while the window watches. The bases come out byte
    for byte the same with or without them, and they cost about 1% of the build time.
- **Oval bases get wide cards**, with their pictures cropped to the oval and their 3D pictures drawn wider.
- **The small rocks are made in C** (`cport\scatter.c`, `cstone.py`): the rock clusters, and the pass that keeps the
  top from being bare, which makes most of them. A 30 mm graveyard choice at 32 mm figure scale took 71 s, now 17 s.
  The very same rocks: the outline sums are exact copies of the ones the shape library (GEOS 3.14.1) makes, checked
  on 2 million random rocks and on whole scenes, byte for byte. `"c_rocks": false` in `settings.json` (or
  `KIT_CROCKS=0`) makes them in Python again.
- **Choices are drawn by up to every core but one at once** (it was 8).
- **Fix: a detail cut into the top no longer slices a taller piece placed before it** (the tank tops on mine bases):
  a cut now only lowers what lies between its bottom and its top.
- **The run says what it really used:** the engine line names the mesher and the picture maker, and the report has
  a "made by" column.

## What is new in 1.5: sharper objects, ovals, a figure for scale, real ground

- **The classic look is the default again.** Every base is a whole small scene, its things about a third of true
  size, as up to 1.3: on small bases the true figure scale of 1.4 showed only a bare part of a scene. True figure
  scale is still there: choose 32 mm, 28 mm or 15 mm in the window's row "Objects sized for figures of" (it is
  called "classic" there), or `--scale 3` on the command line. Everything below about real ground and the figure
  post is part of that figure scale.
- **Fewer things on top, if you want.** `--objects 0.33` (or `"objects_amount"` in `settings.json`) keeps a third
  of the things that stand on a base; the ground itself is never cut. The default is 1, all of them.
- **Ground shape from 50 mm up** at figure scale (it was 90 mm and up): lower on smaller bases, about 7 mm at the
  edge of a 60 mm base and 5.5 mm on a 50 mm one, 12 mm from 90 mm up.
- **Faster: two SPEED switches in the window**, both on by default.
  - **CPU threads:** the base's height field and its mesh are made in C, inside `bbb_kit.exe`, on as many CPU threads as the base needs (about one per 8 ground tiles, up to every thread the PC has). For
    those two steps that is about 3 times faster (a 160 mm temple: 7.5 s down to 2.5 s; the whole build 28 s down to
    20 s). The surface is the same as with the switch off. With one thread the C code gives the very same STL as
    Python, byte for byte (checked on 7 bases). Off: one core, the proven path.
  - **Video card:** the 3D pictures are drawn by the video card (Direct3D 11) instead of by Python: 0.3 s instead of
    4.7 s for a 160 mm base. Without a usable card, Windows' own software renderer draws them. Off: Python.
  - In `settings.json`: `"cpu_threads"` and `"video_card"` (true/false). The window's switches win over them.

- **117 objects redrawn for their true size.** At the 32 mm figure scale the biggest things (carts, boats, tents,
  machines, ruins, logs) are built three times larger than they were drawn, and some looked plain. They now have
  planks, rivets, ribs, ropes and broken edges, each kept to its real footprint.
- **Oval bases**: 60x35.5, 75x42, 90x52, 105x70, 120x92, 150x95 and 170x109 mm, in the window's second size row or
  with `--size 90x52`. Magnet pockets run along the long axis. See "Oval bases" below.
- **A figure for scale in the window.** Each picture of a built base has a plain post beside it, as tall as the
  figure size you chose (32 mm, 28 mm, 15 mm), so you can see at once how big things are.
- **Real ground on big bases** (90 mm and up). The ring round the clear middle now rises and falls with the style:
  mesas and gullies in the badlands, dunes, snow drifts and crevasses, mud pools with islands, rubble heaps and shell
  craters, heaved deck plates, root mats, grave mounds. Low near the miniature, up to 12 mm high at the edge, with
  nothing overhanging. Bases under 90 mm are unchanged.

Known limits: on big bases the raised ground sits mostly in the outer ring, so some read like a shallow bowl; the
slopes show small steps; cuts can only go about 1 mm deep (the magnet pockets are below), so gullies and pools get
raised banks instead; floor styles (corridor, dungeon, urban, fortress) change the least.

## What is new in 1.4: objects at the miniature's scale

Until now the kit built a small landscape: beside a 32 mm figure everything was about a third of true size (a rail
track 5 mm wide, a barrel 4 mm across), and some things grew with the base while others did not. A tank on a large
base would have looked the size of an airship.

- **Objects are now true to the miniature**, and the same size on every base. A barrel is about 11 mm across beside
  a 32 mm figure, a chest 16 mm long, a rail track 9 to 10 mm wide.
- **A small base holds what fits**: a few things, or a part of one. A large base holds a whole scene. The scene is
  laid out small and built larger, so what does not fit is cut off at the edge like any real scenic base.
- **The miniature can always stand.** Whatever the scale, its standing spots are on the base, flat, and level with
  the ground they lie on.
- **You choose the figure size**: 32 mm, 28 mm or 15 mm; "classic" is the small-landscape look (the default
  again since 1.5).
  In the window it is the row "Objects sized for figures of"; on the command line `--scale 3` (32 mm), `2.6` (28 mm),
  `1.4` (15 mm) or `1` (classic, the default); in `settings.json` it is `"scenery_scale"`.
  **Bases under 50 mm always get the classic look**, with all their detail on top, whatever figure size is chosen:
  at figure scale a 30 mm base showed only a bare part of a scene. `"figure_scale_from_mm"` in `settings.json`
  moves that limit (default 50).
- **Each object has its own real size** (695 objects, a size in metres for each, in `scale/real.json`): a skull is
  about 4 mm, a barrel 11 mm across, a chest 14 mm, a rowing boat 54 mm. Nothing prints under 3 mm, so a coin or a
  key is shown a little larger than life.
- **A bigger base carries a bigger model, so it only gets big things.** Tabletop miniatures share one scale for
  every model; a 32 mm base carries a trooper, a 160 mm base a war machine 150 to 175 mm tall. Anything shorter than a
  twelfth of the base is left out: a 160 mm base shows carts, chests, boats and logs, not bottles and skulls.
- **Ground grows with the base.** Rocks, drifts, craters and growths (things with no fixed size) are about 0.8 times
  as drawn on a 30 mm base and 2.2 times on a 160 mm base: stones for a trooper, boulders for a war machine.
- **No landmark in the middle.** At this scale a base is a patch of ground: the miniature stands in the middle, the
  middle 45 % is kept clear (`"clear_middle"` in `settings.json`), and things lie round the edge.
- The ground (paving, planks, cracks) is enlarged with everything else, so paving stones are larger too.
- Nothing stands more than 25 mm above the deck, and no cut goes nearer than 2.9 mm to the bottom (the magnet
  pockets are 2.1 mm deep).

Known limits of this first version: objects were drawn for the small size, so some are plain when built three times
larger; on bases under 90 mm the scene's middle part is what you get, and the plan file's "stand at" position is in
the layout's own millimetres.

## What is new in 1.3

- **279 new details made from public-domain 3D models, in all 19 styles** (there were 24, in one style). A chest, a
  key ring, a padlock, a skull, a horseshoe, a sheriff's star, a boot, a spanner, a valve wheel, a fire hydrant, a
  traffic cone, a wagon wheel, a ship's wheel, standing stones, a throwing star and many more. Every one was looked
  at on a close-up sheet; the ones that did not read as the real thing were left out.
- **Five styles redrawn by hand**, because no model fits them: infestation, cynder, trederra, maahl and targa.
  Blobs and boxes became a dead crawler with jointed legs, a shed husk, basalt columns, a forge bellows, a tin
  helmet, a gas mask, sandbags, rats, a buried stone head, a scarab, a sled, an ice-fishing hole. 85 details redrawn,
  12 new.
- **More models**, all public domain (CC0). The first
  run fetches 25 packs, about 92 MB (it was 9 MB). The window does this too now, and says so at the top
  while it does.
- **Faster.** Details from models are sliced once instead of at every try. A 100 mm base with many of them builds in
  about half a minute.
- **Fixed: the window said "not built" for a base that was built.** When two builds finished at the same moment
  their lines ran together and one was missed. (The example in the 1.2 README showed this: all five were built.)
- **Fixed: a base could come out flat.** Once in a while one bad outline near the rim was read as a cut hundreds of
  millimetres wide and planed every object off the base, and the base still passed. The drawing saved beside the STL
  showed it at once (a full drawing, an empty base). The outline is now read correctly, an oversized cut is refused,
  and a new check compares the height of the finished mesh with the design.
- **Fixed:** an error on some large bases ("complex number") that came from one shape's end width.

## What is new in 1.2

- **A window: `bbb_kit.exe`.** Choose style, size, detail and miniature with a click, see the designs as pictures, tick
  the ones you want and press Build. Python runs hidden in the background. See [The window](GUIDE.md#the-window-bbb_kitexe).
- **Pick before you build.** The kit draws up to 20 designs in about half a minute. Only the ones you tick are built.
- **1 to 20 bases at a time**, typed into a number box, or "build that many straight away" without picking.
- **Seventeen round base sizes in the window**, from 20 to 160 mm (20, 25, 28, 28.5, 30, 32, 40, 50, 60, 65, 70, 80, 90,
  100, 120, 130, 160), the seven ovals and six squares and rectangles (20sq, 25sq, 40sq, 50sq, 25x50r, 50x100r).
- **The 2D drawing is saved with every base**, beside the STL, so you can check the finished base against what was laid
  out. See [The drawing and the finished base](GUIDE.md#the-drawing-and-the-finished-base).
- **One folder for what you picked**: every base you build from the window is copied to `out\picked_<date>_<time>`,
  named by style, size and theme, with its STL, 3D picture (grey and colour), 2D drawing and plan.
- **130 and 160 mm bases have five magnet pockets** (four round, one in the middle).
- **A help page** in the window: press `?` or F1, or the Help button.
