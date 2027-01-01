# Changelog

## 0.2.4 — 2027-01-01
- Packaged the 25×25 charging dock icon as a native Pebble bitmap so the launcher can draw it without decoding a PNG.

## 0.2.3 — 2026-12-29
- Increased the AppMessage outbox/inbox buffers to 128 bytes and added write error checks in watch-to-phone settings sync.
- Synced non-reset settings back to the phone when a history reset is requested while the background worker is stopped.
- Tracked and cancelled the "Settings saved" banner timer across rapid saves and app exit.
- Checked persistent storage writes in the worker before notifying the watch app of model updates.
- Fixed an overlapping timeout race in phone settings (`showConfiguration`) and guarded `localStorage.setItem`.
- Refreshed modified licence files on incremental local `.pbw` builds, made CI JS tests fail-closed with visible output, and tracked `tools/build-constraints.in`.

## 0.2.2 — 2026-12-28
- Added a pixel-drawn launcher icon for DockView.

## 0.2.1 — 2026-12-28
- Started the background worker and dismissed DockView automatically on the first unplugged phone launch.
- Licensed DockView under GPL-3.0-only and bundled required third-party notices and licences in `.pbw` builds.

## 0.2.0 — 2026-12-28
- Added persistent Light mode to phone settings.
- Relearned charging speeds after three consecutive agreeing outlier stretches and labelled paused charges below 100% as "Plugged in".
- Avoided reopening the settings page over active edits when a prior save is unconfirmed.
- Updated `uv` pin to `0.13.17` and made `tools/setup.sh` safe to re-run after partial failures.

## 0.1.1 — 2026-12-28
- Improved charging-time estimates, launch races, and settings sync.
- Added GitHub Actions workflow to build and upload downloadable `.pbw` artifacts for Time 2 (`emery`) and Round 2 (`gabbro`).

## 0.1.0 — 2026-12-28
- Initial release of DockView for Pebble Time 2 (`emery`) and Pebble Round 2 (`gabbro`).
