import bpy as b, math
from mathutils import Vector, Quaternion


def linear(act):
    for layer in act.layers:
        for st in layer.strips:
            for bag in st.channelbags:
                for fc in bag.fcurves:
                    for k in fc.keyframe_points:
                        k.interpolation = "LINEAR"


def animate(s, rig, carrier, gaits):
    ad = rig.animation_data_create()
    track = ad.nla_tracks.new()
    track.name = "Gaits • repeat each stride"
    start = 1
    dist = 0
    for name, N, stride, reps, frames in gaits:
        s.timeline_markers.new(name, frame=start)
        act = b.data.actions.new("Naqeeb | " + name)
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
                        dp = (
                            Quaternion((0, 1, 0), -math.radians(poses["Pelvis"][0]))
                            @ dp
                        )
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
