# Generation field

The shared ground for world generation (P0 session 01, [#63](https://github.com/fbal98/reincarnated-as-a-horse/issues/63)). Every later module (grass and flowers, rocks, trees, biome rules, light) proves its work here first. Two adjoining 10 × 10 m patches sit 10 m ahead of the arena starts. A pale path crosses the join between them and climbs a low hill in the second patch. A terracotta circle in the first patch marks an area where nothing may be placed. The outer 1.5 m of the fixture fades to flat ground and meets the arena floor.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

[The seed 73 fixture with its marker layer](../../ValidationCaptures/GenerationField/field-preview.jpg)

*Blender render of `build/generation-field obj` by [`preview.py`](preview.py), with a box for a horse. Not an engine screenshot. Red markers belong to patch (0, 0), blue to patch (1, 0).*

## Files

| File | Role |
| --- | --- |
| [`Field.h`](../../Source/HorseGame/Features/GenerationField/Field.h) | The engine-independent field: samples, surfaces, placement candidates. Plain C++20. |
| [`GenerationField.cpp`](../../Source/HorseGame/Features/GenerationField/GenerationField.cpp) | The Unreal adapter. Builds the ground and its collision from the same triangles. |
| [`FieldMarkers.cpp`](../../Source/HorseGame/Features/GenerationField/FieldMarkers.cpp) | The example caller: a separate opt-in layer that reads the field and stands disposable cubes on it. |
| [`GenerationFieldProbe.cpp`](../../Source/HorseGame/Features/GenerationField/GenerationFieldProbe.cpp) | Two riders gallop out and back across the join. |
| `tests.cpp`, `main.cpp` | Offline tests and a command-line sampler. |

## Coordinates

- **Units** are centimetres, the same as Unreal units.
- **Axes** are Unreal world axes: +X forward, +Y right, +Z up. Every height is a world Z.
- **Origin.** `Layout::originX/originY` is the world position of the minimum corner of patch (0, 0), by default (1000, 100). Patch (i, j) covers `[originX + i·patchSize, originX + (i+1)·patchSize)` on X and the same on Y. Indices may be negative.
- **Bounds.** `sample()` answers anywhere, including beyond a tile edge. The built fixture is `patchesX × patchesY` patches. Outside it the ground is flat at `baseZ`, 2 cm above the arena floor.
- **Lattice.** Mesh corners sit at `originX + i·cell` for integer `i`, 50 cm apart. Both sides of a shared edge compute it from the same integers, so neighbours match bit for bit in any build order.
- **Version.** `kVersion` is mixed into every random stream. Bump it with any formula change.
- **Determinism.** Peers build from the replicated seed, and every platform builds the same bits. `DetMath.h` (`genfield::dm`) supplies `sin`, `cos`, `atan2`, `exp`, `log`, `log2`, `log1p`, `pow` and `hypot` from IEEE basic operations only, within a few ulps of the C library. `GENFIELD_EXACT_BEGIN`/`END` stop the compiler from fusing `a*b + c` into an FMA inside any header that decides placement; without them, `-march=native -ffp-contract=fast` changes the seed 73 checksum (`2f6fa21c62932e26` against `ed5e358c47bfd223`), and with them it doesn't. World-generation headers use `dm::` instead of `std::` for these functions. `dm::goldenHash()` is pinned in `kGoldenHash`; the offline tests and the engine test `HorseGame.GenerationField.DetMathGolden` fail on any platform that rounds differently. The Planet simulation is not converted yet.

The defaults keep the fixture clear of the fixed rail at the origin, so `RailFixture` can run alongside. Change any dimension in `genfield::Layout`. The server reads `-FieldSeed=73`, `-FieldPreset=Hill|Flat` and `-FieldPatches=2x1`, and replicates them. Every peer builds the same ground locally. A caller that spawns the field itself can pass its own `genfield::Layout` to `AGenerationField::Configure`; any layout other than the default replicates once with the seed.

## Sample the field

```cpp
#include "Features/GenerationField/GenerationField.h"

// From any feature, on any peer, once the field exists.
if (AGenerationField* Field = AGenerationField::Find(GetWorld()))
    Field->WhenBuilt([](AGenerationField& Built) {
        const genfield::Field& F = Built.Definition();
        const genfield::Sample S = genfield::sample(F, 1500, 600); // height, normal, soil, wetness, path, exclusion
        const double Z = genfield::surfaceHeight(F, 1500, 600);    // the built facet a hoof stands on

        // One layer's candidates for one patch. The id is stable: seed, version, layer, world cell.
        const genfield::Layer Flowers{genfield::layerId("Flowers"), 40};
        for (const genfield::Candidate& C : genfield::candidates(F, Flowers, {1, 0}).items)
        {
            genfield::Random Choices{C.id}; // This candidate's own rotation, scale and variant.
            // Place something at (C.x, C.y, C.z). C.at holds the sample there.
        }
    });
```

Rules for callers:

- **Pick your own layer name.** `layerId("Rocks")` gives each module its own random stream, so adding flowers cannot move a rock. No registry is needed.
- **Ask per patch.** Each candidate belongs to exactly one patch, the one that contains it. Building patches in any order yields every candidate once.
- **Read; don't mutate.** `Field.h` never touches a world. Spawn your own actors on the peers that need them, as `AFieldMarkers` does. Placement already rejects the path (`maxPath`), the keep-out area (`maxExclusion`) and steep faces (`minNz`). Tune these in `Layer`.
- **Stand on `surfaceHeight`, not `sample().height`.** The first is the built facet and the collision. The second is the smooth field, up to 3 cm away inside a cell.
- **Colour from samples.** `surfaceColour(sample, faceNz)` turns soil, wetness, slope, path and exclusion into Pine Valley `Paint` vertex colours.

## Commands

Offline: build the tests and the sampler, sweep 200 seeds and compare two processes. No engine is needed.

```sh
./Tools/GenerationField/build.sh
build/generation-field sample 2500 600          # one sample at world X, Y
build/generation-field checksum --seed 74       # surface digest and marker count
build/generation-field obj build/field.obj      # surface and markers for Blender
```

In the engine, after `./Tools/server.sh build-cold`:

```sh
./Tools/test-unit.sh HorseGame.GenerationField
./Tools/test-server.sh GenerationField GenerationFieldProbe
./Tools/GenerationField/test-session.sh          # two probe riders, a late joiner, one checksum
```

Play it. Start the server, then join once per rider. Gallop along the path, across the join and up the hill.

```sh
./Tools/server.sh run -PastureFeatures=GenerationField,FieldMarkers -FieldSeed=73
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=GenerationField,FieldMarkers
```

Capture the [rendered gameplay check](../../docs/contributing.md#rendered-gameplay-check). Start the rendered client after the server is listening and the headless client after the rendered client has loaded. Both probe horses ride the busiest view: across the join, over the hill, past the markers and back.

```sh
PORT=17778 ./Tools/server.sh run -PastureFeatures=GenerationField,FieldMarkers,GenerationFieldProbe
./Tools/server.sh join 127.0.0.1:17778 -PastureFeatures=GenerationField,FieldMarkers,GenerationFieldProbe -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -NoVSync -ExecCmds="t.MaxFPS 240" -csvCaptureFrames=7500 -ExitAfterCsvProfiling -stdout
./Tools/server.sh join 127.0.0.1:17778 -PastureFeatures=GenerationField,FieldMarkers,GenerationFieldProbe -nullrhi -ExecCmds="t.MaxFPS 60" -stdout
```

The fixture adds two procedural mesh sections of 800 triangles each, and two instanced draws of about 290 cubes. Neither ticks after it is built.

## Not here yet

There is no streaming manager, planet dependency or new global registry. Those belong to [#71](https://github.com/fbal98/reincarnated-as-a-horse/issues/71) and [#72](https://github.com/fbal98/reincarnated-as-a-horse/issues/72). The fixture is built in code inside the default arena, not saved as a `.umap`, so it needs no editor import and stays identical on every peer. Asset sessions [#64](https://github.com/fbal98/reincarnated-as-a-horse/issues/64), [#65](https://github.com/fbal98/reincarnated-as-a-horse/issues/65), [#66](https://github.com/fbal98/reincarnated-as-a-horse/issues/66) and [#69](https://github.com/fbal98/reincarnated-as-a-horse/issues/69) start from the sample call above.
