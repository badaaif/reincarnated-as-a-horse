# Pine corridor

The rideable pine corridor of [#29](https://github.com/fbal98/reincarnated-as-a-horse/issues/29), built from the shared plant library on the generation field and StreamFord's test channel. It needs a 3 × 2 field. Placing it in the real valley waits for region entry (#27).

`PineCorridor.h` owns habitat tuning and route clearances. It adds no plant shapes. Every plant comes from its own module through BiomeRecipes:

| Inventory | Asset | Module |
| --- | --- | --- |
| M01–M03 | Young, mature and old firs | WoodlandCover |
| M04–M05 | Upright and wide broadleaves | WoodlandCover |
| M06–M07 | Grass tufts and wildflowers | MeadowCover |
| M08–M09 | Shrubs and reed fans | WoodlandCover |

## The ride, along field U

1. **Gate** at `gateU` (350 cm): two old firs, one either side of the path.
2. **First stand:** dense firs (`corridor::firs()`), at least three quarters firs.
3. **Forest gap** at `gapU` ± `gapHalfWidth` (1250 ± 200 cm): an override clears every solid and the understory across the field. The biome blends from firs to mixed woods inside the gap, so the two stands read as different woods.
4. **Ford:** StreamFord's clearances keep the ford, its landings, both trails, the raised route and the channel free of anything solid. The channel's clearance lets understory stand, so reeds line the wet margin. The stream's own exclusion keeps them out of the water.
5. **Second stand:** broadleaves among firs (`corridor::mixed()`), with more light and flowers.

## Example

```cpp
genfield::Field field;
field.layout.patchesX = 3, field.layout.patchesY = 2;
const corridor::Corridor c = corridor::build(field); // Carves the authored stream; refuses a smaller field.
const std::vector<biome::PatchPlan> plans = corridor::plan(c);
```

## Units and defaults

- **Positions:** centimetres, field-local U/V.
- **`Design` defaults:**
  - `gateU` 350, which must lie on the field;
  - `gapU` 1250 with `gapHalfWidth` 200 (range 50–600), which must lie past the gate and on the field;
  - `reedWetness` 0.8 (range 0.3–1);
  - `understoryCell` 60 cm (range 30–400).
- **Refusals:** `corridor::build` refuses invalid values, giving the reason. It also refuses any stream StreamFord refuses, such as one on the default 2 × 1 field.

## Tests

`Tools/PineCorridor/build.sh` runs them offline. Over several seeds they check:
- all nine assets appear;
- both canopy groups hold trees, with no tree in the gap;
- the old-fir pair stands at the gate, one each side, both solid;
- patches planned alone in reverse order match the whole corridor;
- no solid footprint reaches into any clearance;
- only trunk capsules, rocks and deadwood block;
- turning ground cover off keeps every tree id and solid;
- at least eight reeds stand within 2 m of the water, none in it;
- invalid designs are refused.

Seed 73, 3 × 2:

| Layer | Count |
| --- | --- |
| Trees | 24 |
| Rocks | 7 |
| Deadwood | 3 |
| Understory | 320 |
| Stones | 43 |
| Grass | 2,766 |
| Flowers | 113 |

That is 29 solids, digest `0bf181b93b7cf983`. Of the reeds, 24 line the stream (nearest 63 cm from the water) and 117 stand on damp ground elsewhere.

## In the game

```bash
EXTRA_ARGS="-FieldPatches=3x2" ./Tools/test-server.sh GenerationField StreamFord PineCorridor PineCorridorProbe
```

`UPineCorridorFeature` works as follows:
- **Every peer** registers the two presets with BiomeRecipes as indices 3 and 4.
- **The server** waits until StreamFord has carved its stream into the field, takes the corridor's clearances from that carved stream, then spawns the biome actor with the blend and those clearances. Only the indices and clearances replicate.
- **Exclusive:** use it instead of BiomeRecipes and the three cover slices, not beside them. StreamBanks is an alternative for now: with both listed, the corridor logs an error and doesn't spawn, because two biomes would ignore each other's solids.

`UPineCorridorProbe` has each rider:
- check that its trunks match the server's;
- find the gate's two old-fir trunks with a sweep;
- gallop between them and across the gap without slowing below 60 % of a gallop.

## Not verified and known limits

- **Not verified:** Unreal isn't installed on the machine that made this. Nothing here has been compiled, probed or profiled in the engine, and the 80 FPS check is unverified.
- **Damp-ground reeds:** WoodlandCover also puts reeds on the field's own damp ground, away from the stream (117 on seed 73). This slice doesn't change the ground's wetness. Limiting reeds to the margin would need a wetness rule in StreamFord or WoodlandCover.
- **Gate placement:** the gate stands beside the field's path. The stream's trail crosses at the ford, so the corridor's route is path, gate, gap, then ford.
- **Planet ground:** not supported until #27 picks a valley.
