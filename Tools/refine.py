import bpy as b, os, numpy as np, math
from mathutils import Vector, Quaternion

s = b.context.scene


def get(name):
    return next(o for o in s.objects if o.name.startswith(name))


rig = get("NAQEEB")
body = get("Naqeeb")
me = body.data
s.frame_set(1)


def pt(x, y, z):
    return Vector(((x - 390) / 225, z / 225, (522 - y) / 225))


for o in list(s.objects):
    if o.name.startswith(("Naris", "Alar fold", "Lip seam", "Eyelid")):
        sign = 1 if o.matrix_world.translation.y > 0 else -1
        if o.name.startswith("Naris"):
            d = Vector((0.72, -sign, 0)).normalized()
            hit, pos, no, _ = body.ray_cast(pt(53, 142, sign * 38), d)
            if hit:
                o.matrix_world.translation = pos - no * 0.004
                o.rotation_euler.z = math.atan2(-no.x * sign, no.y * sign)
                o.scale.y = 0.014
        else:
            mat = o.matrix_world.copy()
            for w in o.data.splines[0].points:
                v = mat @ w.co.xyz
                sign = 1 if v.y > 0 else -1
                hit, pos, no, _ = body.ray_cast(
                    Vector((v.x, 0.45 * sign, v.z)), Vector((0, -sign, 0))
                )
                if hit:
                    w.co = (*(mat.inverted() @ (pos + no * 0.0007)), 1)
# remove the projected stars and highlights on the forehead
xyz = np.empty(len(me.vertices) * 3, "f")
me.vertices.foreach_get("co", xyz)
x, z, y = xyz.reshape(-1, 3).T
x = x * 225 + 390
y = 522 - y * 225
f = me.attributes["Flank"]
v = np.empty(len(x), "f")
f.data.foreach_get("value", v)
v *= np.clip(((x - 99) / 23) ** 2 + ((y - 50) / 18) ** 2 - 1, 0, 1)
f.data.foreach_set("value", v)
for o in rig.children:
    if o.type == "MESH" and o.vertex_groups:
        b.context.view_layer.objects.active = o
        o.select_set(True)
        b.ops.object.vertex_group_normalize_all(lock_active=False)
        o.select_set(False)
for frame, factor in [(1, 0), (19, 0.6), (36, 1), (54, 0.7), (72, 0)]:
    s.frame_set(frame)
    for name, angle in [
        ("Scapula.L", 4),
        ("UpperArm.L", 10),
        ("Forearm.L", 28),
        ("Cannon.F.L", -91),
        ("Pastern.F.L", -12),
        ("Hoof.F.L", -8),
    ]:
        pb = rig.pose.bones[name]
        axis = pb.bone.matrix_local.to_3x3().inverted() @ Vector((0, 1, 0))
        pb.rotation_euler = Quaternion(axis, math.radians(angle * factor)).to_euler()
        pb.keyframe_insert("rotation_euler", frame=frame)
s.frame_set(1)
for m in b.data.materials:
    if m.use_nodes and m.node_tree:
        p = m.node_tree.nodes.get("Principled BSDF")
        if p:
            m.diffuse_color = p.inputs[0].default_value
for o in s.objects:
    if o.type == "MESH" and o != body and o.active_material:
        attr = o.data.color_attributes.new(
            name="Viewport", type="FLOAT_COLOR", domain="POINT"
        )
        attr.data.foreach_set(
            "color",
            np.tile(
                np.array(o.active_material.diffuse_color, "f"), len(o.data.vertices)
            ),
        )
for a in b.context.screen.areas:
    if a.type == "VIEW_3D":
        sp = a.spaces.active
        sp.overlay.show_overlays = False
        sp.region_3d.view_perspective = "CAMERA"
b.context.view_layer.objects.active = rig
rig.select_set(True)
rig.show_in_front = True
s.render.use_persistent_data = True
s.render.resolution_x = 1620
s.render.resolution_y = 1080
s.cycles.samples = 24
b.ops.wm.save_as_mainfile(filepath=os.getcwd() + "/Naqeeb-Rigged.blend", compress=True)
