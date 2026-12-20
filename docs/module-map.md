# Reincarnated as a Horse — parallel development plan

Give each friend and their coding agent a **vertical slice** they can play and demonstrate with two clients. They own the whole player action, including any controls, art, server decisions, multiplayer updates, feedback and tests it needs. The team can review and merge each slice separately.

The first shared playtest is simple. One horse places a rail. A friend follows the trail to it without voice directions, clears the rail and gets one point. Both players see the result.

## 0. Share one working starting point

The [prototype](../README.md#run-local-multiplayer) has a temporary arena, cone markers, four gaits and jumping. Keep those working while features grow around them.

1. Have one integrator gather the Unreal source, project settings, required assets, [art guidance](../AGENTS.md), launch scripts and test into a reviewed baseline commit. Check that a fresh checkout can build and run [the two-client test](../Tools/test-server.sh). Share that commit with every contributor.
2. Agree on the first rail's dimensions, origin and forward crossing direction. Prove it can be jumped at a gallop with the current movement settings. Give both rail teams the same small rail actor or fixture with a plain box and a way to spawn it at a fixed position. Keep ownership and scoring out of the fixture.
3. Pick one person to assemble the shared arena. Agree on where each feature attaches to the horse or arena. Put those few connections in one integration change if multiple agents would otherwise edit [Pasture.cpp](../Source/HorseGame/Pasture.cpp).

[Build a slice](slices.md) describes the baseline's rail fixture, feature integration points and tests.

The horse and trail teams can start from the baseline while the rail teams agree on the fixture. A permanent map layout, a general building framework and a complete save system can wait.

## 1. Start these slices in parallel

| Slice | What the friend and agent deliver | What lets them work alone | Two-player acceptance test |
| --- | --- | --- | --- |
| **Ride Aster** | Show the rigged horse, match the existing gaits and jump to animation, and tune the chase view. | Use the current movement and replicated gait in the empty arena. | Each player can distinguish the other's walk, trot and gallop and see the jump land. |
| **Place a rail** | Preview a rail, place it, reject overlaps, and let its owner remove it. Show why a request failed. | Use the box rail, cone horses and temporary session ownership. | Both players see one rail after competing requests for the same spot. A guest cannot remove it. |
| **Clear a rail** | Detect a valid crossing on the server, count one point per clean attempt and show the result to both players. | Spawn the agreed rail at a fixed position. No editor or placement controls needed. | One jump scores once. Riding around the end or touching the rail earns nothing. |
| **Find the jump** | Build a short original pine trail, a visible turn and a recognizable destination using the [reference board](../Art/References/PolyZ/index.html). | Build in a separate test level with a marker at the destination. | A friend can find the marker without voice directions. Check the route from the chase camera. |

With fewer contributors, start with **Place a rail** and **Clear a rail**. They can deliver a playable activity using the existing cones. With more contributors, add another independent action such as **Race a friend** using two fixed gates and a shared finish time.

## 2. Join the slices in one playtest

Merge each passing slice as it becomes ready. Keep the fixed rail for scoring tests. In the shared arena, run the same scoring logic on a player-placed rail at the end of the trail. A newly placed rail should work immediately, and a removed rail should stop scoring. Test the combined experience with a late joiner as well.

Keep the interfaces small. Placement decides whether a rail can exist and who may remove it. Scoring observes the rail and the horse's crossing. It has no reason to know who made the rail or how the placement preview works. The horse visuals read movement and gait without deciding points. If two slices need the same rule, give it one owner and test it through the interface both use.

## 3. Grow the next round around new player actions

| Next slice | Starts from | Proof it works |
| --- | --- | --- |
| **Return to my course tomorrow** | Place a rail | Restart the server. The rail and its owner survive, and a different player cannot claim it. Introduce stable identity and saving here. |
| **Invite a friend to build** | Place a rail | Grant and revoke editing rights during a session. A revoked editor's next edit fails. Use stable identity when grants must survive a restart. |
| **Ask my AI agent to build** | Place a rail | An in-game MCP tool requests the same placement as the player. Occupied spots and forbidden edits fail in both paths. |
| **Complete a course** | Clear a rail | With two fixed rails, crossing in order completes the course once. Skipping the first does not. Then try player-placed rails. |

These can start independently as soon as their own prerequisite lands. Revisit [world layout](game-design.md) after watching friends find each other and build together.

## How friends and coding agents contribute

- Use one branch and isolated checkout per slice, based on the shared commit. Each friend reviews their agent's work and owns one pull request.
- Keep feature code, assets and tests together by name. For example, the placement team owns `Source/HorseGame/Features/RailPlacement/`, `Content/Features/RailPlacement/` and its own test files. Start inside the existing HorseGame module.
- Give a shared file one editor at a time, especially the main map, shared Blueprints, project settings and the horse class. If a slice needs a shared change, agree on the smallest interface and land it separately. Keep working with the local fixture in the meantime.
- Include a short demo, a failure case, the two-client test result and any remaining assumptions in the pull request. The movement test checks galloping and jumping. Each slice needs its own gameplay check too.
- A coding agent contributes source and assets for review. An in-game agent acts on behalf of a player through approved game actions. Contributors can start coding today without waiting for in-game MCP tools.

### Copy this brief for each agent

```text
Slice and owner:
Player action to demonstrate:
Starting commit and branch:
Owned files and folders:
Existing interface or fixed test setup:
What the server decides and what both players see:
One success case and one rejected or failed action:
How to test with two clients:
Shared change to coordinate, if any:
```

## Coverage checklist

Use the original ten responsibilities to review each slice. Only implement what the player action needs.

- **Multiplayer, horse movement, world and travel** — Who acts, where does it happen and what does another player see?
- **Building and ownership, game rules** — Who can make the change and what counts as success?
- **Content library, creator tools, presentation** — What can the player use and how can they tell what happened?
- **Saving and recovery, hosting and testing** — What survives a restart and how can a friend reproduce the result?
