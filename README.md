# DockView

A charging clock for the Pebble Time 2 (`emery`) and Pebble Round 2 (`gabbro`),
in the spirit of iPhone StandBy. Put the watch on its charger and a full-screen clock with the charge
level and time until full opens; take it off and the clock closes.

![DockView with the watch on its side](screenshot-sideways.png)
![DockView with the watch upright](screenshot.png)
![DockView on a Pebble Round 2](screenshot-round.png)

## How it works

- `worker_src/c/dockview_worker.c` is a background worker that watches the
  battery service and calls `worker_launch_app()` when power is connected.
- `src/c/dockview.c` is the clock. It starts the worker, so open DockView once
  by hand after installing it. It closes itself on unplug only if the worker
  opened it.
- Back closes the clock. If the watch is still charging and nobody has moved it
  for a while, `worker_src/c/idle_return.c` opens the clock again.
- Select opens a setting for how long that takes: 1, 2 (the default), 5, 10 or 30
  minutes, or never. The same setting is on the phone, and the last change wins.
- `common/charge_model.c` estimates the time until full, and is built into both.

### Settings on the phone

DockView's settings page in the Pebble phone app has the clock font (Block, Mono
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
remembers the charging speed for every tenth of the battery. The clock shows:

- "Estimating..." until it has a speed to go on, about 10 to 15 minutes into the
  first charge. The level jumps when power is connected, so the first 5 minutes
  aren't timed, and each speed is averaged over at least 5 minutes after that.
  Later charges show an estimate straight away.
- "Over 40 min left" while part of the range ahead has never been measured.
  Batteries slow down as they fill, so the real time is probably longer.
- "About 40 min left" once past charges cover the whole range ahead.

`tests/run.sh` checks the estimate on simulated charges with the computer's C
compiler.

Pebble runs one background worker at a time, so DockView can't share the watch
with another app that uses one.

## Notifications

DockView can't silence notifications while charging. The SDK lets an app read
whether Quiet Time is on, but not turn it on or hold notifications back.

## Status

Checked in the SDK 4.44 `emery` emulator: opens on plug-in, switches to
"Charged" at 100%, closes on unplug, opens again on the next plug-in. Learned
charging speeds survive a restart. The worker did not start again by itself
after an emulator restart until DockView was opened; a real watch may differ.

The Round 2 has only been checked in the SDK 4.44 `gabbro` emulator: every font
in every direction, the settings menu, opening on plug-in and closing on unplug.

Checked on a real Time 2: installing opens the clock, and it turns with the watch.
PebbleOS also shows its own "Charging" pop-up on plug-in, which covers the clock
until you clear it by hand. The emulator's firmware doesn't include the pop-up.
Not checked yet: how close the time until full is over a whole charge.

DockView logs `in_focus=0` when something covers it
and `in_focus=1` when it is visible again (`pebble logs`).

## Build

On x86-64 Linux (glibc 2.38+) with [uv](https://docs.astral.sh/uv/) and Python 3.13:

```sh
./tools/setup.sh
source .venv/bin/activate
pebble build
pebble install --emulator emery     # or: gabbro, or --phone <phone IP address>
pebble emu-battery --emulator emery --percent 60 --charging
```

`tools/setup.sh` installs exact versions checked against SHA-256 hashes. To
change the pinned Python packages, edit `tools/*.in` and run, for each file:

```sh
uv pip compile tools/requirements.in -o tools/requirements.txt \
  --generate-hashes --only-binary :all: --no-binary pyqrcode \
  --python-version 3.13 --python-platform x86_64-manylinux_2_39 \
  --exclude-newer <a date at least 7 days ago>
```
