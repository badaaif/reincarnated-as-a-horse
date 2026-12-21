"""Bake the diorama rig without the forward travel carrier."""
from pathlib import Path
import bpy
from mathutils import Matrix

scene = bpy.context.scene
rig = next(o for o in scene.objects if o.type == "ARMATURE")
rig.parent = None
rig.name = "Armature"
rig.animation_data_clear()
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
bpy.context.view_layer.update()
bpy.ops.object.select_all(action="DESELECT")
body = scene.objects["Naqeeb • warmblood"]
for obj in rig.children:
    if obj.type != "MESH":
        continue
    # Pack the authored muzzle weight for Unreal. Keep the source alpha opaque
    # for glTF viewers. The nose straddles both the copper and velvet slots.
    mesh = obj.data
    pigment = mesh.color_attributes.get("Pigment")
    mask = mesh.attributes.get("MuzzleWeight")
    if pigment:
        for face in mesh.polygons:
            velvet = mesh.materials[face.material_index].name == "Velvet"
            for i in face.loop_indices:
                weight = mask.data[mesh.loops[i].vertex_index].value if mask else float(velvet)
                pigment.data[i].color[3] = weight
    obj.hide_select = False
    obj.hide_set(False)
    obj.select_set(True)
    if obj.parent_type == "BONE":
        matrix = obj.matrix_world.copy()
        group = obj.vertex_groups.new(name=obj.parent_bone)
        group.add(range(len(obj.data.vertices)), 1, "REPLACE")
        obj.parent_type = "OBJECT"
        obj.matrix_world = matrix
bpy.context.view_layer.objects.active = body
bpy.ops.object.join()
body.name = "Naqeeb"
rig.select_set(True)

# Bake centimetres into both bind and animated transforms. An FBX armature
# object scaled by 100 loses that scale when Unreal removes the extra root.
scene.unit_settings.scale_length = 0.01
for obj in (body, rig):
    obj.data.transform(Matrix.Scale(100, 4))
out = Path(__file__).resolve().parents[2] / "build/naqeeb"
out.mkdir(parents=True, exist_ok=True)


def export(name, animated):
    bpy.ops.export_scene.fbx(
        filepath=str(out / (name + ".fbx")), use_selection=True,
        add_leaf_bones=False, bake_anim=animated, bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False, bake_anim_simplify_factor=0,
        # Unreal copies FBX colour components straight into the vertex buffer.
        mesh_smooth_type="FACE", colors_type="LINEAR", axis_forward="-Y", axis_up="Z",
    )


export("Naqeeb", False)
body.select_set(False)
for name in ("Walk", "Trot", "Canter", "Gallop", "Jump"):
    action = bpy.data.actions["Naqeeb | " + name]
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    if curve.data_path.endswith(".location"):
                        for key in curve.keyframe_points:
                            key.co.y *= 100
                        curve.update()
    rig.animation_data_create().action = action
    rig.animation_data.action_slot = action.slots[0]
    scene.frame_end = int(action.frame_range[1])
    scene.frame_set(1)
    export(name, True)
