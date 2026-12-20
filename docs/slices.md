# Build a slice

How a friend and their coding agent build one [vertical slice](module-map.md#1-start-these-slices-in-parallel) on the shared baseline, test it alone and merge it without touching anyone else's files.

## Start

1. Build the baseline and check it passes on your machine before you change anything.

   ```sh
   git worktree add ../horse-place-a-rail -b slice/place-a-rail <baseline-commit>
   cd ../horse-place-a-rail
   ./Tools/server.sh build
   ./Tools/test-unit.sh
   ./Tools/test-server.sh
   ./Tools/test-server.sh RailFixture RailJumpProbe
   ```

2. Fill in the [agent brief](module-map.md#copy-this-brief-for-each-agent) with the owned folders and test commands below and give it to your agent with this file.

## Own your files

Each slice owns one folder per kind of file, named after the slice in PascalCase.

| Slice | Source | Content | Feature name |
| --- | --- | --- | --- |
| Ride Aster | `Source/HorseGame/Features/RideAster/` | `Content/Features/RideAster/` | `RideAster` |
| Place a rail | `Source/HorseGame/Features/RailPlacement/` | `Content/Features/RailPlacement/` | `RailPlacement` |
| Clear a rail | `Source/HorseGame/Features/RailScoring/` | `Content/Features/RailScoring/` | `RailScoring` |
| Find the jump | `Source/HorseGame/Features/FindTheJump/` | `Content/Features/FindTheJump/` | `FindTheJump` |

The foundation owns everything else: `Pasture.h`, `Pasture.cpp`, `Foundation/`, `Features/RailFixture/`, `Config/`, the `.uproject`, `HorseGame.Build.cs` and `Tools/*.sh`. When a slice needs one of these changed, agree on the smallest interface with the integrator, land that change on its own branch first, and keep working against the current baseline meanwhile.

Bind only the keys reserved for your slice so slices merge without clashing.

| Keys | Owner |
| --- | --- |
| W A S D, 1–4, Space | Movement (foundation) |
| C | Ride Aster (camera) |
| E, Q, R | Place a rail (place, remove, rotate) |

## Attach to the game

A slice attaches by subclassing `UPastureFeature` ([PastureFeature.h](../Source/HorseGame/Foundation/PastureFeature.h)) in its own folder. Unreal creates the feature in every game world on the server and on each client, so no shared file lists it.

```cpp
UCLASS()
class URailPlacementFeature : public UPastureFeature
{
    GENERATED_BODY()
public:
    // Server and every client, for each horse, including horses that reach a late joiner.
    virtual void HorseReady(AHorseRunner& Horse) override
    {
        // Server-created and replicated, so the owning player can call its Server RPCs.
        AddReplicatedComponent<URailPlacementComponent>(Horse);
    }
};
```

- **Off until listed.** A feature runs only when its name is in `-PastureFeatures=`, so unfinished slices never affect other tests. Set `bEnabledByDefault = true` in the constructor in the pull request that makes the slice part of the game.
- **Arena-wide setup** goes in `OnWorldBeginPlay`. Spawn replicated actors there when `World.GetNetMode() != NM_Client`, as [RailFixture.cpp](../Source/HorseGame/Features/RailFixture/RailFixture.cpp) does.
- **Per-horse behaviour** goes in a component added from `HorseReady`. Use `AddReplicatedComponent` for anything with Server RPCs or replicated state. Add a plain component with `NewObject` and `RegisterComponent` for client-only visuals.
- **Movement and gait** are read-only for slices: `Horse.Gait`, `Horse.GetVelocity()`, `Horse.GetCharacterMovement()->IsFalling()` and `AHorseRunner::GaitSpeed`. Ride Aster may hide `Horse.GetPlaceholder()` and tune `Horse.GetBoom()`.

## Use the rail fixture

Every rail is an `ARailFixture` ([RailFixture.h](../Source/HorseGame/Features/RailFixture/RailFixture.h)): a plain 10 × 300 × 60 cm box that blocks horses, replicates and is always relevant.

- **Rail space.** The origin is on the ground under the middle of the rail. +X is the forward crossing direction, Y runs along the rail and Z is up. Use `Rail->ToRailSpace(Location)` instead of world coordinates.
- **Fixed rail.** `-PastureFeatures=RailFixture` spawns one rail on the server at `PastureRail::FixedTransform()`, the arena origin facing +X, 18 m ahead of the player starts. Clear a rail tests against this rail.
- **Placing a rail.** Place a rail spawns `ARailFixture` on the server with its origin on the ground and a yaw-only rotation, so rail-space Z stays up. Placement keeps ownership in its own data, keyed by the actor.
- **Scoring a rail.** Clear a rail finds rails with `TActorIterator<ARailFixture>` and reads horse positions in rail space. It never needs to know who placed a rail.
- **Marking a destination.** Find the jump places an `ARailFixture` in its level at the end of the trail.
- **Jumpable at a gallop.** With the current capsule and jump, a galloping horse clears the rail when it takes off between 4.7 m and 2 m before the rail. `HorseGame.RailFixture.JumpableAtGallop` checks this against the horse's defaults, and `RailJumpProbe` and `RailBlockProbe` prove that both clients see a clean jump and a blocked horse. Raise any change to the capsule, jump or gait speeds with the foundation owner, because it moves this window.

## Build a separate level

The built-in arena (floor, walls, sun and player starts) appears only in the default `/Engine/Maps/Entry` map. A level such as `Content/Features/FindTheJump/TrailTest` brings its own ground, light and at least two Player Start actors. Run it on the server with:

```sh
MAP=/Game/Features/FindTheJump/TrailTest ./Tools/server.sh run
```

Clients load whatever map the server runs.

## Test your slice

Each slice keeps two kinds of test beside its code.

- **Unit tests.** Add `IMPLEMENT_SIMPLE_AUTOMATION_TEST` tests named `HorseGame.<Slice>.*`, as in [RailFixtureTests.cpp](../Source/HorseGame/Features/RailFixture/RailFixtureTests.cpp). Run `./Tools/test-unit.sh HorseGame.<Slice>`.
- **Two-client probe.** Subclass `UPastureProbe` and `UPastureProbeFeature` ([PastureProbe.h](../Source/HorseGame/Foundation/PastureProbe.h)). `Drive` sends the local player's ordinary inputs and `Watch` checks what the other player sees. Call `Pass` or `Fail` once. Run `./Tools/test-server.sh <YourFeature> <YourProbe>` and add `RailFixture` when you need the fixed rail. Write one probe for the success case and one for the rejected or failed action.

`./Tools/test-server.sh` passes when both clients log `PastureProbe PASS`. Logs stay under `build/network-*`. If a client never joins, rerun the test; the script says which client failed to join.

## Merge

1. Rebase on the latest integrated commit, then run `./Tools/server.sh build`, `./Tools/test-unit.sh`, `./Tools/test-server.sh` and your own probes.
2. Open one pull request with a short demo, the failure case, the test output and remaining assumptions.
3. Set `bEnabledByDefault = true` in that pull request if the slice should be on in normal play.
