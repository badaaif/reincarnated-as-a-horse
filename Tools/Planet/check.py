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
