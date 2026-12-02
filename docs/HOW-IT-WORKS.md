# Balderding's Ballin Base Kit: how it works

Back to the [README](../README.md).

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
