# Floor-detail rules (floorkit, v4)

Worked out over three reviews: composition and flow, FDM printability, realism and material logic.

## What counts as floor
1. Floor detail is anything cut into, laid flat in, or worn into the ground. For example: paving, cracks, channels, grates, hatches, inlays, pools, ruts, rails, and roots, cables or chains lying flat.
2. Nothing stands up off the base. Crates, statues, trees and standing rocks are bbb_kit's objects.

## Printing (FDM, Bambu P1S, 0.4 mm nozzle, no supports)
3. Grooves are at least 0.5 mm wide and at least 0.25 mm deep, and never deeper than 0.8 times their width.
4. Cracks are cut as a V with a flat floor (40% of the width), so they stay open instead of closing to a knife edge.
5. Stone and tile joints are at least 0.45 mm wide, 0.25 mm deep or more, and never deeper than 0.8 times their width.
6. Raised parts are at least 0.9 mm across and 0.2 mm tall. Pits are at least 1.2 mm across; a smaller one is enlarged.
7. A print check runs on every base before meshing:
   - it fills any groove narrower than 0.4 mm,
   - it smooths away any raised part thinner than 0.8 mm,
   - at a low style strength it keeps cut detail at least 0.2 mm deep.
8. Style strength (0.25–2.5) scales heights. There is no height cap on the main feature.

## Where detail can go
9. Only on open ground: never on water, object tops or walls. It keeps 0.6 mm clear of walls, object feet, water and the rim.
10. Details don't overlap. Each claims its space.
11. A detail that can't find room tries smaller (down to 40%). If it still won't fit, another detail stands in, picked per base.

## What each base gets
12. **Ground character** (where the style has one: cracked mud, hive ridges, weld seams): in patches over 25–35% of the ground, fading in over 1 mm. Never wall to wall.
13. **One main feature**: a path, plaza, pool, trench or big inlay (a detail covering at least 80 mm² of a 30 mm base). It sits off-centre, 0.3–0.65 of the radius out, clear of the middle where the miniature stands.
14. **Supporting details**, by base size:

| Base size | Supporting details |
|---|---|
| 25 mm | 1 |
| 30–70 mm | 1–2 |
| 70–110 mm | 2–3 |
| bigger | 3–4 |

15. Supporting details go around the main feature, in a ring from 1.5 mm out to 7 mm (or 0.4 of the radius, whichever is bigger).
16. On bases of 40 mm and up, the last supporting detail is a quieter echo on the opposite side, 0.5–0.8 of the radius out.
17. On bases under 60 mm, supporting details stay low (±0.9 mm), so only one feature is loud.
18. **Bare ground:** a base stops adding supporting details at 55% coverage. Only bases of 80 mm and up get extra details when they're under 15%.
19. Every detail comes from the base's own style (42–46 each), and none appears twice on one base.

## The ground (new in v4)
A. **Every base has its style's ground over all its open floor**, laid last, around the details. Examples: rock with fracture lines and chips in a mine, mud with ridges and bubbles in a swamp, flagstones in a dungeon, deck plates on a ship, leaf litter and twigs in a forest, turf with tussocks on a highland.
B. Many styles have two grounds in big zones with a broken edge between them: a dungeon's flagstones give way to rubble and soil, an urban street's cobbles to dirt, a ship's deck to hive resin.
C. The ground fades into each detail over 0.6 mm. Smooth ground-like detail surfaces take the style's natural ground too: shelves, banks, terraces, dips, hummocks, flesh. Paths and trails take half. Water, acid, lava, ice, metal, stone, wood and carving stay smooth.
D. When a detail already lays a floor (paving, tatami, a tile panel), part-paved styles keep plain natural ground around it, so a base never has two pavings competing. Always-paved styles (dungeon, temple, urban, sundered, corridor, ferrum, infestation) keep their paving.
E. Ground relief is quieter than the details. Grains are 1.0–2.6 mm across and 0.2–0.5 mm tall, facet steps are at most 0.06 mm (0.18 mm on rock), and cut lines follow the groove rules above.

## Making sense
20. **One axis per base.** Paths, paving, plates, grates, lids, slabs and inlays line up with it: along it, square to it, or (sometimes) at 45°, within ±8°.
21. **One downhill side per base.** Pools, puddles, sumps, wallows and seeps go there.
22. Wear (prints, ruts, tracks, worn dips) and growth (moss, roots, litter, fungus) hug the main feature's edge (0.5–2.5 mm).
23. One ring or circle per base: no second rune circle, ring setts, fire ring or spiral beside the first.
24a. **No step under the miniature.** A step, ledge, terrace or shelf edge sits in the outer part of the base, at least half the radius out from the centre. Ledges are at most 0.8 mm high. Steps are at most 0.45 mm each, with no more than two on bases under 40 mm.
24b. Steps and ledges show what they're made of: board steps have planks, metal steps have tread plate, and stone ledges have blocks.
24. A line that stops inside the base tapers out over its last 1.4 mm: grooves down to 0.5 mm, roots down to 0.95 mm. Lines that run off the rim don't taper.

## Paving
25. A paved area comes as an island, a path across the base, or an area from the rim. It uses one of 32 laying patterns.
26. Its edges break up into the ground:
    - stones go missing or sink and tilt,
    - soil washes over the joints in a ragged line,
    - a 1 mm soil shoulder replaces the hard step,
    - broken pieces lie scattered outside.
    Metal sheets (perforated, corrugated, tread plate) keep clean edges.

## No repeats
27. Within one set, every base number gets a different combination: the n-th entry of a keyed shuffle of all the style's combinations. No state is shared between threads.
28. Seeds come from the run's salt, the base's name and the attempt, so every run and every retry is new.

## Mesh
29. Runs after bbb_kit's mesh and before grain.
30. The surface is split only where the height bends.
31. Points on walls, rims and object feet never move; the detail fades in over 0.3 mm from them.
32. The mesh stays closed.

## Settings
`floor_detail`, `floor_detail_count` (0 = by size), `floor_detail_margin_mm` (0.6).

## Proposed by the reviewers but not built yet
- Water following the host's real slope. The downhill side is random for now, because the host doesn't pass its terrain heights.
- Pairing tables: a drain at the end of a gutter, prints leading from a doorstep, ruts parallel to a path.
- Repair patches in paving: a patch relaid in a different pattern with wider joints.
- Edge debris weighted toward corners and the downhill side.
- Wear increasing toward one end of a path.
- Plate-grid snapping for hatches on metal decks.
- Snapping heights to the slicer's layer grid.
