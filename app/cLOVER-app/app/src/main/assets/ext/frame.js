// cLOVER app: runs at the start of every frame inside Scene's player (injected by the app). It gives the extension's
// content script the few chrome.* calls it uses, carried to the Scene page above it with postMessage. Nothing is
// added to the site's own globals: the content script gets its own `chrome`.
(function () {
  if (window === window.top) return;                                   // the board's page itself
  var EXT = 'http://appassets.androidplatform.net';
  if (location.origin === EXT) return;                                 // the Scene page (it has the full shim)
  var ups = []; for (var w = window.parent; w; w = w.parent) { ups.push(w); if (w === w.parent) break; }
  var post = function (m) { m.__cl = 1; m.url = location.href; ups.forEach(function (u) { try { u.postMessage(m, '*'); } catch (_) {} }); };
  var replies = {}, ports = {}, seq = 0;
  window.addEventListener('message', function (e) {
    var m = e.data; if (!m || m.__cl !== 1) return;
    if (m.kind === 'reply' && replies[m.id]) { var f = replies[m.id]; delete replies[m.id]; f(m.resp); }
    else if (m.kind === 'pmsg' && ports[m.pid]) ports[m.pid].onMessage._a.forEach(function (f) { f(m.msg); });
    else if (m.kind === 'pclose' && ports[m.pid]) { var p = ports[m.pid]; delete ports[m.pid]; p.onDisconnect._a.forEach(function (f) { f(p); }); }
  });
  var L = function () { var a = []; return { addListener: function (f) { a.push(f); }, removeListener: function (f) { var i = a.indexOf(f); if (i >= 0) a.splice(i, 1); }, _a: a }; };
  var tag = Math.random().toString(36).slice(2);
  var chrome = { runtime: {
    id: 'clover', lastError: undefined,
    getURL: function (p) { return EXT + '/ext/' + String(p || '').replace(/^\//, ''); },
    getManifest: function () { return { version: '0.13.2' }; },
    sendMessage: function (msg, cb) { var id = tag + (++seq); if (typeof cb === 'function') replies[id] = cb; post({ kind: 'msg', id: id, msg: msg }); },
    connect: function (info) {
      var pid = tag + (++seq);
      var p = { name: (info && info.name) || '', onMessage: L(), onDisconnect: L(),
        postMessage: function (msg) { post({ kind: 'pmsg', pid: pid, msg: msg }); },
        disconnect: function () { delete ports[pid]; post({ kind: 'pclose', pid: pid }); } };
      ports[pid] = p; post({ kind: 'connect', pid: pid, name: p.name }); return p;
    }
  } };
  var run = function () {
    // cLOVER Scene, content script on a video page: streams the video's clock to the engine and shows a small
// control strip over the page so you never have to leave it. Nothing here touches the page's own player.
(() => {
  if (window.__cloverDuet) return;
  // the cLOVER app served by the board (or a page on this computer while developing): tell it Scene is available here
  if (window.top === window && /(^|\.)local$|^localhost$|^127\.|^10\.|^192\.168\.|^172\.(1[6-9]|2\d|3[01])\./.test(location.hostname)) {
    const relayKey = () => { try { chrome.runtime.sendMessage({ type: 'boardKey', key: localStorage.cloverKey || '' }); } catch (_) {} };   // the owner's sign in on this page also unlocks the extension's link to the board
    relayKey(); window.addEventListener('clover-key', relayKey);
    document.documentElement.dataset.cloverExt = chrome.runtime.getURL('app.html'); document.documentElement.dataset.cloverExtVer = chrome.runtime.getManifest().version;
    window.dispatchEvent(new Event('clover-ext'));
  }
  // two places this runs: the top of a known video site (strip + clock), or inside the cLOVER player's frame (clock only)
  const inFrame = window.top !== window;
  const anc = location.ancestorOrigins || []; const framedByUs = inFrame && anc.length > 0 && String(anc[0]) === new URL(chrome.runtime.getURL('')).origin;   // the player's own frame: its parent is the cLOVER page (alone, or inside the board's app)
  const VIDEO_SITE = /youtube\.com\/(watch|shorts)|youtu\.be\/|hypnotube\.com\/video\/|pornhub\.com\/view_video|rule34video\.com\/video\/|iwara\.tv\/video\/|hanime1\.me\/watch|pmvhaven\.com\/video\/|hmvmania\.com\/video\/|xvideos\.com\/video|spankbang\.com\/.*\/video\/|xhamster\.com\/videos\/|redgifs\.com\/watch\/|motherless\.com\/|eporner\.com\/video|xnxx\.com\/video|youporn\.com\/watch|thisvid\.com\/videos|noodlemagazine|fapello|tnaflix\.com\/|porntrex\.com\/video|hqporner\.com\/hdporn|camwhores\.tv\/videos|gofile\.io\/d\/|mega\.nz\/file|bunkr/;
  if (inFrame && !framedByUs) return;
  if (!inFrame && !VIDEO_SITE.test(location.href)) {   // any other site: only in a tab cLOVER opened for a video
    chrome.runtime.sendMessage({ type: 'amCloverTab' }, r => { if (chrome.runtime.lastError || !r?.yes) return; watchAgeGate(); start(); });
    return;
  }
  // A plain "I am 18 / Enter" page is the user saying they are an adult: inside the cLOVER player and in tabs cLOVER opened,
  // that one click is made for them. Anything that asks for an account, a sign in, an ID or a form is left alone.
  function ageClickThrough() {
    const GATE = /(18|eighteen)\s*(\+|years|yrs|or older|or over)|adults? only|of legal age|are you (over|at least) 18|age (verification|check|confirmation)|adult content|i am an adult/i;
    const WALL = /create (a |an |your |free )?account|sign ?up|log ?in|sign ?in|register|verify (your age )?(with|using|via|by)|upload|government|photo id|\bid card\b|selfie|credit card|face scan|yoti|ondato|go\.cam|allpasstrust/i;
    const POS = /^(yes,? )?(i ?(am|'m) (18|over 18|over eighteen|an adult|of (legal )?age)(,? (enter|continue)[^]*)?|i am 18 (years old )?or older|i'm 18 or older|enter( the)?( site| website)?|enter( now)?|i agree,? enter|agree (and|&) (enter|continue)|i understand(,? enter)?|continue|18\+? ?enter|yes,? enter|yes)$/i;
    const btns = [...document.querySelectorAll('button, a, [role=button], input[type=button], input[type=submit]')].filter(e => { const r = e.getBoundingClientRect(); return r.width > 20 && r.height > 10; });
    for (const b of btns) {
      const t = (b.innerText || b.value || '').trim().replace(/\s+/g, ' '); if (!t || t.length > 48 || !POS.test(t)) continue;
      let box = b, txt = ''; for (let k = 0; k < 8 && box.parentElement; k++) { box = box.parentElement; txt = box.innerText || ''; if (txt.length > 80) break; }
      if (txt.length > 4000 || !GATE.test(txt) || WALL.test(txt)) continue;   // must be an age notice, and not an account or ID wall
      b.click(); return true;
    }
    return false;
  }
  function watchAgeGate() { let n = 0, clicks = 0; const t = setInterval(() => { if (++n > 25 || clicks >= 2) return clearInterval(t); if (ageClickThrough()) clicks++; }, 800); }
  if (framedByUs) watchAgeGate();
  else if (!inFrame) chrome.runtime.sendMessage({ type: 'amCloverTab' }, r => { if (!chrome.runtime.lastError && r?.yes) watchAgeGate(); });
  start();
  function start() {
  if (window.__cloverDuet) return;
  window.__cloverDuet = true;
  let port = null, state = null, video = null, lastSent = 0;
  const title = (document.querySelector('h1')?.textContent || document.title).trim().replace(/\s*-\s*Videos\s*-\s*Hypnotube$/i, '');

  function connectPort() {
    port = chrome.runtime.connect({ name: 'video' });
    port.onMessage.addListener(m => { if (m.type === 'state') { state = m.state; render(); } if (m.type === 'board') { if (state) { state.board = m.board; state.wsOk = m.ok; } render(); } });
    port.onDisconnect.addListener(() => { port = null; setTimeout(connectPort, 1000); });
  }
  connectPort();

  function findVideo() {
    const vs = [...document.querySelectorAll('video')].filter(v => v.getBoundingClientRect().width > (inFrame ? 40 : 100) || v.readyState > 0);
    vs.sort((a, b) => b.getBoundingClientRect().width - a.getBoundingClientRect().width);
    return vs[0] || null;
  }
  function report(force) {
    if (!port) return;
    const v = findVideo(); if (!v) return;
    if (v !== video) { video = v; ['play', 'pause', 'seeking', 'seeked', 'ratechange', 'waiting', 'playing'].forEach(ev => v.addEventListener(ev, () => report(true))); }
    const now = Date.now(); if (!force && now - lastSent < 100) return; lastSent = now;
    const r = v.getBoundingClientRect();
    try { port.postMessage({ type: 'clock', t: v.currentTime, paused: v.paused || v.ended, ended: !!v.ended, waiting: v.readyState < 3 || v.seeking, rate: v.playbackRate || 1, dur: isFinite(v.duration) ? v.duration : 0, src: location.href.split('?')[0], title, depth: framedByUs ? anc.length : 0, area: Math.round(r.width * r.height) }); } catch (_) {}
  }
  setInterval(() => report(false), 100);

  if (framedByUs) {
    // inside the cLOVER player: start the site's main video by itself and let it fill the frame with plain controls.
    // The app page can switch back to the whole site page ("site view"). The clock is reported above as everywhere.
    let started = false;
    const css = document.createElement('style');
    css.textContent = 'html.clover-focus,html.clover-focus body{overflow:hidden!important;background:#000!important}' +
      'html.clover-focus video.clover-main{position:fixed!important;inset:0!important;width:100vw!important;height:100vh!important;max-width:none!important;max-height:none!important;' +
      'z-index:2147483647!important;background:#000!important;object-fit:contain!important;transform:none!important;margin:0!important;padding:0!important;visibility:visible!important;opacity:1!important;pointer-events:auto!important}' +
      // everything else on the page disappears and takes no clicks; the video's parents lose anything that would trap a fixed element
      'html.clover-focus body *:not(.clover-main){visibility:hidden!important;pointer-events:none!important}' +
      'html.clover-focus .clover-anc{transform:none!important;filter:none!important;perspective:none!important;contain:none!important;will-change:auto!important;backdrop-filter:none!important;clip-path:none!important;mask:none!important}';
    (document.head || document.documentElement).appendChild(css);
    const setFocus = on => { const v = video || findVideo(); document.documentElement.classList.toggle('clover-focus', !!(on && v)); if (v) { v.classList.toggle('clover-main', !!on); if (on) v.controls = true; for (let a = v.parentElement; a && a !== document.documentElement; a = a.parentElement) a.classList.toggle('clover-anc', !!on); } };
    window.addEventListener('message', e => {
      if (!e.data) return;
      if (e.data.__cloverView) setFocus(e.data.__cloverView === 'video');
      const cmd = e.data.__cloverCmd, v = video; if (!cmd || !v) return;   // keys and seeking from the cLOVER page
      if (cmd === 'toggle') v.paused ? v.play().catch(() => {}) : v.pause();
      if (cmd === 'rel') v.currentTime = Math.max(0, Math.min((v.duration || 1e9) - 0.5, v.currentTime + e.data.dt));
      if (cmd === 'seek') v.currentTime = e.data.t;
      if (cmd === 'rate') v.playbackRate = Math.max(0.25, Math.min(2, +e.data.r || 1));
    });
    let tries = 0, poked = false, kicked = false;
    setInterval(() => {
      if (!framedByUs) return;   // nested frames are usually ads: never start or enlarge them
      const v = findVideo(); if (started) return;
      // some players load nothing until their own big play button is pressed: press it once, after giving the page 3 s
      if (++tries > 7 && !poked && (!v || v.readyState < 1)) { poked = true; const b = document.querySelector('.fp-play, .fp-ui, .vjs-big-play-button, .plyr__control--overlaid, .jw-icon-display, .jw-display-icon-container, .ytp-large-play-button, .mejs__overlay-play, button[aria-label="Play" i], .play-button, .video-play, #play-button'); if (b) { try { b.click(); } catch (_) {} } }
      if (!v) return;
      // still nothing loaded after 5 s: ask the video itself to start (players that wait for a press load on play)
      if (tries > 12 && !kicked && v.readyState < 1 && (v.currentSrc || v.src || v.querySelector('source'))) { kicked = true; v.play().catch(() => { v.muted = true; v.play().catch(() => {}); }); }
      // the main video, not a short pre roll: over 20 s, or about as long as the script that is loaded (short clips are real videos too)
      const sd = (state && state.scriptDuration) || 0, d = v.duration || 0;
      if (v.readyState >= 1 && (d > 20 || (sd > 3000 && d > 3 && Math.abs(d * 1000 - sd) < 0.3 * sd + 2500))) {
        started = true; video = video || v; setFocus(true);
        v.play().catch(() => { v.muted = true; v.play().then(() => document.addEventListener('pointerdown', () => { v.muted = false; }, { once: true, capture: true })).catch(() => {}); });
        try { chrome.runtime.sendMessage({ type: 'frameVideo', dur: v.duration, host: location.hostname }); } catch (_) {}
      }
    }, 400);
    return;
  }

  // ---- the strip ----
  const bar = document.createElement('div'); bar.id = 'clover-duet-bar';
  bar.innerHTML = `
    <span class="cd-logo">c<b>LOVER</b></span>
    <span class="cd-script" title="">no script</span>
    <button class="cd-btn cd-follow">FOLLOW</button>
    <button class="cd-btn cd-minus" title="read earlier">−</button><span class="cd-sync">0 ms</span><button class="cd-btn cd-plus" title="read further ahead">+</button>
    <button class="cd-btn cd-flip" title="swap which end of the script is home">FLIP</button>
    <button class="cd-btn cd-stop">STOP</button>
    <span class="cd-status"></span>
    <button class="cd-btn cd-find" title="open the cLOVER browser on this title">find script</button>
    <button class="cd-x" title="hide">×</button>`;
  document.documentElement.appendChild(bar);
  const $ = s => bar.querySelector(s);
  $('.cd-follow').onclick = () => port?.postMessage({ type: 'follow', on: !(state && state.follow) });
  $('.cd-stop').onclick = () => port?.postMessage({ type: 'stop' });
  $('.cd-minus').onclick = () => port?.postMessage({ type: 'sync', ms: (state?.syncMs || 0) - 50 });
  $('.cd-plus').onclick = () => port?.postMessage({ type: 'sync', ms: (state?.syncMs || 0) + 50 });
  $('.cd-flip').onclick = () => port?.postMessage({ type: 'invert', on: !(state && state.invert) });
  $('.cd-find').onclick = () => chrome.runtime.sendMessage({ type: 'openTab', url: chrome.runtime.getURL('app.html') + '#find=' + encodeURIComponent(title) + '&video=' + encodeURIComponent(location.href.split('?')[0]) });
  $('.cd-x').onclick = () => bar.classList.toggle('cd-min');

  function render() {
    if (!state || framedByUs) return;   // inside the player there is no strip to draw
    const sc = $('.cd-script'); sc.textContent = state.scriptName ? state.scriptName.replace(/\.funscript$/i, '') : 'no script'; sc.title = state.scriptName || '';
    const f = $('.cd-follow'); f.textContent = state.follow ? 'FOLLOWING' : 'FOLLOW'; f.classList.toggle('on', !!state.follow); f.disabled = !state.scriptName;
    $('.cd-sync').textContent = (state.syncMs > 0 ? '+' : '') + state.syncMs + ' ms';
    $('.cd-flip').classList.toggle('on', !!state.invert);
    const b = state.board || {}; const tk = b.tk || [0, 0];
    $('.cd-status').textContent = !state.wsOk ? 'machine offline' : tk[0] === 1 ? `following · ${Math.round(b.p)} mm` : tk[0] === 2 ? 'waiting' : (b.m || 'ready');
    bar.classList.toggle('cd-live', tk[0] === 1);
  }
  }
})();

  };
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', run, { once: true }); else run();
})();
