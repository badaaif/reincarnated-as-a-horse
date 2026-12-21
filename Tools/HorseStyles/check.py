"""Fail if a style cuts into Naqeeb on any frame of walk, trot, canter, gallop or jump.

    blender -b build/horse-styles/Naqeeb-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/check.py
Each style may let some of Naqeeb pass through it, named in its `lets_through`
property: "Mane" (the mane falls over it), "Ear" (ears poke through a brim) or
"Tail" (the tail swings over it).
"""
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

scene = bpy.context.scene
rig = scene.objects["NAQEEB • Pose controls"]
body = scene.objects["Naqeeb • warmblood"]
wardrobe = bpy.data.collections["Horse styles • optional"]
styles = list(wardrobe.objects)
horse = [o for o in rig.children if o.type == "MESH" and o not in styles]
# The first two styles predate the property.
DEFAULTS = {"Shades • aviators": "", "Bandana • cowboy": "Mane"}
ears = {g.index for g in body.vertex_groups if g.name.startswith("Ear")}
ear_faces = {p.index for p in body.data.polygons
             if any(g.group in ears and g.weight > 0.2 for i in p.vertices for g in body.data.vertices[i].groups)}
budget = 1500
failures = []


def tree(obj, depsgraph, skip=None):
    evaluated = obj.evaluated_get(depsgraph)
    mesh = evaluated.to_mesh()
    verts = [evaluated.matrix_world @ v.co for v in mesh.vertices]
    polys = [list(p.vertices) for p in mesh.polygons if not skip or p.index not in skip]
    evaluated.to_mesh_clear()
    return BVHTree.FromPolygons(verts, polys)


def vertices(obj, depsgraph):
    evaluated = obj.evaluated_get(depsgraph)
    mesh = evaluated.to_mesh()
    points = [evaluated.matrix_world @ v.co for v in mesh.vertices]
    evaluated.to_mesh_clear()
    return points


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


against = {}
for style in styles:
    through = style.get("lets_through", DEFAULTS.get(style.name, "")).split(",")
    against[style.name] = [o for o in horse if not any(k and o.name.startswith(k) for k in through)]
    against[style.name + " ears"] = "Ear" in through
    tris = sum(len(p.vertices) - 2 for p in style.data.polygons)
    print(style.name, tris, "triangles, passes through:", ",".join(k for k in through if k) or "nothing")
    if tris > budget:
        failures.append(f"{style.name} has {tris} triangles, budget {budget}")
for strip in rig.animation_data.nla_tracks[0].strips:
    worst = {}
    for frame in range(round(strip.frame_start), round(strip.frame_end)):
        scene.frame_set(frame)
        depsgraph = bpy.context.evaluated_depsgraph_get()
        parts = {o.name: tree(o, depsgraph) for o in horse}
        skull = tree(body, depsgraph, ear_faces)
        whole = tree(body, depsgraph)
        for style in styles:
            mine = tree(style, depsgraph)
            buried = sum(1 for p in vertices(style, depsgraph) if under(whole, p))
            if buried:
                key = (style.name, "inside " + body.name)
                worst[key] = max(worst.get(key, (0, 0)), (buried, frame))
            for part in against[style.name]:
                other = skull if part is body and against[style.name + " ears"] else parts[part.name]
                hits = len(mine.overlap(other))
                if hits:
                    key = (style.name, part.name)
                    worst[key] = max(worst.get(key, (0, 0)), (hits, frame))
    print(strip.action.name, "clear" if not worst else worst)
    failures += [f"{strip.action.name}: {s} cuts {p} ({h} pairs, frame {f})"
                 for (s, p), (h, f) in worst.items()]
assert not failures, "\n".join(failures)
print(f"All {len(styles)} styles clear of Naqeeb in every gait")
