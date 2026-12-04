# CAD files

STEP files of every part, for opening in any CAD program and changing.

* `head/` is the moving part: enclosure halves, side covers, motor carriage and crown, belt clamp, forks, pusher knobs, tool head, the hall sensor stand, and `head_assembly.step` with all of it together.
* `base/` is the stand: rails, crossbar, arm, knuckle nuts and knobs, the electronics bay with its lid and light box, and `base_assembly_v3_full.step`.
* `accessories/` holds the power supply tray and lid, the TPU loom straps, and the glue on decals.

Files starting with `ref_` are reference geometry, such as the extrusion, and aren't printed.

The two Python scripts in `accessories/` are how the power supply enclosure and the decals were generated (CadQuery). The paths at the top of each point at the folder they were written in, so change those before you run them.
