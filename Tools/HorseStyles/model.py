"""Fit low-poly sunglasses and a bandana to Naqeeb and skin them to her rig.

Run from the repository root:
    blender -b Art/Naqeeb-Diorama.blend --python-exit-code 1 -P Tools/HorseStyles/model.py
Writes build/horse-styles/Naqeeb-Styles.blend. Both styles are pushed outward
until they clear Naqeeb's skin on every frame of every gait.
"""
import math
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.interpolate import poly_3d_calc
from mathutils.bvhtree import BVHTree

scene = bpy.context.scene
rig = scene.objects["NAQEEB • Pose controls"]
body = scene.objects["Naqeeb • warmblood"]
rig.data.pose_position = "REST"
bpy.context.view_layer.update()
depsgraph = bpy.context.evaluated_depsgraph_get()
skin = body.evaluated_get(depsgraph)
bvh = BVHTree.FromObject(skin, depsgraph)
to_world = body.matrix_world.copy()
to_local = to_world.inverted()
Y = Vector((0, 1, 0))


def surface(origin, direction, offset):
    """Point `offset` metres outside the first skin hit from inside."""
    direction = direction.normalized()
    hit, _, _, _ = bvh.ray_cast(to_local @ origin, to_local.to_3x3() @ direction)
    assert hit is not None, (origin, direction)
    return to_world @ hit + direction * offset


def mat(name, rgb, roughness=0.85, metallic=0.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    m.roughness = roughness
    m.use_nodes = True
    shader = m.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    return m


def slab(outline, normal, thickness):
    """Extrude a closed outline along `normal`: two caps and the sides."""
    n = len(outline)
    verts = [p + normal * thickness for p in outline] + list(outline)
    faces = [list(range(n)), list(range(2 * n - 1, n - 1, -1))]
    faces += [[i, (i + 1) % n, n + (i + 1) % n, n + i] for i in range(n)]
    return verts, faces


def tube(points, size):
    """Square-section bar through `points`."""
    verts, faces = [], []
    for i, p in enumerate(points):
        ahead = points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]
        side = ahead.cross(Vector((0, 0, 1)))
        if side.length < 1e-4:
            side = ahead.cross(Y)
        side.normalize()
        up = side.cross(ahead).normalized()
        verts += [p + (side * a + up * c) * size for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for i in range(len(points) - 1):
        a, b = 4 * i, 4 * i + 4
        faces += [[a + k, a + (k + 1) % 4, b + (k + 1) % 4, b + k] for k in range(4)]
    faces += [[3, 2, 1, 0], [b, b + 1, b + 2, b + 3]]
    return verts, faces


def bend(a, control, b, steps):
    return [a.lerp(control, t).lerp(control.lerp(b, t), t) for t in np.linspace(0, 1, steps)]


class Builder:
    def __init__(self):
        self.verts, self.faces, self.mats, self.push = [], [], [], []

    def add(self, part, material, push):
        """`push` is the direction each vertex moves if it cuts into the skin."""
        verts, faces = part
        base = len(self.verts)
        self.verts += verts
        self.faces += [[base + i for i in f] for f in faces]
        self.mats += [material] * len(faces)
        self.push += [p.normalized() for p in push] if isinstance(push, list) else [push.normalized()] * len(verts)

    def object(self, name, materials):
        data = bpy.data.meshes.new(name)
        data.from_pydata([tuple(v) for v in self.verts], [], self.faces)
        for m in materials:
            data.materials.append(m)
        for poly, index in zip(data.polygons, self.mats):
            poly.material_index = index
            poly.use_smooth = False
        data.validate()
        bm = bmesh.new()
        bm.from_mesh(data)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(data)
        bm.free()
        obj = bpy.data.objects.new(name, data)
        wardrobe.objects.link(obj)
        return obj


# Styles are optional extras: keep them apart from Naqeeb herself.
wardrobe = bpy.data.collections.new("Horse styles • optional")
scene.collection.children.link(wardrobe)

# --- Sunglasses ---------------------------------------------------------
gold = mat("Shades • gold", (0.86, 0.56, 0.1), 0.35, 0.8)
lens = mat("Shades • lens", (0.012, 0.016, 0.03), 0.12)
glint = mat("Shades • glint", (0.62, 0.78, 0.92), 0.3)
# The two heads share eye positions within 12 mm. Each lens wraps one side
# of the skull. The bridge follows the blaze instead of crossing the eyes.
frames_by_style = {}
for style, materials in (
    ("Shades • aviators", [gold, lens, glint]),
    ("Shutter shades • party", [mat("Shutter • lime", (.18, .85, .2)), mat("Shutter • black", (.02,) * 3)]),
    ("Pixel shades • deal with it", [mat("Pixel • black", (.01,) * 3), mat("Pixel • white", (.9,) * 3)]),
):
    glasses = Builder()
    pixel = style.startswith("Pixel")
    shutter = style.startswith("Shutter")
    for side in (-1, 1):
        normal = Vector((-.40, side, -.12)).normalized()
        u = Vector((-1, -.40 * side, 0)).normalized()
        v = normal.cross(u) * side
        centre = Vector((-1.203, .187 * side, 1.993))

        def point(x, y, depth=0):
            return centre + u * x + v * y + normal * depth

        def plate(coords, colour, depth, thickness):
            glasses.add(slab([point(x, y, depth) for x, y in coords], normal, thickness), colour, normal)

        if pixel:
            # Stair-step silhouette and a pair of diagonal checkerboard reflections.
            plate([(-.11, .065), (.11, .065), (.11, -.021), (.088, -.021),
                   (.088, -.043), (.066, -.043), (.066, -.065), (-.066, -.065),
                   (-.066, -.043), (-.088, -.043), (-.088, -.021), (-.11, -.021)], 0, -.009, .018)
            for col in (-.071, -.022):
                for row in range(3):
                    x, y = col + row * .023, .037 - row * .023
                    plate([(x, y), (x+.022, y), (x+.022, y-.022), (x, y-.022)], 1, .009, .002)
        else:
            rim = [(-.11, .045), (-.078, .071), (.069, .071), (.11, .042),
                   (.10, -.028), (.058, -.077), (-.027, -.083), (-.092, -.044)]
            plate(rim, 0, -.009, .015)
            plate([(.87*x, .83*y) for x, y in rim], 1, .006, .003)
            if shutter:
                for y in (-.036, -.012, .012, .036):
                    width = .088 if y < 0 else .098
                    plate([(-width,y), (width,y), (width,y+.012), (-width,y+.012)], 0, .009, .005)
            else:
                plate([(-.056,.049), (-.022,.049), (.045,-.044), (.011,-.044)], 2, .009, .002)
        bridge = [point(.095, .024), Vector((-1.314, .108 * side, 2.0)),
                  Vector((-1.331, .054 * side, 1.99)), Vector((-1.339, 0, 1.99))]
        glasses.add(tube(bridge, .012 if pixel else .009), 0, Vector((-1, 0, 0)))
        arm = [point(-.096, .029), Vector((-1.064, side*.216, 2.056)),
               Vector((-.999, side*.198, 2.075)), Vector((-.972, side*.19, 2.04))]
        glasses.add(tube(arm, .011), 0, normal)
    obj = glasses.object(style, materials)
    obj["slot"] = "face"
    obj["lets_through"] = "Mane"
    frames_by_style[obj] = glasses.push

# --- Bandana -------------------------------------------------------------
red = mat("Bandana • red", (0.6, 0.035, 0.03), 0.9)
knot_red = mat("Bandana • knot", (0.36, 0.02, 0.025), 0.9)
cloth = Builder()
neck_base, poll = Vector((-0.524, 0, 1.502)), Vector((-0.813, 0, 1.867))
along = (poll - neck_base).normalized()
throat = along.cross(Y).normalized()  # forward and down
band_at = neck_base.lerp(poll, 0.58)
RING, HALF = 20, 0.06


def around(angle):
    return throat * math.cos(angle) + Y * math.sin(angle)


def ring(at, offset):
    points, dirs = [], []
    for k in range(RING):
        angle = 2 * math.pi * k / RING
        # Sit lower on the throat than on the crest, like a loose collar.
        origin = at - along * 0.05 * math.cos(angle)
        points.append(surface(origin, around(angle), offset))
        dirs.append(around(angle))
    return points, dirs


layers = [ring(band_at + along * edge, offset)
          for offset in (0.03, 0.015) for edge in (-HALF, HALF)]
n = RING
faces = []
for k in range(n):
    j = (k + 1) % n
    faces.append([k, j, n + j, n + k])  # outside
    faces.append([3 * n + k, 3 * n + j, 2 * n + j, 2 * n + k])  # inside
    faces.append([n + k, n + j, 3 * n + j, 3 * n + k])  # upper edge
    faces.append([2 * n + k, 2 * n + j, j, k])  # lower edge
cloth.add(([p for pts, _ in layers for p in pts], faces), 0, [d for _, dirs in layers for d in dirs])
# Kerchief flap draped over the throat toward the chest.
rows = [(0.0, 54), (0.035, 36), (0.07, 18), (0.11, 0)]
flap, flap_dirs = [], []
for offset in (0.042, 0.03):
    for depth, spread in rows:
        at = band_at - along * (HALF + 0.02 + depth)
        for angle in np.radians(np.linspace(-spread, spread, 5 if spread else 1)):
            flap.append(surface(at, around(angle), offset))
            flap_dirs.append(around(angle))
faces = []
for r in range(2):
    a, b = 5 * r, 5 * r + 5
    faces += [[a + k, a + k + 1, b + k + 1, b + k] for k in range(4)]
faces += [[10, 11, 15], [11, 12, 15], [12, 13, 15], [13, 14, 15]]
half = len(flap) // 2
flap_faces = [f[::-1] for f in faces] + [[i + half for i in f] for f in faces]
for a, b in [(0, 5), (5, 10), (10, 15), (15, 14), (14, 9), (9, 4), (4, 3), (3, 2), (2, 1), (1, 0)]:
    flap_faces.append([a, b, b + half, a + half])
cloth.add((flap, flap_faces), 0, flap_dirs)
# Knot and two tails on the camera side of the crest.
knot_dir = around(math.radians(-128))
knot = surface(band_at, knot_dir, 0.06)
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=0.05, location=knot)
blob = bpy.context.object
cloth.add(([blob.matrix_world @ v.co for v in blob.data.vertices],
           [list(p.vertices) for p in blob.data.polygons]), 1, knot_dir)
bpy.data.objects.remove(blob)
for spread in (-1, 1):
    root = [knot + along * 0.03 * spread + knot_dir * 0.012,
            knot + Vector((0, 0, -0.035)) + knot_dir * 0.04]
    tip = knot + knot_dir * 0.03 + along * (0.085 * spread) + Vector((0, 0, -0.15))
    cloth.add(slab([root[0], root[1], tip], knot_dir, 0.012), 1, knot_dir)
bandana = cloth.object("Bandana • cowboy", [red, knot_red])

# --- Skinning -------------------------------------------------------------
bones = {b.name for b in rig.data.bones if b.use_deform}
groups = {g.index: g.name for g in body.vertex_groups if g.name in bones}


def skin_to_rig(obj, fixed=None):
    """Give each vertex the skin weights of the body point beneath it."""
    obj.parent = rig
    obj.matrix_parent_inverse = rig.matrix_world.inverted()
    for name in bones:
        obj.vertex_groups.new(name=name)
    for v in obj.data.vertices:
        if fixed:
            obj.vertex_groups[fixed].add([v.index], 1.0, "REPLACE")
            continue
        point, _, face, _ = bvh.find_nearest(to_local @ (obj.matrix_world @ v.co))
        corners = skin.data.polygons[face].vertices
        shares = poly_3d_calc([skin.data.vertices[i].co for i in corners], point)
        weights = {}
        for index, share in zip(corners, shares):
            for g in body.data.vertices[index].groups:
                if g.group in groups:
                    weights[groups[g.group]] = weights.get(groups[g.group], 0) + g.weight * share
        total = sum(weights.values())
        for name, w in weights.items():
            if w / total > 0.01:
                obj.vertex_groups[name].add([v.index], w / total, "REPLACE")
    used = {g.group for v in obj.data.vertices for g in v.groups}
    for g in [g for g in obj.vertex_groups if g.index not in used]:
        obj.vertex_groups.remove(g)
    obj.modifiers.new("Armature", "ARMATURE").object = rig


for shades in frames_by_style:
    skin_to_rig(shades, fixed="Head")
skin_to_rig(bandana)
rig.data.pose_position = "POSE"

# --- Clear the skin on every frame ----------------------------------------
horse = [o for o in rig.children if o.type == "MESH" and o.name not in wardrobe.objects]
against = {obj: [o for o in horse if not o.name.startswith("Mane")] for obj in wardrobe.objects}
strips = rig.animation_data.nla_tracks[0].strips
frames = [f for s in strips for f in range(round(s.frame_start), round(s.frame_end))]


def bvh_of(obj):
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = evaluated.to_mesh()
    tree = BVHTree.FromPolygons([evaluated.matrix_world @ v.co for v in mesh.vertices],
                                [list(p.vertices) for p in mesh.polygons])
    evaluated.to_mesh_clear()
    return tree


def layers_of(obj, push):
    """Vertices on the same outward ray, so cloth keeps its thickness when pushed."""
    co = [v.co.copy() for v in obj.data.vertices]
    linked = []
    for i, p in enumerate(co):
        linked.append([j for j, q in enumerate(co) if (push[j] - push[i]).length < 1e-6
                       and ((q - p) - push[i] * (q - p).dot(push[i])).length < 1e-4])
    return linked


def clear(obj, push, step=0.003, whole=False):
    linked = layers_of(obj, push)
    moved = [0.0] * len(obj.data.vertices)
    worst = {}
    for frame in frames:
        scene.frame_set(frame)
        for _ in range(40):
            parts = [bvh_of(o) for o in against[obj]]
            hits = {i for part in parts for i, _ in bvh_of(obj).overlap(part)}
            if not hits:
                break
            touched = range(len(obj.data.vertices)) if whole else \
                {w for i in hits for v in obj.data.polygons[i].vertices for w in linked[v]}
            for i in touched:
                obj.data.vertices[i].co += push[i] * step
                moved[i] += step
            obj.data.update()
            worst[frame] = worst.get(frame, 0) + 1
        else:
            raise AssertionError(f"{obj.name} still cuts Naqeeb at frame {frame}")
    far = max(range(len(moved)), key=moved.__getitem__)
    print(obj.name, "moved out up to", round(moved[far], 3), "m at vertex", far,
          "busiest frames", sorted(worst.items(), key=lambda kv: -kv[1])[:4])


for shades, directions in frames_by_style.items():
    clear(shades, directions, whole=True)
clear(bandana, cloth.push)
scene.frame_set(1)
for obj in wardrobe.objects:
    print(obj.name, len(obj.data.vertices), "verts",
          sum(len(p.vertices) - 2 for p in obj.data.polygons), "tris",
          sorted(g.name for g in obj.vertex_groups))
out = Path(bpy.data.filepath).parents[1] / "build/horse-styles"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out / "Naqeeb-Styles.blend"), compress=True)
