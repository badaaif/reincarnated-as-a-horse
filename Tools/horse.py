import bpy as b, numpy as np, math, random, os
from mathutils import Vector
from math import sin, cos, pi

D = os.getcwd() + "/"
s = b.context.scene
for o in list(s.objects):
    b.data.objects.remove(o, do_unlink=True)


def pt(x, y, z):
    return ((x - 390) / 225, z / 225, (522 - y) / 225)


def mat(name, col, rough):
    m = b.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = (*col, 1)
    p.inputs["Roughness"].default_value = rough
    return m


coat = mat("Bay • chestnut undercoat", (0.2, 0.05, 0.02), 0.55)
n = coat.node_tree.nodes
l = coat.node_tree.links.new
p = n.get("Principled BSDF")
im = n.new("ShaderNodeTexImage")
im.image = b.data.images.load(D + "coat.png")
im.location = (-520, 210)
l(im.outputs[0], p.inputs[0])
p.inputs["Specular IOR Level"].default_value = 0.14
noise = n.new("ShaderNodeTexNoise")
noise.inputs["Scale"].default_value = 520
noise.location = (-630, -150)
bum = n.new("ShaderNodeBump")
bum.inputs["Strength"].default_value = 0.24
bum.inputs["Distance"].default_value = 0.00055
bum.location = (-260, -180)
l(noise.outputs[0], bum.inputs["Height"])
l(bum.outputs[0], p.inputs["Normal"])
eye = mat("Dark amber • cornea", (0.018, 0.007, 0.003), 0.14)
hair = mat("Ebony • guard hairs", (0.012, 0.007, 0.006), 0.4)
V = []
F = []


def loft(data, side=0, vertical=True):
    start = len(V)
    N = 40
    for i, row in enumerate(data):
        t, a, c, w, *extra = row
        for j in range(N):
            q = 2 * pi * j / N
            u = (a + c) / 2 + (c - a) / 2 * cos(q)
            v = side + w * sin(q)
            V.append(pt(u, t, v) if vertical else pt(t, u, v))
            k = start + i * N + j
            h = start + i * N + (j + 1) % N
            if i:
                F.append((k - N, h - N, h, k))
    F.extend(
        [tuple(range(start + N - 1, start - 1, -1)), tuple(range(len(V) - N, len(V)))]
    )


def finish(name, remesh=False):
    me = b.data.meshes.new(name)
    me.from_pydata(V, [], F)
    me.update()
    V.clear()
    F.clear()
    o = b.data.objects.new(name, me)
    s.collection.objects.link(o)
    b.context.view_layer.objects.active = o
    o.select_set(True)
    import bmesh

    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(me)
    bm.free()
    if remesh:
        me.remesh_voxel_size = 0.009
        b.ops.object.voxel_remesh()
        me = o.data
        mod = o.modifiers.new("Blend anatomy", "SMOOTH")
        mod.factor = 0.82
        mod.iterations = 6
        b.ops.object.modifier_apply(modifier=mod.name)
    me.materials.append(coat)
    me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool))
    xyz = np.empty(len(me.vertices) * 3, "f")
    me.vertices.foreach_get("co", xyz)
    x, z, y = xyz.reshape(-1, 3).T
    yy, xx = uvmap[
        np.s_[
            :,
            np.rint((522 - y * 225) * 1.92).astype(int),
            np.rint((390 + x * 225) * 1.92).astype(int),
        ]
    ]
    ids = np.empty(len(me.loops), "i")
    me.loops.foreach_get("vertex_index", ids)
    uv = me.uv_layers.new()
    uv.data.foreach_set(
        "uv",
        np.stack([(xx + 0.5) / 1536, 1 - (yy + 0.5) / 1024], 1)[ids]
        .astype("f")
        .ravel(),
    )
    mod = o.modifiers.new("Surface refinement", "SUBSURF")
    mod.levels = 1
    mod.render_levels = 1
    o.select_set(False)
    return o


uvmap = np.load(D + "uv.npy")
loft(
    [
        (197, 227, 246, 12),
        (204, 192, 265, 37),
        (220, 168, 283, 57),
        (250, 142, 298, 69),
        (290, 126, 303, 75),
        (324, 134, 304, 73),
        (366, 155, 305, 77),
        (404, 158, 301, 78),
        (440, 154, 292, 73),
        (480, 145, 276, 62),
        (503, 139, 271, 63),
        (531, 135, 278, 75),
        (560, 139, 291, 75),
        (592, 151, 297, 62),
        (612, 173, 273, 43),
        (623, 200, 241, 21),
        (625, 214, 226, 8),
    ],
    0,
    False,
)
loft(
    [
        (24, 149, 181, 9),
        (30, 125, 210, 19),
        (44, 121, 232, 30),
        (66, 133, 262, 32),
        (92, 147, 285, 35),
        (115, 166, 305, 41),
        (134, 181, 326, 48),
        (162, 194, 344, 55),
        (199, 205, 340, 61),
        (243, 212, 313, 55),
        (270, 236, 290, 32),
    ]
)
loft(
    [
        (27, 124, 143, 9),
        (38, 109, 151, 24),
        (55, 96, 158, 30),
        (73, 90, 166, 34),
        (92, 82, 168, 35),
        (111, 70, 159, 31),
        (125, 62, 133, 25),
        (138, 59, 111, 22),
        (151, 64, 100, 21),
        (163, 73, 96, 14),
        (166, 81, 91, 6),
    ]
)
for x, z in [(102, 18), (122, -18)]:
    loft(
        [
            (6, x, x + 3, 2),
            (18, x + 1, x + 14, 6),
            (32, x + 7, x + 23, 8),
            (48, x + 16, x + 26, 6),
        ],
        z,
    )
loft(
    [
        (191, 244, 320, 26),
        (240, 232, 310, 35),
        (281, 243, 298, 28),
        (320, 251, 293, 21),
        (364, 262, 293, 15),
        (390, 266, 295, 15),
        (412, 272, 292, 10),
        (449, 276, 297, 10),
        (474, 275, 302, 14),
        (484, 273, 295, 11),
        (501, 260, 285, 13),
        (509, 255, 290, 17),
        (522, 249, 286, 18),
    ],
    -39,
)
loft(
    [
        (223, 218, 277, 25),
        (296, 215, 263, 23),
        (340, 219, 254, 17),
        (383, 212, 244, 15),
        (408, 211, 234, 11),
        (450, 203, 227, 11),
        (469, 198, 226, 14),
        (481, 193, 215, 10),
        (497, 182, 207, 12),
        (505, 177, 212, 16),
        (522, 170, 207, 18),
    ],
    39,
)
loft(
    [
        (170, 507, 601, 29),
        (221, 485, 618, 42),
        (266, 505, 610, 38),
        (300, 541, 603, 31),
        (329, 565, 616, 24),
        (355, 588, 636, 17),
        (381, 604, 637, 15),
        (403, 614, 638, 12),
        (448, 620, 646, 12),
        (473, 620, 650, 15),
        (486, 618, 640, 10),
        (501, 610, 636, 13),
        (510, 605, 640, 17),
        (522, 600, 636, 18),
    ],
    -39,
)
loft(
    [
        (195, 471, 581, 32),
        (251, 470, 577, 39),
        (293, 494, 558, 29),
        (328, 502, 544, 22),
        (354, 508, 549, 19),
        (377, 511, 554, 18),
        (409, 510, 535, 12),
        (451, 494, 519, 12),
        (473, 484, 515, 15),
        (485, 478, 501, 11),
        (498, 465, 492, 14),
        (507, 460, 494, 16),
        (522, 453, 490, 18),
    ],
    39,
)
body = finish("Naqeeb • warmblood", True)
tail = [
    (157, 582, 602, 7),
    (170, 598, 648, 16),
    (198, 620, 666, 22),
    (230, 625, 672, 23),
    (270, 625, 690, 26),
    (305, 634, 693, 25),
    (331, 635, 704, 30),
    (355, 637, 699, 27),
    (385, 644, 709, 26),
    (409, 653, 710, 23),
    (437, 657, 703, 20),
    (460, 669, 695, 10),
    (474, 678, 684, 2),
]
loft(tail)
finish("Tail • dock and locks")
random.seed(29)
cur = b.data.curves.new("Silk strands", "CURVE")
cur.dimensions = "3D"
cur.bevel_depth = 0.00052
cur.bevel_resolution = 1
cur.materials.append(hair)
ob = b.data.objects.new("Mane and tail • flyaways", cur)
s.collection.objects.link(ob)


def strand(points):
    sp = cur.splines.new("NURBS")
    sp.points.add(len(points) - 1)
    for i, v in enumerate(points):
        sp.points[i].co = (*v, 1)
        sp.points[i].radius = (1 - i / len(points)) ** 0.6
    sp.order_u = 3
    sp.use_endpoint_u = True
    sp.resolution_u = 3


for j in range(850):
    q = random.uniform(0, 6.28)
    r = random.uniform(0.78, 1.18)
    dy = random.uniform(-33, 8)
    strand(
        [
            pt(
                (a + c) / 2 + cos(q) * (c - a) * r / 2 + sin(t * 0.101 + q) * 3,
                t + dy * (t / 475) ** 4,
                w * r * sin(q) + random.uniform(-2, 2),
            )
            for t, a, c, w in tail
        ]
    )
for j in range(440):
    x = random.uniform(144, 319)
    y = np.interp(
        x, [144, 177, 199, 222, 251, 293, 319], [27, 24, 27, 35, 54, 101, 128]
    )
    z = random.uniform(-10, 9)
    strand(
        [
            pt(x + i * 4, y + i * i * 0.42 + random.uniform(-2, 2), z - i * 3)
            for i in range(8)
        ]
    )
for side in [-1, 1]:
    b.ops.mesh.primitive_uv_sphere_add(
        segments=40, ring_count=24, location=pt(123, 74, side * 32)
    )
    o = b.context.object
    o.name = "Eye • limbus"
    o.scale = (0.031, 0.017, 0.021)
    o.rotation_euler.y = -0.18
    o.data.materials.append(eye)
    b.ops.object.shade_smooth()
b.ops.mesh.primitive_plane_add(size=200)
o = b.context.object
o.name = "Seamless • limestone"
o.data.materials.append(mat("Stone", (0.29, 0.265, 0.235), 0.85))


def aim(o, t):
    o.rotation_euler = (Vector(t) - o.location).to_track_quat("-Z", "Y").to_euler()


b.ops.object.camera_add(location=(-2.4, -10, 1.85))
cam = b.context.object
cam.data.lens = 85
aim(cam, (-0.05, 0, 1.15))
s.camera = cam
for pos, power, size in [
    ((-3, -4, 5), 420, 4),
    ((2, 2, 4), 650, 3),
    ((0, -1, 6), 230, 5),
]:
    b.ops.object.light_add(type="AREA", location=pos)
    o = b.context.object
    o.data.energy = power
    o.data.shape = "DISK"
    o.data.size = size
    aim(o, (0, 0, 1))
s.world = b.data.worlds.new("Soft daylight")
s.world.use_nodes = True
s.world.node_tree.nodes["Background"].inputs[0].default_value = (0.6, 0.65, 0.72, 1)
s.render.engine = "CYCLES"
s.cycles.samples = 18
s.cycles.use_denoising = True
s.render.resolution_x = 1800
s.render.resolution_y = 1200
s.render.resolution_percentage = 100
s.render.filepath = D + "Naqeeb.png"
s.view_settings.view_transform = "AgX"
s.view_settings.look = "AgX - Medium High Contrast"
for a in b.context.screen.areas:
    if a.type == "VIEW_3D":
        a.spaces.active.region_3d.view_perspective = "CAMERA"
        a.spaces.active.overlay.show_overlays = False
        a.spaces.active.shading.color_type = "TEXTURE"
b.ops.object.select_all(action="DESELECT")
body.select_set(True)
b.context.view_layer.objects.active = body
b.ops.file.pack_all()
b.ops.wm.save_as_mainfile(filepath=D + "Naqeeb.blend")
