# cLOVER extension for Chrome and Edge

Adds Scene to the cLOVER app in your browser. Open your cLOVER's address (clover.local) in Chrome or Edge: Ride, Light and Music work in any browser, and with this extension the Scene tab browses the free scripts on EroScripts and plays the video while cLOVER follows the script. Without it, Scene asks you to install it (or the Android app).

The toolbar icon opens the cLOVER app on Scene. If cLOVER can't be reached, it opens Scene on its own page instead.

## Install (unpacked)

1. Open `chrome://extensions`, turn on Developer mode (top right).
2. Load unpacked, pick this folder.
3. Pin the clover icon. Click it to open the browser page.
4. Sign in to EroScripts in this Chrome once; the extension uses that sign in.

After a file update the page reloads the extension itself the next time it opens. If it ever looks stale, press the reload arrow on the card in `chrome://extensions`.

## Finding a script

- Everything listed is a free script post that carries a .funscript. Posts without a file drop out as they come into view.
- Sort: Newest is the default (Best match while you are searching). Hot this week, Top this month, Top this year. Click the lit chip again to go back to the default.
- Tags narrow the list and combine with the sort and the search box. Nothing clears anything else. Scroll for more.
- Show: Plays here only (on) hides paywalled posts, posts with no video link, and sites that have only ever asked for a sign in. No VR (on) hides scripts made for headset video. The line under the list says what was hidden.
- Each card shows age, likes, VR and multi-axis badges, the script's length, a heat strip along the bottom (blue calm to red fast, so you see intensity before you click), and where the video is: green plays here directly, blue plays here in the site's own player, gold "may need a sign in" for a site that stalled before, gold file host.
- Hover a card: ☆ saves it (the Saved button shows your saved posts), × hides it for good (Settings brings hidden posts back).
- The creator's name is on each card; click it, or search by:name, to see everything they posted.
- Watched posts get a ✓; part watched ones a thin progress line.
- Press / to jump to the search box. Your sort, tag and filters are remembered.
- Collections (header button) switches to the script collections category: posts that hold many scripts, or index posts that link to many script posts. Click one to see its scripts, each with the video it sits next to in the post, and the posts it links to. Click a row to play it. Collections and free scripts share the search box and sort chips.

## Playing

- Click a card. The script loads, the video starts by itself, and FOLLOW arms when the video starts moving.
- Posts with several files (multi-axis) use the plain stroke file; "change script" lists every file in the post.
- If you watched part of it before, it offers to pick up where you left off. If the script starts late in the video, a "skip to the script" button appears; nothing is skipped unless you press it.
- The bar above the video shows how fast the script really moves at your depth range (typical and peak, in inches per second), so you can pick a top speed that suits you.
- If the script has chapters (OpenFunscripter writes them), a "chapters" button lists them and jumps there; blue ticks on the pink strip mark them.
- Videos on Mega, Gofile and other file hosts: the player gives you a link to the host and a "Pick the downloaded file" button. Download it there yourself, pick the file, and it plays right here with the script. Local files will recognise it next time.
- The speed button (1x) in the bar above the video opens a small slider, 0.25x to 2x. The machine follows the video at whatever speed it plays. A new video starts at 1x.
- "overlay" draws the script graph over the bottom of the video instead of under it.
- ⏮ and ⏭ in the bar above the video go to the previous and next video. ＋ on a card queues it to play next. Shuffle (Settings, Playing) makes next pick a random video.
- ＋ mark saves the current moment; your marks sit with the script's chapters and show as gold ticks on the strip.
- When a video ends cLOVER eases home and waits.
- Up next (Settings, off by default): when a video ends, the next one in the list starts after an 8 second countdown you can cancel.
- A plain "I am 18 / Enter" page is clicked through for you inside the player and in tabs cLOVER opened. Anything asking for an account, a sign in or an ID is left for you.
- Sites inside the player show just their video with plain controls. "site view" shows the whole site page; "video only" goes back.
- If a site shows no video after 9 seconds it usually wants an age check or a sign in. "Open it in a tab" opens it in its own tab with the cLOVER strip and the script already loaded. You do whatever that site asks yourself.
- The graph under the player: the next 12 seconds of the script, home at the top and deep at the bottom. The white dot is where the script wants to be, the green dot is where cLOVER actually is. The pink strip above is the whole script by intensity; click it to jump there.
- Keys: space play or pause, left and right arrows 5 seconds, hold H to hold the machine, F full screen (keeps the graph), S stop, Esc back to the list (your place in the list is kept).

## The machine

- Timing: measured on cLOVER against three scripts (moderate, fast, and a site in the player), the carriage runs 20 to 30 ms behind the video clock, which is where the picture on screen is, and reaches within about 2 mm of both ends of every stroke.
- cLOVER rests at home until the script's first move, glides in during the last 0.8 seconds, and eases in from wherever it is when FOLLOW starts, after a pause and after a seek. Nothing moves while the video is paused.
- Pause, buffering or HOLD: cLOVER slows to rest from wherever it is (about 0.3 g) and stays there. It no longer brakes hard and steps back.
- If the Wi-Fi link drops, cLOVER holds still after 1.5 seconds. When the link is back it eases into the script again instead of jumping.
- If cLOVER restarts, or is stopped on the machine itself, FOLLOW turns off and a note says so. It never re-arms (and re-homes) by itself.
- Script values outside 0 to 100 (broken files) are clamped, so nothing can reach past your depth range.
- STOP once: stop following and ease home. STOP again within 4 seconds: halt right where it is. When it is sitting still away from home, the button reads HOME.
- The bar in the control strip is your Max depth. Drag anywhere on it, or the pink handle, to set how deep a script goes; the inch marks show where you are capping it, and cLOVER takes the new depth when you let go (it glides over to it while playing). Warm up (Settings) starts each video at 30 percent of that depth and grows to full over the minutes you set; "after each HOLD, lower by" takes a little off every time you hold.
- Motion style (Settings, Motion): Smooth (rounded turns), Straight (plain lines between points), Step (jumps to each point; hard).
- HOLD (or hold H): while the video keeps playing, the machine waits where it is, keeps a slow short tease stroke going, or eases back home (Settings, HOLD). Let go and it eases back into the script.
- By default cLOVER plays every stroke at the script's full depth and speed, between home and your Max depth.
- Auto depth (Settings, Motion; off by default): a stroke that needs more speed than the machine has is made shallower so it stays in time, and if the home sensor sees the belt slipping the deep end is trimmed 4 percent at a time (up to 60) until it stops; 45 quiet seconds give 2 percent back. Your Max depth is never changed. The control bar shows how much it is holding back.
- Other players (Settings): lets MultiFunPlayer, XTPlayer and the like drive cLOVER over TCode (UDP or TCP port 8000, axis L0), between home and the same Max depth. Off by default. cLOVER has to be homed first, and this page takes over while it is following. Needs firmware 0.11.
- The board itself never lets a script or TCode target go past your Max depth, and if targets stop arriving it eases to rest instead of braking hard.
- Nothing moves while the video buffers, and a faster or slower playback speed is followed.
- Script 0 is home and 100 is deep. FLIP swaps that if a script plays upside down (saved). FLIP, a new Max depth, top speed or smoothing while it plays glide over 1.5 seconds instead of jumping.
- A script file marked "inverted" by its author is flipped back automatically. − and + nudge timing, remembered per script.
- Settings save as you change them; there are no Apply buttons except for the machine address.
- Settings: Max depth in inches (a script plays between home and this point; kept on the machine; needs firmware 0.15), top speed in inches per second (a comfort cap), smooth reversals (on: rounded turns at each end of a stroke), fill long pauses (off: a slow stroke through gaps over 5 seconds), script direction, lead, hidden posts, machine address.
- Local files: a video from disk plus its script. The library remembers scripts you have played.

## What is where

`background.js` holds the board link (WebSocket to clover.local:81) and the script engine, so they outlive any tab. It follows one video clock at a time: the site's own page first, then the biggest real video, never an ad frame. `app.html/js/css` is the browser page. `content.js` runs on video pages: inside the player it reports the clock and starts the site's video; in a tab cLOVER opened, or on a known video site, it shows the control strip.

## Window size

In a narrow window the header and the control bar wrap, and FOLLOW and STOP grow and stay on screen.
