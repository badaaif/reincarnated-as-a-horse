"""Import the fitted outfits using the existing Ride Naqeeb skeleton."""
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
