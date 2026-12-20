"""Fail if a style cuts into Aster on any frame of walk, trot, canter, gallop or jump.

    blender -b build/horse-styles/Aster-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/check.py
"""
import bpy
from mathutils.bvhtree import BVHTree

scene = bpy.context.scene
rig = scene.objects["ASTER • Pose controls"]
horse = [o for o in rig.children if o.type == "MESH"
         and not o.name.startswith(("Shades", "Bandana"))]
styles = {
    "Shades • aviators": horse,
    # The mane falls over the band, so only skin and the tail count.
    "Bandana • cowboy": [o for o in horse if not o.name.startswith("Mane")],
}
budget = 1500
failures = []


def tree(obj, depsgraph):
    evaluated = obj.evaluated_get(depsgraph)
    mesh = evaluated.to_mesh()
    verts = [evaluated.matrix_world @ v.co for v in mesh.vertices]
    polys = [list(p.vertices) for p in mesh.polygons]
    evaluated.to_mesh_clear()
    return BVHTree.FromPolygons(verts, polys)


for name in styles:
    tris = sum(len(p.vertices) - 2 for p in scene.objects[name].data.polygons)
    print(name, tris, "triangles")
    if tris > budget:
        failures.append(f"{name} has {tris} triangles, budget {budget}")
for strip in rig.animation_data.nla_tracks[0].strips:
    worst = {}
    for frame in range(round(strip.frame_start), round(strip.frame_end)):
        scene.frame_set(frame)
        depsgraph = bpy.context.evaluated_depsgraph_get()
        parts = {o.name: tree(o, depsgraph) for o in horse}
        for name, against in styles.items():
            style = tree(scene.objects[name], depsgraph)
            for part in against:
                hits = len(style.overlap(parts[part.name]))
                if hits:
                    key = (name, part.name)
                    worst[key] = max(worst.get(key, (0, 0)), (hits, frame))
    print(strip.action.name, "clear" if not worst else worst)
    failures += [f"{strip.action.name}: {s} cuts {p} ({h} pairs, frame {f})"
                 for (s, p), (h, f) in worst.items()]
assert not failures, "\n".join(failures)
print("All styles clear of Aster in every gait")
