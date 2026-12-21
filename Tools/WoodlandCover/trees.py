# Low-poly trees, understory and deadwood for instancing, from Pine Valley's fir and broadleaf silhouettes.
#
# Export FBX batches for Tools/WoodlandCover/import_trees.py (writes build/WoodlandCover/*.fbx):
#   blender -b --python-exit-code 1 -P Tools/WoodlandCover/trees.py
# Preview planned items on the woodland field (not an engine screenshot):
#   blender -b -P Tools/WoodlandCover/trees.py -- preview build/woods-field.obj build/woods.csv OUT.jpg [backlit] [autumn|snow]
#
# Each mesh stands on its base at the origin, Z up, in metres, and matches woods::shape() in
# WoodlandCover.h: trunk radius, height, crown radius and crown base. Material slot 0 is wood
# (Pine Valley Paint), slot 1 is foliage (Pine Valley Breeze, which sways). Every tint shares one
# random sequence per kind, so trunks and branches are identical across Summer, Autumn and Snow.
import bpy
import random
import sys
from math import cos, pi, radians, sin
from pathlib import Path

ROOT = Path.cwd()
KINDS = ["YoungFir", "MatureFir", "OldFir", "LeaningFir", "RoundBroadleaf", "TallBroadleaf", "Shrub", "Reeds", "Stump", "FallenLog"]
# trunk radius, height, crown radius, crown base (m) — keep in step with woods::shape().
SHAPES = {
    "YoungFir": (0.09, 4.5, 1.1, 0.6),
    "MatureFir": (0.22, 9.0, 2.1, 1.5),
    "OldFir": (0.34, 12.5, 2.8, 2.2),
    "LeaningFir": (0.20, 8.0, 1.9, 1.8),
    "RoundBroadleaf": (0.20, 6.5, 2.6, 2.5),
    "TallBroadleaf": (0.18, 8.5, 2.0, 3.3),
    "Shrub": (0.0, 1.1, 0.9, 0.0),
    "Reeds": (0.0, 1.4, 0.45, 0.0),
    "Stump": (0.30, 0.45, 0.30, 0.0),
    "FallenLog": (0.22, 3.4, 0.22, 0.0),
}
WOOD, BARK_DARK, CUT = "5a3d2b", "3f2a1f", "c9a273"
FIRS = {
    "Summer": [["144b43", "196052", "237960", "388e68"], ["204f38", "2a623b", "417e46", "6b9845"]],
    "Autumn": [["144b43", "196052", "237960", "388e68"], ["204f38", "2a623b", "417e46", "6b9845"]],
    "Snow": [["163b3e", "dfe9ec", "27665d", "f3f7f8"], ["204f38", "e8eef0", "417e46", "f6f9fa"]],
}
LEAVES = {
    "Summer": ["4f8a34", "5f9c3a", "77ad3f", "3f7a35"],
    "Autumn": ["e99424", "e77718", "f8be32", "f3ab22"],
    "Snow": ["9aa79a", "c9d3cf", "e9eeee", "8b968b"],
}
UNDER = {"Summer": "4c7d33", "Autumn": "b8732a", "Snow": "8f9a8c"}


def paint(c):
    # Pine Valley's Paint encoding: byte = 255 (c / 255)^1.42, written as sRGB, alpha 0.
    return tuple((v / 255) ** 1.42 for v in bytes.fromhex(c)) + (0.0,)


class Mesh:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.verts, self.faces, self.colors, self.slots = [], [], [], []

    def u(self, a, b):
        return self.r.uniform(a, b)

    def face(self, points, color, slot=0):
        n = len(self.verts)
        self.verts.extend(points)
        self.faces.append(tuple(range(n, len(self.verts))))
        self.colors.extend([paint(color)] * len(points))
        self.slots.append(slot)

    def taper(self, x, y, z, w, t, h, c, n=7, rough=0.1, slot=0, lean=(0.0, 0.0)):
        angles = [2 * pi * i / n for i in range(n)]
        ring = lambda rad, zz, dx, dy: [(x + dx + rad * cos(a) * self.u(1 - rough, 1 + rough), y + dy + rad * sin(a) * self.u(1 - rough, 1 + rough), zz) for a in angles]
        a, b = ring(w, z, 0, 0), ring(t, z + h, lean[0], lean[1])
        for i in range(n):
            self.face([a[i - 1], a[i], b[i], b[i - 1]], c, slot)
        self.face(a[::-1], c, slot)
        self.face(b, c, slot)

    def crown(self, x, y, z, w, h, color, under="163e38"):
        # Pine Valley's whorl: alternating tips and recesses, dark undersides that catch a low sun.
        rim = []
        for i in range(16):
            a = pi * i / 8 + self.u(-0.065, 0.065)
            rad = w * (self.u(0.86, 1.12) if i % 2 else self.u(0.53, 0.72))
            rim.append((x + rad * cos(a), y + rad * sin(a), z + h * (self.u(-0.08, 0.07) if i % 2 else self.u(0.1, 0.21))))
        tip = (x + w * 0.08, y - w * 0.06, z + h)
        for i in range(16):
            self.face([rim[i - 1], rim[i], tip], color, 1)
            self.face([rim[i], rim[i - 1], (x, y, z + 0.13 * h)], under, 1)

    def clump(self, x, y, z, w, h, c):
        self.taper(x, y, z, w * 0.65, w, h * 0.54, c, 7, 0.18, 1)
        self.taper(x, y, z + h * 0.5, w, w * 0.36, h * 0.5, c, 7, 0.16, 1)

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
        for poly, slot in zip(mesh.polygons, self.slots):
            poly.material_index = slot
        return mesh


def fir(m, kind, tint, tiers):
    tr, h, cr, base = SHAPES[kind]
    lean = (h * 0.09, 0.0) if kind == "LeaningFir" else (0.0, 0.0)
    m.taper(0, 0, -0.1, tr, tr * 0.35, h * 0.72, WOOD, 7, 0.08, 0, lean)
    pal = m.r.choice(FIRS[tint])
    under = "163e38" if tint != "Snow" else "2a4a48"
    for j in range(tiers):
        f = j / (tiers - 1)
        z = base + (h - base) * 0.74 * f
        w = cr * (1 - 0.72 * f)
        off = lean[0] * (0.25 + 0.75 * z / h)
        m.crown(off, 0, z, w, (h - base) * 0.36, pal[min(3, int(f * 3.999))], under)


def broadleaf(m, kind, tint):
    tr, h, cr, base = SHAPES[kind]
    m.taper(0, 0, -0.1, tr, tr * 0.5, base + 0.6, WOOD, 7, 0.1)
    for j in range(3):  # Branch forks into the crown.
        a = j * 2.1 + m.u(-0.3, 0.3)
        m.taper(0, 0, base * 0.85, tr * 0.45, tr * 0.18, 0.9, BARK_DARK, 5, 0.1, 0, (cr * 0.35 * cos(a), cr * 0.35 * sin(a)))
    leaves = LEAVES[tint]
    if kind == "RoundBroadleaf":
        for j in range(9):
            a = j * 2.4
            d = cr * (0.45 if j else 0.0)
            m.clump(d * cos(a), d * sin(a), base + (0.15 + 0.07 * j) * (h - base), cr * 0.52, (h - base) * 0.55, m.r.choice(leaves))
    else:
        for j in range(7):
            a = j * 2.4
            d = cr * 0.32 * (1 if j else 0)
            m.clump(d * cos(a), d * sin(a), base + (0.1 + 0.11 * j) * (h - base), cr * (0.62 - 0.05 * j), (h - base) * 0.38, m.r.choice(leaves))


def model(kind, tint):
    m = Mesh(f"woods-{kind}")  # Same draws for every tint.
    tr, h, cr, base = SHAPES[kind]
    if kind == "YoungFir":
        fir(m, kind, tint, 3)
    elif kind in ("MatureFir", "LeaningFir"):
        fir(m, kind, tint, 4)
    elif kind == "OldFir":
        fir(m, kind, tint, 5)
    elif kind in ("RoundBroadleaf", "TallBroadleaf"):
        broadleaf(m, kind, tint)
    elif kind == "Shrub":
        for j in range(5):
            a = j * 2.4
            m.clump(0.35 * cr * cos(a) * (1 if j else 0), 0.35 * cr * sin(a) * (1 if j else 0), 0, cr * 0.55, h * m.u(0.75, 1.0), UNDER[tint])
    elif kind == "Reeds":
        stem = "7c9a3c" if tint == "Summer" else "b39a5a" if tint == "Autumn" else "a6ad98"
        for j in range(11):
            a, d = m.u(0, 2 * pi), m.u(0, cr)
            x, y, hh = d * cos(a), d * sin(a), h * m.u(0.6, 1.0)
            lx, ly = 0.08 * cos(a), 0.08 * sin(a)
            m.face([(x - 0.012, y, 0), (x + 0.012, y, 0), (x + lx, y + ly, hh)], stem, 1)
            m.face([(x, y - 0.012, 0), (x + lx, y + ly, hh), (x, y + 0.012, 0)], stem, 1)
            if j % 3 == 0:  # Cattail heads.
                m.taper(x + lx * 0.85, y + ly * 0.85, hh * 0.78, 0.025, 0.025, 0.14, "6b4428", 5, 0.05, 1)
    elif kind == "Stump":
        m.taper(0, 0, -0.08, tr * 1.25, tr, h + 0.08, WOOD, 8, 0.12)
        m.taper(0, 0, h, tr * 0.82, tr * 0.6, 0.01, CUT, 8, 0.05)  # The pale cut face.
        for j in range(4):  # Root flares.
            a = j * pi / 2 + m.u(-0.3, 0.3)
            m.taper(tr * 0.9 * cos(a), tr * 0.9 * sin(a), -0.08, 0.12, 0.04, 0.22, BARK_DARK, 5, 0.1, 0, (0.18 * cos(a), 0.18 * sin(a)))
    else:  # FallenLog along +X, its belly 4 cm into the ground.
        n, length = 8, h
        ring = lambda xx, rad: [(xx, rad * cos(2 * pi * i / n) * m.u(0.9, 1.1), tr - 0.04 + rad * sin(2 * pi * i / n) * m.u(0.9, 1.1)) for i in range(n)]
        a, b = ring(-length / 2, tr), ring(length / 2, tr * 0.8)
        for i in range(n):
            m.face([a[i - 1], b[i - 1], b[i], a[i]], WOOD)
        m.face(a, CUT)
        m.face(b[::-1], CUT)
        for j in range(3):  # Broken branch stubs.
            xx = m.u(-0.3, 0.4) * length
            ang = m.u(0.3, 2.8)
            m.taper(xx, tr * 0.6 * cos(ang), tr + tr * 0.6 * sin(ang) - 0.04, 0.05, 0.02, 0.35, BARK_DARK, 5, 0.1, 0, (0.1, 0.25 * cos(ang)))
    return m


def materials():
    mats = []
    for name, rough in (("Wood", 0.9), ("Foliage", 0.85)):
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        nt = mat.node_tree
        bsdf = nt.nodes["Principled BSDF"]
        col = nt.nodes.new("ShaderNodeVertexColor")
        col.layer_name = "Paint"
        gamma = nt.nodes.new("ShaderNodeGamma")
        gamma.inputs[1].default_value = 1 / 1.42
        nt.links.new(col.outputs[0], gamma.inputs[0])
        nt.links.new(gamma.outputs[0], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = rough
        mats.append(mat)
    return mats


def export():
    out = ROOT / "build" / "WoodlandCover"
    out.mkdir(parents=True, exist_ok=True)
    for kind in KINDS:
        for tint in ("Summer", "Autumn", "Snow"):
            name = f"SM_Woods_{kind}_{tint}"
            bpy.ops.wm.read_factory_settings(use_empty=True)
            mesh = model(kind, tint).build(name)
            for mat in materials():
                mesh.materials.append(mat)
            obj = bpy.data.objects.new(name, mesh)
            bpy.context.collection.objects.link(obj)
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            bpy.ops.export_scene.fbx(filepath=str(out / (name + ".fbx")), use_selection=True, mesh_smooth_type="FACE",
                                     axis_forward="-Y", axis_up="Z")
            print("exported", name, len(mesh.polygons), "faces")


def preview(field_obj, csv, image, backlit=False, tint="Summer"):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.obj_import(filepath=field_obj, forward_axis="Y", up_axis="Z")
    ground = bpy.data.materials.new("Ground")
    ground.use_nodes = True
    nt = ground.node_tree
    col = nt.nodes.new("ShaderNodeVertexColor")
    gamma = nt.nodes.new("ShaderNodeGamma")
    gamma.inputs[1].default_value = 1 / 1.42
    nt.links.new(col.outputs[0], gamma.inputs[0])
    nt.links.new(gamma.outputs[0], nt.nodes["Principled BSDF"].inputs["Base Color"])
    for o in bpy.context.scene.objects:
        col.layer_name = o.data.color_attributes[0].name
        o.data.materials.append(ground)
    mats = materials()
    meshes = []
    for kind in KINDS:
        mesh = model(kind, tint).build(kind)
        for mat in mats:
            mesh.materials.append(mat)
        meshes.append(mesh)
    # The CSV is in Unreal centimetres; Blender is right-handed metres, so flip Y and yaw.
    for line in open(csv).read().split("\n")[1:]:
        if not line:
            continue
        k, x, y, z, yaw, s, _ = line.split(",")
        o = bpy.data.objects.new("w", meshes[int(k)])
        o.location = (float(x) / 100, -float(y) / 100, float(z) / 100)
        o.rotation_euler = (0, 0, -radians(float(yaw)))
        o.scale = (float(s),) * 3
        bpy.context.scene.collection.objects.link(o)
    bpy.ops.mesh.primitive_plane_add(size=80, location=(20, -10, 0))
    fm = bpy.data.materials.new("Floor")
    fm.use_nodes = True
    fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.35, 0.35, 0.33, 1)
    bpy.context.object.data.materials.append(fm)
    hx, hy = 13.2, -5.5
    bpy.ops.mesh.primitive_cube_add(size=1, location=(hx, hy, 0.95))
    horse = bpy.context.object
    horse.scale = (2.2, 0.6, 1.0)
    hm = bpy.data.materials.new("Horse")
    hm.use_nodes = True
    hm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.14, 0.06, 1)
    horse.data.materials.append(hm)
    sun = bpy.data.lights.new("Sun", "SUN")
    sun.energy = 3.4
    so = bpy.data.objects.new("Sun", sun)
    bpy.context.scene.collection.objects.link(so)
    # Backlit: a low sun ahead of the rider, shining back toward the camera through the firs.
    so.rotation_euler = (radians(72), 0, radians(-90 + 180 - 20)) if backlit else (radians(50), 0, radians(-145))
    world = bpy.data.worlds.new("W")
    bpy.context.scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.72, 0.86, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.8
    cam = bpy.data.cameras.new("Cam")
    cam.lens = 24
    co = bpy.data.objects.new("Cam", cam)
    bpy.context.scene.collection.objects.link(co)
    co.location = (hx - 5.6, hy, 0.95 + 2.6)
    co.rotation_euler = (radians(76), 0, radians(-90))
    sc = bpy.context.scene
    sc.camera = co
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 85
    sc.render.filepath = image
    bpy.ops.render.render(write_still=True)


args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
if args and args[0] == "preview":
    extra = args[4:]
    preview(args[1], args[2], args[3], "backlit" in extra, "Autumn" if "autumn" in extra else "Snow" if "snow" in extra else "Summer")
else:
    export()
