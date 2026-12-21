"""Exercise the actual CLI and viewer parser, including interrupted runs."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from view import read

with TemporaryDirectory() as directory:
    root = Path(directory)

    def run(name, *args, reject=False):
        out = root / name
        result = subprocess.run(["build/planet", out, *map(str, args)])
        assert result.returncode == int(reject)
        return out

    home = run("home")
    a = read(home)
    assert home.read_bytes() == run("again").read_bytes()
    other = read(run("other", "--seed", 74))
    for column in (0, 1):
        assert sum(c[column] != d[column] for c, d in zip(a["cells"], other["cells"])) > 100
    for stop in (0, 24, 60, 203):
        part = run("part", "--until", stop)
        assert run("continued", "--resume", part).read_bytes() == home.read_bytes()
    paused = run("paused", "--resume", home, "--until", 300, "--players", 0)
    assert paused.read_bytes() == home.read_bytes()
    limit = run("limit", "--ms", 0)
    assert read(limit)["step"] == 0
    assert run("continued", "--resume", limit).read_bytes() == home.read_bytes()
    site = next(i for i, cell in enumerate(a["cells"]) if cell[0] > 0)
    edited = run("edited", "--resume", home, "--build", site)
    assert read(edited)["cells"][site][28] == 1
    run("reject", "--resume", edited, "--build", site, reject=True)
    rebuilt = run("rebuilt", "--resume", edited, "--remove", site, "--build", site)
    assert [e[2] for e in read(rebuilt)["events"][-3:]] == ["build", "remove", "build"]
    assert rebuilt.read_bytes() == run("restart", "--resume", rebuilt).read_bytes()
    run("reject", "--resume", home, "--seed", 11, reject=True)
    print("Seed, geography, checkpoint, empty session and edit checks passed")

    def origins(path):
        return {c[33] for c in read(path)["cells"]
                if c[31] > .15 and c[23] > .1 and c[37] > .05
                and sum(bool(x) for x in c[38:41]) >= 2}

    mature = run("mature", "--until", 2060, "--section", 413)
    assert len(origins(mature)) >= 2
    assert any(row[2] == "river" for row in read(mature)["section"])
    assert not origins(run("small", "--seed", 74, "--depth", 1, "--until", 2060))
    mid = run("mid", "--until", 1777)
    assert run("late", "--resume", mid, "--until", 2060).read_bytes() == mature.read_bytes()
    assert run("frozen", "--resume", mature, "--players", 0, "--until", 3000).read_bytes() == mature.read_bytes()
