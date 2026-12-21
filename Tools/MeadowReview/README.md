# Meadow review

One reproducible meadow and a review ride for the Paddock (P0 session 07, [#70](https://github.com/fbal98/reincarnated-as-a-horse/issues/70)). It composes the world-generation slices with a fixed seed and explicit clearings. It stages four horses for the review frame and records everything a capture needs to be repeated. It adds no second Paddock map: the scene is built at load from code into the built-in arena, so #4 can use the same preset.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

[The staged camera view and the field from above](../../ValidationCaptures/MeadowReview/review.jpg)

*The staged camera view (top) and the 80 × 90 m field from above (bottom, +X to the right, the left of the ride at the top). Dotted lines mark the 41% and 96% framing guides. These are Blender renders with simple stand-ins made by `preview.py`, not engine screenshots: the real grass, rocks, trees, farm and Naqeeb come from their own slices, and the light only approximates MeadowLight at 16:00.*

## The scene

Everything lives in [`MeadowReview.h`](../../Source/HorseGame/Features/MeadowReview/MeadowReview.h) as plain data. The test tools and the Unreal adapter read the same functions.

| Part | Source | Review settings |
| --- | --- | --- |
| Ground | GenerationField, `review::field()` | Seed 70, 8 × 9 patches of 10 m from (-48 m, -45 m), low relief (6 cm). A 4.2 m hill, 17 m across, ahead and to the right, with flat runout before the field's edge. A pale path that swings through the centre and curves left to meet the paddock fence head on. The keep-out marking is moved off the field. |
| Biome | BiomeRecipes, `review::recipe()` | AlpineMeadow with 17 authored clearings. The quiet centre (36 × 33 m) and the bandana's run down the hill keep their grass and flowers but lose solids and shrubs. A 6.4 m corridor follows the route and every rider's way out and home. Rock and pine groups stand around the edges. |
| Farm | MeadowVista, `review::farmPlace()` | Stable, paddock fence and windmill at (38.5 m, -15 m) on the arena floor, just beyond the field's far edge, where the path ends. |
| Light | MeadowVista | `-MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35`. The sun is ahead and to the left, behind the farm. The snowy backdrop stands beyond the walls. |
| Starts | `review::starts()` | Four starts on the flat centre beside the path, facing yaw -15. Four spares stand behind them. A joining horse takes the first free one; a rejoin takes the slot its predecessor left. |
| Lineup | `review::lineup()` | Bare Naqeeb low in the foreground. A crown trotting on the left, on the path. A red bandana galloping down the hill in the distance. A sombrero on the right, body turned back toward the camera (the look-back, until #6 supplies gaze). |
| Route | `review::route()` | 209 m: start, centre, crest (4.3 m up), runout on the right, reverse angle, close pass, along the path to the fence, home. |

`build/meadow-review` prints the full record: seed, versions, solid digest, farm, light, cameras, every transform and outfit, and the launch commands. The server logs the same lines as `MeadowReview record:`. File them with a capture.

## Camera

The chase camera is unchanged: Ride Naqeeb's 570 cm boom, pitch -16, yaw 28 and 90° field of view at a walk. At rest it puts Naqeeb's ears at 33% and the lowest hoof at 75% down a 16:9 frame.

The spring arm keeps its origin at the centre of the frame, so a boom length and pitch alone cannot put the ears 9% above centre and the hoof 46% below it. The opt-in capture framing (`-MeadowReviewCapture`, client only) keeps the yaw, pitch and field of view. It solves for the boom length and the height of the boom's origin instead:

| | Boom | Origin above the capsule centre | Camera height | Ears | Lowest hoof |
| --- | --- | --- | --- | --- | --- |
| Chase | 570 cm | 38 cm | 288 cm | 33.3% | 74.9% |
| Capture | 442.3 cm | 108.2 cm (the boom component is raised 70.2 cm) | 318 cm | 41.0% | 96.0% |

Ear and hoof positions come from `Art/Naqeeb-Diorama.blend`'s pose. The numbers are for a horse at rest with no lag and no probe collision. Ride Naqeeb widens the view to 99° at a gallop, so the horse appears smaller at speed. The quiet centre has no solids, so nothing blocks the camera probe at the starts.

## Commands

Build the scene into the arena. Pass the same features and scene flags to every process:

```sh
./Tools/server.sh run -PastureFeatures=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35
./Tools/server.sh join 127.0.0.1:17777 -PastureFeatures=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35
```

- **Opt-in flags.** Add `-MeadowReviewStage` on the server to place the first four horses in the lineup and dress them, and on each rendering client too. A rider's client restores its saved look on its first tick; for 10 s after dressing, the server puts the staged look back over it, and a client with the flag then asks for the staged look itself so its own screen shows it. Outfit changes in those 10 s are undone; afterwards the look is the rider's again. Add `-MeadowReviewCapture` on a rendering client for the capture framing. `-MeadowReviewBare` on every process builds only the ground, for the profile comparison.
- **Normal play is untouched.** Without these flags, horses only take the review starts. Outfits stay whatever the player chooses, nothing is saved or read from a save, and no input is taken.
- **Conflicting features.** Do not also list `GenerationField`, `BiomeRecipes`, `MeadowFarm`, `MeadowCover`, `RockCover`, `WoodlandCover` or `Paddock`. MeadowReview spawns its own field, biome and farm, so it logs an error and stays off if they are listed. The [Paddock](../Paddock/README.md) builds the same scene for play through `MeadowReviewArt::SpawnScene`.

### Four-client ride and rejoin

```sh
./Tools/MeadowReview/test-session.sh            # STAGE=1 also dresses the lineup
```

The script starts a server and four headless probe clients:

- **Routes.** Riders one and three ride the route forward; two and four ride it backward, so they meet head on and pass about 1.2 m apart.
- **Checks during the ride.** Each client checks its solids against the server's digest and watches every peer go over the crest. It records how close the nearest peer came and fails if the world ever holds other than four horses.
- **Rejoin.** The fourth client then leaves, and a new client joins with `-MeadowReviewLate`. It must see four horses, one per player, and the server's solids.
- **Pass condition.** The script also checks that all six processes logged the same field checksum and solid digest.

### Uncapped four-horse profile

Follow the [rendered gameplay check](../../docs/contributing.md#rendered-gameplay-check) with the normal chase camera and no capture effects: no `-MeadowReviewCapture`. The rendered client takes the first start and three headless probe clients ride the route through its view:

```sh
PORT=17779 ./Tools/server.sh run -PastureFeatures=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles,MeadowReviewProbe -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35
./Tools/server.sh join 127.0.0.1:17779 -PastureFeatures=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles,MeadowReviewProbe -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35 -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -NoVSync -ExecCmds="t.MaxFPS 240" -csvCaptureFrames=7500 -ExitAfterCsvProfiling -stdout
# Then three times, after the rendered client has loaded:
./Tools/server.sh join 127.0.0.1:17779 -PastureFeatures=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles,MeadowReviewProbe -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35 -nullrhi -ExecCmds="t.MaxFPS 60" -stdout
```

The rendered client's own probe rides the route too, so its camera follows the busiest view. Report the slowest rolling window of 80 frames, the 99th percentile and the longest frame. For the comparison the issue asks for, repeat the run with `-MeadowReviewBare` on every process and without `MeadowLight` and `MeadowBackdrop`. That gives the same ground, starts and ride with no biome or farm. Then add the pieces back one at a time to find the largest cost before tuning instancing, shadow distances or detail transitions.

## Offline checks

```sh
./Tools/MeadowReview/build.sh
build/meadow-review scene build/review-scene
~/.local/opt/blender-5.2.6-linux-x64/blender -b -P Tools/MeadowReview/preview.py -- build/review-scene build/review.jpg
```

`tests.cpp` plans the scene through `review::plan()`, the same composition the adapter replicates. It checks:

- **Determinism.** The preset is valid and repeatable: two plans give the same solids, batches and record. The solid digest is pinned at `1b16afd41e90ec56`, so a change in any composed slice shows up; bump `review::kVersion` with a deliberate change.
- **Layout.** The field stays inside the arena, and the farm passes `vista::validatePlace` against it. Ahead of the starts the path only curves left, and it ends inside the fence's span. The hill stands ahead and to the right with flat runout beyond it. No slope on the field exceeds 40°; the steepest is 21.2°.
- **Starts and spares.** All are flat (under 10°), off the path, at least 2 m from any solid, the farm and the walls, and apart from each other.
- **Lineup.** It stands on walkable ground clear of every solid.
- **Route.** The route and all four riders' legs keep at least 3.2 m from every solid, are walkable (at most 20.8°) and cross the crest.
- **Clearings.** No solid stands in the quiet centre, which keeps over 1,000 grass clumps. The edges hold 37 trees and 73 rocks. A flower-density edit moves no solid.
- **Framing.** The capture framing hits 41% and 96% within 0.5% and keeps the chase camera's yaw, pitch and field of view. The camera stays above and behind the horse.
- **Composition.** In the staged camera view, every lineup horse is in frame. The crown is on the left, the sombrero on the right, and the bandana in the distance and higher, on the hill. The stable and windmill are in frame on the left, the hill top on the right, and flowers grow in both near corners. The sombrero's body faces the camera within 30°.

### Busiest view

Instances in the staged camera view, inside BiomeRecipes' cull distances (6,000 cm for trees and rocks, 3,500 cm for understory, 4,200 cm for ground cover):

| Layer | In view | Whole field |
| --- | --- | --- |
| Trees | 8 | 49 |
| Rocks | 21 | 73 |
| Deadwood | 13 | 56 |
| Understory | 12 | 578 |
| Stones | 466 | 1,932 |
| Grass | 13,955 | 69,583 |
| Flowers | 1,237 | 5,926 |

There are 166 solids in all, 50 of them in view, plus 10 farm pieces. Planning the 72 patches takes about 0.65 s offline (`-O2`) on each peer at load. BiomeRecipes runs it on a background task and creates the components on the game thread when it finishes, so the remaining hitch is component creation and the field's collision cook; include it in the record if the profile starts too early. Grass is the dominant instance count; tune it first if the profile fails.

## What to compare in captures

Once the engine captures exist, compare the start, crest and reverse-angle shots against the record and this preview:

- the horse's silhouette against the meadow, especially the bay coat against the path's pale track;
- whether the path's left turn toward the stable reads from the start before the crest hides it;
- the windmill and stable roof against the backdrop's snow and the sun behind them (backlit);
- grass density at the edge of the quiet centre, which should not show a hard ring;
- the bandana's legibility at 31 m on the hill.

## Shared changes

Two small changes to other slices let MeadowReview configure them without new command-line flags. Each is a separate commit:

- `AGenerationField::Configure` now replicates a caller's whole `genfield::Layout` (`GenerationFieldMesh::PackLayout`). The default layout still replicates as an empty array, so existing callers and checksums are unchanged.
- `ABiomeRecipes::ConfigureOverrides` replicates a caller's clearings (`BiomeRecipesArt::PackOverrides`), and every peer appends them to the recipe before planning.

## Files

- `Source/HorseGame/Features/MeadowReview/`
  - `MeadowReview.h`: the preset, checks, camera model and record.
  - `MeadowReviewFeature.h/.cpp`: the feature, starts and lineup, dresser and capture camera.
  - `MeadowReviewProbe.h/.cpp`: the four-client ride and rejoin check.
  - `MeadowReviewTests.cpp`: `HorseGame.MeadowReview.*`.
- `Tools/MeadowReview/`
  - `build.sh`, `tests.cpp` and `main.cpp`: the offline checks and record.
  - `test-session.sh`: four clients and a rejoin.
  - `preview.py` generates the [validation render](../../ValidationCaptures/MeadowReview/review.jpg).
