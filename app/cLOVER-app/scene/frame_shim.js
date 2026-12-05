// cLOVER app: runs at the start of every frame inside Scene's player (injected by the app). It gives the extension's
// content script the few chrome.* calls it uses, carried to the Scene page above it with postMessage. Nothing is
// added to the site's own globals: the content script gets its own `chrome`.
(function () {
  if (window === window.top) return;                                   // the board's page itself
  var EXT = '__EXT_ORIGIN__';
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
    getManifest: function () { return { version: '__EXT_VERSION__' }; },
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
    /*__CONTENT_JS__*/
  };
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', run, { once: true }); else run();
})();
