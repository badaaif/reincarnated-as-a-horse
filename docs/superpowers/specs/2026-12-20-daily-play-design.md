# A daily game we build together

**Design decision, 20 December 2026.** A friend should be able to join the game, notice something funny, build it with a coding agent and let everyone discover it on their next visit. A night spent just playing counts.

Use this record to review changes to the workflow. For day-to-day steps, follow the [contribution guide](../../contributing.md).

## The first evening

Horses meet at a trailhead. One friend builds a rail. Another leads the group to it through the pines. Both see a clean jump score once. Someone adds a dinner bell that goes off halfway through a race. Whether the racers stop for dinner is up to them.

The first milestone needs a readable route, a working jump, a reason to return to the same place and two clients that agree on what happened. A permanent economy, a world editor and a launcher can come later.

## How a session works

Players start with Unreal and a local copy of the project. On “Let's play”, the agent preserves unfinished work, syncs a clean checkout, builds when necessary and joins a compatible server. With no host configured, start a local session. Let people explore without a briefing. Offer recent changes or ideas only on request.

On a build request, keep one player action in one independently testable slice. Give each friend their own checkout, assets, test space and a small interface to the rest of the game. The server decides changes to the shared world. Each client presents the result. A coding agent edits the repository. A future in-game agent can only request actions its player may perform.

## Publication and failure

For a normal contribution, the agent integrates the latest remote main, checks the exact candidate and pushes automatically on success. A competing change invalidates the check result. Retry against the new tip. Missing checks, unresolved conflicts, rejected permissions or a failing build leave the work isolated. A request for a PR uses a review branch instead. Publishing code never restarts a live session.

The [gameplay performance floor](../../../AGENTS.md#gameplay-performance) applies to rendered clients. Verify it independently of the headless tests. A later launcher should deliver matching, tested client and server builds and preserve a last-known-good build. Friends who want to code can still use the source checkout.

## Decisions that stay local

For [parallel development](../../module-map.md), a contributor can build a single bell, a foggy crossing or a new race rule without settling the whole world's geography. Use a fixed target, a short test level or a temporary supply of items. Extract a common rule when multiple features need to agree on it. Keep changes to shared files separate.

The [roadmap](../../roadmap.md) tracks a few current outcomes. The [slice catalog](../../world-slices.md) offers independent starting points. Neither assigns people work. Git history records shipped changes.

## How we know it works

- Two friends build a bell and a forest trail separately. Neither edits the shared map. They can demonstrate both together after integration.
- Both players see the same world state. A rejected action leaves it unchanged. A late joiner sees current state without hearing old bells.
- Two agents try to publish at once. The second tests again with the first change included. A failed test leaves remote main untouched.
- A friend starts play while working on an unfinished biome, keeps the local edits and sees no spoilers unless they ask.
