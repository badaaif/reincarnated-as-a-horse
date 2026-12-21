"""Write Naqeeb's rest joints for the offline dance tests, in Unreal component space (cm).

Run: blender -b Art/Naqeeb-Diorama.blend --python-exit-code 1 -P Tools/DateGrove/rest_pose.py
"""

from pathlib import Path

import bpy

rig = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
lines = []
names = [bone.name for bone in rig.data.bones]
for bone in rig.data.bones:
    x, y, z = bone.head_local * 100
    # Unreal's FBX import mirrors Y and turns dots in bone names into underscores.
    parent = names.index(bone.parent.name) if bone.parent else -1
    assert parent < len(lines)
    lines.append(f"{bone.name.replace('.', '_')} {parent} {x:.3f} {0 - y:.3f} {z:.3f}")
out = Path(__file__).with_name("rest-pose.txt")
out.write_text("\n".join(lines) + "\n")
print(f"wrote {len(lines)} joints to {out}")
