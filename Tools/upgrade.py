import bpy as b, numpy as np, math, random, os
from mathutils import Vector
from math import pi, sin, cos

s = b.context.scene


def pt(x, y, z=0):
    return ((x - 390) / 225, z / 225, (522 - y) / 225)


def get(name):
    return next(o for o in s.objects if o.name.startswith(name))


body = get("Naqeeb")
tail = get("Tail")
mane = get("Mane")


def active(o):
    b.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    b.context.view_layer.objects.active = o


def coords(o):
    a = np.empty(len(o.data.vertices) * 3, "f")
    o.data.vertices.foreach_get("co", a)
    x, z, y = a.reshape(-1, 3).T
    return x * 225 + 390, 522 - y * 225, z * 225


def cl(a):
    return np.clip(a, 0, 1)


def ramp(a):
    a = cl(a)
    return a * a * (3 - 2 * a)


def bell(a):
    return np.exp(-a * a)


def solid(name, c, r=0.45):
    m = b.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs[0].default_value = (*c, 1)
    p.inputs["Roughness"].default_value = r
    return m


me = body.data
active(body)
mod = body.modifiers.new("Soften transitions", "SMOOTH")
mod.factor = 0.89
mod.iterations = 10
b.ops.object.modifier_move_to_index(modifier=mod.name, index=0)
b.ops.object.modifier_apply(modifier=mod.name)
x, y, z = coords(body)
a = abs(z)


def g(cx, cy, w, h):
    return bell((x - cx) / w) * bell((y - cy) / h)


X = x.copy()
Y = y.copy()
Z = z.copy()
X -= g(207, 240, 27, 51) * (10 * bell((a - 27) / 21) - 4 * bell(a / 9))
X += g(614, 215, 29, 55) * (6 * bell((a - 30) / 22) - 7 * bell(a / 9))
Y += g(535, 139, 60, 21) * (4 * bell(a / 11) - 3 * bell((a - 26) / 19))
Z += (
    np.sign(z)
    * ramp(a / 22)
    * (
        5 * g(553, 224, 40, 65)
        + 4 * g(271, 231, 32, 50)
        - 3 * g(124, 74, 13, 9)
        + 3 * g(130, 63, 18, 7)
        + 4 * g(142, 100, 20, 18)
        + 2 * g(81, 141, 14, 13)
    )
)
X += g(63, 142, 14, 12) * bell((a - 14) / 7) * 5
me.vertices.foreach_set("co", np.column_stack(pt(X, Y, Z)).astype("f").ravel())
me.update()
norm = np.empty(len(x) * 3, "f")
me.vertices.foreach_get("normal", norm)
side = abs(norm.reshape(-1, 3)[:, 1])
# continuous bay coat, black points and irregular white star
c = np.tile([0.247, 0.061, 0.018], (len(x), 1))


def tint(rgb, mask):
    c[:] += (np.array(rgb) - c) * cl(mask)[:, None]


tint([0.113, 0.024, 0.009], 0.45 * g(400, 150, 200, 38) + 0.6 * g(146, 72, 90, 58))
tint([0.38, 0.124, 0.042], 0.48 * g(390, 277, 145, 43) + 0.55 * g(109, 122, 43, 17))
tint([0.015, 0.008, 0.006], ramp((y - 305 + 10 * np.sin(x / 19)) / 76))
tint([0.044, 0.031, 0.023], ramp((y - 485) / 16))
tint([0.021, 0.013, 0.011], ramp((y - 116) / 31) * ramp((144 - x) / 28))
tint([0.018, 0.008, 0.005], g(123, 74, 16, 12) * 1.5)
tint([0.012, 0.006, 0.004], ramp((35 - y) / 20))
tint(
    [0.013, 0.007, 0.005],
    ramp((x - 135) / 40)
    * ramp((351 - x) / 53)
    * ramp(
        (
            np.interp(
                x,
                [144, 177, 199, 222, 251, 293, 319, 351],
                [27, 24, 27, 35, 54, 101, 128, 149],
            )
            + 14
            - y
        )
        / 14
    )
    * ramp((29 - a) / 13),
)
star = abs(z + 1.8 * np.sin(y / 6)) + 0.69 * abs(y - 56) + 0.75 * np.sin(z * 2 + y)
tint([0.72, 0.62, 0.51], ramp((10 - star) / 2) * ramp((114 - x) / 12))
attr = me.color_attributes.new(name="Bay pigment", type="FLOAT_COLOR", domain="POINT")
attr.data.foreach_set(
    "color", np.column_stack([c, np.ones(len(x))]).astype("f").ravel()
)
coat = me.materials[0]
n = coat.node_tree.nodes
l = coat.node_tree.links.new
p = n.get("Principled BSDF")


def node(t, x, y):
    v = n.new(t)
    v.location = (x, y)
    return v


v = node("ShaderNodeVertexColor", -1020, 550)
v.layer_name = "Bay pigment"
f = me.attributes.new("Flank", type="FLOAT", domain="POINT")
f.data.foreach_set(
    "value",
    (
        0.77
        * ramp((side - 0.32) / 0.55)
        * ramp((a - 5) / 13)
        * ramp((493 - y) / 20)
        * np.where(x < 170, 0.95, 1)
    ).astype("f"),
)
fac = node("ShaderNodeAttribute", -1020, 750)
fac.attribute_name = "Flank"
mix = node("ShaderNodeMixRGB", -300, 420)
l(fac.outputs["Fac"], mix.inputs[0])
l(v.outputs[0], mix.inputs[1])
l(next(i for i in n if i.type == "TEX_IMAGE").outputs[0], mix.inputs[2])
tex = node("ShaderNodeTexCoord", -1300, -300)
mp = node("ShaderNodeVectorMath", -1090, -300)
mp.operation = "MULTIPLY"
mp.inputs[1].default_value = (0.72, 2.1, 1.6)
l(tex.outputs["Generated"], mp.inputs[0])
noise = next(i for i in n if i.type == "TEX_NOISE")
l(mp.outputs[0], noise.inputs[0])
noise.inputs["Scale"].default_value = 370
mult = node("ShaderNodeMixRGB", -70, 490)
mult.blend_type = "MULTIPLY"
mult.inputs[0].default_value = 0.42
l(mix.outputs[0], mult.inputs[1])
l(noise.outputs[0], mult.inputs[2])
l(mult.outputs[0], p.inputs[0])
p.inputs["Roughness"].default_value = 0.46
p.inputs["Specular IOR Level"].default_value = 0.22
p.inputs["Sheen Weight"].default_value = 0.055
tail.data.materials[0] = solid("Raven • tail core", (0.009, 0.005, 0.004), 0.53)
# swept circular cyclorama
o = get("Seamless")
m = o.data
m.clear_geometry()
profile = (
    [(3, 0)]
    + [(3 + 3 * sin(i * pi / 48), 3 - 3 * cos(i * pi / 48)) for i in range(1, 25)]
    + [(6, 15)]
)
faces = [tuple(range(96))]
for i in range(len(profile) - 1):
    for j in range(96):
        k = i * 96 + j
        h = i * 96 + (j + 1) % 96
        faces.append((h, k, k + 96, h + 96))
m.from_pydata(
    [
        (r * cos(j * pi / 48), r * sin(j * pi / 48), h)
        for r, h in profile
        for j in range(96)
    ],
    [],
    faces,
)
for f in m.polygons:
    f.use_smooth = True
# lower rim, nostrils, lips and forelock
headparts = []
skin = solid("Velvet • muzzle", (0.022, 0.013, 0.011), 0.56)
dark = solid("Nostril depth", (0.003, 0.0015, 0.001), 0.76)


def ball(name, pos, dims, material, angle=0):
    b.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=20, location=pt(*pos))
    o = b.context.object
    o.name = name
    o.scale = Vector(dims) / 225
    o.rotation_euler.y = angle
    o.data.materials.append(material)
    b.ops.object.shade_smooth()
    headparts.append(o)
    return o


def line(name, points, r, material):
    cu = b.data.curves.new(name, "CURVE")
    cu.dimensions = "3D"
    cu.bevel_depth = r / 225
    cu.bevel_resolution = 2
    cu.resolution_u = 5
    cu.materials.append(material)
    sp = cu.splines.new("NURBS")
    sp.points.add(len(points) - 1)
    sp.order_u = 3
    sp.use_endpoint_u = True
    for i, w in enumerate(points):
        sp.points[i].co = (*pt(*w), 1)
        sp.points[i].radius = 0.15 + 0.85 * sin(pi * i / (len(points) - 1)) ** 0.5
    o = b.data.objects.new(name, cu)
    s.collection.objects.link(o)
    headparts.append(o)


for sign in [-1, 1]:
    eye = next(
        o for o in s.objects if o.name.startswith("Eye") and o.location.y * sign > 0
    )
    headparts.append(eye)
    eye.location = pt(123, 74, sign * 31.8)
    eye.scale = Vector((6.8, 4.1, 4.6)) / 225
    for t in [-1, 1]:
        line(
            "Eyelid",
            [
                (
                    123 + 8 * cos(u),
                    74 + t * 4.8 * sin(u) - 1.6 * cos(u),
                    sign * (32.6 + 1.6 * sin(u)),
                )
                for u in np.linspace(0, pi, 11)
            ],
            1.05,
            skin,
        )
    o = ball("Naris", (68, 142, sign * 17), (4.5, 2.6, 7.1), dark, 0.32)
    o.rotation_euler.z = -sign * 0.75
    line(
        "Alar fold",
        [
            (68 + 5 * cos(u), 142 + 7.6 * sin(u), sign * (17 + 4 * cos(u)))
            for u in np.linspace(-3.3, 1.3, 18)
        ],
        1.4,
        skin,
    )
    line(
        "Lip seam",
        [
            (69, 158, 0),
            (71, 159, sign * 10),
            (80, 159, sign * 17),
            (91, 156, sign * 17),
            (99, 150, sign * 10),
        ],
        0.85,
        dark,
    )
random.seed(6)
for i in range(90):
    z = random.uniform(-11, 11)
    d = random.uniform(-4, 6)
    line(
        "Forelock",
        [
            (152, 30, z),
            (135, 21 + d, z),
            (118, 28 + d, z * 0.75),
            (108, 36 + d, z - 2),
            (96 + d, 49 + d, z - 5),
        ],
        random.uniform(0.13, 0.45),
        mane.data.materials[0],
    )
get("Seamless").scale = (4, 4, 4)
# rig
arm = b.data.armatures.new("Naqeeb | equine skeleton")
rig = b.data.objects.new("NAQEEB • Pose controls", arm)
s.collection.objects.link(rig)
active(rig)
b.ops.object.mode_set(mode="EDIT")


def bone(name, start, end, parent=None):
    e = arm.edit_bones.new(name)
    e.head = pt(*start)
    e.tail = pt(*end)
    if parent:
        e.parent = arm.edit_bones[parent]
    e.use_deform = name != "Root"


bone("Root", (395, 520), (320, 520))
bone("Pelvis", (550, 210), (465, 202), "Root")
bone("Spine", (465, 202), (345, 201), "Pelvis")
bone("Chest", (345, 201), (272, 184), "Spine")
bone("Neck", (272, 184), (207, 102), "Chest")
bone("Poll", (207, 102), (142, 64), "Neck")
bone("Head", (142, 64), (80, 145), "Poll")
for sign, suffix in [(-1, ".L"), (1, ".R")]:
    bone(
        "Ear" + suffix,
        (132 if sign < 0 else 115, 38, sign * 18),
        (123 if sign < 0 else 103, 8, sign * 18),
        "Head",
    )
T = [(587, 166), (642, 209), (658, 275), (669, 343), (679, 410), (682, 472)]
for j in range(5):
    bone("Tail" + str(j + 1), T[j], T[j + 1], "Pelvis" if j == 0 else "Tail" + str(j))
legs = []
for side, suf, front, back in [
    (
        -39,
        ".L",
        [
            (299, 185),
            (250, 254),
            (274, 308),
            (280, 391),
            (288, 473),
            (273, 501),
            (253, 518),
        ],
        [(544, 202), (521, 272), (620, 365), (634, 473), (621, 502), (604, 518)],
    ),
    (
        39,
        ".R",
        [
            (299, 185),
            (233, 254),
            (237, 308),
            (227, 391),
            (213, 470),
            (195, 499),
            (173, 518),
        ],
        [(544, 202), (509, 272), (531, 372), (500, 473), (478, 502), (457, 518)],
    ),
]:
    for fore, points, names in [
        (
            True,
            front,
            ["Scapula", "UpperArm", "Forearm", "Cannon.F", "Pastern.F", "Hoof.F"],
        ),
        (False, back, ["Thigh", "Gaskin", "Cannon.H", "Pastern.H", "Hoof.H"]),
    ]:
        parent = "Chest" if fore else "Pelvis"
        names = [name + suf for name in names]
        legs.append((fore, side, points, names))
        for name, a0, a1 in zip(names, points, points[1:]):
            bone(name, (*a0, side), (*a1, side), parent)
            parent = name
b.ops.object.mode_set(mode="OBJECT")
arm.display_type = "OCTAHEDRAL"
rig.show_in_front = True
for pb in rig.pose.bones:
    pb.rotation_mode = "XYZ"
    pb.color.palette = (
        "THEME04"
        if pb.name.endswith(".L")
        else "THEME03"
        if pb.name.endswith(".R")
        else "THEME09"
    )


def bind(o, weights):
    active(o)
    o.parent = rig
    for name, w in weights.items():
        group = o.vertex_groups.new(name=name)
        u = np.rint(w * 100).astype(int)
        for val in np.unique(u):
            if val > 0:
                group.add(
                    np.flatnonzero(u == val).tolist(), float(val) / 100, "REPLACE"
                )
    md = o.modifiers.new("Equine deformation", "ARMATURE")
    md.object = rig
    md.use_deform_preserve_volume = True
    b.ops.object.modifier_move_to_index(modifier=md.name, index=0)


def weights(o):
    x, y, z = coords(o)
    w = {}

    def layer(name, mask):
        for key in w:
            w[key] *= 1 - mask
        w[name] = mask.copy()

    w["Pelvis"] = np.ones_like(x)
    layer("Spine", ramp((507 - x) / 92))
    layer("Chest", ramp((390 - x) / 85))
    layer("Neck", ramp((306 - x + 0.52 * (148 - y)) / 83) * ramp((240 - y) / 86))
    layer("Poll", ramp((241 - x + 0.38 * (99 - y)) / 68))
    layer("Head", ramp((186 - x + 0.30 * (y - 95)) / 39))
    for sign, suf in [(-1, ".L"), (1, ".R")]:
        layer(
            "Ear" + suf,
            ramp((44 - y) / 16) * ramp((sign * z - 7) / 7) * ramp((160 - x) / 20),
        )
    if o == body:
        for fore, side, pts, names in legs:
            mask = (
                ramp((y - (193 if fore else 182)) / 105)
                * ramp((z * np.sign(side) + 7) / 22)
                * (ramp((365 - x) / 54) if fore else ramp((x - 443) / 60))
            )
            mask *= np.where(y < 307, ramp((abs(z) - 6) / 26), 1)
            layer(names[0], mask)
            for name, (_, joint) in zip(names[1:], pts[1:-1]):
                radius = (
                    32
                    if joint < 320
                    else 20
                    if joint < 430
                    else 10
                    if joint < 490
                    else 6
                )
                t = ramp((y - joint + radius) / (2 * radius))
                prev = names[names.index(name) - 1]
                w[name] = w[prev] * t
                w[prev] *= 1 - t
    return w


def tailweights(o):
    x, y, z = coords(o)
    w = {}
    rem = np.ones_like(x)
    for j in range(5):
        u = ramp((y - T[j + 1][1] + 32) / 64) if j < 4 else 0
        w["Tail" + str(j + 1)] = rem * (1 - u)
        rem = rem * u
    return w


bind(body, weights(body))
bind(tail, tailweights(tail))
# split hair by root location and skin strand vertices
cu = mane.data
cu.bevel_resolution = 0
for sp in cu.splines:
    sp.resolution_u = 2
active(mane)
b.ops.object.convert(target="MESH")
mane = b.context.object
w = weights(mane)
mask = coords(mane)[0] > 470
for k in w:
    w[k][mask] = 0
for k, vv in tailweights(mane).items():
    w[k] = vv * mask
bind(mane, w)
b.context.view_layer.update()
for o in headparts:
    orig = o.matrix_world.copy()
    o.parent = rig
    o.parent_type = "BONE"
    o.parent_bone = "Head"
    o.matrix_world = orig
active(rig)
b.context.view_layer.update()
# reusable action with a lifted near foreleg and a nod
s.frame_start = 1
s.frame_end = 72
s.render.fps = 24
for frame, factor in [(1, 0), (19, 0.6), (36, 1), (54, 0.7), (72, 0)]:
    for name, angle in [
        ("Neck", -5),
        ("Poll", -4),
        ("Head", 3),
        ("Scapula.L", -7),
        ("UpperArm.L", -12),
        ("Forearm.L", -19),
        ("Cannon.F.L", 69),
        ("Pastern.F.L", 12),
        ("Hoof.F.L", -9),
        ("Ear.R", -12),
        ("Ear.L", 7),
    ]:
        pb = rig.pose.bones[name]
        axis = pb.bone.matrix_local.to_3x3().inverted() @ Vector((0, 1, 0))
        pb.rotation_euler = (
            axis.to_track_quat("Z", "Y").to_euler() if False else (0, 0, 0)
        )
        from mathutils import Quaternion

        pb.rotation_euler = Quaternion(axis, math.radians(angle * factor)).to_euler()
        pb.keyframe_insert("rotation_euler", frame=frame)
    for j in range(5):
        pb = rig.pose.bones["Tail" + str(j + 1)]
        pb.rotation_euler.x = (
            0.11 * sin((frame - 1) * 2 * pi / 71) * (-1 if j >= 3 else 1)
        )
        pb.keyframe_insert("rotation_euler", frame=frame)
rig.animation_data.action.name = "Naqeeb | foreleg lift and nod"
s.frame_set(1)
s.render.filepath = "//Naqeeb-Rigged.png"
s.camera.location = (-5, -9, 2.05)
s.camera.rotation_euler = (
    (Vector((-0.05, 0, 1.14)) - s.camera.location).to_track_quat("-Z", "Y").to_euler()
)
for area in b.context.screen.areas:
    if area.type == "VIEW_3D":
        area.spaces.active.overlay.show_overlays = True
        area.spaces.active.overlay.show_floor = False
        area.spaces.active.overlay.show_axis_x = False
        area.spaces.active.overlay.show_axis_y = False
        area.spaces.active.shading.type = "SOLID"
        area.spaces.active.shading.color_type = "VERTEX"
rig.show_in_front = False
for o in s.objects:
    if o.type in ["LIGHT", "CAMERA"]:
        o.hide_set(True)
b.ops.wm.save_as_mainfile(filepath=os.getcwd() + "/Naqeeb-Rigged.blend", compress=True)
