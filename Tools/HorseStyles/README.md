# Horse styles

Optional wearables for Naqeeb: gold aviator sunglasses and a red cowboy bandana, plus ten accessories fitted from downloaded CC0 models. Naqeeb looks the same without them. Nothing here changes `Art/Naqeeb-Diorama.blend` or the Ride Naqeeb assets.

![Naqeeb in sunglasses and a bandana](Naqeeb-Styles.png)

![Naqeeb wearing each of the ten accessories](Naqeeb-Accessories.jpg)

| Style | Slot | Source |
| --- | --- | --- |
| Crown • royal | head | Quaternius |
| Sombrero • straw | head | hat_my_guy |
| Bowler • dapper | head | hat_my_guy |
| Headphones • DJ | head | CreativeTrio |
| Flower crown • daisies | head | Isa Lousberg |
| Shutter shades • party | face | iPoly3D |
| Pixel shades • deal with it | face | iPoly3D |
| Bell collar • village | neck | Quaternius, with generated straps |
| Saddlebags • traveller | back | Quaternius, with a generated strap |
| Bedroll • camper | back | Kenney |

The source models are in `Art/HorseStyles`, with links and licences in its [credits](../../Art/HorseStyles/CREDITS.md). Each style carries a `slot` property: a horse should wear at most one style per slot, except that the bedroll and saddlebags fit together. The sunglasses count as face and the bandana as neck.

## Build

Put Blender 5.2 on PATH and run from the project root.

```sh
./Tools/HorseStyles/build.sh            # add --preview for close-up renders
```

The steps write to `build/horse-styles`:

1. `model.py` fits both styles to Naqeeb's skin from the diorama scene and saves `Naqeeb-Styles.blend`, with the styles in the **Horse styles • optional** collection. The sunglasses follow the `Head` bone. The bandana copies the skin weights of the body under each vertex. Both are pushed outward until they clear Naqeeb on every frame of every gait.
2. `accessories.py` imports the ten sources, scales and places them on Naqeeb, flattens their textures into matte colours, and adds them to the same collection. Head and face styles follow the `Head` bone. The straps and bedroll take the skin weights of the body beneath them. The bell and bags take only the neck and back weights, so they do not swing with the legs. Each part then moves out until it clears Naqeeb on every frame. Pass `-- --fast --only Crown,Bell` to place a few styles quickly without that pass.
3. `check.py` fails if any style cuts into or sits inside Naqeeb's body, mane, tail, eyes or nostrils in walk, trot, canter, gallop or jump, or exceeds 1,500 triangles. A style's `lets_through` property names what may pass through it: the mane falls over the bandana, collar and glasses, ears and mane poke through the hats, and the tail swings over the back styles.
4. `export.py` writes `SK_Style_<Name>.fbx` for every style, such as `SK_Style_BellCollar.fbx`, skinned to Naqeeb's 36-bone skeleton in centimetres with the same axes as `Tools/RideNaqeeb/export.py`.
5. With `--preview`, `preview.py` renders the first two styles from four views and each accessory alone as `preview-<Name>.png`.

## Wear styles in multiplayer

After a cold build, launch the server and each rider with the feature enabled.

```sh
./Tools/server.sh run -PastureFeatures=HorseStyles
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=HorseStyles
```

Each rider starts bare. Press **H** for hats and headphones, **J** for glasses, **K** for neckwear and **L** for travel gear. Press again to cycle through the slot and back to empty. Travel gear cycles through saddlebags, bedroll, both and empty. The server owns the choices for the current horse. Friends joining later see the outfit. A new horse starts fresh.

The checked-in meshes follow the existing animated Naqeeb mesh. To regenerate after the Blender build, close the editor and run the following from the project root in an isolated checkout.

```sh
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" \
  "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript -script="$PWD/Tools/HorseStyles/import_styles.py" \
  -nullrhi -unattended -nosound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

## Verify

```sh
./Tools/test-unit.sh HorseGame.HorseStyles
./Tools/test-server.sh HorseStyles HorseStylesProbe
./Tools/HorseStyles/test-session.sh
```

The probe equips the crown, aviators, bandana and both travel pieces, checks the pose attachments on both horses and requests an invalid slot. The session test adds a late rider. For the [rendered check](../../docs/contributing.md#rendered-gameplay-check), enable HorseStyles,HorseStylesProbe,RailFixture,RailJumpProbe together. Inspect the dressed horses from the normal camera.

## Known limits

- From the chase camera, behind your own horse, the face and neck styles show only as small hints of colour. The hats, headphones, saddlebags and bedroll read from behind. Other riders see the rest from the side.
- The hats rest on top of the mane, so they sit high on the head. The mane and ears poke through the brims as the head moves.
- The glasses sit in front of the face rather than over the eyes, which are on the sides of a horse's head. The temples pass beside the eyes.
- The bell hangs about 12 cm in front of the chest so the chest can swell in the gallop and jump. A short leather drop links it to the collar.
- The jump folds the neck and chest into the flap, so the clearance pass leaves the flap's lower edge standing slightly off the throat at rest.
