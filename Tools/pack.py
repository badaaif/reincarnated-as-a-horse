"""Package the animation scene with project-relative texture paths."""
import bpy
from pathlib import Path

out = Path(__file__).resolve().parents[1] / "Art" / "Naqeeb-Gaits.blend"
for image in bpy.data.images:
    if image.name == "coat.png":
        assert image.packed_file
        image.filepath = "//coat.png"
        for item in image.packed_files:
            item.filepath = "//coat.png"
for screen in bpy.data.screens:
    for area in screen.areas:
        for space in area.spaces:
            if space.type == "FILE_BROWSER" and space.params:
                space.params.directory = b"//" + b" " * 64
                space.params.directory = b"//"
bpy.ops.wm.save_as_mainfile(filepath=str(out),relative_remap=False,compress=True)
