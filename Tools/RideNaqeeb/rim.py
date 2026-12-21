"""Create Naqeeb's rim light: an additive Fresnel overlay, brightest on the sunlit edge."""
import unreal as u

root = "/Game/Features/RideNaqeeb"
edit = u.MaterialEditingLibrary
if u.EditorAssetLibrary.does_asset_exist(root + "/Rim"):
    u.EditorAssetLibrary.delete_asset(root + "/Rim")
mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
    "Rim", root, u.Material, u.MaterialFactoryNew()
)
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("used_with_skeletal_mesh", True)
code = edit.create_material_expression(mat, u.MaterialExpressionCustom, -350, 0)
pins = {
    "N": edit.create_material_expression(mat, u.MaterialExpressionVertexNormalWS, -700, -100),
    "V": edit.create_material_expression(mat, u.MaterialExpressionCameraVectorWS, -700, 0),
    "L": edit.create_material_expression(
        mat, u.MaterialExpressionSkyAtmosphereLightDirection, -700, 100
    ),
}
inputs = []
for key in pins:
    pin = u.CustomInput()
    pin.set_editor_property("input_name", key)
    inputs.append(pin)
code.set_editor_property("inputs", inputs)
code.set_editor_property(
    "code",
    """
float edge = pow(1 - saturate(dot(N, V)), 5.0);
float sun = saturate(dot(N, L) * 0.6 + 0.4) + pow(saturate(dot(-V, L)), 3) * 0.6;
return float3(1.0, 0.74, 0.46) * edge * sun * 0.3;
""",
)
for key, src in pins.items():
    assert edit.connect_material_expressions(src, "", code, key)
assert edit.connect_material_property(code, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
