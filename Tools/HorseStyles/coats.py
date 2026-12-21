"""Render the Rebirth Office palette on Naqeeb from the in-game catalog.

    blender -b build/horse-styles/Naqeeb-Styles.blend --python-exit-code 1 -P Tools/HorseStyles/coats.py
Reads the coat, mane and marking rows from
Source/HorseGame/Features/HorseStyles/HorseLook.cpp, so the renders show the
colours the game uses. Writes build/horse-styles/coat-<n>.png for every coat
with its usual mane and white socks, and look-<n>.png for a few complete
looks with something to wear. Join them with montage for a contact sheet.
"""
import re
from pathlib import Path

import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[2]
source = (root / "Source/HorseGame/Features/HorseStyles/HorseLook.cpp").read_text()


def block(name):
    return source[source.index(f"{name}[] = {{"):].split("};", 1)[0]


NUM = r"\{([-\d.f, ]*)\}"
coats = [
    (m[0], m[1], m[2], int(m[3]))
    for m in re.findall(rf'\{{TEXT\("([^"]+)"\), {NUM}, {NUM}, (\d+),', block("GCoats"))
]
manes = [(m[0], m[1]) for m in re.findall(rf'\{{TEXT\("([^"]+)"\), {NUM}, TEXT', block("GManes"))]
assert len(coats) >= 8 and len(manes) >= 6, (len(coats), len(manes))


def rgb(text):
    values = [float(v.strip().rstrip("f")) for v in text.split(",")]
    return (*values, 1.0)


scene = bpy.context.scene
paints = {key: bpy.data.materials[key].node_tree.nodes["Principled BSDF"].inputs["Base Color"]
          for key in ("Copper bay", "Espresso", "Ivory", "Velvet")}
IVORY = tuple(paints["Ivory"].default_value)
styles = list(bpy.data.collections["Horse styles • optional"].objects)


def short(obj):
    return "".join(word.capitalize() for word in obj.name.split(" • ")[0].split())


def dress(coat, mane, socks=None, wear=()):
    _, body, muzzle, _ = coats[coat]
    paints["Copper bay"].default_value = rgb(body)
    paints["Velvet"].default_value = rgb(muzzle)
    paints["Espresso"].default_value = rgb(manes[mane][1])
    paints["Ivory"].default_value = socks or IVORY
    for obj in styles:
        obj.hide_render = short(obj) not in wear


scene.frame_set(1)
offset = scene.objects["Forward travel • metres"].matrix_world.translation.copy()
cam = bpy.data.objects.new("Office camera", bpy.data.cameras.new("Office camera"))
scene.collection.objects.link(cam)
scene.camera = cam
# Front-left three-quarter view from slightly above, as the office camera frames the horse.
cam.location = Vector((-4.6, -4.4, 2.9)) + offset
cam.rotation_euler = (Vector((-0.45, 0, 1.15)) + offset - cam.location).to_track_quat("-Z", "Y").to_euler()
cam.data.lens = 42
scene.render.resolution_x = 640
scene.render.resolution_y = 480
scene.cycles.samples = 24
out = root / "build/horse-styles"

for i, (name, *_rest, usual) in enumerate(coats):
    dress(i, usual)
    scene.render.filepath = str(out / f"coat-{i:02d}.png")
    bpy.ops.render.render(write_still=True)
    print("Coat", i, name)

index = {name: i for i, (name, *_r) in enumerate(coats)}
mane = {name: i for i, (name, _c) in enumerate(manes)}
LOOKS = [
    ("PALOMINO", "FLAXEN", None, ("Crown", "BellCollar")),
    ("TUESDAY PURPLE", "BUBBLEGUM", (1.0, 0.55, 0.08, 1.0), ("Headphones", "ShutterShades")),
    ("MIDNIGHT", "JET", None, ("Sombrero", "Bandana", "Saddlebags", "Bedroll")),
    ("TRAFFIC CONE", "SNOW", None, ("Bowler", "PixelShades")),
]
for i, (coat, hair, socks, wear) in enumerate(LOOKS):
    dress(index[coat], mane[hair], socks, wear)
    scene.render.filepath = str(out / f"look-{i}.png")
    bpy.ops.render.render(write_still=True)
    print("Look", i, coat, wear)
