"""Render one kick and one pat with the shipped triangles, poses and rules.

Run Tools/Passerby/build.sh first, then:
  blender -b Art/RideNaqeeb/Naqeeb-Bay.blend --python-exit-code 1 -P Tools/Passerby/preview.py -- [camera] [frame ...]
Cameras are chase (the rider's view), clip (the same spot, following the action), side and close.
With no frames it renders the whole scene. Images go to build/passerby. This is Blender's lighting. It does not replace the rendered gameplay check in
Unreal.
"""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Quaternion, Vector

root = Path(__file__).resolve().parents[2]
data = root / "build/passerby"
HEARTS = 17  # passerby::Hearts in Tourist.h
scene = bpy.context.scene
args = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
view = args.pop(0) if args and not args[0].isdigit() else "chase"

rig = next(o for o in scene.objects if o.type == "ARMATURE")
rig.parent = None
rig.animation_data_clear()
keep = {rig, *rig.children_recursive}
for obj in list(scene.objects):
    if obj not in keep:
        bpy.data.objects.remove(obj)

# The trot, as each bone's offset from rest.
trot = bpy.data.actions["Naqeeb | Trot"]
rig.animation_data_create().action = trot
rig.animation_data.action_slot = trot.slots[0]
first, last = map(int, trot.frame_range)
gait = []
for frame in range(first, last + 1):
    scene.frame_set(frame)
    gait.append({b.name: b.matrix_basis.copy() for b in rig.pose.bones})
rig.animation_data_clear()


def paint_material(name):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    nodes = material.node_tree.nodes
    nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.95
    attribute = nodes.new("ShaderNodeVertexColor")
    attribute.layer_name = "Paint"
    material.node_tree.links.new(attribute.outputs[0], nodes["Principled BSDF"].inputs["Base Color"])
    return material


def plain(name, colour, glow=0):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    shader = material.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*colour, 1)
    shader.inputs["Roughness"].default_value = 0.95
    shader.inputs["Emission Color"].default_value = (*colour, 1)
    shader.inputs["Emission Strength"].default_value = glow
    return material


# Unreal mirrors Blender's Y axis, so positions and turns mirror back here.
paint = paint_material("Paint")
corners = {}
for line in (data / "tourist.txt").read_text().splitlines():
    part, x, y, z, r, g, b = line.split()
    corners.setdefault(int(part), []).append(((float(x) / 100, -float(y) / 100, float(z) / 100), [int(c) / 255 for c in (r, g, b)] + [1]))
parts = {}
for part, points in corners.items():
    mesh = bpy.data.meshes.new(f"Part {part}")
    mesh.from_pydata([p for p, _ in points], [], [(i, i + 1, i + 2) for i in range(0, len(points), 3)])
    layer = mesh.color_attributes.new(name="Paint", type="BYTE_COLOR", domain="CORNER")
    for corner, (_, colour) in zip(layer.data, points):
        corner.color_srgb = colour
    mesh.materials.append(paint)
    parts[part] = bpy.data.objects.new(f"Part {part}", mesh)
    parts[part].rotation_mode = "QUATERNION"
    scene.collection.objects.link(parts[part])


def slab(name, size, at, colour):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at)
    bpy.context.object.name = name
    bpy.context.object.scale = size
    bpy.context.object.data.materials.append(plain(name, colour))


slab("Meadow", (300, 300, 0.02), (0, 0, -0.012), (0.12, 0.26, 0.05))
slab("Trail", (300, 3.7, 0.02), (0, 0, -0.006), (0.62, 0.38, 0.17))
for i in range(34):
    for side in (-1,) if view == "side" else (-1, 1):
        x, y = -46 + 2.9 * i + 1.1 * math.sin(7 * i + side), side * (6.4 + 2.2 * math.sin(3.1 * i) + abs(math.sin(5 * i)))
        tall = 5 + 3 * abs(math.sin(2.3 * i + side))
        for j in range(3):
            bpy.ops.mesh.primitive_cone_add(vertices=7, radius1=tall * (0.24 - 0.05 * j), depth=tall * 0.45, location=(x, y, tall * (0.35 + 0.22 * j)))
            bpy.context.object.data.materials.append(bpy.data.materials.get(f"Fir{j}") or plain(f"Fir{j}", [(0.02, 0.09, 0.05), (0.03, 0.13, 0.07), (0.06, 0.2, 0.09)][j]))
        bpy.ops.mesh.primitive_cone_add(vertices=6, radius1=0.2, radius2=0.14, depth=2, location=(x, y, 1))
        bpy.context.object.data.materials.append(bpy.data.materials.get("Trunk") or plain("Trunk", (0.13, 0.04, 0.02)))

sun = bpy.data.lights.new("Sun", "SUN")
sun.energy, sun.angle, sun.color = 4, 0.05, (1, 0.82, 0.6)
lamp = bpy.data.objects.new("Sun", sun)
lamp.rotation_euler = (math.radians(50), 0, math.radians(-215))
scene.collection.objects.link(lamp)
world = scene.world or bpy.data.worlds.new("World")
scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.35, 0.55, 0.85, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.9

frames = []
for line in (data / "scene.txt").read_text().splitlines():
    kind, rest = line.split(" ", 1)
    if kind == "frame":
        frames.append({"turn": {}, "part": {}})
    elif kind == "turn":
        name, *numbers = rest.split()
        frames[-1]["turn"].setdefault(name, []).append([float(n) for n in numbers])
    elif kind == "part":
        part, *numbers = rest.split()
        frames[-1]["part"][int(part)] = [float(n) for n in numbers]
    elif kind in ("tourist", "rider"):
        frames[-1][kind] = rest
    else:
        frames[-1][kind] = [float(n) for n in rest.split()]


def pose(turns, seconds, weight):
    """The gait, then the turns as NaqeebAnim.cpp applies them: about component axes, after the parents."""
    step = seconds * 30 % (len(gait) - 1)
    low, part = gait[int(step)], step - int(step)
    high = gait[int(step) + 1]
    todo = dict(turns)
    posed = {}
    for bone in rig.pose.bones:
        rest = bone.bone.matrix_local
        up = bone.parent
        basis = Matrix().lerp(low[bone.name].lerp(high[bone.name], part), weight)
        extra = todo.pop(bone.name.replace(".", "_"), [])
        for turn in extra:
            if turn[7] > 0:
                held = basis.to_quaternion().slerp(Quaternion(), turn[7])
                basis = Matrix.Translation(basis.to_translation()) @ held.to_matrix().to_4x4()
        local = up.bone.matrix_local.inverted() @ rest if up else rest
        parent = posed[up.name] if up else Matrix()
        matrix = parent @ local @ basis
        for x, y, z, w, sx, sy, sz, _ in extra:
            place = matrix.to_translation() + Vector((sx, -sy, sz)) / 100
            matrix = Matrix.Translation(place) @ (Quaternion((w, -x, y, -z)).to_matrix() @ matrix.to_3x3()).to_4x4()
        posed[bone.name] = matrix
        bone.matrix_basis = (parent @ local).inverted() @ matrix
    assert not todo, f"unknown joints {todo}"
    return posed


camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
scene.collection.objects.link(camera)
scene.camera = camera
words = {}
for who, colour in (("tourist", (1, 1, 1)), ("rider", (1, 0.62, 0.12))):
    curve = bpy.data.curves.new(who, "FONT")
    curve.align_x, curve.align_y = "CENTER", "BOTTOM"
    curve.materials.append(plain(who, colour, 1.2))
    shade = curve.copy()
    shade.materials.clear()
    shade.materials.append(plain(f"{who} shade", (0.009, 0.005, 0.004)))
    words[who] = [bpy.data.objects.new(who, c) for c in (curve, shade)]
    for obj in words[who]:
        scene.collection.objects.link(obj)

scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 24
scene.cycles.use_denoising = False
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = 640, 360, 100
scene.render.image_settings.file_format = "PNG"
for index in [int(a) for a in args] or range(len(frames)):
    frame = frames[index]
    x, y, seconds, weight = frame["horse"]
    horse = Vector((x / 100, -y / 100, 0))
    # The tourist walks towards +X and the horse comes the other way, as the model faces.
    rig.matrix_world = Matrix.Translation(horse)
    posed = pose(frame["turn"], seconds, weight)
    hooves = [min(posed[f"Hoof.{leg}.{hand}" if f"Hoof.{leg}.{hand}" in posed else f"Hoof_{leg}.{hand}"].to_translation().z for hand in "LR") for leg in "FH"]
    print(f"frame {index}: fore hoof {hooves[0] * 100:.1f} cm, hind hoof {hooves[1] * 100:.1f} cm")
    for part, obj in parts.items():
        numbers = frame["part"].get(part)
        obj.hide_render = numbers is None
        if numbers:
            px, py, pz, qx, qy, qz, qw, size = numbers
            obj.location = (px / 100, -py / 100, pz / 100)
            obj.rotation_quaternion = (qw, -qx, qy, -qz)
            obj.scale = (size,) * 3
    tx, ty, top, facing = frame["at"]
    tourist = Vector((tx / 100, -ty / 100, 0))
    if view in ("chase", "clip"):
        # 5.7 m boom, 16 degrees down, 28 degrees off the tail, 90 degree view.
        yaw, pitch = math.radians(28), math.radians(16)
        pivot = horse + Vector((0, 0, 0.88 + 0.38))
        camera.location = pivot + Vector((math.cos(yaw) * math.cos(pitch), -math.sin(yaw) * math.cos(pitch), math.sin(pitch))) * 5.7
        target, fov = pivot, 90
        if view == "clip":
            body = frame["part"][0]
            target, fov = (pivot + Vector((tourist.x, tourist.y, body[2] / 100))) / 2, 78
            hearts = frame["part"].get(HEARTS)
            if hearts:
                target.z += 0.9 * hearts[7]  # look up at what the horse has to say
    elif view == "close":
        toward = -math.radians(facing) - 0.5
        camera.location = tourist + Vector((math.cos(toward) * 3.2, math.sin(toward) * 3.2, 1.5))
        target, fov = tourist + Vector((0, 0, max(0.8, frame["part"][0][2] / 100))), 50
    else:
        camera.location = (horse.x - 1, 8.5, 2.6)
        target, fov = Vector((horse.x - 1, 0, 1.7)), 72
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.angle = math.radians(fov)
    places = {"tourist": tourist + Vector((0, 0, top / 100)), "rider": horse + Vector((0, 0, 3.3))}
    for who, pair in words.items():
        for back, obj in enumerate(pair):
            obj.hide_render = who not in frame
            obj.data.body = frame.get(who, "")
            obj.data.size = 0.36 if who == "rider" else 0.3
            at = places[who]
            obj.rotation_euler = (math.pi / 2, 0, math.atan2(camera.location.y - at.y, camera.location.x - at.x) + math.pi / 2)
            # The dark copy sits just behind, as in Passerby.cpp.
            obj.location = at + obj.rotation_euler.to_matrix() @ Vector((0.05 * back * obj.data.size, -0.05 * back * obj.data.size, -0.015 * back))
    scene.render.filepath = str(data / f"{view}-{index:03d}.png")
    bpy.ops.render.render(write_still=True)
