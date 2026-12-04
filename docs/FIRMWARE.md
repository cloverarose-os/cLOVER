# Firmware

Arduino sketch for the ESP32-S3 in `firmware/cLOVER/` (`cLOVER.ino` plus `pages.h`, which holds the served pages, and the icon and logo headers). Version 0.9.0 is the release build. It serves the app, drives the motor, homes on the hall sensor and updates itself over Wi-Fi.

## What you need

* Arduino CLI (or the Arduino IDE 2.x) with the `esp32:esp32` core, version 3.x or 4.x
* Library: WebSockets by Markus Sattler (2.7 or later)
* A USB-C cable to the board's native USB port, once

## Build

The sketch folder contains `partitions.csv`, which lays out the 16 MB flash as two 6.25 MB app slots (for over the air updates) plus a 3.4 MB file system. The FQBN below selects it.

```
arduino-cli compile \
  --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=custom \
  --output-dir build \
  cLOVER
```

A full build takes 5 to 10 minutes the first time, about 2 minutes after that.

## First flash (USB)

1. Clear the machine. The board homes as soon as it boots, which moves the rod.
2. Connect USB. Hold BOOT, tap RST, release BOOT. The board shows up as a serial port.
3. `arduino-cli upload --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=custom -p <port> --input-dir build cLOVER`
4. Tap RST. Disconnect USB once it is running; the board is powered from the buck.

## Joining your Wi-Fi

On first boot (or whenever it cannot join its saved network within 20 seconds) the board starts its own hotspot:

* Network name: `cLOVER setup` (open, no password)
* Open it on your phone; the setup page appears by itself (if it does not, browse to `http://192.168.4.1/`).
* Pick your home network, type the password, save. The board restarts and joins it.

From then on it answers at `http://clover.local/`. If your phone cannot resolve `.local` names (some Android versions cannot), find the address in your router's client list or on the setup page, and bookmark it. The setup hotspot comes back on the next power up if the saved network is not there, and the developer page has a "forget Wi-Fi" button that clears the saved network and restarts.

Nothing about your network is stored anywhere but in the board's own flash.

## Updating over Wi-Fi

From the folder with the new `build/cLOVER.ino.bin`:

```
curl -F "fw=@build/cLOVER.ino.bin" http://clover.local/update
```

It replies `update ok, restarting` and homes on the way back up. Clear the machine first.

## Pages and API

| URL | What |
|---|---|
| `/` | the app (Ride, Light, Music tabs) |
| `/dev` | developer page: speed, acceleration, stroke, jog, zero, flip, hall light, mic meter, LED wheel, forget Wi-Fi |
| `/api/state` | JSON of everything |
| `ws://<board>:81/` | live state at 20 Hz, and the command channel the app uses |
| `/update` | OTA endpoint (POST a `.bin` as form field `fw`) |

Commands over the socket (plain text): `run`, `stop` (soft, a second `stop` is immediate), `halt`, `off`, `home`, `set a=<accel> d=<depth mm>`, `led m=<mode> r= g= b= s= v=`, `music on` / `music off`, `mset ... src=<0|1>` (music source: 0 machine mic, 1 phone), `mfeed l=<0..100> b=<0|1> t=<bpm>` (beat and loudness from the phone, about 20 times a second; the board decays the beat envelope itself and treats 1.5 s of silence as the phone having stopped), `track on` / `track off` / `track p=<mm>` (Duet: position targets from the app, up to about 15 a second; the carriage follows them with the current Pace as its acceleration and holds still if no target arrives for 1.5 s; `track off` or STOP eases it home).

## How homing works

Zero is the edge where the hall sensor releases, found moving forward at 3 mm/s, debounced over 8 steps. It is the same edge every time, so hysteresis does not shift it. On boot the firmware walks back until the sensor comes on, backs into the zone, checks the sensor holds, then creeps forward to the edge. Travel is limited to 223.5 mm from there.

While running, once the count is past 1.5 mm the sensor must be off. If it reads on, the belt has slipped backward: the count is pulled back 0.5 mm, once per move, until it agrees again. The counters `slip_fixes` and `slip_mm` on the developer page tell you whether that is happening.

## Constants you might tune

In the sketch, near the top: `SPEED_MAX` 1200, `ACCEL_MAX` 20000, `ACCEL_MIN` 50, `TRAVEL_MM` 223.5, `STEPS_PER_MM` 26.667 (1600 pulses per rev on a 30T GT2 pulley), `IDLE_OFF_MS` 600000 (10 minutes), `HOME_CHECK_MM` 1.5, `SLIP_NUDGE_MM` 0.5, `HALL_DEBOUNCE_STEPS` 8. If you change the pulley or the driver's microstep setting, change `STEPS_PER_MM` to match.

## Pins

STEP 39, DIR 40, EN 41 (high = disabled), HALL 7, onboard RGB LED, I2S mic SCK 4, WS 5, SD 6. GPIO 35, 36 and 37 are used by the PSRAM; do not reuse them.
