# Balderding's Ballin Base Kit
# so good you'll love it

**Save time and money.**

Makes round and oval bases for tabletop miniatures that you print yourself, instead of buying them. You say which style, how
many and what size; the kit designs each base, builds it as an STL file, checks that it will print, and saves it with
a preview picture. No two bases come out the same.

## What it does

- **25 styles, 125 themes.** Badlands, mine, swamp, graveyard, temple, space-ship corridor, a shelled gothic city and more. Each base is a
  small scene with a theme ("tram stop", "hanging tree", "ore siding"), not scattered clutter.
- **Any size from 20 to 200 mm.** The usual sizes (30, 40, 50, 60, 80, 100, 130, 160 mm) are tested.
- **Oval bases too**, in the usual sizes: 60x35.5, 75x42, 90x52, 105x70, 120x92, 150x95 and 170x109 mm.
- **Square and rectangle bases**: 20, 25, 40 and 50 mm square (`25sq`) and 25x50, 50x100 mm rectangles (`25x50r`),
  with 1.5 mm rounded corners and the same 12-degree edge, 4 mm height and magnet pockets as the round and oval bases.
- **A whole small scene on every base** (the classic look, the default), or, if you choose, **objects at the
  miniature's true scale**: a barrel or a chest the right size beside a 32, 28 or 15 mm figure.
- **Ready to print.** Every STL is one closed solid of exactly the size asked for, with nothing overhanging, so it
  prints without supports. A base that fails the check is thrown out and a new one is built in its place.
- **Magnet pockets** for 6 x 2 mm magnets in the bottom of every base.
- **Room for the miniature.** A clear spot is kept where the model stands (`--mini` sets its footprint).
- **Never the same twice.** The kit remembers every base it has built and rejects one that is too like the last ten.
- **Details from free models.** About 500 details (chests, skulls, tools, bottles, wheels, standing stones ...) are
  made from public-domain 3D models. They are inside `bbb_kit.exe`: nothing is downloaded.

Two ways to run it (Windows):

| Start | What it does |
|---|---|
| `bbb_kit.exe` | **The window.** Pick from pictures, build the ones you tick. The easiest way. **Needs nothing installed**: no libraries, no download. One file that runs from any folder |
| `bbb_kit.exe --job build mine --count 10 --size 60` | The same kit without the window: ten 60 mm mine bases, one JSON line per step on its output. See [3. Build bases](#3-build-bases) |

## Which version this is

The kit's version number is in the file `VERSION`. The newest
version is always the one marked **Latest** on the [Releases page](https://github.com/Balderding/base_kit/releases):
download `bbb_kit_<version>.zip` there and unzip it anywhere. If the number in your `VERSION` file is lower than
the one on that page, yours is an older one. (`bbb_kit.exe --tool release` makes the zip.)

## What is new in 2.7.1: the new models in every style, subjects kept, paths in one piece

- **The 2.7 models in every style they fit.** Skull piles, bone piles, skulls and deer skulls are in all 25 styles;
  columns, ruins, stumps, barrels, crates, pipes and the rest wherever they suit the theme (604 new rows).
- **The theme's subject stays on the base.** It was placed on the miniature's spot and then taken away, so many bases
  lost their log, skeleton or dais. It is now placed clear of that spot (`subject_clear`).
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
- The four new looks are on by default; each has its setting (see [Settings](#6-settings-settingsjson)) to turn it off.

## What is new in 2.5: no more freezes or crashes while building, faster layouts

![Sixteen bases built by 2.5, two of every size from 30 to 160 mm](examples/sheet_2.5.0.png)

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

![Sixteen bases built by 2.4, two of every size from 30 to 160 mm](examples/sheet_2.4.0.png)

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

![Sixteen bases built by 2.3, two of every size from 30 to 160 mm](examples/sheet_2.3.0.png)

*Sixteen bases freshly built by this version: two of every size from 30 to 160 mm, each in a different style.*

![A 100x50 mm rectangle and a 25 mm square base, built by 2.3](examples/rect_100x50_graveyard.png)
![A 25 mm square base](examples/square_25_highland.png)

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

![Sixteen bases built by 2.2](examples/sheet_2.2.0.png)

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
  others; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the `licenses` folder.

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
  the ones you want and press Build. Python runs hidden in the background. See [The window](#the-window-bbb_kitexe).
- **Pick before you build.** The kit draws up to 20 designs in about half a minute. Only the ones you tick are built.
- **1 to 20 bases at a time**, typed into a number box, or "build that many straight away" without picking.
- **Seventeen round base sizes in the window**, from 20 to 160 mm (20, 25, 28, 28.5, 30, 32, 40, 50, 60, 65, 70, 80, 90,
  100, 120, 130, 160), the seven ovals and six squares and rectangles (20sq, 25sq, 40sq, 50sq, 25x50r, 50x100r).
- **The 2D drawing is saved with every base**, beside the STL, so you can check the finished base against what was laid
  out. See [The drawing and the finished base](#the-drawing-and-the-finished-base).
- **One folder for what you picked**: every base you build from the window is copied to `out\picked_<date>_<time>`,
  named by style, size and theme, with its STL, 3D picture (grey and colour), 2D drawing and plan.
- **130 and 160 mm bases have five magnet pockets** (four round, one in the middle).
- **A help page** in the window: press `?` or F1, or the Help button.

## The window (`bbb_kit.exe`)

Start `bbb_kit.exe` (it is in the release zip; its source is in `gui\` and `cport\`). It needs nothing else: no
Python, no libraries, no download. It runs from any folder and keeps what it makes in `out\` beside it.

**1. Choose, and look at the designs.** Style, size, detail, miniature and the figure size the objects are made for
are one click each on the left; the number box takes 1 to 20. "Show choices" draws that many designs. Click the ones you want: a teal tick marks them.

![Eight graveyard designs, five of them picked](docs/ui_1_picked.png)

**2. Build.** The picked bases are built several at a time. Each is made as an STL and put through the print check;
the line at the top says how far it is.

![Building: two of five done](docs/ui_2_building.png)

**3. What you get.** A built card shows the finished base in 3D, with its 2D drawing small in the corner to check one
against the other. Teal means built and checked. Gold means look here: a picked design that failed the print check
was either replaced by a fresh variant or, after four tries, not built, and the window says so instead of handing
over a bad file. Click a built card to see its STL file; "Open folder" opens the folder with all of them.
The **COLOUR** switch beside a built base shows the same 3D picture coloured as its 2D drawing (the same
colours, taken from straight above), so you can see each part is where the drawing put it. Click it again for the
plain grey picture. Bases built after you switch it on start in colour too.

![Five built and checked](docs/ui_3_built.png)

**Help** is on `?`, F1 or the button at the top right.

![The help page](docs/ui_4_help.png)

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

## The drawing and the finished base

Every base is saved with the drawing the kit laid out (`<name>_2d.png`) beside its STL and its 3D picture. Below:
three bases from the run shown above. Left the drawing, middle the finished STL seen from straight above (the same
way up, so you can find each thing), right the same STL from the side. Colours in the drawing only tell the kinds of
thing apart; the print is one colour.

![The 2D drawing, the STL from above and the STL from the side, for three bases](docs/drawing_vs_base.png)


## What the bases look like

Two bases of every size, built by 2.4.0 with the default settings, exactly as the kit made them (pictures of the finished
STL files; `bbb_kit.exe --tool gallery` makes a fresh set).

<!-- EXAMPLES -->
| Size | | |
|---|---|---|
| **30 mm** | ![dungeon 30 mm](examples/030mm_1_dungeon.png)<br>dungeon: "treasure hoard" | ![sundered 30 mm](examples/030mm_2_sundered.png)<br>sundered: "fallen cathedral wall" |
| **40 mm** | ![frontier 40 mm](examples/040mm_1_frontier.png)<br>frontier: "storefront" | ![badlands 40 mm](examples/040mm_2_badlands.png)<br>badlands: "old diggings" |
| **50 mm** | ![infestation 50 mm](examples/050mm_1_infestation.png)<br>infestation: "cocooned wreck" | ![cynder 50 mm](examples/050mm_2_cynder.png)<br>cynder: "forge altar" |
| **60 mm** | ![blight 60 mm](examples/060mm_1_blight.png)<br>blight: "sunken wreck" | ![targa 60 mm](examples/060mm_2_targa.png)<br>targa: "frozen gate" |
| **80 mm** | ![thornwild 80 mm](examples/080mm_1_thornwild.png)<br>thornwild: "root tangle" | ![graveyard 80 mm](examples/080mm_2_graveyard.png)<br>graveyard: "crypt door" |
| **100 mm** | ![mine 100 mm](examples/100mm_1_mine.png)<br>mine: "ore siding" | ![highland 100 mm](examples/100mm_2_highland.png)<br>highland: "burn crossing" |
| **130 mm** | ![ferrum 130 mm](examples/130mm_1_ferrum.png)<br>ferrum: "vent stack" | ![maahl 130 mm](examples/130mm_2_maahl.png)<br>maahl: "bones of the giant" |
| **160 mm** | ![ashveil 160 mm](examples/160mm_1_ashveil.png)<br>ashveil: "buried transport" | ![coast 160 mm](examples/160mm_2_coast.png)<br>coast: "jetty" |
<!-- /EXAMPLES -->

**Every base is one place.** A base is not a pile of objects: it has a subject (a mine shaft, a wreck, a shrine), a
path that leads to it or past it, the things that belong to them placed where they belong, clutter where it would
gather, and open ground in front of the subject for the miniature to stand on. Each style has 5 named themes
("tunnel mouth", "boat landing", "robbed tomb"...), 95 in all; see [Scenes and themes](#scenes-and-themes). 

Each base: round, 4 mm tall with a 12 degree sloped edge, 6 x 2 mm magnet pockets underneath (one to five, by
size), and detail on top with no height limit: a gate, a statue or a ruin stands as tall as its scene says. Each part
stays no taller than 3 times its own thickness, so it prints and does not snap off.

The kit builds the STL itself, in C, in a few seconds per base. No CAD program is needed.

25 styles:

| Theme | What it is |
|---|---|
| `badlands` | Cracked desert, washes, sandstone |
| `highland` | Slate outcrops, grass, heather |
| `maahl` | Dunes, crystals, ruins |
| `corridor` | Spaceship deck: plates, grates, pipes |
| `infestation` | Deck overrun by alien growth |
| `urban` | Streets: curbs, paving, rubble |
| `mine` | 1800s mine: timbers, track, ore |
| `swamp` | Swamps of Jargono: mud, pools, roots, reeds, temple stones |
| `cynder` | Caverns of Cynder: basalt, lava, obsidian |
| `targa` | Targa Plateau: frozen alien city, ice, snow |
| `trederra` | Trederra: trench duckboards, sandbags, shell holes, wire |
| `fortress` | Forbidden Fortress: plank walkways, tatami, lanterns |
| `beast` | Belly of the Beast: flesh, veins, bile, teeth |
| `frontier` | Old West town: boardwalk, wagon ruts, barrels |
| `graveyard` | Headstones, coffins, open graves, fence |
| `forest` | Roots, stumps, mushrooms, streams |
| `dungeon` | Flagstones, drains, trapdoors, chains |
| `temple` | Ancient temple: paving, columns, steps, glyphs |
| `coast` | Rock shelves, tide pools, shells, driftwood |
| `sundered` | Sundered City: a gothic city shelled to rubble, broken columns, arched windows, fallen statues |
| `ashveil` | Ashveil Wastes: grey ash plains, half-buried wrecks, pipelines, bones, scrap |
| `ferrum` | Ferrum Works: a red, rusted factory world, deck plates, gears, cables, vents, slag |
| `thornwild` | Thornwild: a deadly alien jungle, giant roots, maw flowers, spore pods, glowing fungi |
| `obelis` | Obelis Tombs: an ancient alien tomb world, black monoliths, glyph slabs, pylons, caskets |
| `blight` | The Blight: corrupted ground, twisted thorns, bone heaps, boiling pools, rune circles |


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
bbb_kit.exe --job build <style> [--count N] [--size MM] [--detail 1|2|3|4] [--seed word] [--theme name]
```

| Command | What you get |
|---|---|
| `bbb_kit.exe --job build urban --count 20` | 20 new 30 mm urban bases |
| `bbb_kit.exe --job build mine --count 5 --size 100 --detail 4` | 5 new 100 mm mine bases, most detailed |
| `bbb_kit.exe --job build swamp --count 5 --size 60 --theme "boat landing"` | 5 new 60 mm swamp bases, all with that theme |
| `bbb_kit.exe --job choices mine --size 60` | The designs to pick from, as the window shows them |
| `bbb_kit.exe --job themes --out themes.json` | Every style's themes as one file (see [Adding or changing a theme](#adding-or-changing-a-theme)) |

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

| Setting | Default | What it does |
|---|---|---|
| `scenes` | true | Every base is one place with a theme. false = details wherever there is room (the kit before scenes) |
| `big_base_height_factor` | 1.5 | Bases of 60 mm and up may carry detail this much taller (3.3 mm x 1.5) |
| `out_folder` | `out` | Where runs are saved |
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
| `track_by_size` | true | Bigger bases get the bigger real track a place that size would have, still at true size: the 18 in tub track under 80 mm, a 2 ft line from 80 mm (mine), a 3 ft main line on heavier rail from 130 mm (every style). False: the same track on every size, as before |
| `metal_whole` | true | A narrow piece of metal on the top (a rail, a pipe, a girder walk) is never cut in half by something else: a big piece in its way is cut back round it (by the whole track width where it stands high over a rail, like a doorway), a small loose one is taken away. False: the metal is cut round the other pieces, as before |
| `veins_whole` | true | A vein, tendril or root path on a deck (infestation's hex plates) is laid in one piece, not cut at every plate edge into steps and notches. It still keeps clear of the pool and the subject |
| `veins_round` | true | A vein path is three tiers, each narrower than the one under it, so it is round on top instead of one flat slab |
| `paths_whole` | true | Boards, stepping stones, a paved way and cables on a deck or tiled floor are laid in one piece, up to the highest plate under them, not cut at every plate edge into steps and notches |
| `subject_clear` | true | The theme's subject (a log, a skeleton, a dais) is placed clear of the miniature's spot, instead of landing in it and being taken away. If no subject fits clear, it is placed as before |
| `side_picture` | true | A level side view of each picked base (`_side.png` beside its STL): the real edge and how tall things stand |
| `file_name` | `{style}_{size}mm_{theme}_{seed}_{n}` | The picked files' names. Also `{date}`. Only letters, digits, - and _ are kept. `--name` wins |
| `supports_join` | true | With supports on, the objects are joined into the base as one solid (Manifold), pieces in the air left out. false = each object its own shell. The window's Join switch wins |
| `video_card` | true | 3D pictures drawn by the video card (Direct3D 11; Windows' software renderer if there is no card). false = drawn without the video card. The window's Video card switch wins |
| `max_attempts` | 4 | Tries per base before it is flagged |
| `max_detail_height_mm` | 0 | Tallest detail above the 4 mm base. 0 = no limit |
| `max_slenderness` | 3.0 | A part may be this many times taller than it is thick. 0 = no such limit |
| `miniature` | `biped` | The kind of miniature the bases are for; see [The miniature](#the-miniature) |
| `min_difference_pct` | 15 | A new base must differ at least this much from each of the last `compare_last`. 0 turns the check off |
| `compare_last` | 10 | How many earlier bases of the theme each new one is compared with |
| `extra_details` | true | Add random extras from the detail library (about 30 per theme) |
| `random_mix` | true | Random layout and feature mix per base. false = fixed mix per number |
| `always_new` | true | Fresh seed and folder every run. false = the same designs every time |
| `chamfer_rocks` | true | Chamfered tops on rocks, slabs and mounds |
| `chamfer_grates` | true | Small chamfer on grate slots |
| `base_limit_secs` | 180 | A build that runs longer is stopped and retried |
| `mesh_keep_running` | true | The builder stays running between bases. false = one process per base |
| `batch_limit_mins` | 300 | A whole run stops after this long |
| `stop_if_fail_fraction` | 0.25 | A run stops early if this share of bases is flagged |
| `max_dropped_pieces` | 4 | More dropped pieces than this fails the attempt |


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
| `bbb_kit.exe --tool prove --name <run> [--set classic\|quick\|full] [--base <earlier run>]` | Builds a fixed set of bases hidden (classic: 12; quick: every style at 60 mm; full: every style at 30, 60 and 100 mm, three seeds) and writes each STL's SHA-256 to `out\proof\<run>.tsv`, with three scene checks per base (the theme's subject lost, a metal piece cut through, a path cut into steps); with `--base` it says which bases are byte for byte the same as in an earlier run |
| `bbb_kit.exe --tool importmodels --inbox <folder>` | Checks downloaded models before they come into the kit: licence exactly CC0, a source site on the allowlist, a style the kit has, no protected names, every file's size and SHA-256 as its manifest says. Writes `bbb_accepted.tsv`, `bbb_rejected.tsv` and `bbb_ai_review.tsv` (AI-made models, for you to decide) in the inbox |

## How the builder works

The generator describes each base as a list of shapes (outlines, heights, slopes, cuts, rim rules). The builder
(`cport\mesh.c`) works out the height of the top surface everywhere and writes the mesh: sloped faces are real slopes,
the rim has the 12 degree edge (360 facets round), the magnet pocket is underneath. Every base then goes through the
print check, duplicate check and similarity check.

Known limits:
- The 0.1 mm grate chamfer is not applied.
- A cut that reaches the rim stops 0.02 mm short of it.
- Nothing overhangs unless `--supports on` is used (see [Supports allowed](#supports-allowed)).
- Some bases have a few "pinched" edges (walls meeting on one line). The print check allows them.

## Magnet pockets

Every pocket fits a 6 x 2 mm magnet (6.2 mm across, 2.1 mm deep), in the bottom of the base.

| Base size | Pockets | Where |
|---|---|---|
| up to 40 mm | 1 | middle |
| over 40 up to 60 mm | 2 | opposite each other, a quarter of the diameter out |
| over 60 up to 100 mm | 3 | evenly spaced, a quarter of the diameter out |
| over 100 mm (130, 160) | 5 | four evenly spaced, a quarter of the diameter out, and one in the middle |

The builder follows this table.

A square or rectangle base has its pockets as an oval of the same long side has them. An oval base has its pockets along its long axis: one in the middle up to 60 mm long (60x35.5), two a quarter of the
length out from the middle up to 105 mm long (75x42, 90x52, 105x70), three (those two and one in the middle) when
longer (120x92, 150x95, 170x109). Every pocket is more than 8 mm from the edge.

## Oval bases

`bbb_kit.exe --job build temple --count 4 --size 105x70` builds four 105 x 70 mm oval bases; in the window, the oval sizes are the
second block of the base size choices. Files are named by size like the round ones: `temple_105x70mm_001.stl`.

- The scene is laid out as for a round base as long as the oval (with the scenery scale, as for a round base of
  long / scale), and the builder cuts it to the oval: the base is exactly long x short, its sloped 12 degree edge runs
  all round (the top edge stays 0.85 mm inside the oval everywhere), and nothing reaches past it.
- The miniature's standing spots are moved, if they have to be, so that they lie wholly on the oval's flat top, and are
  cut flat as on a round base. The scene slides with them as far as the layout still covers the whole oval.
- The magnet pockets are along the long axis (see "Magnet pockets"); the print check tests the length and the width
  and every pocket.
- The 2D drawing beside the STL and the choices in the window show just the oval part of the layout.
- Ovals are built by the mesh builder only (the default; `--engine solidcraft` refuses them).


## Scenes and themes

With `"scenes": true` (the default) each base is put together as one place, in this order:

1. The style lays out its ground as before (bedrock, planks, mud, paving...).
2. A **theme** is picked. Base after base walks through the style's themes in a shuffled order, so a run uses all of
   them before one repeats.
3. The theme's **subject** is placed off-centre, or on the rim if it is a doorway. If something big is in the way the
   spot is turned round the base, then the subject is tried a little smaller; if it fits nowhere the next theme is
   used.
4. The **path** is laid: from the rim to the subject's front, or from rim to rim passing in front of it. It really
   runs off the edge, and it stops at the subject. On a base with a floor it is laid on the floor; on stepped bedrock
   the slabs under it are cleared first.
5. The **yard**, a patch of open ground in front of the subject, is kept clear of objects. It keeps its ground
   texture and cracks. This is where the miniature stands.
6. On bases of 60 mm and up, **second features** that belong to the theme (a camp, a depot, a shaft...) go in off to
   the side: one at 60 mm, two from 80 mm, three from 130 mm, four from 160 mm. On these bases the subject and the
   second features are also drawn a fifth larger.
7. The theme's **objects** go where the theme says: `at` the subject, against its `wall`, in `front`, at the `back`,
   `in` it, beside the `path`, at the path's `start`, at the edge of the `yard`, or `far` away.
   An object that finds no room in its place is left out; it is never dropped somewhere else. Objects are turned to
   suit: crates square to the wall, tools along the path.
8. **Clutter** from the style's own detail library goes where it would gather: rubble at the foot of the subject and
   of rocks and along floor edges; plants in the lee of things, beside water and along the verge of the path, never on
   the path; cracks anywhere; puddles by the path and by water; footprints along the path. Bones never scatter:
   they appear only where a theme puts them.

Bases under 60 mm have no room for a subject and a path. They take a theme's objects and gather them round one focal
piece instead. From 40 mm the theme's subject is used when it covers less than 30 % of the top.

Every theme was built with the mesh builder at 60, 100, 130 and 160 mm and put through the print check.

### The miniature

A miniature stands on the finished base, so the kit keeps the spots where it touches the base flat and clear, in
front of the subject. `"miniature"` in `settings.json` (or `--mini` on the command line) says what kind:

| `--mini` | What it is | What is kept flat |
|---|---|---|
| `biped` (default) | Two legs | Two foot pads |
| `wide` | Two legs, a fat body and a wide stance | Two pads far apart, and nothing tall between them |
| `walker` | A two-legged machine | Two large pads |
| `tripod` | Three legs | Three pads |
| `quad` | Four legs | Four pads |
| `many` | Many legs (spider, centipede) | A ring of small pads |
| `scorpion` | Eight legs, two claws, a tail | Eight small pads, and room in front for the claws |
| `crawler` | Belly on the ground (crocodile, snake) | One long strip |
| `tracked` | Tracks or wheels | Two long strips |
| `hover` | Flying or hovering on a flight stand | One small spot for the stand: the rest of the base can be as wild as it likes |
| `none` | No miniature | Nothing |
| `mix` | A different kind for every base | |

### The edge of the base

Nothing stands round the edge without a reason. Clutter never gathers along the rim, no object is placed "along the
rim" (an old plan that says `rim` is read as "behind the subject"), and as the last step small loose pieces left in
the outer fifth of the base are taken off again, unless they are beside the subject, a second feature, the backdrop,
the path or water.

### The backdrop

The edge of the base is not dressed with a ring of things. A scene has at most **one** piece on the rim: a backdrop
directly behind the subject, the thing it is set against. Enclosed places (mine, cavern, dungeon, temple, ship deck,
fortress) get a short run of wall or rock face. Places that sometimes have one (badlands, highland, coast, desert,
street, ice plateau) get a cliff or wall about one base in three. Open country has none. In a plan it is `rim`:
`cover` is the share of the edge (0 = none, at most 0.3) and `height` how tall it stands.

### Rounded objects

Barrels, kegs, sacks, logs, pots, tanks, chest lids, tents, wheels, bones and skulls are round, not boxes. An object
is described as a few solids, and `sculpt()` in the scene code merges them into one smooth surface: at a dozen heights
it takes the outline of everything that stands higher, and the mesh builder joins each outline to the next with a
true sloped face. Overlapping solids are fine (the dome, brow and cheekbones of a skull; a barrel lying in the saddle
of two others), and hollows can be cut in (eye sockets, the mouth of a pot). The solids:

- `lathe(cx, cy, profile)`: a turned shape, round seen from above (a keg, an urn, a skull's dome). The profile is a
  list of (radius, height) points from the foot up.
- `vault(cx, cy, angle, length, width, height, "round" | "ridge" | "loaf")`: the same cross-section all along (a log,
  a tent, a chest lid, a wheel standing on edge). The ends are upright.
- `loft(cx, cy, angle, length, radius_at)`: a lying shape whose thickness changes along it (a barrel's bulge and
  hoops, a sack, a tank with domed ends).
- `tube(points, radius)`: a round bar along a bent line, which may taper or swell (a rib, a limb bone with its
  knuckles, a jawbone).
- `box(polygon, height)`: a plain block.

Soft things from the styles' own detail lists (shrubs, moss, eggs, flesh) are full domes, and long thin natural
things (bones, roots, ropes, veins, cables) have a round back in place of a flat top.

One limit stays: the surface is a height map, one height per spot. Nothing can overhang, so a barrel's belly is
carried straight down to the ground, and a wheel on edge is solid.

### Supports allowed

By default nothing on a base overhangs, so it prints with no supports. `--supports on` (or `"allow_supports": true`
in `settings.json`) lifts that rule for the objects that gain from it:

- a **doorway** has a lintel and keystone across its jambs, and you can see through under it;
- a **wagon** stands on its wheels and axles with daylight under the bed;
- an upright **barrel** is narrower at its foot than at its belly; barrels, logs and tanks lying down are round
  underneath, and stacked barrels really rest on each other;
- a **signpost** stands up with its board in the air; **toadstools** have a thin stem and a wide cap; a boulder
  becomes a **balanced rock** on a narrow neck;
- loose **bones** are round bars, and the **ribs** of a skeleton arch up off the ground.

With **Join into one solid** on (the default; `--join on`), these objects are joined into the base with Manifold,
so the STL is one solid; a piece that would hang in the air is left out. With it off (`--join off`) each object
stays its own closed shell sunk a little into the base, and the slicer joins them.

Everything else is built as before. To add one: give a solid a true form (`slab()` for a block hanging between two
heights, `real=` on `lathe()`, `under=True` on `vault()`, `loft()` and `tube()`, `arch=` on `tube()`).

These objects are added to the STL as their own closed shells, sunk a little into the base. A slicer joins
overlapping shells when it slices, so the print is one piece, but the STL is not one single solid and the print check
no longer counts loose pieces in this mode. (Joining them in the file needs a mesh boolean library, which is not
installed.)

### The themes

<!-- themes:start -->
| Style | Theme | Subject | Path | Belongs to it |
|---|---|---|---|---|
| `badlands` | dry camp | camp fire and bedrolls | footpath, to it | sacks, rifle, wheel, keg |
| `badlands` | boot hill | row of graves | footpath, to it | shovel, posts, sign |
| `badlands` | broken wagon | broken wagon | wagon ruts, past it | wheel, crate, barrel, bones |
| `badlands` | old diggings | shaft with windlass | rail track, to it | pick, orepile, cart, timbers |
| `badlands` | carcass in the wash | giant skeleton | stream, past it | skull, nest, shrubs |
| `highland` | standing stones | ritual circle | footpath, to it | drum, fairy, shrubs |
| `highland` | sheepfold | fenced ring | footpath, to it | keg, posts, cart |
| `highland` | ruined tower | ruined building | stepping stones, to it | rubble, sword, campfire |
| `highland` | burn crossing | stream with a crossing | stepping stones | shrubs, boulder |
| `highland` | hill camp | camp fire and bedrolls | footpath, to it | axe, stump, logpile, lid |
| `maahl` | crystal well | spires | stepping stones, to it | runes, crystals, spear |
| `maahl` | buried temple | colonnade | paved way, past it | drum, slab, stub, pot |
| `maahl` | altar of sand | platform with an altar | paved way, to it | brazier, bones, urn, tiles |
| `maahl` | bones of the giant | giant skeleton | none | crystals, pothole, shovel |
| `maahl` | ruin wall | ruined wall | footpath, past it | rubble, shrubs, steps |
| `corridor` | airlock | doorway on the rim | paved way, to it | crates, crate, stub, cables |
| `corridor` | reactor bay | machine | pipe run, to it | grate, vent, wrench, puddle, tank |
| `corridor` | cargo hold | stacked crates and barrels | rail track, past it | cart, crates, ladder, oildrum, tank |
| `corridor` | breach | crater | cables, to it | tiles, crack, slab |
| `corridor` | maintenance pit | shaft with windlass | pipe run, past it | ladder, wrench, gear, grate |
| `infestation` | hive mouth | tentacle pit | vein or root, to it | eggs, pustules, rifle |
| `infestation` | egg chamber | great nest | vein or root, past it | eggs, puddle |
| `infestation` | overrun cargo | stacked crates and barrels | vein or root, to it | crates, tentacle, skull |
| `infestation` | acid pool | pool | stream, to it | bones, crystals, pustules |
| `infestation` | cocooned wreck | wrecked vehicle | cables, to it | pustules, ribs, eggs |
| `urban` | bomb site | crater | cables, past it | slab, rubble, sign |
| `urban` | barricade | ruined wall | none | sandbags, oildrum, casings, crates |
| `urban` | tram stop | stacked crates and barrels | rail track, past it | sign, planks, grate, wheel |
| `urban` | collapsed shopfront | ruined building | paved way, past it | rubble, beam, tiles |
| `urban` | open manhole | shaft with windlass | pipe run, to it | lid, ladder, posts, wrench |
| `mine` | tunnel mouth | doorway on the rim | rail track, to it | cart, timbers, pick, shovel, orepile, lantern, rubble |
| `mine` | shaft head | shaft with windlass | footpath, to it | ladder, keg, crates, rope, timbers, orepile |
| `mine` | blast site | crater | cables, to it | crate, holes, rubble, pick, keg |
| `mine` | ore siding | stacked crates and barrels | rail track, past it | cart, orepile, shovel, barrels, beam |
| `mine` | miners' camp | camp fire and bedrolls | footpath, to it | crates, keg, pick, shovel, lantern, timbers |
| `swamp` | sunken shrine | ruined building | stepping stones, to it | drum, runes, shrubs, skull, stub |
| `swamp` | boat landing | wreck | boardwalk, to it | posts, rope, crate, spear, shrubs |
| `swamp` | hanging tree | great stump | vein or root, past it | fairy, bones, stump, skull |
| `swamp` | serpent pool | pool | stream, to it | eggs, nest, tentacle, shrubs |
| `swamp` | hunters' hide | camp fire and bedrolls | boardwalk, to it | spear, carcass, posts, sacks |
| `cynder` | lava vent | crater | stream, to it | crystals, rubble, crack |
| `cynder` | forge altar | platform with a brazier | paved way, to it | slab, chain, pick, rubble, brazier |
| `cynder` | obsidian field | spires | footpath, to it | pick, crate, crystals |
| `cynder` | ash burial | giant skeleton | none | ribs, runes, brazier |
| `cynder` | rail to the deep | doorway on the rim | rail track, to it | cart, timbers, brazier, pick |
| `targa` | frozen gate | doorway on the rim | paved way, to it | stub, crystals, boulder |
| `targa` | power core | machine | pipe run, to it | vent, cables, grate, crystals |
| `targa` | crashed pod | wrecked vehicle | footpath, to it | tiles, crystals, slab |
| `targa` | ice garden | spires | stepping stones, to it | runes, boulder, crystals |
| `targa` | hall of pillars | colonnade | paved way, past it | drum, slab, crystals |
| `trederra` | gun pit | sandbagged gun pit | boardwalk, to it | casings, crates, sandbags, posts |
| `trederra` | shell hole | crater | footpath, past it | rifle, lid, posts, ladder |
| `trederra` | dugout entrance | doorway on the rim | boardwalk, to it | sandbags, sign, crates, lantern |
| `trederra` | supply dump | stacked crates and barrels | wagon ruts, to it | cart, barrels, oildrum, shovel, crates, sacks |
| `trederra` | field graves | row of graves | footpath, to it | rifle, posts, shovel |
| `fortress` | garden shrine | platform with an altar | stepping stones, to it | lantern, boulder, puddle |
| `fortress` | gatehouse | doorway on the rim | paved way, to it | spear, brazier, posts |
| `fortress` | koi pond | pool | stepping stones, past it | lantern, boulder, planks |
| `fortress` | armoury | stacked crates and barrels | paved way, to it | posts, chest, lid, sword, spear |
| `fortress` | dojo floor | ruined building | paved way, to it | sword, spear, brazier, urn |
| `beast` | feeding pit | tentacle pit | vein or root, past it | bones, carcass, teeth |
| `beast` | the heart | great organ with veins | vein or root, to it | pustules, eggs, puddle |
| `beast` | swallowed wreck | wrecked vehicle | stream, past it | crate, bones, pustules |
| `beast` | brood nest | great nest | vein or root, to it | eggs, pustules |
| `beast` | jaw line | ruined wall | none | teeth, pustules, puddle |
| `frontier` | water stop | well | wagon ruts, past it | keg, posts, prints, barrel |
| `frontier` | broken wagon | broken wagon | wagon ruts, past it | wheel, crate, barrel, rifle |
| `frontier` | corral | fenced ring | footpath, to it | keg, sacks, posts, rope |
| `frontier` | storefront | doorway on the rim | boardwalk, past it | barrels, sacks, crates, sign, planks |
| `frontier` | prospector's camp | camp fire and bedrolls | footpath, to it | pick, lid, sacks, shovel |
| `graveyard` | fresh grave | row of graves | footpath, to it | shovel, coffin, lantern |
| `graveyard` | crypt door | doorway on the rim | paved way, to it | urn, posts, stub |
| `graveyard` | fenced plot | fenced ring | stepping stones, to it | headstone, posts, stump |
| `graveyard` | hanging tree | great stump | footpath, to it | coffin, rope, fairy |
| `graveyard` | robbed tomb | platform with an altar | footpath, to it | slab, bones, pot, spear |
| `forest` | fallen giant | fallen giant tree | footpath, past it | fairy, shrubs, bush |
| `forest` | woodcutters' clearing | camp fire and bedrolls | footpath, to it | axe, logpile, log, stump |
| `forest` | stream ford | stream with a crossing | stepping stones | shrubs, boulder, prints |
| `forest` | old shrine | ritual circle | stepping stones, to it | lid, fairy, shrubs |
| `forest` | bear den | doorway on the rim | footpath, to it | bones, crack, carcass |
| `dungeon` | cell door | doorway on the rim | paved way, to it | chain, keg, bones, lid |
| `dungeon` | pit trap | shaft with windlass | none | trapdoor, spear, bones, puddle |
| `dungeon` | torture chamber | platform with an altar | paved way, to it | brazier, chain, sword, grate |
| `dungeon` | treasure hoard | stacked crates and barrels | paved way, to it | coins, sword, lid, skull, chest, urn |
| `dungeon` | summoning circle | ritual circle | paved way, to it | brazier, stub, runes |
| `temple` | high altar | platform with an altar | paved way, to it | brazier, steps, urn |
| `temple` | fallen idol | plinth and fallen statue | paved way, to it | slab, coins, drum |
| `temple` | processional way | colonnade | paved way, past it | drum, brazier |
| `temple` | sacred pool | pool | stepping stones, to it | steps, stub, shrubs |
| `temple` | sealed vault | doorway on the rim | paved way, to it | slab, pick, carcass, runes |
| `coast` | shipwreck | wreck | footpath, to it | chest, anchor, barrel, rope |
| `coast` | jetty | doorway on the rim | boardwalk, to it | posts, rope, crates, anchor |
| `coast` | tide pool | pool | stream, to it | pebbles, shrubs, nest |
| `coast` | beach camp | camp fire and bedrolls | footpath, to it | timbers, posts, anchor, barrel, sacks |
| `coast` | whale bones | giant skeleton | none | shrubs, pebbles, posts |
| `ashveil` | buried transport | wrecked vehicle | wagon ruts, past it | wheel, crate, tank, rubble, bones |
| `ashveil` | pipeline break | machine | pipe run, past it | oildrum, puddle, wrench, cables, rubble |
| `ashveil` | scavengers' camp | camp fire and bedrolls | footpath, to it | crates, sacks, oildrum, rifle, wrench, timbers |
| `ashveil` | marker pylon | platform with a column | stepping stones, to it | sign, posts, cables, skull, bones |
| `ashveil` | dust-choked crater | crater | footpath, past it | rubble, slab, ribs, bones, skull, boulder |
| `blight` | spike garden | cluster of twisted thorns | footpath, to it | rubble, skull, bones, crack, pebbles |
| `blight` | bone altar | platform with an altar | paved way, to it | skull, bones, ribs, brazier, rubble |
| `blight` | boiling pool | pool | stepping stones, to it | pustules, puddle, bones, rubble, crack |
| `blight` | rune circle | cracked rune ring | stepping stones, to it | brazier, slab, skull, rubble, crack |
| `blight` | rift in the ground | rift torn in the ground | footpath, past it | crack, rubble, tentacle, bones, skull |
| `ferrum` | gear pit | crater | cables, to it | gear, rubble, wrench, oildrum, crack |
| `ferrum` | cable run | ruined wall | cables, past it | cables, grate, lid, oildrum, wrench |
| `ferrum` | vent stack | machine | pipe run, to it | vent, grate, tank, cables, lid |
| `ferrum` | fallen work-machine | wrecked vehicle | wagon ruts, to it | gear, wheel, wrench, cables, rubble, oildrum |
| `ferrum` | slag heap | spires | rail track, past it | cart, rubble, rocks, oildrum, puddle |
| `obelis` | tomb gate | doorway on the rim | paved way, to it | steps, slab, tiles, coins |
| `obelis` | fallen monolith | plinth and fallen statue | stepping stones, to it | slab, rubble, tiles, grate |
| `obelis` | pylon array | colonnade | paved way, past it | grate, cables, slab, crystals |
| `obelis` | sarcophagus field | row of graves | paved way, to it | slab, chest, tiles, coins |
| `obelis` | glyph plaza | platform with an altar | paved way, to it | tiles, slab, steps, grate |
| `sundered` | fallen cathedral wall | ruined wall | paved way, past it | rubble, drum, slab, stub, tiles |
| `sundered` | statue toppled in the square | plinth and fallen statue | paved way, to it | rubble, slab, tiles, drum, stub |
| `sundered` | shell crater in the street | crater | paved way, past it | rubble, slab, casings, tiles, stub |
| `sundered` | collapsed arcade | colonnade | paved way, past it | drum, rubble, slab, stub, tiles |
| `sundered` | barricaded doorway | doorway on the rim | paved way, to it | sandbags, crates, casings, beam, rifle, rubble |
| `thornwild` | root tangle | great stump | vein or root, past it | tentacle, skull, shrubs, bones, fairy |
| `thornwild` | maw flower | tentacle pit | footpath, to it | bones, skull, rifle, pustules, shrubs |
| `thornwild` | spore field | great nest | footpath, past it | pustules, eggs, prints, puddle, shrubs |
| `thornwild` | fungus ring | ritual circle | stepping stones, to it | bones, fairy, shrubs |
| `thornwild` | overgrown wreck | wrecked vehicle | footpath, to it | crates, rifle, tentacle, shrubs, bones, cables |
<!-- themes:end -->

### Adding or changing a theme

`bbb_kit.exe --job themes --out themes.json` writes every style's themes into one file. Each theme is
name, subject, path (`kind:to`, `kind:past` or `none`), then the objects as `where:what` with an optional `*count`
(the count is for a 60 mm base; bigger bases get more). Change or add what you like and keep the file beside
`bbb_kit.exe` as `themes.json`: the kit reads it at start and says what it took.

