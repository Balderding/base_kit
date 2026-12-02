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
| `bbb_kit.exe --job build mine --count 10 --size 60` | The same kit without the window: ten 60 mm mine bases, one JSON line per step on its output. See [3. Build bases](docs/GUIDE.md#3-build-bases) |

## Which version this is

The kit's version number is in the file `VERSION`. The newest
version is always the one marked **Latest** on the [Releases page](https://github.com/Balderding/base_kit/releases):
download `bbb_kit_<version>.zip` there and unzip it anywhere. If the number in your `VERSION` file is lower than
the one on that page, yours is an older one. (`bbb_kit.exe --tool release` makes the zip.)

## Download and run

Download `bbb_kit_<version>.zip` from the [Releases page](https://github.com/Balderding/base_kit/releases), unzip it
anywhere and start `bbb_kit.exe`. Windows 10 or 11; nothing else is needed. How to use the window and the command
line is in the [guide](docs/GUIDE.md).

## Pictures

![Eight graveyard designs, five of them picked](docs/ui_1_picked.png)

![Building: two of five done](docs/ui_2_building.png)

![Five built and checked](docs/ui_3_built.png)

![The help page](docs/ui_4_help.png)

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
("tunnel mouth", "boat landing", "robbed tomb"...), 125 in all; see [Scenes and themes](docs/HOW-IT-WORKS.md#scenes-and-themes). 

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

## More

- [The guide](docs/GUIDE.md): the window, building bases, base sizes, what you get, the checks, `settings.json`,
  if something goes wrong, the files.
- [How it works](docs/HOW-IT-WORKS.md): how the builder works, magnet pockets, oval bases, scenes and themes, the
  table of every theme, adding a theme.
- [What is new](docs/CHANGES.md): the notes for every release, newest first.
- [Third-party notices](THIRD_PARTY_NOTICES.md).
