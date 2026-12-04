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

From the machine itself: open its page, tap the account icon and choose **Check for updates**. If a newer firmware is listed here, cLOVER downloads it from this repository and installs it. Without internet on that phone or computer, use **Update from a file** and pick the `.bin` from `firmware/`. A new firmware is on trial for 20 seconds; if it fails to start, cLOVER goes back to the version it had.

## Publishing a new version (for the maintainer)

Copy the new files in, then run `python tools/publish.py`. It rewrites `version.json` from the files (firmware version from the sketch, extension from its manifest, app from the newest APK). Commit and push: every cLOVER that checks after that is offered the update. A push that leaves `version.json` unchanged is never offered.
