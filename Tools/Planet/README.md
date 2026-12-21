# Planet experiment

From the repository root, use a C++20 compiler and Python 3.10 or later. The globe is a self-contained HTML canvas compiled by Python. Open the last file locally in a browser.

```sh
./Tools/Planet/build.sh
build/planet build/home --seed 73 --until 240
build/planet build/second --resume build/home --until 600
build/planet build/third --resume build/second --until 1320
python3 Tools/Planet/view.py build/home build/globe.html --later build/second build/third
xdg-open build/globe.html
```

Drag the planet, select land to follow its downstream path, and change the layer or time. The gold line follows the drainage graph even in a dry season. The longest course button counts edges. Distances sum the great-circle lengths between cell centres, including the final ocean cell. Coastlines interpolate sea level along triangle edges. Basin colours use one vertex per triangle, so outlines are approximate.

## Run controls

- Depth 1 through 6 selects 10 × 4^depth + 2 cells. The default is 4. Each of the first 60 epochs approximates five million years of crustal motion. Each subsequent step integrates six orbital hours. The default rotation is 0.25 turns per step. Ecology updates every four steps. Change these independently with `--depth`, `--epochs`, `--spin` and `--period` when creating a world.
- `--until` is an absolute step, including geological history. `--ms` limits stepping, excluding setup and checkpoint I/O. It stops at a completed step. Resume with the same executable. `--players 0` freezes time. A checkpoint includes physical and biological state, the ordered event history and a derived display mesh. It is written to a temporary file and renamed. Treat checkpoints as trusted input. The format is experimental.
- `--core 386` prints a depth profile at cell 386. On a saved planet, use `--build 386` or `--remove 386` to change the bridge flag before stepping. Ocean, duplicate and empty-session actions fail. A flood, fire or other hazard can clear a bridge. Reloading preserves the event order.

```sh
build/planet build/part --seed 74 --depth 5 --epochs 80 --period 8 --until 2000 --ms 50
build/planet build/complete --resume build/part --until 2000
build/planet build/edited --resume build/home --core 386 --build 386 --until 240
```

## In the arena

Build with `./Tools/server.sh build-cold`. Start these in separate terminals. Join twice for two riders. The feature is opt-in and leaves collision, controls and default play unchanged when disabled.

```sh
./Tools/server.sh run -PastureFeatures=Planet -PlanetSeed=73 -PlanetPersist
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=Planet
```

Press **B** to mark the server-selected river site on the globe beside the approach. Everyone sees one yellow outline. A second request reports that the site is occupied. This is a shared map edit, not a rideable bridge. The server advances one step per occupied second from step 120 at depth 3. Clients reconstruct the physical state from the replicated seed and step. The authority replicates the bridge result. A small patch at that site subdivides the water stores and temporarily expands herd density into grazers. Client catch-up is bounded to 32 steps per update.

The optional server journal in `Saved/Planet-v1-SEED.txt` stores the step and accepted build times. Resume by restarting with the same seed, flag and simulation version. Use one writer per seed. Replay cost grows with elapsed steps. This file is separate from standalone checkpoints.

## Verification

The standalone build script runs topology, interpolation, water and salt balance, orbit, habitability, patch, disaster, reproducibility and CLI tests. After the standard project checks, run the following.

```sh
./Tools/test-unit.sh HorseGame.Planet
./Tools/test-server.sh Planet PlanetProbe
./Tools/Planet/test-session.sh
```

The session test starts two riders, checks exactly one acceptance, joins a third, disconnects everyone, compares paused journals and restarts. For rendered profiling use the [arena procedure](../../docs/contributing.md#rendered-gameplay-check) with `RailFixture,RailJumpProbe,Planet,PlanetProbe` on every process and 9500 capture frames. A separate rendered run with `-PlanetShot` captures the gameplay camera after the edit. Screenshot readback can stall the renderer.

## Model boundaries

- The grid uses shared icosahedron vertices and triangular radial interpolation. A cube sphere samples the same coordinates. Variable-resolution shared edge samples are tested. Continuous rideable planetary terrain, tile stitching, procedural banks and underground traversal remain open.
- Moving plate boundaries, uplift, advection, erosion and deposition shape a coarse supercontinent. Rock, voids, magma, ore, groundwater and fossil density come from sampled fields. These are proxies. There is no volumetric underground flow solver.
- The star, planets, moons and asteroids interact through a leapfrog gravity integrator. Starting orbits are coplanar. Habitability uses temperature and pressure windows for water, hot pressurized water and a speculative cold solvent. Distant populations and learning are scalar estimates. Insolation, eclipses, tides, wind, ocean transport, rain shadows and hazards are simplified. Water is conserved in normalized cell units. Lakes collect in sinks without spill routing.
- Plants compete and mutate, grazers migrate and inherit four traits, and predators and disease affect abundance. These are aggregate selection experiments. There is no full evolutionary prehistory from primitive cells, open-ended anatomy, emergent language or civilization, evolved player avatar, persistent individual identity or distributed execution. Repeatability has been tested locally. Floating-point libraries and compiler settings may affect cross-platform replay.
