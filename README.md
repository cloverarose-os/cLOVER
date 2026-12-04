# cLOVER

A 3D printed, belt driven linear machine with an ESP32-S3 brain. It is controlled from a web app the machine serves itself, with an Android app and a Chrome extension for the parts a browser can't do alone.

Designed and built by Chloe Rose. Hardware files and documentation are CC BY 4.0; firmware and app are MIT (see `docs/LICENSE.md`).

The full guide starts at [docs/README.md](docs/README.md). Read the safety section there before you power it on.

## What is where

| Folder | What it holds |
|---|---|
| `firmware/` | The board's sketch (`cLOVER/`) and a ready to flash `.bin` |
| `chrome/` | The browser extension (`cLOVER extension/`) and a one file Windows installer |
| `app/` | The Android app: source and a signed `.apk` |
| `docs/` | Build guide, bill of materials, wiring, printing, firmware and app notes |
| `stl/`, `step/`, `orca/` | Print files, CAD and the sliced plate project |
| `version.json` | The current firmware and app versions (cLOVER checks it for updates) |

## Updating

The quickest way is from the machine itself: open its page, tap the account icon, choose **Update from a file** and pick the `.bin` from `firmware/`. A new firmware is on trial for 20 seconds; if it fails to start, cLOVER goes back to the version it had.
