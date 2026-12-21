# Reincarnated as a Horse

An early Unreal Engine 5.9 game project featuring Naqeeb, a bay warmblood. The multiplayer arena uses the [rigged bay horse](Art/RideNaqeeb/Naqeeb-Bay.blend) with Naqeeb’s four gaits and jump. The standing pose is the rig’s rest pose. The cone remains a fallback if the horse assets are missing.

## Build with friends

Our next experiment is [Four Idiots and a Cart](docs/paddock/first-playable.md). Four horses share a hill, one cart, five bales and a seesaw. There is nothing to win. See the [ordered GitHub issues](docs/backlog.md), [playtest sheet](docs/paddock/playtest.md) and [planet art inventory](docs/planet-inventory.md). These describe planned work. The [standalone planet and opt-in globe](Tools/Planet/README.md), [Pine Valley](Tools/PineValley/README.md) and multiplayer arena can already be tried.

Start with [the daily workflow](docs/contributing.md). Read [why we play](docs/vision.md), see [what we want to try next](docs/roadmap.md), or pick a [world object, biome or mechanic](docs/world-slices.md) to build with your agent.

## Run local multiplayer

Use the Linux Unreal Engine 5.9 installation. Set `UE_ROOT` if the installation is outside `~/.local/opt/UnrealEngine-5.9.0`. From the repository root, build once and start the dedicated server.

```sh
./Tools/server.sh build
./Tools/server.sh run
```

Run `./Tools/server.sh join` in a separate terminal for each player. Hold W to move and A or D to steer while moving. Release W or hold S to brake. Use 1–4 for walk, trot, canter and gallop. Space jumps.

The server runs through UnrealEditor in headless server mode and binds to loopback on UDP 7777. For a trusted LAN, set `BIND` to the host's LAN IP when starting the server and use `./Tools/server.sh join HOST_IP:7777` from another machine with the same build. Set `PORT` to change the port. Stop the server with Ctrl+C. Sessions are temporary and have no account authentication.

After building, run `./Tools/test-server.sh` for an isolated loopback test on UDP 17777. It starts a dedicated server and two headless clients, checks that each observes its peer galloping and jumping, and stops all three processes. Logs stay under `build/network-*`. Run `./Tools/test-unit.sh` for the automation tests.

To build a gameplay slice in parallel with friends, see [Build a slice](docs/slices.md). It covers feature folders, the shared rail fixture and per-slice tests such as `./Tools/test-server.sh RailFixture RailJumpProbe`.

## Play online

One friend hosts and gets a six-character ride code. Up to three friends type it in and ride along. Epic Online Services (EOS) connects the players directly where it can and through Epic's relay otherwise, so nobody forwards a port. Joining by IP above keeps working.

1. **Set up once.** Copy `.env.eos.example` to `.env.eos` and fill in the product's IDs and its Peer2Peer client from the Epic Developer Portal. Git ignores `.env.eos`. Keep the values out of chat and commits.
2. **Host.** Run `./Tools/TrailMenu/play.sh` and choose **Host**. You keep riding on the trail. Escape, then **Friends**, shows the code again and how many friends joined. **Leave** closes the ride and the code stops working.
3. **Join.** Run `./Tools/TrailMenu/play.sh`, choose **Join Friends**, type the code and press Enter. The menu shows `SIGNING IN…`, `FINDING RIDE…` and `CONNECTING…`, or a reason such as `NO RIDE WITH THAT CODE`.

Without `.env.eos`, Host and a code join show `ONLINE PLAY NOT SET UP`. The first sign-in creates an anonymous EOS device ID on the machine, so no Epic account is needed. `./Tools/server.sh host` starts a rendered listen server that friends join by IP, and `./Tools/server.sh join` passes the EOS keys too.

Run `./Tools/test-unit.sh HorseGame.OnlinePlay` for codes, travel addresses and messages, and `./Tools/test-server.sh --listen OnlinePlay ListenHostProbe` to check that a listen host and a client see each other gallop and jump. The probe runs over IP. A signed-in EOS ride needs two machines and is a manual check.

## Editor Hot Reload

With this project open in Unreal Editor, run `./Tools/server.sh reload` after a C++ implementation change. Look for **Reload/Re-instancing Complete** in the editor log. Restart Play In Editor to recreate characters after setup changes. The usual `build` command lets Unreal detect a running editor. For reflected type changes or standalone testing, close the project, run `./Tools/server.sh build-cold`, then restart the server and clients. Standalone sessions do not receive editor patches.

## Ride Naqeeb

Run `./Tools/test-unit.sh` for the riding properties. The tests compare two seconds of Unreal walking and steering against 240 FPS within 2 cm, exercise the camera and collision sweeps, and replay interrupted animation and feedback from 10 through 240 FPS with half-second stalls. The rail, network, and rendered checks are in [Verify the candidate](docs/contributing.md#verify-the-candidate).

The riding regressions also cover airborne steering, sliding down a wall, swept pivots, overhead beams, camera obstruction, a stalled launch and expiring buffered input. To replay the input and camera checks on two clients, run these commands separately.

```sh
./Tools/test-server.sh RidingStressProbe
PROBE_FPS=30 ./Tools/test-server.sh RidingStressProbe
MAP=/Game/Features/PineValley/PineTrail ./Tools/test-server.sh RidingStressProbe
```

In the arena the probe presses two gait keys together, switches gaits 20 times at 30 ms intervals, stalls the test clients for 180 ms during a gallop, then buffers a jump and boosts it. Both riders check the final camera against the horse, every tail cue, the spin and the return to rest. On PineTrail the probe rides the approach to the building and checks for a landing before turning away. Use the probe only in a test session. The deliberate stall is part of the arena check.

The default RideNaqeeb feature uses the assets in `Content/Features/RideNaqeeb`. Run `./Tools/test-unit.sh HorseGame.RideNaqeeb` to check the skeleton and clip durations and `./Tools/test-server.sh RideNaqeebProbe` to check peer playback.

Gaits crossfade over 0.3 s, and jumps over 0.12 s. Naqeeb leans into turns, follows the slope, stretches on takeoff and squashes on landing. The tail trails turns, lifts at speed and swishes once when the horse stops. Changing gait at rest flicks the tail. A jump pressed up to 150 ms before touchdown is buffered. The chase camera lags slightly, widens at a gallop and dips on landing. Settings → Reduced Motion disables camera lag, widening and landing dip. A warm Fresnel overlay brightens Naqeeb's sunlit edges. `Tools/RideNaqeeb/rim.py` creates it with the same editor command as the import below.

The playable [bay horse](Art/RideNaqeeb/Naqeeb-Bay.blend) uses the original 36-bone rig. The sculpt has a continuous body and legs, a shaped blaze, seven mane sections, a forelock and ten tail locks. The lit `BayPigment` material reads the mesh’s vertex colours. Six named material slots let the wardrobe change the coat, muzzle, markings and hair independently of the Classic model.

To replace just the mesh, close the editor and run these commands from the project root. The FBX files go into `build/naqeeb`. Omit `-NaqeebMeshOnly` to import the five clips too. The importer reuses `BayPigment` or creates it on first import.

```sh
blender -b Art/RideNaqeeb/Naqeeb-Bay.blend --python-exit-code 1 -P Tools/check_diorama.py -P Tools/RideNaqeeb/export.py
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" \
  "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript -script="$PWD/Tools/RideNaqeeb/import_naqeeb.py" \
  -NaqeebMeshOnly -AllowCommandletRendering -RenderOffscreen -unattended -nosound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

To check the bay against the complete wardrobe, run these commands separately from the export. The Blender check samples the body at 120 Hz, checks hoof contact and tests all twelve accessories on every frame of the five clips.

```sh
./Tools/HorseStyles/build.sh
blender -b Art/RideNaqeeb/Naqeeb-Bay.blend --python-exit-code 1 -P Tools/check_diorama.py -P Tools/RideNaqeeb/check_bay.py
```

## Spin jump

Double-tap Space while moving. The first tap jumps as usual. A second tap within 0.3 s, while Naqeeb is still rising, lifts the jump to about 2 m, and Naqeeb's head spins once on the neck. Friends see the jump and the spin. A late tap, a tap after the top of the jump, a tap while standing still or a second boost gives an ordinary jump. The SpinJump feature is on by default and sets the head angle through RideNaqeeb's `HeadSpin`.

Run `./Tools/test-unit.sh HorseGame.SpinJump` for the rules and `./Tools/test-server.sh SpinJumpProbe` for a double tap, a late tap and a refused boost on the ground, seen from both clients.

## Date grove

Four date palms stand at the far end of the Pine Valley trail, and to the riders' left in the arena. Start the server and every client with `-PastureFeatures=DateGrove`. Walk up to the tray, stand still and press T to eat a date. See [the grove's guide](Tools/DateGrove/README.md) for the rules and tests.

## Low-poly Naqeeb

Open [Naqeeb-Diorama.blend](Art/Naqeeb-Diorama.blend) in Blender 5.2 and press Space, or [watch the preview](Media/Naqeeb-Diorama.mp4). The NLA timeline plays at 30 fps with cuts between actions. The jump follows the gallop once.

| Action | Frames | Frames per cycle |
| --- | --- | --- |
| Walk | 1–90 | 30 |
| Trot | 91–170 | 20 |
| Canter | 171–260 | 18 |
| Gallop | 261–350 | 15 |
| Jump | 351–385 | 35 |

The active camera shows the stride from the side. Select **Trail camera** in the Outliner and press Ctrl+Numpad 0 for the chase view. Both cameras follow the forward travel object.

With the Python dependencies below installed, run `./Tools/diorama.sh` to regenerate the low-poly scene from the packed reference and check the animation. This replaces `Art/Naqeeb-Diorama.blend`.

## Original Naqeeb reference

![Naqeeb in the studio](Media/Naqeeb-Rigged.png)

[Watch the walk, trot, and gallop preview](Media/Naqeeb-Gaits.mp4)

### Explore the original animation

Open [Naqeeb-Gaits.blend](Art/Naqeeb-Gaits.blend) in Blender 5.2 LTS and press Space in the viewport. The scene contains a 36-bone rig and three repeating actions at 30 fps. The camera follows the horse as it moves forward.

| Action | Timeline frames | Frames per stride |
| --- | --- | --- |
| Walk | 1–90 | 30 |
| Trot | 91–170 | 20 |
| Gallop | 171–260 | 15 |

Use the NLA Editor to edit the gait strips. The **Forward travel • metres** object controls translation. The preview cuts between gaits. The rig uses forward kinematics, and extreme poses can distort the shoulders and hips.

## Open the engine project

Open [ReincarnatedAsAHorse.uproject](ReincarnatedAsAHorse.uproject) in Unreal Engine 5.9. The engine is installed separately. The project enables Epic's experimental Unreal MCP plugin.

## Rebuild Naqeeb

On Linux, put Blender 5.2 on PATH and run these commands from the repository root.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r Tools/requirements.txt
./Tools/build.sh
```

The scripts use the AI-generated coat reference in Art, construct the mesh and rig, solve the limb poses, and write build/Naqeeb-Gaits.blend. The last two steps report stride repeatability and hoof contact. The tracked scene stays unchanged. To replace it with the rebuilt copy, run `blender -b build/Naqeeb-Gaits.blend --python-exit-code 1 -P Tools/pack.py`.
