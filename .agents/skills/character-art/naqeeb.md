# Naqeeb in Blender and Unreal

For a bay mesh, rig or wardrobe change, run from the repository root with Blender on PATH. Build the wardrobe first so the clearance check can load its assets.

```sh
./Tools/HorseStyles/build.sh
blender --factory-startup -b Art/RideNaqeeb/Naqeeb-Bay.blend --python-exit-code 1 \
  -P Tools/check_diorama.py -P Tools/RideNaqeeb/check_bay.py
```

Read the gait contact results and confirm clearance for every style. The check appends outfits in memory. Export from a fresh load of the clean source. Inspect [the mesh checks](../../../Tools/RideNaqeeb/check_bay.py) before altering the rig or paint slots.

For a changed muzzle or coat, follow the blend from [export](../../../Tools/RideNaqeeb/export.py) through [material creation](../../../Tools/RideNaqeeb/import_naqeeb.py) to [wardrobe overrides](../../../Source/HorseGame/Features/HorseStyles/HorseLookComponent.cpp). The bay uses vertex alpha to mix the selected coat and muzzle colors. Check the default bay, a contrasting coat, Classic and a switch back to the bay in Unreal. Look at both sides of the nose in shade and at the lip as the head turns.

For appearance changes, include these checks in the [candidate verification](../../../docs/contributing.md#verify-the-candidate) after the cold build. Use a free port for each concurrent server.

```sh
./Tools/test-server.sh HorseStyles HorseStylesProbe
./Tools/test-server.sh HorseLookProbe
./Tools/test-server.sh HorseLookRefusalProbe
./Tools/HorseStyles/test-session.sh
```

Confirm both clients see the intended fit and the late joiner sees both outfits. Inspect lens alignment, strap depth and the expression yourself. A clearance test can pass with glasses floating above the eyes.
