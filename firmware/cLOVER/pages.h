// cLOVER: the pages the board serves (setup, app, developer), the logo, manifest and service worker.
// Kept out of the .ino on purpose: the Arduino preprocessor scans the sketch file for function definitions
// and trips over the JavaScript inside these strings. A header is left alone.
#pragma once
#include <pgmspace.h>
const char PAGE_SETUP[] PROGMEM = R"HTML(<!doctype html><html><head><meta name=viewport content="width=device-width,initial-scale=1">
<title>cLOVER setup</title><style>body{font-family:sans-serif;background:#0b0a0d;color:#f3e9f0;max-width:420px;margin:24px auto;padding:0 16px}
input,button{width:100%;font-size:18px;padding:10px;margin:6px 0;box-sizing:border-box;border-radius:8px;border:1px solid #6b2a52}
button{background:#c2187f;color:#fff}</style></head><body><h2>&#9752; c<b style="color:#d23b4e">LOVER</b></h2>
<p>Join your home Wi-Fi. The board restarts and appears at <b>clover.local</b>.</p>
<form method=post action=/save><input name=s placeholder="Wi-Fi name" required><input name=p type=password placeholder="Wi-Fi password">
<button>Save and restart</button></form></body></html>)HTML";

// The app. Everything live comes over the WebSocket (25 Hz), nothing waits for a page refresh.
const char PAGE_APP[] PROGMEM = R"HTML(<!doctype html><html lang=en><head><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>cLOVER</title><link rel=manifest href=/manifest.json><meta name=theme-color content="#0b0a0d">
<meta name=apple-mobile-web-app-capable content=yes><meta name=apple-mobile-web-app-status-bar-style content=black-translucent><link rel=apple-touch-icon href=/icon-192.png>
<style>
:root{--bg:#0b0a0d;--panel:#16121a;--panel2:#1f1824;--pink:#ff4fa3;--fuch:#c2187f;--red:#d23b4e;--ink:#f3e9f0;--mute:#9a8a94;
--chrome:linear-gradient(180deg,#fafafc 0%,#b9b9c2 38%,#7c7c86 50%,#d7d7de 62%,#8e8e98 100%)}
*{box-sizing:border-box}html,body{margin:0;background:var(--bg);color:var(--ink);font-family:system-ui,-apple-system,"Segoe UI",sans-serif;user-select:none;-webkit-user-select:none;-webkit-tap-highlight-color:transparent}
body{max-width:520px;margin:0 auto;padding:12px 14px 110px;padding-top:max(12px,env(safe-area-inset-top))}
.ch{clip-path:polygon(12px 0,100% 0,100% calc(100% - 12px),calc(100% - 12px) 100%,0 100%,0 12px)}
.ch2{clip-path:polygon(8px 0,100% 0,100% calc(100% - 8px),calc(100% - 8px) 100%,0 100%,0 8px)}
.edge{position:relative;padding:2px;background:linear-gradient(135deg,#3a2b36,#15101a 40%,#2a1f28 60%,#4a3a46);margin:10px 0}
.edge>.in{background:var(--panel);padding:14px}
#logo{display:block;width:72%;max-width:340px;margin:2px auto 8px;filter:drop-shadow(0 0 10px rgba(255,79,163,.25))}
#logo svg{width:100%;height:auto;display:block;overflow:visible}
.row{display:flex;gap:10px;margin:10px 0}.row>*{flex:1}
button{font:inherit;border:0;color:#fff;cursor:pointer;transition:transform .07s,filter .07s}
button:active{transform:scale(.97);filter:brightness(1.25)}
.big{font-size:21px;font-weight:800;letter-spacing:3px;padding:24px 8px;text-shadow:0 1px 0 rgba(0,0,0,.4)}
.go{background:linear-gradient(135deg,#ff6cb5,#c2187f 60%,#8a0f5b)}.go.on{background:linear-gradient(135deg,#ff9ccd,#ff4fa3 60%,#c2187f);box-shadow:0 0 28px rgba(255,79,163,.45)}
.stop{background:linear-gradient(135deg,#e85a6b,#d23b4e 55%,#6e0f1c)}.stop.on{background:linear-gradient(135deg,#ff8a97,#e85a6b 55%,#a3192b);box-shadow:0 0 28px rgba(210,59,78,.5)}
.lab{display:flex;justify-content:space-between;align-items:baseline;font-size:13px;letter-spacing:3px;text-transform:uppercase;color:var(--mute)}
.lab b{font-size:24px;letter-spacing:0;color:var(--ink);font-variant-numeric:tabular-nums;text-transform:none}
.lab b small{font-size:13px;color:var(--mute);margin-left:3px}
.lab.sm b{font-size:17px}
.hint{font-size:12px;color:var(--mute);margin-top:6px;line-height:1.4}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:46px;background:transparent;margin:4px 0 0}
input[type=range]::-webkit-slider-runnable-track{height:10px;border-radius:0;background:linear-gradient(90deg,#4a1538,#c2187f);clip-path:polygon(5px 0,100% 0,100% calc(100% - 5px),calc(100% - 5px) 100%,0 100%,0 5px)}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:34px;height:34px;margin-top:-12px;background:var(--chrome);clip-path:polygon(9px 0,100% 0,100% calc(100% - 9px),calc(100% - 9px) 100%,0 100%,0 9px);border:0}
input[type=range]::-moz-range-track{height:10px;background:linear-gradient(90deg,#4a1538,#c2187f)}
input[type=range]::-moz-range-thumb{width:34px;height:34px;background:var(--chrome);border:0;border-radius:4px}
.ruler{position:relative;height:84px;margin-top:8px;touch-action:none;background:var(--panel2)}
.ruler svg{position:absolute;inset:0;width:100%;height:100%;display:block}
.dual{position:relative;height:44px;margin-top:8px;touch-action:none}
.dual svg{position:absolute;inset:0;width:100%;height:100%;display:block}
#status{position:fixed;left:0;right:0;bottom:calc(64px + env(safe-area-inset-bottom));background:rgba(11,10,13,.92);backdrop-filter:blur(6px);border-top:1px solid #241c28;padding:7px 16px;font-size:13px;color:var(--mute);letter-spacing:1px;display:flex;justify-content:space-between;max-width:520px;margin:0 auto}
#status b{color:var(--pink);font-weight:600}
.dot{display:inline-block;width:8px;height:8px;border-radius:50%;background:#555;margin-right:6px;vertical-align:middle}.dot.on{background:#7dff6a;box-shadow:0 0 8px #7dff6a}
nav{position:fixed;left:0;right:0;bottom:0;height:calc(64px + env(safe-area-inset-bottom));padding-bottom:env(safe-area-inset-bottom);background:#120e15;border-top:2px solid #2a1f28;display:flex;max-width:520px;margin:0 auto}
nav button{flex:1;background:transparent;color:#6f5f6a;font-size:11px;letter-spacing:3px;text-transform:uppercase;font-weight:700;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;padding:0}
nav button svg{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
nav button.sel{color:var(--pink);text-shadow:0 0 12px rgba(255,79,163,.6)}
nav button:active{transform:none;filter:brightness(1.4)}
.tab{display:none}.tab.sel{display:block}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin:10px 0 4px}
.chip{flex:1 1 28%;padding:11px 4px;font-size:13px;letter-spacing:1.5px;text-transform:uppercase;background:#2a2030;color:#cdbfc8;font-weight:600}
.chip.sel{background:linear-gradient(135deg,#ff6cb5,#c2187f);color:#fff;box-shadow:0 0 16px rgba(255,79,163,.35)}
.chip.w2{flex:1 1 45%}
.wheelrow{display:flex;gap:14px;align-items:center;margin-top:12px}
#wheel{width:150px;height:150px;border-radius:50%;touch-action:none;flex:none;box-shadow:0 0 0 3px #2a2030,0 0 22px rgba(0,0,0,.6)}
.mini{flex:1}.mini .lab{font-size:11px;letter-spacing:2px}.mini .lab b{font-size:17px}
#sw{height:14px;margin-bottom:10px;background:#000}
.meter{height:18px;background:var(--panel2);position:relative;overflow:hidden;margin-top:10px}
.meter>i{position:absolute;left:0;top:0;bottom:0;width:0;background:linear-gradient(90deg,#6b1a4d,#ff4fa3)}
.meter>b{position:absolute;right:10px;top:0;bottom:0;display:flex;align-items:center;font-size:12px;color:#fff;letter-spacing:1px}
#beat{display:inline-block;width:14px;height:14px;border-radius:50%;background:#3a2030;vertical-align:middle;margin-right:8px;transition:background .05s,box-shadow .05s}
#beat.hit{background:#ff4fa3;box-shadow:0 0 16px #ff4fa3}
.acct{position:absolute;top:max(10px,env(safe-area-inset-top));right:12px;z-index:50;width:38px;height:38px;border-radius:50%;padding:0;background:radial-gradient(circle at 50% 38%,#3a2b36,#16121a);box-shadow:0 0 0 2px #2a1f28,0 0 14px rgba(255,79,163,.18);display:flex;align-items:center;justify-content:center}
.acct.upd::after{content:"";position:absolute;top:1px;right:1px;width:10px;height:10px;border-radius:50%;background:#7dff6a;box-shadow:0 0 8px #7dff6a,0 0 0 2px #16121a}
#updbox{display:none;margin:8px 0;padding:12px 14px;background:#14261a;box-shadow:inset 3px 0 0 #7dff6a}#updbox b{display:block;font-size:14px;margin-bottom:4px}#updbox .row{margin:8px 0 0}
.acct svg{width:22px;height:22px;fill:none;stroke:#ff4fa3;stroke-width:1.8}
#sheet{position:fixed;inset:0;z-index:60;background:rgba(5,4,7,.6);display:none}#sheet.open{display:block}
#sheet .pane{position:absolute;top:0;right:0;width:min(380px,100%);height:100%;overflow:auto;background:var(--panel);border-left:2px solid #2a1f28;padding:max(14px,env(safe-area-inset-top)) 16px 30px}
#sheet h3{margin:4px 0 6px;font-size:13px;letter-spacing:3px;text-transform:uppercase;color:var(--mute)}
#sheet .item{display:block;width:100%;text-align:left;background:#211a26;color:var(--ink);padding:13px 14px;margin:8px 0;font-size:15px;text-decoration:none}
#sheet .item small{display:block;color:var(--mute);font-size:12px;margin-top:3px}
#sheet .item.danger{color:#ff8a97}#sheet .item:disabled{opacity:.45}
#sheet .x{float:right;background:transparent;color:var(--mute);font-size:24px;padding:0 4px}
#scframe{display:block;width:100%;border:0;background:#0b0a0d;height:calc(100vh - 150px - env(safe-area-inset-bottom))}
body.wide{max-width:none;padding-left:10px;padding-right:10px}body.wide #logo{display:none}body.wide #scframe{height:calc(100vh - 118px - env(safe-area-inset-bottom))}
a.dev{display:block;text-align:center;color:#5a4a55;font-size:11px;letter-spacing:3px;text-decoration:none;margin-top:22px;text-transform:uppercase}

/* ---- 0.14: polish ---- */
:focus-visible{outline:2px solid var(--pink);outline-offset:2px}
button,.chip,.item{transition:transform .07s,filter .12s,box-shadow .15s,background .15s}
@keyframes clpop{from{opacity:0;transform:translateY(8px)}}
.tab.sel>*{animation:clpop .22s ease-out backwards}.tab.sel>*:nth-child(2){animation-delay:.03s}.tab.sel>*:nth-child(3){animation-delay:.06s}.tab.sel>*:nth-child(n+4){animation-delay:.09s}
#sheet{display:block;opacity:0;pointer-events:none;transition:opacity .2s}#sheet.open{opacity:1;pointer-events:auto}
#sheet .pane{transform:translateX(100%);transition:transform .26s cubic-bezier(.2,.8,.2,1);box-shadow:-24px 0 60px rgba(0,0,0,.55)}#sheet.open .pane{transform:none}
#sheet h3{color:var(--pink);font-size:11px;margin-top:20px}#sheet h3:first-of-type{color:var(--ink);font-size:13px;margin-top:4px}
#sheet .item{position:relative;padding-right:34px}#sheet .item:not(:disabled):hover{filter:brightness(1.2)}
#sheet .item:not(.plain)::after{content:"\203A";position:absolute;right:14px;top:50%;transform:translateY(-50%);color:var(--mute);font-size:20px}
#sheet .item.danger{background:#2a1218;color:#ff8a97;box-shadow:inset 3px 0 0 #d23b4e}
#sheet input[type=password]{clip-path:polygon(8px 0,100% 0,100% calc(100% - 8px),calc(100% - 8px) 100%,0 100%,0 8px)}
a.chip{display:block;text-align:center;text-decoration:none}
.chip.cta{background:linear-gradient(135deg,#ff6cb5,#c2187f 60%,#8a0f5b);color:#fff;font-weight:800;letter-spacing:2px;padding:15px 8px;box-shadow:0 0 18px rgba(255,79,163,.3)}
.chip:not(.sel):hover{filter:brightness(1.2)}
.need{margin-top:10px;padding:14px;background:#1f1420;box-shadow:inset 3px 0 0 var(--fuch)}
.steps{counter-reset:s;margin-top:10px}.steps div{position:relative;padding:0 0 8px 30px;font-size:12px;color:var(--mute);line-height:1.45}
.steps div::before{counter-increment:s;content:counter(s);position:absolute;left:0;top:0;width:20px;height:20px;display:grid;place-content:center;background:#2a2030;color:var(--pink);font-weight:700;font-size:11px;clip-path:polygon(5px 0,100% 0,100% calc(100% - 5px),calc(100% - 5px) 100%,0 100%,0 5px)}
.now{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:12px}.now>div{background:var(--panel2);padding:9px 10px}
.now span{display:block;font-size:10px;letter-spacing:2px;text-transform:uppercase;color:var(--mute)}.now b{font-size:19px;font-variant-numeric:tabular-nums}.now b small{font-size:11px;color:var(--mute);margin-left:2px}
.track{position:relative;height:16px;margin-top:10px;background:var(--panel2)}
.track i{position:absolute;top:0;bottom:0;left:0;background:linear-gradient(90deg,rgba(194,24,127,.2),rgba(255,79,163,.35))}
.track u{position:absolute;top:-3px;bottom:-3px;width:5px;margin-left:-2px;background:#7dff6a;box-shadow:0 0 10px #7dff6a;transition:left .09s linear}
.track.idle u{background:#8e8e98;box-shadow:none}
#status.bad{color:#ff8a97}
#upfile{display:none}
#upbar{height:6px;background:#2a2030;margin:-4px 0 8px;display:none}#upbar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#c2187f,#ff4fa3);transition:width .2s}
@media (prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
/* a computer screen: two columns, not a phone strip in the middle */
@media (min-width:900px){
 body:not(.wide){max-width:1040px;padding-top:18px}
 body:not(.wide) #status,body:not(.wide) nav{max-width:1040px}
 #logo{max-width:300px;margin-bottom:14px}
 .tab.sel{columns:2;column-gap:16px}
 .tab>.row,.tab>.span{column-span:all}.tab>.edge{break-inside:avoid;margin-top:0;margin-bottom:14px}
 #t-light.sel,#t-scene.sel{columns:1}#t-light>.edge{max-width:760px;margin-left:auto;margin-right:auto}
 #wheel{width:220px;height:220px}.wheelrow{gap:28px}
 .big{padding:28px 8px;font-size:23px}
 nav button{flex-direction:row;gap:10px;font-size:12px}
 body.wide nav,body.wide #status{max-width:none}
}
</style></head><body>
<div id=logo></div>
<div id=lockbar style="display:none;position:fixed;top:0;left:0;right:0;z-index:55;background:#c2187f;color:#fff;text-align:center;padding:10px 54px 10px 12px;font-size:14px;cursor:pointer">cLOVER is locked. Tap here to sign in. STOP always works.</div>
<button class=acct id=acct title="account and settings"><svg viewBox="0 0 24 24"><circle cx="12" cy="9" r="4"/><path d="M4 21c1.5-4 4.5-6 8-6s6.5 2 8 6"/></svg></button>
<div id=sheet><div class=pane>
<button class=x id=sheetx>×</button><h3>Account and settings</h3>
<div class=hint id=acinfo>reading the machine...</div>
<h3 style="margin-top:18px">Lock</h3>
<div class=hint id=lkinfo></div>
<div id=lkform><input id=lkpw type=password autocomplete=current-password placeholder="password" style="width:100%;padding:12px;margin:8px 0;background:#0b0a0d;border:1px solid #2a2030;color:var(--ink);font-size:15px">
<input id=lkpw2 type=password autocomplete=new-password placeholder="new password" style="display:none;width:100%;padding:12px;margin:0 0 8px;background:#0b0a0d;border:1px solid #2a2030;color:var(--ink);font-size:15px">
<button class="item ch2" id=lkgo></button><button class="item ch2" id=lkalt style="display:none"></button><button class="item ch2" id=lkoff style="display:none">Turn the lock off</button></div>
<h3 style="margin-top:18px">Updates</h3>
<div id=updbox class=ch2></div>
<button class="item ch2" id=acchk>Check for updates<small id=acchkst>Looks for a newer cLOVER on GitHub.</small></button>
<h3 style="margin-top:18px">Machine</h3>
<button class="item ch2" id=acguard>Stop when no controller: <span id=acguardst>on</span><small>Ride and Music stop gently if no phone or computer has been connected for 10 seconds.</small></button>
<button class="item ch2" id=acfile>Update from a file<small id=acfilest>Pick a cLOVER firmware file (.bin) you downloaded.</small></button><div id=upbar><i></i></div><input type=file id=upfile accept=".bin">
<button class="item ch2" id=acback style="display:none">Go back to the previous version<small id=acbackst>If an update misbehaves, restart on the version that ran before it.</small></button>
<button class="item ch2" id=acupd>Allow a firmware update<small>Opens a 5 minute window for an update sent from a computer.</small></button>
<button class="item ch2" id=acwifi>Wi-Fi network<small>Forget this network: cLOVER restarts as the "cLOVER setup" hotspot so you can pick another.</small></button>
<button class="item ch2" id=actc>Other players: <span id=actcst>off</span><small>Let MultiFunPlayer, XTPlayer and the like drive cLOVER over TCode (port 8000), inside the depth range.</small></button>
<button class="item ch2 danger" id=acfactory disabled>Factory reset<small>Forget Wi-Fi and every setting, then restart into setup.</small></button>
<h3 style="margin-top:18px">Machine limits</h3>
<div class=hint>How fast cLOVER itself is allowed to go. Standard is how it shipped. Higher lets hard scripts keep their full depth, but past what the motor can pull the belt slips. Scene's Auto depth can catch that.</div>
<div class=lab style="margin-top:10px"><span>Top speed</span><b id=lmvv>47<small>in/s</small></b></div><input type=range id=lmv min=300 max=2000 step=25>
<div class=lab><span>Acceleration</span><b id=lmav>2.0<small>g</small></b></div><input type=range id=lma min=3000 max=60000 step=500>
<button class="item ch2 plain" id=lmstd>Back to standard<small>Top speed 47 in/s, acceleration 2.0 g.</small></button>
<h3 style="margin-top:18px">More</h3>
<a class="item ch2" href=/dev>Developer page<small>Raw controls and diagnostics.</small></a>
</div></div>

<section class="tab sel" id=t-ride>
<div class=row><button class="big go ch" id=go>START</button><button class="big stop ch" id=st>STOP</button></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Depth</span><b id=dv>0.00<small>in</small></b></div>
<div id=ruler class="ruler ch2"></div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Pace</span><b id=pv>0<small>%</small></b></div>
<input type=range id=pc min=0 max=1000 step=1>
</div></div>
<div class="edge ch span"><div class="in ch">
<div class=lab><span>Now</span><b id=npos>0.00<small>in</small></b></div>
<div class="track ch2 idle" id=ntrack><i id=nrange></i><u id=ndot></u></div>
<div class=now><div class=ch2><span>Session</span><b id=ntime>0:00</b></div><div class=ch2><span>Strokes</span><b id=nstk>0</b></div><div class=ch2><span>Rate</span><b id=nrate>0<small>/min</small></b></div></div>
</div></div>
</section>

<section class=tab id=t-light>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Light</span><b id=lm>Status</b></div>
<div class=chips id=chips></div>
<div class=wheelrow><canvas id=wheel width=220 height=220></canvas>
<div class=mini><div class=lab><span>Color</span></div><div id=sw class=ch2 style="margin-top:6px"></div>
<div class=lab><span>Glow</span><b id=bv>80%</b></div><input type=range id=br min=0 max=100 step=1>
<div class=lab><span>Tempo</span><b id=spv>5</b></div><input type=range id=sp min=1 max=10 step=1>
</div></div>
<div class=hint>Status shows the machine's own colors: blue getting ready, green ready, red problem. Music mode on the Music tab takes the light over while it's listening.</div>
</div></div>
</section>

<section class=tab id=t-music>
<div class=row><button class="big go ch" id=mgo>LISTEN</button><button class="big stop ch" id=mst>STOP</button></div>
<div class="edge ch"><div class="in ch">
<div class=hint id=srchint>LISTEN starts the machine and drives it from what your phone hears; keep the phone awake. Music has its own depth and pace ranges below; the Ride tab settings do not apply here.</div>
<div id=appneed class="need ch2" style="display:none"><b id=amsg></b><div class=hint id=awhy style="margin-top:6px"></div><div class=chips id=abtns style="margin-top:8px"></div><div class=steps id=asteps></div></div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Hearing</span><b id=mbpm>--<small>bpm</small></b></div>
<div class=meter ch2><i id=mlvl></i><b><span id=beat></span><span id=mtxt>off</span></b></div>
<div class=lab style="margin-top:12px"><span>Sensitivity</span><b id=msv>50<small>%</small></b></div><input type=range id=ms min=0 max=100 step=1>
<div class=hint>How easily a big hit counts as an accent (a slightly deeper stroke). The beat itself is tracked over several seconds, so it doesn't depend on this.</div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Presets</span></div>
<div class=chips><button class="chip ch2" data-p=0>Gentle</button><button class="chip ch2" data-p=1>Groove</button><button class="chip ch2" data-p=2>Drop</button></div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Depth range</span><b id=mdv>0 to 0<small>in</small></b></div>
<div id=mruler class="ruler ch2"></div>
<div class=hint>Each stroke's depth follows how loud that beat was compared with the song so far, between the two markers. It changes a step at a time, at home, so it swells and settles over a phrase.</div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Speed range</span><b id=mpv>0 to 0<small>%</small></b></div>
<div id=mdual class=dual></div>
<div class=hint>Strokes stay on the beat, deepest on the beat. Calm parts of a song keep to the low end of this range and the big parts reach the top. When a beat is too quick for the depth, it strokes every second or fourth beat instead of rushing.</div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Light</span></div>
<div class=chips><button class="chip ch2" data-lf=0>Leave it</button><button class="chip ch2" data-lf=1>Flash</button><button class="chip ch2" data-lf=2>Mood</button></div>
<div class=hint>Flash pulses your Light color on the beat. Mood shifts the color with loudness, violet when soft, hot pink when loud.</div>
<div class=lab style="margin-top:12px"><span>When the music stops</span></div>
<div class=chips><button class="chip ch2 w2" data-q=0>Settle</button><button class="chip ch2 w2" data-q=1>Pause</button></div>
<div class=hint>Settle comes home and waits. Pause stops where it is until the music returns.</div>
</div></div>
</section>

<section class=tab id=t-scene>
<div id=scext style="display:none"><iframe id=scframe allow="autoplay; fullscreen; encrypted-media; picture-in-picture" title="Scene"></iframe></div>
<div id=scneed class="edge ch" style="display:none"><div class="in ch">
<div class=lab><span>Scene</span></div>
<div id=scmsg class=hint style="font-size:14px;color:var(--ink);margin-top:10px"></div>
<div id=scwhy class=hint>Scene browses the free scripts on EroScripts and plays the video while cLOVER follows the script.</div>
<div id=scbtns class=chips style="margin-top:12px"></div>
<div id=scsteps class=steps></div>
</div></div>
<div id=scapp style="display:none">
<div class="edge ch"><div class="in ch">
<div class=lab><span>Scene</span><b id=dtst>off</b></div>
<div class=hint>Play a video with a motion graph along the bottom and the machine follows it. Paste a direct video link, a page that has the video on it, or pick a file from this phone. The graph drives the machine between the two depth markers below; speed is capped by the machine itself and nothing on the Ride tab applies here.</div>
<div class=row style="margin-top:12px"><input id=dturl type=url inputmode=url placeholder="https://..." style="flex:3;font:inherit;font-size:15px;padding:12px;background:#0b0a0d;color:var(--ink);border:1px solid #2a2030;min-width:0"><button class="chip ch2" id=dtgo style="flex:1">Open</button></div>
<div class=chips><button class="chip ch2 w2" id=dtfile>Pick a file on this phone</button><button class="chip ch2 w2" id=dtlast style="display:none">Open the last one</button></div>
<div class=hint id=dtmsg style="margin-top:8px"></div>
<div id=dtneed class="need ch2" style="display:none">
<b>This runs inside cLOVER app.</b>
<div class=hint style="margin-top:6px">It has to watch the video frames to read the graph, and a plain browser does not let a page do that for video from another site. In cLOVER app the same page opens the video in a player with the follow controls on top.</div>
<div class=chips style="margin-top:8px"><a class="chip ch2 apklink" href="#" target=_blank rel=noopener>Get the app</a><button class="chip ch2 apkhow">How to install</button></div>
<div class="hint apksteps" style="display:none;margin-top:6px">1. Tap Get the app and download the APK from the releases page.<br>2. Open it. Android asks to allow installs from this source once; allow it.<br>3. Open cLOVER app from your app drawer.<br>Everything else in the app works the same in the browser.</div>
</div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>Depth range</span><b id=ddv>0 to 0<small>in</small></b></div>
<div id=druler class="ruler ch2"></div>
<div class=hint>The bottom of the graph is the left marker, the top of the graph is the right one.</div>
</div></div>
<div class="edge ch"><div class="in ch">
<div class=lab><span>How it reads</span></div>
<div class=hint>Two long horizontal lines with a curve between them and a dot where the curve is read, like the bar along the bottom of most trainer videos. The player finds it on its own; if the picture is letterboxed or the bar is tiny, use full screen in the player. Sync and flip are in the top bar of the player.</div>
</div></div>
</div>
</section>

<div id=status><span id=sttxt>connecting...</span><span><span class=dot id=dot></span><span id=cyc></span></span></div>
<nav>
<button data-t=ride class=sel><svg viewBox="0 0 24 24"><path d="M3 12h4l3-8 4 16 3-8h4"/></svg>Ride</button>
<button data-t=light><svg viewBox="0 0 24 24"><path d="M9 18h6M10 21h4M12 3a6 6 0 0 0-4 10.5c.7.7 1 1.5 1 2.5h6c0-1 .3-1.8 1-2.5A6 6 0 0 0 12 3z"/></svg>Light</button>
<button data-t=music><svg viewBox="0 0 24 24"><path d="M9 18V6l10-2v12"/><circle cx="6.5" cy="18" r="2.5"/><circle cx="16.5" cy="16" r="2.5"/></svg>Music</button>
<button data-t=scene><svg viewBox="0 0 24 24"><rect x="3" y="5" width="18" height="14" rx="2"/><path d="M10 9.5v5l4.5-2.5z"/></svg>Scene</button>
</nav>
<a class=dev href=/dev style="display:none">developer</a>
<script>
const MAXMM=223.5,MINMM=5,IN=25.4,MAXIN=MAXMM/IN;
const AMIN=50,AMAX=20000,LR=Math.log(AMAX/AMIN);
const toA=v=>v<=0?0:Math.round(AMIN*Math.exp(LR*v/1000)),toV=a=>a<=0?0:Math.round(1000*Math.log(a/AMIN)/LR);
const MODES=['Status','Solid','Breathe','Pulse','Heartbeat','Rainbow','Candle','Off'];
const $=id=>document.getElementById(id);
let S={p:0,d:200,a:1000,run:0,ss:0,hold:0,en:0,hm:0,hg:0,hf:0,c:0,m:'',led:[0,255,79,163,5,80,0,40,0],mu:[0,0,0,0,0,0],mp:[50,40,160,20,80,100,100,0,1]};
let led={m:0,r:255,g:79,b:163,s:5,v:80};
let MP={s:50,dl:40,dh:160,pl:20,ph:80,md:100,mpd:100,q:0,lf:1,src:1},DK={lo:0,hi:223.5},holdDk=0;let APK_URL='https://github.com/cloverarose-os/cLOVER/tree/main/app';   // music params: sens, depth lo/hi mm, pace lo/hi %, mixes %, quiet mode, light follow
let sock,alive=0,toastT;const BOARD=new URLSearchParams(location.search).get('board')||'',BH=BOARD||location.hostname,BURL=BOARD?'http://'+BOARD:'';
const now=()=>performance.now();let holdM=0,holdL=0,holdMu=0;
// ---- tabs ----
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('sel',x==b));
 document.querySelectorAll('.tab').forEach(t=>t.classList.toggle('sel',t.id=='t-'+b.dataset.t));try{localStorage.tab=b.dataset.t}catch(e){};if(b.dataset.t=='music'){drawMRuler(),drawDual();if(!APPMIC())musicGate()}if(b.dataset.t=='scene')sceneShow();document.body.classList.toggle('wide',b.dataset.t=='scene'&&sceneMode()=='ext'&&!SHELL());if(b.dataset.t=='ride')drawRuler()});
setTimeout(()=>{try{let t=location.hash.slice(1)||localStorage.tab;if(t=='duet')t='scene';const nb=t&&document.querySelector(`nav button[data-t=${t}]`);if(nb&&t!='ride')nb.click()}catch(e){}},0);   // after the whole script has run
// ---- transport: websocket first, polling only as a fallback ----
let KEY='';try{KEY=localStorage.cloverKey||''}catch(e){}let authed=false,wsFails=0,hidT=0,parked=false;
const KH=()=>KEY?{'X-Clover-Key':KEY}:{};
function setKey(k){KEY=k||'';try{if(KEY)localStorage.cloverKey=KEY;else localStorage.removeItem('cloverKey')}catch(e){}window.dispatchEvent(new Event('clover-key'));if(sock&&sock.readyState===1&&KEY)sock.send('auth '+KEY)}
function send(s){if(sock&&sock.readyState===1)sock.send(s);else fetch(BURL+'/cmd?q='+encodeURIComponent(s),{headers:KH()}).catch(()=>{})}
function connect(){try{sock=new WebSocket('ws://'+BH+':81/');}catch(e){return}
 sock.onopen=()=>{alive=1;wsFails=0;$('dot').classList.add('on');if(KEY)sock.send('auth '+KEY)};
 sock.onclose=()=>{if(!alive)wsFails++;alive=0;$('dot').classList.remove('on');if(!parked)setTimeout(connect,1500)};
 sock.onerror=()=>{try{sock.close()}catch(e){}};
 sock.onmessage=e=>{const d=e.data;if(d==='auth ok'){authed=true;lockUi();return}if(d==='auth no'){authed=false;setKey('');lockUi();return}if(d==='locked'){authed=false;lockUi();return}try{apply(JSON.parse(d))}catch(x){}}}
// a page nobody is looking at gives its connection back after a minute (the board has a limited number) and takes one again when shown
document.addEventListener('visibilitychange',()=>{clearTimeout(hidT);if(document.hidden){hidT=setTimeout(()=>{if(S&&(S.run||S.tk&&S.tk[0]))return;parked=true;try{sock.close()}catch(e){}},60000)}else if(parked){parked=false;connect()}});
function toast(t){let e=$('toastx');if(!e){e=document.createElement('div');e.id='toastx';e.style.cssText='position:fixed;left:50%;bottom:120px;transform:translateX(-50%);background:#211a26;color:#fff;padding:10px 16px;z-index:80;border:1px solid #c2187f;font-size:14px;max-width:90%';document.body.appendChild(e)}e.textContent=t;e.style.display='block';clearTimeout(toastT);toastT=setTimeout(()=>e.style.display='none',3500)}
setInterval(()=>lockUi(),1000);
function lockUi(){const need=!!(S&&S.lk)&&!authed;$('lockbar').style.display=need?'block':'none'}
function apply(s){const keep=S;S=s;
 if(now()<holdM){S.d=keep.d;S.a=keep.a}
 if(!dragD&&Math.abs(S.d-lastD)>0.01){lastD=S.d;drawRuler()}
 if(!dragP&&Math.abs(S.a-lastA)>0.5){lastA=S.a;$('pc').value=toV(Math.min(AMAX,S.a));labP()}
 if(!ledTouch&&now()>holdL){const L=s.led;if(L.slice(0,6).join()!==[led.m,led.r,led.g,led.b,led.s,led.v].join()){led={m:L[0],r:L[1],g:L[2],b:L[3],s:L[4],v:L[5]};ledUI()}}
 if(s.dk&&now()>holdDk&&!dragK){if(s.dk[0]!=DK.lo||s.dk[1]!=DK.hi){DK={lo:s.dk[0],hi:s.dk[1]};drawDRuler()}}
 if(now()>holdMu&&!dragM){const P=s.mp;const cur=[MP.s,MP.dl,MP.dh,MP.pl,MP.ph,MP.md,MP.mpd,MP.q,MP.lf,MP.src];if(P.join()!==cur.join()){MP={s:P[0],dl:P[1],dh:P[2],pl:P[3],ph:P[4],md:P[5],mpd:P[6],q:P[7],lf:P[8],src:P.length>9?P[9]:1};musicUI()}}
 const tk=s.tk||[0,0];$('go').textContent=tk[0]?'FOLLOWING':s.ss?'EASING':s.run&&s.hold?'HOLDING':s.run?'RUNNING':'START';$('go').classList.toggle('on',(!!s.run&&!s.ss)||!!tk[0]);$('dtst').textContent=tk[0]==2?'waiting for the video':tk[0]?'following':'off';
 $('st').textContent=s.ss?'STOPPING':'STOP';$('st').classList.toggle('on',!!s.ss);
 $('sttxt').innerHTML=s.hg?'<b>getting ready</b>':s.hf?'<b>problem</b> '+s.m:!s.en?'motor off':tk[0]==2?'<b>scene</b> waiting for the video':tk[0]?'<b>scene</b> following':s.ss?'<b>easing to a stop</b>':s.run&&s.hold?'<b>holding</b>':s.run?'<b>running</b>':'ready';
 $('cyc').textContent=s.run||s.c?s.c+' strokes':'';
 lmUi(s);nowUi(s);$('status').classList.remove('bad');musicLive(s.mu);tint();mtint()}
let lmHold=0;function lmLab(){$('lmvv').innerHTML=(+$('lmv').value/IN).toFixed(0)+'<small>in/s</small>';$('lmav').innerHTML=(+$('lma').value/9810).toFixed(1)+'<small>g</small>'}
function lmUi(s){const L=s.lm;if(!L||now()<lmHold)return;$('lmv').max=L[2];$('lma').max=L[3];if(+$('lmv').value!=L[0]||+$('lma').value!=L[1]){$('lmv').value=L[0];$('lma').value=L[1];lmLab()}}
function lmSend(){lmHold=now()+1500;lmLab();send('lim v='+$('lmv').value+' a='+$('lma').value)}
let nT0=0,nC0=0,nHist=[];function nowUi(s){const p=Math.max(0,Math.min(MAXMM,s.p||0));$('npos').innerHTML=(p/IN).toFixed(2)+'<small>in</small>';$('ndot').style.left=(p/MAXMM*100)+'%';
 const tk=s.tk||[0,0],mv=!!s.run||!!tk[0];$('ntrack').classList.toggle('idle',!mv);const hi=tk[0]&&s.dk?s.dk[1]:s.d,lo=tk[0]&&s.dk?s.dk[0]:0;$('nrange').style.left=(lo/MAXMM*100)+'%';$('nrange').style.width=(Math.max(0,hi-lo)/MAXMM*100)+'%';
 if(s.run&&!nT0){nT0=now();nC0=s.c||0;nHist=[]}if(!s.run&&nT0){nT0=0}
 if(nT0){const e=Math.floor((now()-nT0)/1000);$('ntime').textContent=Math.floor(e/60)+':'+String(e%60).padStart(2,'0');$('nstk').textContent=Math.max(0,(s.c||0)-nC0);nHist.push([now(),s.c||0]);while(nHist.length>2&&now()-nHist[0][0]>10000)nHist.shift();const a=nHist[0],b=nHist[nHist.length-1];$('nrate').innerHTML=(b[0]-a[0]>2000?Math.round((b[1]-a[1])/((b[0]-a[0])/60000)):0)+'<small>/min</small>'}}
setInterval(()=>{if(!alive&&!parked)fetch(BURL+'/api/ws').then(r=>r.json()).then(j=>{apply(j);if(wsFails>3)$('sttxt').innerHTML='<b>too many cLOVER pages are open</b>: close one to control from here'}).catch(()=>{$('sttxt').textContent="can't reach cLOVER: check its power and that you're on the same Wi-Fi";$('status').classList.add('bad')})},1000);
// ---- buttons ----
$('go').onclick=()=>send('run');
$('st').onclick=()=>{send('stop');$('st').textContent='STOPPING';$('st').classList.add('on');S.ss=1;holdM=now()+600};
// ---- depth ruler (ride) ----
let dragD=0,lastD=-1,dragP=0,lastA=-1,sendT;
const R=$('ruler');
function rulerSvg(w,h,extra){let s='';
 for(let q=0;q<=MAXIN*8;q++){const i=q/8,x=i/MAXIN*w;let L=q%8==0?30:q%4==0?20:q%2==0?13:8;s+=`<line x1="${x}" y1="${h}" x2="${x}" y2="${h-L}" stroke="${q%8==0?'#f3e9f0':'#7f6f7a'}" stroke-width="${q%8==0?2:1}"/>`;
  if(q%8==0)s+=`<text x="${x+4}" y="${h-34}" fill="#9a8a94" font-size="12" font-family="system-ui">${i}</text>`}
 return s+extra}
const mark=(x,h,c)=>`<rect x="${x-2}" y="0" width="4" height="${h}" fill="${c}"/><polygon points="${x-9},0 ${x+9},0 ${x},12" fill="${c}"/>`;
function drawRuler(){const w=R.clientWidth||300,h=R.clientHeight||84,dx=S.d/MAXMM*w;
 R.innerHTML=`<svg viewBox="0 0 ${w} ${h}" preserveAspectRatio="none"><rect id=tt x="0" y="0" width="0" height="${h}" fill="rgba(210,59,78,.22)"/>${rulerSvg(w,h,mark(dx,h,'#ff4fa3'))}</svg>`;
 $('dv').innerHTML=(S.d/IN).toFixed(2)+'<small>in</small>'}
function tint(){const t=$('tt');if(t){const w=R.clientWidth||300;t.setAttribute('width',Math.max(0,Math.min(S.p,MAXMM))/MAXMM*w)}}
function setDepthFromX(x){const w=R.clientWidth||300,mm=Math.max(MINMM,Math.min(MAXMM,x/w*MAXMM));S.d=Math.round(mm*2)/2;drawRuler();queue()}
R.onpointerdown=e=>{dragD=1;R.setPointerCapture(e.pointerId);setDepthFromX(e.clientX-R.getBoundingClientRect().left)};
R.onpointermove=e=>{if(dragD)setDepthFromX(e.clientX-R.getBoundingClientRect().left)};
R.onpointerup=R.onpointercancel=e=>{dragD=0;lastD=S.d;flush()};
// ---- pace ----
const pc=$('pc');
function labP(){$('pv').innerHTML=pc.value==0?'hold':Math.max(1,Math.round(pc.value/10))+'<small>%</small>'}
pc.oninput=()=>{dragP=1;S.a=toA(pc.value);labP();queue()};pc.onchange=()=>{dragP=0;lastA=S.a;flush()};
function queue(){holdM=now()+900;clearTimeout(sendT);sendT=setTimeout(flush,60)}
function flush(){clearTimeout(sendT);holdM=now()+900;send(`set a=${Math.round(S.a)} d=${S.d}`)}
// ---- light ----
let ledTouch=0,ledT;const chips=$('chips');
chips.innerHTML=MODES.map((m,i)=>`<button class="chip ch2" data-i=${i}>${m}</button>`).join('');
chips.onclick=e=>{const b=e.target.closest('.chip');if(!b)return;led.m=+b.dataset.i;ledUI();pushLed()};
const W=$('wheel').getContext('2d'),RW=110;let H=330,SA=0.7;
function hsv(h,s,v){const f=n=>{const k=(n+h/60)%6;return v-v*s*Math.max(Math.min(k,4-k,1),0)};return[f(5),f(3),f(1)].map(x=>Math.round(x*255))}
function rgb2hs(r,g,b){r/=255;g/=255;b/=255;const M=Math.max(r,g,b),m=Math.min(r,g,b),d=M-m;let h=0;if(d){h=M==r?((g-b)/d)%6:M==g?(b-r)/d+2:(r-g)/d+4;h=(h*60+360)%360}return[h,M?d/M:0]}
function wheel(){const im=W.createImageData(220,220);for(let y=0;y<220;y++)for(let x=0;x<220;x++){const dx=x-RW,dy=y-RW,d=Math.hypot(dx,dy);if(d>RW)continue;
 const [r,g,b]=hsv((Math.atan2(dy,dx)*180/Math.PI+360)%360,Math.min(d/RW,1),1),i=(y*220+x)*4;im.data[i]=r;im.data[i+1]=g;im.data[i+2]=b;im.data[i+3]=255}
 W.putImageData(im,0,0);const a=H*Math.PI/180;W.beginPath();W.arc(RW+Math.cos(a)*SA*RW,RW+Math.sin(a)*SA*RW,9,0,7);W.lineWidth=3;W.strokeStyle='#fff';W.stroke();W.strokeStyle='#000';W.lineWidth=1;W.stroke()}
function pick(e){const q=$('wheel').getBoundingClientRect(),x=(e.clientX-q.left)*220/q.width-RW,y=(e.clientY-q.top)*220/q.height-RW;
 H=(Math.atan2(y,x)*180/Math.PI+360)%360;SA=Math.min(Math.hypot(x,y)/RW,1);[led.r,led.g,led.b]=hsv(H,SA,1);if(led.m==0||led.m==7)led.m=1;ledUI();pushLed()}
$('wheel').onpointerdown=e=>{ledTouch=1;$('wheel').setPointerCapture(e.pointerId);pick(e)};$('wheel').onpointermove=e=>{if(e.buttons)pick(e)};$('wheel').onpointerup=()=>{ledTouch=0};
$('br').oninput=()=>{ledTouch=1;led.v=+$('br').value;ledUI();pushLed()};$('br').onchange=()=>{ledTouch=0};
$('sp').oninput=()=>{ledTouch=1;led.s=+$('sp').value;ledUI();pushLed()};$('sp').onchange=()=>{ledTouch=0};
function ledUI(){[H,SA]=rgb2hs(led.r,led.g,led.b);wheel();$('sw').style.background=`rgb(${led.r},${led.g},${led.b})`;$('lm').textContent=MODES[led.m];
 $('br').value=led.v;$('bv').textContent=led.v+'%';$('sp').value=led.s;$('spv').textContent=led.s;document.querySelectorAll('#chips .chip').forEach(c=>c.classList.toggle('sel',+c.dataset.i==led.m))}
function pushLed(){holdL=now()+900;const msg=`led m=${led.m} r=${led.r} g=${led.g} b=${led.b} s=${led.s} v=${led.v}`;clearTimeout(ledT);ledT=setTimeout(()=>{holdL=now()+900;send(msg)},40)}
// ---- music ----
let dragM=0,mT;const MR=$('mruler'),MD=$('mdual');
const PRESETS=[{dl:25,dh:110,pl:10,ph:45,md:70,mpd:70,s:45},{dl:50,dh:180,pl:25,ph:80,md:100,mpd:100,s:50},{dl:20,dh:223.5,pl:20,ph:100,md:100,mpd:100,s:60}];
$('mgo').onclick=async()=>{if(S.mu[0]){send('music off');phoneStop();return}if(!(await phoneStart()))return;send('music on')};
$('mst').onclick=()=>{send('music off');phoneStop();send('stop')};
document.querySelectorAll('.apklink').forEach(a=>a.href=APK_URL);document.querySelectorAll('.apkhow').forEach(b=>b.onclick=()=>{const e=b.closest('div').parentNode.querySelector('.apksteps');e.style.display=e.style.display=='none'?'block':'none'});
// ---- duet: the app opens the video in its player; this tab only hands it the link ----
const SHELL=()=>{try{return !!window.CloverShell&&typeof window.CloverShell.duetUrl=='function'}catch(e){return false}};
function shellInfo(){try{if(!window.CloverShell)return 'browser';const v=typeof window.CloverShell.version=='function'?window.CloverShell.version():(window.CloverShell.version||'?');return 'cLOVER app '+v+(SHELL()?'':' (too old for Duet, update it)')}catch(e){return 'app bridge error: '+e}}
function dtsay(t){$('dtmsg').textContent=t}
function duetOpen(u){if(!u){dtsay('paste a link first');return}try{localStorage.duetLast=u}catch(e){};
 if(SHELL()){dtsay('opening in the player...');try{window.CloverShell.duetUrl(u)}catch(e){dtsay('the app did not open it: '+e)}}else{$('dtneed').style.display='block';dtsay(shellInfo())}}
$('dtgo').onclick=()=>duetOpen($('dturl').value.trim());$('dturl').onkeydown=e=>{if(e.key=='Enter')duetOpen($('dturl').value.trim())};
$('dtfile').onclick=()=>{if(SHELL()){dtsay('pick a video...');try{window.CloverShell.duetFile()}catch(e){dtsay('the app did not answer: '+e)}}else{$('dtneed').style.display='block';dtsay(shellInfo())}};
setTimeout(()=>dtsay(shellInfo()),300);
try{const l=localStorage.duetLast;if(l&&!l.startsWith('content:')){$('dtlast').style.display='';$('dtlast').textContent='Open the last one';$('dtlast').title=l;$('dtlast').onclick=()=>duetOpen(l)}}catch(e){}
// ---- Scene: the extension (Chrome, Edge) or the app brings it; a plain browser is asked to install one ----
const EXT_URL='https://github.com/cloverarose-os/cLOVER/tree/main/chrome';
// what to offer depends on the device: Android gets the app, a computer with Chrome or Edge gets the extension, another
// computer browser is told which browsers work, iPhone and iPad are told Scene is not available there. Only that is shown.
function sceneDevice(){const u=navigator.userAgent||'';if(/Android/i.test(u))return'android';
 if(/iPhone|iPad|iPod/i.test(u)||(/Macintosh/.test(u)&&navigator.maxTouchPoints>1))return'ios';
 if(/Edg\/|Chrome\/|Chromium\//.test(u)&&!/OPR\/|Firefox\//.test(u))return/Windows/.test(u)?'chrome':'chromeother';return'otherdesk'}
function sceneGate(){const d=sceneDevice(),M=$('scmsg'),B=$('scbtns'),T=$('scsteps');T.innerHTML='';B.innerHTML='';$('scwhy').style.display='';
 if(d=='android'){M.textContent='Scene runs in the cLOVER app. Install it and this tab opens there.';
  B.innerHTML=`<a class="chip ch2 cta" href="${APK_URL}" target=_blank rel=noopener>Install the cLOVER app</a>`;
  T.innerHTML='<div>Tap Install and download the APK.</div><div>Open the download. If Android says installs from this source are blocked, tap Settings, turn on Allow from this source, then go back and tap Install.</div><div>Open cLOVER app from your app drawer. It finds cLOVER on its own.</div>'}
 else if(d=='ios'){M.textContent="Scene isn't available on iPhone or iPad.";$('scwhy').textContent='Ride, Light and Music work here as usual.'}
 else if(d=='chrome'){M.textContent='Scene needs the cLOVER extension for this browser.';
  B.innerHTML=`<a class="chip ch2 cta" href="${BURL}/clover-extension.cmd" download="install-cLOVER-extension.cmd">Install the cLOVER extension</a>`;
  T.innerHTML='<div>Click Install. If the browser asks whether to keep the file, choose Keep.</div><div>Open the downloaded file. If Windows warns about it, click More info, then Run anyway. It installs the extension and opens the extensions page.</div><div>There: turn on Developer mode, click Load unpacked, press Ctrl+V and Enter. Come back here and Scene opens.</div>'}
 else if(d=='chromeother'){M.textContent='Scene needs the cLOVER extension for this browser.';
  B.innerHTML=`<a class="chip ch2 cta" href="${BURL}/clover-extension.zip" download="cLOVER-extension.zip">Download the cLOVER extension</a>`;
  T.innerHTML='<div>Click Download and unzip the file somewhere you will keep it.</div><div>Open the extensions page (type chrome://extensions, or edge://extensions in Edge), turn on Developer mode and click Load unpacked.</div><div>Pick the unzipped "cLOVER extension" folder. Come back here and Scene opens.</div>'}
 else{M.textContent='Scene works in Chrome or Edge on a computer, with the cLOVER extension. Open this page in one of those to use it.';$('scwhy').textContent='Ride, Light and Music work here as usual.'}}
// in the cLOVER app (1.8 and later) Scene is the extension's own page, bundled in the app
try{if(window.CloverShell&&typeof CloverShell.sceneUrl=='function'){const u=CloverShell.sceneUrl();if(u)document.documentElement.dataset.cloverExt=u}}catch(e){}
function sceneKey(){const f=$('scframe');try{f&&f.contentWindow&&f.contentWindow.postMessage({__cl:1,kind:'boardKey',key:localStorage.cloverKey||''},'*')}catch(e){}}
window.addEventListener('clover-key',sceneKey);
function sceneMode(){const x=document.documentElement.dataset.cloverExt;return x?'ext':SHELL()?'app':'none'}
function sceneShow(){const m=sceneMode();$('scext').style.display=m=='ext'?'':'none';$('scapp').style.display=m=='app'?'':'none';$('scneed').style.display=m=='none'?'':'none';if(m=='none')sceneGate();
 if(m=='app')drawDRuler();
 if(m=='ext'){const f=$('scframe'),u=document.documentElement.dataset.cloverExt+'#'+(new URLSearchParams(location.search).get('scenehash')||'embed');if(f.dataset.src!==u){f.dataset.src=u;f.onload=sceneKey;f.src=u}}
 const sel=document.querySelector('nav button.sel');document.body.classList.toggle('wide',!!sel&&sel.dataset.t=='scene'&&m=='ext'&&!SHELL());sceneFit()}
// in the app, Scene keeps the logo like the other tabs; its frame fills what is left above the status line and tabs
function sceneFit(){const f=$('scframe');if(!f||!SHELL()||document.body.classList.contains('wide'))return;const r=f.getBoundingClientRect();if(!r.height&&!r.width)return;let below=0;['status','nav'].forEach(id=>{const e=id=='nav'?document.querySelector('nav'):$(id);if(e&&e.offsetHeight){const t=e.getBoundingClientRect().top;if(t>innerHeight/2)below=Math.max(below,innerHeight-t)}});f.style.height=Math.max(320,innerHeight-(r.top+scrollY)-below-8)+'px'}
addEventListener('resize',()=>sceneFit());
window.addEventListener('clover-ext',()=>{const sel=document.querySelector('nav button.sel');if(sel&&sel.dataset.t=='scene')sceneShow()});
// ---- account menu ----
$('acct').onclick=()=>{$('sheet').classList.add('open');lkRender();acRefresh()};$('sheetx').onclick=()=>$('sheet').classList.remove('open');
$('sheet').onclick=e=>{if(e.target.id=='sheet')$('sheet').classList.remove('open')};
let acFw='';
function acRefresh(){fetch(BURL+'/api/state').then(r=>r.json()).then(j=>{acFw=j.version||'';const t=(S.tc||[0,0]);
 $('acinfo').innerHTML=`firmware ${acFw||'?'}`+(S.rr?` · last restart: ${S.rr}`:'')+`<br>${shellInfo()}`+(document.documentElement.dataset.cloverExtVer?` · extension ${document.documentElement.dataset.cloverExtVer}`:'');
 $('acguardst').textContent=S.gd===0?'off':'on';lkRender();$('acback').style.display=j.can_rollback?'':'none';if(j.fw_pending)$('acinfo').innerHTML+='<br>new firmware on trial: kept after 20 seconds of running';
 $('acinfo').innerHTML+=(j.drift_events?`<br>position re-homed after drift: ${j.drift_events} time${j.drift_events==1?'':'s'}`:'');
 $('actcst').textContent=S.tc?(t[0]?'on':'off'):'needs firmware 0.11';
 const fr=fwAtLeast('0.12.0');$('acfactory').disabled=!fr;$('acfactory').querySelector('small').textContent=fr?'Forget Wi-Fi and every setting, then restart into setup.':'Comes with firmware 0.12.'}).catch(()=>{$('acinfo').textContent='cLOVER is not answering'})}
function fwAtLeast(v){const a=(acFw||'0').split('.').map(Number),b=v.split('.').map(Number);for(let i=0;i<3;i++){if((a[i]||0)!=(b[i]||0))return (a[i]||0)>(b[i]||0)}return true}
// ---- owner lock: the owner types the password here; the page keeps only a session key ----
function lkRender(){const lk=!!S.lk;$('lkpw2').style.display='none';$('lkalt').style.display='none';$('lkoff').style.display='none';$('lkpw').style.display='';
 if(!lk){$('lkinfo').textContent='Off: anyone on your Wi-Fi can control cLOVER. Set a password and only signed in phones and computers can. STOP always works for everyone.';$('lkpw').placeholder='choose a password (4 or more characters)';$('lkpw').autocomplete='new-password';$('lkgo').textContent='Turn the lock on'}
 else if(!authed){$('lkinfo').textContent='cLOVER is locked. Sign in to control it from this device.';$('lkpw').placeholder='password';$('lkgo').textContent='Sign in'}
 else{$('lkinfo').textContent='On, and this device is signed in. Lost the password? Hold the BOOT button on the board for 5 seconds.';$('lkpw').style.display='none';$('lkgo').textContent='Sign out on this device';$('lkalt').style.display='';$('lkalt').textContent='Change the password';$('lkoff').style.display=''}}
function lkPost(path,body){return fetch(BURL+path,{method:'POST',headers:Object.assign({'Content-Type':'application/x-www-form-urlencoded'},KH()),body:new URLSearchParams(body)}).then(async r=>({ok:r.ok,text:await r.text()}))}
$('lkgo').onclick=async()=>{const lk=!!S.lk,pw=$('lkpw').value;
 if(lk&&authed&&$('lkpw2').style.display=='none'){setKey('');authed=false;lkRender();lockUi();return}
 if(lk&&authed){const r=await lkPost('/auth/set',{p:$('lkpw2').value});if(r.ok){setKey(r.text);authed=true;$('lkpw2').value='';toast('password changed')}else toast(r.text);lkRender();return}
 const r=await lkPost(lk?'/auth/login':'/auth/set',{p:pw});$('lkpw').value='';if(r.ok){setKey(r.text);authed=true;toast(lk?'signed in':'lock on')}else toast(r.text);setTimeout(()=>{lkRender();lockUi()},400)};
$('lkalt').onclick=()=>{$('lkpw2').style.display='';$('lkgo').textContent='Save the new password';$('lkalt').style.display='none'};
$('lkoff').onclick=async()=>{if(!confirm('Turn the lock off? Anyone on your Wi-Fi will be able to control cLOVER.'))return;const r=await lkPost('/auth/off',{});if(r.ok){setKey('');authed=false;toast('lock off')}else toast(r.text);setTimeout(lkRender,400)};
$('lockbar').onclick=()=>{$('sheet').classList.add('open');acRefresh()};
$('acguard').onclick=()=>{send('guard '+(S.gd?'off':'on'));setTimeout(acRefresh,500)};
$('lmv').oninput=lmLab;$('lma').oninput=lmLab;$('lmv').onchange=lmSend;$('lma').onchange=lmSend;$('lmstd').onclick=()=>{$('lmv').value=1200;$('lma').value=20000;lmSend();toast('machine limits back to standard')};
$('acback').onclick=()=>{if(S&&(S.run||(S.tk&&S.tk[0])||S.hg)){$('acbackst').textContent='Stop cLOVER first, then try again.';return}if(!confirm('Go back to the previous firmware version? cLOVER restarts.'))return;fetch(BURL+'/rollback',{method:'POST',headers:KH()}).then(r=>r.text()).then(t=>{$('acbackst').textContent=t}).catch(()=>{$('acbackst').textContent='cLOVER is restarting.'})};

// ---- updates: the project's version file on GitHub says what is newest; the page fetches the firmware itself and hands it to the board
const UPD_BASE='https://raw.githubusercontent.com/cloverarose-os/cLOVER/main/';
const vNum=v=>String(v||'0').split('.').map(x=>parseInt(x)||0),vNewer=(a,b)=>{const x=vNum(a),y=vNum(b);for(let i=0;i<Math.max(x.length,y.length);i++){if((x[i]||0)!=(y[i]||0))return(x[i]||0)>(y[i]||0)}return false};
let UPD=null;
function shellVer(){try{if(!window.CloverShell)return null;return typeof window.CloverShell.version=='function'?window.CloverShell.version():window.CloverShell.version}catch(e){return null}}
function updFind(V){if(!V)return[];const out=[],fw=acFw||(window.__fwSeen||'');
 if(V.firmware&&fw&&vNewer(V.firmware.version,fw))out.push({k:'fw',name:'Firmware',have:fw,v:V.firmware.version,file:V.firmware.file});
 const ev=document.documentElement.dataset.cloverExtVer;if(V.extension&&ev&&vNewer(V.extension.version,ev))out.push({k:'ext',name:'Browser extension',have:ev,v:V.extension.version,file:V.extension.file});
 const av=shellVer();if(V.app&&av&&vNewer(V.app.version,av))out.push({k:'app',name:'cLOVER app',have:av,v:V.app.version,file:V.app.file});return out}
function updCheck(quiet){const T=$('acchkst');if(!quiet)T.textContent='Checking...';
 return fetch(UPD_BASE+'version.json?t='+Date.now(),{cache:'no-store'}).then(r=>{if(!r.ok)throw new Error(r.status);return r.json()}).then(V=>{UPD=V;try{localStorage.updV=JSON.stringify(V)}catch(e){}if(V.app&&V.app.file)APK_URL=UPD_BASE+V.app.file;
  try{localStorage.updAt=Date.now()}catch(e){}const L=updFind(V);$('acct').classList.toggle('upd',L.length>0);updShow(L);
  if(!quiet)T.textContent=L.length?'Found '+L.length+' update'+(L.length>1?'s':'')+'.':'Everything is up to date (firmware '+(acFw||'?')+').';return L})
 .catch(()=>{if(!quiet)T.textContent="Couldn't reach GitHub. This needs the internet on the phone or computer you are using."})}
function updShow(L){const B=$('updbox');if(!L.length){B.style.display='none';B.innerHTML='';return}B.style.display='block';
 B.innerHTML=L.map(u=>`<div style="margin-bottom:10px"><b>${u.name} ${u.v} is available</b><div class=hint>You have ${u.have}.</div><div class=row><button class="chip ch2 cta" data-upd=${u.k} style="flex:none;padding:12px 18px">${u.k=='fw'?'Install on cLOVER':'Download'}</button></div></div>`).join('')+'<div class=hint id=updst></div><div id=upbar2 style="height:6px;background:#2a2030;display:none"><i style="display:block;height:100%;width:0;background:linear-gradient(90deg,#c2187f,#ff4fa3);transition:width .2s"></i></div>';
 B.querySelectorAll('[data-upd]').forEach(b=>b.onclick=()=>updRun(L.find(u=>u.k==b.dataset.upd)))}
function updRun(u){const T=$('updst');
 if(u.k=='app'){const url=UPD_BASE+u.file;
  if(window.CloverShell&&typeof CloverShell.openExternal=='function'){CloverShell.openExternal(url);T.textContent='Your browser is downloading the new app. Open the download when it finishes and tap Update; your settings stay.';return}
  if(window.CloverShell){T.innerHTML='This copy of the app can\'t start the download by itself (newer ones can). Copy the link, paste it into Chrome, then open the download and tap Update. Your settings stay.<div class=row style="margin-top:8px"><button class="chip ch2 cta" id=updcopy style="flex:none;padding:12px 18px">Copy link</button></div><div class=hint style="word-break:break-all;margin-top:6px">'+url+'</div>';
   $('updcopy').onclick=()=>{const t=document.createElement('textarea');t.value=url;document.body.appendChild(t);t.select();let ok=false;try{ok=document.execCommand('copy')}catch(e){}t.remove();$('updcopy').textContent=ok?'Copied':'Copy failed: hold the link below to copy it'};return}
  location.href=url;return}
 if(u.k=='ext'){T.textContent='Downloading the installer...';fetch(UPD_BASE+u.file,{cache:'no-store'}).then(r=>r.blob()).then(b=>{const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download='install-cLOVER-extension.cmd';document.body.appendChild(a);a.click();a.remove();T.textContent='Open the downloaded file. It updates the extension in place; the page picks it up by itself.'}).catch(()=>{T.textContent="Couldn't download it. Try again in a moment."});return}
 if(S&&(S.run||(S.tk&&S.tk[0])||S.hg)){T.textContent='Stop cLOVER first, then try again.';return}
 if(!confirm('Install firmware '+u.v+' on cLOVER? It restarts when done and homes itself. Keep it plugged in.'))return;
 T.textContent='Downloading firmware '+u.v+'...';const bar=$('upbar2');
 fetch(UPD_BASE+u.file+'?t='+Date.now(),{cache:'no-store'}).then(r=>{if(!r.ok)throw new Error('download '+r.status);return r.blob()}).then(b=>{
  if(b.size<200000||b.size>6500000)throw new Error('the file looks wrong ('+b.size+' bytes)');
  const x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',b,'cLOVER_v'+u.v+'.bin');x.open('POST',BURL+'/update');const k=KH();for(const n in k)x.setRequestHeader(n,k[n]);bar.style.display='block';
  x.upload.onprogress=e=>{if(e.lengthComputable){bar.firstChild.style.width=(e.loaded/e.total*100)+'%';T.textContent='Sending to cLOVER... '+Math.round(e.loaded/e.total*100)+'%'}};
  x.onload=()=>{bar.style.display='none';if(x.status==200&&/ok/.test(x.responseText)){T.textContent='Installed. cLOVER is restarting and will check the new firmware for 20 seconds before keeping it.';setTimeout(()=>{acRefresh();updCheck(true)},45000)}else T.textContent='Not installed: '+(x.responseText||x.status)};
  x.onerror=()=>{bar.style.display='none';T.textContent='The upload was cut off. cLOVER keeps the version it had.'};x.send(fd)})
 .catch(e=>{T.textContent='Not installed: '+e.message})}
$('acchk').onclick=()=>updCheck(false);
// a quiet look once every 12 hours, so the account icon gets a green dot when something new is out
setTimeout(()=>{let last=0,cv=null;try{last=+localStorage.updAt||0;cv=JSON.parse(localStorage.updV||'null')}catch(e){}fetch(BURL+'/api/state').then(r=>r.json()).then(j=>{window.__fwSeen=j.version;if(!acFw)acFw=j.version;if(Date.now()-last>12*3600e3||!cv)updCheck(true);else{UPD=cv;const L=updFind(cv);$('acct').classList.toggle('upd',L.length>0);updShow(L)}}).catch(()=>{})},4000);
$('acfile').onclick=()=>$('upfile').click();
$('upfile').onchange=()=>{const f=$('upfile').files[0];$('upfile').value='';if(!f)return;const T=$('acfilest');if(!/\.bin$/i.test(f.name)||f.size<200000||f.size>6500000){T.textContent='That does not look like a cLOVER firmware file.';return}
 if(S&&(S.run||(S.tk&&S.tk[0])||S.hg)){T.textContent='Stop cLOVER first, then try again.';return}if(!confirm('Update cLOVER with '+f.name+'? It restarts when done. Do not unplug it.'))return;
 const x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',f,f.name);x.open('POST',BURL+'/update');const k=KH();for(const n in k)x.setRequestHeader(n,k[n]);$('upbar').style.display='block';
 x.upload.onprogress=e=>{if(e.lengthComputable){$('upbar').firstChild.style.width=(e.loaded/e.total*100)+'%';T.textContent='Sending... '+Math.round(e.loaded/e.total*100)+'%'}};
 x.onload=()=>{$('upbar').style.display='none';T.textContent=x.status==200&&/ok/.test(x.responseText)?'Done. cLOVER is restarting; this page reconnects by itself.':'Not updated: '+(x.responseText||x.status)};x.onerror=()=>{$('upbar').style.display='none';T.textContent='The upload was cut off. cLOVER keeps the version it had.'};x.send(fd)};
$('acupd').onclick=()=>{send('updwin');toast('update window open for 5 minutes')};
$('acwifi').onclick=()=>{if(!confirm('Forget this Wi-Fi network? cLOVER restarts as the "cLOVER setup" hotspot. Join that hotspot to pick a network.'))return;fetch(BURL+'/forget',{headers:KH()}).catch(()=>{});$('acinfo').textContent='restarting into setup...'};
$('actc').onclick=()=>{const t=S.tc||[0,0];send('tcode '+(t[0]?'off':'on')+' inv='+(t[1]?1:0));setTimeout(acRefresh,600)};
$('acfactory').onclick=()=>{if($('acfactory').disabled)return;if(!confirm('Factory reset? This forgets Wi-Fi and every setting, then restarts into setup.'))return;if(!confirm('Are you sure? This cannot be undone.'))return;fetch(BURL+'/factory',{method:'POST',headers:KH()}).catch(()=>{});$('acinfo').textContent='resetting...'};
// Music needs a microphone, and browsers only allow it on secure pages; the board serves plain HTTP. Say what fits this device.
function musicGate(){const d=sceneDevice();$('appneed').style.display='block';$('abtns').innerHTML='';$('asteps').innerHTML='';
 if(d=='android'){$('amsg').textContent='Music needs the cLOVER app on this phone.';$('awhy').textContent='Browsers block the microphone on this page. The app is the same page with the microphone allowed.';
  $('abtns').innerHTML=`<a class="chip ch2 cta" href="${APK_URL}" target=_blank rel=noopener>Install the cLOVER app</a>`;
  $('asteps').innerHTML='<div>Tap Install and download the APK.</div><div>Open the download. If Android says installs from this source are blocked, tap Settings, turn on Allow from this source, then go back and tap Install.</div><div>Open cLOVER app and allow the microphone when asked.</div>'}
 else if(d=='ios'){$('amsg').textContent="Music isn't available on iPhone or iPad.";$('awhy').textContent='It needs the microphone, and iPhone and iPad browsers block it on this page.'}
 else{$('amsg').textContent="Music isn't available in a computer browser yet.";$('awhy').textContent='It needs a microphone, and browsers block it on this page.'}}
// ---- phone microphone: beat and loudness computed here, streamed to the board as mfeed ----
let ac,an,pstream,pbuf,ptimer,lp1=0,lp2=0,bassSlow=0,bassDev=0,dbFloor=-60,dbCeil=-30,pLast=0,pIbi=[],pBpm=0;
const APPMIC=()=>{try{return window.CloverShell&&typeof window.CloverShell.listen=='function'}catch(e){return false}};
window.cloverMic=why=>{if(S.mu[0])send('music off');$('mtxt').textContent=why=='denied'?'microphone not allowed':'microphone failed';musicGate()};
async function phoneStart(){if(APPMIC()){try{window.CloverShell.listen(true,MP.s);$('appneed').style.display='none';return true}catch(e){}}
 try{if(!navigator.mediaDevices||!navigator.mediaDevices.getUserMedia)throw 0;pstream=await navigator.mediaDevices.getUserMedia({audio:{echoCancellation:false,noiseSuppression:false,autoGainControl:false}})}
 catch(e){musicGate();return false}
 $('appneed').style.display='none';ac=new(window.AudioContext||window.webkitAudioContext)();an=ac.createAnalyser();an.fftSize=2048;ac.createMediaStreamSource(pstream).connect(an);pbuf=new Float32Array(an.fftSize);
 lp1=lp2=bassSlow=bassDev=0;dbFloor=-60;dbCeil=-30;pLast=0;pIbi=[];pBpm=0;clearInterval(ptimer);ptimer=setInterval(phoneTick,50);return true}
function phoneStop(){if(APPMIC()){try{window.CloverShell.listen(false,MP.s)}catch(e){}}clearInterval(ptimer);ptimer=0;if(pstream){pstream.getTracks().forEach(t=>t.stop());pstream=0}if(ac){ac.close();ac=0}}
function phoneTick(){if(!an)return;an.getFloatTimeDomainData(pbuf);const sr=ac.sampleRate,ALP=1-Math.exp(-2*Math.PI*150/sr);let sum=0,bsum=0;
 for(let i=0;i<pbuf.length;i++){const x=pbuf[i];sum+=x*x;lp1+=ALP*(x-lp1);lp2+=ALP*(lp1-lp2);bsum+=lp2*lp2}
 const rms=Math.sqrt(sum/pbuf.length),db=rms>0?20*Math.log10(rms):-120;
 if(db<dbFloor)dbFloor=db;else dbFloor+=0.02;if(db>dbCeil)dbCeil=db;else dbCeil-=0.015;if(dbCeil-dbFloor<20)dbCeil=dbFloor+20;
 const inten=Math.max(0,Math.min(1,(db-dbFloor)/(dbCeil-dbFloor)));
 const bass=Math.sqrt(bsum/pbuf.length);bassSlow+=(bass-bassSlow)*0.04;bassDev+=(Math.abs(bass-bassSlow)-bassDev)*0.04;
 const k=3.2-2.4*(MP.s/100),t=performance.now();let beat=0;
 if(db>dbFloor+10&&bass>bassSlow+k*bassDev+1e-6&&t-pLast>250){if(pLast){pIbi.push(t-pLast);if(pIbi.length>8)pIbi.shift()}pLast=t;beat=1;
  if(pIbi.length>=3){const v=[...pIbi].sort((a,b)=>a-b);let bpm=60000/v[v.length>>1];while(bpm>180)bpm/=2;while(bpm<60)bpm*=2;pBpm=Math.round(bpm)}}
 if(t-pLast>4000)pBpm=0;
 send(`mfeed l=${Math.round(inten*100)} b=${beat} t=${pBpm}`)}
document.addEventListener('visibilitychange',()=>{if(document.hidden&&ptimer&&S.mu&&S.mu[0]){send('music off');phoneStop()}});
document.querySelectorAll('[data-p]').forEach(b=>b.onclick=()=>{Object.assign(MP,PRESETS[+b.dataset.p]);musicUI();pushMusic()});
document.querySelectorAll('[data-lf]').forEach(b=>b.onclick=()=>{MP.lf=+b.dataset.lf;musicUI();pushMusic()});
document.querySelectorAll('[data-q]').forEach(b=>b.onclick=()=>{MP.q=+b.dataset.q;musicUI();pushMusic()});
$('ms').oninput=()=>{dragM=1;MP.s=+$('ms').value;musicUI();pushMusic();if(APPMIC()){try{window.CloverShell.setSens(MP.s)}catch(e){}}};$('ms').onchange=()=>{dragM=0};

function drawMRuler(){const w=MR.clientWidth||300,h=MR.clientHeight||84,lo=MP.dl/MAXMM*w,hi=MP.dh/MAXMM*w;
 MR.innerHTML=`<svg viewBox="0 0 ${w} ${h}" preserveAspectRatio="none"><rect x="${lo}" y="0" width="${hi-lo}" height="${h}" fill="rgba(255,79,163,.13)"/><rect id=mtt x="0" y="0" width="0" height="${h}" fill="rgba(210,59,78,.22)"/>${rulerSvg(w,h,mark(lo,h,'#c2187f')+mark(hi,h,'#ff4fa3'))}</svg>`;
 $('mdv').innerHTML=(MP.dl/IN).toFixed(1)+' to '+(MP.dh/IN).toFixed(1)+'<small>in</small>'}
function mtint(){const t=$('mtt');if(t){const w=MR.clientWidth||300;t.setAttribute('width',Math.max(0,Math.min(S.p,MAXMM))/MAXMM*w)}}
let mWhich=0;
function mSet(x){const w=MR.clientWidth||300,mm=Math.max(MINMM,Math.min(MAXMM,x/w*MAXMM));if(mWhich==0)MP.dl=Math.min(Math.round(mm*2)/2,MP.dh-5);else MP.dh=Math.max(Math.round(mm*2)/2,MP.dl+5);drawMRuler();pushMusic()}
MR.onpointerdown=e=>{dragM=1;MR.setPointerCapture(e.pointerId);const x=e.clientX-MR.getBoundingClientRect().left,w=MR.clientWidth||300,mm=x/w*MAXMM;mWhich=Math.abs(mm-MP.dl)<Math.abs(mm-MP.dh)?0:1;mSet(x)};
MR.onpointermove=e=>{if(dragM&&e.buttons)mSet(e.clientX-MR.getBoundingClientRect().left)};MR.onpointerup=MR.onpointercancel=()=>{dragM=0};
function drawDual(){const w=MD.clientWidth||300,h=MD.clientHeight||44,lo=MP.pl/100*w,hi=MP.ph/100*w;
 MD.innerHTML=`<svg viewBox="0 0 ${w} ${h}" preserveAspectRatio="none"><rect x="0" y="17" width="${w}" height="10" fill="#2a2030"/><rect x="${lo}" y="17" width="${hi-lo}" height="10" fill="#c2187f"/>
 <rect x="${lo-14}" y="6" width="28" height="32" fill="#9a9aa3"/><rect x="${lo-14}" y="6" width="28" height="14" fill="#e9e9ee"/><rect x="${hi-14}" y="6" width="28" height="32" fill="#9a9aa3"/><rect x="${hi-14}" y="6" width="28" height="14" fill="#e9e9ee"/></svg>`;
 $('mpv').innerHTML=MP.pl+' to '+MP.ph+'<small>%</small>'}
let dWhich=0;
function dSet(x){const w=MD.clientWidth||300,p=Math.max(1,Math.min(100,Math.round(x/w*100)));if(dWhich==0)MP.pl=Math.min(p,MP.ph-5);else MP.ph=Math.max(p,MP.pl+5);drawDual();pushMusic()}
MD.onpointerdown=e=>{dragM=1;MD.setPointerCapture(e.pointerId);const x=e.clientX-MD.getBoundingClientRect().left,w=MD.clientWidth||300,p=x/w*100;dWhich=Math.abs(p-MP.pl)<Math.abs(p-MP.ph)?0:1;dSet(x)};
MD.onpointermove=e=>{if(dragM&&e.buttons)dSet(e.clientX-MD.getBoundingClientRect().left)};MD.onpointerup=MD.onpointercancel=()=>{dragM=0};
function musicUI(){$('ms').value=MP.s;$('msv').innerHTML=MP.s+'<small>%</small>';
 document.querySelectorAll('[data-lf]').forEach(b=>b.classList.toggle('sel',+b.dataset.lf==MP.lf));document.querySelectorAll('[data-q]').forEach(b=>b.classList.toggle('sel',+b.dataset.q==MP.q));
 document.querySelectorAll('[data-p]').forEach(b=>{const P=PRESETS[+b.dataset.p];b.classList.toggle('sel',P.dl==MP.dl&&P.dh==MP.dh&&P.pl==MP.pl&&P.ph==MP.ph)});drawMRuler();drawDual()}
function pushMusic(){holdMu=now()+900;const msg=`mset s=${MP.s} dl=${MP.dl} dh=${MP.dh} pl=${MP.pl} ph=${MP.ph} md=100 mp=100 q=${MP.q} lf=${MP.lf} src=1`;clearTimeout(mT);mT=setTimeout(()=>{holdMu=now()+900;send(msg)},50)}
let beatSeen=0;
function musicLive(mu){const on=mu[0],lvl=mu[1]/100,beat=mu[2],bpm=mu[3],quiet=mu[5];
 $('mgo').textContent=on?'LISTENING':'LISTEN';$('mgo').classList.toggle('on',!!on);if(!on&&ptimer)phoneStop();
 $('mlvl').style.width=(on?lvl*100:0)+'%';$('mbpm').innerHTML=(on&&bpm?bpm:'--')+'<small>bpm</small>';
 $('mtxt').textContent=!on?'off':quiet?'quiet':'listening';
 if(beat!=beatSeen){beatSeen=beat;$('beat').classList.add('hit');setTimeout(()=>$('beat').classList.remove('hit'),110)}}
// ---- duet depth range ----
let dragK=0,kWhich=0,kT;const DR=$('druler');
function drawDRuler(){const w=DR.clientWidth||300,h=DR.clientHeight||84,lo=DK.lo/MAXMM*w,hi=DK.hi/MAXMM*w;
 DR.innerHTML=`<svg viewBox="0 0 ${w} ${h}" preserveAspectRatio="none"><rect x="${lo}" y="0" width="${hi-lo}" height="${h}" fill="rgba(255,79,163,.13)"/>${rulerSvg(w,h,mark(lo,h,'#c2187f')+mark(hi,h,'#ff4fa3'))}</svg>`;
 $('ddv').innerHTML=(DK.lo/IN).toFixed(1)+' to '+(DK.hi/IN).toFixed(1)+'<small>in</small>'}
function kSet(x){const w=DR.clientWidth||300,mm=Math.max(0,Math.min(MAXMM,x/w*MAXMM));if(kWhich==0)DK.lo=Math.min(Math.round(mm*2)/2,DK.hi-5);else DK.hi=Math.max(Math.round(mm*2)/2,DK.lo+5);drawDRuler();holdDk=now()+900;clearTimeout(kT);kT=setTimeout(()=>{holdDk=now()+900;send(`dset dl=${DK.lo} dh=${DK.hi}`)},60)}
DR.onpointerdown=e=>{dragK=1;DR.setPointerCapture(e.pointerId);const x=e.clientX-DR.getBoundingClientRect().left,w=DR.clientWidth||300,mm=x/w*MAXMM;kWhich=Math.abs(mm-DK.lo)<Math.abs(mm-DK.hi)?0:1;kSet(x)};
DR.onpointermove=e=>{if(dragK&&e.buttons)kSet(e.clientX-DR.getBoundingClientRect().left)};DR.onpointerup=DR.onpointercancel=()=>{dragK=0};
// ---- clover emblem mirrors the LED (same formulas as the firmware) ----
let cl;fetch('/logo.svg').then(r=>r.text()).then(t=>{$('logo').innerHTML=t;cl=$('cl');sceneFit()}).catch(()=>{});
function level(m,ms,sp){let P,f;switch(m){case 2:P=10000/sp;f=(ms%P)/P;return .04+.96*(.5-.5*Math.cos(6.2832*f));
 case 3:P=10000/sp;f=(ms%P)/P;{const s=Math.sin(3.1416*f);return .03+.97*s**6}
 case 4:P=60000/(40+10*sp);f=(ms%P)/P;return .03+.97*Math.max(Math.exp(-f*f/.0064),.6*Math.exp(-((f-.22)**2)/.0064));default:return 1}}
let cand=.7,ctarget=.7,cnext=0;
function anim(){requestAnimationFrame(anim);if(!cl)return;const ms=performance.now();let r=led.r,g=led.g,b=led.b,v=led.v/100,m=led.m;
 if(S.mu[0]&&MP.lf){const env=S.mu[4]/100,inten=S.mu[1]/100;if(MP.lf==2)[r,g,b]=hsv(280+60*inten,1,1);v=v*(.25+.75*env)}
 else if(m==0){[r,g,b]=S.led.length>6?S.led.slice(6,9):[0,40,0];v=1}
 else if(m==7)v=0;else if(m==5){const P=20000/led.s;[r,g,b]=hsv((ms%P)/P*360,1,1)}
 else if(m==6){if(ms>cnext){ctarget=.45+.55*Math.random();cnext=ms+40+Math.random()*880/led.s}cand+=(ctarget-cand)*.25;v*=cand}
 else v*=level(m,ms,led.s);
 const k=Math.max(v,.06),col=`rgb(${Math.round(r*k)},${Math.round(g*k)},${Math.round(b*k)})`;cl.setAttribute('fill',col);
 cl.style.filter=`drop-shadow(0 0 ${2+10*v}px rgba(${r},${g},${b},${.35+.6*v}))`}
anim();
// ---- init ----
drawRuler();labP();ledUI();musicUI();connect();window.onresize=()=>{drawRuler();drawMRuler();drawDual();drawDRuler()};
if('serviceWorker' in navigator)navigator.serviceWorker.register('/sw.js').catch(()=>{});
</script></body></html>)HTML";

// Logo as an SVG document (also used inline by the app: it fetches this and injects it).
const char LOGO_SVG_HEAD[] PROGMEM = R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="-70 -26 140 52"><path id="cl" d=")SVG";
const char LOGO_SVG_MID[] PROGMEM = R"SVG(" fill="#ff4fa3"/><path d=")SVG";
const char LOGO_SVG_TAIL[] PROGMEM = R"SVG(" fill="#d23b4e"/></svg>)SVG";

const char MANIFEST_JSON[] PROGMEM = R"JSON({"name":"cLOVER app","short_name":"cLOVER","start_url":"/","scope":"/","display":"standalone","orientation":"portrait",
"background_color":"#0b0a0d","theme_color":"#0b0a0d","description":"cLOVER control",
"icons":[{"src":"/icon-192.png","sizes":"192x192","type":"image/png","purpose":"any"},{"src":"/icon-512.png","sizes":"512x512","type":"image/png","purpose":"any maskable"}]})JSON";

// Minimal service worker: network first, keeps the app shell available so the install prompt is offered.
const char SW_JS[] PROGMEM = R"JS(const C='clover-v2';self.addEventListener('install',e=>{self.skipWaiting();e.waitUntil(caches.open(C).then(c=>c.addAll(['/','/logo.svg','/icon-192.png'])))});
self.addEventListener('activate',e=>{e.waitUntil(clients.claim())});
self.addEventListener('fetch',e=>{const u=new URL(e.request.url);if(e.request.method!=='GET'||u.pathname.startsWith('/api')||u.pathname==='/cmd')return;
e.respondWith(fetch(e.request).then(r=>{if(r.ok&&(u.pathname==='/'||u.pathname==='/logo.svg'))caches.open(C).then(c=>c.put(e.request,r.clone()));return r}).catch(()=>caches.match(e.request)))});)JS";

// Developer page: everything at the hardware level. Buried on purpose.
const char PAGE_DEV[] PROGMEM = R"HTML(<!doctype html><html><head><meta name=viewport content="width=device-width,initial-scale=1">
<title>cLOVER developer</title><style>
body{font-family:system-ui,sans-serif;background:#10170f;color:#e8f3e4;max-width:520px;margin:16px auto;padding:0 16px}
h2{margin:6px 0}small{opacity:.6}
button{font-size:17px;padding:13px 6px;border-radius:10px;border:2px solid transparent;background:#2f8f3a;color:#fff;width:100%;transition:transform .06s,filter .06s}
button:active{transform:scale(.94);filter:brightness(1.4)}
button.flash{border-color:#fff;filter:brightness(1.3)}
.row{display:flex;gap:8px;margin:8px 0}.row>*{flex:1}
.stop{background:#c62828;font-size:24px;padding:20px;letter-spacing:2px}
.grey{background:#4a4f49}.inc{background:#22331f}.inc.sel{background:#2f8f3a;border-color:#bfe8b8}
.card{background:#1a2518;border-radius:12px;padding:12px;margin:10px 0}
.lab{display:flex;justify-content:space-between;font-size:14px;opacity:.85}
input[type=range]{width:100%;accent-color:#4caf50}
#st{font-family:ui-monospace,monospace;font-size:14px;line-height:1.5}
#toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);background:#e8f3e4;color:#10170f;padding:10px 16px;border-radius:20px;font-weight:600;opacity:0;transition:opacity .2s}
.bar{height:10px;background:#2b3a28;border-radius:5px;overflow:hidden;margin-top:6px}.bar>div{height:100%;background:#4caf50;width:0}
</style></head><body>
<h2>&#9752; c<b style="color:#d23b4e">LOVER</b> <small>developer &middot; v<span id=ver></span> &middot; <a href="/" style="color:#7dbf78">app</a></small></h2>
<div class=card><div id=st>connecting...</div><div class=bar><div id=pb></div></div></div>
<button class=stop onclick="c('stop','Stopping',this)">STOP</button>
<div class=row><button onclick="c('en','Enabled, homing',this)">Enable + home</button><button onclick="c('home','Homing',this)">Home</button><button class=grey onclick="c('dis','Disabled',this)">Disable</button></div>
<div class=card>
<div class=lab><span>Top speed</span><span id=sv></span></div><input type=range id=sp min=1 max=1200 step=1>
<div class=lab><span>Acceleration</span><span id=av></span></div><input type=range id=ac min=50 max=20000 step=50>
<div class=lab><span>Stroke length</span><span id=kv></span></div><input type=range id=sk min=5 max=223.5 step=0.5>
</div>
<div class=card><div class=lab><span>Jog distance</span><span>mm</span></div>
<div style="background:#4a3a10;border:1px solid #c9a227;border-radius:8px;padding:8px;margin:8px 0;font-size:13px">&#9888; Jog ignores zero and travel limits. It will drive the carriage into the ends if you tell it to. Watch it the whole time and keep a finger near STOP.</div>
<div class=row id=incs></div>
<div class=row><button onclick="jog(-1,this)">&#9664; Back (toward zero)</button><button onclick="jog(1,this)">Forward &#9654;</button></div>
</div>
<div style="font-size:13px;opacity:.75;margin-top:6px">Park the carriage fully back, press Set zero, then Forward must move it out. If Forward moves it in, press Flip direction once.</div>
<div class=row><button class=grey onclick="c('zero','Zero set here',this)">Set zero here (fully back)</button><button class=grey onclick="c('invert','Direction flipped',this)">Flip direction</button></div>
<button onclick="c('test','Test running',this)">Run travel test (0 to stroke length, until STOP)</button>
<div class=card><div class=lab><span>LED (raw)</span><span id=hex>status colors</span></div>
<div style="display:flex;gap:14px;align-items:center;margin-top:8px">
<canvas id=lw width=220 height=220 style="width:180px;height:180px;touch-action:none;border-radius:50%"></canvas>
<div style="flex:1"><div id=sw style="height:56px;border-radius:10px;border:2px solid #3d6b3a;background:#000"></div>
<div class=lab style="margin-top:10px"><span>Brightness</span><span id=bv>100%</span></div><input type=range id=br min=0 max=100 value=100>
<button class=grey style="margin-top:8px" onclick="c('led/auto','Back to status colors',this);hex.textContent='status colors'">Status colors</button></div></div></div>
<div class=row>
<div class=card style="text-align:center"><div class=lab><span>Hall sensor</span></div>
<div id=hl style="width:64px;height:64px;border-radius:50%;margin:10px auto;background:#222;border:3px solid #3d6b3a;transition:background .1s,box-shadow .1s"></div><div id=ht style="font-size:13px">no magnet</div></div>
<div class=card><div class=lab><span>Microphone</span><span id=md>-- dB</span></div>
<div class=bar style="height:22px;margin-top:12px"><div id=mb></div></div><div id=mt style="font-size:13px;margin-top:8px">waiting...</div></div>
</div>
<div id=toast></div>
<script>
const I=[0.01,0.1,1,10,100];let inc=1,T;
incs.innerHTML=I.map(v=>`<button class="inc${v==1?' sel':''}" onclick="si(${v},this)">${v}</button>`).join('');
function si(v,b){inc=v;document.querySelectorAll('.inc').forEach(x=>x.classList.remove('sel'));b.classList.add('sel')}
const toastEl=document.getElementById('toast');
function toast(t){toastEl.textContent=t;toastEl.style.opacity=1;clearTimeout(T);T=setTimeout(()=>toastEl.style.opacity=0,1400)}
function c(path,msg,b){if(b){b.classList.add('flash');setTimeout(()=>b.classList.remove('flash'),250)}
 fetch('/'+path).then(r=>r.text()).then(t=>toast(t=='ok'?'✓ '+msg:'⚠ '+t)).catch(()=>toast('⚠ no reply'))}
function jog(d,b){c('jog?mm='+(d*inc),(d<0?'Back ':'Forward ')+inc+' mm',b)}
let tm;function send(){clearTimeout(tm);tm=setTimeout(()=>fetch(`/set?speed=${sp.value}&accel=${ac.value}&stroke=${sk.value}`),120);lab()}
function lab(){sv.textContent=sp.value+' mm/s';av.textContent=ac.value+' mm/s²';kv.textContent=(+sk.value).toFixed(1)+' mm ('+(sk.value/25.4).toFixed(2)+' in)'}
sp.oninput=send;ac.oninput=send;sk.oninput=send;let first=1;
function poll(){fetch('/api/state').then(r=>r.json()).then(s=>{
 if(first){sp.value=s.speed;ac.value=s.accel;sk.value=s.travel;lab();ver.textContent=s.version;first=0}
 st.innerHTML=`driver: <b>${s.enabled?'ENABLED':'disabled'}</b>${s.homing?' &middot; <b>HOMING</b>':s.busy?' &middot; moving':''}${s.test?' &middot; run, cycles '+s.cycles:''}<br>`+
 `position: <b>${s.pos.toFixed(2)} mm</b> ${s.zeroed?'of '+s.travel+' mm':'(no zero set: limits off)'}${s.invert?' &middot; flipped':''}<br>`+
 `home: ${s.homed?'✓ sensor edge':s.home_failed?'<span style="color:#ff6b6b">FAILED</span>':'not homed'} &middot; slip fixes ${s.slip_fixes} (${s.slip_mm.toFixed(1)} mm) &middot; idle ${s.idle_s}s &middot; ws clients ${s.ws}<br>`+
 `wifi ${s.rssi} dBm &middot; led mode ${s.led_mode} &middot; ${s.msg}`;
 pb.style.width=s.zeroed?(100*s.pos/s.travel)+'%':'0';
 }).catch(()=>st.textContent='no connection')}
let liveBusy=0;
function live(){if(liveBusy)return;liveBusy=1;fetch('/api/live').then(r=>r.json()).then(s=>{liveBusy=0;
 hl.style.background=s.hall?'#7dff6a':'#222';hl.style.boxShadow=s.hall?'0 0 24px #7dff6a':'none';
 ht.textContent=(s.hall?'MAGNET DETECTED':'no magnet')+' · passes '+s.hits;
 if(!s.mic_ok){mt.textContent='⚠ microphone did not start';mb.style.width='0';md.textContent='-- dB'}
 else if(s.mic_flat){mt.textContent='⚠ no data from mic (check SD wire)';mb.style.width='0';md.textContent='-- dB'}
 else if(s.mic_db>-119){let p=Math.max(0,Math.min(100,(s.mic_db+90)*100/90));mb.style.width=p+'%';mb.style.background=p>80?'#e53935':p>55?'#fdd835':'#4caf50';
  md.textContent=s.mic_db.toFixed(0)+' dB';mt.textContent='✓ mic working · clap or talk to see it move'}
 }).catch(()=>{liveBusy=0})}
setInterval(live,120);
const W=lw.getContext('2d'),R=110;let H=0,S=0,lt;
function hsv(h,s,v){const f=n=>{const k=(n+h/60)%6;return v-v*s*Math.max(Math.min(k,4-k,1),0)};return[f(5),f(3),f(1)].map(x=>Math.round(x*255))}
function wheel(){const im=W.createImageData(220,220);for(let y=0;y<220;y++)for(let x=0;x<220;x++){const dx=x-R,dy=y-R,d=Math.hypot(dx,dy);if(d>R)continue;
 const [r,g,b]=hsv((Math.atan2(dy,dx)*180/Math.PI+360)%360,Math.min(d/R,1),1),i=(y*220+x)*4;im.data[i]=r;im.data[i+1]=g;im.data[i+2]=b;im.data[i+3]=255}
 W.putImageData(im,0,0);const a=H*Math.PI/180;W.beginPath();W.arc(R+Math.cos(a)*S*R,R+Math.sin(a)*S*R,8,0,7);W.lineWidth=3;W.strokeStyle='#fff';W.stroke()}
function apply(){const [r,g,b]=hsv(H,S,br.value/100),hx='#'+[r,g,b].map(v=>v.toString(16).padStart(2,'0')).join('');
 sw.style.background=hx;hex.textContent=hx;bv.textContent=br.value+'%';clearTimeout(lt);lt=setTimeout(()=>fetch(`/led?r=${r}&g=${g}&b=${b}`),60)}
function pick(e){const q=lw.getBoundingClientRect(),x=(e.clientX-q.left)*220/q.width-R,y=(e.clientY-q.top)*220/q.height-R;
 H=(Math.atan2(y,x)*180/Math.PI+360)%360;S=Math.min(Math.hypot(x,y)/R,1);wheel();apply()}
lw.onpointerdown=e=>{lw.setPointerCapture(e.pointerId);pick(e)};lw.onpointermove=e=>{if(e.buttons)pick(e)};br.oninput=apply;wheel();
setInterval(poll,300);poll();
</script></body></html>)HTML";
