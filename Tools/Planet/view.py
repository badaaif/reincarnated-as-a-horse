"""Compile a checkpoint into a portable, offline interactive globe."""
import argparse
import csv
import json
from pathlib import Path


def read(path):
    with path.open() as stream:
        version, seed, depth, epochs, period, spin, step = stream.readline().split()
        if version != "Planet2":
            raise ValueError("Unsupported checkpoint")
        n = 10 * 4 ** int(depth) + 2

        def rows(count):
            return [[round(float(x), 6) for x in next(stream).split()] for _ in range(count)]

        sky = rows(1)[0]
        bodies = rows(12)
        cells = rows(n)
        if next(stream).strip() != "events":
            raise ValueError("Missing event log")
        events = []
        for line in stream:
            if line.strip() == "mesh":
                break
            events.append(line.split())
        points = rows(n)
        faces = rows(2 * n - 4)
    section = []
    section_cell = None
    cut = Path(str(path) + ".csv")
    if cut.exists():
        with cut.open() as source:
            rows = csv.reader(source)
            meta = next(rows, [])
            if meta[:4] == [version, seed, depth, step] and len(meta) == 5:
                section_cell = int(meta[4])
                next(rows)
                for x, z, rock, ore, fossils, wet, flux in rows:
                    section.append([int(x), int(z), rock, float(ore), float(fossils), int(wet)])
    return dict(section=section, sectionCell=section_cell, seed=int(seed), step=int(step), sky=sky, bodies=bodies, cells=cells,
                events=events, points=points, faces=faces)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkpoint", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--later", nargs="+", type=Path, default=[])
    args = parser.parse_args()
    atlas = read(args.checkpoint)
    atlas["later"] = []
    previous = atlas["step"]
    for path in args.later:
        frame = read(path)
        if (frame["seed"] != atlas["seed"] or frame.pop("points") != atlas["points"]
                or frame["step"] <= previous):
            raise ValueError("Use increasing steps on the same planet")
        previous = frame["step"]
        del frame["faces"]
        atlas["later"].append(frame)
    data = json.dumps(atlas, separators=(",", ":"), allow_nan=False)
    template = Path(__file__).with_name("globe.html").read_text()
    args.output.write_text(template.replace("PLANET_DATA", data.replace("<", "\\u003c")))
