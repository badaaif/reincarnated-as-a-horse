"""Fit ten downloaded CC0 accessories to Naqeeb and skin them to her rig.

Run after model.py, from the repository root:
    blender -b build/horse-styles/Naqeeb-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/accessories.py \
        [-- [--fast] [--only Crown,Bell]]
Adds the accessories to the "Horse styles • optional" collection and saves the
file again. The sources are in Art/HorseStyles (see CREDITS.md). Each part
moves out along its `push` direction until it clears Naqeeb on every frame of
every gait. --fast skips that pass and --only fits a few styles, by the first
word of their names, for quick placement previews.
"""
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector
from mathutils.bvhtree import BVHTree

ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
FAST = "--fast" in ARGS  # skip clearing the skin, for placement previews
ONLY = ARGS[ARGS.index("--only") + 1].split(",") if "--only" in ARGS else None  # style labels
ROOT = Path(bpy.data.filepath).parents[2]
SOURCES = ROOT / "Art/HorseStyles"
scene = bpy.context.scene
rig = scene.objects["NAQEEB • Pose controls"]
body = scene.objects["Naqeeb • warmblood"]
wardrobe = bpy.data.collections["Horse styles • optional"]
for first, slot in (("Shades • aviators", "face"), ("Bandana • cowboy", "neck")):
    wardrobe.objects[first]["slot"] = slot
rig.data.pose_position = "REST"
scene.frame_set(1)
bpy.context.view_layer.update()


def tree_of(obj, skip=None):
    """World-space BVH of an evaluated mesh, leaving out faces in `skip`."""
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = evaluated.to_mesh()
    polys = [list(p.vertices) for p in mesh.polygons if not skip or p.index not in skip]
    tree = BVHTree.FromPolygons([evaluated.matrix_world @ v.co for v in mesh.vertices], polys)
    evaluated.to_mesh_clear()
    return tree


rest_skin = tree_of(body)


def surface(origin, direction, offset):
    """Point `offset` metres outside the first skin hit from inside."""
    direction = direction.normalized()
    hit, _, _, _ = rest_skin.ray_cast(origin, direction)
    assert hit is not None, (origin, direction)
    return hit + direction * offset


# --- Materials --------------------------------------------------------------
def flat(name, rgb, roughness=0.8, metallic=0.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    if m.node_tree is None:
        m.use_nodes = True
    m.diffuse_color = (*rgb, 1)
    shader = m.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    return m


def base_colour(material):
    nodes = material.node_tree.nodes if material.node_tree else []
    shader = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
    image = next((n.image for n in nodes if n.type == "TEX_IMAGE" and n.image), None)
    rgb = tuple(shader.inputs["Base Color"].default_value[:3]) if shader else tuple(material.diffuse_color[:3])
    return rgb, image


def sample(image, uv):
    w, h = image.size
    x, y = int(uv.x % 1 * (w - 1)), int(uv.y % 1 * (h - 1))
    i = 4 * (y * w + x)
    return tuple(image.pixels[i:i + 3])


def flatten(obj, label, recolour):
    """Replace textures with one flat material per colour, in broad matte areas.

    `recolour` maps a source material name, or "#rrggbb" for a texture colour
    snapped to eighths, to (name, rgb, roughness, metallic). Unlisted colours
    keep their value.
    """
    mesh = obj.data
    uv = mesh.uv_layers.active
    slots, chosen = {}, []
    for poly in mesh.polygons:
        source = mesh.materials[poly.material_index]
        rgb, image = base_colour(source)
        if image:
            centre = sum((uv.data[i].uv for i in poly.loop_indices), Vector((0, 0))) / poly.loop_total
            rgb = sample(image, centre)
            key = "#" + "".join(f"{min(round(c * 8) * 32, 255):02x}" for c in rgb)
        else:
            key = source.name.split(".")[0]
        name, colour, rough, metal = recolour.get(key, (key.strip("#"), rgb, 0.8, 0.0))
        slots.setdefault(f"{label} • {name}", (colour, rough, metal))
        chosen.append(f"{label} • {name}")
    names = list(slots)
    mesh.materials.clear()
    for name in names:
        mesh.materials.append(flat(name, *slots[name]))
    for poly, name in zip(mesh.polygons, chosen):
        poly.material_index = names.index(name)
        poly.use_smooth = False


# --- Sources ----------------------------------------------------------------
def load(stem):
    """Import a glTF, apply its transforms and return one mesh object."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(SOURCES / f"{stem}.glb"))
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == "MESH"]
    for o in meshes:
        o.data = o.data.copy()
        o.data.transform(o.matrix_world)
        o.parent = None
        o.matrix_world = Matrix.Identity(4)
    keep = meshes[0]
    if len(meshes) > 1:
        with bpy.context.temp_override(active_object=keep, selected_editable_objects=meshes):
            bpy.ops.object.join()
    for o in new:
        if o.name in bpy.data.objects and o is not keep:
            bpy.data.objects.remove(o)
    for c in list(keep.users_collection):
        c.objects.unlink(keep)
    scene.collection.objects.link(keep)
    return keep


def normalise(obj, size, turn, anchor):
    """Turn the source, scale its longest side to `size` and centre `anchor` at the origin."""
    mesh = obj.data
    mesh.transform(Euler([math.radians(a) for a in turn]).to_matrix().to_4x4())
    co = [v.co for v in mesh.vertices]
    lo = Vector([min(p[i] for p in co) for i in range(3)])
    hi = Vector([max(p[i] for p in co) for i in range(3)])
    centre = (lo + hi) / 2
    if anchor == "bottom":
        centre.z = lo.z
    elif anchor == "top":
        centre.z = hi.z
    mesh.transform(Matrix.Scale(size / max(hi - lo), 4) @ Matrix.Translation(-centre))


def simplify(obj, ratio):
    """Collapse edges to keep `ratio` of the faces, within the triangle budget."""
    decimate = obj.modifiers.new("Decimate", "DECIMATE")
    decimate.ratio = ratio
    with bpy.context.temp_override(object=obj, active_object=obj):
        bpy.ops.object.modifier_apply(modifier=decimate.name)


def part(stem, size, at, turn=(0, 0, -90), tilt=(0, 0, 0), anchor="centre", keep=1.0, trim=0.0):
    """A source placed on Naqeeb at rest: `turn` faces it forward (-X), `tilt` poses it.
    `trim` removes faces that reach down into that fraction of the source's
    height from its base, such as strings and tassels hanging under a brim."""
    obj = load(stem)
    if trim:
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        low = min(v.co.z for v in bm.verts)
        cut = low + trim * (max(v.co.z for v in bm.verts) - low)
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if any(v.co.z < cut for v in f.verts)], context="FACES")
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
        bm.to_mesh(obj.data)
        bm.free()
    if keep < 1:
        simplify(obj, keep)
    normalise(obj, size, turn, anchor)
    obj.data.transform(Matrix.Translation(at) @ Euler([math.radians(a) for a in tilt]).to_matrix().to_4x4())
    return obj


def merge(name, parts):
    keep = parts[0]
    if len(parts) > 1:
        with bpy.context.temp_override(active_object=keep, selected_editable_objects=parts):
            bpy.ops.object.join()
    keep.name = keep.data.name = name
    scene.collection.objects.unlink(keep)
    wardrobe.objects.link(keep)
    bm = bmesh.new()
    bm.from_mesh(keep.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bm.to_mesh(keep.data)
    bm.free()
    return keep


def band(points, width, thickness, normals, sideways):
    """A flat strap through `points`, `width` across and `thickness` outward."""
    verts, faces = [], []
    for p, n in zip(points, normals):
        for s, d in ((-1, 0), (1, 0), (1, 1), (-1, 1)):
            verts.append(p + sideways * s * width / 2 + n * d * thickness)
    for i in range(len(points) - 1):
        a, b = 4 * i, 4 * i + 4
        faces += [[a + k, a + (k + 1) % 4, b + (k + 1) % 4, b + k] for k in range(4)]
    faces += [[3, 2, 1, 0], [b, b + 1, b + 2, b + 3]]
    data = bpy.data.meshes.new("strap")  # Four vertices per point, in order.
    data.from_pydata([tuple(v) for v in verts], [], faces)
    bm = bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(data)
    bm.free()
    obj = bpy.data.objects.new("strap", data)
    scene.collection.objects.link(obj)
    return obj, [n for n in normals for _ in range(4)]


def paint(obj, material):
    obj.data.materials.clear()
    obj.data.materials.append(material)
    for poly in obj.data.polygons:
        poly.use_smooth = False


GOLD = ("gold", (0.83, 0.55, 0.12), 0.4, 0.8)
LEATHER = flat("Leather • saddle brown", (0.22, 0.09, 0.035), 0.85)

# Rest-pose landmarks, in metres. Naqeeb faces -X; +Y is her right side.
POLL = Vector((-1.0, 0, 2.12))      # top of the head, behind the ears
BROW = Vector((-1.3, 0, 2.02))      # in front of the eyes
NECK = Vector((-0.524, 0, 1.502)), Vector((-0.813, 0, 1.867))
along = (NECK[1] - NECK[0]).normalized()
throat = along.cross(Vector((0, 1, 0))).normalized()

# Each style: parts as (object, push[, skin]), and what of Naqeeb may pass
# through it. A skin names one rigid bone, a tuple keeps only those bones'
# weights from the body beneath, and None copies the body's weights.
STYLES = []


def style(name, slot, parts, skin="Head", lets_through=(), then=None):
    """`then(objects)` may add parts once the first ones have cleared the skin."""
    if ONLY and name.split(" • ")[0].split()[0] not in ONLY:
        for obj, *_ in parts:
            bpy.data.objects.remove(obj)
        return
    STYLES.append(dict(name=name, slot=slot, parts=parts, skin=skin, lets_through=lets_through, then=then))


# Hats rest on the mane behind the ears. Real horse hats have ear holes, so
# the ears and the moving mane may pass through the brim.
up = Vector((0, 0, 1))
HAIR = Vector((-1.02, 0, 2.21))  # top of the mane at the poll, at rest
style("Crown • royal", "head", [
    (part("Crown", 0.22, HAIR + Vector((-0.02, 0, -0.01)), tilt=(0, -6, 0), anchor="bottom"), up),
], lets_through=("Ear", "Mane"))
style("Sombrero • straw", "head", [
    (part("Sombrero", 0.66, HAIR + Vector((-0.05, 0, 0.0)), tilt=(0, -6, 0), anchor="bottom",
          trim=0.13), up),
], lets_through=("Ear", "Mane"))
style("Bowler • dapper", "head", [
    (part("Bowler", 0.32, HAIR + Vector((-0.04, 0, 0.0)), tilt=(0, -8, 0), anchor="bottom"), up),
], lets_through=("Ear", "Mane"))
# Glasses sit across the blaze below the forelock, temples running back to the
# ears. The forelock may fall over the frame.
ahead = Vector((-1, 0, -0.35)).normalized()
style("Shutter shades • party", "face", [
    (part("PartyGlasses", 0.42, BROW + Vector((0.08, 0, -0.03)), tilt=(0, 22, 0)), ahead),
], lets_through=("Mane",))
style("Pixel shades • deal with it", "face", [
    (part("PixelGlasses", 0.42, BROW + Vector((0.08, 0, -0.03)), tilt=(0, 22, 0)), ahead),
], lets_through=("Mane",))
# The band disappears into the mane; the cups cover the sides of the poll.
style("Headphones • DJ", "head", [
    (part("Headphones", 0.5, POLL + Vector((0.06, 0, -0.14)), turn=(0, 0, 90)), up),
], lets_through=("Ear", "Mane"))

# Flower crown: an arc of daisies across the brow, in front of the ears.
def flower_crown():
    parts = []
    centre = Vector((-1.17, 0, 1.98))
    for k, angle in enumerate(range(-75, 76, 25)):
        direction = Vector((0, math.sin(math.radians(angle)), math.cos(math.radians(angle))))
        at = surface(centre, direction, 0.01)
        flower = part("FlowerA" if k % 2 else "FlowerB", 0.12, at, turn=(0, 0, 0), anchor="bottom")
        # Face each flower outward from the head.
        rot = direction.to_track_quat("Z", "X").to_matrix().to_4x4()
        flower.data.transform(Matrix.Translation(at) @ rot @ Matrix.Translation(-at))
        parts.append((flower, direction))
    return parts


style("Flower crown • daisies", "head", flower_crown(), lets_through=("Ear",))


# Bell collar: a leather strap around the neck with a brass bell at the throat.
def bell_collar():
    at = NECK[0].lerp(NECK[1], 0.22)
    points, normals = [], []
    for k in range(25):
        angle = 2 * math.pi * k / 24
        d = throat * math.cos(angle) + Vector((0, 1, 0)) * math.sin(angle)
        points.append(surface(at - along * 0.04 * math.cos(angle), d, 0.012))
        normals.append(d)
    strap, outward = band(points, 0.05, 0.016, normals, along)
    paint(strap, LEATHER)
    bell = part("Bell", 0.17, surface(at, throat, 0.07) + Vector((0, 0, -0.04)), turn=(0, 0, 0))
    return [(strap, outward), (bell, throat, ("Neck", "Chest"))]  # not swinging with the legs


def bell_drop(objects):
    """A short leather drop from the collar to the bell, wherever the bell settled."""
    strap, bell = objects
    top = max((v.co for v in bell.data.vertices), key=lambda co: co.z)
    anchor = min((v.co for v in strap.data.vertices), key=lambda co: (co - top).length)
    drop, outward = band([anchor.copy(), top + Vector((0, 0, 0.01))], 0.03, 0.01, [throat, throat], Vector((0, 1, 0)))
    paint(drop, LEATHER)
    return [(drop, outward, ("Neck", "Chest"))]


style("Bell collar • village", "neck", bell_collar(), skin=None, lets_through=("Mane",), then=bell_drop)


# Saddlebags: two satchels on the flanks behind the rider, joined over the back.
def saddlebags():
    x = 0.14
    parts = []
    points, normals = [], []
    for k in range(13):
        angle = math.radians(-80 + 160 * k / 12)
        d = Vector((0, math.sin(angle), math.cos(angle)))
        points.append(surface(Vector((x, 0, 1.3)), d, 0.012))
        normals.append(d)
    strap, outward = band(points, 0.08, 0.014, normals, Vector((1, 0, 0)))
    paint(strap, LEATHER)
    parts.append((strap, outward))
    for side in (-1, 1):
        flank = surface(Vector((x, 0, 1.3)), Vector((0, side, 0.3)), 0.1)
        bag = part("Satchel", 0.38, flank, turn=(0, 0, 0 if side < 0 else 180), tilt=(-8 * side, 0, 0),
                   keep=0.55)
        parts.append((bag, Vector((0, side, 0)), ("Spine", "Pelvis", "Chest")))  # not with the legs
    return parts


style("Saddlebags • traveller", "back", saddlebags(), skin=None, lets_through=("Tail",))
style("Bedroll • camper", "back", [
    (part("Bedroll", 0.56, surface(Vector((0.42, 0, 1.4)), up, 0.0), turn=(0, 0, 90), anchor="bottom"), up),
], skin=None, lets_through=("Tail",))

# Broad matte colours; metal only where it should glint.
RECOLOUR = {
    "Crown": {"Gold": GOLD, "Red": ("ruby", (0.62, 0.05, 0.06), 0.35, 0.0)},
    "Sombrero": {"mexican hat": ("straw", (0.86, 0.66, 0.24), 0.9, 0.0)},
    "Bowler": {"hat": ("felt", (0.05, 0.045, 0.05), 0.9, 0.0),
               "Material": ("band", (0.5, 0.05, 0.05), 0.8, 0.0)},
    "Shutter": {"Base": ("lime", (0.18, 0.85, 0.2), 0.5, 0.0),
                "black": ("black", (0.02, 0.02, 0.02), 0.5, 0.0)},
    "Pixel": {"black": ("black", (0.01, 0.01, 0.012), 0.4, 0.0),
              "Material": ("white", (0.9, 0.9, 0.9), 0.4, 0.0)},
    "Bell": {"Bell": ("brass", (0.8, 0.52, 0.14), 0.4, 0.8)},
    "Saddlebags": {"Brown": ("leather", (0.32, 0.15, 0.07), 0.85, 0.0),
                   "DarkBrown": ("strap", (0.2, 0.08, 0.035), 0.85, 0.0),
                   "Gold": ("buckle", (0.83, 0.6, 0.2), 0.4, 0.8)},
    "Bedroll": {"foliage": ("wool", (0.2, 0.45, 0.32), 0.95, 0.0),
                "wood": ("ties", (0.55, 0.22, 0.08), 0.85, 0.0),
                "_defaultMat": ("ends", (0.85, 0.8, 0.68), 0.95, 0.0)},
    "Flower": {"#80c0e0": ("pink petals", (0.95, 0.42, 0.6), 0.9, 0.0),
               "#e0e0e0": ("white petals", (0.95, 0.94, 0.88), 0.9, 0.0),
               "#ffc040": ("centre", (1.0, 0.68, 0.12), 0.8, 0.0)},
    "Headphones": {"#c06040": ("cushions", (0.85, 0.42, 0.2), 0.8, 0.0),
                   "#202020": ("band", (0.06, 0.06, 0.07), 0.6, 0.0)},
}

# --- Skinning -----------------------------------------------------------------
bones = {b.name for b in rig.data.bones if b.use_deform}
groups = {g.index: g.name for g in body.vertex_groups if g.name in bones}
rest_mesh = body.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
rest_world = [body.matrix_world @ v.co for v in rest_mesh.vertices]
rest_faces = [list(p.vertices) for p in rest_mesh.polygons]


def skin_to_rig(obj, fixed=None):
    """Rigidly follow one bone (a name), take the weights of the nearest skin
    (None), or take only its weights for a few bones (a tuple of names)."""
    only = fixed if isinstance(fixed, tuple) else None
    fixed = None if only else fixed
    from mathutils.interpolate import poly_3d_calc
    obj.parent = rig
    obj.matrix_parent_inverse = rig.matrix_world.inverted()
    for name in bones:
        obj.vertex_groups.new(name=name)
    for v in obj.data.vertices:
        if fixed:
            obj.vertex_groups[fixed].add([v.index], 1.0, "REPLACE")
            continue
        point, _, face, _ = rest_skin.find_nearest(obj.matrix_world @ v.co)
        corners = rest_faces[face]
        shares = poly_3d_calc([rest_world[i] for i in corners], point)
        weights = {}
        for index, share in zip(corners, shares):
            for g in body.data.vertices[index].groups:
                if g.group in groups and (not only or groups[g.group] in only):
                    weights[groups[g.group]] = weights.get(groups[g.group], 0) + g.weight * share
        if not weights:
            weights = {only[0]: 1.0}
        total = sum(weights.values())
        for name, w in weights.items():
            if w / total > 0.01:
                obj.vertex_groups[name].add([v.index], w / total, "REPLACE")
    used = {g.group for v in obj.data.vertices for g in v.groups}
    for g in [g for g in obj.vertex_groups if g.index not in used]:
        obj.vertex_groups.remove(g)
    obj.modifiers.new("Armature", "ARMATURE").object = rig


# --- Clear the skin on every frame --------------------------------------------
horse = [o for o in rig.children if o.type == "MESH" and o.name not in wardrobe.objects]
ears = {groups_index for groups_index, name in groups.items() if name.startswith("Ear")}
ear_faces = {p.index for p in body.data.polygons
             if any(g.group in ears and g.weight > 0.2 for i in p.vertices for g in body.data.vertices[i].groups)}
strips = rig.animation_data.nla_tracks[0].strips
frames = [f for s in strips for f in range(round(s.frame_start), round(s.frame_end))]


def obstacles(lets_through):
    """Naqeeb's meshes a style must clear; ears, mane or tail may pass through."""
    out = []
    for o in horse:
        if any(o.name.startswith(k) for k in lets_through):
            continue
        out.append((o, ear_faces if o is body and "Ear" in lets_through else None))
    return out


def buried(obj, skin):
    """Indices of the vertices of `obj` that lie under Naqeeb's skin."""
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = evaluated.to_mesh()
    points = [evaluated.matrix_world @ v.co for v in mesh.vertices]
    evaluated.to_mesh_clear()
    return {i for i, p in enumerate(points) if under(skin, p)}


def crossings(skin, point, direction):
    count, origin = 0, point
    while True:
        hit, _, _, _ = skin.ray_cast(origin, direction)
        if hit is None:
            return count
        count += 1
        origin = hit + direction * 1e-4


def under(skin, point):
    """True if `point` lies beneath Naqeeb's skin: the nearest face points away
    from it and rays both up and sideways cross the skin an odd number of times."""
    near, normal, _, _ = skin.find_nearest(point)
    if near is None or (point - near).dot(normal) > -1e-4:
        return False
    return all(crossings(skin, point, d) % 2 for d in (Vector((0, 0, 1)), Vector((0.3, 1, 0.2)).normalized()))


def settle(obj, push, against, step=0.004):
    """Move the part out until it clears Naqeeb on every frame.

    A rigid part moves whole along one `push` direction. A strap has one
    direction per vertex: only its cross-sections that touch Naqeeb move, so it
    loosens just where it has to.
    """
    strap = isinstance(push, list)
    count = len(obj.data.vertices)
    moved = [0.0] * count
    blame = {}
    for frame in frames:
        scene.frame_set(frame)
        parts = [tree_of(o, skip) for o, skip in against]
        skin = tree_of(body)
        for _ in range(100):
            mine = tree_of(obj)
            hits = {i for p in parts for i, _ in mine.overlap(p)}
            under_skin = buried(obj, skin)
            if not hits and not under_skin:
                break
            blame[frame] = blame.get(frame, set()) | {against[k][0].name for k, p in enumerate(parts)
                                                      if mine.overlap(p)} | ({"inside skin"} if under_skin else set())
            if strap:
                touched = {v for f in hits for v in obj.data.polygons[f].vertices} | under_skin
                sections = {v // 4 for v in touched}
                move = [i for i in range(count) if i // 4 in sections]
            else:
                move = range(count)
            for i in move:
                obj.data.vertices[i].co += (push[i] if strap else push).normalized() * step
                moved[i] += step
            obj.data.update()
        else:
            raise AssertionError(f"{obj.name} still cuts Naqeeb at frame {frame}")
    if blame:
        print("  ", obj.name, "pushed out at", sorted(blame)[:3], "...", sorted(blame)[-3:],
              "by", sorted(set().union(*blame.values())))
    return max(moved)


rig.data.pose_position = "POSE"
for spec in STYLES:
    label = spec["name"].split(" • ")[0].split()[0]
    against = obstacles(spec["lets_through"])

    def fit(parts):
        """Flatten, skin and clear each part, in that order."""
        fitted = []
        for obj, push, *bone in parts:
            scene.frame_set(1)  # Naqeeb stands at the origin; parent and skin from here.
            if not obj.name.startswith("strap"):
                flatten(obj, label, RECOLOUR.get(label, {}))
            rig.data.pose_position = "REST"
            bpy.context.view_layer.update()
            skin_to_rig(obj, bone[0] if bone else spec["skin"])
            rig.data.pose_position = "POSE"
            if not FAST:
                print(spec["name"], "part moved out", round(settle(obj, push, against), 3), "m")
            fitted.append((obj, push))
        return fitted

    pieces = fit(spec["parts"])
    if spec["then"]:
        pieces += fit(spec["then"]([o for o, _ in pieces]))
    scene.frame_set(1)
    styled = merge(spec["name"], [o for o, _ in pieces])
    styled.parent = rig
    styled.matrix_parent_inverse = rig.matrix_world.inverted()
    for extra in styled.modifiers[1:]:
        styled.modifiers.remove(extra)
    styled["slot"] = spec["slot"]
    styled["lets_through"] = ",".join(spec["lets_through"])
    print(spec["name"], len(styled.data.vertices), "verts",
          sum(len(p.vertices) - 2 for p in styled.data.polygons), "tris",
          sorted(g.name for g in styled.vertex_groups))
for orphan in [o for o in bpy.data.objects if o.users == 0]:
    bpy.data.objects.remove(orphan)
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=bpy.data.filepath, compress=True)
