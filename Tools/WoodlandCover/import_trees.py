# Imports the woodland meshes exported by trees.py into /Game/Features/WoodlandCover. Slot 0 (wood)
# gets Pine Valley's Paint material and slot 1 (foliage) its Breeze material, which sways with the
# shared Weather wind. Run with the editor closed, after
# `blender -b --python-exit-code 1 -P Tools/WoodlandCover/trees.py`:
#   "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript \
#     -script="$PWD/Tools/WoodlandCover/import_trees.py" -nullrhi -unattended -nosound \
#     -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
from pathlib import Path
import unreal as u

root = "/Game/Features/WoodlandCover"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
paint = assets.load_asset("/Game/Features/PineValley/Paint")
breeze = assets.load_asset("/Game/Features/PineValley/Breeze")
assert paint and breeze, "Pine Valley's Paint and Breeze materials are missing; rebuild Pine Valley art first"
folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "build" / "WoodlandCover"
names = sorted(p.stem for p in folder.glob("SM_Woods_*.fbx"))
assert len(names) == 30, "expected 30 meshes in %s, found %d" % (folder, len(names))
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
    # Collision comes from woods::Footprint on every peer, never from the mesh.
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE)
    data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task.options = ui
    tools.import_asset_tasks([task])
    mesh = task.get_objects()[0]
    mesh.set_material(0, paint)
    if mesh.get_num_sections(0) > 1:
        mesh.set_material(1, breeze)
    assets.save_loaded_asset(mesh)
    print("imported", name)
