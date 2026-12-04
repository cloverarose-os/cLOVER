# Assembly

Order matters in a few places; this is the order that works. There are no photos, so each step says what goes where and why. Directions: "front" is the tool end, "rear" is the motor end, the "hole side" is the side of the head whose cover carries the side roller fork on the extrusion's drilled face.

## 1. Base frame

1. The base is six rail pieces and a crossbar joined by dovetails. Lay out L1, L2, L3 on one side and R1, R2, R3 on the other. The dovetails are a 0.1 mm interference fit: push them together by hand as far as they go, then seat them with a soft mallet on a block of wood. They should not move afterwards.
2. Drop the crossbar into its vertical dovetails in L2 and R2. Lock it with one M5 x 25 through each of L2 and R2 into the tails.
3. The two front rail pieces splay outward 25 degrees. That splay is what keeps the machine from rocking at speed; set the base on a flat surface and check that all six feet touch. The four holes in the front pieces take screws if you want to bolt it down.

## 2. Electronics bay

1. Fit the DPST rocker into the rear panel cutout. Fit the rear panel to the rail ends (4 x M3 x 10). The Ø12 hole in the rear panel is where the wire loom from the head enters.
2. Screw the DM542TE to the bay floor from underneath (4 x M3 x 10 through the counterbores) with its terminals facing the board side, and the buck beside it (2 x M5 x 12). Push the ESP32-S3 into its cradle, USB connector toward the rear. The driver sits close to the rear corner tab of the floor (about half a millimetre in the model). If your print comes out a little large and the driver won't sit flat there, trim the tab face rather than moving the driver.
3. Screw the floor to the rails by its four edge tabs (4 x M3 x 10). Route the driver and buck wiring before the floor goes in; the floor has two zip tie anchors, one by the rear loom hole and one toward the arm.
4. Wire the bay per `WIRING.md`. Do not connect the supply yet.
5. The light box glues or presses under the clover cutout of the lid, white liner inside, and sits over the board's RGB LED. The microphone is optional. On the original machine it hears mostly the machine itself, so the firmware doesn't use it yet beyond a level meter on the developer page, and its place may change in a later version. If you fit it anyway: drill a 3 mm hole in the lid where the boot's pocket lands, glue the TPU boot over it from below with the mic inside, port down.
6. Lid on last (4 x M3 x 12 at the corners), after the first power up.

## 3. Knuckles and arm

1. Each knuckle is two lobes on the base or head side, three on the arm, with Hirth teeth on the two mating faces. Push the arm's lobes into the base knuckle; it takes a firm push or a tap because the teeth overlap 0.7 mm and the arm's outer lobe springs to let them pass.
2. The M24 nut sits in the hex recess on the far side; run the knob screw through from the near side and tighten by hand. The teeth lock every 10 degrees. To change the angle: loosen the knob a turn, shift the arm a millimetre sideways so the teeth clear, rotate, retighten. Expect to retighten both knobs after the first few days as the PETG settles.
3. The head knuckle plate is a separate part that bolts under the enclosure (step 4.7). Its lobes mate with the arm's upper end the same way, with the slim knob on the tilt axis.

## 4. Head

Extrusion preparation: the 422 mm extrusion needs an M5 tap in each end (usually factory) and one M4 tapped hole through one flat face, 12 mm from the rear end, centred. That flat face becomes the "hole side" and faces the hole side cover. Nothing else is drilled.

1. **Rollers.** Each V wheel comes with two 625 bearings and two 1 mm washers; keep the washers on either side of the wheel. The two top forks are part of the front enclosure: push the wheel and washers between the cheeks, M5 x 25 button head and nut (the rear top roller takes an M5 x 20, anything longer touches the belt). Do not fully tighten yet.
2. **Side forks** are part of the two front covers: wheel between the cheeks, bolt from below, nut in the pocket in the top cheek.
3. **Bottom forks** are loose parts that slide in the two guide slots in the enclosure floor, wheels up. They are pushed up against the rail later by the two printed M14 pusher knobs from underneath. Set the forks in their guides now and start the pushers a few turns.
4. **Idler.** Press the two 625 bearings into the printed tire from each side, bolt it from below through the tire into the idler tower pilot (M5 x 25 button head; the head sits in the tire's recess). It should spin freely with no wobble.
5. **Motor.** Slide the motor carriage (the nut plate) under the slotted floor from the open side, nuts in its pockets. Set the motor in the pocket from above, leads facing the rear. Fit three M5 x 25 bolts loosely through the flange corners into the carriage nuts, leaving the corner nearest the wire exit empty: the motor leads go down through that empty hole, into the enclosure and out the Ø13 exit in the rear wall. Start the pull screw (M5 x 40 with a lock nut) through the rear wall into the carriage. Fit the pulley on the shaft, teeth level with the idler, grub screws on the D flat; leave it loose for now.
6. **Join the halves.** The front and rear enclosure pieces join with dovetails in the top and bottom plates; the rear piece drops straight down onto the front one. 0.1 mm interference per side: squeeze, then mallet.
7. **Knuckle plate.** Bolt the knuckle plate under the joint with eight M5 x 30, four through each half, nuts in the pockets under the plate. This plate carries the whole head on the arm, tighten it properly.
8. **Belt clamp and magnet.** Glue a Ø10 magnet into the pocket under the belt clamp bracket. Bolt the clamp to the rear end of the extrusion: M5 x 25 through the counterbore into the end tap, and the T nut bolt into the slot. The clamp's toothed jaw faces the hole side.
9. **Rod in.** Slide the extrusion in through the front mouth, V faces up and down, clamp end first, until the clamp sits between the top forks. Loop the belt over the pulley and the idler with the teeth inward, bring both ends to the clamp jaw, press them onto the teeth and screw the cap on (6 x M3 x 12 and the M4 x 12 through the cap into the extrusion's tapped hole). The cap's raised pad squeezes the belt as the screws go down; if the cap will not close, you have one tooth too many under it. There are no separate end stops: the belt clamp is the stop both ways. At full extension it meets the top roller fork, and at full retraction it just touches the motor carriage.
10. **Hall sensor stand.** Screw the stand to the rear enclosure floor from below (2 x M3 x 16) so its top pad sits under where the clamp stops at full retraction. Glue or zip tie the KY-003 board on the pad with the hall element bent up toward the magnet, about 2 to 3 mm below the clamp's underside. Fine position comes in step 7.
11. **Covers.** Hole side first: rear cover, centre cover (it bridges the joint between the halves), front cover with its side roller. 20 M3 x 20 per side through the counterbores in the top plate, bottom plate and end walls. Then the plain side. The rear covers' inner lips guide the motor carriage; the motor must slide freely with the covers on.
12. **Motor crown** pushes down over the motor onto the top plate; its ribs grip the motor body.
13. **Tool head** on the front end: M5 x 20 into the end tap, with a dab of silicone in the counterbore first if you use suction cup attachments.

## 5. Head on the arm

Push the knuckle plate's lobes onto the arm's upper lobes, nut in the recess, slim tilt knob through, tighten. Check the head tilts through its range without the motor end hitting the base lid (about 57 degrees nose up is the limit).

## 6. Wiring and loom

Motor leads and the hall sensor lead leave the head through the one Ø13 exit in the rear wall, run down the arm in split loom held by the TPU straps (screw the straps into the arm or use adhesive pads), across both knuckles with a slack loop at each so the arm can move through its full range, and into the bay through the rear panel hole. Zip tie the loom to the floor anchors. Normal practice: route to the nearest corner, away from anything that moves.

## 7. First power up

1. Driver DIP switches as on the wiring diagram. Set the supply to 36.0 V and the buck to 5.0 V with a meter before the board is connected.
2. Clear the machine. Switch on. The board boots, homes (the rod creeps back until the hall sensor finds the magnet, then forward to the release edge, about 4.5 mm in front of the hard stop), and sits at zero. If it reports "no magnet found", move the sensor stand until the sensor light on the developer page comes on with the rod fully retracted and goes out when you pull it a few millimetres forward.
3. Join it to your Wi-Fi (see `FIRMWARE.md`), open the app, run a short slow stroke.

## 8. Tuning

* **Belt tension.** With the three motor bolts loose, turn the pull screw until the long belt run gives about 5 mm under firm thumb pressure, then tighten the motor bolts and the lock nut. Too tight loads the idler; too loose skips teeth at high Pace.
* **Pushers.** Turn each pusher knob until its bottom wheel just touches the rail with no play and the rod still slides freely by hand. A quarter turn too far and the rod gets stiff.
* **Slip check.** The developer page (`/dev`) shows `slip_fixes`. Run it hard for a few minutes; if that number climbs, the belt or a pusher needs attention.
* **Knuckles.** Retighten after the first days of use.
