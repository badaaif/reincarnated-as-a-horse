from pathlib import Path
import unreal as u

root = "/Game/Features/PineValley"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
edit = u.MaterialEditingLibrary
P = u.MaterialProperty


def spawn(cls, pos=(0, 0, 0), rot=(0, 0, 0)):
    return actors.spawn_actor_from_class(cls, u.Vector(*pos), u.Rotator(*rot))


def node(mat, cls, x=-600, y=0, **props):
    expr = edit.create_material_expression(mat, cls, x, y)
    for key, value in props.items():
        expr.set_editor_property(key, value)
    return expr


def const(mat, value, x=-300, y=0):
    return node(mat, u.MaterialExpressionConstant, x, y, r=value)


def custom(mat, code, pins, out=u.CustomMaterialOutputType.CMOT_FLOAT3, x=-350, y=0):
    """HLSL with named inputs. Each pin is an expression or (expression, output name)."""
    expr = node(mat, u.MaterialExpressionCustom, x, y, output_type=out, code=code)
    inputs = []
    for key in pins:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", key)
        inputs.append(pin)
    expr.set_editor_property("inputs", inputs)
    for key, src in pins.items():
        src, output = src if isinstance(src, tuple) else (src, "")
        assert edit.connect_material_expressions(src, output, expr, key), key
    return expr


def wire(mat, expr, prop, output=""):
    assert edit.connect_material_property(expr, output, prop), str(prop)


def material(name, **props):
    mat = tools.create_asset(name, root, u.Material, u.MaterialFactoryNew())
    for key, value in props.items():
        mat.set_editor_property(key, value)
    return mat


# Shared live parameters: wind for everything that sways and up to four nearby hooves.
mpc = tools.create_asset(
    "Weather", root, u.MaterialParameterCollection, u.MaterialParameterCollectionFactoryNew()
)
vectors = []
for key, value in [("Wind", (0.3, 0.95, 1, 0))] + [
    ("Hoof%d" % i, (0, 0, -100000, 0)) for i in range(4)
]:
    param = u.CollectionVectorParameter()
    param.set_editor_property("parameter_name", key)
    param.set_editor_property("default_value", u.LinearColor(*value))
    vectors.append(param)
mpc.set_editor_property("vector_parameters", vectors)
assets.save_loaded_asset(mpc, False)


def collection(mat, key, x=-900, y=0):
    return node(
        mat, u.MaterialExpressionCollectionParameter, x, y, collection=mpc, parameter_name=key
    )


# Matte painted surfaces. The faint cool fill keeps shade blue and lets the warm sun read.
FILL = """
float3 shade = lerp(float3(.030, .046, .085), float3(.055, .060, .070), saturate(N.z * .5 + .5));
return C * shade + C * A * 5.0;
"""


def paint(mat):
    color = node(mat, u.MaterialExpressionVertexColor, -900, 0)
    normal = node(mat, u.MaterialExpressionVertexNormalWS, -900, 200)
    wire(mat, color, P.MP_BASE_COLOR)
    wire(mat, const(mat, 0.92, -300, 100), P.MP_ROUGHNESS)
    wire(mat, const(mat, 0.12, -300, 160), P.MP_SPECULAR)
    return color, normal


assert level.new_level(root + "/PineTrail")
MESHES = ["Valley", "Grove", "Foliage", "Sails", "Clouds", "Current", "Water", "Leaves", "Birds", "Tuft", "Droplet", "Puff", "Ring"]
# Import first. Building meshes while new shaders compile needs an editor window.
imported = {}
for name in MESHES:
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
    imported[name] = task.get_objects()[0]
mat = material("Paint")
color, normal = paint(mat)
wire(mat, custom(mat, FILL, {"C": color, "A": (color, "A"), "N": normal}), P.MP_EMISSIVE_COLOR)
assets.save_loaded_asset(mat)

# Foliage pays for vertex motion. World-space waves keep petals and stems together, hooves part
# the low grass and backlit tips glow when riders look toward the low sun.
wind = material("Breeze", tangent_space_normal=False, used_with_instanced_static_meshes=True)
color, normal = paint(wind)
position = node(wind, u.MaterialExpressionWorldPosition, -1200, -400)
clock = node(wind, u.MaterialExpressionTime, -1200, -250)
view = node(wind, u.MaterialExpressionCameraVectorWS, -1200, 400)
sun = node(wind, u.MaterialExpressionSkyAtmosphereLightDirection, -1200, 520)
pins = {"P": position, "Seconds": clock, "Wind": collection(wind, "Wind", -1200, -100)}
pins.update({"H%d" % i: collection(wind, "Hoof%d" % i, -1200, 50 + 60 * i) for i in range(4)})
bend = custom(
    wind,
    """
float2 dir = normalize(Wind.xy + 1e-4);
float gust = sin(Seconds * 1.65 + dot(P.xy, float2(.004, -.008)));
float rustle = sin(Seconds * 3.1 + dot(P.xy, float2(.019, .012)));
float height = max(P.z, 0.0);
float strength = height < 90 ? 6.0 * saturate(height / 30.0) : 16.0 * saturate(height / 900.0);
float sway = strength * Wind.z * (gust + 0.33 * rustle);
float3 o = float3(dir * sway, -abs(sway) * .08);
float bendable = height < 90 ? saturate(height / 40.0) : 0;
float4 H[4] = {H0, H1, H2, H3};
for (int i = 0; i < 4; i++)
{
    float2 d = P.xy - H[i].xy;
    float dist = length(d);
    float push = H[i].w * saturate(1 - dist / 120.0) * saturate(1 - abs(P.z - H[i].z) / 200.0);
    push = push * push * (3 - 2 * push) * bendable;
    o.xy += d / (dist + 1) * push * 40.0;
    o.z -= push * height * 0.5;
}
return o;
""",
    pins,
    y=-300,
)
wire(wind, bend, P.MP_WORLD_POSITION_OFFSET)
wire(
    wind,
    custom(
        wind,
        """
float low = P.z < 90 ? 0.88 : 0;
return normalize(lerp(N, float3(0, 0, 1), low));
""",
        {"N": normal, "P": position},
        y=150,
    ),
    P.MP_NORMAL,
)
wire(
    wind,
    custom(
        wind,
        FILL.replace("return", "float3 fill =")
        + """
float height = max(P.z, 0.0);
fill += height < 90 ? C * 0.22 : 0;
float tip = height < 90 ? saturate(height / 35.0) : 0.4 * saturate((height - 200) / 700.0);
float back = saturate(dot(-V, L));
float glow = pow(back, 6) * 2.4 + pow(back, 2) * 0.25;
return fill + C * float3(1.25, 1.2, 0.45) * glow * tip;
""",
        {"C": color, "A": (color, "A"), "N": normal, "P": position, "V": view, "L": sun},
        y=350,
    ),
    P.MP_EMISSIVE_COLOR,
)
assets.save_loaded_asset(wind, False)

# Clear shallows over the sandy bed, teal depth, foam on banks and rocks, and sun glints.
water = material(
    "Stream",
    blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
    translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,
    tangent_space_normal=False,
)
depth = node(water, u.MaterialExpressionSubtract, -900, 0)
edit.connect_material_expressions(
    node(water, u.MaterialExpressionSceneDepth, -1200, -60), "", depth, "A"
)
edit.connect_material_expressions(
    node(water, u.MaterialExpressionPixelDepth, -1200, 60), "", depth, "B"
)
position = node(water, u.MaterialExpressionWorldPosition, -1200, 200)
clock = node(water, u.MaterialExpressionTime, -1200, 320)
view = node(water, u.MaterialExpressionCameraVectorWS, -1200, 440)
FOAM = """
float d = max(D, 0);
float n = 0;
float amp = 0.62;
float2 q = P.xy * float2(0.05, 0.022) - float2(0, T * 3.0);
for (int o = 0; o < 2; o++)
{
    float2 i0 = floor(q), f = frac(q);
    f = f * f * (3 - 2 * f);
    float a = frac(sin(dot(i0, float2(127.1, 311.7))) * 43758.5453);
    float b = frac(sin(dot(i0 + float2(1, 0), float2(127.1, 311.7))) * 43758.5453);
    float c = frac(sin(dot(i0 + float2(0, 1), float2(127.1, 311.7))) * 43758.5453);
    float e = frac(sin(dot(i0 + float2(1, 1), float2(127.1, 311.7))) * 43758.5453);
    n += amp * lerp(lerp(a, b, f.x), lerp(c, e, f.x), f.y);
    amp *= 0.5;
    q = q * 2.3 + 17.0;
}
float edge = 1 - saturate(d / 22.0);
float foam = saturate((edge * 1.15 + n * 0.55 - 0.82) * 9.0);
"""
pins = {"D": depth, "P": position, "T": clock, "V": view}
wire(
    water,
    custom(
        water,
        FOAM
        + """
float3 c = lerp(float3(.40, .90, .80), float3(.02, .52, .58), saturate(d / 30.0));
c = lerp(c, float3(.02, .30, .42), saturate((d - 45) / 160.0));
float fresnel = pow(1 - saturate(abs(V.z)), 4);
c = lerp(c, float3(.62, .82, 1.0), fresnel * 0.35);
return lerp(c, float3(1, 1, 1), foam);
""",
        pins,
    ),
    P.MP_BASE_COLOR,
)
wire(
    water,
    custom(
        water,
        FOAM + "return max(lerp(0.32, 0.9, saturate(d / 70.0)), foam);",
        pins,
        u.CustomMaterialOutputType.CMOT_FLOAT1,
        y=150,
    ),
    P.MP_OPACITY,
)
wire(
    water,
    custom(
        water,
        """
float2 g = 0.07 * cos(P.y * 0.05 - T * 3.4 + P.x * 0.012) * float2(0.2, 1)
         + 0.05 * cos(P.x * 0.11 + P.y * 0.03 - T * 2.2) * float2(1, 0.3);
return normalize(float3(-g, 1));
""",
        {"P": position, "T": clock},
        y=300,
    ),
    P.MP_NORMAL,
)
wire(water, const(water, 0.06, -300, 450), P.MP_ROUGHNESS)
wire(water, const(water, 0.9, -300, 510), P.MP_SPECULAR)
wire(water, const(water, 1.03, -300, 570), P.MP_REFRACTION)
assets.save_loaded_asset(water, False)

# Cut-paper clouds: cream where the sun reaches, sky blue underneath, never grey.
cloud = material("Cloud", shading_model=u.MaterialShadingModel.MSM_UNLIT)
normal = node(cloud, u.MaterialExpressionVertexNormalWS, -900, 0)
sun = node(cloud, u.MaterialExpressionSkyAtmosphereLightDirection, -900, 150)
wire(
    cloud,
    custom(
        cloud,
        """
float up = saturate(N.z * .5 + .55);
float lit = saturate(dot(N, L)) * 0.25;
return lerp(float3(.60, .72, .93), float3(1.0, .95, .86), up) * (2.6 + lit * 2.6);
""",
        {"N": normal, "L": sun},
    ),
    P.MP_EMISSIVE_COLOR,
)
assets.save_loaded_asset(cloud, False)

# Leaves fall and wrap through nine metres. Alpha holds each leaf's phase.
DRIFT = """
float phase = A;
float fall = frac(T * 0.045 + phase) * 900.0;
float drift = sin(T * 0.9 + phase * 40.0) * 70.0;
return float3(drift, cos(T * 0.7 + phase * 25.0) * 45.0, -fall);
"""
# Birds flap their wings. Alpha marks how far each wing vertex travels.
FLAP = """
float phase = dot(L.xy, float2(0.0011, 0.0017));
return float3(0, 0, A * 38.0 * sin(T * 8.5 + phase * 6.2831));
"""
for name, code in [("Drift", DRIFT), ("Flock", FLAP)]:
    mover = material(name, two_sided=True)
    color, normal = paint(mover)
    wire(mover, custom(mover, FILL, {"C": color, "A": (color, "A"), "N": normal}), P.MP_EMISSIVE_COLOR)
    pins = {"A": (color, "A"), "T": node(mover, u.MaterialExpressionTime, -900, 300)}
    if name == "Flock":
        pins["L"] = node(mover, u.MaterialExpressionLocalPosition, -900, 400)
    wire(mover, custom(mover, code, pins, y=-300), P.MP_WORLD_POSITION_OFFSET)
    assets.save_loaded_asset(mover, False)

# Dust and splashes catch the light from every side.
spray = material("Spray", used_with_instanced_static_meshes=True)
color, normal = paint(spray)
glow = node(spray, u.MaterialExpressionMultiply, -300, 300, const_b=0.4)
edit.connect_material_expressions(color, "", glow, "A")
wire(spray, glow, P.MP_EMISSIVE_COLOR)
assets.save_loaded_asset(spray, False)

meshes = {
    "Valley": mat,
    "Grove": mat,
    "Foliage": wind,
    "Sails": mat,
    "Clouds": cloud,
    "Current": mat,
    "Water": water,
    "Leaves": assets.load_asset(root + "/Drift"),
    "Birds": assets.load_asset(root + "/Flock"),
    # Instanced or pooled at runtime by ValleyMotion and HoofSpray. Not placed in the level.
    "Tuft": wind,
    "Droplet": spray,
    "Puff": spray,
    "Ring": spray,
}
for name, surface in meshes.items():
    mesh = imported[name]
    mesh.set_material(0, surface)
    if name == "Valley":
        mesh.get_editor_property("body_setup").set_editor_property(
            "collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
        )
    assets.save_loaded_asset(mesh, False)
    if name in ["Tuft", "Droplet", "Puff", "Ring"]:
        continue
    actor = spawn(u.StaticMeshActor)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    if name != "Valley":
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    if name in ["Sails", "Clouds", "Current", "Birds"]:
        comp.set_mobility(u.ComponentMobility.MOVABLE)
        actor.set_editor_property("tags", ["Valley" + name])
    if name in ["Clouds", "Current", "Water", "Leaves", "Birds"]:
        comp.set_cast_shadow(False)
    if name in ["Foliage", "Leaves"]:
        # Distant sway is invisible at play size. Skip it there.
        comp.set_editor_property("world_position_offset_disable_distance", 6000)
    u.log("EXTENTS " + str(actor.get_actor_bounds(False)))
for y in (-105, 105):
    spawn(u.PlayerStart, (-1800, y, 110))
# A low golden sun ahead of the start shines through gaps in the pines toward the rider.
sun = spawn(u.DirectionalLight, (0, 0, 900), (0, -17, 198))
light = sun.light_component
light.set_mobility(u.ComponentMobility.MOVABLE)
light.set_intensity(10)
light.set_light_color(u.LinearColor(1, 0.76, 0.5, 1))
light.set_editor_property("light_source_angle", 3.0)
light.set_editor_property("atmosphere_sun_light", True)
light.set_editor_property("enable_light_shaft_occlusion", True)
light.set_editor_property("occlusion_mask_darkness", 0.55)
light.set_editor_property("enable_light_shaft_bloom", True)
light.set_editor_property("bloom_scale", 0.12)
light.set_editor_property("bloom_threshold", 0.6)
light.set_editor_property("bloom_tint", u.Color(255, 214, 160, 255))
spawn(u.SkyAtmosphere)
sky = spawn(u.SkyLight, (0, 0, 800))
sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property("real_time_capture", True)
sky.light_component.set_light_color(u.LinearColor(0.82, 0.9, 1.15, 1))
fog = spawn(u.ExponentialHeightFog, (0, 0, 150)).component
fog.set_fog_density(0.03)
fog.set_start_distance(1800)
fog.set_fog_height_falloff(0.12)
fog.set_fog_inscattering_color(u.LinearColor(0.36, 0.5, 0.78, 1))
# Grade for a vivid diorama: saturated greens and water, warm highlights and blue shade.
post = spawn(u.PostProcessVolume)
post.set_editor_property("unbound", True)
s = post.settings
for key, value in [
    ("bloom_intensity", 0.55),
    ("bloom_threshold", 1.2),
    ("auto_exposure_bias", 0.15),
    ("color_saturation", u.Vector4(1.12, 1.12, 1.12, 1.12)),
    ("color_contrast", u.Vector4(1.06, 1.06, 1.06, 1.0)),
    ("color_gain_shadows", u.Vector4(0.9, 0.96, 1.12, 1.0)),
    ("color_gain_highlights", u.Vector4(1.05, 1.0, 0.93, 1.0)),
    ("white_temp", 6100.0),
    ("vignette_intensity", 0.35),
    ("film_toe", 0.5),
    ("film_slope", 0.82),
    ("motion_blur_amount", 0.0),
]:
    s.set_editor_property("override_" + key, True)
    s.set_editor_property(key, value)
post.set_editor_property("settings", s)
assert level.save_current_level()
