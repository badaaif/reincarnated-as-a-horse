# Trail menu

After the normal cold build, run `./Tools/TrailMenu/play.sh` from the repository root. Play starts a solo ride. Join Friends accepts a trusted server's IPv4 address, optionally followed by a port such as `127.0.0.1:7777`. Type or paste an address, use Backspace to correct it or Delete to clear it, then press Enter. Existing direct client launches skip the title.

Use the mouse or Up, Down and Enter. Escape opens the session menu, returns from a submenu or resumes riding. The simulation continues. Friends lists riders in the session. Settings changes local shadow quality and VSync. Leave Game returns to the title.

With the HorseStyles feature enabled, the first Play or Connect on a machine opens the [Rebirth Office](../HorseStyles/README.md) before riding. Stamping a look continues. Escape in the office returns to the menu. Reincarnate on the title and session menus opens the office at any time; from the session menu, closing it resumes riding.

## Verification

Run `./Tools/test-unit.sh HorseGame.TrailMenu` for address validation. Run `./Tools/TrailMenu/play.sh -TrailMenuReview` to capture the title, session, controls and settings screens and, with HorseStyles, the Rebirth Office before and after a surprise, then exit. Inspect the captures under Saved/Screenshots.

To check keyboard input and travel, start a fresh loopback server in one terminal and run the probe from another.

```sh
PORT=19846 MAP=/Game/Features/PineValley/PineTrail ./Tools/server.sh run
./Tools/TrailMenu/play.sh -TrailMenuJoinProbe -stdout -FullStdOutLogOutput
```

Expect `TrailMenuJoinProbe PASS` after the client joins, opens Escape, leaves and returns to the title. Stop the test server after the run.

Anton is distributed with its SIL Open Font License in Content/Features/TrailMenu. The source checkout loads the TTF directly.
