# Horse styles

Optional wearables for Aster: gold aviator sunglasses and a red cowboy bandana. Aster looks the same without them. Nothing here changes `Art/Aster-Diorama.blend` or the Ride Aster assets.

![Aster in sunglasses and a bandana](Aster-Styles.png)

## Build

Put Blender 5.2 on PATH and run from the project root.

```sh
./Tools/HorseStyles/build.sh            # add --preview for close-up renders
```

The steps write to `build/horse-styles`:

1. `model.py` fits both styles to Aster's skin from the diorama scene and saves `Aster-Styles.blend`, with the styles in the **Horse styles • optional** collection. The sunglasses follow the `Head` bone. The bandana copies the skin weights of the body under each vertex. Both are pushed outward until they clear Aster on every frame of every gait.
2. `check.py` fails if either style cuts into Aster's body, mane, tail, eyes or nostrils in walk, trot, canter, gallop or jump, or exceeds 1,500 triangles. The mane may fall over the bandana.
3. `export.py` writes `SK_Style_Shades.fbx` and `SK_Style_Bandana.fbx`, skinned to Aster's 36-bone skeleton in centimetres with the same axes as `Tools/RideAster/export.py`.

## Next in Unreal

Not yet done or tested in the engine.

- Import both FBX files into `Content/Features/HorseStyles/` with `Aster_Skeleton` as the skeleton.
- Add a `HorseStylesFeature` that gives each horse a replicated style choice and attaches the chosen meshes with `SetLeaderPoseComponent` on Aster's mesh. Keep it opt-in with `-PastureFeatures=HorseStyles`, so a horse wears nothing by default.
- Check that a late joiner sees a friend's styles, and run the rendered gameplay check for the 80 FPS floor.

## Known limits

- From the chase camera, behind your own horse, both styles show only as small hints of gold and red. Other riders see them from the side.
- The jump folds the neck and chest into the flap, so the clearance pass leaves the flap's lower edge standing slightly off the throat at rest.
