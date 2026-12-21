"""Render the grove and one dance with the shipped triangles and bone turns.

Run Tools/DateGrove/build.sh first, then:
  blender -b Art/RideNaqeeb/Naqeeb-Bay.blend --python-exit-code 1 -P Tools/DateGrove/preview.py -- [frame ...]
With no frames it renders the whole meal and dance from behind. Images go to build/date-grove.
This is Blender's lighting. It does not replace the rendered gameplay check in Unreal.
"""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Quaternion, Vector

root = Path(__file__).resolve().parents[2]
data = root / "build/date-grove"
scene = bpy.context.scene
wanted = [int(a) for a in sys.argv[sys.argv.index("--") + 1 :]] if "--" in sys.argv else []

rig = next(o for o in scene.objects if o.type == "ARMATURE")
rig.parent = None
rig.animation_data_clear()
keep = {rig, *rig.children_recursive}
for obj in list(scene.objects):
    if obj not in keep:
        bpy.data.objects.remove(obj)
# The grove's riders face +X. The horse's centre stands 1.9 m short of the tray, as in main.cpp.
rig.matrix_world = Matrix.Translation((-1.9, 0, 0)) @ Matrix.Rotation(math.pi, 4, "Z")

# Unreal mirrors Blender's Y axis, so positions and turns mirror back here.
verts, colours, parts = [], [], []
for line in (data / "grove.txt").read_text().splitlines():
    part, x, y, z, r, g, b = line.split()
    verts.append((float(x) / 100, -float(y) / 100, float(z) / 100))
    colours.append([(int(c) / 255) for c in (r, g, b)] + [1])
mesh = bpy.data.meshes.new("Grove")
mesh.from_pydata(verts, [], [(i, i + 1, i + 2) for i in range(0, len(verts), 3)])
paint = mesh.color_attributes.new(name="Paint", type="BYTE_COLOR", domain="CORNER")
for corner, colour in zip(paint.data, colours):
    corner.color_srgb = colour
material = bpy.data.materials.new("Paint")
material.use_nodes = True
nodes = material.node_tree.nodes
shader = nodes["Principled BSDF"]
shader.inputs["Roughness"].default_value = 0.95
attribute = nodes.new("ShaderNodeVertexColor")
attribute.layer_name = "Paint"
material.node_tree.links.new(attribute.outputs[0], shader.inputs["Base Color"])
mesh.materials.append(material)
scene.collection.objects.link(bpy.data.objects.new("Grove", mesh))

bpy.ops.mesh.primitive_plane_add(size=300, location=(0, 0, 0))
ground = bpy.data.materials.new("Meadow")
ground.use_nodes = True
ground.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.12, 0.26, 0.05, 1)
bpy.context.object.data.materials.append(ground)

sun = bpy.data.lights.new("Sun", "SUN")
sun.energy, sun.angle, sun.color = 4, 0.05, (1, 0.82, 0.6)
lamp = bpy.data.objects.new("Sun", sun)
lamp.rotation_euler = (math.radians(52), 0, math.radians(-40))
scene.collection.objects.link(lamp)
world = scene.world or bpy.data.worlds.new("World")
scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.35, 0.55, 0.85, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.8

frames = {}
for line in (data / "dance.txt").read_text().splitlines():
    frame, name, *numbers = line.split()
    frames.setdefault(int(frame), []).append((name, *map(float, numbers)))


def pose(turns):
    """Apply the turns as NaqeebAnim.cpp does: about component axes, after the parents."""
    todo = {t[0]: t[1:] for t in turns}
    posed = {}
    for bone in rig.pose.bones:
        rest = bone.bone.matrix_local
        up = bone.parent
        matrix = posed[up.name] @ up.bone.matrix_local.inverted() @ rest if up else rest.copy()
        turn = todo.pop(bone.name.replace(".", "_"), None)
        if turn:
            x, y, z, w, sx, sy, sz = turn
            place = matrix.to_translation() + Vector((sx, -sy, sz)) / 100
            rotation = Quaternion((w, -x, y, -z)).to_matrix() @ matrix.to_3x3()
            matrix = Matrix.Translation(place) @ rotation.to_4x4()
        posed[bone.name] = matrix
        local = up.bone.matrix_local.inverted() @ rest if up else rest
        parent = posed[up.name] if up else Matrix()
        bone.matrix_basis = (parent @ local).inverted() @ matrix
    assert not todo, f"unknown joints {todo}"


camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
scene.collection.objects.link(camera)
scene.camera = camera


def look(eye, target, fov):
    camera.location = eye
    camera.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()
    camera.data.angle = math.radians(fov)


# Unreal's chase camera: 5.7 m boom, 16 degrees down, 28 degrees off the tail, 90 degree view.
yaw, pitch = math.radians(28), math.radians(16)
pivot = Vector((-1.9, 0, 0.88 + 0.38))
back = Vector((-math.cos(yaw) * math.cos(pitch), math.sin(yaw) * math.cos(pitch), math.sin(pitch)))
views = {
    "chase": (pivot + back * 5.7, pivot, 90),
    "side": ((-3.4, 6.4, 1.9), (-1.6, 0, 1.25), 46),
    "clip": ((-6.7, 1.9, 2.5), (-1.3, 0, 1.45), 52),
    "front": ((3.6, 3.2, 2.1), (-1.6, 0, 1.2), 50),
    "arrive": ((-14, 3.4, 3.2), (0, 0, 2.2), 60),
}
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 24
scene.cycles.use_denoising = False
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = 960, 540, 100
scene.render.image_settings.file_format = "PNG"
for frame in wanted or sorted(frames):
    pose(frames.get(frame, []))
    for name in views if wanted else ["clip"]:
        look(*views[name])
        scene.render.filepath = str(data / f"{name}-{frame:03d}.png")
        bpy.ops.render.render(write_still=True)
