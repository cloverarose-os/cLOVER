# Bill of materials

Quantities are for one machine. Where a specific product was used it is named so you can match it; equivalents work if the dimensions match. No links on purpose; search the part name.

## Motion

| Qty | Part | Notes |
|---|---|---|
| 1 | NEMA 23 stepper, 1.9 N m, 8 mm D shaft, 56.4 mm flange (STEPPERONLINE 23HS30 type) | Body about 76 mm long. Leads exit the side of the body; mount it with the leads facing the rear. |
| 1 | DM542TE stepper driver (or DM542T) | 24 to 50 V, up to 4.2 A peak. The TE has anti resonance and auto idle current. |
| 1 | GT2 pulley, 30 teeth, 8 mm bore, for 6 mm belt | Two grub screws onto the D flat. |
| 1 | GT2 open belt, 6 mm wide | About 900 mm; the clamp grips both ends on its teeth. 1.38 mm thick standard belt. |
| 1 | 20 x 20 V slot aluminium extrusion, 422 mm | Flat faces 19.8 wide, V faces 20 tall. One end needs an M5 tap in the centre (most extrusions come with it). One flat face carries the clamp holes (see ASSEMBLY.md). |
| 6 | POM V wheels, 24 mm OD, 10.9 mm over the bearings, M5 bore, with 2 x 625 bearings each | Standard V slot wheels. Include their 1 mm washers; the fork gaps are cut for them. |
| 2 | 625 bearings (625ZZ or 625 2RS) | For the idler tire. |
| 2 | Ø10 x 1 mm (or 1.5 mm) disc magnets | Glued in the pocket under the belt clamp. Any pole works, the firmware only needs on and off. |

## Electronics

| Qty | Part | Notes |
|---|---|---|
| 1 | ESP32-S3 DevKitC, N16R8 (16 MB flash, 8 MB PSRAM) | The firmware's partition table assumes 16 MB. GPIO 35, 36, 37 are used by PSRAM and are not used by the firmware. |
| 1 | Mean Well LRS-350-36 | 36 V, 9.7 A. The printed enclosure fits this exact case. |
| 1 | DC to DC buck, 15 to 90 V in, 5 V 8 A out, potted, 4 wires | Feeds the board's 5 V pin. |
| 1 | KY-003 hall sensor module (A3144) | Plus one 22 kΩ resistor. |
| 1 | DPST rocker switch rated for 36 V DC at 10 A or more, 30 x 22 mm cutout (KCD4 style) | Switches both legs of the 36 V. |
| 1 | INMP441 I2S microphone module | Optional. Fitted on the original machine, no function in the current firmware. Leave it out if you like. |
| 1 | 22 kΩ resistor, 1/4 W | Hall sensor divider. |
| | Wire: 18 AWG for the 36 V run and the motor, 22 to 24 AWG for signals; heat shrink; ferrules for the driver terminals | |
| | Wire loom (split sleeving) 10 or 13 mm for the run from the head to the base | The TPU straps are sized for these two. |
| 1 | AC cord with a moulded plug (a cut PC cord is what the original uses) | Mains side, inside the PSU enclosure. |
| 1 | Inline fuse holder and 7.5 A fuse | Recommended on the 36 V lead; location marked on the wiring diagram. |
| | Zip ties (3 mm wide), silicone sealant (a dab under the tool bolt), super glue (magnets, hall board) | |

## Printed parts

See PRINTING.md for the list of 44 files, materials and quantities. Everything structural is PETG, the loom straps and the mic boot are TPU, the clover in the lid is translucent PETG (any light colour works).
