# Firmware

The Arduino sketch for the ESP32-S3 is in [`firmware/cLOVER/`](../firmware/cLOVER/). It serves the app, drives the motor, homes on the hall sensor, and updates itself over Wi-Fi. A built file ready to flash sits next to it in [`firmware/`](../firmware/).

| File | What it is |
|---|---|
| `cLOVER.ino` | the sketch |
| `pages.h` | the pages the board serves (the app page is also kept as `page_app.html` for editing) |
| `ext_dl.h` | the browser extension and its Windows installer, stored as bytes so the board can hand them out |
| `icons.h`, `logo.h` | app icons and the clover logo |
| `partitions.csv` | the flash layout: two 6.25 MB app slots, so an update always has the previous version to fall back to |

## Building it

You need Arduino CLI (or the Arduino IDE 2.x) with the `esp32:esp32` core 3.x or 4.x, and the WebSockets library by Markus Sattler, 2.7 or later.

```
arduino-cli compile \
  --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=custom \
  --build-property compiler.cpp.extra_flags=-DWEBSOCKETS_SERVER_CLIENT_MAX=12 \
  --output-dir build \
  cLOVER
```

The extra flag lets twelve pages connect at once instead of the library's five. The first build takes 5 to 10 minutes, later ones about 2.

If you change the extension, rebuild `ext_dl.h` from it before building the firmware, or the board will keep handing out the old one.

## First flash, over USB

You only do this once.

1. Clear the machine. The board homes as soon as it boots, which moves the rod.
2. Connect USB to the board's native USB port. Hold BOOT, tap RST, release BOOT.
3. `arduino-cli upload --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=custom -p <port> --input-dir build cLOVER`
4. Tap RST. Unplug USB once it is running; the board is powered from the buck converter.

## Joining your Wi-Fi

On first boot, or whenever it can't join its saved network, the board starts its own open hotspot called `cLOVER setup`. Join it on your phone and the setup page opens by itself (if it doesn't, go to `http://192.168.4.1/`). Pick your network, type the password and save. The board restarts and joins it, and answers at `http://clover.local/` from then on.

While it sits in setup mode with nobody joined to the hotspot, it tries the saved network again every minute, so a router that was only restarting doesn't strand it.

Nothing about your network leaves the board.

## Updating

The easy way is from the app: account icon, Check for updates. Other ways:

* Account icon, Update from a file, and pick a `.bin`.
* From a computer: `curl -F "fw=@build/cLOVER.ino.bin" http://clover.local/update`. If the owner lock is on, open "Allow a firmware update" in the account menu first, or send the session key in an `X-Clover-Key` header.

Updates are refused while the machine is moving. A new firmware starts on trial: it has to run for 20 seconds with its network up before the board keeps it. If it crashes or hangs first, the board starts the previous version again. "Go back to the previous version" in the account menu does the same on request.

The machine homes after every update. Clear it first.

## How homing works

Zero is the edge where the hall sensor turns off, found moving forward at 3 mm/s and debounced over 8 steps. Using the same edge every time keeps the sensor's hysteresis out of the reading. On boot the firmware waits 1.5 seconds for the driver to wake. If the sensor is already on (the carriage is fully retracted), it first walks forward until the sensor clears. Then it walks back until the sensor turns on, checks that it holds, and creeps forward to the edge. Travel is limited to 223.5 mm from there.

While running, the sensor must be off once the count is past 1.5 mm. If it reads on, the belt has slipped backward, and the count is pulled back 0.5 mm per move until the two agree. Each time the carriage comes to rest at home the firmware also looks for the sensor edge just behind zero. If it isn't within 2 mm, the count has drifted, and the machine homes again. `slip_fixes`, `edge_mm` and `drift_events` in `/api/state` show how often that happens.

## Safety layers in the firmware

* A script or TCode target can never go past the deep end of the depth range set on the board, and the follower slows in time so it can't carry speed past it either.
* If targets stop arriving for 1.5 s, the carriage eases to rest instead of braking hard.
* The first TCode move after a silence is limited to 150 mm/s, and later moves to 1000 mm/s, so a player that jumps doesn't slam the carriage.
* Ride and Music stop gently when no controller has been seen for 10 seconds (can be turned off).
* Targets that aren't numbers are refused.
* The driver switches off after 10 minutes without motion.

## Pages and API

| Address | What |
|---|---|
| `/` | the app |
| `/dev` | the developer page |
| `/api/state` | everything as JSON |
| `ws://<board>:81/` | live state about 25 times a second, and the command channel |
| `/cmd?q=<command>` | the same commands over plain HTTP |
| `/update` | firmware upload (POST, form field `fw`) |
| `/rollback` | go back to the previous firmware (POST) |
| `/factory` | factory reset (POST) |
| `/auth/state`, `/auth/login`, `/auth/set`, `/auth/off` | the owner lock |
| `/clover-extension.cmd`, `/clover-extension.zip` | the browser extension |
| UDP or TCP port 8000 | TCode, when Other players is on (axis L0: 0 is home, 9999 is Max depth) |

While the owner lock is on, everything that changes something needs the session key, either in an `X-Clover-Key` header, a `k=` argument, or `auth <key>` sent once on the socket. `stop` and `halt` always work. Requests carrying another website's Origin are refused.

Socket and `/cmd` commands, as plain text:

| Command | What it does |
|---|---|
| `run`, `stop`, `halt`, `off`, `home` | start, ease to a stop (a second `stop` stops at once), stop at once, driver off, home |
| `set a=<accel> d=<depth mm>` | Ride's pace and depth |
| `led m=<mode> r= g= b= s= v=` | the light |
| `music on`, `music off`, `mset ...`, `mfeed l= b= t=` | Music, its settings, and the beat and loudness the phone sends about 20 times a second |
| `track on`, `track off`, `track t=<mm,...> dt=<ms>` | the script follower: a short path of positions spaced `dt` apart, refreshed about ten times a second |
| `dset dh=<mm>` | Max depth for scripts and TCode (the shallow end is always home) |
| `tcode on`, `tcode off`, `inv=1` | Other players, and swapping their ends |
| `guard on`, `guard off` | stop when no controller is connected |
| `lim v=<mm/s> a=<mm/s²>` | machine limits (standard 1200 and 20000, up to 2000 and 60000) |
| `updwin` | open the 5 minute update window |

## Constants you might change

Near the top of the sketch: `TRAVEL_MM` 223.5, `STEPS_PER_MM` 26.667 (1600 pulses per revolution on a 30 tooth GT2 pulley), `IDLE_OFF_MS` 10 minutes, `HOME_CHECK_MM` 1.5, `SLIP_NUDGE_MM` 0.5, `HALL_DEBOUNCE_STEPS` 8, and `LIM_V_TOP` and `LIM_A_TOP`, the most the machine limits can be raised to. If you change the pulley or the driver's microstep setting, change `STEPS_PER_MM` to match.

## Pins

STEP 39, DIR 40, EN 41 (high turns the driver off), hall sensor 7, the board's own RGB LED, I2S microphone SCK 4, WS 5, SD 6. GPIO 35, 36 and 37 belong to the PSRAM; don't reuse them.
