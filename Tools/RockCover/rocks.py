# Faceted stones for rock cover: pebble, cobble, worn slab, split boulder and ledge.
#
# Export FBX files for Tools/RockCover/import_rocks.py (writes build/RockCover/*.fbx):
#   blender -b --python-exit-code 1 -P Tools/RockCover/rocks.py
# Preview planned stones on the generation field (not an engine screenshot):
#   blender -b -P Tools/RockCover/rocks.py -- preview build/field.obj build/rocks.csv OUT.jpg [ledge]
#
# Each mesh stands on its base centre at the origin, Z up, and fills the size RockCover.h models it
# at (kModelled), so the planner's scale fits it to the footprint. Colours use Pine Valley's Paint
# encoding with alpha 0. Fresh stones are sharp hulls of few points; worn ones are rounder hulls.
import bmesh
import bpy
import random
import sys
from math import cos, pi, radians, sin
from mathutils import Vector

SHAPES = ["Pebble", "Cobble", "Slab", "Boulder", "Ledge"]
SIZE = {"Pebble": (0.10, 0.10, 0.06), "Cobble": (0.30, 0.30, 0.18), "Slab": (1.0, 0.7, 0.15), "Boulder": (1.5, 1.5, 1.1), "Ledge": (3.0, 1.0, 0.7)}
MINERALS = {"Granite": ("858279", "9d998f", "615e58"), "Sandstone": ("96604a", "ae7556", "6a4232"), "Slate": ("5d646e", "7a828c", "474d55")}
MOSS = "6f8f3c"


def paint(c):
    return tuple((v / 255) ** 1.42 for v in bytes.fromhex(c)) + (0.0,)


def hull(points):
    bm = bmesh.new()
    for p in points:
        bm.verts.new(p)
    bmesh.ops.convex_hull(bm, input=bm.verts)
    return bm


def ellipsoid(rng, n, squash=1.0, flat_base=True):
    pts = []
    for k in range(n):
        a = 2 * pi * (k + rng.uniform(-0.3, 0.3)) / n
        pts.append((cos(a) * rng.uniform(0.8, 1.0), sin(a) * rng.uniform(0.8, 1.0), rng.uniform(0.0, 0.35)))
    pts.append((rng.uniform(-0.2, 0.2), rng.uniform(-0.2, 0.2), 1.0 * squash))
    for k in range(max(2, n // 3)):
        a = 2 * pi * k / max(2, n // 3) + 0.5
        pts.append((0.55 * cos(a), 0.55 * sin(a), rng.uniform(0.75, 0.9) * squash))
    return pts


def fit(bm, size):
    # Scale and move so the bounding box is exactly `size` with the base centre at the origin.
    lo = Vector((min(v.co[i] for v in bm.verts) for i in range(3)))
    hi = Vector((max(v.co[i] for v in bm.verts) for i in range(3)))
    for v in bm.verts:
        for i in range(3):
            t = (v.co[i] - lo[i]) / max(hi[i] - lo[i], 1e-6)
            v.co[i] = (t - 0.5) * size[i] if i < 2 else t * size[i]


def shape(name, worn):
    rng = random.Random(f"{name}-{worn}")
    bm = bmesh.new()
    if name in ("Pebble", "Cobble"):
        bm = hull(ellipsoid(rng, (7 if worn else 5) + (2 if name == "Cobble" else 0)))
    elif name == "Slab":
        # A low slab with a chamfered top; a worn slab has a wider chamfer.
        c = 0.18 if worn else 0.08
        pts = [(x, y, 0) for x in (-1, 1) for y in (-1, 1)]
        pts += [(x * (1 - c), y * (1 - c), 1) for x in (-1, 1) for y in (-1, 1)]
        pts += [(x, y * (1 - c * 2), 0.6) for x in (-1, 1) for y in (-1, 1)]
        pts = [(x + rng.uniform(-0.05, 0.05), y + rng.uniform(-0.05, 0.05), z + rng.uniform(-0.08, 0.08) * z) for x, y, z in pts]
        bm = hull(pts)
    elif name == "Boulder":
        # Two halves of one rock with a crack between them.
        pts = ellipsoid(rng, 8 if worn else 6, 1.0)
        gap = 0.05
        bm = bmesh.new()
        for side in (-1, 1):
            half = [(x, y, z) for x, y, z in pts if side * x >= -0.05] + [(side * gap, y * 0.9, z) for x, y, z in pts if abs(x) < 0.6]
            part = hull([(x + side * gap, y, z) for x, y, z in half])
            tmp = bpy.data.meshes.new("tmp")
            part.to_mesh(tmp)
            bm.from_mesh(tmp)
            bpy.data.meshes.remove(tmp)
    else:  # Ledge: a shelf with a sloped face, a stepped top and a back that sinks into the slope.
        r = 0.06 if worn else 0.02
        pts = [(-1, -1, 0), (1, -1, 0), (-1, 1, 0), (1, 1, 0),  # base
               (-0.95, -0.55, 1), (0.95, -0.6, 0.97), (-0.95, 0.15, 1), (0.9, 0.2, 0.95),  # top shelf
               (-1, -1, 0.55), (1, -1, 0.5), (-0.6, 1, 0.75), (0.6, 1, 0.7)]  # front face and back
        pts = [(x + rng.uniform(-r, r), y + rng.uniform(-r, r), z + rng.uniform(-r, r) * z) for x, y, z in pts]
        bm = hull(pts)
    fit(bm, SIZE[name])
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return bm


def mesh(name, worn, mineral, mossy):
    bm = shape(name, worn)
    me = bpy.data.meshes.new(key(name, worn, mineral, mossy))
    bm.to_mesh(me)
    bm.free()
    base, light, dark = MINERALS[mineral]
    attr = me.color_attributes.new(name="Paint", type="BYTE_COLOR", domain="CORNER")
    uv = me.uv_layers.new(name="Facet")
    for poly in me.polygons:
        n = poly.normal
        c = (MOSS if mossy and n.z > 0.75 else light) if n.z > 0.55 else dark if n.z < -0.2 else base
        for j, li in enumerate(poly.loop_indices):
            attr.data[li].color_srgb = paint(c)
            uv.data[li].uv = (0.5 + 0.5 * cos(2 * pi * j / 3), 0.5 + 0.5 * sin(2 * pi * j / 3))
    return me


def key(name, worn, mineral, mossy):
    return f"SM_Rock_{name}_{'Worn' if worn else 'Fresh'}_{mineral}" + ("_Moss" if mossy else "")


def variants():
    for name in SHAPES:
        for worn in (False, True):
            for mineral in MINERALS:
                for mossy in ((False, True) if name in ("Slab", "Boulder", "Ledge") else (False,)):
                    yield name, worn, mineral, mossy


def export():
    from pathlib import Path
    out = Path.cwd() / "build" / "RockCover"
    out.mkdir(parents=True, exist_ok=True)
    faces = {}
    for v in variants():
        bpy.ops.wm.read_factory_settings(use_empty=True)
        me = mesh(*v)
        obj = bpy.data.objects.new(me.name, me)
        bpy.context.collection.objects.link(obj)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=str(out / (me.name + ".fbx")), use_selection=True, mesh_smooth_type="FACE",
                                 axis_forward="-Y", axis_up="Z")
        faces.setdefault(v[0], []).append(len(me.polygons))
    for name, n in faces.items():
        print(f"exported {len(n)} {name} meshes, {min(n)}-{max(n)} triangles")


def preview(field_obj, csv, image, ledge=False):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.obj_import(filepath=field_obj, forward_axis="Y", up_axis="Z")
    for o in list(bpy.context.scene.objects):
        if o.name.startswith("Markers"):
            bpy.data.objects.remove(o)

    def material(layer):
        mat = bpy.data.materials.new(layer)
        mat.use_nodes = True
        nt = mat.node_tree
        bsdf = nt.nodes["Principled BSDF"]
        col = nt.nodes.new("ShaderNodeVertexColor")
        col.layer_name = layer
        gamma = nt.nodes.new("ShaderNodeGamma")
        gamma.inputs[1].default_value = 1 / 1.42
        nt.links.new(col.outputs[0], gamma.inputs[0])
        nt.links.new(gamma.outputs[0], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = 0.92
        return mat

    for o in bpy.context.scene.objects:
        o.data.materials.append(material(o.data.color_attributes[0].name))
    stone = material("Paint")
    meshes = {}
    rows = [line.split(",") for line in open(csv).read().split("\n")[1:] if line]
    focus = None
    for row in rows:
        k, x, y, z, yaw, sx, sy, sz, mineral, worn, mossy, solid = row
        v = (SHAPES[int(k)], worn == "1", list(MINERALS)[int(mineral)], mossy == "1")
        if v not in meshes:
            meshes[v] = mesh(*v)
            meshes[v].materials.append(stone)
        o = bpy.data.objects.new("s", meshes[v])
        # Unreal centimetres to Blender metres: flip Y and yaw.
        o.location = (float(x) / 100, -float(y) / 100, float(z) / 100)
        o.rotation_euler = (0, 0, -radians(float(yaw)))
        o.scale = (float(sx), float(sy), float(sz))
        bpy.context.scene.collection.objects.link(o)
        if int(k) == 4:
            focus = o.location.copy()
    bpy.ops.mesh.primitive_plane_add(size=60, location=(20, -6, 0))
    fm = bpy.data.materials.new("Floor")
    fm.use_nodes = True
    fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.35, 0.35, 0.33, 1)
    bpy.context.object.data.materials.append(fm)
    hx = 17.0 if not ledge else focus.x + 2.6
    bpy.ops.mesh.primitive_cube_add(size=1, location=(hx, -6.3 if not ledge else focus.y - 2.3, 0.95 if not ledge else focus.z + 1.0))
    horse = bpy.context.object
    horse.scale = (2.2, 0.6, 1.0)
    hm = bpy.data.materials.new("Horse")
    hm.use_nodes = True
    hm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.14, 0.06, 1)
    horse.data.materials.append(hm)
    sun = bpy.data.lights.new("Sun", "SUN")
    sun.energy = 3.2
    so = bpy.data.objects.new("Sun", sun)
    bpy.context.scene.collection.objects.link(so)
    so.rotation_euler = (radians(50), 0, radians(-145))
    world = bpy.data.worlds.new("W")
    bpy.context.scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.68, 0.85, 1)
    cam = bpy.data.cameras.new("Cam")
    cam.lens = 24
    co = bpy.data.objects.new("Cam", cam)
    bpy.context.scene.collection.objects.link(co)
    co.location = (hx - 5.6, -6.3, 0.95 + 2.6)
    co.rotation_euler = (radians(72), 0, radians(-90))
    if ledge:
        # Beside the track, looking across it at the shelf and the clear line between.
        co.location = (focus.x - 3.5, focus.y - 7.5, 4.6)
        co.rotation_euler = ((focus - co.location).to_track_quat("-Z", "Y")).to_euler()
    sc = bpy.context.scene
    sc.camera = co
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 88
    sc.render.filepath = image
    bpy.ops.render.render(write_still=True)


args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
if args and args[0] == "preview":
    preview(args[1], args[2], args[3], "ledge" in args[4:])
else:
    export()
