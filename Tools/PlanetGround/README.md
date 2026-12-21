# Planet ground

Generation-field patches sampled from the Planet experiment (P0 session 08, [#71](https://github.com/fbal98/reincarnated-as-a-horse/issues/71)). `planetground::place` gives a `genfield::Field` whose ground comes from an immutable simulation snapshot. The surfaces, colours and placement candidates that callers already use on the [test fixture](../GenerationField/README.md) work unchanged.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

[The fixed fixture beside two planet patches](../../ValidationCaptures/PlanetGround/planet-preview.jpg)

[Alpine meadow on the fixed field and on planet ground](../../ValidationCaptures/PlanetGround/planet-meadow.jpg)

*The same `biome::alpineMeadow()` recipe from the same camera. Left, the fixed field. Right, planet ground at the temperate site, framed onto the arena. The planet site is wetter than the fixture, so its grass is denser. Blender renders made with [`../BiomeRecipes/preview.py`](../BiomeRecipes/preview.py) and stand-in shapes, not engine screenshots.*

*Left, the generation field's fixed fixture. Right, two patches at the temperate site seed 73 picks at step 240 (face 2, 116 m, 9.9 °C), both with the same marker layer. This is a Blender render made by [`preview.py`](preview.py), not an engine screenshot.*

## Coordinates and mapping

- **Snapshot.** A `planet::World` at one step, shared and never ticked or edited by sampling. Edits already applied to that world (such as a bridge) are part of it.
- **Surface coordinates.** A cube face (0–5) and face coordinates `u, v` in [−1, 1], mapped to the sphere by `planet::cube`. A point keeps them whichever patch, anchor or snapshot samples it.
- **Units and axes.**
  - World X = `u · S` and world Y = `v · S`, in centimetres, with `S` = the planet radius in centimetres (default 6,371 km). One world centimetre is one real centimetre at the face centre.
  - The stretch grows towards the face edges. Across the edge it is about 2.8× at a corner, so patches far from a face centre are compressed in real distance.
  - +X follows `u`, +Y follows `v` and +Z points away from the planet. Unreal is left-handed, so faces appear mirrored compared with the simulation's right-handed frame.
- **Patches.** These are the field's 10 m patches on the face lattice. `place` snaps patch (0, 0) to the whole patch containing the anchor and keeps every patch on the anchor's face. Anchors in the same patch give the same field.
- **Height.** World Z = `baseZ + elevation · 100 · reliefScale + fine relief`.
  - Elevation is the simulation's interpolated cell height in metres, with sea level at 0.
  - Fine relief is value noise on the sphere itself, with wavelengths of 6 m and 1.8 m. It is continuous across cube-face edges. Its amplitude is 40–100 cm, rising with elevation and falling up to 40% on deep sediment.
- **Weights.**
  - `soil` = cell soil × sediment / (sediment + 300 m). Cell soil saturates near 1 on most land, so the sediment depth carries the variation. On seed 73, land cells range from about 0.25 (10th percentile) to 0.8 (90th).
  - `wetness` = ½ · mean rain / 0.1 + ½ · groundwater / 0.4. Both divisors are the 90th percentile of land cells on seed 73.
  - `exclusion` is 1 below sea level, so nothing is placed in the sea.
  - `path` is 0 until trails exist.
  - Each weight has a little fine noise.
- **Vegetation.** Biome recipes (#68) read these weights like any field's. Wetness raises grass, flowers and reeds; thin soil thins grass and flowers by the preset's `soilAffinity`. Elevation and temperature choose the site (`temperate()`), not the recipe.
- **Identity.** Candidate ids use world cells, which are face coordinates, so they belong to the surface. Height and weights change between snapshots as the world erodes and its climate moves. `x`, `y` and `id` don't.
- **Sea.** `place()` refuses a region that is mostly sea and names the share. A shore is allowed; its wet part has exclusion 1.
- **Arena framing.** `toArena()` moves a placed field onto the arena's layout for the Unreal preview, because planet coordinates reach 6 × 10⁸ cm.
  - Heights and weights stay the planet's. The lowest point of the fixture sits at the arena's `baseZ`, and the relief fades to `baseZ` at the rim (the fixture's `runout`), so a horse can ride on and off.
  - The fixture's pale path and keep-out are added, and the relief is flattened by 75% on the path, as on the Hill fixture.
  - Placement ids use arena coordinates and a seed salted by the face and planet patch. They are stable for one anchor but are not shared with neighbouring anchors. Travel between anchors needs a floating origin, which belongs to #72 and #27.

## Use it

```cpp
#include "Features/PlanetGround/PlanetGround.h"

const planetground::Snapshot Snap = planetground::simulate(73, 4, 240);   // seed, depth, step
const planetground::Placed Placed = planetground::place(Snap, planetground::temperate(Snap));
if (!Placed.ok()) { /* Placed.error says why */ }
const genfield::Field& Field = Placed.field;                             // as on the test fixture
const genfield::Surface Ground = genfield::build(Field, genfield::fixtureRegion(Field));
for (const auto& C : genfield::candidates(Field, {genfield::layerId("Flowers"), 40}, {1, 0}).items)
    ; // stable ids tied to the planet surface
```

Plan a biome on planet ground exactly as on the fixture:

```cpp
#include "Features/BiomeRecipes/BiomeRecipes.h"

const auto Plans = biome::planArea(Field, biome::single(biome::alpineMeadow()), {0, 0}, {1, 0});
```

## In the game

`-PastureFeatures=GenerationField,PlanetGround` on the server and every client replaces the generation field's ground with planet ground framed onto the arena. Every layer that reads the field, such as markers, cover and biome recipes, follows without changes.

- **Server flags:** `-PlanetSeed=73 -PlanetDepth=4 -PlanetStep=240 -PlanetAnchor=face,u,v`. Without `-PlanetAnchor` the server uses `temperate()`. It checks the anchor with the `-FieldPatches` count, refuses one in the sea and falls back to the temperate one. If the temperate anchor cannot be placed either, it logs an error and every peer keeps the test ground. The field checks again with its real patch count when it builds.
- **Replication:** the server replicates the seed, depth, step and resolved anchor once (`COND_InitialOnly`). It also replicates the digest of the world it simulated. The server simulates once at startup, before the actor replicates, because the anchor and digest go out in the first bunch. Clients simulate on a background task (about 250 ms at depth 4) and install on the game thread when it finishes, so a late joiner does not freeze. The field waits for it through `UGenerationFieldFeature::SetSource`, a small shared hook.
- **Desync:** the simulation uses `sin`, `pow` and `log` over hundreds of chaotic ticks, so a client on another platform or C runtime can reach a different world. A client whose digest differs from the server's logs `PlanetGround desync` and refuses the planet ground. Its field stays unbuilt, so its horse stands on the arena floor that planet ground rests on, instead of on test ground that differs everywhere. Keep server and clients on one platform until the simulation is deterministic.
- **Logs:** each peer logs `PlanetGround snapshot … world <digest>` and a readout at the field centre. The field logs its checksum as before.
- **Readout:** the console command `PlanetGround.Readout [X Y]` logs what the simulation says under your horse: face, u, v, cell, elevation, temperature, rain, soil, groundwater, sediment, fine relief and the field's weights.
- **Session test:** `Tools/PlanetGround/test-session.sh` runs a host, two clients and a late joiner. All four must report the same world digest and field checksum, and the clients the same marker count.
- **Engine tests:** `HorseGame.PlanetGround.*`. Peers agree on the same snapshot, the arena framing meets the floor, and bad input is refused.

## Commands

```sh
./Tools/PlanetGround/build.sh                       # offline tests and the readout tool
build/planet-ground sample                          # readout at the temperate anchor
build/planet-ground sample --seed 73 --step 300 --at 0 0.25 -0.1 159250000 -63710000
build/planet-ground obj build/planet-preview.obj
blender -b --python Tools/PlanetGround/preview.py -- build/planet-preview.obj build/planet-preview.jpg
build/planet-ground biome                           # alpine meadow counts per layer: fixed, planet, arena
build/planet-ground biome PineForest --step 300
# The two-panel meadow preview, from the repository root:
for g in fixed arena; do build/planet-ground field-obj $g $PWD/build/$g.obj; build/planet-ground biome-csv $g > build/$g.csv
  blender -b -P Tools/BiomeRecipes/preview.py -- $PWD/build/$g.obj $PWD/build/$g.csv $PWD/build/$g.jpg; done
magick build/fixed.jpg build/arena.jpg +append -quality 82 build/planet-meadow.jpg
./Tools/Planet/build.sh                             # the standalone planet checks still pass
```

The tests check:
- **Shared patch edge:** exact in both build orders, and the common points at 50 cm and 25 cm resolution match exactly.
- **Cube-face edge** (face 0 at u = 1 against face 1 at v = 1, on seed 75's coast because seed 73 has only sea there):
  - Heights and weights are identical.
  - The 3D surface gradient differs by under 5 × 10⁻⁴ (4 × 10⁻⁵ measured; the limit comes from the 10 cm finite differences).
  - Face 0 at 25 cm against face 1 at 50 cm agrees at the common points within 10⁻⁶ cm (0 measured).
  - A wide request anchored on the edge stays on its own face.
- **Determinism:** reverse rebuilds match, and the world is not changed.
- **Variation:** another location or seed changes the ground.
- **Later snapshot** (step 300): all 409 markers keep their id and position.
- **Same preset, both inputs:** `alpineMeadow()` plans on the fixed field and on the planet, with counts per layer printed.
  - The planet plan is identical in reverse patch order and changes with location and seed.
  - Same heights with fixed weights isolate the planet's weights. Wet against dry gives 2.3× the grass, and thin soil against neutral gives 0.83×.
  - Solids that two weightings share never move, and none stands in the sea.
- **Snapshot change with an edit:** at step 300 wetness moves (0.84 to 0.89 at the field centre), but every solid kept from step 240 keeps its id and position. A rock removed by an in-memory edit at step 240 is matched again at step 300.
- **Arena framing:**
  - It never dips below `baseZ` and meets it exactly at the rim.
  - It reads the planet's own weights.
  - Its checksum is stable, and its seed changes with the anchor.
- **Invalid input fails with a reason:** a deep-sea anchor, missing snapshots, bad anchors and bad radii.

Seed 73 at step 240, temperate site, 2 × 1 patches:

| Recipe | Input | Trees | Rocks | Deadwood | Understory | Stones | Grass | Flowers |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Alpine meadow | Fixed field | 2 | 0 | 1 | 17 | 60 | 1,557 | 173 |
| Alpine meadow | Planet | 1 | 3 | 0 | 32 | 57 | 2,416 | 167 |
| Alpine meadow | Arena framing | 0 | 2 | 0 | 21 | 42 | 1,786 | 208 |
| Pine forest | Planet | 0 | 2 | 3 | 60 | 19 | 1,724 | 7 |
| Dry grassland | Planet | 1 | 2 | 0 | 24 | 208 | 807 | 4 |

## Limits

- **Snapshot cost:** the server simulates on the game thread at startup and clients on a background task (about 250 ms at depth 4, 1.7 s at depth 5). The 80 FPS check has not run.
- **Tree trunks** keep clear of the fixture's path line even on raw planet patches, because the woodland planner reads the layout's path geometry directly. The arena framing draws that path, so it matches there.
- **Sea threshold:** a region is refused when more than half of its samples are below sea level. Shores with less water are kept.
- **Whole-region entry and streaming** belong to #27 and #72.
