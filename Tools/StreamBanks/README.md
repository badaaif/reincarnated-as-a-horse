# Stream banks

The StreamBanks slice dresses StreamFord's channel with:
- cobbles partly buried along the waterline;
- slabs laid along the bank;
- ledges fitted to steep bank faces;
- one split boulder on the far bank, as a landmark you can see from the ford;
- trees, understory, deadwood and grass around them.

Part of #30. The real valley route needs #27 first; until then this runs on the generation field and StreamFord's test channel.

## How it works

- **No new shapes.** The bank stones are RockCover's own pieces (`rocks::Stone`), using its footprints, `embed` and `dress`. Shape changes belong in RockCover.
- **Stations.** Stones sit at stations every 90 cm of arc along the channel, on both banks. Each station's random stream comes from `genfield::key(field, "StreamBankStations", station, side)`. Placement depends only on the field, the stream and the preset, never on which patch asks, so patches agree in any build order. Each stone belongs to the patch that contains it.
- **Cover.** Everything that isn't a bank stone comes from a BiomeRecipes preset (PineForest by default). The recipe combines these clearances:
  - StreamFord's clearances: water, ford landings and both trails;
  - a circle at each safe spawn;
  - one circle per bank solid.

  So no trunk or log stands in the ford, on a landing, on the dry approach, in a spawn or against a ledge.
- **Landmark.** The boulder goes on the left bank (looking downstream), 5–15 m along the channel from the ford, at the first station where it is clear of everything and the line from a rider's eye at the ford (170 cm above the water) stays at least 20 cm above the ground. Ledges that would block that line are skipped.
- **Ledges.** A ledge only goes where the face is steeper than `ledgeSteepness`. Its long side runs along the contour, as RockCover's own ledges do, and its footprint stays out of the water. Grown by `clearance`, it also stays off trails, the ford's crossing line, spawns and other solids.
- **Pebbles.** They are decorative. Turning them off (`pebbles = false`, or `-BankPebbles=0` on the server) changes no solid.

## Preset (`banks::bankPreset()`)

| Field | Default | Units, range |
| --- | --- | --- |
| `cover` | PineForest | A BiomeRecipes preset name |
| `station` | 90 | cm between stations, 40–400 |
| `cobbles`, `slabs`, `ledges` | 0.75, 0.3, 0.45 | Chance per station and bank, 0–1 |
| `cobbleBurial` | 0.35 | Share of a cobble's height below the lowest ground under it, 0–0.8 |
| `slabJitter` | 8 | Degrees a slab may turn off the bank's direction, 0–45 |
| `ledgeSteepness` | 0.03 | 1 - normal Z, 0.01–0.5 (about 14°) |
| `clearance` | 45 | cm, 0–300 |
| `fordMargin` | 150 | cm, 0–1000 |
| `spawnRadius` | 260 | cm, 50–1000 |
| `landmarkFrom`, `landmarkTo` | 500, 1500 | cm along the channel from the ford |
| `eyeHeight` | 170 | cm above the ford's water |
| `spawns` | none | Extra safe spawns; the two dry approaches on the main trail are always included |

`banks::validate` names the first bad field.

## Calling it

```cpp
const stream::Built built = stream::build(field, stream::authored(field));
const banks::BankStones stones = banks::bankStones(built, banks::bankPreset()); // Once per peer.
const banks::PatchBanks patch = banks::plan(built, banks::bankPreset(), stones, {1, 0});
const std::vector<biome::Solid> collision = banks::solids(patch); // Cover solids plus bank solids.
```

## In the engine

```sh
EXTRA_ARGS="-FieldPatches=3x2" ./Tools/test-server.sh GenerationField StreamFord StreamBanks StreamBanksProbe
```

### Riding with the pine corridor

Enable both features on the same 3 × 2 field. The server uses the corridor blend in place of PineForest. If the field cannot fit the corridor, it logs a warning and keeps the usual bank cover. Run both routes together on separate ports:

```bash
EXTRA_ARGS="-FieldPatches=3x2" ./Tools/verify.sh --slice HorseGame.StreamBanks --no-perf \
  --probe "GenerationField StreamFord StreamBanks PineCorridor PineCorridorProbe" \
  --probe "GenerationField StreamFord PineCorridor StreamBanks StreamBanksProbe"
```

The corridor supplies the carved channel, reed policy and forest gap. `banks::reserveBanks` adds the safe starts and solid footprints to that recipe before any patch is planned. Decorative pebbles reserve no space. Only one biome places cover across the field, including patch edges.

- **Feature list.** Enable `StreamBanks` **instead of** `BiomeRecipes`: it spawns BiomeRecipes' actor itself, with the bank cover and every clearance as overrides. `EXTRA_ARGS` needs #86.
- **Who builds what.**
  - The server spawns `AStreamBanks`, which replicates only the pebble switch.
  - Once the field and stream are built, every peer, the dedicated server included, plans the same stones. It builds the solid ones as named, net-addressable static shapes (`Bank_<id>`).
  - Rendering peers draw them with RockCover's meshes, or engine shapes until those are imported.
- **Digest.** The server replicates a digest of the bank solids, and each client compares its own against it.
- **Probe.** Both clients check the digest. The first rider follows the cleared trail through the ford and trots into the landmark boulder. The boulder must stop the horse for one second and the client’s chest sweep must hit that same boulder.
- **Engine tests.** `HorseGame.StreamBanks.*` includes a check that the overrides packed for BiomeRecipes' actor plan exactly the same cover as `banks::coverRecipe`.

## Offline tests

`Tools/StreamBanks/build.sh` (about 12 s):
- reverse patch order gives identical stones, cover and digest over 3 seeds, and every stone has one owner;
- every slab lies along the bank, within its jitter;
- every ledge runs along the contour of a steep enough face;
- no solid in the ford or on its landings, no solid in a spawn, no log on the dry approach (4 seeds);
- every cobble is buried by `cobbleBurial` of its height, and no stone floats;
- pebbles off leaves the solid digest unchanged;
- the landmark is a solid boulder, the ground stays below its sightline and no bank solid blocks it (4 seeds);
- everything on the trail or in the water is decorative gravel;
- bad presets are refused.

Seed 73, 3 × 2 field: 54 pebbles, 18 cobbles, 8 slabs, 1 landmark boulder and 3 ledges; the cover adds 18 trees, 3 deadwood and about 2,270 grass; 27 solids in all.
