# The app

The machine serves its own app. Open `http://clover.local/` on your phone (or the board's address), then add it to your home screen from the browser menu so it opens full screen. No account, no cloud; it only works on your own network.

## Ride

* **START** homes first if needed, then runs. **STOP** ramps the motion down over about a second and parks at home; press it twice for an immediate stop.
* **Pace** is acceleration on a log scale: every nudge changes the feel by the same amount. At zero the machine slows to a halt and holds in place; nudge it up and it continues.
* **Depth** is the stroke length, in millimetres or inches (tap the unit to switch). The ruler shows the live position, with the current stroke tinted.
* Changes apply while it runs.

## Light

Modes for the clover on the lid: status (follows the machine), solid, breathe, pulse, heart, rainbow, candle, off, with a colour wheel and brightness. The small clover in the app header mirrors the real one.

## Music

Music mode drives Pace and Depth from the beat and loudness of what your phone hears. It uses the phone's microphone (the machine has no useful ear of its own; it mostly hears itself), so the phone can sit across the room from the noise.

A plain web page cannot use the phone's microphone from a plain `http://` address; browsers only allow that on secure pages. So the Music tab works inside cLOVER app for Android, a small shell that loads this same page and holds the microphone permission. When you open the Music tab in a browser it tells you this and offers the download. cLOVER app is an APK from the project's releases page; Android will ask you to allow installs from that source once.

Everything else in the app works the same in the browser and in cLOVER app. There is one page, served by the machine; cLOVER app never goes out of date.

iPhone users: the Music tab needs cLOVER app for Android for now.

## Duet

Duet makes cLOVER follow a script while a video plays. The scripts are funscripts, the format the whole toy scripting community shares, and the free ones live on EroScripts.

### On the computer: cLOVER Duet for Chrome

`release\chrome\cLOVER Duet\` is a Chrome extension (load it unpacked, see its README). Its page browses the free scripts on EroScripts: sort chips, tag chips and a search box that all combine, endless scroll, and every card is a post with a script file. Click a card and the script loads, the video plays inside the page (directly when the host allows it, otherwise in the host's own player inside the page), and FOLLOW arms itself when the video starts. Videos behind a paywall are never opened for you; the script still loads so you can play your own copy with Local files.

Settings on that page hold the depth range in inches (the two ends a script runs between, kept on the machine), the script direction (which end of the script is home, the same thing FLIP does), the timing lead and the machine address. When FOLLOW starts, the first second and a half eases the machine from where it stands into the script, so nothing lurches. STOP stops the machine.

### On the phone

The cLOVER app's Duet tab still carries the older graph reader (it watches a trainer video's burned in motion bar). The browse and script player above is the way forward and will come to the app next.

## Developer page

`/dev` has the raw controls (speed, acceleration, stroke, jog in 0.01 to 100 mm steps, set zero, flip direction, travel test), the hall sensor light, the microphone meter, the Wi-Fi forget button and the counters (strokes, slip fixes, idle time). It is linked from the bottom of the Ride tab.
