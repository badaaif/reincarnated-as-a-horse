# Low-poly meadow clumps for instancing, adapted from Pine Valley's tuft and flower recipes.
#
# Export FBX batches for Tools/MeadowCover/import_clumps.py (writes build/MeadowCover/*.fbx):
#   blender -b --python-exit-code 1 -P Tools/MeadowCover/clumps.py
# Preview planned instances on the generation field (not an engine screenshot):
#   blender -b -P Tools/MeadowCover/clumps.py -- preview build/field.obj build/meadow-lush.csv OUT.jpg [dry] [close]
#
# Every clump stands on its root at the origin with Z up, in metres. Roots are dark and anchored at
# z = 0, tips are lighter, and alpha stays 0 so Pine Valley's Breeze material adds no glow. Grass
# clumps come in a lush and a dry colouring of the same blades, so the seasons share silhouettes.
import bpy
import random
import sys
from math import cos, pi, radians, sin
from pathlib import Path

ROOT = Path(bpy.path.abspath("//")).parent if bpy.data.filepath else Path.cwd()
CLUMPS = ["FineGrass", "ArchedGrass", "BroadGrass", "SeedGrass", "WhiteFlowers", "YellowFlowers"]
PALETTE = {
    # roots, middles, tips
    "Lush": (["4f8a34", "4a8231"], ["5a9638", "629f3c"], ["c4dc58", "b2d24c", "d6e868"]),
    "Dry": (["7a7638", "6f6c34"], ["a39a4c", "998f45"], ["dccb7a", "e2d48c", "d4c070"]),
}


def srgb(c):
    # Pine Valley's Paint encoding: byte = 255 (c / 255)^1.42, written as sRGB.
    return tuple((v / 255) ** 1.42 for v in bytes.fromhex(c)) + (0.0,)


class Mesh:
    def __init__(self):
        self.verts, self.faces, self.colors = [], [], []

    def face(self, points, colors):
        n = len(self.verts)
        self.verts.extend(points)
        self.faces.append(tuple(range(n, len(self.verts))))
        self.colors.extend(srgb(c) for c in (colors if isinstance(colors, list) else [colors] * len(points)))

    def build(self, name):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.verts, [], self.faces)
        uv = mesh.uv_layers.new(name="Facet")
        for poly in mesh.polygons:
            for j, index in enumerate(poly.loop_indices):
                a = 2 * pi * j / poly.loop_total
                uv.data[index].uv = (0.5 + 0.5 * cos(a), 0.5 + 0.5 * sin(a))
        attr = mesh.color_attributes.new(name="Paint", type="BYTE_COLOR", domain="CORNER")
        for a, c in zip(attr.data, self.colors):
            a.color_srgb = c
        return mesh


def blade(m, rng, pal, a, base, h, lean, width, bend=0.0):
    # A two-segment blade: a quad up to the knee, then a triangle to the tip. Bend curves it outward.
    roots, mids, tips = pal
    ca, sa = cos(a), sin(a)
    bx, by = base * ca, base * sa
    sx, sy = -width * sa, width * ca
    kx, ky, kz = bx + lean * 0.45 * ca, by + lean * 0.45 * sa, h * (0.55 - 0.1 * bend)
    tx, ty, tz = bx + lean * (1 + bend) * ca, by + lean * (1 + bend) * sa, h * (1 - 0.25 * bend)
    root, mid, tip = rng.choice(roots), rng.choice(mids), rng.choice(tips)
    m.face([(bx - sx, by - sy, 0), (bx + sx, by + sy, 0), (kx + sx * 0.6, ky + sy * 0.6, kz), (kx - sx * 0.6, ky - sy * 0.6, kz)],
           [root, root, mid, mid])
    m.face([(kx - sx * 0.6, ky - sy * 0.6, kz), (kx + sx * 0.6, ky + sy * 0.6, kz), (tx, ty, tz)], [mid, mid, tip])


def head(m, x, y, z, radius, petals, centre, n=6):
    # A flat star of petals around a raised centre, readable from the gameplay camera.
    for k in range(n):
        a, b = 2 * pi * k / n, 2 * pi * (k + 0.5) / n
        m.face([(x, y, z + 0.006), (x + radius * cos(a), y + radius * sin(a), z), (x + radius * cos(b), y + radius * sin(b), z + 0.004)], petals)
    for k in range(4):
        a, b = 2 * pi * k / 4, 2 * pi * (k + 1) / 4
        r = radius * 0.32
        m.face([(x, y, z + 0.02), (x + r * cos(a), y + r * sin(a), z + 0.008), (x + r * cos(b), y + r * sin(b), z + 0.008)], centre)


def clump(name, season):
    rng = random.Random(f"{name}-meadow")  # Same blades in both seasons.
    pal = PALETTE[season]
    m = Mesh()
    if name == "FineGrass":
        for j in range(9):
            blade(m, rng, pal, j * 2 * pi / 9 + rng.uniform(-0.3, 0.3), 0.03, rng.uniform(0.16, 0.26), rng.uniform(0.03, 0.07), 0.016)
    elif name == "ArchedGrass":
        for j in range(6):
            blade(m, rng, pal, j * 2 * pi / 6 + rng.uniform(-0.3, 0.3), 0.04, rng.uniform(0.32, 0.46), rng.uniform(0.12, 0.2), 0.022, bend=0.6)
    elif name == "BroadGrass":
        for j in range(5):
            blade(m, rng, pal, j * 2 * pi / 5 + rng.uniform(-0.3, 0.3), 0.05, rng.uniform(0.12, 0.2), rng.uniform(0.1, 0.15), 0.04)
    elif name == "SeedGrass":
        for j in range(3):
            blade(m, rng, pal, j * 2 * pi / 3 + rng.uniform(-0.4, 0.4), 0.03, rng.uniform(0.14, 0.2), 0.08, 0.02)
        for j in range(4):
            a = j * 2 * pi / 4 + rng.uniform(-0.5, 0.5)
            h, lean = rng.uniform(0.4, 0.55), rng.uniform(0.04, 0.1)
            blade(m, rng, pal, a, 0.02, h, lean, 0.006)
            tx, ty = 0.02 * cos(a) + lean * cos(a), 0.02 * sin(a) + lean * sin(a)
            seed = pal[2][0] if season == "Lush" else "c8a860"
            for k in range(3):  # A narrow seed head below the tip.
                b = 2 * pi * k / 3
                m.face([(tx + 0.012 * cos(b), ty + 0.012 * sin(b), h - 0.09), (tx + 0.012 * cos(b + 2.1), ty + 0.012 * sin(b + 2.1), h - 0.09), (tx, ty, h + 0.01)], seed)
    else:
        petals, centre = ("fcf3ce", "ffc42c") if name == "WhiteFlowers" else ("ffd447", "f2a81c")
        for j in range(4):
            blade(m, rng, PALETTE["Lush"], j * 2 * pi / 4 + rng.uniform(-0.3, 0.3), 0.03, rng.uniform(0.12, 0.18), 0.07, 0.025)
        for j in range(5):
            a = j * 2 * pi / 5 + rng.uniform(-0.4, 0.4)
            d, h = rng.uniform(0.02, 0.09), rng.uniform(0.22, 0.36)
            x, y = d * cos(a), d * sin(a)
            m.face([(x - 0.006, y, 0), (x + 0.006, y, 0), (x + 0.4 * d * cos(a), y + 0.4 * d * sin(a), h)], ["50852b", "50852b", "86aa38"])
            head(m, x + 0.4 * d * cos(a), y + 0.4 * d * sin(a), h, 0.045 if name == "WhiteFlowers" else 0.032, petals, centre)
    return m


def variants():
    for name in CLUMPS:
        for season in (["Lush", "Dry"] if name.endswith("Grass") else ["Lush"]):
            yield (f"SM_Meadow_{name}_{season}" if name.endswith("Grass") else f"SM_Meadow_{name}"), clump(name, season)


def export():
    out = ROOT / "build" / "MeadowCover"
    out.mkdir(parents=True, exist_ok=True)
    for name, m in variants():
        bpy.ops.wm.read_factory_settings(use_empty=True)
        obj = bpy.data.objects.new(name, m.build(name))
        bpy.context.collection.objects.link(obj)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=str(out / (name + ".fbx")), use_selection=True, mesh_smooth_type="FACE",
                                 axis_forward="-Y", axis_up="Z")
        print("exported", name, len(m.faces), "faces")


def preview(field_obj, csv, image, dry=False, close=False):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.obj_import(filepath=field_obj, forward_axis="Y", up_axis="Z")
    for o in list(bpy.context.scene.objects):
        if o.name.startswith("Markers"):
            bpy.data.objects.remove(o)
    mat = bpy.data.materials.new("Paint")
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    col = nt.nodes.new("ShaderNodeVertexColor")
    gamma = nt.nodes.new("ShaderNodeGamma")
    gamma.inputs[1].default_value = 1 / 1.42
    nt.links.new(col.outputs[0], gamma.inputs[0])
    nt.links.new(gamma.outputs[0], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.92
    for o in bpy.context.scene.objects:
        o.data.materials.append(mat)
        col.layer_name = o.data.color_attributes[0].name if o.data.color_attributes else ""
    season = "Dry" if dry else "Lush"
    blades = mat.copy()
    blades.node_tree.nodes["Color Attribute"].layer_name = "Paint"
    meshes = []
    for name in CLUMPS:
        m = clump(name, season if name.endswith("Grass") else "Lush").build(name)
        m.materials.append(blades)
        meshes.append(m)
    # The CSV is in Unreal centimetres; Blender is right-handed metres, so flip Y and yaw.
    for line in open(csv).read().split("\n")[1:]:
        if not line:
            continue
        k, x, y, z, yaw, s = line.split(",")
        o = bpy.data.objects.new("c", meshes[int(k)])
        o.location = (float(x) / 100, -float(y) / 100, float(z) / 100)
        o.rotation_euler = (0, 0, -radians(float(yaw)))
        o.scale = (float(s),) * 3
        bpy.context.scene.collection.objects.link(o)
    bpy.ops.mesh.primitive_plane_add(size=60, location=(20, -6, 0))
    fm = bpy.data.materials.new("Floor")
    fm.use_nodes = True
    fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.35, 0.35, 0.33, 1)
    bpy.context.object.data.materials.append(fm)
    hx = 14.5 if close else 17.0
    bpy.ops.mesh.primitive_cube_add(size=1, location=(hx, -6.6, 0.95))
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
    co.location = (hx - 5.6, -6.6, 0.95 + 2.6) if not close else (hx - 2.2, -4.4, 1.2)
    co.rotation_euler = (radians(72), 0, radians(-90)) if not close else (radians(80), 0, radians(-125))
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
    preview(args[1], args[2], args[3], "dry" in args[4:], "close" in args[4:])
else:
    export()
