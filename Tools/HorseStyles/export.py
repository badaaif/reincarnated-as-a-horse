"""Export each style as a skeletal mesh on Naqeeb's skeleton, in centimetres.

    blender -b build/horse-styles/Naqeeb-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/export.py
Writes build/horse-styles/SK_Style_<Name>.fbx for every style in the
"Horse styles • optional" collection, named from the words before " • ", such
as SK_Style_BellCollar.fbx. Same axes, scale and skeleton as
Tools/RideNaqeeb/export.py, so Unreal can import them onto Naqeeb_Skeleton.
"""
from pathlib import Path

import bpy
from mathutils import Matrix

scene = bpy.context.scene
styles = list(bpy.data.collections["Horse styles • optional"].objects)
rig = next(o for o in scene.objects if o.type == "ARMATURE")
rig.parent = None
rig.name = "Armature"
rig.animation_data_clear()
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
scene.unit_settings.scale_length = 0.01
rig.data.transform(Matrix.Scale(100, 4))
out = Path(bpy.data.filepath).parent
for style in styles:
    short = "".join(word.capitalize() for word in style.name.split(" • ")[0].split())
    style.data.transform(Matrix.Scale(100, 4))
    bpy.ops.object.select_all(action="DESELECT")
    style.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = style
    bpy.ops.export_scene.fbx(
        filepath=str(out / f"SK_Style_{short}.fbx"), use_selection=True,
        add_leaf_bones=False, bake_anim=False, mesh_smooth_type="FACE",
        axis_forward="-Y", axis_up="Z",
    )
    print("Exported", short, "from", style.name)
