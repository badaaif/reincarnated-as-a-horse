import bpy as b, math

s = b.context.scene
o = b.data.objects["Seamless • limestone"]
me = o.data
me.clear_geometry()
prof = (
    [(-20, 0), (2, 0)]
    + [
        (2 + 3 * math.sin(i * math.pi / 80), 3 - 3 * math.cos(i * math.pi / 80))
        for i in range(1, 41)
    ]
    + [(5, 18)]
)
me.from_pydata(
    [(x, y, z) for y, z in prof for x in (-25, 25)],
    [],
    [(i, i + 1, i + 3, i + 2) for i in range(0, len(prof) * 2 - 2, 2)],
)
for f in me.polygons:
    f.use_smooth = True
for o in s.objects:
    if o.type == "LIGHT":
        o.data.energy = 270 if o.location.y < 0 else 150
    if o.name.startswith("Naqeeb"):
        p = o.data.materials[0].node_tree.nodes.get("Principled BSDF")
        p.inputs["Specular IOR Level"].default_value = 0.065
s.camera.location = (-1.25, -9.6, 1.52)
from mathutils import Vector

s.camera.rotation_euler = (
    (Vector((-0.04, 0, 1.15)) - s.camera.location).to_track_quat("-Z", "Y").to_euler()
)
s.cycles.samples = 32
s.render.filepath = "//Naqeeb.png"
b.ops.wm.save_as_mainfile(filepath=b.data.filepath)
