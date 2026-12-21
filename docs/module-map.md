# Divide a playtest into parallel slices

Use this plan when several people want to build at once. Pick one outcome per contributor. Agree on the shared facts first, then use a fixed example wherever another contributor's work would otherwise block you.

## First playtest

Use the [four-horse field](paddock/first-playable.md) and the dependencies in the [ordered backlog](backlog.md). Keep each slice playable with two riders. The final test needs four.

| Slice | Shared fact | What a friend can verify |
|---|---|---|
| Paddock and test harness | Safe starts, stable object identities and four distinct clients | A returning rider sees the same toys and other horses. |
| Gaze and voice | Aim, breath and committed call | A friend can tell who is watching and when the mouth will open. |
| Grip and props | One holder per grip, release takes priority | Only one mouth gets a contested bale. A full neigh drops it. |
| Kick and recovery | Contact direction, body state and permission | A willing horse can be towed, get free and stand without a vote. |
| Cart and seesaw | Shared load, motion, pivot and safe limits | A friend can change a launch by moving the ballast. |
| Reset and test | One reset generation and personal rescue | A stale grab fails after reset. Nothing outside this session changes. |

## Rail playtest

One horse places a rail. A friend follows a trail to it without voice directions, jumps it and gets one point. Both players see the result.

The [prototype](../README.md#run-local-multiplayer) supplies movement, [Ride Naqeeb](../README.md#ride-naqeeb) and a [test rail](slices.md#use-the-rail-fixture). The rail tests prove that horses can clear an obstacle or get blocked. Players still need a way to create obstacles and score jumps.

| Slice | What this contributor owns | How to start alone | Two-player acceptance test |
| --- | --- | --- | --- |
| Ride Naqeeb (available) | Horse mesh, gait and jump animation, chase view | Read existing movement and gait in the arena. | Each player can distinguish the other's gaits and see the landing. |
| Place a rail | Preview, placement, overlap checks, removal and session ownership | Use the standard box rail and the existing horses. | Simultaneous requests at the same spot create one rail. A guest cannot delete it. |
| Clear a rail | Server crossing decision, score and feedback | Use the fixed rail at the origin. | One clean jump scores once. Going around or hitting the rail earns nothing. |
| Find the jump | A pine path, a visible turn and a destination | Make a [test level](slices.md#build-a-separate-level) ending at the same type of rail. | A friend can find the rail and see the landing without directions. |

For other ideas, including a group of friends who want to work on different parts of one village, use the [world slice catalog](world-slices.md).

## What each slice needs to know

- **Horse visuals** read gait, velocity and airborne state. They leave movement and scoring decisions with their owners.
- **Placement** decides who can edit a rail and where it may stand. Return either the accepted rail or a reason for rejection. Keep permissions and overlap checks behind that interface.
- **Scoring** observes the horse and the rail in [rail space](slices.md#use-the-rail-fixture). It should work for a fixed or player-created obstacle without knowing who placed it.
- **Trail design** supplies a safe arrival and a readable approach. Use the same rail dimensions and crossing direction as the other slices.

Test the same interface the next contributor will use. When two slices need the same rule, give it one owner. For a change to the shared contract, agree on the smallest change that unlocks both slices and land it separately.

## Combine the work

1. Try each slice in isolation using [Build a slice](slices.md). Confirm the default arena still works with the experimental slice disabled.
2. Have one person assemble the playtest level. Replace its fixed rail with a rail placed during play. Confirm a new rail scores immediately and a removed rail stops scoring.
3. Join late and verify the current layout. Run the route in both directions and record where the players get lost. Use the result to inform the [world layout decision](game-design.md).
4. Follow the [candidate checks](contributing.md#verify-the-candidate) for the combined change. If a failure only occurs together, reproduce it with the smallest combination of features that triggers it.

## Follow-up slices

| Player action | Can start after | Proof it works |
| --- | --- | --- |
| Return to my course tomorrow | Placement | Restart the server. The rail and its stable owner survive. Another player cannot claim it. |
| Invite a friend to build | Placement | Grant and revoke editing during a session. The next unauthorized edit fails. |
| Ask my in-game agent to build | Placement | An MCP request reaches the same placement checks as a player action. Occupied spots and forbidden edits fail in both paths. |
| Complete a course | Scoring | Two fixed rails work in order. Skipping the first fails. Repeat with player-placed rails. |

## Handoff example

Use this level of detail when another contributor or agent takes over. A solo session needs no form.

> Build **Clear a rail** in the RailScoring feature folders. Use the fixed rail and existing movement. The server awards one point after a clean forward crossing. Both clients show the same result. Add a success probe and a failed approach probe. Keep the rail and horse classes unchanged. If you need a new shared measurement, explain which case the current interface cannot decide. Include the branch, tested revision and commands when handing back.
