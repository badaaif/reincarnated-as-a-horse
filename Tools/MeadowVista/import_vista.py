# Imports the farm pieces exported by vista.py into /Game/Features/MeadowVista with Pine Valley's
# Paint material. The adapter gives them no collision; solid parts use boxes from Vista.h.
# Run with the editor closed, after `blender -b --python-exit-code 1 -P Tools/MeadowVista/vista.py`:
#   "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript \
#     -script="$PWD/Tools/MeadowVista/import_vista.py" -nullrhi -unattended -nosound \
#     -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
from pathlib import Path
import unreal as u

root = "/Game/Features/MeadowVista"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
paint = assets.load_asset("/Game/Features/PineValley/Paint")
assert paint, "Pine Valley's Paint material is missing; rebuild Pine Valley art first"
folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "build" / "MeadowVista"
names = ["SM_Vista_Stable", "SM_Vista_Fence", "SM_Vista_WindmillTower", "SM_Vista_Fan"]
for name in names:
    source = folder / (name + ".fbx")
    assert source.exists(), "missing %s; run vista.py first" % source
    task = u.AssetImportTask()
    task.filename = str(source)
    task.destination_path = root
    task.automated = True
    task.replace_existing = True
    ui = u.FbxImportUI()
    ui.import_materials = False
    ui.import_textures = False
    data = ui.static_mesh_import_data
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE)
    data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task.options = ui
    tools.import_asset_tasks([task])
    mesh = task.get_objects()[0]
    mesh.set_material(0, paint)
    assets.save_loaded_asset(mesh)
    print("imported", name)
