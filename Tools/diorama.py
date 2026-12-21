"""Run on the packed Naqeeb reference from the project root."""

import bpy as b
import json, sys, random
from pathlib import Path
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).parent))
from strides import animate

s = b.context.scene
rig = next(o for o in s.objects if o.type == "ARMATURE")
carrier = rig.parent
body = s.objects["Naqeeb • warmblood"]
tail = s.objects["Tail • dock and locks"]
cam = s.camera
for o in list(s.objects):
    if o not in (body, tail, rig, carrier, cam) and not o.name.startswith(
        ("Eye", "Naris")
    ):
        b.data.objects.remove(o, do_unlink=True)
for o in [rig, carrier]:
    o.animation_data_clear()
for p in rig.pose.bones:
    p.matrix_basis.identity()
s.timeline_markers.clear()
for a in list(b.data.actions):
    b.data.actions.remove(a)


def mat(name, rgb):
    m = b.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    m.roughness = 0.85
    m.use_nodes = True
    shader = m.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Roughness"].default_value = 0.85
    return m


bay = mat("Copper bay", (0.47, 0.128, 0.044))
hair = mat("Espresso", (0.038, 0.018, 0.027))
sock = mat("Ivory", (0.98, 0.83, 0.58))
hoof = mat("Slate", (0.07, 0.055, 0.061))
nose = mat("Velvet", (0.148, 0.055, 0.042))
black = mat("Obsidian", (0.006, 0.003, 0.008))
b.ops.object.select_all(action="DESELECT")
for o in list(s.objects):
    if o.type != "MESH":
        continue
    b.context.view_layer.objects.active = o
    o.hide_select = False
    for m in list(o.modifiers):
        if m.type != "ARMATURE":
            o.modifiers.remove(m)
    mod = o.modifiers.new("Planes", "DECIMATE")
    mod.ratio = min(
        1,
        (2400 if o == body else 145 if o == tail else 48) / len(o.data.loop_triangles),
    )
    mod.use_collapse_triangulate = True
    b.ops.object.modifier_move_to_index(modifier=mod.name, index=0)
    b.ops.object.modifier_apply(modifier=mod.name)
    o.data.materials.clear()
    if o == body:
        for m in [bay, hair, sock, hoof, nose]:
            o.data.materials.append(m)
    else:
        o.data.materials.append(hair if o == tail else black)
        if o != tail:
            o.scale *= 1.44
    for f in o.data.polygons:
        f.use_smooth = False
        if o != body:
            continue
        x, y, z = f.center
        if z < 0.105:
            f.material_index = 3
        elif z < 0.36 and (x < 0) == (y < 0):
            f.material_index = 2
        elif z < 0.64:
            f.material_index = 1
        elif x < -1.19 and z < 1.81:
            f.material_index = 4
        elif x < -1.03 and abs(y) < 0.044 and z > 1.8 and f.normal.x < -0.4:
            f.material_index = 2
    print(o.name, len(o.data.loop_triangles))


# Tapered locks follow the crest from the poll down to the withers.
def lock(i, points, bone):
    verts = []
    faces = []
    for j, (x, y, z, w, h) in enumerate(points):
        for u, v in [(0, -h), (w, 0), (0, h), (-w, 0)]:
            verts.append(((x + u - 390) / 225, (z + v) / 225, (522 - y) / 225))
        if j:
            for k in range(4):
                a = j * 4 + k
                c = j * 4 + (k + 1) % 4
                faces.append((a - 4, c - 4, c, a))
    faces.extend([(3, 2, 1, 0), tuple(range(len(verts) - 4, len(verts)))])
    me = b.data.meshes.new("Crest")
    me.from_pydata(verts, [], faces)
    o = b.data.objects.new("Mane %02d" % i, me)
    s.collection.objects.link(o)
    o.parent = rig
    o.vertex_groups.new(name=bone).add(list(range(len(verts))), 1, "REPLACE")
    o.modifiers.new("Skin", "ARMATURE").object = rig
    me.materials.append(hair)


for i, (x, y) in enumerate(
    [
        (156, 24),
        (181, 26),
        (205, 32),
        (225, 42),
        (245, 59),
        (262, 79),
        (279, 100),
        (295, 119),
    ]
):
    lock(
        i,
        [
            (x, y + 17, 0, 20, 16),
            (x + 5, y - 10, 0, 20, 13),
            (x + 13, y + 8, -25, 21, 14),
            (x + 23, y + 49, -35 - i * 2, 2, 2),
        ],
        "Poll" if i < 4 else "Neck",
    )
lock(
    9,
    [
        (148, 31, 0, 19, 12),
        (122, 21, 0, 19, 16),
        (102, 39, -8, 14, 13),
        (88, 73, -17, 1, 1),
    ],
    "Head",
)
animate(s, rig, carrier, json.load(open("build/diorama.json")))
s.render.fps = 30


def aim(o, pos, target):
    o.location = pos
    o.rotation_euler = (Vector(target) - o.location).to_track_quat("-Z", "Y").to_euler()


cam.data.type = "ORTHO"
cam.data.ortho_scale = 6.25
aim(cam, (-2, -9, 3.1), (0, 0, 1.53))
cam.name = "Stride review"
chase = cam.copy()
chase.data = cam.data.copy()
s.collection.objects.link(chase)
chase.name = "Trail camera"
chase.data.type = "PERSP"
chase.data.lens = 42
aim(chase, (6.4, -3.2, 3.3), (-0.65, 0, 1.02))


def cube(name, pos, size, m):
    b.ops.mesh.primitive_cube_add(size=1, location=pos)
    o = b.context.object
    o.name = name
    o.dimensions = size
    o.data.materials.append(m)
    return o


grass = mat("Meadow", (0.205, 0.38, 0.166))
trail = mat("Sand", (0.66, 0.445, 0.245))
cube("Pasture", (-40, 0, -0.11), (150, 100, 0.2), grass)
cube("Bridle path", (-40, 0, -0.055), (150, 3.6, 0.11), trail)
rng = random.Random(19)
for i in range(115):
    x = rng.uniform(-78, 6)
    y = rng.choice([-1, 1]) * rng.uniform(1.92, 3.4)
    b.ops.mesh.primitive_cone_add(
        vertices=5,
        radius1=0.102,
        radius2=0.018,
        depth=rng.uniform(0.1, 0.24),
        location=(x, y, 0.052),
    )
    o = b.context.object
    o.data.materials.append(grass)
    o.rotation_euler.z = x
b.ops.object.light_add(type="SUN", rotation=(0.52, -0.48, -0.36))
sun = b.context.object
sun.data.energy = 2.35
sun.data.angle = 0.25
s.world = b.data.worlds.new("Skylight")
s.world.color = (0.63, 0.73, 0.89)
s.render.engine = "CYCLES"
s.cycles.samples = 6
s.cycles.use_denoising = True
s.cycles.max_bounces = 2
s.render.resolution_x = 1280
s.render.resolution_y = 720
s.render.resolution_percentage = 100
s.render.film_transparent = False
s.render.image_settings.file_format = "PNG"
s.render.filepath = "//../build/trail-"
s.view_settings.view_transform = "AgX"
s.view_settings.look = "AgX - Medium High Contrast"
s.view_settings.exposure = 0
s.frame_set(1)
b.ops.object.select_all(action="DESELECT")
b.context.view_layer.objects.active = rig
for area in b.context.screen.areas:
    if area.type == "VIEW_3D":
        sp = area.spaces.active
        sp.region_3d.view_perspective = "CAMERA"
        sp.overlay.show_overlays = False
        sp.shading.type = "SOLID"
        sp.shading.color_type = "MATERIAL"
b.data.orphans_purge(do_recursive=True)
b.ops.wm.save_as_mainfile(
    filepath=str(Path("Art/Naqeeb-Diorama.blend").resolve()), compress=True
)
