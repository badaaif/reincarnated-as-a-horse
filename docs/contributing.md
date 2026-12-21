# Play and build with friends

Use these instructions when a player asks to play, build, catch up or find inspiration. The phrases below are examples of requests to a coding agent. The agent runs the commands in this repository. Players currently need a source checkout and Unreal Engine. A packaged launcher is a [future goal](roadmap.md#someday). For the reasoning behind these choices, see the [workflow design](superpowers/specs/2026-12-20-daily-play-design.md).

## Let's play

1. Fetch `origin/main`. Keep unfinished work intact. Fast-forward a clean local main when possible. For a dirty, divergent or feature checkout, play from a separate clean checkout of the requested revision. Never discard someone's work to start a session.
2. Confirm the host and client use compatible builds. If the host is behind, use its revision for this visit or offer a local session. Keep an ongoing gathering running.
3. Follow [Run local multiplayer](../README.md#run-local-multiplayer). Build on first use and after changes to the engine, project settings or source. Join the configured host. With no host, start a loopback server and join it locally. Confirm the client entered the map. On failure report the failed step and log location.
4. Leave the player in the game. Save briefings, suggestions and spoilers for when they ask.

## What's new?

Read the integrated Git history since the player's last known revision. If that revision is unknown, say which range you used. Summarize what they can try and where to find it. Distinguish available features from experiments behind a flag. Leave the punchline for the player to discover.

## Inspire me

Look at recent changes, the [vision](vision.md) and the [roadmap](roadmap.md). Suggest a few things a friend could try tonight, including one response to someone else's creation. For example, after a friend adds a toll bridge, offer to build a suspiciously cheap ferry. Wait for a choice before editing.

## Let's build

1. Turn the idea into one action and one observable result for another player. Check the [ordered backlog](backlog.md), [playtest slices](module-map.md) or [wider catalog](world-slices.md) if useful. Ideas outside these lists are welcome.
2. Follow [Build a slice](slices.md) for isolation, ownership, integration and probes. Infer routine details. Ask only about decisions that change the player's intent or another contributor's work.
3. Keep the server responsible for shared outcomes. Give clients immediate feedback and an explanation for rejected actions. With a temporary prop or test level the slice should work without another contributor's unfinished feature.
4. Commit only the intended changes on the feature branch. Explain the visible behavior in the commit message. Update the owning guide if a rule changed and the roadmap only if priorities changed.

## Verify the candidate

Fetch and integrate the latest remote main on the feature branch. Review the full diff against that base. Test the exact commit to publish. Each new commit or integration invalidates earlier results.

For code, content, configuration or build changes, run these checks in an isolated checkout with the default arena and its editor closed. Use a cold build so the standalone tests load the current module. Run the network tests one at a time or give each server a unique `PORT`.

```sh
./Tools/server.sh build-cold
./Tools/test-unit.sh
./Tools/test-server.sh
./Tools/test-server.sh RailFixture RailJumpProbe
./Tools/test-server.sh RailFixture RailBlockProbe
./Tools/test-server.sh RideNaqeebProbe
```

Require a successful build, every expected test accounted for, and both clients passing each probe. Run all additional gameplay probes documented by the affected slices, including successful and rejected actions. Check late joins for persistent session state and a restart when changing saved data. For runtime or visual changes, also run the [rendered gameplay check](#rendered-gameplay-check). For documentation alone, check instructions against the checkout, relative links, anchors and `git diff --check` against the base.

### Rendered gameplay check

Use the [gameplay performance requirement](../AGENTS.md#gameplay-performance). Record the candidate commit, hardware, build, resolution, quality settings, map, enabled features and player count. Compare with the same setup on the baseline where one exists. For the first measurement, save the result as the baseline. Keep the normal gameplay camera. A client using `-nullrhi` can supply the second player but cannot provide rendering measurements. Frame caps used by headless probes apply only to those probes.

1. Warm up the level, shaders and assets. Start recording client frame times before the action. Use Unreal's CSV profiler or an equivalent frame-time capture. Keep resolution and graphics settings fixed.
2. Ride the approach, perform the action and watch a second horse do it. Include the busiest view introduced by the change. Measure at least 20 seconds of continuous play, repeating the action if needed. Keep gameplay stalls in the sample.
3. Check every rolling group of 80 consecutive frame times. A group over 1,000 ms fails the sustained floor. Report the slowest group, the 99th percentile and the longest frame. Investigate hitches even when the sustained rate passes.
4. If the run fails, profile the slow scene, fix the bottleneck and repeat under the same conditions. Mark absent measurements as unverified. Averages alone cannot establish a pass.

For a repeatable arena run, start these processes in separate terminals from the same build. Start the last client after the rendered client has loaded the arena. Both horses then approach the rail and jump. Use an unused port if another session is running.

```sh
PORT=17778 ./Tools/server.sh run -PastureFeatures=RailFixture,RailJumpProbe
```

```sh
./Tools/server.sh join 127.0.0.1:17778 -PastureFeatures=RailFixture,RailJumpProbe -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -NoVSync -ExecCmds="t.MaxFPS 240" -csvCaptureFrames=7500 -ExitAfterCsvProfiling -stdout
```

```sh
./Tools/server.sh join 127.0.0.1:17778 -PastureFeatures=RailFixture,RailJumpProbe -nullrhi -ExecCmds="t.MaxFPS 60" -stdout
```

Confirm both clients logged a passing jump. Read the rendered client's CSV path from its log. Use the `FrameTime` column in milliseconds and exclude startup and loading. Extend the capture if it missed the action or has too little gameplay. Stop the peer and server after the run. The arena establishes a reference for movement. Profile a new biome or mechanic in its own scene as well.

## Publish

For normal development, automatically push the tested commit to remote `main` when all required checks pass. No extra “ship it” prompt is needed. If the user requests a PR, push the feature branch and open the PR instead. Respect repository protections and instructions to keep work local.

- **Remote moved.** Fetch again. Integrate the new tip into the isolated branch, review the combined change and repeat the checks. Use a normal fast-forward push. Never force-push main.
- **Failure or missing check.** Keep the work on its branch. Diagnose, fix and retest. For an unresolved conflict, missing permission or unavailable measurement, report the blocker. Do not publish to main. An explicitly requested review PR can document an unresolved check.
- **Success.** Verify the remote contains the tested commit. Report what to try, test results and the commit or PR link. A Git push makes source available on the next sync. It does not update a running server or a friend's open client.
