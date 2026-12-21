"""Import the fitted outfits using the existing Ride Naqeeb skeleton, and the Coat paint.

Coat is a lit material with a Color parameter that the Rebirth Office tints for coats, manes and
markings. It matches Naqeeb's Blender materials: roughness 0.85, specular 0.5.
"""
from pathlib import Path
import unreal as u

source = Path(__file__).resolve().parents[2] / "build/horse-styles"
dest = "/Game/Features/HorseStyles"
skeleton = u.load_asset("/Game/Features/RideNaqeeb/Naqeeb_Skeleton")
files = sorted(source.glob("SK_Style_*.fbx"))
assert skeleton and len(files) == 12
for path in files:
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = dest
    task.destination_name = path.stem
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.factory = u.FbxFactory()
    ui = u.FbxImportUI()
    ui.automated_import_should_detect_type = False
    ui.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
    ui.import_as_skeletal = True
    ui.import_mesh = True
    ui.import_animations = False
    ui.import_materials = True
    ui.import_textures = False
    ui.create_physics_asset = False
    ui.skeleton = skeleton
    ui.skeletal_mesh_import_data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task.options = ui
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = u.load_asset(dest + "/" + path.stem)
    assert task.imported_object_paths and asset and asset.skeleton == skeleton
    for slot in asset.materials:
        mat = slot.material_interface
        assert mat and mat.get_path_name().startswith(dest + "/"), mat
        assert u.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    u.log("STYLE " + asset.get_name())

edit = u.MaterialEditingLibrary
props = u.MaterialProperty
if u.EditorAssetLibrary.does_asset_exist(dest + "/Coat"):
    u.EditorAssetLibrary.delete_asset(dest + "/Coat")
coat = u.AssetToolsHelpers.get_asset_tools().create_asset("Coat", dest, u.Material, u.MaterialFactoryNew())
color = edit.create_material_expression(coat, u.MaterialExpressionVectorParameter, -500, 0)
color.set_editor_property("parameter_name", "Color")
color.set_editor_property("default_value", u.LinearColor(0.47, 0.128, 0.044, 1))
assert edit.connect_material_property(color, "", props.MP_BASE_COLOR)
for value, prop, y in ((0.85, props.MP_ROUGHNESS, 200), (0.5, props.MP_SPECULAR, 300)):
    const = edit.create_material_expression(coat, u.MaterialExpressionConstant, -300, y)
    const.set_editor_property("r", value)
    assert edit.connect_material_property(const, "", prop)
coat.set_editor_property("used_with_skeletal_mesh", True)
edit.recompile_material(coat)
assert u.EditorAssetLibrary.save_loaded_asset(coat, only_if_is_dirty=False)
u.log("STYLE Coat")
