# Using cLOVER

The machine serves its own app. Open `http://clover.local/` on a phone or computer on the same Wi-Fi. On a phone, add it to the home screen from the browser menu so it opens full screen. If your phone can't find `clover.local` (some Android versions can't), use the address from your router's client list instead.

The page has four tabs along the bottom and an account icon at the top right. On a computer the tabs sit in two columns; on a phone they stack.

## Ride

The machine's own stroke, with no script.

* START homes first if it needs to, then runs. STOP slows it down over about a second and parks it at home. Press STOP again while it is slowing and it stops on the spot.
* Depth is the stroke length. Drag the marker on the ruler. It reads in inches.
* Pace is acceleration on a log scale, so each nudge changes the feel by about the same amount. At zero the machine slows to a halt and holds where it is.
* The Now card shows where the carriage is, how long this run has gone, the stroke count and strokes per minute.

Changes apply while it runs.

## Light

Modes for the clover on the lid: Status (the machine's own colors: blue while getting ready, green when ready, red for a problem), Solid, Breathe, Pulse, Heartbeat, Rainbow, Candle and Off. The wheel sets the color, Glow the brightness and Tempo the speed of the moving modes.

## Music

LISTEN drives the machine from the beat and loudness of what the phone hears. The phone's microphone does the listening, so it can sit away from the machine's own noise.

Music has its own depth range and pace range, set on this tab. Quiet passages ride shallow and loud ones ride deep; every beat kicks the pace up and it settles back until the next one. Presets (Gentle, Groove, Drop) set all of it at once. When the music stops it can settle to the bottom of both ranges or pause where it is.

A browser won't let a page on a plain `http://` address use the microphone. So on Android, Music runs inside the cLOVER app, which loads this same page with the microphone allowed. The tab says so and links the app when you open it in a browser. Music isn't available on iPhone or in a computer browser yet.

## Scene

Scene plays a video and the machine follows its funscript.

On a computer it needs the cLOVER extension in Chrome or Edge. The Scene tab detects that and offers the installer when it is missing. Click it, open the downloaded file, then do the three steps it shows (Chrome only allows this by hand: Developer mode, Load unpacked, paste and Enter). Come back and Scene opens. The extension's own guide is in [`chrome/cLOVER extension/README.md`](../chrome/cLOVER%20extension/README.md).

What Scene does on a computer:

* Browses the free scripts on EroScripts with sort, tags, search and filters. Each card shows the script's length and a strip colored by intensity.
* Plays the video inside the page, either directly or in the host site's own player. Videos on file hosts such as Mega and Gofile are downloaded by you and picked from disk.
* FOLLOW arms itself when the video starts. The machine eases in from wherever it is, waits through pauses and buffering, and follows other playback speeds.
* Max depth (in Settings) is how deep the script goes, measured from home. The script's full stroke plays between home and that point. You set where it starts by where you sit.
* By default every stroke is played at the script's real depth and speed. Auto depth (off by default) makes strokes shallower when they need more speed than the machine has, and trims a little more depth whenever the home sensor sees the belt slipping. It never changes your Max depth.
* The bar in the control strip is the Max depth control too: drag it, or its pink handle, to set how deep the script goes. The inch marks show where you're capping it.
* Script 0 is home and 100 is deep. FLIP swaps that for a script that plays upside down.
* HOLD, warm up, bookmarks, chapters, a queue and shuffle are in the player and its settings.

In the cLOVER app on Android (1.8 and later), Scene is the same thing: the app carries the extension inside it, so the browser, the player, the heat strip, Auto depth and the depth cap all work the same way and change together. Nothing to install. The first time EroScripts asks, tap Sign in and log in once; the app keeps that sign in. A link that would open a new tab in Chrome opens in your phone's browser instead. Scene isn't available on iPhone.

## The account menu

Tap the round icon at the top right.

### Lock

Off by default, so anyone on your Wi-Fi can control the machine. Set a password and only phones and computers that have signed in can. STOP always works for everyone. While the lock is on, other players (TCode, below) are only accepted from a device that has signed in. If you forget the password, hold the board's BOOT button for 5 seconds; that removes the lock and keeps everything else.

### Updates

Check for updates looks at this project's repository on GitHub. If there is newer firmware, Install on cLOVER downloads it and sends it to the machine. A newer extension or app can be downloaded from the same place. Pages also check every 12 hours and put a green dot on the icon when something is new. The phone or computer needs internet for this.

### Machine

* Stop when no controller: Ride and Music stop gently if no phone or computer has been connected for 10 seconds. On by default.
* Update from a file: send a firmware `.bin` you downloaded.
* Go back to the previous version: restart on the firmware that ran before the last update. A new firmware also does this by itself if it fails to start within its 20 second trial.
* Allow a firmware update: opens a 5 minute window for an update sent from a computer while the lock is on.
* Wi-Fi network: forgets the network and restarts as the `cLOVER setup` hotspot.
* Other players: lets MultiFunPlayer, XTPlayer and similar players drive the machine over TCode (UDP or TCP port 8000, axis L0), between home and the same Max depth. Off by default.
* Factory reset: forgets Wi-Fi and every setting and restarts into setup. The firmware stays.

### Machine limits

Top speed and acceleration for the machine itself. Standard is 47 in/s and 2.0 g, which is how it ships. You can raise them to 79 in/s and 6.1 g so hard scripts keep more of their depth. Past what your motor can pull under load, the belt slips; Scene's Auto depth can catch that. Back to standard resets both.

### Developer page

Raw controls and diagnostics: speed, acceleration, stroke, jog, set zero, flip direction, the hall sensor light, the microphone meter and the counters (strokes, slip fixes, idle time).

## When something is wrong

The status line above the tabs says what the machine is doing. If it says it can't reach cLOVER, check that the machine has power and that your phone or computer is on the same Wi-Fi. If it says too many cLOVER pages are open, close one; the board accepts twelve at a time, and a page left in the background lets go of its connection after a minute.
