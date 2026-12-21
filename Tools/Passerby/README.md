# Passerby

A tourist in socks and sandals strolls beside the Pine Valley trail, texting. A horse that passes without getting a pat teaches some respect.

![A horse kicks a tourist who ignored it, then gets a pat](../../ValidationCaptures/Passerby/passerby.gif)

*Blender preview of the shipped triangles, poses and rules. It is not a game capture.*

## Try it

The feature is opt-in. Pass the same flag to the server and every client.

```sh
MAP=/Game/Features/PineValley/PineTrail ./Tools/server.sh run -PastureFeatures=Passerby
./Tools/server.sh join 127.0.0.1:7777 -PastureFeatures=Passerby
```

Without `MAP`, the tourist walks along the right-hand side of the arena. There is nothing to press. Ride past within about two metres.

## Rules

- **The phone is the warning.** A tourist with a phone out ignores horses. Without it they look around, and they are polite.
- **The kick.** It starts when an ignoring tourist passes from in front of the horse to behind it. This works at any gait, and for a horse that stands still while the tourist walks by. The ears go flat first, so friends can see it coming. The hooves land 0.36 seconds later, and the server checks that the tourist is still there. Swerve or brake hard and the kick misses.
- **The rider stays in control.** The kick only moves bones. It never changes speed or steering.
- **The landing.** The tourist flies over the horse and comes down ahead of the rider, on the trail or its verge. A kick straight back would end behind the camera. Near the ends of the walk the landing is closer.
- **The lesson.** It covers the next two encounters. A horse within two metres at a walk or slower gets a pat. A faster one gets a bow. Then the phone comes out again.
- **One outcome per visit.** A horse has to go seven metres away before it can be kicked for, petted or greeted again. The exception is a horse that waits for its apology, which also gets a pat.
- **No collision.** Horses can't be blocked or trapped by the tourist, who shuffles out of the way without looking up. Only the tourist is ever kicked, never another player.

This is not the player's own kick from [issue 10](https://github.com/fbal98/reincarnated-as-a-horse/issues/10), and the tourist is not [George](../../docs/paddock/playground.md#george-has-a-day-to-get-through). Both ideas stay open.

## Code

`Source/HorseGame/Features/Passerby/` has three plain C++20 headers that build without Unreal.

| File | Owns |
| --- | --- |
| `Respect.h` | The walk, the server's decisions, where the tourist is and what everyone says |
| `Tourist.h` | The low-poly body and its poses |
| `Kick.h` | Turns of Naqeeb's bones. The forelegs keep the gait while the hind legs kick |
| `Passerby.cpp` | The replicated tourist and the component on each horse |

The server replicates what the tourist is doing, since when, and with which horse. Each client works out the rest from the server's clock, so a friend who joins during a flight sees the same landing.

## Test

The offline tests need only a C++20 compiler. They play whole encounters at every gait and at several server frame rates, along a straight line and along the valley's bends.

```sh
./Tools/Passerby/build.sh
```

With Unreal, build once and run the unit tests and the two-player probe.

```sh
./Tools/verify.sh --cold --slice HorseGame.Passerby --probe "Passerby PasserbyProbe"
```

In the probe, one rider trots past, kicks without slowing down, waits by the landing and gets a pat. The other then rides past the polite tourist and must get a bow and give no kick. Each client also checks how high it saw the other horse's hoof and the tourist go.

To check a late join, kick with one client and join with a second during the lesson.

## Preview

`preview.py` plays one encounter in Blender 5.2. Pass a camera and frame numbers after `--` for stills. The `chase` camera matches the rider's view.

```sh
./Tools/Passerby/build.sh
blender -b Art/RideNaqeeb/Naqeeb-Bay.blend --python-exit-code 1 -P Tools/Passerby/preview.py -- chase 12 36 60
```
