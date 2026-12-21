# Renders the MeadowReview scene from the reference capture camera and from above, with simple
# low-poly stand-ins built from the planned transforms. Not an engine screenshot: the real meshes
# come from the meadow, rock, woodland, vista and Naqeeb slices, and the light here only
# approximates MeadowLight's 16:00 sun.
#
#   build/meadow-review scene build/review-scene
#   ~/.local/opt/blender-5.2.6-linux-x64/blender -b -P Tools/MeadowReview/preview.py -- build/review-scene Tools/MeadowReview/review.jpg
import bpy
import csv
import math
import os
import sys
import numpy as np
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
scene_dir, out = argv[0], argv[1]
W, H = 640, 360

# Woods dimensions in metres, as woods::shape(): trunk radius, height, crown radius, crown base.
SHAPES = {
    "YoungFir": (0.09, 4.5, 1.1, 0.6), "MatureFir": (0.22, 9.0, 2.1, 1.5), "OldFir": (0.34, 12.5, 2.8, 2.2),
    "LeaningFir": (0.20, 8.0, 1.9, 1.8), "RoundBroadleaf": (0.20, 6.5, 2.6, 2.5), "TallBroadleaf": (0.18, 8.5, 2.0, 3.3),
    "Shrub": (0.0, 1.1, 0.9, 0.0), "Reeds": (0.0, 1.4, 0.45, 0.0), "Stump": (0.30, 0.45, 0.30, 0.0), "FallenLog": (0.22, 3.4, 0.22, 0.0),
}
ROCKS = {"Pebble": (0.1, 0.1, 0.06), "Cobble": (0.3, 0.3, 0.18), "Slab": (1.0, 0.7, 0.15), "Boulder": (1.5, 1.5, 1.1), "Ledge": (3.0, 1.0, 0.7)}
MINERALS = {"Granite": "8b8a84", "Sandstone": "b07a55", "Slate": "5d646b"}
COLOURS = {
    "Grass.Lush": "4f8f38", "Grass.Dry": "b8a45c", "WhiteFlowers": "f2f0e6", "YellowFlowers": "f2c230",
    "Fir": "1f5a46", "Leaf": "5f9c3a", "Bark": "5a3d2b", "Shrub": "4c7d33", "Reeds": "8a9a4a", "Cut": "c9a273",
    "Coat": "7a3b1c", "Mane": "201410", "Gold": "e8b731", "Straw": "d9b56b", "Red": "b0221c",
    "Cream": "d9b98a", "Roof": "8f1d14", "Wood": "4a2c18", "Sail": "e2d6b8",
}


def rgb(h):
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)) + (1.0,)


def ring(n, r, z):
    return [(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n), z) for i in range(n)]


def cone(r, z0, z1, n=6):
    v = ring(n, r, z0) + [(0, 0, z1)]
    return v, [(i, (i + 1) % n, n) for i in range(n)]


def prism(r, z0, z1, n=6):
    v = ring(n, r, z0) + ring(n, r, z1)
    f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n))[::-1], tuple(range(n, 2 * n))]
    return v, f


def box(x, y, z, cx=0.0, cy=0.0, cz=0.0):
    v = [(cx + sx * x / 2, cy + sy * y / 2, cz + sz * z) for sz in (0, 1) for sy in (-1, 1) for sx in (-1, 1)]
    return v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]


def rock(x, y, z):
    v = [(x / 2 * math.cos(a), y / 2 * math.sin(a), z * 0.15) for a in [i * math.pi / 4 for i in range(8)]]
    v += [(x / 3 * math.cos(a + 0.4), y / 3 * math.sin(a + 0.4), z * 0.8) for a in [i * math.pi / 4 for i in range(8)]] + [(0, 0, z)]
    f = [(i, (i + 1) % 8, 8 + (i + 1) % 8, 8 + i) for i in range(8)] + [(8 + i, 8 + (i + 1) % 8, 16) for i in range(8)]
    return v, f


def blades(h, n=3):
    v, f = [], []
    for i in range(n):
        a = 2 * math.pi * i / n
        b = len(v)
        v += [(0.03 * math.cos(a + 1.6), 0.03 * math.sin(a + 1.6), 0), (-0.03 * math.cos(a + 1.6), -0.03 * math.sin(a + 1.6), 0),
              (0.12 * math.cos(a), 0.12 * math.sin(a), h)]
        f.append((b, b + 1, b + 2))
    return v, f


def shift(piece, dx, dz):
    v, f = piece
    return [(x + dx, y, z + dz) for x, y, z in v], f


def batch_parts(name):
    bits = name.split(".")
    layer, kind = bits[0], bits[1]
    if layer in ("Grass", "Flowers"):
        if layer == "Grass":
            return [(*blades(0.42 if kind == "SeedGrass" else 0.3 if kind == "ArchedGrass" else 0.22), COLOURS["Grass." + bits[2]])]
        return [(*blades(0.3), COLOURS["Grass.Lush"]), (*box(0.12, 0.12, 0.06, cz=0.28), COLOURS[kind])]
    if layer in ("Stones", "Rocks"):
        x, y, z = ROCKS[kind]
        return [(*(box(x, y, z) if kind in ("Slab", "Ledge") else rock(x, y, z)), MINERALS[bits[2]])]
    t, h, c, base = SHAPES[kind]
    if kind == "FallenLog":
        v, f = prism(t, -h / 2, h / 2)
        return [([(z, y, x + t) for x, y, z in v], f, COLOURS["Bark"])]
    if kind == "Stump":
        return [(*prism(t, 0, h), COLOURS["Cut"])]
    if kind in ("Shrub", "Reeds"):
        return [(*cone(c, 0, h, 5), COLOURS[kind])]
    out = [(*prism(t, 0, base + 0.3 * (h - base)), COLOURS["Bark"])]
    if "Fir" in kind:
        for k in range(3):
            z0 = base + (h - base) * k / 3.6
            out.append((*cone(c * (1 - 0.25 * k), z0, z0 + (h - base) * 0.5), COLOURS["Fir"]))
    else:
        v, f = rock(2 * c, 2 * c, h - base)
        out.append(([(x, y, z + base) for x, y, z in v], f, COLOURS["Leaf"]))
    return out


def horse_parts(outfit):
    """A faceted Naqeeb stand-in in metres, facing +X: body, neck, head, legs, mane and the outfit."""
    out = [(*box(1.5, 0.5, 0.55, cz=0.85), COLOURS["Coat"]), (*box(0.35, 0.3, 0.75, cx=0.8, cz=1.15), COLOURS["Coat"]),
           (*box(0.55, 0.25, 0.25, cx=1.1, cz=1.85), COLOURS["Coat"]), (*box(0.12, 0.1, 0.5, cx=0.7, cz=1.35), COLOURS["Mane"]),
           (*box(0.1, 0.1, 0.5, cx=-0.85, cz=0.55), COLOURS["Mane"])]
    for lx in (0.6, -0.6):
        for ly in (0.17, -0.17):
            out.append((*box(0.12, 0.12, 0.85, cx=lx, cy=ly), COLOURS["Coat"]))
    for ey in (-0.07, 0.07):  # Ears, tips at about 2.2 m as Naqeeb's.
        out.append((*box(0.06, 0.06, 0.2, cx=1.25, cy=ey, cz=2.0), COLOURS["Coat"]))
    if outfit & 1:  # Crown.
        out.append((*shift(cone(0.14, 0, 0.2, 5), 1.2, 2.1), COLOURS["Gold"]))
    if outfit & 2:  # Sombrero.
        out.append((*shift(prism(0.42, 0, 0.03, 10), 1.15, 2.12), COLOURS["Straw"]))
        out.append((*shift(cone(0.16, 0, 0.3, 8), 1.15, 2.12), COLOURS["Straw"]))
    if outfit & 256:
        out.append((*box(0.4, 0.34, 0.16, cx=0.95, cz=1.45), COLOURS["Red"]))
    return out


def farm_parts(kind):
    if kind == 0:  # Stable, as vista::kStable*.
        return [(*box(8, 6, 3.2), COLOURS["Cream"]), (*box(8.8, 6.4, 1.2, cz=3.2), COLOURS["Roof"]), (*box(8.8, 2.0, 1.2, cz=4.4), COLOURS["Roof"])]
    if kind == 1:  # Fence segment.
        return [(*box(3.0, 0.1, 0.12, cz=0.44), COLOURS["Wood"]), (*box(3.0, 0.1, 0.12, cz=0.92), COLOURS["Wood"]),
                (*box(0.16, 0.16, 1.2, cx=1.42), COLOURS["Wood"]), (*box(0.16, 0.16, 1.2, cx=-1.42), COLOURS["Wood"])]
    if kind == 2:  # Windmill tower.
        out = [(*box(0.4, 0.4, 10.0, cx=sx * 1.4, cy=sy * 1.4), COLOURS["Wood"]) for sx in (-1, 1) for sy in (-1, 1)]
        return out + [(*box(1.3, 1.3, 0.2, cz=10.0), COLOURS["Wood"])]
    out = []  # Fan, about the local X axle.
    for k in range(4):
        a = math.pi / 4 * k
        v, f = box(0.04, 6.4, 0.4, cz=-0.2)
        out.append(([(x, y * math.cos(a) - z * math.sin(a), y * math.sin(a) + z * math.cos(a)) for x, y, z in v], f, COLOURS["Sail"]))
    return out


materials = {}


def material(hexcode):
    if hexcode not in materials:
        m = bpy.data.materials.new(hexcode)
        m.use_nodes = True
        bsdf = m.node_tree.nodes["Principled BSDF"]
        bsdf.inputs["Base Color"].default_value = rgb(hexcode)
        bsdf.inputs["Roughness"].default_value = 0.9
        materials[hexcode] = m
    return materials[hexcode]


by_colour = {}


def place(pieces, x, y, z, yaw, s=(1, 1, 1)):
    c, si = math.cos(yaw), math.sin(yaw)
    for verts, faces, colour in pieces:
        vs, fs = by_colour.setdefault(colour, ([], []))
        b = len(vs)
        for vx, vy, vz in verts:
            vx, vy, vz = vx * s[0], vy * s[1], vz * s[2]
            vs.append((x + vx * c - vy * si, y + vx * si + vy * c, z + vz))
        fs.extend(tuple(b + i for i in face) for face in faces)


cameras = {}
with open(os.path.join(scene_dir, "scene.csv")) as f:
    for row in csv.DictReader(f):
        x, y, z = float(row["x"]) / 100, -float(row["y"]) / 100, float(row["z"]) / 100
        yaw = -math.radians(float(row["yaw"]))
        if row["kind"] == "batch":
            place(batch_parts(row["name"]), x, y, z, yaw, (float(row["sx"]), float(row["sy"]), float(row["sz"])))
        elif row["kind"] == "horse":
            place(horse_parts(int(row["name"])), x, y, z, yaw)
        elif row["kind"] == "piece":
            place(farm_parts(int(row["name"])), x, y, z, yaw)
        elif row["kind"] == "camera":
            # yaw/sx/sy columns carry the forward vector for cameras.
            fwd = Vector((float(row["yaw"]), -float(row["sx"]), float(row["sy"])))
            cameras[row["name"]] = (Vector((float(row["x"]) / 100, -float(row["y"]) / 100, float(row["z"]) / 100)), fwd, float(row["sz"]))

bpy.ops.wm.read_factory_settings(use_empty=True)
for name in ("field.obj", "backdrop.obj"):
    bpy.ops.wm.obj_import(filepath=os.path.join(scene_dir, name), forward_axis='Y', up_axis='Z')
paint = bpy.data.materials.new("Paint")
paint.use_nodes = True
nt = paint.node_tree
attr = nt.nodes.new("ShaderNodeVertexColor")
gamma = nt.nodes.new("ShaderNodeGamma")
gamma.inputs[1].default_value = 1 / 1.42  # Undo the Paint encoding for display.
nt.links.new(attr.outputs[0], gamma.inputs[0])
nt.links.new(gamma.outputs[0], nt.nodes["Principled BSDF"].inputs["Base Color"])
nt.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1.0
for o in bpy.context.scene.objects:
    if o.type == 'MESH':
        o.data.materials.clear()
        o.data.materials.append(paint)
        if o.data.color_attributes:
            attr.layer_name = o.data.color_attributes[0].name
# The arena floor around the field.
bpy.ops.mesh.primitive_plane_add(size=100, location=(0, 0, -0.01))
bpy.context.object.data.materials.append(material("7d9a4e"))
for colour, (vs, fs) in by_colour.items():
    mesh = bpy.data.meshes.new(colour)
    mesh.from_pydata(vs, [], fs)
    obj = bpy.data.objects.new(colour, mesh)
    obj.data.materials.append(material(colour))
    bpy.context.scene.collection.objects.link(obj)

# MeadowLight at 16:00: sun elevation 26, azimuth -51 (ahead and to the left), warm.
sun = bpy.data.lights.new("Sun", 'SUN')
sun.energy = 3.6
sun.angle = math.radians(3)
sun.color = (1.0, 0.9, 0.78)
so = bpy.data.objects.new("Sun", sun)
bpy.context.scene.collection.objects.link(so)
elev, az = math.radians(26), math.radians(-51)
to_sun = Vector((math.cos(elev) * math.cos(az), -math.cos(elev) * math.sin(az), math.sin(elev)))
so.rotation_euler = (-to_sun).to_track_quat('-Z', 'Y').to_euler()
world = bpy.data.worlds.new("W")
bpy.context.scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.74, 0.88, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.9

sc = bpy.context.scene
engines = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items]
sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in engines else 'BLENDER_EEVEE_NEXT'
sc.render.resolution_x, sc.render.resolution_y = W, H
sc.view_settings.view_transform = 'Standard'
sc.render.image_settings.file_format = 'PNG'
cam = bpy.data.cameras.new("Cam")
cam.sensor_fit = 'HORIZONTAL'
cam.clip_end = 400
co = bpy.data.objects.new("Cam", cam)
sc.collection.objects.link(co)
sc.camera = co

tiles = []
for view in ("capture", "above"):
    if view == "above":
        cam.type = 'ORTHO'
        cam.ortho_scale = 100
        co.location = (0, 0, 120)
        co.rotation_euler = (0, 0, 0)
    else:
        loc, fwd, fov = cameras[view]
        cam.type = 'PERSP'
        cam.angle = math.radians(fov)
        co.location = loc
        co.rotation_euler = fwd.to_track_quat('-Z', 'Y').to_euler()
    path = f"{out}.{view}.png"
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    img = bpy.data.images.load(path)
    px = np.empty(W * H * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    tile = px.reshape(H, W, 4)
    if view == "capture":
        # The reference lines: ears at 41%, lowest hoof at 96% down the frame (rows count from the bottom).
        for frac in (0.41, 0.96):
            row = H - 1 - int(frac * H)
            tile[row, ::6, :3] = (1.0, 1.0, 1.0)
    tiles.append(tile)
    os.remove(path)
sheet = np.concatenate(tiles[::-1], axis=0)  # Capture on top: Blender images start at the bottom row.
result = bpy.data.images.new("Sheet", width=W, height=H * len(tiles))
result.pixels.foreach_set(sheet.ravel())
sc.render.image_settings.file_format = 'JPEG'
sc.render.image_settings.quality = 78
result.save_render(out, scene=sc)
print("wrote", out)
