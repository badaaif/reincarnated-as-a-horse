# Imports the stones exported by rocks.py into /Game/Features/RockCover with Pine Valley's Paint
# material. Meshes carry no collision: solid stones collide through RockCover's footprint shapes,
# which every peer builds from the plan, so a visual change can never move a barrier.
# Run with the editor closed, after `blender -b --python-exit-code 1 -P Tools/RockCover/rocks.py`:
#   "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript \
#     -script="$PWD/Tools/RockCover/import_rocks.py" -nullrhi -unattended -nosound \
#     -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
from pathlib import Path
import unreal as u

root = "/Game/Features/RockCover"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
paint = assets.load_asset("/Game/Features/PineValley/Paint")
assert paint, "Pine Valley's Paint material is missing; rebuild Pine Valley art first"
folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "build" / "RockCover"
names = sorted(p.stem for p in folder.glob("SM_Rock_*.fbx"))
assert len(names) == 48, "expected 48 stones in %s, found %d" % (folder, len(names))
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
    mesh.set_material(0, paint)
    assets.save_loaded_asset(mesh)
    print("imported", name)
