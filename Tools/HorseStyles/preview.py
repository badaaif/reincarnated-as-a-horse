"""Render close-ups of Naqeeb wearing her styles.

    blender -b build/horse-styles/Naqeeb-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/preview.py [-- FRAME]
Writes build/horse-styles/preview-*.png: the sunglasses and bandana together
from four views, then each accessory alone from a view that suits its slot.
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
scene.render.resolution_x = 960
scene.render.resolution_y = 720
scene.cycles.samples = 16
out = Path(bpy.data.filepath).parent
styles = list(bpy.data.collections["Horse styles • optional"].objects)
FIRST = ("Shades • aviators", "Bandana • cowboy")
views = {
    "face": ((-3.1, -1.6, 2.6), (-1.15, 0, 1.85), 50),
    "side": ((-0.9, -3.6, 2.2), (-0.95, 0, 1.75), 50),
    "front": ((-3.4, 0.0, 2.3), (-1.0, 0, 1.75), 50),
    "chase": ((6.4, -3.2, 3.3), (-0.65, 0, 1.02), 42),
}
by_slot = {
    "head": ((-2.4, -1.6, 2.6), (-1.05, 0, 2.0), 55),
    "face": ((-2.4, -1.6, 2.4), (-1.15, 0, 1.95), 55),
    "neck": ((-1.9, -2.3, 1.6), (-0.75, 0, 1.45), 45),
    "back": ((-1.0, -3.4, 2.9), (0.15, 0, 1.45), 40),
}


def shoot(name, pos, target, lens):
    cam.location = Vector(pos) + offset
    cam.rotation_euler = (Vector(target) + offset - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam.data.lens = lens
    scene.render.filepath = str(out / f"preview-{name}.png")
    bpy.ops.render.render(write_still=True)


for style in styles:
    style.hide_render = style.name not in FIRST
for name, view in views.items():
    shoot(name, *view)
for style in styles:
    if style.name in FIRST:
        continue
    for other in styles:
        other.hide_render = other is not style
    short = "".join(word.capitalize() for word in style.name.split(" • ")[0].split())
    shoot(short, *by_slot[style.get("slot", "head")])
