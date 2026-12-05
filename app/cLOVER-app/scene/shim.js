// cLOVER app: lets the Chrome extension's Scene (app.js and background.js, unchanged) run inside the Android app.
// It stands in for the chrome.* calls they make: storage (IndexedDB), the message bus between the page, its engine and
// the video frames, tabs (the phone's browser), alarms, and the header rule that lets video sites play in a frame.
// Requests to other sites go through the app (CloverNet), which adds the EroScripts sign in, like the extension does.
(() => {
  if (window.chrome && chrome.runtime && chrome.runtime.id) return;   // a real extension: nothing to do
  const EXT = location.origin, BASE = EXT + '/ext/';
  const VERSION = '__EXT_VERSION__';
  const later = f => setTimeout(f, 0);
  const listeners = () => { const a = []; return { addListener: f => a.push(f), removeListener: f => { const i = a.indexOf(f); if (i >= 0) a.splice(i, 1); }, hasListener: f => a.includes(f), _a: a }; };

  // ---- native requests (the app adds cookies, so the EroScripts sign in works) ----
  const pending = new Map(); let nid = 0;
  const net = window.CloverNet;
  if (net) net.onmessage = e => { let m; try { m = JSON.parse(e.data); } catch (_) { return; } const p = pending.get(m.id); if (p) { pending.delete(m.id); p(m); } };
  const native = (cmd, args) => new Promise((res, rej) => { if (!net) return rej(new Error('no CloverNet')); const id = ++nid; pending.set(id, res); net.postMessage(JSON.stringify(Object.assign({ id, cmd }, args))); setTimeout(() => { if (pending.delete(id)) rej(new Error('timed out')); }, 45000); });
  const b64ToBytes = b => { const s = atob(b || ''); const u = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i); return u; };
  const origFetch = window.fetch.bind(window);
  window.fetch = async (input, init = {}) => {
    const url = new URL(typeof input === 'string' ? input : input.url, location.href);
    if (url.origin === EXT || url.protocol === 'blob:' || url.protocol === 'data:') return origFetch(input, init);
    let body = init.body, ctype = '';
    if (body instanceof FormData) { const p = new URLSearchParams(); for (const [k, v] of body.entries()) p.append(k, String(v)); body = p.toString(); ctype = 'application/x-www-form-urlencoded'; }
    else if (body instanceof URLSearchParams) { body = body.toString(); ctype = 'application/x-www-form-urlencoded'; }
    const headers = {}; new Headers(init.headers || {}).forEach((v, k) => { headers[k] = v; }); if (ctype && !headers['content-type']) headers['content-type'] = ctype;
    const r = await native('fetch', { url: url.href, method: init.method || 'GET', headers, body: body == null ? null : String(body) });
    if (r.error) throw new TypeError('Failed to fetch: ' + r.error);
    // EroScripts answers 404 (not 403) for lists that are only open to members
    if (url.hostname.endsWith('eroscripts.com') && (r.status === 403 || r.status === 401 || (r.status === 404 && /^\/(c|tags\/c|t)\//.test(url.pathname)))) signInBanner();
    return new Response(r.status === 204 || r.status === 304 ? null : b64ToBytes(r.body), { status: r.status, statusText: r.statusText || '', headers: r.headers || {} });
  };
  const signIn = () => native('signIn', {}).then(() => location.reload());
  window.cloverSignIn = signIn;
  // signed out? say so at once, before an empty list does
  later(() => window.fetch('https://discuss.eroscripts.com/session/current.json').then(r => { if (r.status !== 200) signInBanner(); }).catch(() => {}));
  // links that would open a new tab in Chrome open in the phone's browser (the app has no tabs)
  document.addEventListener('click', e => { const a = e.target.closest && e.target.closest('a[target="_blank"]'); if (!a || !/^https?:/.test(a.href)) return; e.preventDefault(); native('openExternal', { url: a.href }).catch(() => {}); }, true);
  let bannerShown = false;
  function signInBanner() {
    if (bannerShown) return; bannerShown = true;
    const d = document.createElement('div');
    d.style.cssText = 'position:fixed;left:10px;right:10px;top:10px;z-index:99999;background:#2a1420;color:#fff;padding:14px 16px;font:14px system-ui;box-shadow:0 8px 30px rgba(0,0,0,.6);display:flex;gap:12px;align-items:center';
    d.innerHTML = '<span style="flex:1">Sign in to EroScripts once so Scene can list and load scripts. Your sign in stays in this app.</span><button style="background:#ff4fa3;color:#fff;border:0;padding:10px 14px;font-weight:700">SIGN IN</button><button style="background:transparent;color:#bbb;border:0;font-size:18px">×</button>';
    d.children[1].onclick = signIn;
    d.children[2].onclick = () => { d.remove(); };
    (document.body || document.documentElement).appendChild(d);
  }

  // ---- storage.local on IndexedDB (scripts and heat strips can pass what localStorage holds) ----
  const changed = listeners();
  let dbp = null;
  const db = () => dbp || (dbp = new Promise((res, rej) => { const r = indexedDB.open('clover-ext', 1); r.onupgradeneeded = () => r.result.createObjectStore('kv'); r.onsuccess = () => res(r.result); r.onerror = () => rej(r.error); }));
  const tx = async (mode, fn) => { const d = await db(); return new Promise((res, rej) => { const t = d.transaction('kv', mode); const st = t.objectStore('kv'); const out = fn(st); t.oncomplete = () => res(out && out.result !== undefined ? out.result : out); t.onerror = () => rej(t.error); }); };
  const keysOf = k => k == null ? null : typeof k === 'string' ? [k] : Array.isArray(k) ? k : Object.keys(k);
  const cbify = (p, cb) => { if (typeof cb === 'function') p.then(v => cb(v), () => cb(undefined)); return p; };
  const local = {
    get(k, cb) {
      return cbify((async () => {
        const want = keysOf(k), out = {};
        const d = await db();
        await new Promise((res, rej) => {
          const t = d.transaction('kv', 'readonly'), st = t.objectStore('kv');
          if (want) want.forEach(key => { const r = st.get(key); r.onsuccess = () => { if (r.result !== undefined) out[key] = r.result; }; });
          else { const r = st.openCursor(); r.onsuccess = () => { const c = r.result; if (c) { out[c.key] = c.value; c.continue(); } }; }
          t.oncomplete = res; t.onerror = () => rej(t.error);
        });
        if (k && typeof k === 'object' && !Array.isArray(k)) for (const key of Object.keys(k)) if (!(key in out)) out[key] = k[key];
        return out;
      })(), cb);
    },
    set(obj, cb) {
      return cbify((async () => {
        const old = await local.get(Object.keys(obj));
        await tx('readwrite', st => { for (const [key, v] of Object.entries(obj)) st.put(v, key); });
        const ch = {}; for (const [key, v] of Object.entries(obj)) ch[key] = { oldValue: old[key], newValue: v };
        later(() => changed._a.forEach(f => f(ch, 'local')));
      })(), cb);
    },
    remove(k, cb) { return cbify(tx('readwrite', st => { keysOf(k).forEach(key => st.delete(key)); }).then(() => {}), cb); },
    clear(cb) { return cbify(tx('readwrite', st => { st.clear(); }).then(() => {}), cb); }
  };
  const mem = {};
  const session = { get: (k, cb) => cbify(Promise.resolve(Object.fromEntries((keysOf(k) || Object.keys(mem)).filter(x => x in mem).map(x => [x, mem[x]]))), cb), set: (o, cb) => cbify(Promise.resolve(void Object.assign(mem, o)), cb) };

  // ---- message bus: this page, its engine (background.js, same page) and the video frames ----
  const onMessage = listeners(), onConnect = listeners();
  const pageSender = { id: 'clover', url: location.href, tab: { id: 1 }, frameId: 0 };
  function dispatch(msg, sender, reply) {   // like chrome.runtime.onMessage: the first listener that answers wins
    let done = false, keep = false; const answer = v => { if (!done) { done = true; reply(v); } };
    for (const f of onMessage._a.slice()) { try { if (f(msg, sender, answer) === true) keep = true; } catch (e) { console.error(e); } }
    if (!keep) later(() => answer(undefined));
  }
  function makePort(name, sender, deliver, onClose) {
    const p = { name, sender, onMessage: listeners(), onDisconnect: listeners(), _open: true,
      postMessage: m => { if (p._open) deliver(JSON.parse(JSON.stringify(m))); },
      disconnect: () => { if (!p._open) return; p._open = false; onClose && onClose(); } };
    return p;
  }
  function localPair(name, sender) {   // two ends in this page
    let a, b;
    a = makePort(name, sender, m => later(() => b._open && b.onMessage._a.forEach(f => f(m, b))), () => later(() => { b._open = false; b.onDisconnect._a.forEach(f => f(b)); }));
    b = makePort(name, sender, m => later(() => a._open && a.onMessage._a.forEach(f => f(m, a))), () => later(() => { a._open = false; a.onDisconnect._a.forEach(f => f(a)); }));
    return [a, b];
  }
  // video frames talk to this page with postMessage (the frame side is in the app's injected content shim)
  const framePorts = new Map();
  window.addEventListener('message', e => {
    const m = e.data; if (!m || m.__cl !== 1) return;
    const src = e.source, sender = { id: 'clover', url: m.url || '', origin: e.origin, tab: { id: 1 }, frameId: 1 };
    if (m.kind === 'msg') dispatch(m.msg, sender, resp => { try { src.postMessage({ __cl: 1, kind: 'reply', id: m.id, resp }, '*'); } catch (_) {} });
    else if (m.kind === 'connect') {
      const key = m.pid;
      const end = makePort(m.name, sender, msg => { try { src.postMessage({ __cl: 1, kind: 'pmsg', pid: key, msg }, '*'); } catch (_) { gone(); } }, () => { try { src.postMessage({ __cl: 1, kind: 'pclose', pid: key }, '*'); } catch (_) {} });
      const gone = () => { if (!end._open) return; end._open = false; framePorts.delete(key); end.onDisconnect._a.forEach(f => f(end)); };
      end._gone = gone; end._src = src; framePorts.set(key, end);
      onConnect._a.forEach(f => f(end));
    } else if (m.kind === 'pmsg') { const end = framePorts.get(m.pid); if (end && end._open) end.onMessage._a.forEach(f => f(m.msg, end)); }
    else if (m.kind === 'pclose') { const end = framePorts.get(m.pid); if (end) end._gone(); }
    else if (m.kind === 'boardKey') dispatch({ type: 'boardKey', key: m.key || '' }, pageSender, () => {});
  });
  setInterval(() => { for (const end of framePorts.values()) if (!end._src || end._src.closed) end._gone(); }, 3000);   // frames that went away

  const rules = [];
  window.chrome = {
    runtime: {
      id: 'clover', lastError: undefined,
      getURL: p => BASE + String(p || '').replace(/^\//, ''),
      getManifest: () => ({ version: VERSION, name: 'cLOVER' }),
      reload: () => location.reload(),
      onMessage, onConnect,
      sendMessage: (msg, cb) => { const p = new Promise(res => dispatch(msg, pageSender, res)); if (typeof cb === 'function') p.then(cb); return p; },
      connect: (info = {}) => { const [mine, theirs] = localPair(info.name || '', pageSender); later(() => onConnect._a.forEach(f => f(theirs))); return mine; }
    },
    storage: { local, session, onChanged: changed },
    tabs: {
      create: ({ url }) => { native('openExternal', { url }).catch(() => {}); return Promise.resolve({ id: 1000 + (++nid) }); },
      onRemoved: listeners(), query: () => Promise.resolve([])
    },
    alarms: { create: (name, info = {}) => { const ms = (info.periodInMinutes || info.delayInMinutes || 1) * 60000; setInterval(() => chrome.alarms.onAlarm._a.forEach(f => f({ name })), ms); }, onAlarm: listeners() },
    action: { onClicked: listeners() },
    declarativeNetRequest: {
      updateSessionRules: ({ removeRuleIds = [], addRules = [] }) => {
        for (const id of removeRuleIds) { const i = rules.findIndex(r => r.id === id); if (i >= 0) rules.splice(i, 1); }
        rules.push(...addRules);
        // the extension adds "frame this site" with the site's own Referer; the app does the same for the frames it loads
        const ref = addRules.flatMap(r => r.action?.requestHeaders || []).find(h => /^referer$/i.test(h.header));
        return ref ? native('frameRule', { origin: ref.value }).then(() => {}) : Promise.resolve();
      },
      getSessionRules: () => Promise.resolve(rules.slice())
    }
  };
})();
