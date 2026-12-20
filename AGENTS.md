# Reincarnated as a Horse

## Daily workflow

When asked to play, build, catch up, suggest ideas or publish, follow [Play and build with friends](docs/contributing.md). Let players explore without unsolicited tasks or spoilers. For creative decisions, use the [vision](docs/vision.md). For priorities, use the [living roadmap](docs/roadmap.md). A player can choose any idea.

For ordinary builds, [verify the integrated commit](docs/contributing.md#verify-the-candidate) and automatically [publish it](docs/contributing.md#publish) when all required checks pass. A request for a PR or local work takes precedence.

## Gameplay performance

**80+ FPS is a hard minimum during gameplay.** For any change that can affect runtime performance, [measure a rendered multiplayer client](docs/contributing.md#rendered-gameplay-check) from the gameplay camera. Block automatic publication if performance falls below the floor or remains unverified.

## Slices

Before changing gameplay code, read [Build a slice](docs/slices.md). Keep a slice's code, assets and tests in its own feature folders, and attach it through `UPastureFeature`. Changes to shared files land separately.

## Art direction

Use **low-poly diorama** for the horse, other characters, props, and environments. Build miniature scenes with simple geometric forms, broad color areas, and soft lighting that separates overlapping shapes.

Use the existing Aster model as a reference for equine proportions, rigging, and gait timing. Translate its anatomy into a few distinct planes and keep the mane, tail, and legs readable in silhouette.

Review visual changes from the gameplay camera. At normal play size, the horse should stand out from the terrain, the path ahead should be clear, and players should be able to distinguish the walk, trot, and gallop.

## Environment references

Use the [PolyZ reference board](Art/References/PolyZ/index.html) when designing and reviewing environments. Apply these ideas to original low-poly dioramas. Keep the screenshots out of the game build.

- **Lighting and depth** — Use gaps in the [pine canopy](Art/References/PolyZ/01-sun-through-the-pines.jpg) to backlight Aster’s mane. Keep the detail of [distant ridges](Art/References/PolyZ/04-snow-above-the-meadow.jpg) above the horse’s silhouette.
- **Trail visibility** — Frame a [pale track](Art/References/PolyZ/02-a-clear-line-through-camp.jpg) with darker props. Follow the [shoreline curve](Art/References/PolyZ/03-a-trail-along-the-shore.jpg) to show the next turn and keep tall grass clear of the hooves.
- **Landmarks and terrain** — Let a [distinct roofline](Art/References/PolyZ/05-a-landmark-beyond-the-roofs.jpg) guide players toward a settlement. Shape [rock ledges](Art/References/PolyZ/06-faceted-rock-shelves.jpg) with a few broad planes.
