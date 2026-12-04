# cLOVER

cLOVER is a 3D printed, belt driven linear reciprocating machine. A NEMA 23 stepper drives a 20 x 20 V slot extrusion back and forth through a GT2 belt, and an ESP32-S3 runs it. There is no cloud service and no account. The board serves its own control app on your home Wi-Fi, so any phone or computer on the same network can open it at `http://clover.local/`.

It can run on its own (you set depth and pace), follow the beat of music your phone hears, or follow a funscript while a video plays, the same format other script players use.

Designed and built by Chloe Rose. Hardware files and documentation are CC BY 4.0; firmware and software are MIT. The details are in [docs/LICENSE.md](docs/LICENSE.md).

It's free to build, change and share. If it's been useful and you'd like to chip in, Chloe's Cash App is [$CrimsonInClover](https://cash.app/$CrimsonInClover). Paying nothing is fine.

> Read the safety section in [docs/README.md](docs/README.md#safety-read-this-first) before you power one on. It moves at over a metre a second, homes itself every time it boots, and runs from a mains power supply.

## The parts of the project

A working cLOVER takes four things: printed parts, bought hardware, wiring, and software. Each has its own guide.

| Part | Start here | Files |
|---|---|---|
| Printing | [docs/PRINTING.md](docs/PRINTING.md) | [`stl/`](stl/), [`orca/`](orca/), [`step/`](step/) |
| Hardware and assembly | [docs/BOM.md](docs/BOM.md), [docs/FASTENERS.md](docs/FASTENERS.md), [docs/ASSEMBLY.md](docs/ASSEMBLY.md) | |
| Wiring | [docs/WIRING.md](docs/WIRING.md) | [`docs/wiring_rev5.png`](docs/wiring_rev5.png) |
| Firmware | [docs/FIRMWARE.md](docs/FIRMWARE.md) | [`firmware/`](firmware/) |
| Using it | [docs/APP.md](docs/APP.md) | [`chrome/`](chrome/), [`app/`](app/) |

The overview with specifications and the build order is [docs/README.md](docs/README.md).

## Software at a glance

**The board's own page** at `http://clover.local/` has four tabs. Ride, Light and Music are the machine's own controls. Scene plays videos with scripts. Settings sit behind the round account icon at the top right: the owner lock, machine limits, firmware updates, Wi-Fi and factory reset.

**The Chrome extension** in [`chrome/`](chrome/) adds Scene on a computer (Chrome or Edge). It browses the free scripts on EroScripts and plays the video while the machine follows. The board offers it as a one file installer on the Scene tab, so most people never need to come here for it.

**The Android app** in [`app/`](app/) is a small shell around the same page. It exists because a browser won't let a page on a plain `http://` address use the microphone, and Music needs one.

Music isn't available on iPhone, and Scene isn't either. Ride and Light work in any browser.

## Updating

Open the machine's page, tap the account icon, and choose **Check for updates**. When this repository has a newer firmware, the page downloads it and sends it to the machine. A new firmware runs on trial for 20 seconds and the machine goes back to the version it had if the new one fails to start. Pages also check on their own every 12 hours and put a green dot on the account icon when something is new.

Without internet on that phone or computer, use **Update from a file** in the same menu and pick the `.bin` from [`firmware/`](firmware/).

## For the maintainer

After copying new files in, run `python tools/publish.py`. It rewrites `version.json` from the files themselves: the firmware version from the sketch, the extension's from its manifest, and the app's from the newest APK. Commit and push. Machines that check after that are offered the update. A push that leaves `version.json` unchanged is never offered.

## Supporting the project

Cash App: [$CrimsonInClover](https://cash.app/$CrimsonInClover), or scan the code.

<img src="docs/img/cashapp.png" alt="Cash App code for $CrimsonInClover" width="220">
