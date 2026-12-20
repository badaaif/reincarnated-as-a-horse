# Pine Valley

Run the server from the project root after the normal cold build.

```sh
MAP=/Game/Features/PineValley/PineTrail ./Tools/server.sh run
./Tools/server.sh join
```

Run the join command in another terminal. Ride straight across the bridge, then follow the bend between the cabins. The stream is shallow solid scenery. Grass, pebbles and branches have no collision. Add `-PastureFeatures=PinePostcard` after the client address for a gameplay screenshot five seconds after loading.

Check both riders crossing the bridge and clearing or hitting the optional test rail.

```sh
export MAP=/Game/Features/PineValley/PineTrail
./Tools/test-server.sh RailFixture RailJumpProbe
./Tools/test-server.sh RailFixture RailBlockProbe
```

## Rebuild art

Use an isolated checkout with the editor closed. Move the generated Content/Features/PineValley folder aside before regenerating. Blender writes six FBX batches and the source scene in build. Unreal creates the materials and test level.

```sh
blender -b --python-exit-code 1 -P Tools/PineValley/model.py
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" \
  "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript -script="$PWD/Tools/PineValley/import_scene.py" \
  -nullrhi -unattended -nosound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

## Motion review

The moving parts are cosmetic. The sails, cloud bank and repeating current follow server time on rendered clients. The Breeze material bends foliage on the GPU. The ground, tree trunks, bridge and mill tower stay solid.

For a short sequence, join with `-PastureFeatures=PinePostcard -PineFilm -UseFixedTimeStep -FPS=30`. Check the PineFilm screenshots for moving sails centred on the axle, drifting clouds, ripples travelling along the channel and anchored stems. Leave capture flags off during the rendered performance check.
