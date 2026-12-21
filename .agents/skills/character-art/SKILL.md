---
name: character-art
description: Design, build or review low-poly diorama characters for Reincarnated as a Horse. Use for playable horses, human NPCs, animals and creatures, including changes to faces, materials, clothing, accessories, rigs or animation.
---

# Character art

If starting here, read [Art Direction](../art-direction/SKILL.md) once for the shared reference and review process. Apply the passes below to the character within that scene.

A friend across the trail should recognize **who this is and what they are about to do**. Up close, they should discover a detail that makes the character worth watching. Give the joke a believable body. A horse taking its job as a waiter very seriously fits the [game’s vision](../../../docs/vision.md).

Open Naqeeb’s original [profile](../../../Art/References/Naqeeb/profile.png), [portrait](../../../Art/References/Naqeeb/portrait.png) and [turnaround](../../../Art/References/Naqeeb/sheet.png) for proportions, facets and color. Check the [bay model](../../../Art/RideNaqeeb/Naqeeb-Bay.blend) for the existing rig and gait timing. Use game captures and Blender renders only for validation. For other species, study their own anatomy and compare them beside Naqeeb for scale and style.

For a new character, work through the passes below in order. For a revision, capture the current result first, preserve the traits the player likes and start at the affected pass. Check the whole character again afterward. For a review, inspect the supplied work and report visible defects with the view, cause if known and smallest useful correction. Keep review-only requests read-only.

## 1. Decide what the player will notice

- Name the role, attitude, usual viewing distance and one action a friend should anticipate. Turn the attitude into a pose. A wary donkey plants its feet, draws its chin back and keeps one ear on the rider.
- Pick a distinguishing outline and a second cue visible from behind. A proud courier might have a high chin and a satchel that pulls one shoulder down. Hide the satchel and check that the posture still carries pride.
- Compare the supplied views at the same body height. Mark stable landmarks such as eye line, shoulder, hip and ground contact. Separate pose, perspective, shadows and rim light from permanent shape and pigment. Where views disagree, choose a consistent volume and record the tradeoff.

For a new design, try two silhouettes that differ in proportion or posture. Compare them at the same size beside an existing cast member. Choose the one that communicates the role fastest and still looks distinct when both wear the same colors.

Proceed when you can point to the shapes that convey the idea in the player's usual view. For a concept, show the pose and those shapes in a sketch or blockout.

## 2. Make the body work in silhouette

Block the head, chest and pelvis first. Place joints, support points and the line of weight before adding surface detail. At rest, trace weight through the load-bearing limbs to the ground. In motion, show where the weight is going next.

Inspect a solid silhouette at play size from the front, both sides, rear and gameplay angle. Turn through three-quarter views to catch a flat cheek, vanishing limb or paper-thin tail. Check the gaps between chin and chest, hands and hips, legs and trailing shapes. Move the pose or change the mass where an accidental overlap hides the action.

- **Horses and animals.** Follow bone landmarks through the shoulder, rib cage and haunch. Keep the bend of the knee or hock and the planted hoof clear. From behind, leave enough space around the tail to see which leg pushes off.
- **People.** Give the head, hands and feet enough size to show gaze, gesture and stance. Try the working pose with the actual tool. Fingers should wrap the handle and the elbow should have room to move.
- **Invented creatures.** Decide how they balance, turn and reach. Trace each unusual appendage to a joint or supporting mass. Show one pose that proves how it works.

Remove the color and equipment. If the character loses its identity or the pose changes meaning, revise the large shapes before detailing.

## 3. Spend detail where it changes the expression

Use broad planes on quiet masses. Turn a plane at a change of anatomy, a fold under tension or a contour that catches light. Under a moving soft light, merge tiny facets that flicker across a calm surface. Add geometry where a corner changes the silhouette, catches a highlight or supports a bend.

- **Face.** Aim the gaze at a real target. Set eyes into sockets, shape lids around them and use brow, cheeks, ear angle and mouth corners to support the same expression. Check each eye in profile and both together from the front. For side-facing eyes, respect the species’ field of view.
- **Hair, mane, feathers and tails.** Draw the sweep from root to tip. Group strands into unequal, overlapping masses that taper. Vary spacing where the flow changes direction. Turn the model around to check roots, exposed gaps and the shape between locks. Keep stray strands only where they improve the outline at play size.
- **Asymmetry.** Give it a cause, such as a forelock pushed aside by an ear or fabric pulled by a strap. Keep paired joints and attachment points predictable for rigging.

Check the neutral face and the strongest expression in three-quarter view. Cover the mouth. The remaining features should still suggest the intended mood.

## 4. Give each edge a reason

Read the character in grayscale at gameplay size. Separate the face or working hands from nearby shapes by value. Give the eye a quiet area between accents. Check sun, open shade and a busy background. If the brightest buckle steals the gaze, reduce its contrast before increasing contrast everywhere else.

| What creates the edge? | How to treat it |
| --- | --- |
| A distinct marking, hem or cut of cloth | Draw a deliberate boundary that follows the volume around the far side. |
| Pigment changing across one surface | Carry the blend across adjoining faces and material slots. Inspect every selectable color at the seam. |
| A fold, nostril, overlap or inset | Shape the depth and let light reveal the edge. Rotate the light to catch shadows baked into the color. |
| Two different materials with similar color | Separate them through highlight width and roughness. Keep leather, cloth and polished lenses distinct in shade. |

**Study the muzzle** when changing a face or coat. Inspect the [original portrait](../../../Art/References/Naqeeb/portrait.png). Trace the white blaze, then the brown-to-charcoal transition. The blaze keeps its pointed edge. The coat darkens gradually around the nostril. The rounded tip turns into a thin lip line that rises at the corner. Those three edges each do a different job.

If a seam returns only after a coat change, inspect the exported vertex data and the runtime material overrides on both sides. If it appears only under moving light, check normals and smoothing first. Repeat the failing view after the fix.

## 5. Fit the costume and direct the motion

For wearables, mark the support points on the body. Show what holds the piece up, where it presses and which parts hang free. Make the exaggeration easy to name. Oversized glasses can be funny while each lens still covers its horse’s eye. Shape the bridge to span the brow, check both pupils through the lenses and turn the head to expose floating arms or buried rims.

For animation, inspect anticipation, contact, full extension and recovery, then play at normal speed. Follow planted feet against a fixed ground mark. Look for sliding, collapsing joints, changing volume and hair that moves before its root. Stagger loose parts behind the action and let them settle. A friend should be able to tell a walk from a trot or gallop with sound and labels off.

Exercise every affected outfit, color and body variant through the relevant clips and transitions. Include the bare body, the bulkiest compatible combination and the return to defaults. Check a second player's view and a late join for replicated appearance. For Naqeeb, use the [project checks](naqeeb.md).

## 6. Review the result in context

1. Match the original camera, framing, pose and light for comparisons. For a new design, compare against the brief and reference angles. Inspect the source and the imported asset for missing colors, unexpected smoothing, scale changes and detached parts.
2. Watch from the normal gameplay camera and from another rider approaching, passing and riding away. Check against light ground and dark trees. Keep the path visible. Freeze the least flattering frame and identify the first thing that looks wrong.
3. Correct the earliest failing pass. Repeat that view and check the opposite side and the moving character. If a change only helps the portrait while harming play, revise it.
4. Follow the [project verification requirements](../../../docs/contributing.md#verify-the-candidate) for the actual change. For runtime work, measure the [rendered multiplayer performance floor](../../../docs/contributing.md#rendered-gameplay-check).

Before sign-off, name the strongest remaining objection a character artist could demonstrate in a frame. Be specific enough to reproduce it. “The far ear disappears behind the crown at a trot” gives the next pass a target. Fix visible defects within scope and repeat the check. Report any unresolved mismatch alongside the evidence.

Hand off a representative gameplay view, a close view of the changed detail and motion evidence for moving parts. State what changed, what you checked and what remains uncertain. For concept-only work, label the concept and leave rig, import and performance claims for the playable build. A reference image alone cannot establish exact mesh topology.
