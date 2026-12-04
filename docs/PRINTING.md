# Printing

Everything was printed on a Snapmaker U1 (270 x 270 bed, 0.4 nozzle) in PETG. The files in `stl/` are already in their print orientation with the bed at z = 0, so load them and print; the orientation notes below are for checking, not for you to rotate anything. The Orca project in `orca/` has the same files arranged on 12 plates with the filament assignments set.

## Print time and filament

Sliced in Snapmaker Orca with the settings below, 0.4 nozzle, Generic PETG and Generic TPU profiles. Your numbers will differ with other printers and profiles, but the proportions hold.

| Plate | What | Time | Filament |
|---|---|---|---|
| 1 | enclosure front, center cover (hole side) | 14 h 49 m | 625 g black |
| 2 | enclosure rear, center cover (plain side) | 14 h 06 m | 605 g black |
| 3 | rear covers, knuckle plate, hall stand | 6 h 52 m | 282 g black |
| 4 | front covers | 4 h 22 m | 189 g black |
| 5 | accent parts | 4 h 36 m | 153 g red |
| 6 | crossbar, rails L1 R1 L3 R3 L2 | 18 h 55 m | 823 g black |
| 7 | rail R2, arm, knobs, knuckle nuts | 16 h 02 m | 645 g black |
| 8 | bay floor, bay rear panel | 4 h 56 m | 221 g black |
| 9 | bay lid set, light box set | 4 h 08 m | 156 g black, 5 g light, 1 g red |
| 10 | PSU tray, PSU lid | 8 h 26 m | 291 g black |
| 11 | TPU straps, mic boot | 12 m | 2 g TPU |
| 12 | decals (optional) | 15 m | 4 g |
| | **Total** | **about 4 days 2 hours** | **about 4.0 kg: 3.84 kg black, 155 g red, 6 g light, 2 g TPU** |

Buy two 2 kg spools of black (or four 1 kg), one of red, and a little of the light colour and TPU. The base plates (6 and 7) are the heavy ones; they are solid 4 wall, 30% parts and the rails take most of it.

## Settings

| | Structural PETG | Accent PETG | TPU |
|---|---|---|---|
| Layer height | 0.2 mm | 0.2 mm | 0.2 mm |
| Walls | 4 | 4 | 3 |
| Top and bottom | 5 layers | 5 layers | 4 |
| Infill | 30% cubic | 30% cubic | 100% (straps), 100% (mic boot) |
| Supports | none anywhere | none | none |
| Brim | only if your PETG lifts on the long parts; the enclosure halves and the PSU tray are the ones to watch | | |

Every part was designed to print without supports. If your slicer wants supports, check the orientation against the table.

Bed fit: the longest parts are 261 mm (enclosure halves, PSU tray and lid, bay floor, lid). They need a 270 mm bed. Nothing fits a 220 mm bed without splitting.

## Parts list by plate (as in the Orca project, 12 plates)

Material key: K black PETG, R accent PETG (red on the original), L light or translucent PETG, T TPU.

| Plate | File | Qty | Mat | Orientation (already applied) | Notes |
|---|---|---|---|---|---|
| 1 | enclosure_front.stl | 1 | K | on its side, open side down | 29 MB: it carries the two M14 x 2 printed floor threads. Longest print. |
| 1 | cover_center_holeside.stl | 1 | K | outside face down | |
| 2 | enclosure_rear.stl | 1 | K | on its side, open side down | Has the Ø13 wire exit and the hall stand holes. |
| 2 | cover_center_plainside.stl | 1 | K | outside face down | |
| 3 | cover_rear_holeside.stl, cover_rear_plainside.stl | 1 each | K | outside face down | These carry the motor carriage guide lips. |
| 3 | knuckle_plate_with_lobes.stl | 1 | K | lobes up | The Hirth toothed lobes are part of this file. Print it slow and cool; the teeth are the fit critical surface. |
| 3 | hall_sensor_stand.stl | 1 | K | upright | 20 mm square, 42 tall. |
| 4 | cover_front_holeside.stl, cover_front_plainside.stl | 1 each | K | outside face down, fork cheeks up | The side roller forks are part of these. |
| 5 | tool_head.stl | 1 | R | disc down | Signature engraved under the boss. |
| 5 | motor_crown.stl | 1 | R | base plate down | Crush ribs inside; lead in chamfer at the mouth. |
| 5 | motor_carriage.stl | 1 | R | flat | Nut pockets underneath. |
| 5 | belt_clamp_cap.stl | 1 | R | flat face down | The belt pad is the raised strip. |
| 5 | belt_clamp_bracket.stl | 1 | R | on its back | Magnet pocket on the underside. |
| 5 | idler_tire.stl | 1 | R | flange down | |
| 5 | fork_rear_bottom.stl, fork_front_bottom.stl | 1 each | R | standing | |
| 5 | pusher_knob_rear.stl, pusher_knob_front.stl | 1 each | R | head down, thread up | Printed M14 x 2 thread. |
| 6 | base_crossbar.stl | 1 | K | upright as modeled | |
| 6 | base_rail_L1, R1, L3, R3, L2 | 1 each | K | flat | |
| 7 | base_rail_R2.stl | 1 | K | flat | |
| 7 | arm.stl | 1 | K | lying on its wide face | 250 mm; the three lobe ends are vertical. |
| 7 | knob_screw_height.stl, knob_screw_tilt.stl | 1 each | K | head down | Printed M24 x 3. Four walls, 40% infill is what the originals used. |
| 7 | knuckle_nut_height.stl, knuckle_nut_tilt.stl | 1 each | K | flat | |
| 8 | bay_floor.stl | 1 | K | flat | |
| 8 | bay_rear_panel.stl | 1 | K | flat | |
| 9 | bay_lid_body_black.stl + bay_lid_clover_translucent.stl + bay_lid_lettering_red.stl | 1 set | K + L + R | right side up, as one object | Load all three as one object with three parts (Orca asks; answer yes) so they stay aligned. Single colour alternative: print the body alone and leave the clover open. |
| 9 | lightbox_black_outer.stl + lightbox_white_liner.stl | 1 set | K + L | flange down, as one object | Sits under the clover and spreads the LED. |
| 10 | psu_tray.stl | 1 | K | floor down | Signature on the inside floor. |
| 10 | psu_lid.stl | 1 | K | top face down | The 45 degree bevel is the top. |
| 11 | tpu_loom_strap_10mm.stl, tpu_loom_strap_13mm.stl | 2 to 4 of the size that fits your loom | T | flat | 1.2 mm thick; they bend around the loom and screw down. |
| 11 | tpu_mic_boot.stl | 1 | T | open face up | Only if you fit the mic. |
| 12 | decal_clover.stl, decal_cLOVER_full.stl | optional | any | flat | Glue on decals, 1.6 mm thick with a 45 degree top bevel. Scale them to taste in the slicer (uniform, keep the thickness if you like the bevel) and glue them where you want them. The full mark is the lid graphic; its letters print as separate islands in their correct spacing. SVG outlines are in `step/accessories` for cutters and paint masks. |

## Test prints first

Print these before the long plates and check the fit: one knuckle nut and one knob screw (should run on by hand after a few turns), the two pusher knobs plus a 10 mm tall slice of the enclosure front floor around one pusher hole if you want to be sure of the M14 fit, and one bottom fork with a V wheel and its washers (should drop in with no play).

## If something is tight

* M24 knob too tight in the nut: the nuts are scaled 1.025 radially in the files; scale yours to 1.035 in the slicer (xy only). Sloppy: 1.015.
* M14 pusher too tight: re cut the floor threads with 0.3 mm clearance (the generator notes are in the step folder), or run a tap. Sloppy: 0.2.
* Motor crown fights going on: the ribs are 0.35 mm proud; shave them. Loose: it is a cosmetic cover, a dab of glue is fine.
* Dovetails between the enclosure halves: 0.1 mm per side; a firm squeeze or a soft mallet.
