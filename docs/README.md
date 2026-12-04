# cLOVER

A 3D printed, belt driven linear reciprocating machine. A 20 x 20 V slot extrusion rides on six V wheels inside a printed head, a NEMA 23 stepper drives it through a GT2 belt loop, and an ESP32-S3 runs it from a web app on your phone or computer. Stroke, pace and lighting are set live; the machine homes itself on a hall sensor at power up and corrects for belt slip while it runs. It can also follow music or a funscript.

Designed and built by Chloe Rose. Open hardware: hardware files and documentation are CC BY 4.0, firmware and app are MIT. If it is useful to you and you feel like it, you can chip in on Cash App at [$CrimsonInClover](https://cash.app/$CrimsonInClover). Paying nothing is fine.

## What it does

* Stroke up to 223 mm (8.8 in), set live from the app, in millimetres or inches
* Pace from a slow crawl to about three full strokes a second, on a log scale slider so every nudge feels the same
* Soft stop that ramps down and parks at home; Pace at zero holds in place
* Self homing on a hall sensor every power up, slip correction in 0.5 mm nudges while running
* Idle timeout: the driver switches off after 10 minutes of no motion
* RGB status light under the clover on the lid, with solid, breathe, pulse, heart, rainbow and candle modes and a colour wheel
* Music mode driven by your phone's microphone (see the app guide)
* Scene: plays a video while the machine follows its funscript, with a browser extension on a computer
* TCode input for other script players such as MultiFunPlayer
* An optional owner lock, firmware updates from this repository, and automatic fallback to the previous firmware if an update fails
* Installable web app served by the machine itself; no cloud, no account

## Safety, read this first

* This machine pushes and pulls with up to about 70 N (15 lbf) at the tool and moves at over a metre a second. Keep hands, hair and cables out of the head while it is powered.
* It homes on every power up. The carriage moves as soon as the board boots and again after any firmware update. Clear the machine before you switch it on or flash it.
* Run it only with both side covers on.
* Use it on a firm surface. The splayed base resists rocking; the four front holes in the base are there if you want to bolt it down.
* The power supply runs on mains voltage. Keep it in its printed enclosure, closed. If you are not comfortable wiring a mains plug, have someone who is do that part.
* A fuse in the 36 V lead between the supply and the rocker switch is a good idea. Where it goes is marked on the wiring diagram.
* The rocker switch on the rear panel is the power switch. The STOP button in the app ramps the motion down; the switch cuts power.
* The 3.5 in tool disc is a flat mount for suction cup based attachments only. Nothing sharp, nothing rigid that can jam.

## Specifications

| | |
|---|---|
| Stroke | 0 to 223.5 mm |
| Speed cap | 1200 mm/s standard, adjustable up to 2000 mm/s (machine limits) |
| Acceleration | 50 to 20 000 mm/s² on the Pace slider; adjustable up to 60 000 mm/s² |
| Drive | NEMA 23, 1.9 N m, GT2 30T pulley, 6 mm GT2 belt, 1600 pulses/rev (26.667 steps/mm) |
| Rail | 20 x 20 V slot extrusion, 422 mm, on six 24 mm POM V wheels |
| Controller | ESP32-S3 DevKitC N16R8, DM542TE driver |
| Power | Mean Well LRS-350-36 (36 V), 5 V 8 A buck for the board |
| Homing | KY-003 hall module and a magnet under the belt clamp |
| Weight | about 7 kg printed and assembled |
| Printed material | PETG for everything structural, TPU for the straps and mic boot, about 4 kg in total (3.8 kg of it black) |

## What is in this repository

```
stl/        print files, already oriented for the bed
step/       STEP files of every part (head, base, accessories) plus two assembly STEPs
orca/       an Orca Slicer project with all 12 plates for a 270 mm bed
firmware/   the Arduino sketch and a built .bin ready to flash
chrome/     the browser extension that adds Scene on a computer, and its Windows installer
app/        the Android app: source and APK
docs/       this file, BOM.md, FASTENERS.md, PRINTING.md, ASSEMBLY.md, WIRING.md, FIRMWARE.md, APP.md, the wiring diagram
tools/      publish.py, which keeps version.json in step with the files
```

## Build order

1. Read `PRINTING.md`, print the plates. Start with the small plate of accent parts and a knuckle nut and knob to check your thread fit before the long prints.
2. Buy the hardware in `BOM.md` and the screws in `FASTENERS.md`.
3. Assemble the base, then the head, following `ASSEMBLY.md`.
4. Wire it following `WIRING.md` and the diagram. Set the driver DIP switches and the supply voltage before anything is connected.
5. Flash the firmware over USB once (`FIRMWARE.md`), join it to your Wi-Fi from the setup hotspot, and open `http://clover.local/` on your phone.
6. Home it, run it slowly, then tune the belt and the pushers (`ASSEMBLY.md`, last section).

## Two details worth knowing

The hall sensor sits on a stand that is the size and shape of a 20 mm printer calibration cube. That is not a coincidence. The first one was an actual calibration cube left over from tuning the printer, glued in place because it happened to be exactly the right height. A calibration cube became part of the machine's calibration. The printed stand keeps the shape.

The tool disc has no bolt pattern on purpose. Suction cup attachments hold on a flat disc. A dab of silicone in the centre hole before the bolt goes in seals it so the cup does not lose air through the bolt.
