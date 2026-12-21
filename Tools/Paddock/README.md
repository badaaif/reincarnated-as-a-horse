# Paddock

The opt-in field for four friends on one hill ([#4](https://github.com/fbal98/reincarnated-as-a-horse/issues/4)), the first step of [Four Idiots and a Cart](../../docs/paddock/first-playable.md). Riders keep Naqeeb's existing gaits, steering, jump and chase view. The Paddock owns the playable field, four safe starts, return placement and safe limits. There is nothing to win and no input of its own.

It adds no second permanent map. The server builds [MeadowReview](../MeadowReview/README.md)'s meadow (#70) into the built-in Entry arena at load, through `MeadowReviewArt::SpawnScene`, so the Paddock and the review always share the same ground, hill, runout, clearings, biome and farm. Without `-PastureFeatures=Paddock`, nothing changes.

## Play

Pass the same features and flags to the server and every client. Run it on the default Entry map (no `MAP=`).

```sh
# The dressed meadow
./Tools/server.sh run -PastureFeatures=Paddock,MeadowLight,MeadowBackdrop -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=Paddock,MeadowLight,MeadowBackdrop -MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35

# The bare field, for physics tests: the same ground and seed, no biome, farm, light or backdrop
./Tools/server.sh run -PastureFeatures=Paddock -PaddockBare
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=Paddock -PaddockBare
```

Join once per rider, from up to four terminals or machines (`BIND` and `HOST:PORT` as in the [main README](../../README.md#run-local-multiplayer)). Add `RideNaqeeb`, `HorseStyles` or other riding features to every process as usual. The Paddock never reads or changes a look, so outfits stay whatever each rider chooses. The Paddock logs an error and stays off beside features that build their own ground or meadow (`MeadowReview`, `GenerationField`, `BiomeRecipes`, `MeadowFarm`, `MeadowCover`, `RockCover`, `WoodlandCover`, `PineCorridor`, `StreamBanks`, `StreamFord`, `PlanetGround`, `GroundStreaming`) and on any map but Entry.

The other modes are untouched and still load on their own:

```sh
./Tools/server.sh run                                                     # the Entry arena
MAP=/Game/Features/PineValley/PineTrail ./Tools/server.sh run             # Pine Valley
./Tools/server.sh run -PastureFeatures=Planet -PlanetSeed=73              # the optional globe
```

## The layout

Everything lives in [`Paddock.h`](../../Source/HorseGame/Features/Paddock/Paddock.h) as plain data and rules, checked offline and in the engine.

| Part | Where | Notes |
| --- | --- | --- |
| Ground and meadow | `review::field()`, `review::recipe()`, `review::farmPlace()` | Seed 70, the 4.2 m hill ahead and to the right, its runout and MeadowReview's 17 clearings, unchanged (solid digest `1b16afd41e90ec56`). |
| Starts | `paddock::spots()[0..3]` | A loose arc 22 m from the cart's room, each facing it, about 6 m apart. Flat, off the path, at least 2 m from any solid, in sight of each other with noses clear. |
| Return spots | `paddock::spots()[4..7]` | Further back, for a taken or occupied start. |
| Cart room | (3.5 m, 6.5 m), radius 4 m | The lower south-west shoulder of the hill, up to 18.5° across. Kept free of solids and shrubs for the cart (#9). Nothing stands there yet. |
| Seesaw room | (-34 m, 9 m), radius 3.5 m | Flat grass beside the runout. Kept free for the seesaw. |
| Climb | Foot (-9, 7) to crest (9, 21) | The broad climb up the south-west face, 6 m wide. |
| Descent | Crest to bottom (-1, 12) | The direct descent down the west face, 20.8° at most. |
| Runout | Bottom, (-13, 18), edge (-47, 18) | The long, flat runout west to the field's edge by the wall. |
| Limits | The arena walls at ±49.5 m, 3 m tall | No ground within jumping reach (11.5 m) of a wall is higher than 8 cm, so a jump at a gallop cannot clear one. |

Every lane band keeps at least 2.7 m from any solid. The lanes cross patch joins in both directions and end past the field's outer edge, so riding them finds a seam.

### Placement and limits

The server places every horse when it begins play, before it first replicates, using `paddock::choose`:

1. a returning horse's own start, if no one stands on it;
2. the first start no rider holds and no horse stands on (within 3 m);
3. the first unoccupied return spot;
4. the first unoccupied start held by a rider who has ridden away;
5. otherwise the spot whose nearest horse is furthest away.

A rejoin is a new horse, so it takes the next free, unoccupied spot. A start someone else is standing on is skipped even when no one holds it.

Ten times a second the server checks every horse. If its centre gets past a wall's inner face or more than 1.5 m under the ground, `UPaddockFeature::ReturnHorse` puts it back on its start (or the next safe spot), stopped and facing the cart, and logs `Paddock: returned`. Character corrections carry position but not facing, so the server also tells the rider's own client to turn (`UPaddockRider::ClientFace`). That call can arrive before the position correction, which replays the old facing, so the client holds the new facing for half a second once its horse stands on the spot. Every horse in the Paddock carries a `UPaddockRider`, which replicates the start it holds to every peer.

Later slices (get free, reset, recovery) call `ReturnHorse` instead of choosing positions themselves, read `UPaddockRider::Start` for a rider's place, and read `paddock::cartRoom()` and `paddock::seesawRoom()` for where their props go.

## Checks

### Offline

```sh
./Tools/Paddock/build.sh
```

`tests.cpp` checks both settings, using the same functions as the engine. `build/paddock` prints the record for each setting and the lines where they differ: only the setting name, the biome and the lane clearance.

- **Same meadow.** The ground matches the review field triangle for triangle. The dressed solids match MeadowReview v1. The bare setting has no solids or farm.
- **Layout, both settings.** Starts and return spots are flat, clear, apart, off the lanes and rooms, facing the cart with clear noses, and in sight of each other. Rooms are clear of solids, shrubs, lanes and walls. Lanes are walkable and clear. The walls are out of jumping reach.
- **Seams.** The lanes cross patch joins both ways and reach the field's edge.
- **Placement.** Joins fill the starts in order. A rejoin skips a free start someone stands on (a claim-only rule would stack it on that horse). A returned horse goes home if it can. With every spot taken, it picks the one with the most room.
- **Limits.** Against a wall or mid-jump is inside. In or past a wall, over it, or 2 m under the ground (or the hill) is out, as is a NaN position.

### Engine

```sh
~/.local/opt/ue-run ./Tools/verify.sh --slice HorseGame.Paddock --probe "Paddock PaddockProbe" --no-perf
~/.local/opt/ue-run ./Tools/test-server.sh Paddock PaddockProbe                 # two riders
~/.local/opt/ue-run ./Tools/Paddock/test-session.sh                             # four riders and a rejoin, dressed then bare
```

`HorseGame.Paddock.*` runs the offline layout checks inside the module, plus spot transforms, flags and conflicts.

`PaddockProbe` ([`PaddockProbe.h`](../../Source/HorseGame/Features/Paddock/PaddockProbe.h)) runs on each client:

- **Layout trace.** It traces every start, lane band and room from above, about 2,400 samples. The first thing a trace meets must be the generated ground, or the Entry arena's visible floor where that floor lies level with the ground (within 1.5 cm). With the arena left out, the generated ground itself must answer within 1.5 cm of its drawn height, and a horse-sized capsule must meet nothing else first. Each wall ray must end on the arena wall at ±49.5 m, and the wall's top must be at 3 m. It logs `PaddockProbe layout <digest>`. Hidden collision in a lane or room, or collision that differs from the drawn ground (a seam), fails the probe.
- **The ride.** Each rider must start on a Paddock start at least 3 m from every horse. It walks toward the cart and trots to the foot of the hill. It canters up the climb and gallops the descent and the runout, jumping on the way, to the west wall. There it jumps against the wall at a gallop. On the descent and runout it fails if speed on open ground falls below 60% of a gallop for 0.4 s (a caught hoof). It also fails if the horse sinks 10 cm into or walks 25 cm above the drawn ground, or ever gets past a wall.
- **Server returns.** Each rider asks the server to move it past the east wall. It then walks a few metres off its start and asks to be moved 3 m under the ground. Each time, the Paddock must return it within 5 s to a spot inside, at least 2.5 m from every horse. The server copy confirms the Paddock counted the return. On the rider's own screen, the horse must have moved at least 1.5 m and face the spot's way within 5°.
- **Starts held.** Each rider must begin on a start that its `UPaddockRider` says it holds. A rejoin on a return spot must hold none.
- **Seeing each other.** A rider passes only once its client has seen every other rider walk, gallop, turn at least 120° and jump.

`test-session.sh` runs four riders in the dressed meadow, then on the bare field. In each run, the last rider to log in leaves and the first rider rides onto the start it freed. A new client joins with `-PaddockLate` and must land on a spot of its own, at least 3 m from every horse, beside four horses with one player each. Every process of a run must build the same field (and the same solids, when dressed). Every client of both runs must log the same layout digest, so the starts, slopes, travel paths, rooms and outer limits are identical in the bare and dressed settings.

### Rendered performance

Measure the dressed Paddock from the normal chase camera (no capture framing), following the [rendered gameplay check](../../docs/contributing.md#rendered-gameplay-check). The rendered client and a headless peer both ride the Paddock with `PaddockProbe`, so the camera follows the climb, the descent and the runout past the meadow's edge. The run fails below 80 FPS in any 80-frame window. The longer capture keeps the rendered client running until both rides finish.

```sh
FEATURES=Paddock,MeadowLight,MeadowBackdrop,PaddockProbe CSV_FRAMES=15000 PORT=18894 ~/.local/opt/ue-run ./Tools/perf-check.sh
```

## Files

- `Source/HorseGame/Features/Paddock/`
  - `Paddock.h`: the layout, rules, checks and record.
  - `PaddockFeature.h/.cpp`: the feature, placement, limits, `ReturnHorse` and the per-horse `UPaddockRider`.
  - `PaddockProbe.h/.cpp`: the layout trace and the two- or four-rider ride.
  - `PaddockTests.cpp`: `HorseGame.Paddock.*`.
- `Tools/Paddock/`
  - `build.sh`, `tests.cpp` and `main.cpp`: the offline checks and record.
  - `test-session.sh`: four riders and a rejoin in both settings.
