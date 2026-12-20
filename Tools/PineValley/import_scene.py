from pathlib import Path
import unreal as u

root = "/Game/Features/PineValley"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)


def spawn(cls, pos=(0, 0, 0), rot=(0, 0, 0)):
    return actors.spawn_actor_from_class(cls, u.Vector(*pos), u.Rotator(*rot))


assert level.new_level(root + "/PineTrail")
mat = tools.create_asset("Paint", root, u.Material, u.MaterialFactoryNew())
edit = u.MaterialEditingLibrary
color = edit.create_material_expression(mat, u.MaterialExpressionVertexColor, -420, 0)
edit.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
mult = edit.create_material_expression(mat, u.MaterialExpressionMultiply, -220, 150)
mult.set_editor_property("const_b", 0.18)
edit.connect_material_expressions(color, "", mult, "A")
# Use the painted alpha mask for warm glass without adding per-lamp lights.
gain = edit.create_material_expression(mat, u.MaterialExpressionMultiply, -420, 360)
gain.set_editor_property("const_b", 5.0)
edit.connect_material_expressions(color, "A", gain, "A")
glass = edit.create_material_expression(mat, u.MaterialExpressionMultiply, -220, 360)
edit.connect_material_expressions(color, "", glass, "A")
edit.connect_material_expressions(gain, "", glass, "B")
glow = edit.create_material_expression(mat, u.MaterialExpressionAdd, -40, 220)
edit.connect_material_expressions(mult, "", glow, "A")
edit.connect_material_expressions(glass, "", glow, "B")
edit.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
assets.save_loaded_asset(mat)
for name in ["Valley", "Grove"]:
    task = u.AssetImportTask()
    task.filename = str(
        Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
        / "build"
        / (name + ".fbx")
    )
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
    data.set_editor_property(
        "vertex_color_import_option", u.VertexColorImportOption.REPLACE
    )
    data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task.options = ui
    tools.import_asset_tasks([task])
    mesh = task.get_objects()[0]
    mesh.set_material(0, mat)
    if name == "Valley":
        mesh.get_editor_property("body_setup").set_editor_property(
            "collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
        )
    assets.save_loaded_asset(mesh, False)
    actor = spawn(u.StaticMeshActor)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    if name == "Grove":
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    u.log("EXTENTS " + str(actor.get_actor_bounds(False)))
for y in (-105, 105):
    spawn(u.PlayerStart, (-1800, y, 110))
sun = spawn(u.DirectionalLight, (0, 0, 900), (0, -24, 142))
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_intensity(9)
sun.light_component.set_light_color(u.LinearColor(1, 0.74, 0.46, 1))
sun.light_component.set_editor_property("light_source_angle", 3.0)
sun.light_component.set_editor_property("atmosphere_sun_light", True)
spawn(u.SkyAtmosphere)
sky = spawn(u.SkyLight, (0, 0, 800))
sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
fog = spawn(u.ExponentialHeightFog, (0, 0, 150)).component
fog.set_fog_density(0.062)
fog.set_start_distance(650)
fog.set_fog_height_falloff(0.16)
fog.set_fog_inscattering_color(u.LinearColor(0.22, 0.36, 0.55, 1))
assert level.save_current_level()
