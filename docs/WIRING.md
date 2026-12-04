# Wiring, rev 5

Diagram: `wiring_rev5.png` (also `wiring_rev5.svg`). This text is the same information as a checklist.

The ESP32-S3 drives the DM542TE's optocoupled inputs directly at 3.3 V. The driver's manual asks for 5 V signals, and this works reliably on the original machine at full speed with no missed steps. If your driver ever misses steps, a 74AHCT125 buffer between the board and the driver (with its OE pins tied firmly to ground) is the fix; it is not part of this build. There is no level shifter anywhere in rev 5.

Pin names below are as printed on the boards.

## Mains and 36 V

| From | To | Note |
|---|---|---|
| AC cord L, N, earth | LRS-350-36 L, N, FG | Inside the PSU enclosure. Earth to FG. |
| LRS-350-36 +V | rocker switch + in | 18 AWG. A fuse in this lead is recommended. |
| LRS-350-36 -V | rocker switch - in | |
| rocker + out | DM542TE VDC+ and buck IN+ | Both legs of the 36 V go through the DPST switch. |
| rocker - out | DM542TE GND and buck IN- | |

Set the supply's trim pot to 36.0 V before connecting anything else. The buck's input wire colours are printed on its label; meter its output at 5.0 V before the board is connected.

## Board power

| From | To |
|---|---|
| buck OUT+ (yellow) | ESP32 5V |
| buck OUT- (black) | ESP32 G (USB end) |

USB is for the first flash only. Updates go over Wi-Fi.

## Driver signals

| ESP32 pin | DM542TE | Function |
|---|---|---|
| 39 | PUL+ | step |
| 40 | DIR+ | direction |
| 41 | ENA+ | enable, high = motor disabled |
| G (antenna end) | PUL-, DIR-, ENA- | all three to board ground |

## Motor

| DM542TE | Motor lead (23HS30) |
|---|---|
| A+ | black |
| A- | green |
| B+ | red |
| B- | blue |

If yours runs the wrong way the first time, swap A+ and A-. There is also a Flip direction toggle on the developer page.

## Hall sensor (KY-003)

| Module | To |
|---|---|
| + | 5 V |
| - | board G |
| S | ESP32 pin 7, with a 22 kΩ resistor from S to ground |

The module's own pull up and the 22 kΩ form a divider so S swings between about 3 V (no magnet) and near 0 V (magnet). Never connect S straight to the board without the resistor.

## Microphone (INMP441, optional)

| Module | To |
|---|---|
| VDD | 3V3 |
| SCK | 4 |
| WS | 5 |
| SD | 6 |
| GND and L/R | G |

No function in the current firmware; it shows a level meter on the developer page. Reserved for future voice control.

## DM542TE DIP switches, as used

| Switch | Setting | Meaning |
|---|---|---|
| SW1 off, SW2 on, SW3 on | 3.8 A peak (2.7 A RMS) | Start at 2.0 A if the motor runs hot; raise only if it skips. |
| SW4 | off | half current at standstill |
| SW5 off, SW6 off, SW7 on, SW8 on | 1600 pulses/rev | the firmware assumes this |

## Routing

Motor leads and the hall lead both leave the head through the Ø13 exit in the rear wall, run down the arm in split loom under the TPU straps, with a slack loop at each knuckle, and enter the bay through the rear panel's Ø12 hole. Zip tie to the floor anchors. Keep the 36 V run and the signal wires in separate bundles where you can.
