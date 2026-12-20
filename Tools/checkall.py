import bpy as b, numpy as np

s = b.context.scene
rig = next(i for i in s.objects if i.type == "ARMATURE")
for st in rig.animation_data.nla_tracks[0].strips:
    print(st.name, st.repeat, st.frame_start, st.frame_end)
for start, n, reps in [(1, 30, 3), (91, 20, 4), (171, 15, 6)]:
    ps = []
    for i in range(n * reps):
        s.frame_set(i + start)
        ps.append([list(o.tail) for o in rig.pose.bones])
    print(start, np.max(np.abs(np.array(ps)[n:] - np.array(ps)[:-n])))
