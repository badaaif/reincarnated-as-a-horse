# Woodland cover

Trees, understory and deadwood for the generation field (P0 session 04, [#66](https://github.com/fbal98/reincarnated-as-a-horse/issues/66)). Ride between an open pair of old firs and into a denser mix of firs and broadleaves. On the way back you pass the same two firs, with the same ids on every client.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

| Gameplay view | Backlit through the firs |
| --- | --- |
| [Summer](../../ValidationCaptures/WoodlandCover/woods-summer.jpg) | [Backlit](../../ValidationCaptures/WoodlandCover/woods-backlit.jpg) |

*These are Blender renders of seed 73's showcase on a 2 × 2 field, made by `trees.py preview`, with a box for a horse. They are not engine screenshots.*

## Kinds

| Kind | Height | Solid | Notes |
| --- | --- | --- | --- |
| Young fir | 4.5 m | no | Three tiers. Also grows as saplings near older trees. |
| Mature fir | 9 m | capsule | Four tiers of Pine Valley's whorled crown. |
| Old fir | 12.5 m | capsule | Five tiers. Landmarks only: the open pair at the gateway. |
| Leaning fir | 8 m | capsule | The asymmetric fir: its trunk and crown lean. |
| Round broadleaf | 6.5 m | capsule | A wide crown of nine clumps. |
| Tall broadleaf | 8.5 m | capsule | A narrow, tiered crown. |
| Shrub | 1.1 m | no | Grows along forest edges. |
| Reeds | 1.4 m | no | Grow on damp ground, with cattails. |
| Stump | 0.45 m | capsule | Reuses the trunk, with a pale cut face. |
| Fallen log | 3.4 m long | box | Reuses the trunk and lies along its yaw. |

The numbers come from `woods::shape()` in [`WoodlandCover.h`](../../Source/HorseGame/Features/WoodlandCover/WoodlandCover.h). `trees.py` builds each mesh to them. The adapter's placeholders and the collision use them too.

## Use it from another layer

```cpp
#include "Features/WoodlandCover/WoodlandCover.h"

const woods::PatchWoods Woods = woods::plan(Field.Definition(), woods::grove(), {1, 0});
for (const woods::Item& Item : Woods.items)
{
    // Item.id is stable. Item.kind, x, y, z (on the built surface), yaw and scale place the mesh.
    if (Item.footprint.solid == woods::Solid::Capsule)
        ; // Upright trunk: centre (x, y, z), radius, halfHeight.
    else if (Item.footprint.solid == woods::Solid::Box)
        ; // Lying log: centre (x, y, z), half extents (halfLength, radius, radius), yaw.
}
// Woods.canopy is the share of the patch under a crown.
```

For example, a seed 73 log has the footprint `{Box, x 1951, y 1011, z 26, radius 20, halfLength 158, yaw 12}`, which gives a 3.2 m box 40 cm thick.

- **Presets.** The default is `woods::showcase()`: sparse near the start, denser beyond the join, with the open pair at U = 6.5 m. `woods::openPair()` keeps the trees sparse throughout and `woods::grove()` makes them dense throughout. You can change density, spacing, path clearance, gap circles, protected circles, the share of clearings and the landmarks.
- **Spacing in any order.** No two trunks stand closer than `minSpacing` (3 m), or 4.2 m from a landmark fir. Suitable candidates are bucketed into world blocks one spacing wide and resolved greedily, highest priority first, in four phases of a 2 × 2 block colouring. Blocks of one phase are a whole block apart, so they never compete, and a block's result depends only on blocks within three of it. Each request reads that fixed halo, so two patches agree at their join whichever is built first, and no crown is duplicated. A candidate yields only to trees that actually stand, so density controls the stand: over 12 seeds on the 2 × 2 field, `openPair()` grows 75 scattered trees, `showcase()` 121 and `grove()` 155.
- **Exact thresholds.** Distance thresholds compare squared distances or `std::sqrt`, which round the same on every platform, rather than `std::hypot`.
- **Routes and gaps.**
  - Trunks keep 80 cm beyond the path's shoulder and stay out of the keep-out area and protected circles. By default those circles are the path's entry and the hilltop.
  - Every point along a log is checked the same way.
  - Gap circles and a clearing field leave deliberate openings.
- **Visual only.** `tint` (Summer, Autumn or Snow) and `crownDetailDistance` are never read by `plan()`. Changing them cannot move a trunk or its collision.

## Commands

Offline: build and run the tests, then write the CSV, the field and the previews. No engine is needed.

```sh
./Tools/WoodlandCover/build.sh
build/woodland-cover obj build/woods-field.obj
build/woodland-cover csv build/woods.csv                 # --preset showcase|open|grove, --seed N
blender -b -P Tools/WoodlandCover/trees.py -- preview build/woods-field.obj build/woods.csv build/woods.jpg
blender -b -P Tools/WoodlandCover/trees.py -- preview build/woods-field.obj build/woods.csv build/backlit.jpg backlit   # or autumn, snow
```

Import the meshes: 10 kinds × 3 tints. Close the editor first.

```sh
blender -b --python-exit-code 1 -P Tools/WoodlandCover/trees.py
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" \
  -run=pythonscript -script="$PWD/Tools/WoodlandCover/import_trees.py" -nullrhi -unattended -nosound \
  -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

Until the meshes are imported, rendering clients draw tinted engine cylinders and cones to the same dimensions, and the log line says so. Collision never depends on the meshes.

In the engine:

```sh
./Tools/test-unit.sh HorseGame.WoodlandCover
./Tools/test-server.sh GenerationField WoodlandCover WoodlandCoverProbe        # the default 2 × 1 field
EXTRA_ARGS="-FieldPatches=2x2" ./Tools/test-server.sh GenerationField WoodlandCover WoodlandCoverProbe   # the 2 × 2 showcase, once #86 lands
./Tools/WoodlandCover/test-session.sh                                          # 2 × 2, two riders, a late joiner
./Tools/server.sh run -PastureFeatures=GenerationField,WoodlandCover -FieldPatches=2x2 -WoodlandTint=Autumn
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=GenerationField,WoodlandCover
```

The server reads `-WoodlandPreset=Showcase|OpenPair|Grove` and `-WoodlandTint=Summer|Autumn|Snow` and replicates them, so every peer plans the same trunks. For the [rendered gameplay check](../../docs/contributing.md#rendered-gameplay-check), use the generation field's capture commands. Add `WoodlandCover,WoodlandCoverProbe` on every process and `-FieldPatches=2x2` on the server. Point the camera at the gateway into a low sun.

## Budget

On seed 73 the 2 × 2 showcase holds 127 items: 17 trees, 58 shrubs, 43 reeds, 6 stumps and 3 logs, and 23 of them are solid. That is an estimated 20,000 to 25,000 triangles (scaled from the earlier 13-tree estimate, not re-measured) in up to ten instanced batches, with about 58% canopy. The 2 × 1 field holds 40 items and 9 solid shapes. Each solid is a static, net-addressable capsule or box component named from its item id, so a horse standing on a log resolves the same base on every peer. Nothing ticks after the build.

- Trees and logs cast shadows, so the light reads through the firs.
- Shrubs and reeds cast none and stay below the horse's withers, so the legs stay readable.
- Crowns stop drawing at 45 m and understory at 35 m. Nothing sways beyond 40 m.
- The gameplay camera ignores trunk collision, so it never snaps in front of the horse.
