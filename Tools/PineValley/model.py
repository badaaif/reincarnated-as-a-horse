"""Build the valley in metres and export batches by collision policy."""

import bpy, random
from math import sin, cos, pi
from pathlib import Path

bpy.ops.wm.read_factory_settings(use_empty=True)
random.seed(461)
r = random.uniform
pick = random.choice
out = Path.cwd() / "build"
out.mkdir(exist_ok=True)
verts = []
faces = []
colors = []


def face(points, color):
    n = len(verts)
    verts.extend(points)
    faces.append(tuple(range(n, len(verts))))
    colors.extend([(*[v / 255 for v in bytes.fromhex(color)], 1)] * len(points))


def export(name):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    uv = mesh.uv_layers.new(name="Facet")
    for poly in mesh.polygons:
        for j, index in enumerate(poly.loop_indices):
            angle = 2 * pi * j / poly.loop_total
            uv.data[index].uv = (0.5 + 0.5 * cos(angle), 0.5 + 0.5 * sin(angle))
    attr = mesh.color_attributes.new(name="Paint", type="BYTE_COLOR", domain="CORNER")
    for a, c in zip(attr.data, colors):
        a.color_srgb = c
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(out / (name + ".fbx")),
        use_selection=True,
        mesh_smooth_type="FACE",
        axis_forward="-Y",
        axis_up="Z",
    )
    verts.clear()
    faces.clear()
    colors.clear()


def strip(a, b, c):
    for i in range(len(a)):
        face([a[i - 1], a[i], b[i], b[i - 1]], c)


def block(x, y, z, w, d, h, c, tilt=0):
    def ring(k):
        return [
            (
                x + i * w / 2,
                y + j * d / 2 * cos(tilt) - k * sin(tilt),
                z + k * cos(tilt) + j * d / 2 * sin(tilt),
            )
            for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        ]

    a, b = ring(-h / 2), ring(h / 2)
    strip(a, b, c)
    face(a[::-1], c)
    face(b, c)


def taper(x, y, z, w, t, h, c, n=7, rough=0.1):
    angles = [2 * pi * i / n for i in range(n)]

    def ring(rad, z):
        return [
            (
                x + rad * cos(a) * r(1 - rough, 1 + rough),
                y + rad * sin(a) * r(1 - rough, 1 + rough),
                z,
            )
            for a in angles
        ]

    a, b = ring(w, z), ring(t, z + h)
    strip(a, b, c)
    face(a[::-1], c)
    face(b, c)


def path(x):
    return 0 if x < 4 else 6 * sin((x - 4) * 0.095) ** 2


wood = "704432"
# Stepped banks leave a channel under the deck.
for x in [-39, 31]:
    block(x, 0, -1, 64, 130, 2, "6caa32")
block(-4, 0, -1.5, 6, 130, 2, "1596b9")
for i in range(22):
    block(
        -7.15 + i * 0.30,
        0,
        -0.08,
        0.296,
        5.6,
        0.20,
        pick(["be8450", "cb985d", "d9a56b"]),
    )
for s in [-1, 1]:
    for i in range(5):
        x = -7 + i * 1.5
        block(x, s * 2.65, 0.5, 0.25, 0.25, 1.45, wood)
        block(x, s * 2.65, 1.23, 0.31, 0.31, 0.09, "e2ad6b")
    for z in [0.44, 0.95]:
        block(-4, s * 2.65, z, 6.4, 0.15, 0.14, "985b38")
    for i in range(6):
        block(-12 - i * 2, s * 3.7, 0.5, 0.17, 0.17, 1.15, wood)
    for z in [0.39, 0.85]:
        block(-17, s * 3.7, z, 10, 0.11, 0.13, "ae7141")
# Alpine cabins with gables, ridge caps, lit windows and chimneys.
for x, y in [(17, -5), (30, 13), (-36, 6)]:
    block(x, y, 1.6, 6, 6, 3.2, "f7d495")
    block(x, y, 0.32, 6.1, 6.1, 0.64, "877268")
    for s in [-1, 1]:
        face(
            [
                (x + s * 3, -3 * s + y, 3.2),
                (x + s * 3, 3 * s + y, 3.2),
                (x + s * 3, y, 5.45),
            ],
            "c77e42",
        )
        block(x, y + s * 1.75, 4.15, 7, 4.48, 0.26, "bb4928", -s * 0.644)
        for j in [-2.85, -0.85, 0.85, 2.85]:
            block(x + s * 3, y + j, 1.63, 0.24, 0.19, 3.26, wood)
        block(x + s * 3, y, 1.15, 0.14, 1.45, 2.3, wood)
        for j in [-1.85, 1.85]:
            block(x + s * 3, y + j, 1.8, 0.16, 1.29, 1.44, wood)
            for k in [-1, 1]:
                block(x + s * 3.1, y + j + k * 0.275, 1.8, 0.08, 0.44, 1.15, "ffb633")
        block(x + s * 3, y, 3.14, 0.21, 6.1, 0.22, wood)
    block(x, y, 5.52, 7, 0.24, 0.22, "743928")
    block(x + 1.5, y + 1, 5, 0.75, 0.75, 2.6, "846258")
    block(x + 1.5, y + 1, 6.32, 0.91, 0.91, 0.21, wood)
trees = []
for i in range(640):
    x, y = r(-60, 55), r(-53, 53)
    if (
        abs(y - path(x)) < r(5, 9)
        or -9 < x < 1
        or any(
            abs(x - a) < 5 and abs(y - b) < 5 for a, b in [(17, -5), (30, 13), (-36, 6)]
        )
    ):
        continue
    h = r(4, 12)
    taper(x, y, -0.1, h * 0.036, h * 0.018, h * 0.66, wood)
    trees.append((x, y, h))
for i in range(42):
    a = i * 2 * pi / 42
    x, y = 84 * cos(a), 84 * sin(a)
    h = r(11, 24)
    taper(x, y, -4, 31, 8, h * 0.78, pick(["758aa1", "617c92", "8398a6"]), 8, 0.26)
    taper(x, y, h * 0.78 - 4, 8.4, 0.55, h * 0.28, "e5eff4", 8, 0.12)
export("Valley")
for x, y, h in trees:
    palette = pick(
        [
            ["175449", "21705a", "368858"],
            ["245942", "448248", "6a9e49"],
            ["184747", "25645b", "328172"],
        ]
    )
    for j, c in enumerate(palette):
        taper(
            x,
            y,
            h * (0.2 + j * 0.19),
            h * (0.216 - 0.041 * j),
            0.035,
            h * 0.43,
            c,
            8,
            0.15,
        )
for x in range(-65, 60):
    if -7 <= x < -1:
        continue

    def edge(t, s):
        return (t, path(t) + s * (2.05 + 0.17 * sin(t * 4 + s)), 0.012)

    face([edge(x, -1), edge(x + 1, -1), edge(x + 1, 1), edge(x, 1)], "dea957")
for i in range(2600):
    x = r(-37, 40)
    y = path(x) + pick([-1, 1]) * r(2.23, 15)
    if -7 < x < -1:
        continue
    if i % 8 == 0:
        w = r(0.08, 0.54)
        taper(
            x,
            y,
            -0.04,
            w,
            w * 0.62,
            w * 0.84,
            pick(["788080", "98958a", "a5ac96"]),
            6,
            0.28,
        )
    else:
        h = r(0.10, 0.34)
        for j in range(3):
            taper(
                x + j * 0.095,
                y,
                0,
                0.074,
                0.009,
                h * r(0.6, 1.2),
                pick(["609539", "c1d64a", "81ad35"]),
                4,
            )
        if i % 4 == 0:
            taper(x, y, h, 0.088, 0.045, 0.085, pick(["ffcb32", "fff6cf", "bc86ed"]), 5)
for i in range(260):
    block(r(-6.9, -1.1), r(-35, 35), -0.484, 0.07, r(0.22, 1.6), 0.01, "9ae6db")
export("Grove")
bpy.ops.wm.save_as_mainfile(filepath=str(out / "PineValley.blend"))
