---
name: art-direction
description: Use for every player-visible design, implementation or review in Reincarnated as a Horse. Covers worlds and procedural generation, buildings, props, characters, materials, lighting, cameras, animation, VFX, menus, HUD and icons.
---

# Art direction

Make a miniature world a player would stop to admire, then give them a reason to call a friend over. Aim for **bold silhouettes, broad color shapes, soft light and a small surprise that belongs here**. Keep the [game’s humor](../../../docs/vision.md) deadpan. A carefully built restaurant with a serving hatch at muzzle height tells the joke before anyone reads a sign.

Apply this process even when the visible change comes from code, a generator, a default setting or an imported asset. For a revision, capture the current state and preserve what already works. For a review, inspect and report the same evidence without editing. For a concept, show the design at its intended size and identify what still needs an in-game test.

## 1. Look before making choices

Open the user's supplied references and choose relevant images from [Art/References](../../../Art/References/README.md) using the [reference guide](references.md). Inspect the images themselves. Choose a target for the overall composition and a close reference for the difficult detail. For a small change one image can answer both questions.

Name what the eye sees first, what leads it there and what stays quiet. Translate each observation into a choice you can check. For example, the shore curves back into view beyond the rider. Keep the next bend visible between reeds when two players ride side by side.

When references differ, follow the user's intended subject and mood. Separate permanent form from lens distortion, pose and lighting. If a reference is missing, identify the gap and follow the written brief. Never treat gameplay captures, Blender previews or validation images as visual targets. Keep new comparisons in `ValidationCaptures/Local/` and all reference images outside the game build.

## 2. Compose the whole frame

Start at the player's actual viewing distance. Decide what the player should notice first, what they can do next and what they might discover by lingering. For a new direction, compare two quick arrangements that differ in silhouette, spacing or light. Pick the one that best answers those questions at thumbnail size.

- **Shape.** Start with a dominant mass, a supporting shape and a few small accents. Use negative space to separate overlapping forms. Break a repeated rhythm where the eye should pause. A row of low roofs gives a single tall windmill its importance.
- **Depth.** Frame the near edge, give the action room in the middle and simplify the distance. Squint or inspect in grayscale. If the route, actor or selected control vanishes, change the surrounding values or spacing first.
- **Color and light.** Choose a color family from the reference. Reserve the strongest local contrast for the subject. Let broad light turn across facets, contact shadows ground objects and subdued distant values suggest air. Check shade as carefully as sunlight.
- **Craft.** Spend facets on a change of plane, silhouette or movement. Let pigment blend across a continuous surface. Keep purposeful cuts, markings and material boundaries crisp. Rotate the light to find accidental seams, noisy highlights and surfaces that all look like the same plastic.
- **Charm.** Show a cause for the memorable detail. A polished patch on the low gate tells you who keeps pushing it open. Remove the detail briefly. Keep it if it adds personality or clarifies use without stealing attention from play.

Put the result beside a neighboring asset or screen. Match scale, shadow softness, edge treatment and density of detail. Preserve local differences in climate, material, age and personality.

## 3. Check every part the change touches

| Area | Art direction and test |
| --- | --- |
| Terrain, water and vegetation | Follow slope, drainage and shelter. Group plants in families with gaps. Vary age and lean around shared growing conditions. Follow the bank and skyline across seams. Check a crowded seed, a sparse one and a boundary at travel speed. Fix the placement rule where repetition or blocked views recur. |
| Buildings, interiors and landmarks | Give the structure a recognizable roofline and a believable load path. Frame the entrance with light or open space. Approach from both directions, cross the threshold and look back. Check scale against an inhabitant and leave room for the camera. |
| Props, tools, vehicles and pickups | Make the working end obvious. Show how parts join, where weight rests and what moves. Test the actual grip, hitch, bite or impact. Compare idle, in-use and spent states at play size. A player should see which end of a cart to pull. |
| Characters, wildlife and outfits | Use [Character Art](../character-art/SKILL.md) for anatomy, expression, gait and fit. Check the face up close and the silhouette from behind. Keep limbs, equipment and the next action distinct when two actors overlap. |
| Sky, weather, lighting and camera | Use [Camera Systems](../camera-systems/SKILL.md) for motion and framing changes. Cross from shade into sun, turn toward the light and pass a foreground obstruction. Preserve the subject, horizon and next decision through exposure changes and camera recovery. |
| Animation, particles and feedback | Use [Game Feel](../game-feel/SKILL.md) for timing. Show anticipation, contact and settling. Shape dust from the surface and direction of travel. Watch several players trigger it together. The landing and next hazard must remain visible through the peak and decay. |
| Menus, maps, HUD, text and icons | Carry the same hierarchy and humor into the interface. Reuse nearby type, spacing and focus behavior. Give icons distinct silhouettes and pair color with shape or text. Check the smallest supported view, long labels, focus, disabled and error states over bright and dark scenes. Keep the route and other players visible during play. |

For a mixed feature, check the joins. A beautiful market stall still fails if its prompt covers the vendor, the cart clips the awning or the camera lands inside the roof.

## 4. Hold an art review before sign-off

1. **Compare.** Put the reference and result side by side at comparable scale and angle. For revisions include the original with the same camera, light, seed and pose where applicable. Inspect a thumbnail for hierarchy, normal size for play and a close view for construction.
2. **Try to break the composition.** Find the weakest angle or state. Ride past, turn back, watch a peer use it or navigate away and return. Check the busiest combination the change enables. For generated work record the seed and location. For motion inspect the worst frame and replay at speed.
3. **Make a specific critique.** Identify the most distracting mismatch, its likely cause and the smallest change that would improve it. “The pale gate disappears against the sky on approach” suggests lowering the horizon behind it or changing the gate value. “Needs polish” gives no direction.
4. **Revise and compare again.** Fix visible issues within scope, starting with composition and scale. Repeat the failing view and a second view that could regress. Retain the better version. Stop when the intended focus, action and distinctive detail survive the checks. Name any remaining difference you can demonstrate.
5. **Verify and show the work.** Use the [project checks](../../../docs/contributing.md#verify-the-candidate), including [rendered multiplayer measurement](../../../docs/contributing.md#rendered-gameplay-check) for runtime changes. Preserve the focal silhouette and simplify unseen or repetitive detail first if performance suffers. Provide the strongest comparison and the difficult view, plus motion evidence when timing matters. Distinguish observed results from untested claims.
