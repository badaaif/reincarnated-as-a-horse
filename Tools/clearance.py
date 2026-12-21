import bpy as b, os, numpy as np
from mathutils import Vector

s = b.context.scene
rig = next(o for o in s.objects if o.type == "ARMATURE")
pb = rig.pose.bones["Scapula.L"]
for f, h in [
    (1, 0),
    (6, 0.013),
    (11, 0.027),
    (16, 0.033),
    (24, 0.022),
    (36, 0),
    (48, 0.018),
    (58, 0.034),
    (63, 0.024),
    (68, 0.011),
    (72, 0),
]:
    s.frame_set(f)
    pb.location = pb.bone.matrix_local.to_3x3().inverted() @ Vector((0, 0, h))
    pb.keyframe_insert("location", frame=f)
s.frame_set(1)
tail = next(o for o in s.objects if o.name.startswith("Tail"))
for v in tail.data.vertices:
    t = max(0, min(1, (0.97 - v.co.z) / 0.46))
    v.co.z -= 0.178 * t * t
m = tail.active_material
n = m.node_tree.nodes
l = m.node_tree.links.new
tex = n.new("ShaderNodeTexCoord")
tex.location = (-850, 100)
sep = n.new("ShaderNodeSeparateXYZ")
sep.location = (-660, 100)
l(tex.outputs[0], sep.inputs[0])
r = n.new("ShaderNodeMapRange")
r.location = (-440, 100)
r.inputs[1].default_value = -0.03
r.inputs[2].default_value = 0.32
l(sep.outputs["Z"], r.inputs[0])
l(r.outputs[0], n.get("Principled BSDF").inputs["Alpha"])
s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=os.getcwd() + "/Naqeeb-Rigged.blend", compress=True)
