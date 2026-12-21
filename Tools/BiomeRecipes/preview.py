# Renders the three biome presets on the same field from the same gameplay-like camera, side by
# side, with simple low-poly stand-ins built from each batch's planned transforms. Not an engine
# screenshot: the real meshes come from the meadow, rock and woodland slices.
#
#   build/biome-recipes obj build/biome-field.obj
#   for p in AlpineMeadow PineForest DryGrassland; do build/biome-recipes $p 73 2x1 csv > build/biome-$p.csv; done
#   ~/.local/opt/blender-5.2.6-linux-x64/blender -b -P Tools/BiomeRecipes/preview.py -- build/biome-field.obj \
#       build/biome-AlpineMeadow.csv build/biome-PineForest.csv build/biome-DryGrassland.csv Tools/BiomeRecipes/biomes.jpg
import bpy
import csv
import math
import sys
import numpy as np

argv = sys.argv[sys.argv.index("--") + 1:]
field_obj, csvs, out = argv[0], argv[1:-1], argv[-1]
W, H = 640, 420

# Woods dimensions in metres, as woods::shape(): trunk radius, height, crown radius, crown base.
SHAPES = {
    "YoungFir": (0.09, 4.5, 1.1, 0.6), "MatureFir": (0.22, 9.0, 2.1, 1.5), "OldFir": (0.34, 12.5, 2.8, 2.2),
    "LeaningFir": (0.20, 8.0, 1.9, 1.8), "RoundBroadleaf": (0.20, 6.5, 2.6, 2.5), "TallBroadleaf": (0.18, 8.5, 2.0, 3.3),
    "Shrub": (0.0, 1.1, 0.9, 0.0), "Reeds": (0.0, 1.4, 0.45, 0.0), "Stump": (0.30, 0.45, 0.30, 0.0), "FallenLog": (0.22, 3.4, 0.22, 0.0),
}
# Rock model sizes in metres, as rocks::kModelled.
ROCKS = {"Pebble": (0.1, 0.1, 0.06), "Cobble": (0.3, 0.3, 0.18), "Slab": (1.0, 0.7, 0.15), "Boulder": (1.5, 1.5, 1.1), "Ledge": (3.0, 1.0, 0.7)}
MINERALS = {"Granite": "8b8a84", "Sandstone": "b07a55", "Slate": "5d646b"}
COLOURS = {
    "Grass.Lush": "4f8f38", "Grass.Dry": "b8a45c", "WhiteFlowers": "f2f0e6", "YellowFlowers": "f2c230",
    "Fir": "1f5a46", "Leaf": "5f9c3a", "Bark": "5a3d2b", "Shrub": "4c7d33", "Reeds": "8a9a4a", "Cut": "c9a273",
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


def box(x, y, z):
    v = [(sx * x / 2, sy * y / 2, sz * z) for sz in (0, 1) for sy in (-1, 1) for sx in (-1, 1)]
    return v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]


def rock(x, y, z):
    # A faceted lump: an octagon base, a narrower octagon top and a crown point.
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


def parts(name):
    """Template pieces (verts, faces, colour) for one batch name, in model units before scale."""
    bits = name.split(".")
    layer, kind = bits[0], bits[1]
    if layer in ("Grass", "Flowers"):
        if layer == "Grass":
            return [(*blades(0.42 if kind == "SeedGrass" else 0.3 if kind == "ArchedGrass" else 0.22), COLOURS["Grass." + bits[2]])]
        return [(*blades(0.3), COLOURS["Grass.Lush"]), (*box(0.12, 0.12, 0.06), COLOURS[kind])]
    if layer in ("Stones", "Rocks"):
        x, y, z = ROCKS[kind]
        tint = MINERALS[bits[2]]
        return [(*(box(x, y, z) if kind in ("Slab", "Ledge") else rock(x, y, z)), tint)]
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
        for k in range(3):  # Three stacked whorls.
            z0 = base + (h - base) * k / 3.6
            out.append((*cone(c * (1 - 0.25 * k), z0, z0 + (h - base) * 0.5), COLOURS["Fir"]))
    else:
        v, f = rock(2 * c, 2 * c, h - base)
        out.append(([(x, y, z + base) for x, y, z in v], f, COLOURS["Leaf"]))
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


def build(path):
    """One mesh object per colour, every instance's template transformed into place."""
    by_colour = {}
    with open(path) as f:
        for row in csv.DictReader(f):
            x, y, z = float(row["x"]) / 100, -float(row["y"]) / 100, float(row["z"]) / 100
            yaw = -math.radians(float(row["yaw"]))
            s = (float(row["sx"]), float(row["sy"]), float(row["sz"]))
            c, si = math.cos(yaw), math.sin(yaw)
            for verts, faces, colour in parts(row["batch"]):
                vs, fs = by_colour.setdefault(colour, ([], []))
                b = len(vs)
                for vx, vy, vz in verts:
                    vx, vy, vz = vx * s[0], vy * s[1], vz * s[2]
                    vs.append((x + vx * c - vy * si, y + vx * si + vy * c, z + vz))
                fs.extend(tuple(b + i for i in face) for face in faces)
    objects = []
    for colour, (vs, fs) in by_colour.items():
        mesh = bpy.data.meshes.new(colour)
        mesh.from_pydata(vs, [], fs)
        obj = bpy.data.objects.new(colour, mesh)
        obj.data.materials.append(material(colour))
        bpy.context.scene.collection.objects.link(obj)
        objects.append(obj)
    return objects


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.obj_import(filepath=field_obj, forward_axis='Y', up_axis='Z')
paint = bpy.data.materials.new("Paint")
paint.use_nodes = True
nt = paint.node_tree
attr = nt.nodes.new("ShaderNodeVertexColor")
gamma = nt.nodes.new("ShaderNodeGamma")
gamma.inputs[1].default_value = 1 / 1.42  # Undo Field.h's Paint encoding for display.
nt.links.new(attr.outputs[0], gamma.inputs[0])
nt.links.new(gamma.outputs[0], nt.nodes["Principled BSDF"].inputs["Base Color"])
for o in bpy.context.scene.objects:
    if o.type == 'MESH':
        o.data.materials.clear()
        o.data.materials.append(paint)
        if o.data.color_attributes:
            attr.layer_name = o.data.color_attributes[0].name
bpy.ops.mesh.primitive_plane_add(size=80, location=(20, -6, 0))
bpy.context.object.data.materials.append(material("6f6d66"))
# A horse-sized block on the path for scale.
bpy.ops.mesh.primitive_cube_add(size=1, location=(12.6, -6.4, 0.95))
bpy.context.object.scale = (2.2, 0.6, 1.0)
bpy.context.object.data.materials.append(material("52240f"))
sun = bpy.data.lights.new("Sun", 'SUN')
sun.energy = 3.4
sun.angle = math.radians(3)
so = bpy.data.objects.new("Sun", sun)
bpy.context.scene.collection.objects.link(so)
so.rotation_euler = (math.radians(55), 0, math.radians(-150))
world = bpy.data.worlds.new("W")
bpy.context.scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.58, 0.7, 0.86, 1)
cam = bpy.data.cameras.new("Cam")
cam.lens = 22
co = bpy.data.objects.new("Cam", cam)
bpy.context.scene.collection.objects.link(co)
# Behind the horse at the path's entry, looking down the whole field.
co.location = (7.4, -6.4, 3.4)
co.rotation_euler = (math.radians(76), 0, math.radians(-90))
sc = bpy.context.scene
sc.camera = co
engines = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items]
sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in engines else 'BLENDER_EEVEE_NEXT'
sc.render.resolution_x, sc.render.resolution_y = W, H
sc.view_settings.view_transform = 'Standard'
sc.render.image_settings.file_format = 'PNG'

tiles = []
for i, path in enumerate(csvs):
    made = build(path)
    sc.render.filepath = f"{out}.{i}.png"
    bpy.ops.render.render(write_still=True)
    img = bpy.data.images.load(sc.render.filepath)
    px = np.empty(W * H * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    tiles.append(px.reshape(H, W, 4))
    for o in made:
        bpy.data.objects.remove(o, do_unlink=True)
sheet = np.concatenate(tiles, axis=1)
result = bpy.data.images.new("Sheet", width=W * len(tiles), height=H)
result.pixels.foreach_set(sheet.ravel())
result.filepath_raw = out
result.file_format = 'JPEG'
sc.render.image_settings.file_format = 'JPEG'
sc.render.image_settings.quality = 85
result.save_render(out, scene=sc)
import os
for i in range(len(tiles)):
    os.remove(f"{out}.{i}.png")
print("wrote", out)
