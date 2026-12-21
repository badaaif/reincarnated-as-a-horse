# Low-poly farm pieces for the meadow vista, adapted from Pine Valley's cabin and mill recipes.
#
# Export FBX for Tools/MeadowVista/import_vista.py (writes build/MeadowVista/*.fbx):
#   blender -b --python-exit-code 1 -P Tools/MeadowVista/vista.py
# Preview on the generation field (not an engine screenshot):
#   blender -b -P Tools/MeadowVista/vista.py -- preview build/field.obj build/vista.txt OUT.jpg toward|away
#
# Sizes follow Source/HorseGame/Features/MeadowVista/Vista.h (in metres here): the stable is
# 8 x 6 m with 3.2 m walls and a 5.6 m ridge, a fence segment is 3 x 0.2 x 1.2 m, the windmill frame
# is 3.2 m square and 10 m tall and its fan has a 3.2 m radius about the local +X axle.
# Colours use Pine Valley's Paint encoding (byte = 255 (c / 255)^1.42) with alpha 0.
import bpy
import random
import sys
from math import atan2, cos, pi, radians, sin
from pathlib import Path

PIECES = ["Stable", "Fence", "WindmillTower", "Fan"]
WOOD = "6b4a35"


def srgb(c):
    return tuple((v / 255) ** 1.42 for v in bytes.fromhex(c)) + (0.0,)


class Mesh:
    def __init__(self):
        self.verts, self.faces, self.colors = [], [], []

    def face(self, points, c):
        n = len(self.verts)
        self.verts.extend(points)
        self.faces.append(tuple(range(n, len(self.verts))))
        self.colors.extend([srgb(c)] * len(points))

    def box(self, x, y, z, w, d, h, c, tilt=0.0, roll=0.0):
        # A box centred at (x, y, z), tilted about X by `tilt` and about Y by `roll`.
        def p(i, j, k):
            px, py, pz = i * w / 2, j * d / 2, k * h / 2
            py, pz = py * cos(tilt) - pz * sin(tilt), py * sin(tilt) + pz * cos(tilt)
            px, pz = px * cos(roll) + pz * sin(roll), -px * sin(roll) + pz * cos(roll)
            return (x + px, y + py, z + pz)

        ring = lambda k: [p(-1, -1, k), p(1, -1, k), p(1, 1, k), p(-1, 1, k)]
        a, b = ring(-1), ring(1)
        for i in range(4):
            self.face([a[i - 1], a[i], b[i], b[i - 1]], c)
        self.face(a[::-1], c)
        self.face(b, c)

    def beam(self, a, b, t, c):
        # A square timber between two points.
        dx, dy, dz = (b[i] - a[i] for i in range(3))
        length = (dx * dx + dy * dy + dz * dz) ** 0.5
        mid = tuple((a[i] + b[i]) / 2 for i in range(3))
        n = len(self.verts)
        self.box(0, 0, 0, t, t, length, c)
        yaw, pitch = atan2(dy, dx), atan2((dx * dx + dy * dy) ** 0.5, dz)
        for i in range(n, len(self.verts)):
            x, y, z = self.verts[i]
            x, z = x * cos(pitch) + z * sin(pitch), -x * sin(pitch) + z * cos(pitch)
            x, y = x * cos(yaw) - y * sin(yaw), x * sin(yaw) + y * cos(yaw)
            self.verts[i] = (mid[0] + x, mid[1] + y, mid[2] + z)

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


def stable():
    m = Mesh()
    m.box(0, 0, 0.3, 8.1, 6.1, 0.6, "877268")       # stone footing
    m.box(0, 0, 1.9, 8, 6, 2.6, "e9c99a")           # timber walls
    for s in (-1, 1):
        # Gable ends under a red roof whose ridge runs along X.
        m.face([(s * 4, -3 * s, 3.2), (s * 4, 3 * s, 3.2), (s * 4, 0, 5.6)], "c77e42")
        m.box(0, s * 1.62, 4.42, 8.8, 3.75, 0.24, "b7381b", -s * 0.675)
        for j in (-2.9, -1, 1, 2.9):
            m.box(s * 4, j, 1.7, 0.22, 0.2, 3.1, WOOD)   # corner and mid posts
        m.box(s * 4, 0, 3.18, 0.22, 6.1, 0.22, WOOD)
    m.box(0, 0, 5.62, 8.9, 0.26, 0.24, "7d2a1a")          # ridge cap
    # A wide dark door faces the approach (-X), with a hay loft above.
    m.box(-4.05, 0, 1.45, 0.12, 2.4, 2.3, "4a3426")
    m.box(-4.08, 0, 1.45, 0.08, 0.14, 2.3, "c77e42")
    m.box(-4.05, 0, 4.05, 0.12, 1.1, 0.9, "3a2a20")
    for j in (-2.1, 2.1):
        m.box(j, -3.03, 2.1, 1.0, 0.1, 0.8, "ffbc45")   # warm windows on the long side
        m.box(j, 3.03, 2.1, 1.0, 0.1, 0.8, "ffbc45")
    return m


def fence():
    m = Mesh()
    rng = random.Random("fence")
    for x in (-1.42, 1.42):
        m.box(x, 0, 0.6, 0.16, 0.16, 1.2, WOOD)
    for z in (0.5, 0.98):
        m.box(0, 0, z, 3.0, 0.1, 0.12, "a07a52", tilt=rng.uniform(-0.15, 0.15), roll=rng.uniform(-0.02, 0.02))
    return m


def tower():
    m = Mesh()
    base, top, h = 1.4, 0.45, 10.0
    corners = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    for i, (sx, sy) in enumerate(corners):
        m.beam((sx * base, sy * base, 0), (sx * top, sy * top, h), 0.2, WOOD)
        nx, ny = corners[(i + 1) % 4]
        for z0, z1 in ((0.3, 3.3), (3.3, 6.3), (6.3, 9.3)):
            w0, w1 = base + (top - base) * z0 / h, base + (top - base) * z1 / h
            m.beam((sx * w0, sy * w0, z0), (nx * w1, ny * w1, z1), 0.09, "8a6446")  # cross bracing
        w = base + (top - base) * 3.3 / h
        m.beam((sx * w, sy * w, 3.3), (nx * w, ny * w, 3.3), 0.1, "8a6446")
    m.box(0, 0, h + 0.1, 1.3, 1.3, 0.2, "8a6446")       # platform
    m.box(0.4, 0, h + 0.1, 1.4, 0.18, 0.18, WOOD)       # axle housing toward the fan
    m.box(1.6, 0, h + 0.1, 1.6, 0.06, 0.06, WOOD)       # tail boom
    m.face([(2.4, 0, h - 0.4), (2.4, 0, h + 0.9), (3.3, 0, h + 0.25)], "b7381b")  # tail vane
    m.face([(2.4, 0, h - 0.4), (3.3, 0, h + 0.25), (2.4, 0, h + 0.9)], "b7381b")
    return m


def fan():
    m = Mesh()
    blades, radius = 12, 3.2
    for k in range(blades):
        a = 2 * pi * k / blades
        # Each blade is a twisted plank from the hub ring to the rim, in the YZ plane.
        r0, r1, w = 0.55, radius - 0.1, 0.42
        da = 0.11
        pts = [(0.02, r * cos(a + s * da * (1 if r == r1 else 0.6)), r * sin(a + s * da * (1 if r == r1 else 0.6))) for r, s in
               ((r0, -1), (r1, -1), (r1, 1), (r0, 1))]
        m.face(pts, "f1e6c8")
        m.face(pts[::-1], "e6d6b0")
    for k in range(24):  # the circular rim
        a, b = 2 * pi * k / 24, 2 * pi * (k + 1) / 24
        m.beam((0, radius * cos(a), radius * sin(a)), (0, radius * cos(b), radius * sin(b)), 0.07, "9e612b")
    m.box(0, 0, 0, 0.3, 0.5, 0.5, "453037")
    return m


BUILD = {"Stable": stable, "Fence": fence, "WindmillTower": tower, "Fan": fan}


def export():
    out = Path.cwd() / "build" / "MeadowVista"
    out.mkdir(parents=True, exist_ok=True)
    for name in PIECES:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        m = BUILD[name]()
        obj = bpy.data.objects.new("SM_Vista_" + name, m.build("SM_Vista_" + name))
        bpy.context.collection.objects.link(obj)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=str(out / ("SM_Vista_" + name + ".fbx")), use_selection=True,
                                 mesh_smooth_type="FACE", axis_forward="-Y", axis_up="Z")
        print("exported", name, len(m.faces), "faces")


def paint_material(name, layer):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    col = nt.nodes.new("ShaderNodeVertexColor")
    col.layer_name = layer
    gamma = nt.nodes.new("ShaderNodeGamma")
    gamma.inputs[1].default_value = 1 / 1.42
    nt.links.new(col.outputs[0], gamma.inputs[0])
    nt.links.new(gamma.outputs[0], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.95
    if "Specular IOR Level" in bsdf.inputs:
        bsdf.inputs["Specular IOR Level"].default_value = 0.15
    return mat


def kelvin(k):
    # Rough blackbody tint for previews.
    t = (k - 4000) / 1600
    return (1.0, 0.78 + 0.12 * t, 0.56 + 0.24 * t)


def preview(field_obj, layout, image, view):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.obj_import(filepath=field_obj, forward_axis="Y", up_axis="Z")
    for o in list(bpy.context.scene.objects):
        if o.name.startswith("Markers"):
            bpy.data.objects.remove(o)
    ground = paint_material("Ground", bpy.context.scene.objects[0].data.color_attributes[0].name)
    for o in bpy.context.scene.objects:
        o.data.materials.append(ground)
    paint = paint_material("Paint", "Paint")
    meshes = {}
    for i, name in enumerate(PIECES):
        meshes[i] = BUILD[name]().build(name)
        meshes[i].materials.append(paint)
    sun_elev = sun_az = 0.0
    sun_k = 5000
    back = Mesh()
    for line in open(layout).read().split("\n"):
        f = line.split()
        if not f:
            continue
        if f[0] == "sun":
            sun_elev, sun_az, sun_k = float(f[1]), float(f[2]), float(f[3])
        elif f[0] == "tri":
            v = [float(x) for x in f[1:10]]
            # Unreal cm to Blender m with Y flipped; flipping Y reverses the winding.
            pts = [(v[3 * k] / 100, -v[3 * k + 1] / 100, v[3 * k + 2] / 100) for k in (0, 2, 1)]
            n = len(back.verts)
            back.verts.extend(pts)
            back.faces.append((n, n + 1, n + 2))
            back.colors.extend([tuple(int(c) / 255 for c in f[10:13]) + (0.0,)] * 3)
        elif f[0] == "piece":
            o = bpy.data.objects.new("p", meshes[int(f[1])])
            o.location = (float(f[2]) / 100, -float(f[3]) / 100, float(f[4]) / 100)
            o.rotation_euler = (radians(37) if int(f[1]) == 3 else 0, 0, -radians(float(f[5])))
            bpy.context.scene.collection.objects.link(o)
    bm = bpy.data.meshes.new("Backdrop")
    bm.from_pydata(back.verts, [], back.faces)
    attr = bm.color_attributes.new(name="Paint", type="BYTE_COLOR", domain="CORNER")
    for a, c in zip(attr.data, back.colors):
        a.color_srgb = c
    bm.materials.append(paint)
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("Backdrop", bm))
    # Arena floor and a meadow skirt out to the ridge.
    for size, colour, z in ((100, (0.36, 0.42, 0.28, 1), -0.01), (300, (0.30, 0.40, 0.24, 1), -0.05)):
        bpy.ops.mesh.primitive_plane_add(size=size, location=(0, 0, z))
        fm = bpy.data.materials.new("F")
        fm.use_nodes = True
        fb = fm.node_tree.nodes["Principled BSDF"]
        fb.inputs["Base Color"].default_value = colour
        fb.inputs["Roughness"].default_value = 1.0
        if "Specular IOR Level" in fb.inputs:
            fb.inputs["Specular IOR Level"].default_value = 0.1
        bpy.context.object.data.materials.append(fm)
    if view == "toward":
        hx, hy, heading = 26.0, -3.0, -45.0    # Unreal metres and yaw, facing the farm and the sun
    else:
        hx, hy, heading = 33.0, -9.0, 150.0    # beside the farm, looking back toward the field
    bpy.ops.mesh.primitive_cube_add(size=1, location=(hx, -hy, 0.95))
    horse = bpy.context.object
    horse.scale = (2.2, 0.6, 1.0)
    horse.rotation_euler = (0, 0, -radians(heading))
    hm = bpy.data.materials.new("Horse")
    hm.use_nodes = True
    hm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.14, 0.06, 1)
    horse.data.materials.append(hm)
    sun = bpy.data.lights.new("Sun", "SUN")
    sun.energy = 3.6
    sun.angle = radians(2)
    sun.color = kelvin(sun_k)
    so = bpy.data.objects.new("Sun", sun)
    bpy.context.scene.collection.objects.link(so)
    # The lamp shines along its -Z: tilt it down from the zenith toward the sun's opposite side.
    so.rotation_euler = (radians(90 - sun_elev), 0, radians(-sun_az) + radians(90))
    world = bpy.data.worlds.new("W")
    bpy.context.scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.74, 0.9, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.75
    cam = bpy.data.cameras.new("Cam")
    cam.lens = 18
    cam.clip_end = 600
    co = bpy.data.objects.new("Cam", cam)
    bpy.context.scene.collection.objects.link(co)
    h = radians(heading)
    co.location = (hx - 5.6 * cos(h), -(hy - 5.6 * sin(h)), 0.95 + 2.4)
    co.rotation_euler = (radians(84), 0, -h - radians(90))
    sc = bpy.context.scene
    sc.camera = co
    sc.render.resolution_x, sc.render.resolution_y = 960, 540
    sc.view_settings.view_transform = "Standard"
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 86
    sc.render.filepath = image
    bpy.ops.render.render(write_still=True)


args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
if args and args[0] == "preview":
    preview(args[1], args[2], args[3], args[4] if len(args) > 4 else "toward")
else:
    export()
