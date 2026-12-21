import bpy as b, json, os, numpy as np
from mathutils import Vector

s = b.context.scene
s.frame_set(1)
s.render.fps = 30
rig = next(o for o in s.objects if o.type == "ARMATURE")
rig.animation_data.action.use_fake_user = True
rig.animation_data_clear()
for pb in rig.pose.bones:
    pb.matrix_basis.identity()
    pb.rotation_mode = "QUATERNION"
s.timeline_markers.clear()
body = next(i for i in s.objects if i.name.startswith("Naqeeb"))
groups = body.vertex_groups
for v in body.data.vertices:
    x, z, y = v.co
    if y > 0.94:
        continue
    suf = ".L" if z < 0 else ".R"
    keep = (
        ["Scapula", "UpperArm", "Forearm", "Cannon.F", "Pastern.F", "Hoof.F"]
        if x < 0
        else ["Thigh", "Gaskin", "Cannon.H", "Pastern.H", "Hoof.H"]
    )
    keys = [groups[n + suf].index for n in keep]
    weights = {g.group: g.weight for g in v.groups}
    strength = min(1, (0.94 - y) / 0.15)
    total = sum(weights.get(i, 0) for i in keys)
    if total > 0.001 and total < 0.9999:
        for i, w in weights.items():
            groups[i].add(
                [v.index],
                w * (1 - strength + (strength / total if i in keys else 0)),
                "REPLACE",
            )
zone = body.vertex_groups.new(name="Shoulder and hip smoothing")
v = np.array([v.co[:] for v in body.data.vertices])
x, y, z = v.T
amount = np.rint(
    50
    * np.clip((z - 0.70) / 0.28, 0, 1)
    * np.clip((1.78 - z) / 0.29, 0, 1)
    * np.clip((abs(x) - 0.16) / 0.19, 0, 1)
)
for i in range(1, 51):
    zone.add(np.flatnonzero(amount == i).tolist(), i / 50, "REPLACE")
mod = body.modifiers.new("Muscle transitions", "SMOOTH")
mod.factor = 0.78
mod.iterations = 19
mod.vertex_group = zone.name
b.context.view_layer.objects.active = body
b.ops.object.modifier_move_to_index(modifier=mod.name, index=1)
b.context.view_layer.objects.active = rig
carrier = b.data.objects.new("Forward travel • metres", None)
s.collection.objects.link(carrier)
for o in list(s.objects):
    if o == rig or o.type in ["LIGHT", "CAMERA"] or o.name.startswith("Seamless"):
        o.parent = carrier
cam = s.camera
cam.location = (-1.55, -11.2, 1.48)
cam.rotation_euler = (
    (Vector((0.02, 0, 1.12)) - cam.location).to_track_quat("-Z", "Y").to_euler()
)


import sys

sys.path.insert(0, os.path.dirname(__file__))
from strides import animate

animate(s, rig, carrier, json.load(open("poses.json")))
s.render.filepath = "//Naqeeb-Gaits-"
s.render.resolution_x = 1440
s.render.resolution_y = 960
s.render.use_persistent_data = True
s.frame_set(2)
s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=os.getcwd() + "/Naqeeb-Gaits.blend", compress=True)
