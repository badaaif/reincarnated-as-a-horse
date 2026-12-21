# Biome recipes

One placement request for a whole biome on the generation field (P0 session 05, [#68](https://github.com/fbal98/reincarnated-as-a-horse/issues/68)). The field keeps the same hill and path while you switch between alpine meadow, pine forest and dry grassland. You can also ride across a gradual transect from one to another. Designers change the balance in data; no mesh generator changes.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

[Alpine meadow, pine forest and dry grassland](../../ValidationCaptures/BiomeRecipes/biomes.jpg)

*Seed 73 on the default 2 × 1 field, from the same camera behind a horse-sized box: alpine meadow, pine forest, dry grassland. These are Blender renders with simple stand-ins made by `preview.py`, not engine screenshots. The red patch is the field's keep-out marking.*

## Use it

```cpp
#include "Features/BiomeRecipes/BiomeRecipes.h"

// One preset, with the fixture's authored sightline kept open.
const biome::Recipe Recipe = biome::single(biome::pineForest(), {biome::vista()});
// Or a transect: alpine meadow before U = 3 m, pine forest after U = 17 m, a gradual blend between.
// const biome::Recipe Recipe = biome::transect(biome::alpineMeadow(), biome::pineForest(), 300, 1700, {biome::vista()});

const biome::PatchPlan Plan = biome::plan(Field.Definition(), Recipe, {1, 0});
if (!Plan.ok())
    ; // Plan.error names the invalid field, its unit and its range.
for (const biome::Batch& Batch : Plan.batches)
    ; // Batch.name ("Trees.MatureFir.Summer"), Batch.items: id, x, y, z, yaw, scale[3]. One mesh per batch.
for (const biome::Solid& Solid : Plan.solids)
    ; // Solid.body: a sphere, box or capsule to collide with. Solid.footprint: its circle or box on the ground.
// Plan.layers[biome::Grass].kept, .planned and .rejected[biome::Shade] say what happened and why.
```

To request several patches, use `biome::planArea(Field, Recipe, {0, 0}, {1, 1})` or one `biome::Planner`. A planner plans each neighbour once. The answer is the same as for separate `plan()` calls.

## What it decides

The module asks the existing planners for their pieces through their public interfaces: `meadow::plan`, `rocks::plan` and `woods::plan`. It then settles what none of them can see of the others.

1. **Selection.** These rules read only the piece itself, so the result never depends on its neighbours or on build order:
   - **Layers.** A layer the preset turns off is dropped.
   - **Blend.** On a transect, each piece belongs to one preset by a stable draw from its id, compared with the blend weight at its position. Rock gravel draws with its cluster.
   - **Keep fractions.** Broadleaves, understory and deadwood keep only their share.
   - **Soil.** Thin soil thins grass, flowers and, if asked, trees.
   - **Overrides.** Authored overrides remove what they cover.
2. **Solids.** Trees, boulders, ledges, stumps and logs then resolve overlaps:
   - A solid stands unless an overlapping solid outranks it. Trees outrank rocks, rocks outrank deadwood, and then the lower id wins.
   - Trees conflict within the smaller of the two presets' spacings. Solids from different planners keep 30 cm apart.
   - The decision reads the raw neighbours, never the survivors.
3. **Cover.** Understory, stones, grass and flowers are dropped within 15 cm of a surviving solid. Grass and flowers then thin under crowns, keeping the preset's `shadeTolerance` in full shade.

Solids from neighbouring patches are planned within a margin. A boulder just across the join therefore clears the grass on this side, and its gravel still lands here. The margin is one patch ring for 10 m patches, computed from the largest footprint, crown and spacing.

Every random choice draws from the piece's stable id with its own salt. A flower edit therefore cannot move a tree, a stone, grass or any collision, and a test checks that.

## Presets

All units are field centimetres. `validate()` checks every field and names it in its error. Missing values take the defaults below (`alpineMeadow()`).

| Field | Unit and range | Alpine meadow | Pine forest | Dry grassland | Meaning |
| --- | --- | --- | --- | --- | --- |
| `layers[...]` | on/off | all | all | all | Turn a whole layer off. A missing layer still leaves safe ground. |
| `dryGrass` | bool | no | no | yes | Dry colouring and blade mix. |
| `grassSpacing` | 10–200 cm | 24 | 24 | 34 | Grass candidate cell. |
| `grass` | × 0–2 | 1 | 0.7 | 0.85 | × the meadow's base density of 0.9. |
| `flowers` | × 0–2 | 1 | 0.3 | 0.4 | × base flower density of 0.5. |
| `flowerDrift` | 0–1 | 0.32 | 0.15 | 0.12 | Share of meadow inside a drift. |
| `soilAffinity` | 0–1 | 0.3 | 0.3 | 0.7 | How strongly thin soil thins grass and flowers. |
| `shadeTolerance` | 0–1 | 0.5 | 0.2 | 0.7 | Share of grass and flowers kept in full shade. |
| `rockSpacing` | 100–2000 cm | 300 | 300 | 260 | Rock cluster anchor cell. |
| `rocks` | × 0–2 | 1 | 0.5 | 1.5 | × base cluster chance of 0.5. |
| `boulderShare`, `slabShare` | 0–1, sum ≤ 1 | 0.3, 0.3 | 0.35, 0.15 | 0.25, 0.4 | Level anchors holding a boulder or a slab. |
| `minGravel`–`maxGravel` | 0–64 | 3–8 | 2–6 | 6–14 | Gravel per cluster. |
| `trees` | 0–1 | 0.1 | 0.9 | 0.08 | Chance a suitable tree candidate grows. |
| `treeSpacing` | 150–600 cm | 400 | 220 | 550 | No two trunks closer. |
| `clearings` | 0–0.9 | 0.35 | 0.1 | 0.5 | Ground left open by low-frequency clearings. |
| `broadleaf` | 0–1 | 0.4 | 0.15 | 0.7 | Broadleaves kept; firs always stay. |
| `treeSoil` | 0–1 | 0 | 0 | 0.6 | How strongly thin soil thins trees. |
| `understory`, `deadwood` | 0–1 | 0.6, 0.4 | 1, 1 | 0.35, 0.5 | Keep fractions. |
| `tint` | Summer, Autumn, Snow | Summer | Summer | Summer | Visual only. |

Ground data comes from `genfield::sample()`:
- Slope, wetness and path weight steer the planners.
- Soil feeds the soil rules.
- Crowns give the light.

A field with PlanetGround's `Ground` (#77) supplies the same samples from the planet.

**Overrides.** A `biome::Override` is a corridor between two field-local points, or a circle when the points coincide, with a half width. It clears solids and understory by default. Ground cover stays, so a vista reads as meadow rather than a scar. `biome::vista()` is the fixture's sightline from the path entry toward the far corner. It stays open in every preset and in the blend.

**Transect.** The first blend is limited to one continuous transect along field U. `blendFrom < blendTo` are field-local centimetres; the weight is a smoothstep between them.

## Counts

Seed 73, `build/biome-recipes <preset> 73 2x2`:

| Recipe | Trees | Rocks | Deadwood | Understory | Stones | Grass | Flowers | Solids | Canopy |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Alpine meadow | 4 | 5 | 3 | 30 | 120 | 3,434 | 350 | 11 | 7% |
| Pine forest | 17 | 3 | 7 | 95 | 45 | 1,802 | 25 | 24 | 31% |
| Dry grassland | 1 | 10 | 0 | 13 | 386 | 964 | 23 | 11 | 3% |
| Meadow to forest | 8 | 3 | 7 | 59 | 83 | 2,702 | 189 | 16 | 15% |

These counts follow WoodlandCover's phased spacing (#78) and RockCover's tighter neighbourhood (#75), so the pine forest now grows denser.

The tool also prints each layer's rejections by reason. Along a 60 × 20 m transect from meadow to grassland, the dry-grass share per 10 m band runs 0.00, 0.01, 0.13, 0.37, 0.84, 1.00. On the small fixture the tree counts are low, because the path and its clearance take most of the ground.

## Commands

Offline, no engine:

```sh
./Tools/BiomeRecipes/build.sh                       # tests, then counts for each preset
build/biome-recipes AlpineMeadow:DryGrassland 73 6x2  # any preset or pair, seed, patches
build/biome-recipes obj build/biome-field.obj
for p in AlpineMeadow PineForest DryGrassland; do build/biome-recipes $p 73 2x1 csv > build/biome-$p.csv; done
blender -b -P Tools/BiomeRecipes/preview.py -- build/biome-field.obj build/biome-AlpineMeadow.csv \
    build/biome-PineForest.csv build/biome-DryGrassland.csv build/biomes.jpg
```

In the engine, enable `BiomeRecipes` **instead of** `MeadowCover`, `RockCover` and `WoodlandCover`; the actor warns if any of them are also on.

```sh
./Tools/test-unit.sh HorseGame.BiomeRecipes
./Tools/BiomeRecipes/test-session.sh                # the transect test: AlpineMeadow to PineForest, two riders from opposite ends, a late joiner, one digest
BLEND_TO=DryGrassland ./Tools/BiomeRecipes/test-session.sh
./Tools/test-server.sh GenerationField BiomeRecipes BiomeRecipesProbe   # single preset only: test-server.sh can't pass -BiomeBlendTo
./Tools/server.sh run -PastureFeatures=GenerationField,BiomeRecipes -BiomePreset=PineForest
./Tools/server.sh run -PastureFeatures=GenerationField,BiomeRecipes -BiomePreset=AlpineMeadow -BiomeBlendTo=DryGrassland -BiomeBlend=300:1700
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=GenerationField,BiomeRecipes
```

The server reads these flags and replicates them once:
- `-BiomePreset=AlpineMeadow|PineForest|DryGrassland`
- `-BiomeBlendTo=<preset>`
- `-BiomeBlend=from:to` (field-local cm, default 300:1700)
- `-BiomeVista=0`, which drops the sightline

Every peer, the dedicated server included, then plans the same solids. The server also replicates its solid digest, and the probe fails a client whose digest differs. The digest covers each solid's id, layer, footprint and collision body (centre including height, yaw and extents, to the millimetre), so any difference in what a horse can hit shows up.

The probe sends two riders:
- The first gallops out along the path.
- The second rides round the south side, turns beyond the far end and gallops home.

Each must keep at least 60% of gallop speed inside the blend and watch the other cross.

Meshes come from the slices' own import scripts. Until those have run, grass uses Pine Valley's tufts, stones use engine spheres and cubes, and trees use cylinders and cones built to `woods::shape()`. Flowers stay hidden. Collision never depends on meshes.

## Budget

- **Planning.** Offline on this PC (-O2), a 2 × 2 field takes about 50–90 ms, a transect about 110 ms (it plans both presets), and MeadowReview's 8 × 9 field about 640 ms (1,070 ms before neighbours stopped running the per-piece rules on grass they never use). The actor plans on a background task from copied inputs and only creates components on the game thread, so the hitch at load or on a late join is the component creation, not the planning. If the generation field rebuilds with a different checksum, the biome plans again and keeps the old collision until the new solids replace it in one frame.
- **Draw calls.** There is one hierarchical instanced batch per named batch: 28–34 on the 2 × 2 field, and two per tree batch while the placeholder trunks and crowns are drawn.
- **Shadows and culling.** Only trees, rocks and deadwood cast shadows. Ground cover is culled at 42 m, understory at 35 m and trees at 60 m.
- **Collision.** It is one simple shape per solid, about 10–20 on the fixture.

**Not verified.** Unreal is not installed on the PC that wrote this slice, so nothing here has run in the engine:
- the C++ adapter has not been compiled;
- the probe and the unit tests have not run;
- the 80 FPS check has not been measured.

The 2 × 2 pine forest, from the path entry into the sun, is the busiest view to profile.

## Limits

- The understory and deadwood keep fractions thin the woodland planner's output. They cannot add more than it planned.
- Young firs have no solid trunk, so they cast no shade in the light rule.
- The rock and woodland planners still decide their own internal spacing. The biome only settles conflicts between planners and between the two presets of a blend.
- A blend plans both presets for every patch, so it costs about twice as much as a single preset.
