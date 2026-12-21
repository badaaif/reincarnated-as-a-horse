"""Import the rig and five in-place clips with Unreal's FBX factory."""
from pathlib import Path
import unreal as u

src = Path(__file__).resolve().parents[2] / "build/naqeeb"
dest = "/Game/Features/RideNaqeeb"
tools = u.AssetToolsHelpers.get_asset_tools()
for name in ("Naqeeb", "Walk", "Trot", "Canter", "Gallop", "Jump"):
    mesh = name == "Naqeeb"
    task = u.AssetImportTask()
    task.filename = str(src / (name + ".fbx"))
    task.destination_path = dest
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.factory = u.FbxFactory()
    ui = u.FbxImportUI()
    ui.automated_import_should_detect_type = False
    ui.mesh_type_to_import = (u.FBXImportType.FBXIT_SKELETAL_MESH if mesh
                              else u.FBXImportType.FBXIT_ANIMATION)
    ui.import_as_skeletal = True
    ui.import_mesh = mesh
    ui.import_animations = not mesh
    ui.import_materials = mesh
    ui.import_textures = False
    ui.create_physics_asset = False
    if mesh:
        ui.skeletal_mesh_import_data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    else:
        ui.skeleton = u.load_asset(dest + "/Naqeeb_Skeleton")
    task.options = ui
    tools.import_asset_tasks([task])
    u.log("NAQEEB " + str(task.imported_object_paths))
    assert u.load_asset(dest + "/" + name)
    if mesh:
        asset = u.load_asset(dest + "/Naqeeb")
        for obj in [asset.skeleton] + [slot.material_interface for slot in asset.materials]:
            u.log("NAQEEB " + obj.get_path_name())
            assert u.EditorAssetLibrary.save_loaded_asset(obj, only_if_is_dirty=False)
