# Reincarnated as a Horse

## Temporary workflow while we build the foundation

Follow these steps whenever you start or resume changes. They stay in effect until the project owner removes this section. Honor requests to keep work local or PR-only.

1. Fetch `origin/main` and list all open PRs. Give each diff a quick review for regressions and conflicts. Check CI and unresolved reviews. Leave drafts and blocked PRs open, report why, and continue with the others.
2. For each ready PR targeting `main`, merge the reviewed commit into a clean branch based on the latest `origin/main`. [Verify the result](docs/contributing.md#verify-the-candidate) and confirm the PR head still matches what you reviewed. If it changed, restart the review with the new head. [Publish the verified commit to main](docs/contributing.md#publish) before taking the next PR.
3. Fetch `origin/main` again, even if no PRs merged. Start new work from that tip. For work in progress, preserve local edits and rebase your unpublished commits onto that tip. Merge `origin/main` into shared branches to preserve their history.
4. Fetch again before publishing your changes. If `main` advanced, [integrate and repeat verification](docs/contributing.md#publish) before pushing.

## Daily workflow

When asked to play, build, catch up, suggest ideas or publish, follow [Play and build with friends](docs/contributing.md). Let players explore without unsolicited tasks or spoilers. For creative decisions, use the [vision](docs/vision.md). For priorities, use the [living roadmap](docs/roadmap.md). A player can choose any idea.

For ordinary builds, [verify the integrated commit](docs/contributing.md#verify-the-candidate) and automatically [publish it](docs/contributing.md#publish) when all required checks pass. A request for a PR or local work takes precedence.

## Project skills

Open the relevant guide in [`.agents/skills/`](.agents/skills/) as needed. Follow this project's slice layout, multiplayer rules and verification steps when adapting examples.

- **Unreal Engine** — [C++ Gameplay](.agents/skills/unreal-cpp-gameplay/SKILL.md) and [Behavior Trees](.agents/skills/unreal-behavior-trees/SKILL.md)
- **Riding and feedback** — [Game Feel](.agents/skills/game-feel/SKILL.md), [Audio Design](.agents/skills/audio-design/SKILL.md), [Camera Systems](.agents/skills/camera-systems/SKILL.md) and [Physics Tuning](.agents/skills/physics-tuning/SKILL.md)
- **World and characters** — [Game AI](.agents/skills/game-ai/SKILL.md) and [Procedural Generation](.agents/skills/procedural-gen/SKILL.md)
- **Experiments** — [Prototype Fast](.agents/skills/prototype-fast/SKILL.md)

These guides and their references come from [awesome-gamedev-agent-skills v3.1.0](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/2edd54a2af7234030770e862b155057df79988be/skills) under the [Apache 2.0 license](.agents/skills/LICENSE). See the [upstream notice](.agents/skills/NOTICE).

## Gameplay performance

**80+ FPS is a hard minimum during gameplay.** For any change that can affect runtime performance, [measure a rendered multiplayer client](docs/contributing.md#rendered-gameplay-check) from the gameplay camera. Block automatic publication if performance falls below the floor or remains unverified.

## Slices

Before changing gameplay code, read [Build a slice](docs/slices.md). Keep a slice's code, assets and tests in its own feature folders, and attach it through `UPastureFeature`. Changes to shared files land separately.

## Art direction

Use **low-poly diorama** for the horse, other characters, props, and environments. Build miniature scenes with simple geometric forms, broad color areas, and soft lighting that separates overlapping shapes.

Read [Character Art](.agents/skills/character-art/SKILL.md) before designing, building or reviewing a playable character, NPC, animal or creature. Use it for character revisions too, including faces, materials, outfits, rigging and animation.

Review visual changes from the gameplay camera. At normal play size, the horse should stand out from the terrain, the path ahead should be clear, and players should be able to distinguish the walk, trot, and gallop.

## Environment references

Use the [PolyZ reference board](Art/References/PolyZ/index.html) when designing and reviewing environments. Apply these ideas to original low-poly dioramas. Keep the screenshots out of the game build.

- **Lighting and depth** — Use gaps in the [pine canopy](Art/References/PolyZ/01-sun-through-the-pines.jpg) to backlight Naqeeb’s mane. Keep the detail of [distant ridges](Art/References/PolyZ/04-snow-above-the-meadow.jpg) above the horse’s silhouette.
- **Trail visibility** — Frame a [pale track](Art/References/PolyZ/02-a-clear-line-through-camp.jpg) with darker props. Follow the [shoreline curve](Art/References/PolyZ/03-a-trail-along-the-shore.jpg) to show the next turn and keep tall grass clear of the hooves.
- **Landmarks and terrain** — Let a [distinct roofline](Art/References/PolyZ/05-a-landmark-beyond-the-roofs.jpg) guide players toward a settlement. Shape [rock ledges](Art/References/PolyZ/06-faceted-rock-shelves.jpg) with a few broad planes.
