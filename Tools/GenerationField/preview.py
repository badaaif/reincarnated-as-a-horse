# Renders build/generation-field obj output from a gameplay-like camera for review. Not an engine screenshot.
#   build/generation-field obj build/field.obj
#   ~/.local/opt/blender-5.2.6-linux-x64/blender -b --python Tools/GenerationField/preview.py -- build/field.obj Tools/GenerationField/field-preview.jpg
import bpy, sys, math
argv = sys.argv[sys.argv.index("--") + 1:]
obj_path, out = argv
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.obj_import(filepath=obj_path, forward_axis='Y', up_axis='Z')
mat = bpy.data.materials.new("Paint")
mat.use_nodes = True
nt = mat.node_tree
bsdf = nt.nodes["Principled BSDF"]
attr = nt.nodes.new("ShaderNodeVertexColor")
# Field.h stores Paint bytes: byte = 255 (srgb/255)^1.42. Undo the curve for a display preview.
gamma = nt.nodes.new("ShaderNodeGamma"); gamma.inputs[1].default_value = 1/1.42
nt.links.new(attr.outputs[0], gamma.inputs[0])
# The importer treats colours as sRGB-encoded floats; preview them as display values.
nt.links.new(gamma.outputs[0], bsdf.inputs["Base Color"])
bsdf.inputs["Roughness"].default_value = 0.92
for o in bpy.context.scene.objects:
    if o.type == 'MESH':
        o.data.materials.clear(); o.data.materials.append(mat)
        if o.data.color_attributes:
            attr.layer_name = o.data.color_attributes[0].name
        for p in o.data.polygons: p.use_smooth = False
# Arena floor around the fixture.
bpy.ops.mesh.primitive_plane_add(size=60, location=(20, -6, 0))
floor = bpy.context.object
fm = bpy.data.materials.new("Floor"); fm.use_nodes = True
fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.35, 0.35, 0.33, 1)
floor.data.materials.append(fm)
# A horse-sized stand-in for scale: 2.4 m long, 1.6 m at the withers.
bpy.ops.mesh.primitive_cube_add(size=1, location=(17.0, -6.6, 0.95))
horse = bpy.context.object; horse.scale = (2.2, 0.6, 1.0)
hm = bpy.data.materials.new("Horse"); hm.use_nodes = True
hm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.14, 0.06, 1)
horse.data.materials.append(hm)
sun = bpy.data.lights.new("Sun", 'SUN'); sun.energy = 3.2; sun.angle = math.radians(3)
so = bpy.data.objects.new("Sun", sun); bpy.context.scene.collection.objects.link(so)
so.rotation_euler = (math.radians(50), 0, math.radians(-145))
world = bpy.data.worlds.new("W"); bpy.context.scene.world = world; world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.68, 0.85, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.9
cam = bpy.data.cameras.new("Cam"); cam.lens = 24
co = bpy.data.objects.new("Cam", cam); bpy.context.scene.collection.objects.link(co)
# Gameplay boom: 6 m behind the horse, pitched 20 degrees down.
co.location = (17.0 - 5.6, -6.6, 0.95 + 2.6)
co.rotation_euler = (math.radians(72), 0, math.radians(-90))
bpy.context.scene.camera = co
sc = bpy.context.scene
sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE_NEXT'
sc.render.resolution_x, sc.render.resolution_y = 1280, 720
sc.view_settings.view_transform = 'Standard'
sc.render.image_settings.file_format = 'JPEG'
sc.render.image_settings.quality = 88
sc.render.filepath = out
bpy.ops.render.render(write_still=True)
