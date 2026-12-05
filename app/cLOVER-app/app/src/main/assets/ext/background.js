// the extension engine, unchanged, kept in its own scope inside the page
(() => {
// cLOVER Duet, background: the board link and the script engine live here so they outlive any one tab.
// Clients (the app page, content scripts on video pages) talk to it with runtime messages.

const S = {
  host: 'clover.local',
  ws: null, wsOk: false, wsTimer: null,
  board: { p: 0, tk: [0, 0], dk: [0, 223.5], m: '', hm: 0, en: 0 },
  script: null,           // { name, actions: [{at,pos}] sorted, duration }
  scriptName: '',
  invert: false,          // false: script 0 = home, 100 = deep (checked on the machine, 2026-12-04). true: swapped. FLIP toggles it and it is remembered
  syncMs: 0,              // user nudge
  baseLatencyMs: 0,       // how far ahead of the video clock targets are read. Measured on cLOVER (2026-12-04): the board's own feed forward
                           // already keeps it about 20 ms behind its targets, and the picture trails the video clock by a frame or two, so 0 lines up
  follow: false,
  clock: { t: 0, paused: true, at: 0, src: '', title: '', dur: 0 },   // last video clock report
  tickTimer: null, lastSent: 0, lastHold: 0,
  followAt: 0, followFrom: 0,   // when FOLLOW started and where the carriage was: the first 1.5 s blend from there so nothing lurches
  lastCmd: '', dnr: '',
  maxSpeed: 0,             // mm/s, 0 = the machine's own limit. A comfort cap: targets never ask for faster than this
  smooth: true,            // soften reversals: between two turning points move on a sine ease instead of a straight line
  hold: false,
  holdMode: 'still',       // what HOLD does: 'still' waits where it is, 'tease' a slow short stroke on the home side, 'home' eases back home
  inten: 1,                // live intensity: scales the stroke toward the home end (0.2 to 1)
  warmMin: 0,              // warm up: minutes over which depth grows from 30 percent to full after FOLLOW first runs on a script (0 = off)
  holdDrop: 0,             // percent of intensity taken off after each HOLD (0 = off)
  dropMul: 1, followedMs: 0,
  style: 'smooth',         // smooth (sine eased strokes), straight (plain lines between points), step (jump to each point: hard)
  shrink: false,           // Auto depth (off by default, 0.12): strokes past the machine's speed lose depth, and slipping seen at home trims the deep end further
  autoTrim: 0, slipAt: 0, sf: null,   // how much of the depth Auto depth is holding back right now (0 to 0.6), when it last saw a slip, the board's slip count
  fillGaps: false,         // fill script gaps longer than 5 s with a slow mid range stroke (off: some pauses are meant)             // Hold: the machine waits where it is while the video plays on
  syncBy: {},              // sync offset remembered per script
  lastFirst: null, lastFirstAt: 0,
  cloverTabs: new Set(),   // tabs cLOVER opened for a video: the strip shows there whatever the site
};
chrome.storage.session?.get('cloverTabs').then(v => { for (const id of (v?.cloverTabs || [])) S.cloverTabs.add(id); });
chrome.tabs.onRemoved.addListener(id => { if (S.cloverTabs.delete(id)) chrome.storage.session?.set({ cloverTabs: [...S.cloverTabs] }); });

// ---------- board link ----------
function connect() {
  if (S.ws && (S.ws.readyState === 0 || S.ws.readyState === 1)) return;
  try { S.ws = new WebSocket(`ws://${S.host}:81/`); } catch (e) { scheduleReconnect(); return; }
  S.ws.onopen = () => { S.wsOk = true; if (S.boardKey) S.ws.send('auth ' + S.boardKey); broadcast({ type: 'board', board: S.board, ok: true }); };
  S.ws.onclose = () => { S.wsOk = false; if (S.follow) S.followAt = 0;   // the board holds still on its own; when the link is back the blend starts again from wherever it stands
    broadcast({ type: 'board', board: S.board, ok: false }); scheduleReconnect(); };
  S.ws.onerror = () => {};
  S.ws.onmessage = (e) => {
    if (e.data === 'locked') { if (Date.now() - (S.lockSaid || 0) > 10000) { S.lockSaid = Date.now(); broadcast({ type: 'notice', text: 'cLOVER is locked. Open the cLOVER page, tap the account icon and sign in; this browser is then signed in too.' }); } return; }
    if (e.data === 'auth ok' || e.data === 'auth no') return;
    try {
      const j = JSON.parse(e.data);
      { const t = Date.now(), dtb = (t - (S.bAt || 0)) / 1000; if (dtb > 0.015 && dtb < 0.2 && S.board.p != null) { const v = (j.p - S.board.p) / dtb; S.bv = v; } else S.bv = 0; S.bAt = t; }   // carriage speed from the feed
      if (S.follow && S.followAt && j.dk && S.board.dk && (j.dk[0] !== S.board.dk[0] || j.dk[1] !== S.board.dk[1])) reblend();   // a new depth range mid play: ease over to it
      S.board = { p: j.p, tk: j.tk || [0, 0], dk: j.dk || S.board.dk, m: j.m, hm: j.hm, hg: j.hg, tc: j.tc, rr: j.rr, en: j.en, run: j.run, mu: j.mu, lm: j.lm };
      if (j.sf != null) autoDepthFeed(j.sf);
      if (S.follow && !S.followAt) { S.followFrom = S.board.p || 0; if (S.board.tk[0] === 1 && !S.hold && !S.stopped) S.followAt = Date.now(); }   // the board is following now: start the 1.5 s blend from where it stands
      // FOLLOW is on but the board is not tracking (it restarted, or someone pressed its own controls): stand down and say so,
      // rather than re-arming it, because a restarted board has to home first and that would move it unasked
      if (S.follow && !S.board.tk[0] && !S.board.hg && Date.now() - S.trackOnAt > 3000) { if (!S.offSince) S.offSince = Date.now(); else if (Date.now() - S.offSince > 1500) setFollow(false, `cLOVER stopped following (it restarted${S.board.rr && S.board.rr !== 'restart' && S.board.rr !== 'power on' ? ' after a ' + S.board.rr : ''}, or was stopped on the machine). Press FOLLOW to carry on.`); }
      else S.offSince = 0;
      broadcast({ type: 'board', board: S.board, ok: true });
    } catch (_) {}
  };
}
function scheduleReconnect() { clearTimeout(S.wsTimer); S.wsTimer = setTimeout(connect, 2000); }
function send(cmd) { if (S.ws && S.ws.readyState === 1) { S.ws.send(cmd); if (cmd.startsWith('track t=')) S.lastCmd = cmd.slice(8); } }

// ---------- script engine ----------
function loadScript(name, json) {
  // a script value outside 0..100 (broken or hand edited files) is clamped, so nothing can ever reach past the depth range
  // "inverted": true in the file (part of the funscript format) means its author wrote it upside down: flip it back
  const inv = json.inverted === true;
  let acts = (json.actions || []).map(a => { const p = Math.max(0, Math.min(100, +a.pos)); return { at: +a.at, pos: inv ? 100 - p : p }; }).filter(a => isFinite(a.at) && isFinite(a.pos) && a.at >= 0 && a.pos === a.pos && typeof a.pos === 'number').sort((a, b) => a.at - b.at);
  // a point is a turning point when the motion changes direction there (or it is the first or last point)
  for (let i = 0; i < acts.length; i++) { const p = acts[i - 1], q = acts[i + 1]; acts[i].turn = !p || !q || (acts[i].pos - p.pos) * (q.pos - acts[i].pos) <= 0; }
  S.script = { name, actions: acts, duration: acts.length ? acts[acts.length - 1].at : 0 };
  S.dropMul = 1; S.followedMs = 0; S.xf = null;   // a crossfade from the last script's settings must not carry over
  S.scriptName = name; S.clock = { t: 0, paused: true, at: 0, src: '', title: '', dur: 0 }; S.srcs = {};
  if (S.syncBy[name] != null) S.syncMs = S.syncBy[name];
  broadcast({ type: 'state', state: pubState() });
}
// intensity actually in force: the live control, the warm up ramp and what HOLDs have taken off
function effInten() { const warm = S.warmMin > 0 ? 0.3 + 0.7 * Math.min(1, S.followedMs / (S.warmMin * 60000)) : 1; return Math.max(0.1, Math.min(1, S.inten * warm * S.dropMul * (S.shrink ? 1 - S.autoTrim : 1))); }
// Auto depth, the live half: the board counts a slip each time the home sensor shows the carriage is not where the step count says.
// Every new slip while following takes 4 percent more off the deep end (up to 60); 45 quiet seconds give 2 percent back.
function autoDepthFeed(sf) {
  if (S.sf != null && sf > S.sf && S.shrink && S.follow && S.followAt && S.board.tk && S.board.tk[0] === 1) { reblend(); S.autoTrim = Math.min(0.6, S.autoTrim + 0.04 * Math.min(3, sf - S.sf)); S.slipAt = Date.now(); broadcast({ type: 'notice', text: `Auto depth: slipping seen, holding back ${Math.round(S.autoTrim * 100)} percent of the depth` }); }
  S.sf = sf;
  if (S.autoTrim > 0 && (!S.shrink || Date.now() - S.slipAt > 45000)) { if (S.follow && S.followAt) reblend(); S.autoTrim = S.shrink ? Math.max(0, +(S.autoTrim - 0.02).toFixed(2)) : 0; S.slipAt = Date.now(); }
}
function posAt(ms) {   // 0..100, linear between points like every player does
  const a = S.script?.actions; if (!a || !a.length) return null;
  shrinkCheck();
  if (ms <= a[0].at) return a[0].sp;
  if (ms >= a[a.length - 1].at) return a[a.length - 1].sp;
  let lo = 0, hi = a.length - 1;
  while (hi - lo > 1) { const mid = (lo + hi) >> 1; if (a[mid].at <= ms) lo = mid; else hi = mid; }
  const p = a[lo], q = a[hi]; if (S.style === 'step') return q.sp;   // step: the target is simply the next point
  let f = (ms - p.at) / Math.max(1, q.at - p.at);
  if (S.smooth && p.turn && q.turn) f = 0.5 - 0.5 * Math.cos(Math.PI * f);   // stroke between two turning points: ease out and in
  return p.sp + (q.sp - p.sp) * f;
}
// Stroke shortening. The machine (or the top speed) has a limit; a stroke that needs more would make the carriage fall behind
// and lose the beat. Instead each such stroke keeps its timing and loses depth: of the two turning points, the deeper one is
// pulled toward home until the stroke fits. Points between turning points are rescaled with their stroke. Recomputed only
// when the script, the depth range, the limit, smoothing or direction change.
const MACHINE_MAX = 1000, machineMax = () => (S.board.lm && S.board.lm[0] > 0 ? 0.85 * S.board.lm[0] : MACHINE_MAX);   // with machine limits on the board (0.15): 85 percent of its speed limit, the part it reaches under load;   // mm/s the follower reliably reaches with load (measured strokes at 760 mm/s tracked to within 2.6 mm)
function shrinkCheck() {
  if (S.noShrink) return;
  const a = S.script?.actions; if (!a) return;
  const rate = Math.round((S.clock.rate || 1) * 20) / 20, qi = Math.round(effInten() * 20) / 20;
  const [lo, hi] = S.board.dk || [0, 223.5], R = Math.abs(hi - lo) * qi, L = (S.maxSpeed > 0 ? Math.min(S.maxSpeed, machineMax()) : machineMax()) / rate;   // a faster video makes every stroke faster
  const key = `${R}|${L}|${S.smooth}|${S.invert}|${S.shrink}|${S.style}`;
  if (S.script.shrinkKey === key) return;
  S.script.shrinkKey = key;
  for (const x of a) x.sp = x.pos;
  let n = 0;
  if (S.shrink && R > 0) {
    const T = []; for (let i = 0; i < a.length; i++) if (a[i].turn) T.push(i);
    const k = S.smooth ? Math.PI / 2 : 1;                          // a sine eased stroke peaks at pi/2 times its average speed
    const deeper = (x, y) => S.invert ? x < y : x > y;           // script units: default 100 is deep
    for (let pass = 0; pass < 8; pass++) {
      let changed = false;
      for (let j = 1; j < T.length; j++) {
        const A = a[T[j - 1]], B = a[T[j]], dt = (B.at - A.at) / 1000; if (dt <= 0) continue;
        const D = L * dt / (k * R) * 100, d = B.sp - A.sp;
        if (Math.abs(d) > D + 1e-6) { if (deeper(B.sp, A.sp)) B.sp = A.sp + Math.sign(d) * D; else A.sp = B.sp - Math.sign(d) * D; changed = true; }
      }
      if (!changed) break;
    }
    for (let j = 1; j < T.length; j++) {                          // points inside a stroke move with it
      const A = a[T[j - 1]], B = a[T[j]];
      for (let i = T[j - 1] + 1; i < T[j]; i++) { const f = (a[i].pos - A.pos) / ((B.pos - A.pos) || 1); a[i].sp = A.sp + f * (B.sp - A.sp); }
    }
    for (let j = 0; j < T.length; j++) if (Math.abs(a[T[j]].sp - a[T[j]].pos) > 0.5) n++;
  }
  S.script.shortened = n; S.script.turns = a.filter(x => x.turn).length;
  broadcast({ type: 'state', state: pubState() });
}
// Where the script wants to be at ms, in script units. Before the first action the machine rests at home and only glides
// to the first point in the 800 ms before it, so a script whose first point is mid stroke never drags the carriage there early.
const homePos = () => S.invert ? 100 : 0;
function targetPos(ms) {
  const a = S.script?.actions; if (!a || !a.length) return null;
  const first = a[0];
  if (ms < first.at) {
    const w = Math.min(800, first.at); const t0 = first.at - w;
    if (ms <= t0) return homePos();
    shrinkCheck(); return homePos() + (first.sp - homePos()) * ((ms - t0) / w);
  }
  const p = posAt(ms);
  if (!S.fillGaps || p == null) return p;
  // inside a gap longer than 5 s: a slow stroke between 35 and 65, faded in over the first second and out over the last
  let lo = 0, hi = a.length - 1; if (ms >= a[hi].at) return p;
  while (hi - lo > 1) { const mid = (lo + hi) >> 1; if (a[mid].at <= ms) lo = mid; else hi = mid; }
  const g0 = a[lo].at, g1 = a[hi].at; if (g1 - g0 < 5000) return p;
  const k = Math.min(1, (ms - g0) / 1000, (g1 - ms) / 1000); if (k <= 0) return p;
  const fill = 50 + 15 * Math.sin((ms - g0) / 2500 * 2 * Math.PI);
  return p + (fill - p) * k;
}
function toMm(pos) {   // script 0..100 -> mm inside the Duet depth range
  const [lo, hi] = S.board.dk || [0, 223.5];
  const travel = (S.invert ? (100 - pos) / 100 : pos / 100) * effInten();      // default: 0 = home, 100 = deep; warm up and HOLD drop shorten toward home
  const mm = lo + travel * (hi - lo);
  return Math.max(Math.min(lo, hi), Math.min(Math.max(lo, hi), mm));
}
function videoNowMs() {   // the video clock extrapolated from the last report: frozen while paused or buffering, scaled by the playback rate
  const c = S.clock; if (!c.at) return null;
  return (c.paused || c.waiting ? c.t : c.t + (Date.now() - c.at) / 1000 * (c.rate || 1)) * 1000;
}
function tick() {
  if (!S.follow || !S.script) return;
  const now = videoNowMs(); if (now == null) return;
  if (Date.now() - S.clock.at > 8000) { setFollow(false); return; }     // the page went away: stand down
  // paused, or the page went quiet: send nothing. The board holds still on its own once targets stop (1.5 s), and the
  // carriage stays exactly where it is. When play resumes the blend below starts again from wherever that is.
  const live = Date.now() - S.clock.at <= 2000;
  // the video ended: ease home and wait there. HOLD with a pattern: run it while the video plays on
  const park = live && S.clock.ended ? 'home' : (S.hold && S.holdMode !== 'still' && live && !S.clock.paused && !S.clock.waiting ? S.holdMode : null);
  if (park) { holdTick(park); return; }
  S.holdAt = 0;
  if (S.clock.paused || S.clock.waiting || S.hold || Date.now() - S.clock.at > 2000) {
    // the moment the clock stops (pause, buffering, Hold): one target at the carriage's own position so it stops now instead of
    // finishing the last half second of trajectory, then nothing; the board holds still on its own
    if (!S.stopped) { S.stopped = true; send(stopTraj()); }
    if (S.followAt) { S.followAt = 0; S.followFrom = S.board.p || 0; } S.lastFirst = null; return;
  }
  S.stopped = false; S.followedMs += Math.min(500, Date.now() - (S.lastSent || Date.now()));
  const rate = S.clock.rate || 1;   // the look ahead runs in video time
  const lead = S.baseLatencyMs + S.syncMs;
  const xf = S.xf && Date.now() - S.xf.at < 1500 ? S.xf : (S.xf = null);
  const raw = []; for (let k = 0; k < 6; k++) {
    const p = targetPos(now + lead + k * 100 * rate); if (p == null) return; let mm = toMm(p);
    if (xf) { const old = mmUnder(xf.P, now + k * 100 * rate); const f = Math.min(1, (Date.now() + k * 100 - xf.at) / 1500), sm = f * f * (3 - 2 * f); if (old != null) mm = old + (mm - old) * sm; }
    raw.push(+ease(mm, k * 100));
  }
  // speed cap: the first point may move from the last first point by maxSpeed times the time since, each next point by maxSpeed times 0.1 s
  let pts = raw;
  if (S.maxSpeed > 0) {
    pts = []; let prev = S.lastFirst != null ? S.lastFirst : (S.board.p || 0); let step = S.lastFirst != null ? S.maxSpeed * Math.max(0.05, (Date.now() - S.lastFirstAt) / 1000) : S.maxSpeed * 0.1;
    for (const v of raw) { const d = Math.max(-step, Math.min(step, v - prev)); prev += d; pts.push(prev); step = S.maxSpeed * 0.1; }
    S.lastFirst = pts[0]; S.lastFirstAt = Date.now();
  }
  if (pts.some(v => !isFinite(+v))) return;   // never send a target that is not a number
  pts = pts.map(v => (+v).toFixed(1));
  send(`track t=${pts.join(',')} dt=100`);
  S.lastSent = Date.now();
}
// HOLD patterns. 'tease': after the stop, a slow 2.5 s stroke of up to 20 mm toward home from where it stopped, faded in.
// 'home': after the stop, ease home at about 50 mm/s. Releasing HOLD blends back into the script as always.
function holdTick(mode) {
  const now = Date.now(), [lo, hi] = S.board.dk || [0, 223.5];
  if (!S.holdAt) { S.holdAt = now; S.followAt = 0; send(stopTraj()); S.lastFirst = null; return; }
  if (now - S.holdAt < 450) return;                                  // let the stop finish
  if (S.holdFrom == null || S.holdAt !== S.holdFromAt) { S.holdFrom = S.board.p || 0; S.holdFromAt = S.holdAt; }
  const c = S.holdFrom, dirHome = lo <= hi ? -1 : 1, pts = [];
  for (let k = 0; k < 6; k++) {
    const t = (now - S.holdAt - 450 + k * 100) / 1000;
    let x;
    if (mode === 'home') { const T = Math.max(0.8, Math.abs(c - lo) / 50), f = Math.min(1, t / T); x = c + (lo - c) * (0.5 - 0.5 * Math.cos(Math.PI * f)); }
    else { const A = Math.min(20, Math.abs(c - lo)), fade = Math.min(1, t / 1.5); x = c + dirHome * A * fade * (0.5 - 0.5 * Math.cos(2 * Math.PI * t / 2.5)); }
    pts.push(Math.max(Math.min(lo, hi), Math.min(Math.max(lo, hi), x)).toFixed(1));
  }
  send(`track t=${pts.join(',')} dt=100`); S.lastSent = now;
}
// When the clock stops: a stop at STOP_DECEL from where the carriage is and how fast it moves, so it slows to rest instead of
// braking at the machine's full 2 g and stepping back to where the 25 Hz feed last saw it (that position is 20 to 60 ms old).
const STOP_DECEL = 3000;   // mm/s^2, about 0.3 g
function stopTraj() {
  const [lo, hi] = S.board.dk || [0, 223.5], dt = 50;
  // Where the carriage will be when this command lands (about 15 ms), and how fast it moves. While it has been following the
  // script plainly, that is the script itself read about 25 ms late (the board trails its targets by that much); the 25 Hz
  // feed is 20 to 60 ms old, which mid stroke is too stale. Otherwise (blend, speed cap, hold) the feed moved on by its speed.
  // the board is still running the trajectory it was sent, which was read from the clock as it ran; carry that clock on to now
  const pc = !S.clock.paused && !S.clock.waiting ? S.clock : S.playClock;
  const vt = pc && Date.now() - pc.at < 600 ? (pc.t + (Date.now() - pc.at) / 1000 * (pc.rate || 1)) * 1000 : null;
  let x0, v0;
  if (S.followAt && Date.now() - S.followAt > 1600 && !S.maxSpeed && vt != null && S.script) {
    const t = vt + S.baseLatencyMs + S.syncMs + 15 - 25, a = targetPos(t - 10), b = targetPos(t + 10);
    x0 = toMm(targetPos(t)); v0 = (toMm(b) - toMm(a)) / 0.02 * (pc.rate || 1);
  }
  const vf = S.bv || 0, xf = (S.board.p || 0) + vf * ((Date.now() - (S.bAt || Date.now())) + 35) / 1000;   // the feed's own estimate
  if (x0 == null || Math.abs(x0 - xf) > 15) { x0 = xf; v0 = vf; }   // not following the script closely (lagging, capped): trust the feed
  if (Math.abs(v0) < 5) v0 = 0;
  const tStop = Math.abs(v0) / STOP_DECEL, pts = [];
  for (let k = 0; k < 8; k++) {
    const t = Math.min(k * dt / 1000, tStop);
    const x = x0 + v0 * t - Math.sign(v0) * STOP_DECEL * t * t / 2;
    pts.push(Math.max(Math.min(lo, hi), Math.min(Math.max(lo, hi), x)).toFixed(1));
  }
  return `track t=${pts.join(',')} dt=${dt}`;
}
// Anything that moves where the script lands (FLIP, depth range, top speed, shortening, smoothing, lead, sync) starts the
// 1.5 s blend again from where the carriage is, so the change eases in instead of jumping (OSSM had the same jump on Depth changes).
// The old mapping is kept for 1.5 s and the carriage glides from the old path to the new one while both keep moving, so the
// stroke never stops dead or jumps. Call it before the change is applied.
function reblend() {
  if (!S.follow || !S.followAt || !S.script) return;
  S.xf = { at: Date.now(), P: { inten: S.inten, style: S.style, invert: S.invert, dk: (S.board.dk || [0, 223.5]).slice(), lead: S.baseLatencyMs + S.syncMs, sp: S.script.actions.map(a => a.sp), key: S.script.shrinkKey } };
}
function mmUnder(P, ms) {   // where the old mapping would put the carriage at video time ms (without lead)
  const a = S.script.actions, cur = { inten: S.inten, style: S.style, invert: S.invert, dk: S.board.dk, sp: a.map(x => x.sp), key: S.script.shrinkKey };
  S.invert = P.invert; S.inten = P.inten; S.style = P.style; S.board.dk = P.dk; if (P.sp.length === a.length) a.forEach((x, i) => x.sp = P.sp[i]); S.script.shrinkKey = 'frozen'; S.noShrink = true;
  let v = null; try { const t = targetPos(ms + P.lead); v = t == null ? null : toMm(t); }
  finally { S.inten = cur.inten; S.style = cur.style; S.invert = cur.invert; S.board.dk = cur.dk; a.forEach((x, i) => x.sp = cur.sp[i]); S.script.shrinkKey = cur.key; S.noShrink = false; }
  return v;
}
// the first 1.5 s of a follow blend from where the carriage is to where the script wants it, so pressing FOLLOW never lurches
// Until the board reports that it is following (it may home first), targets stay at the carriage's own position.
function ease(mm, aheadMs = 0) {
  if (!S.followAt) return S.followFrom.toFixed(1);
  const k = Math.min(1, (Date.now() + aheadMs - S.followAt) / 1500);
  return (k >= 1 ? mm : S.followFrom + (mm - S.followFrom) * k).toFixed(1);
}
function setFollow(on, notice) {
  S.follow = on; S.offSince = 0;
  if (on) { S.followAt = 0; S.followFrom = S.board.p || 0; S.trackOnAt = Date.now(); }
  if (notice) broadcast({ type: 'notice', text: notice });
  if (on) { send('track on'); if (!S.tickTimer) S.tickTimer = setInterval(tick, 100); }
  else { clearInterval(S.tickTimer); S.tickTimer = null; send('track off'); }
  broadcast({ type: 'state', state: pubState() });
}
function pubState() {
  return { host: S.host, wsOk: S.wsOk, board: S.board, scriptName: S.scriptName, scriptDuration: S.script?.duration || 0, points: S.script?.actions.length || 0,
           invert: S.invert, syncMs: S.syncMs, baseLatencyMs: S.baseLatencyMs, follow: S.follow, clock: S.clock, scriptPos: S.script ? targetPos(videoNowMs() || 0) : null, lastCmd: S.lastCmd, dnr: S.dnr, maxSpeed: S.maxSpeed, smooth: S.smooth, hold: S.hold, fillGaps: S.fillGaps, shrink: S.shrink, autoTrim: S.shrink ? S.autoTrim : 0, lm: S.board.lm || null, holdMode: S.holdMode, inten: S.inten, effInten: effInten(), warmMin: S.warmMin, holdDrop: S.holdDrop, style: S.style, shortened: S.script?.shortened || 0, turns: S.script?.turns || 0, tc: S.board.tc || [0, 0] };
}

// a video page we have a pairing for: load its script without being asked (follow still needs the button)
async function autoPair(src) {
  const v = await chrome.storage.local.get(['lib', 'pairs']);
  const id = (v.pairs || {})[src]; const e = id && (v.lib || {})[id];
  if (e && e.name !== S.scriptName) { try { loadScript(e.name, JSON.parse(e.text)); } catch (_) {} }
}

// ---------- messaging ----------
const ports = new Set();
function broadcast(msg) { for (const p of ports) { try { p.postMessage(msg); } catch (_) { ports.delete(p); } } }
chrome.runtime.onConnect.addListener(port => {
  ports.add(port);
  port.postMessage({ type: 'state', state: pubState() });
  port.onDisconnect.addListener(() => ports.delete(port));
  port.onMessage.addListener(async (m) => {
    switch (m.type) {
      case 'clock': {
        // several frames can report (the site's page, its embedded player, its ad frames). Follow one: the shallowest frame
        // showing a real video (over 20 s), the biggest first. Reports from anything else are kept for the choice but not followed.
        const nowMs = Date.now(); S.srcs = S.srcs || {};
        S.srcs[m.src || ''] = { at: nowMs, depth: m.depth || 0, area: m.area || 0, dur: m.dur || 0 };
        const sd = S.script?.duration || 0, real = d => d > 20 || (sd > 3000 && d > 3 && Math.abs(d * 1000 - sd) < 0.3 * sd + 2500);   // a short clip counts when it is about as long as the script
        const cands = Object.entries(S.srcs).filter(([s, v]) => nowMs - v.at < 3000 && (real(v.dur) || v.depth === 0)).sort((a, b) => (a[1].depth - b[1].depth) || (b[1].area - a[1].area));
        const chosen = cands.length ? cands[0][0] : (m.src || '');
        if ((m.src || '') !== chosen) break;
        const newSrc = (m.src || '') !== S.clock.src;
        // a seek while following: ease from where the carriage is instead of snapping to the new spot
        const expect = videoNowMs();
        if (S.follow && S.followAt && !m.paused && expect != null && !newSrc && Math.abs(m.t * 1000 - expect) > 1500) { S.followAt = Date.now(); S.followFrom = S.board.p || 0; }
        if (!newSrc && S.clock.at && Math.abs((m.rate || 1) - (S.clock.rate || 1)) > 0.01) reblend();   // a new video speed eases in
        if (!S.clock.paused && !S.clock.waiting && S.clock.at) S.playClock = S.clock;   // the last clock that was running: the board's targets were read from it
        S.clock = { t: m.t, paused: m.paused, ended: !!m.ended, waiting: !!m.waiting, rate: m.rate || 1, at: Date.now(), src: m.src || '', title: m.title || '', dur: m.dur || 0 };
        if (newSrc && S.clock.src && S.clock.src !== 'local' && !m.depth && !m.fromApp) autoPair(S.clock.src);
        const stopped = m.paused || !!m.waiting, wasStopped = S.clockStopped; S.clockStopped = stopped;
        if (Date.now() - S.lastSent > 150 || (stopped && !wasStopped)) tick();   // a pause acts at once, not at the next tick
        broadcast({ type: 'clock', clock: S.clock }); break; }
      case 'follow': setFollow(!!m.on); break;
      case 'stop': {   // first STOP: stop following, the board eases home. Another STOP within 4 s: halt right where it is
        const again = Date.now() - (S.lastStop || 0) < 4000; S.lastStop = Date.now();
        if (S.follow) setFollow(false); else send(again ? 'halt' : 'stop');
        break; }
      case 'home': send('home'); break;
      case 'sync': if (Math.abs((m.ms | 0) - S.syncMs) > 150) reblend(); S.syncMs = Math.max(-2000, Math.min(2000, m.ms | 0)); if (S.scriptName) S.syncBy[S.scriptName] = S.syncMs; chrome.storage.local.set({ syncMs: S.syncMs, syncBy: S.syncBy }); broadcast({ type: 'state', state: pubState() }); break;
      case 'hold': if (S.hold && !m.on && S.holdDrop > 0) { reblend(); S.dropMul = Math.max(0.2, S.dropMul * (1 - S.holdDrop / 100)); } S.hold = !!m.on; if (!S.hold) { S.holdAt = 0; S.holdFrom = null; S.followAt = 0; S.stopped = false; } tick(); broadcast({ type: 'state', state: pubState() }); break;
      case 'tune': if (m.maxSpeed != null || m.smooth != null || m.shrink != null || m.fillGaps != null || m.inten != null || m.style) reblend();
         if (m.warmMin != null) S.warmMin = Math.max(0, Math.min(30, +m.warmMin || 0)); if (m.holdDrop != null) S.holdDrop = Math.max(0, Math.min(50, +m.holdDrop || 0));
        if (m.style) { S.style = ['smooth', 'straight', 'step'].includes(m.style) ? m.style : 'smooth'; S.smooth = S.style === 'smooth'; } else if (m.smooth != null) S.style = m.smooth ? 'smooth' : 'straight'; if (m.maxSpeed != null) S.maxSpeed = Math.max(0, +m.maxSpeed || 0); if (m.smooth != null) S.smooth = !!m.smooth; if (m.fillGaps != null) S.fillGaps = !!m.fillGaps; if (m.shrink != null) { S.shrink = !!m.shrink; if (!S.shrink) S.autoTrim = 0; } if (m.holdMode) S.holdMode = ['still', 'tease', 'home'].includes(m.holdMode) ? m.holdMode : 'still'; chrome.storage.local.set({ maxSpeed: S.maxSpeed, smooth: S.smooth, fillGaps: S.fillGaps, autoDepth: S.shrink, holdMode: S.holdMode, inten: S.inten, warmMin: S.warmMin, holdDrop: S.holdDrop, style: S.style }); shrinkCheck(); broadcast({ type: 'state', state: pubState() }); break;
      case 'invert': if (S.invert !== !!m.on) reblend(); S.invert = !!m.on; chrome.storage.local.set({ invert: S.invert }); broadcast({ type: 'state', state: pubState() }); break;
      case 'host': S.host = m.host || 'clover.local'; chrome.storage.local.set({ host: S.host }); try { S.ws?.close(); } catch (_) {} connect(); break;
      case 'loadScript': loadScript(m.name, m.json); break;
      case 'unloadScript': S.script = null; S.scriptName = ''; S.clock = { t: 0, paused: true, at: 0, src: '', title: '', dur: 0 }; S.srcs = {}; if (S.follow) setFollow(false); else broadcast({ type: 'state', state: pubState() }); break;
      case 'cmd': send(m.cmd); break;
      case 'lead': reblend(); S.baseLatencyMs = Math.max(0, Math.min(600, m.ms | 0)); chrome.storage.local.set({ baseLatencyMs: S.baseLatencyMs }); broadcast({ type: 'state', state: pubState() }); break;
      case 'getState': port.postMessage({ type: 'state', state: pubState() }); break;
    }
  });
});

// ---------- fetch helpers for the app page (run here so the app page can stay a plain extension page) ----------
// Discourse rate limits bursts (429): wait and try again twice before giving up. Other HTTP errors are reported by status
async function fetchRetry(url, init) {
  for (let attempt = 0; ; attempt++) {
    const r = await fetch(url, { credentials: 'include', ...init });
    if (r.status === 429 && attempt < 2) { const wait = +(r.headers.get('Retry-After') || 0) * 1000 || 1500 * (attempt + 1); await new Promise(res => setTimeout(res, wait)); continue; }
    if (!r.ok) throw new Error('HTTP ' + r.status + (r.status === 403 ? ' (signed in?)' : r.status === 429 ? ' (too many requests, slow down a moment)' : ''));
    return r;
  }
}
chrome.runtime.onMessage.addListener((m, sender, reply) => {
  if (m.type === 'fetchText') { fetchRetry(m.url, {}).then(r => r.text()).then(t => reply({ ok: true, text: t })).catch(e => reply({ ok: false, error: String(e.message || e) })); return true; }
  if (m.type === 'fetchJson') { fetchRetry(m.url, { headers: { 'Accept': 'application/json' } }).then(r => r.json()).then(j => reply({ ok: true, json: j })).catch(e => reply({ ok: false, error: String(e.message || e) })); return true; }
  if (m.type === 'postForm') { const fd = new FormData(); for (const [k, v] of Object.entries(m.fields || {})) fd.set(k, v); fetch(m.url, { method: 'POST', body: fd, credentials: 'include' }).then(async r => reply({ ok: true, text: await r.text(), url: r.url })).catch(e => reply({ ok: false, error: String(e.message || e) })); return true; }
  if (m.type === 'frameRule') {   // let the app page frame a video site: strip the headers that forbid framing, and give the host the Referer it expects, for that tab only
    const tabId = sender.tab?.id; S.dnr = `frameRule tab ${tabId}`; if (!tabId) { reply({ ok: false, error: 'no tab id' }); return; }
    if (!chrome.declarativeNetRequest) { S.dnr += ' no DNR api'; reply({ ok: false, error: 'no declarativeNetRequest' }); return; }
    let origin = ''; try { origin = new URL(m.url || '').origin; } catch (_) {}
    const rid = 1000 + (tabId % 100000) * 2;   // rule ids must be small positive ints; tab ids are huge
    try {
    const rules = [{ id: rid, priority: 1,
      action: { type: 'modifyHeaders', responseHeaders: [{ header: 'x-frame-options', operation: 'remove' }, { header: 'content-security-policy', operation: 'remove' }, { header: 'content-security-policy-report-only', operation: 'remove' }, { header: 'cross-origin-opener-policy', operation: 'remove' }] },
      condition: { tabIds: [tabId], resourceTypes: ['sub_frame'] } }];
    if (origin) rules.push({ id: rid + 1, priority: 1,
      action: { type: 'modifyHeaders', requestHeaders: [{ header: 'Referer', operation: 'set', value: origin + '/' }] },
      condition: { tabIds: [tabId], resourceTypes: ['sub_frame', 'media', 'xmlhttprequest', 'other'], excludedRequestDomains: ['eroscripts.com', 'discuss.eroscripts.com', 'eroscripts-discourse.eroscripts.com'] } });
    chrome.declarativeNetRequest.updateSessionRules({ removeRuleIds: [rid, rid + 1], addRules: m.bare ? [] : rules }).then(async () => { const all = await chrome.declarativeNetRequest.getSessionRules(); S.dnr = `rules ${all.length} for tab ${tabId}`; reply({ ok: true }); }).catch(e => { S.dnr = 'rule error ' + (e.message || e); reply({ ok: false, error: String(e.message || e) }); });
    } catch (e) { S.dnr = 'rule threw ' + (e.message || e); reply({ ok: false, error: String(e.message || e) }); }
    return true;
  }
  if (m.type === 'openTab') { chrome.tabs.create({ url: m.url, active: true }).then(t => { if (m.clover) { S.cloverTabs.add(t.id); chrome.storage.session?.set({ cloverTabs: [...S.cloverTabs] }); } reply({ ok: true, id: t.id }); }); return true; }
  if (m.type === 'boardKey') { if (m.key !== S.boardKey) { S.boardKey = m.key || ''; chrome.storage.local.set({ boardKey: S.boardKey }); if (S.ws && S.ws.readyState === 1 && S.boardKey) S.ws.send('auth ' + S.boardKey); } return; }
  if (m.type === 'amCloverTab') { reply({ yes: !!(sender.tab && S.cloverTabs.has(sender.tab.id)) }); return; }
});

chrome.storage.local.remove('devBridgeUntil');   // no test bridge in this build
// the icon opens the cLOVER app on the board, on Scene; if the board can't be reached, the Scene page on its own
chrome.action.onClicked.addListener(() => { chrome.tabs.create({ url: S.wsOk ? `http://${S.host || 'clover.local'}/#scene` : chrome.runtime.getURL('app.html') }); });
// the app page reloads the extension when its files are newer than the loaded manifest; bring the page back afterwards
chrome.storage.local.get('reopenAfterReload').then(v => { if (v.reopenAfterReload) { chrome.storage.local.remove('reopenAfterReload'); chrome.tabs.create({ url: v.reopenAfterReload, active: true }); } });
chrome.storage.local.get(['host', 'invert', 'syncMs', 'baseLatencyMs', 'dirV', 'maxSpeed', 'smooth', 'syncBy', 'fillGaps', 'leadV', 'autoDepth', 'holdMode', 'inten', 'warmMin', 'holdDrop', 'style', 'boardKey']).then(v => {  if (v.warmMin) S.warmMin = v.warmMin; if (v.holdDrop) S.holdDrop = v.holdDrop; if (v.style) S.style = v.style; if (v.boardKey) S.boardKey = v.boardKey; if (v.autoDepth != null) S.shrink = !!v.autoDepth; if (v.holdMode) S.holdMode = v.holdMode; if (v.leadV !== 2) { v.baseLatencyMs = 0; chrome.storage.local.set({ baseLatencyMs: 0, leadV: 2 }); } if (v.fillGaps != null) S.fillGaps = !!v.fillGaps; if (v.maxSpeed != null) S.maxSpeed = v.maxSpeed; if (v.smooth != null) S.smooth = !!v.smooth; if (!v.style) S.style = S.smooth ? 'smooth' : 'straight'; S.smooth = S.style === 'smooth'; if (v.syncBy) S.syncBy = v.syncBy; if (v.host) S.host = v.host; if (v.dirV === 3 && v.invert != null) S.invert = !!v.invert; else { S.invert = false; chrome.storage.local.set({ invert: false, dirV: 3 }); } if (v.syncMs != null) S.syncMs = v.syncMs; if (v.baseLatencyMs != null) S.baseLatencyMs = v.baseLatencyMs; connect(); });
// keep the worker alive while something is connected (the clock traffic does this on its own while a video plays)
chrome.alarms.create('keepalive', { periodInMinutes: 0.4 });
chrome.alarms.onAlarm.addListener(() => { if (!S.wsOk) connect(); });

// unpacked only: see which rules fire (for the debug line)
try { chrome.declarativeNetRequest.onRuleMatchedDebug?.addListener(info => { S.dnr += ` | hit ${info.rule.ruleId} ${info.request.type} ${new URL(info.request.url).hostname}`; if (S.dnr.length > 300) S.dnr = S.dnr.slice(-300); }); } catch (_) {}

})();
