# Imports the meadow clumps exported by clumps.py into /Game/Features/MeadowCover and gives them
# Pine Valley's Breeze material, which bends foliage with the shared Weather wind and hooves.
# Run with the editor closed, after `blender -b --python-exit-code 1 -P Tools/MeadowCover/clumps.py`:
#   "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript \
#     -script="$PWD/Tools/MeadowCover/import_clumps.py" -nullrhi -unattended -nosound \
#     -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
from pathlib import Path
import unreal as u

root = "/Game/Features/MeadowCover"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
breeze = assets.load_asset("/Game/Features/PineValley/Breeze")
assert breeze, "Pine Valley's Breeze material is missing; rebuild Pine Valley art first"
folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "build" / "MeadowCover"
names = sorted(p.stem for p in folder.glob("SM_Meadow_*.fbx"))
assert len(names) == 10, "expected ten clumps in %s, found %d" % (folder, len(names))
for name in names:
    task = u.AssetImportTask()
    task.filename = str(folder / (name + ".fbx"))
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
    mesh.set_material(0, breeze)
    body = mesh.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    assets.save_loaded_asset(mesh)
    print("imported", name)
