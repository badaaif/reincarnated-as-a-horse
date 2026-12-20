import bpy as b, math, json, os, numpy as np
from mathutils import Vector, Quaternion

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
body = next(i for i in s.objects if i.name.startswith("Aster"))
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


def linear(act):
    for layer in act.layers:
        for st in layer.strips:
            for bag in st.channelbags:
                for fc in bag.fcurves:
                    for k in fc.keyframe_points:
                        k.interpolation = "LINEAR"


ad = rig.animation_data_create()
track = ad.nla_tracks.new()
track.name = "Gaits • repeat each stride"
start = 1
dist = 0
for name, N, stride, reps, frames in json.load(open("poses.json")):
    s.timeline_markers.new(name, frame=start)
    act = b.data.actions.new("Aster | " + name)
    ad.action = act
    act.use_fake_user = True
    for k, poses in enumerate(frames + [frames[0]]):
        for n, a in poses.items():
            pb = rig.pose.bones[n]
            inv = pb.bone.matrix_local.to_3x3().inverted()
            pb.rotation_quaternion = Quaternion(
                inv @ Vector((0, 1, 0)), math.radians(a[0])
            )
            if len(a) == 2:
                pb.rotation_quaternion = (
                    Quaternion(inv @ Vector((1, 0, 0)), math.radians(a[1]))
                    @ pb.rotation_quaternion
                )
            pb.keyframe_insert("rotation_quaternion", frame=k + 1, group=n)
            if len(a) == 3:
                dp = Vector((a[1] / 225, 0, -a[2] / 225))
                if n != "Pelvis":
                    dp = Quaternion((0, 1, 0), -math.radians(poses["Pelvis"][0])) @ dp
                pb.location = inv @ dp
                pb.keyframe_insert("location", frame=k + 1, group=n)
    linear(act)
    ad.action = None
    st = track.strips.new(name, start, act)
    st.repeat = reps
    st.frame_end -= 0.05
    st.extrapolation = "NOTHING"
    st.blend_type = "REPLACE"
    carrier.location.x = -dist
    carrier.keyframe_insert("location", frame=start)
    dist += stride * reps
    start += N * reps
carrier.location.x = -dist
carrier.keyframe_insert("location", frame=start)
linear(carrier.animation_data.action)
s.frame_start = 1
s.frame_end = start - 1
s.frame_set(1)
s.render.filepath = "//Aster-Gaits-"
s.render.resolution_x = 1440
s.render.resolution_y = 960
s.render.use_persistent_data = True
s.frame_set(2)
s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=os.getcwd() + "/Aster-Gaits.blend", compress=True)
