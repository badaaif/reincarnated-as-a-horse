# Reincarnated as a Horse

An early Unreal Engine 5.9 game project featuring Aster, a bay warmblood. The current milestone is an animated horse in Blender. The Unreal project is a starter project. It does not yet contain the horse, a playable level, or gameplay controls.

![Aster in the studio](Media/Aster-Rigged.png)

[Watch the walk, trot, and gallop preview](Media/Aster-Gaits.mp4)

## Explore the animation

Open [Aster-Gaits.blend](Art/Aster-Gaits.blend) in Blender 5.2 LTS and press Space in the viewport. The scene contains a 36-bone rig and three repeating actions at 30 fps. The camera follows the horse as it moves forward.

| Action | Timeline frames | Frames per stride |
| --- | --- | --- |
| Walk | 1–90 | 30 |
| Trot | 91–170 | 20 |
| Gallop | 171–260 | 15 |

Use the NLA Editor to edit the gait strips. The **Forward travel • metres** object controls translation. The preview cuts between gaits. The rig uses forward kinematics, and extreme poses can distort the shoulders and hips.

## Open the engine project

Open [ReincarnatedAsAHorse.uproject](ReincarnatedAsAHorse.uproject) in Unreal Engine 5.9. The engine is installed separately. The project enables Epic's experimental Unreal MCP plugin.

## Rebuild Aster

On Linux, put Blender 5.2 on PATH and run these commands from the repository root.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r Tools/requirements.txt
./Tools/build.sh
```

The scripts use the AI-generated coat reference in Art, construct the mesh and rig, solve the limb poses, and write build/Aster-Gaits.blend. The last two steps report stride repeatability and hoof contact. The tracked scene stays unchanged. To replace it with the rebuilt copy, run `blender -b build/Aster-Gaits.blend --python-exit-code 1 -P Tools/pack.py`.
