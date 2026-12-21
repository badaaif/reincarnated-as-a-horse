# Horse styles

Optional wearables for Aster: gold aviator sunglasses and a red cowboy bandana, plus ten accessories fitted from downloaded CC0 models. Aster looks the same without them. Nothing here changes `Art/Aster-Diorama.blend` or the Ride Aster assets.

![Aster in sunglasses and a bandana](Aster-Styles.png)

![Aster wearing each of the ten accessories](Aster-Accessories.jpg)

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

1. `model.py` fits both styles to Aster's skin from the diorama scene and saves `Aster-Styles.blend`, with the styles in the **Horse styles • optional** collection. The sunglasses follow the `Head` bone. The bandana copies the skin weights of the body under each vertex. Both are pushed outward until they clear Aster on every frame of every gait.
2. `accessories.py` imports the ten sources, scales and places them on Aster, flattens their textures into matte colours, and adds them to the same collection. Head and face styles follow the `Head` bone. The straps and bedroll take the skin weights of the body beneath them. The bell and bags take only the neck and back weights, so they do not swing with the legs. Each part then moves out until it clears Aster on every frame. Pass `-- --fast --only Crown,Bell` to place a few styles quickly without that pass.
3. `check.py` fails if any style cuts into or sits inside Aster's body, mane, tail, eyes or nostrils in walk, trot, canter, gallop or jump, or exceeds 1,500 triangles. A style's `lets_through` property names what may pass through it: the mane falls over the bandana, collar and glasses, ears and mane poke through the hats, and the tail swings over the back styles.
4. `export.py` writes `SK_Style_<Name>.fbx` for every style, such as `SK_Style_BellCollar.fbx`, skinned to Aster's 36-bone skeleton in centimetres with the same axes as `Tools/RideAster/export.py`.
5. With `--preview`, `preview.py` renders the first two styles from four views and each accessory alone as `preview-<Name>.png`.

## Next in Unreal

Not yet done or tested in the engine.

- Import the FBX files into `Content/Features/HorseStyles/` with `Aster_Skeleton` as the skeleton.
- Add a `HorseStylesFeature` that gives each horse a replicated style choice and attaches the chosen meshes with `SetLeaderPoseComponent` on Aster's mesh. Keep it opt-in with `-PastureFeatures=HorseStyles`, so a horse wears nothing by default.
- Check that a late joiner sees a friend's styles, and run the rendered gameplay check for the 80 FPS floor.

## Known limits

- From the chase camera, behind your own horse, the face and neck styles show only as small hints of colour. The hats, headphones, saddlebags and bedroll read from behind. Other riders see the rest from the side.
- The hats rest on top of the mane, so they sit high on the head. The mane and ears poke through the brims as the head moves.
- The glasses sit in front of the face rather than over the eyes, which are on the sides of a horse's head. The temples pass beside the eyes.
- The bell hangs about 12 cm in front of the chest so the chest can swell in the gallop and jump. A short leather drop links it to the collar.
- The jump folds the neck and chest into the flap, so the clearance pass leaves the flap's lower edge standing slightly off the throat at rest.
