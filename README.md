# DockView

A charging clock for the Pebble Time 2 (`emery`) and Pebble Round 2 (`gabbro`),
in the spirit of iPhone StandBy. Put the watch on its charger and a full-screen clock with the charge
level and time until full opens; take it off and the clock closes.

<p align="center">
  <img align="middle" src="screenshot-sideways.png" alt="Time 2 sideways at 85% with about 35 minutes left">
  <img align="middle" src="screenshot.png" alt="Time 2 upright at 85% with about 35 minutes left">
  <img align="middle" src="screenshot-round.png" alt="Round 2 at 61% while DockView learns its charging speed">
</p>

*DockView 0.1.1 on the Time 2 and Round 2 emulators, using sample charging data.*

## How it works

- `worker_src/c/dockview_worker.c` is a background worker that watches the
  battery service and calls `worker_launch_app()` when power is connected.
- On the first launch from the phone, DockView starts its worker and closes
  once the worker is running if the watch is unplugged. Allow the worker if
  prompted. If it cannot start, the clock stays open to show “Auto-start off”.
- PebbleOS reports installs as phone launches. DockView remembers its first
  run, so later phone launches and launches from the watch stay open. If
  installed on the charger, the clock stays visible. On unplug, the clock
  closes only if the worker opened it.
- Back closes the clock. If the watch is still charging and nobody has moved it
  for a while, `worker_src/c/idle_return.c` opens the clock again.
  The phone sets how long that takes: 1, 2 (the default), 5, 10 or 30 minutes, or
  never.
- `common/charge_model.c` estimates the time until full, and is built into both.

### Settings on the phone

In the Pebble app, open DockView settings, turn on **Light mode** under
**Watch display**, then tap **Save**. The clock uses black digits on white
with dark green charging details. The watch remembers the choice across
charging sessions. Turn it off to restore the default dark display.
Both modes use the watch’s existing backlight settings.

The watch shows “Auto-start off” if its worker isn't running after startup.
Reopen DockView and allow the worker if prompted. Phone settings also report
worker status when connected. If the watch takes longer than 1.5 seconds to
reply, the page warns that it is showing cached choices. Saving sends only
changed fields. If readback cannot confirm a save, reopen with DockView running
and check the values before retrying.


DockView's settings page in the Pebble phone app has the display mode, clock font (Block, Mono
or Serif) and the return time. `src/js/pebble-js-app.js` builds the page and
loads nothing from the internet. The settings live on the watch; the phone asks
for them before showing the page.

The font applies to the time in both layouts. The smaller lines stay in Pebble's
own narrow font, because the others are too wide to fit at a readable size. See
[resources/fonts](resources/fonts/README.md) for sources and licences.

### Turning with the watch

The clock turns so that it reads upright however the watch is docked, and with
larger digits when a Time 2 is on its side. `src/c/orientation.c` works
out which edge is up from gravity. Lying flat gives no direction, so the clock
keeps the way it was last turned.

Pebble has no sideways drawing for apps, so `src/c/rotated.c` draws the scene
normally, copies it out of the frame buffer and writes it back turned.

The Round 2 has one layout for every direction, with the time across the middle
where the screen is widest.

### Coming back while charging

Workers can't see button presses, touches or which app is open, so the only
"input" DockView can go by is movement of the watch, and closing the clock
itself. That means:

- A press or tap too light to nudge the watch doesn't count, so the clock can
  open over another app you are using on the charger.
- A dock that keeps getting bumped, such as on a shaky desk, delays the return.

`MOVEMENT` in that file sets how sensitive it is.

### Time until full

PebbleOS only tells apps the percentage, so the worker times each rise and
remembers the charging speed for every tenth of the battery. DockView displays “Learning…” until it has measured
every remaining 10% band. A short top-up can only predict the end of a charge.
Once the remaining bands are known, the clock shows an approximate time.
The worker ignores the first five minutes and times stretches of at least five
minutes. A one-minute timer checks for clock jumps while charging. A gap over
90 seconds or a backwards jump restarts the current measurement.
A measurement more than four times faster or slower than the learned speed is
ignored, unless three in a row agree; then they replace it.

To start over, open DockView, check “Clear learned charging times” in phone
settings, save and confirm. This keeps your font and reopen interval.
The worker must be running to complete the reset.

Run `tests/run.sh` for the C regression suite and phone tests (using an
existing macOS JavaScript runtime or Node). The script reports skipped JS tests.
These tests do not replace a device build.

Pebble runs one background worker at a time, so DockView can't share the watch
with another app that uses one.

## Notifications

DockView can't silence notifications while charging. The SDK lets an app read
whether Quiet Time is on, but not turn it on or hold notifications back.

## Status

The device and emulator observations below predate 0.1.1. Retest both platforms before release.

Checked in the SDK 4.44 `emery` emulator: opens on plug-in, switches to
"Charged" at 100%, closes on unplug, opens again on the next plug-in. Learned
charging speeds survive a restart. The worker did not start again by itself
after an emulator restart until DockView was opened; a real watch may differ.

The Round 2 has only been checked in the SDK 4.44 `gabbro` emulator: every font
in every direction, the phone settings page, opening on plug-in and closing on unplug.

Checked on a real Time 2: installing opens the clock, and it turns with the watch.
PebbleOS also shows its own "Charging" pop-up on plug-in, which covers the clock
until you clear it by hand. The emulator's firmware doesn't include the pop-up.
Not checked yet: how close the time until full is over a whole charge.

DockView logs `in_focus=0` when something covers it
and `in_focus=1` when it is visible again (`pebble logs`).

## Install from GitHub

Open [Build DockView PBW](https://github.com/theRealSquidLover/pebble-dockview/actions/workflows/build-pbw.yml)
while signed into GitHub and select a successful **main** run. Download the
DockView PBW under Artifacts and open it on your phone with the Pebble app
while the watch is connected. Allow the worker if prompted. If the phone
doesn’t start DockView automatically, open it once on the watch.

Each push to main and each pull request targeting main builds one file for
both watches. PR artifacts are test builds. Artifacts expire after 15 days.
Use **Run workflow** on main to generate another copy. The job summary also
lists the SHA-256 checksum.

## Appstore release checklist

The [Pebble Appstore submission rules](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/)
require a previously unused version for every release and the same UUID
for all updates to DockView. Each version component must be a number from
0 to 255.

DockView follows these steps for every PR that changes the shipped app,
even a single icon or a small bug fix. Documentation-only PRs are exempt.

1. Bump the top-level `version` in [package.json](package.json). Use
   `major.minor.patch` and increment at least the patch for small changes
   (for example, `0.2.3` to `0.2.4`). Keep `pebble.uuid` unchanged.
2. Record the change under the matching version in [CHANGELOG.md](CHANGELOG.md).
   Recheck the version against `main` before merging in case another PR used it.
3. Before uploading, confirm the version is unused in the Pebble Developer
   Dashboard. If already taken, bump it again and update the changelog.
4. Use the verified PBW from the successful **main** build for that commit,
   or run `pebble clean`, `pebble build` and `python3 tools/verify_pbw.py`
   in the [build environment](#build). Check that `versionLabel` in the
   PBW’s `appinfo.json` matches the intended version. Renaming a PBW leaves
   its embedded version unchanged.

## Build

On x86-64 Linux (glibc 2.38+) with [uv](https://docs.astral.sh/uv/) 0.13.17 and Python 3.13.18 already installed:

```sh
./tools/setup.sh
source .venv/bin/activate
pebble build
pebble install --emulator emery     # or: gabbro, or --phone <phone IP address>
pebble emu-battery --emulator emery --percent 60 --charging
```

`tools/setup.sh` installs exact versions checked against SHA-256 hashes. It
replaces `.venv`, and can be run again if it fails partway. To
change the pinned Python packages, edit `tools/*.in` (`requirements.in`,
`sdk-requirements.in`, or `build-constraints.in`) and run, for each file:

```sh
uv pip compile tools/requirements.in -o tools/requirements.txt \
  --generate-hashes --only-binary :all: --no-binary pyqrcode \
  --python-version 3.13.18 --python-platform x86_64-manylinux_2_39 \
  --exclude-newer <a date at least 7 days ago>
```

## Licence

DockView is free software: you can redistribute it and change it under the
terms of the [GNU General Public License, version 3](LICENSE) only. It comes
with no warranty.

The fonts and the build script keep their own licences. [NOTICE.md](NOTICE.md)
lists them and credits their authors. Every `.pbw` contains these files.
