# Reincarnated as a Horse

Players live as horses in a low-poly multiplayer world. They can use their own AI agents through MCP to build places for other horses to explore.

## What exists today

The [Unreal prototype](../README.md#run-local-multiplayer) supports steering, braking, four gaits and jumping in a temporary arena. Cone markers stand in for horses. Aster’s model and animations live in Blender.

## First visit | Open question

Two friends are galloping together. One has built a forest course with their agent. How does the other horse reach it?

- **Connected parcels** let the pair follow a trail straight onto the course. Neighbours need to agree on where the trail meets each boundary.
- **Separate worlds** let the builder reshape the whole course independently. Friends need a way to travel together through a gate or invitation.
- **One shared landscape** lets several builders shape the same trail. The game needs rules for conflicting edits, such as removing a bridge another player built.

A useful first playtest would be to have one horse lead the other to the first jump without explaining the route over voice chat.
