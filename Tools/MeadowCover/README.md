# Meadow cover

Grass and wildflowers for the generation field (P0 session 02, [#64](https://github.com/fbal98/reincarnated-as-a-horse/issues/64)). Ride from sparse, dry grass into a lush patch with drifts of white and yellow flowers. The track stays clear, the shoulders thin out and nothing grows in the keep-out circle.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

| Lush | Dry |
| --- | --- |
| [Lush preset](../../ValidationCaptures/MeadowCover/meadow-lush.jpg) | [Dry preset](../../ValidationCaptures/MeadowCover/meadow-dry.jpg) |

*Blender renders of the planned instances on seed 73, made by `clumps.py preview`, with a box for a horse. They are not engine screenshots. The ground keeps its lush colour in both, because biome rules ([#68](https://github.com/fbal98/reincarnated-as-a-horse/issues/68)) will tint it.*

## Files

| File | Role |
| --- | --- |
| [`MeadowCover.h`](../../Source/HorseGame/Features/MeadowCover/MeadowCover.h) | The planner: a preset and one patch in, batched instances out. Plain C++20 on top of [`Field.h`](../../Source/HorseGame/Features/GenerationField/Field.h). |
| [`MeadowCoverActor.cpp`](../../Source/HorseGame/Features/MeadowCover/MeadowCoverActor.cpp) | The Unreal adapter. One instanced batch per clump, the wind and hoof input, and the mesh choice. |
| `clumps.py` | The six clumps, adapted from Pine Valley's tuft and flowers. Grass comes in lush and dry colourings of the same blades. It also renders previews. |
| `import_clumps.py` | Imports the ten FBX files into `/Game/Features/MeadowCover` with Pine Valley's Breeze material. |
| `tests.cpp`, `main.cpp` | Offline tests, and a CSV writer for previews. |

## Use it from another layer

```cpp
#include "Features/MeadowCover/MeadowCover.h"

const meadow::PatchCover Cover = meadow::plan(Field.Definition(), meadow::dry(), {1, 0});
for (int32 K = 0; K < meadow::ClumpCount; ++K)
    for (const meadow::Instance& I : Cover.clumps[K])
        ; // I.x, I.y, I.z (on the built surface), I.yaw, I.scale, I.id (the field candidate id)
```

- **Presets.** Start from `meadow::lush()` or `meadow::dry()` and adjust spacing, density, moisture response, drift size, clump mix or scale. `flowers = false` removes the flowers and leaves every grass instance where it was. Grass and flowers draw from separate field layers.
- **Rules.** Density rises with wetness and falls on steep faces. Grass thins across the path shoulder and stops at path weight 0.55. Flowers stop at 0.3. Nothing grows where the field's exclusion is above zero.
- **Private parts.** Which blades make a clump, and which mesh draws it, belong to `clumps.py` and `MeadowCoverArt::MeshPath`.

## Commands

Offline: the tests, the CSV writer and the previews. No engine is needed.

```sh
./Tools/GenerationField/build.sh && ./Tools/MeadowCover/build.sh
build/generation-field obj build/field.obj
build/meadow-cover csv build/meadow-lush.csv
build/meadow-cover csv build/meadow-dry.csv --preset dry
blender -b -P Tools/MeadowCover/clumps.py -- preview build/field.obj build/meadow-lush.csv build/meadow-lush.jpg
blender -b -P Tools/MeadowCover/clumps.py -- preview build/field.obj build/meadow-dry.csv build/meadow-dry.jpg dry
```

Import the clumps. Close the editor first.

```sh
blender -b --python-exit-code 1 -P Tools/MeadowCover/clumps.py
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" \
  -run=pythonscript -script="$PWD/Tools/MeadowCover/import_clumps.py" -nullrhi -unattended -nosound \
  -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

Until the clumps are imported, the adapter draws all grass with Pine Valley's `Tuft` and skips flowers. Its log line reports which meshes it used.

In the engine:

```sh
./Tools/test-unit.sh HorseGame.MeadowCover
./Tools/server.sh run -PastureFeatures=GenerationField,MeadowCover
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=GenerationField,MeadowCover -MeadowPreset=Dry
```

`-MeadowPreset=Lush|Dry` and `-MeadowFlowers=0` are cosmetic, and each client reads its own. For the [rendered gameplay check](../../docs/contributing.md#rendered-gameplay-check), use the generation field's capture commands with `MeadowCover` added on every process, and compare against the same run without it.

## Budget

On seed 73 the two patches hold 2,150 lush instances (1,851 grass, 299 flowers) or 701 dry. Each grass clump has 10–26 faces, and each flower clump has 63. That is about 47,000 triangles in six batches. Clumps cast no shadows, have no collision, stop swaying beyond 30 m and fade out from 26 m to 42 m, like Pine Valley's tufts. Nothing ticks except the wind input.
