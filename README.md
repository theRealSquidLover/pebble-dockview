# DockView

A charging clock for the Pebble Time 2 (`emery`), in the spirit of iPhone
StandBy. Put the watch on its charger and a full-screen clock with the charge
level opens; take it off and the clock closes.

![DockView while charging](screenshot.png)

## How it works

- `worker_src/c/dockview_worker.c` is a background worker that watches the
  battery service and calls `worker_launch_app()` when power is connected.
- `src/c/dockview.c` is the clock. It starts the worker, so open DockView once
  by hand after installing it. It closes itself on unplug only if the worker
  opened it.
- Back closes the clock, and it stays closed until the next time you dock.

Pebble runs one background worker at a time, so DockView can't share the watch
with another app that uses one.

## Status

Checked in the SDK 4.44 `emery` emulator: opens on plug-in, switches to
"Charged" at 100%, closes on unplug, opens again on the next plug-in.

Not checked, because it needs a real watch: PebbleOS shows its own "Charging"
pop-up on plug-in, and the emulator's firmware doesn't include it. It may cover
the clock until dismissed. DockView logs `in_focus=0` when something covers it
and `in_focus=1` when it is visible again (`pebble logs`).

## Build

On x86-64 Linux (glibc 2.38+) with [uv](https://docs.astral.sh/uv/) and Python 3.13:

```sh
./tools/setup.sh
source .venv/bin/activate
pebble build
pebble install --emulator emery     # or: --phone <phone IP address>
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
