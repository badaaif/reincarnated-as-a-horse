# Planet ground

Generation-field patches sampled from the Planet experiment (P0 session 08, [#71](https://github.com/fbal98/reincarnated-as-a-horse/issues/71), sampling half). `planetground::place` gives a `genfield::Field` whose ground comes from an immutable simulation snapshot. The surfaces, colours and placement candidates that callers already use on the [test fixture](../GenerationField/README.md) work unchanged.

![The fixed fixture beside two planet patches](planet-preview.jpg)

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
  - `soil` maps cell soil 0.5–1 to 0–1.
  - `wetness` comes from mean rain (0.45 counts as wet) and groundwater.
  - `exclusion` is 1 below sea level, so nothing is placed in the sea.
  - `path` is 0 until trails exist.
  - Each weight has a little fine noise.
- **Identity.** Candidate ids use world cells, which are face coordinates, so they belong to the surface. Height and weights may change between snapshots. `x`, `y` and `id` don't.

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

## Commands

```sh
./Tools/PlanetGround/build.sh                       # offline tests and the readout tool
build/planet-ground sample                          # readout at the temperate anchor
build/planet-ground sample --seed 73 --step 300 --at 0 0.25 -0.1 159250000 -63710000
build/planet-ground obj build/planet-preview.obj
blender -b --python Tools/PlanetGround/preview.py -- build/planet-preview.obj Tools/PlanetGround/planet-preview.jpg
./Tools/Planet/build.sh                             # the standalone planet checks still pass
```

The tests check:
- a shared patch edge in both build orders, and common points at 50 cm and 25 cm resolution, both exact;
- a cube-face edge (face 0 at u = 1 against face 1 at v = 1): heights and weights are identical, and the 3D surface gradient differs by under 5 × 10⁻⁴ (8 × 10⁻⁵ measured; the limit comes from the 10 cm finite differences);
- reverse rebuilds and no change to the world;
- that another location or seed changes the ground;
- a later snapshot (step 300): all 409 markers keep their id and position, so an edit record keyed by id still applies;
- that invalid snapshots, anchors and radii fail with a reason.

## Not here yet

- **The biome presets from #68.** Both inputs are shown with the marker layer.
- **An Unreal readout.** Planet patches sit at world coordinates up to 6 × 10⁸ cm, so the game will need a rebased origin before it builds them.
- **Whole-region entry and streaming.** These belong to #27 and #72.
