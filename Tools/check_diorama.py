"""Check the exported NLA sequence, repeatability and hoof contacts in metres."""

import bpy
import numpy as np

scene = bpy.context.scene
rig = next(o for o in scene.objects if o.type == "ARMATURE")
body = scene.objects["Naqeeb • warmblood"]
x, y, z = np.array([v.co[:] for v in body.data.vertices]).T
feet = [
    (y * side > 0) & ((x < 0) == fore) & (z < 0.025)
    for side in (-1, 1)
    for fore in (True, False)
]
strips = rig.animation_data.nla_tracks[0].strips
cycles = {"Walk": 30, "Trot": 20, "Canter": 18, "Gallop": 15, "Jump": 35}
assert len(strips) == len(cycles)
for strip, (name, n) in zip(strips, cycles.items()):
    assert strip.action.name == "Naqeeb | " + name
    rows = []
    poses = []
    for frame in range(round(strip.frame_start), round(strip.frame_end)):
        scene.frame_set(frame)
        poses.append([list(p.tail) for p in rig.pose.bones])
        obj = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
        coords = np.empty(len(x) * 3, "f")
        obj.data.vertices.foreach_get("co", coords)
        verts = coords.reshape(-1, 3)
        rows.append(
            [
                (verts[m, 0].mean() + obj.matrix_world.translation.x, verts[m, 2].min())
                for m in feet
            ]
        )
    assert len(rows) % n == 0
    if name != "Jump":
        np.testing.assert_allclose(poses[n:], poses[:-n], atol=0.001)
    pos, height = np.array(rows).transpose(2, 0, 1)
    planted = height < 0.003
    slip = abs(np.diff(pos, axis=0))[planted[:-1] & planted[1:]].max()
    print(name, "maximum planted movement", slip)
    assert slip < 0.01 and height.min() > -0.005
    if name == "Jump":
        assert height.min(axis=1).max() > 0.5
