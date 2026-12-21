# Would they stay on Friday?

Use this sheet for [Four Idiots and a Cart](first-playable.md). These are hypotheses and a blank record. No human playtest results are implied.

## Before inviting friends

- Clear the [project checks](../contributing.md#verify-the-candidate). Run the same build on the dedicated server and all four clients. Check two players and four. Record the candidate, flags, hardware, map, screen settings and latency.
- Put all four horses, five bales and the moving cart near the seesaw. Capture from a real gameplay camera before the action, including a launch, a pile-up and recovery. After warm-up measure at least 20 continuous seconds. Every rolling 80 frames must fit in 1,000 ms. Report the worst window, P99 and longest frame. A headless peer can supply input only. The globe benchmark cannot stand in for this scene.
- Verify that everyone can get free, stand, mute sound and leave. A self-rescue must not clear someone else's construction. Repeat with a disconnect mid-tow and a late join after a reset.
- Ask before recording people. A note with a timestamp is enough. Do not give players the joke examples from the design notes.

## Run the session

1. **Five minutes alone.** Offer a separate empty-field session. Let the player discover the body and camera. Record what they repeat after learning the controls. Do not count this against group time.
2. **Two friends.** Check whether a glance, a withheld call or a crouch communicates intent without voice. Can both tell the difference between an offered tow and a refusal? Record confusion as carefully as laughter.
3. **Four friends, fresh field.** Start the clock when everyone has control. Say only “The field is yours. Stop whenever you like.” Allow the control reference. No goals, prizes, narrator, demonstration or timer on screen. Avoid telling them to try the cart.
4. Let the group stop, restart or ignore the toys. Step in for distress, a broken connection or an inescapable lock. Mark prompted actions separately. Do not extend a bored session to meet a target.
5. Ask individually what they would show an absent friend, what they thought happened, what felt unfair and which thing they would remove. Offer a chance to keep playing. Note who initiates another round or returns another day.

## What to record

| Observation | Initial target | Counting rule |
|---|---|---|
| First genuine laugh | Within 60 seconds | Start at shared control. Note the trigger and whether it was someone's choice or a bug. |
| Self-directed play | At least 20 minutes | Exclude setup and facilitator instructions. Note early exits and whether one person did all the work. |
| Invented activities | At least three | A new rule the group invents or repeats counts. Three attempts at one stunt count once. |
| Unexpected funny interactions | At least five per session | Log different cause-and-effect chains. Note who did it, who noticed and who could respond. |
| Communication and sabotage | Observe, without a quota | Record requests, silent coordination, rescues, reversals and a joke that stopped being welcome. |
| Voluntary extra play | Yes | Someone chooses another attempt after being free to stop. Include developers after work. |
| Voluntary return | Yes | Someone asks to play tomorrow or independently schedules another session. Separate intent from an actual return. |

The targets guide iteration. An unwilling passenger trapped in a cart is a failure even if three spectators laugh. A group quietly engineering a ridiculous counterweight can be having an excellent time. Ask them.

## Copy for each session

- Build, map, settings, feature flags, host, players, latency and prior experience
- First laugh and cause, active minutes, activities invented, distinct surprises
- Who leads, who gets left out, first confusing input, first unfair moment, time to recover
- Worst rolling 80 frames, P99 frame, longest frame and log location
- Chose to continue, asked to return, actually returned
- One interaction to keep, one to change or cut, one variable for the next session

| Time | Player intent | Inputs and objects | What the others perceived | Recovery and replay | Keep, change or cut |
|---|---|---|---|---|---|
| | | | | | |

**Decision.** If the friends need assignments to stay, remove friction or improve a single toy and rerun. If they invent activities but one player gets trapped, fix agency first. When different groups voluntarily repeat a trick and can explain the outcome, preserve it as a regression case. Try the [next experiment](playground.md) in isolation. Only consider turning a repeated discovery into a mission once it remains fun with the objective switched off.
