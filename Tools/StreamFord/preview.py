# Renders build/stream-ford obj output: the Hill test field with the authored stream, its ford,
# trails and pine-forest solids as stand-in columns. A Blender sketch, not an engine screenshot.
#   build/stream-ford 73 3x2 obj build/stream-ford.obj
#   blender -b --python Tools/StreamFord/preview.py -- build/stream-ford.obj ValidationCaptures/Local/stream-ford.jpg
import bpy, sys, math
obj_path, out = sys.argv[sys.argv.index("--") + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.obj_import(filepath=obj_path, forward_axis='Y', up_axis='Z')
def material(name, alpha=1.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; bsdf = nt.nodes["Principled BSDF"]
    col = nt.nodes.new("ShaderNodeVertexColor")
    nt.links.new(col.outputs[0], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.9 if alpha == 1 else 0.08
    if alpha < 1:
        bsdf.inputs["Alpha"].default_value = alpha
        m.blend_method = 'BLEND' if hasattr(m, "blend_method") else None
    return m, col
for o in bpy.context.scene.objects:
    if o.type != 'MESH':
        continue
    m, col = material(o.name, 0.78 if o.name.startswith("Water") else 1.0)
    if o.data.color_attributes:
        col.layer_name = o.data.color_attributes[0].name
    o.data.materials.clear(); o.data.materials.append(m)
    for p in o.data.polygons: p.use_smooth = False
bpy.ops.mesh.primitive_plane_add(size=120, location=(25, -10, -0.01))
floor = bpy.context.object
fm = bpy.data.materials.new("Floor"); fm.use_nodes = True
fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.33, 0.33, 0.31, 1)
floor.data.materials.append(fm)
# A horse-sized stand-in at the ford's west approach: 2.4 m long, 1.6 m at the withers.
bpy.ops.mesh.primitive_cube_add(size=1, location=(25.0, -7.4, 2.0))
horse = bpy.context.object; horse.scale = (0.6, 2.2, 1.0)
hm = bpy.data.materials.new("Horse"); hm.use_nodes = True
hm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.14, 0.06, 1)
horse.data.materials.append(hm)
sun = bpy.data.lights.new("Sun", 'SUN'); sun.energy = 3.4; sun.angle = math.radians(3)
so = bpy.data.objects.new("Sun", sun); bpy.context.scene.collection.objects.link(so)
so.rotation_euler = (math.radians(48), 0, math.radians(-150))
world = bpy.data.worlds.new("Sky"); bpy.context.scene.world = world; world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.74, 0.88, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 0.8
cam = bpy.data.cameras.new("Cam"); cam.lens = 30
co = bpy.data.objects.new("Cam", cam); bpy.context.scene.collection.objects.link(co)
co.location = (25, -36, 19); co.rotation_euler = (math.radians(58), 0, 0)
bpy.context.scene.camera = co
r = bpy.context.scene.render
r.engine = 'BLENDER_EEVEE_NEXT' if 'BLENDER_EEVEE_NEXT' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE'
r.resolution_x, r.resolution_y = 1280, 720
r.image_settings.file_format = 'JPEG'; r.image_settings.quality = 82
r.filepath = out
bpy.ops.render.render(write_still=True)
