"""Render close-ups of Aster wearing her styles.

    blender -b build/horse-styles/Aster-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/preview.py [-- FRAME]
Writes build/horse-styles/preview-*.png.
"""
import sys
from pathlib import Path

import bpy
from mathutils import Vector

scene = bpy.context.scene
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
scene.frame_set(int(args[0]) if args else 1)
carrier = scene.objects["Forward travel • metres"]
offset = carrier.matrix_world.translation.copy()
cam = bpy.data.objects.new("Style camera", bpy.data.cameras.new("Style camera"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.data.lens = 50
scene.render.resolution_x = 960
scene.render.resolution_y = 720
scene.cycles.samples = 16
out = Path(bpy.data.filepath).parent
views = {
    "face": ((-3.1, -1.6, 2.6), (-1.15, 0, 1.85)),
    "side": ((-0.9, -3.6, 2.2), (-0.95, 0, 1.75)),
    "front": ((-3.4, 0.0, 2.3), (-1.0, 0, 1.75)),
    "chase": ((6.4, -3.2, 3.3), (-0.65, 0, 1.02)),
}
for name, (pos, target) in views.items():
    cam.location = Vector(pos) + offset
    cam.rotation_euler = (Vector(target) + offset - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam.data.lens = 42 if name == "chase" else 50
    scene.render.filepath = str(out / f"preview-{name}.png")
    bpy.ops.render.render(write_still=True)
