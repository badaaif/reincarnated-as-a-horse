# Horse styles

Before a first ride, the **Rebirth Office** asks who you were before you became a horse. Pick a past life, a name, a coat, a mane, markings and something to wear for each of the head, face, neck and back. A clerk comments on every choice. **Surprise me** fills in the whole form, and **Stamp & ride** sends the look to the server with a rubber stamp and a happy hop. Other riders see your coat and outfit, with your name and former job floating above your horse.

The wearables are gold aviator sunglasses and a red cowboy bandana, plus two wraparound frames and eight accessories fitted from downloaded CC0 models. Naqeeb looks the same without them. Nothing here changes `Art/Naqeeb-Diorama.blend` or the Ride Naqeeb assets.

**Validation previews** · [Art references](../../Art/References/README.md) are stored separately.

[The twelve coats with their usual manes](../../ValidationCaptures/HorseStyles/Rebirth-Coats.jpg)

[Four complete looks](../../ValidationCaptures/HorseStyles/Rebirth-Looks.jpg)

[Naqeeb in sunglasses and a bandana](../../ValidationCaptures/HorseStyles/Naqeeb-Styles.png)

[Naqeeb wearing each of the ten accessories](../../ValidationCaptures/HorseStyles/Naqeeb-Accessories.jpg)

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

1. `model.py` fits three pairs of glasses and the bandana to Naqeeb's skin from the diorama scene and saves `Naqeeb-Styles.blend`, with the styles in the **Horse styles • optional** collection. The sunglasses follow the `Head` bone. The bandana copies the skin weights of the body under each vertex. Both are pushed outward until they clear Naqeeb on every frame of every gait.
2. `accessories.py` imports the eight remaining sources, scales and places them on Naqeeb, flattens their textures into matte colours, and adds them to the same collection. Head and face styles follow the `Head` bone. The straps and bedroll take the skin weights of the body beneath them. The bell and bags take only the neck and back weights, so they do not swing with the legs. Each part then moves out until it clears Naqeeb on every frame. Pass `-- --fast --only Crown,Bell` to place a few styles quickly without that pass.
3. `check.py` fails if any style cuts into or sits inside Naqeeb's body, mane, tail, eyes or nostrils in walk, trot, canter, gallop or jump, or exceeds 1,500 triangles. A style's `lets_through` property names what may pass through it: the mane falls over the bandana, collar and glasses, ears and mane poke through the hats, and the tail swings over the back styles.
4. `export.py` writes `SK_Style_<Name>.fbx` for every style, such as `SK_Style_BellCollar.fbx`, skinned to Naqeeb's 36-bone skeleton in centimetres with the same axes as `Tools/RideNaqeeb/export.py`.
5. With `--preview`, `preview.py` renders the first two styles from four views and each accessory alone as `preview-<Name>.png`.

`coats.py` renders the palette from the game's own catalog in `Source/HorseGame/Features/HorseStyles/HorseLook.cpp`: every coat with its usual mane as `coat-<n>.png`, and four complete looks as `look-<n>.png`. Run it on `build/horse-styles/Naqeeb-Styles.blend` and join the renders with ImageMagick's `montage` for the sheets above.

## Wear styles in multiplayer

The HorseStyles feature is on by default. Each rider starts bare. Press **H** for hats and headphones, **J** for glasses, **K** for neckwear and **L** for travel gear. Press again to cycle through the slot and back to empty. Travel gear cycles through saddlebags, bedroll, both and empty. The server owns the choices for the current horse. Friends joining later see the outfit. A new horse starts fresh unless its rider has stamped a look.

## Rebirth Office

The trail menu opens the office before a first ride or a first join, and from **REINCARNATE** on the title and Escape menus. Up and Down choose a line, Left and Right change it, typing fills in the name, mouse clicks and the wheel change lines, dragging beside the form turns the camera, R surprises and Escape backs out without changing anything. The office's code is in `Source/HorseGame/Features/HorseStyles`.

- **Model.** Choose DIORAMA for the new bay or CLASSIC for the original horse. Switching preserves the coat and all four outfit slots. Stamp the form to save the model and show it to other riders.
- **Look.** `FHorseLook` holds eight small numbers and a name. The catalog in `HorseLook.cpp` lists 11 past lives, 12 coats, 8 manes, 4 markings and the wardrobe's choices for each slot, with the clerk's lines. Coats avoid the meadow's greens. The mane colour also paints the tail and lower legs.
- **Server.** Each horse gets a replicated `UHorseLookComponent`. The owning player calls `Request`. The server accepts only a look that passes `HorseLook::Check` and otherwise sends the rider a reason, such as *THE OFFICE HAS NO COAT NUMBER 200.* An accepted look also sets the wardrobe's outfit through `HorseLook::OutfitOf`, so H, J, K and L keep working afterwards. The rider shows the requested look at once, keeps it until the server agrees and reverts on a refusal. A late joiner receives the current look with the horse.
- **Paint.** Each client tints Naqeeb's coat, points, markings and muzzle with dynamic instances of `Coat`. Unchanged parts keep Naqeeb's imported materials.
- **Name tags.** Other riders' names and former jobs float above their horses, turn toward the camera and hide beyond 45 m. Your own tag stays hidden while riding so it never covers the trail.
- **Save.** A stamped look is kept in `Saved/SaveGames/HorseLook.sav` and sent to every server you join. Probes ignore it. Outfit changes made later with H, J, K and L last until the next stamp.

## Import into Unreal

The checked-in meshes follow the existing animated Naqeeb mesh. To regenerate after the Blender build, close the editor and run the following from the project root in an isolated checkout.

```sh
"${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine/Binaries/Linux/UnrealEditor-Cmd" \
  "$PWD/ReincarnatedAsAHorse.uproject" -run=pythonscript -script="$PWD/Tools/HorseStyles/import_styles.py" \
  -AllowCommandletRendering -RenderOffscreen -unattended -nosound -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
```

The same script creates `Coat`, a lit material with a `Color` parameter, roughness 0.85 and specular 0.5. Until it exists, the office still tries to tint dynamic instances of Naqeeb's imported materials, which may ignore the colour.

## Verify

```sh
./Tools/test-unit.sh HorseGame.HorseStyles
./Tools/test-server.sh HorseStyles HorseStylesProbe
./Tools/HorseStyles/test-session.sh
./Tools/test-server.sh HorseLookProbe
./Tools/test-server.sh HorseLookRefusalProbe
./Tools/TrailMenu/play.sh -TrailMenuReview
```

The probe equips the crown, aviators, bandana and both travel pieces, checks the pose attachments on both horses and requests an invalid slot. The session test adds a late rider. For the [rendered check](../../docs/contributing.md#rendered-gameplay-check), enable HorseStyles,HorseStylesProbe,RailFixture,RailJumpProbe together. Inspect the dressed horses from the normal camera.

The unit tests also cover the office catalog, the server's rules, repeatable surprises, the save format and the outfit bits. `HorseGame.HorseStyles.Paint` fails until `Coat` is imported. In `HorseLookProbe`, each rider asks for a crowned palomino accountant named PROBE, and the other rider must see the coat, the crown and bell collar and the tag. In `HorseLookRefusalProbe`, each rider asks for coat number 200. The rider must receive a reason and return to Naqeeb's look, and the other rider must never see the refused look. The menu review also captures `RebirthOffice` and `RebirthOfficeSurprise` under `Saved/Screenshots` and backs out, leaving your saved look alone.

## Known limits

- From the chase camera, behind your own horse, the face and neck styles show only as small hints of colour. The hats, headphones, saddlebags and bedroll read from behind. Other riders see the rest from the side.
- The hats rest on top of the mane, so they sit high on the head. The mane and ears poke through the brims as the head moves.
- The aviators, shutters and pixel shades wrap around the side-facing eyes. All three follow the Head bone.
- The bell hangs about 12 cm in front of the chest so the chest can swell in the gallop and jump. A short leather drop links it to the collar.
- The jump folds the neck and chest into the flap, so the clearance pass leaves the flap's lower edge standing slightly off the throat at rest.
- Naqeeb's blaze and socks share one material, so markings change both together. **Plain** paints them in the coat colour, so a leg with a white sock shows a coat-coloured patch below the darker lower leg.
- Names use the Latin alphabet, digits, spaces and `. - '`, because the tag font has no other glyphs.
