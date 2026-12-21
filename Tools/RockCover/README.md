# Rock cover

Stones for the generation field (P0 session 03, [#65](https://github.com/fbal98/reincarnated-as-a-horse/issues/65)). Gallop over scattered pebbles on the track, turn around a split boulder that is clearly solid, and follow a shelf along the hill.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

| Along the track | A ledge and the passing line |
| --- | --- |
| [Gameplay-like view of seed 73](../../ValidationCaptures/RockCover/rocks-track.jpg) | [The ledge on the hill beside the track](../../ValidationCaptures/RockCover/rocks-ledge.jpg) |

*These are Blender renders of the seed 73 plan made by `rocks.py preview`, with a box for a horse. They are not engine screenshots.*

## Files

| File | Role |
| --- | --- |
| [`RockCover.h`](../../Source/HorseGame/Features/RockCover/RockCover.h) | The planner: a preset and one patch in, placed stones with footprints and collision classes out. Plain C++20 on top of [`Field.h`](../../Source/HorseGame/Features/GenerationField/Field.h). |
| [`RockCoverActor.cpp`](../../Source/HorseGame/Features/RockCover/RockCoverActor.cpp) | The Unreal adapter, the footprint collision and `RockCoverProbe`. |
| `rocks.py` | 48 faceted meshes in Blender: five shapes, fresh or worn, three minerals, and moss on the large shapes. It also renders the previews. |
| `import_rocks.py` | Imports them into `/Game/Features/RockCover` with Pine Valley's Paint material. |
| `tests.cpp`, `main.cpp` | Offline tests, and a CSV writer for previews. |

## Shapes

| Shape | Modelled size (cm) | Collision | Rules |
| --- | --- | --- | --- |
| Pebble | 10 × 10 × 6 | Decorative | Anywhere except the keep-out, including the track. |
| Cobble | 30 × 30 × 18 | Decorative | Off the middle of the track. |
| Worn slab | 100 × 70 × 15 | Decorative, low enough to step over | Its whole footprint stays off the track and out of the keep-out. |
| Split boulder | 150 × 150 × 110 | Solid sphere | Its whole footprint, grown by `clearance`, stays off the track and keep-out and outside the `protect` circles. |
| Ledge | 300 × 100 × 70 | Solid box | Only on slopes. The long side follows the contour. It slides up to 1.6 m away from the track to find room. |

## Use it from another layer

```cpp
#include "Features/RockCover/RockCover.h"

rocks::Preset Bank = rocks::bank();               // or rocks::meadow(), then adjust
Bank.protect.push_back({StartX, StartY, 300});    // keep a start or landing clear of solid stones
const rocks::PatchStones Stones = rocks::plan(Field.Definition(), Bank, {1, 0});
for (const rocks::Stone& S : Stones.stones)
{
    // S.x, S.y, S.z: base centre, embedded below the lowest ground under the footprint
    // S.yaw, S.scale: fit the mesh modelled at rocks::kModelled[S.shape] to the footprint
    // S.collision: Solid or Decorative; S.footprint: what blocks
    // S.mineral, S.worn, S.mossy: looks only
}
```

A footprint example: the seed 73 ledge has `{box: true, halfLength: 167, halfWidth: 51, yaw: -12, height: 81}`. Its collision is a box with those half extents, centred 40 cm above its base and turned by its yaw.

- **Stable.** Each stone's id and transform come from its anchor in a coarse `RockAnchors` layer. Each stone belongs to the patch that contains it. A cluster that crosses a patch edge is split between the patches, and no stone is placed twice or moved, whatever order the patches are built in. When two large pieces overlap, the lower id wins. The decision depends only on the neighbouring anchors.
- **Visuals don't move bodies.** Mineral, weathering and moss come from their own random stream and a regional noise. Changing them leaves every footprint where it is.
- **Gravel gathers.** Cobbles and pebbles cluster around their anchor and do not spawn inside a solid stone.

## Commands

Offline: tests, CSV and previews. No engine is needed.

```sh
./Tools/GenerationField/build.sh && ./Tools/RockCover/build.sh
build/generation-field obj build/field.obj
build/rock-cover csv build/rocks.csv
blender -b -P Tools/RockCover/rocks.py -- preview build/field.obj build/rocks.csv build/rocks.jpg
blender -b -P Tools/RockCover/rocks.py -- preview build/field.obj build/rocks.csv build/rocks-ledge.jpg ledge
```

Import the meshes. Close the editor first.

```sh
blender -b --python-exit-code 1 -P Tools/RockCover/rocks.py
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" \
  -run=pythonscript -script="$PWD/Tools/RockCover/import_rocks.py" -nullrhi -unattended -nosound \
  -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

Until the meshes are imported, stones are drawn as tinted engine spheres and cubes. Collision is the same either way.

In the engine:

```sh
./Tools/test-unit.sh HorseGame.RockCover
./Tools/test-server.sh GenerationField RockCover RockCoverProbe
./Tools/server.sh run -PastureFeatures=GenerationField,RockCover
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=GenerationField,RockCover
```

`RockCover` must be enabled on the server. The server spawns one replicated cover and sends its preset once (`-RockPreset=Bank|Meadow`, default Bank), so every client builds the server's stones whether or not it lists the feature. Solid stones are static, named from their stable ids and net-addressable, so a horse resting on one resolves the same base on every peer. They can't be stepped onto, so a low ledge edge stops a horse instead of lifting it. For the [rendered gameplay check](../../docs/contributing.md#rendered-gameplay-check), use the generation field's capture commands with `RockCover,RockCoverProbe` added on every process. Both horses then gallop along the track and stop at the boulder.

The probe doesn't measure gravel: test clients run with `-nullrhi` and draw none. `HorseGame.RockCover.BatchesNeverCollide` checks instead that every drawn batch is built with no collision, through the same function the adapter uses.

## Budget

On seed 73 the two patches hold 183 stones: 118 pebbles, 56 cobbles, 5 slabs, 3 boulders and 1 ledge. That is about 2,950 triangles (the mean face counts of `rocks.py`'s meshes, as `build.sh` prints) in at most 48 instanced batches. Four solid stones each add one simple shape on every peer. Over 200 seeds the average is 174 stones, 3.3 boulders and 0.5 ledges per fixture. Nothing ticks after the build.
