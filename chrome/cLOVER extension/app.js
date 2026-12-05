// cLOVER Duet, the browse screen. Everything listed here is a free script post on EroScripts that carries a .funscript file.
// Click one: the script loads, the video plays right here (direct file where the host allows it, the host's own player
// in a frame otherwise), and cLOVER follows.
const APP_VERSION = '0.13.2';   // when the files on disk are newer than what Chrome loaded, reload the extension once and come back
// Inside the board's cLOVER app (Scene tab) this page runs in a frame. Only a page from the local network may host it.
const EMBED = window.top !== window;
if (EMBED) { const host = (() => { try { return new URL(location.ancestorOrigins?.[0] || document.referrer || 'x:').hostname; } catch (_) { return ''; } })();
  if (!/(^|\.)local$|^localhost$|^127\.|^10\.|^192\.168\.|^172\.(1[6-9]|2\d|3[01])\./.test(host)) { document.documentElement.innerHTML = ''; throw new Error('Scene only runs inside the cLOVER app on your own network'); }
  document.documentElement.classList.add('embed'); }
if (chrome.runtime.getManifest().version !== APP_VERSION && !EMBED) { chrome.storage.local.set({ reopenAfterReload: location.href }).then(() => chrome.runtime.reload()); }
const ES = 'https://discuss.eroscripts.com';
// the cLOVER app signs in inside itself; in Chrome the forum's own page opens in a tab
const esSignIn = () => { if (typeof window.cloverSignIn === 'function') window.cloverSignIn(); else chrome.tabs.create({ url: ES + '/login' }); };
const $ = s => document.querySelector(s);
const esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const sleep = ms => new Promise(r => setTimeout(r, ms));
const DEBUG = /debug/.test(location.hash), NOFOLLOW = /nofollow/.test(location.hash);

// ---------- where a video lives ----------
const PLAYABLE = /hypnotube\.com\/video\//;                                                                   // direct MP4 from the page
const DIRECT = /pixeldrain\.com\/u\/|catbox\.moe\/|\.(mp4|webm|m4v|mov)(\?|$)/i;                               // a file a <video> can play
const PAID = /patreon\.com|subscribestar|manyvids\.com|payhip\.com|fanvue|onlyfans\.com|fansly\.com|gumroad\.com|sexlikereal\.com|vrbangers\.com|povr\.com|naughtyamerica|czechvr|virtualrealporn|wankzvr|badoinkvr|vrporn\.com|clips4sale|iwantclips|loyalfans|\/\/(www\.)?x\.com\/|twitter\.com|pornhubpremium|adulttime|brazzers|realitykings|vixen\.com|blacked\.com|tushy\.com|deeper\.com|faphouse/;
const FILEHOST = /mega\.nz|gofile\.io|drive\.google|dropbox\.com|mediafire\.com|bunkr|cyberdrop|1fichier|workupload|anonfiles|krakenfiles|filedot|terabox/;
const UTILITY = /discord|github|ko-fi|thehandy|funscript\.io|handyfeeling|buymeacoffee|scriptaxis|imgur|reddit\.com|wikipedia|youtube\.com\/@|youtube\.com\/channel|youtube\.com\/c\/|aliexpress|shop\.|amazon\./;
const TABONLY = /youtube\.com\/(watch|shorts)|youtu\.be\//;   // refuses to run inside the player (YouTube wants a web referrer); opens in a tab with the strip instead
function hostKind(u) { if (!u) return 'none'; if (PAID.test(u)) return 'paid'; if (PLAYABLE.test(u)) return 'play'; if (DIRECT.test(u)) return 'direct'; if (TABONLY.test(u)) return 'tab'; if (FILEHOST.test(u)) return 'dl'; return 'site'; }
const KIND_RANK = { play: 0, direct: 1, site: 2, tab: 3, dl: 4, paid: 5, none: 9 };
// among links of the same kind, a page that is a video beats a profile, channel or search page
const VIDEO_PATH = /\/video\/|\/videos\/[^/]*\d|\/watch|viewkey=|\/v\/|\/view\/|\/embed\/|\/d\/|\/file\/|\/u\/|\/play|\.mp4|\/clip|\/movies\/|\/post\/|\/posts\/\d|\/gif\//i;
const PROFILE_PATH = /\/members?\/|\/users?\/|\/channels?\/|\/model\/|\/pornstars?\/|\/uploader|\/profile|\/@|\/search|\/tags?\/|\/categories\/|\/playlists?\/|\/folder\//i;
const linkScore = u => (VIDEO_PATH.test(u) ? 2 : 0) - (PROFILE_PATH.test(u) ? 2 : 0) + (/\d{3,}/.test(u) ? 1 : 0);
const labelFor = it => it.kind === 'coll' ? `${it.count} script${it.count === 1 ? '' : 's'}` : it.kind === 'site' && gated(it.host) ? 'may need a sign in' : kindLabel(it.kind);
const kindLabel = k => ({ play: 'plays here', direct: 'plays here', site: 'plays here', tab: 'plays in a tab', dl: 'file host', paid: 'paid video', none: 'no video link' }[k] || k);
const hostName = u => { try { return new URL(u).hostname.replace(/^www\./, ''); } catch (_) { return ''; } };
function directUrl(u) { const m = u.match(/pixeldrain\.com\/u\/([A-Za-z0-9]+)/); if (m) return `https://pixeldrain.com/api/file/${m[1]}`; return u; }
// some hosts have a bare player page that frames better than the full site
function frameUrl(u) {
  let m;
  if ((m = u.match(/(?:youtube\.com\/watch\?.*?v=|youtu\.be\/|youtube\.com\/shorts\/)([\w-]{6,})/))) return `https://www.youtube.com/embed/${m[1]}?autoplay=1&rel=0`;
  if ((m = u.match(/pornhub\.com\/view_video\.php\?.*?viewkey=([\w]+)/))) return `https://www.pornhub.com/embed/${m[1]}`;
  return u;
}

// ---------- engine link ----------
let port, state = null, lib = {}, pairs = {}, current = null, autoArm = false, curActions = [];
function connectPort() {
  port = chrome.runtime.connect({ name: 'app' });
  port.onMessage.addListener(m => {
    if (m.type === 'state') { const sh = state?.shortened; state = m.state; renderNow(); renderSettings(); if (state.shortened !== sh && curActions.length) $('#pstats').textContent = statsLine(); }
    if (m.type === 'board') { if (!state) state = {}; state.board = m.board; state.wsOk = m.ok; renderNow(); renderSettings(); }
    if (m.type === 'clock') { if (state) state.clock = m.clock; onClock(m.clock); if (m.clock.ended && !endSeen && current) { endSeen = true; upNext(); } if (!m.clock.ended) endSeen = false; }
    if (m.type === 'notice') toast(m.text, true);
  });
  port.onDisconnect.addListener(() => setTimeout(connectPort, 800));
}
connectPort();
const bg = (msg) => new Promise(res => chrome.runtime.sendMessage(msg, res));
const fetchJson = async (url) => { const r = await bg({ type: 'fetchJson', url }); if (!r?.ok) throw new Error(r?.error || 'fetch failed'); return r.json; };
const fetchText = async (url) => { const r = await bg({ type: 'fetchText', url }); if (!r?.ok) throw new Error(r?.error || 'fetch failed'); return r.text; };
const toastLog = []; function toast(t, long) { toastLog.push(t); if (toastLog.length > 20) toastLog.shift(); const e = $('#toast'); e.textContent = t; e.classList.add('show'); clearTimeout(toast.t); toast.t = setTimeout(() => e.classList.remove('show'), long ? 6000 : 2600); }
const fmtDur = ms => { const s = Math.round(ms / 1000); return s >= 3600 ? `${Math.floor(s / 3600)}h ${Math.floor(s % 3600 / 60)}m` : `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`; };
const clean = u => (u || '').split('#')[0].replace(/^https?:\/\/www\./, 'https://').replace(/\/$/, '');
const cleanTitle = t => (t || '').replace(/:[a-z0-9_+-]+:/g, '').replace(/\s{2,}/g, ' ').trim();

// ---------- storage ----------
let hostStats = {};   // per site: how often its video started inside the player, and how often it stalled (age check, sign in, removed)
function noteHost(host, ok) { if (!host) return; const h = hostStats[host] || (hostStats[host] = { ok: 0, fail: 0 }); ok ? h.ok++ : h.fail++; chrome.storage.local.set({ hostStats }); }
const gated = host => { const h = hostStats[host]; return !!h && h.fail > h.ok; };
const walled = host => { const h = hostStats[host]; return !!h && h.fail >= 2 && h.ok === 0; };   // stalled twice, never played: hidden by Plays here only
let heatCache = {}, resumeAt = {}, hiddenPosts = {}, saved = {}, watched = {}, mode = 'list';
let storeDirty = 0; function saveSoon(keys) { clearTimeout(storeDirty); storeDirty = setTimeout(() => { const o = {}; for (const k of keys) o[k] = { heatCache, resumeAt, hiddenPosts, saved, watched }[k]; chrome.storage.local.set(o); }, 800); }
async function loadStore() { const v = await chrome.storage.local.get(['lib', 'pairs', 'hostStats', 'heatCache', 'resumeAt', 'hiddenPosts', 'saved', 'watched']); saved = v.saved || {}; watched = v.watched || {}; $('#savedcount').textContent = Object.keys(saved).length; lib = v.lib || {}; pairs = v.pairs || {}; hostStats = v.hostStats || {}; heatCache = v.heatCache || {}; resumeAt = v.resumeAt || {}; hiddenPosts = v.hiddenPosts || {}; $('#libcount').textContent = Object.keys(lib).length; }
async function saveLib() { await chrome.storage.local.set({ lib, pairs }); $('#libcount').textContent = Object.keys(lib).length; }

// ---------- matching ----------
function norm(t) { return String(t || '').toLowerCase().replace(/\[.*?\]|\(.*?\)|hypnotube|funscript|\.mp4|non[- ]?vr|\bvr\b|script|\bfree\b|\bv\d+\b/g, ' ').replace(/[^a-z0-9 ]+/g, ' ').split(/\s+/).filter(w => w.length > 2); }
function similarity(a, b) { const A = new Set(norm(a)), B = new Set(norm(b)); if (!A.size || !B.size) return 0; let n = 0; for (const w of A) if (B.has(w)) n++; return n / Math.min(A.size, B.size) * (0.6 + 0.4 * n / Math.max(A.size, B.size)); }
function bestInLib(title) { let best = null; for (const [id, e] of Object.entries(lib)) { const s = Math.max(similarity(title, e.title), similarity(title, e.name)); if (s > 0.6 && (!best || s > best.s)) best = { id, s, e }; } return best; }

// ---------- EroScripts ----------
const topicCache = {};
async function topicDetails(id) {
  if (topicCache[id]) return topicCache[id];
  const t = await fetchJson(`${ES}/t/${id}.json`);
  const html = t.post_stream?.posts?.[0]?.cooked || '';
  const div = document.createElement('div'); div.innerHTML = html;
  const atts = [...div.querySelectorAll('a.attachment, a[href*="/uploads/"]')].map(a => ({ href: new URL(a.getAttribute('href'), ES).href, name: (a.textContent || '').trim() })).filter(a => /\.funscript$/i.test(a.name) || /\.funscript/i.test(a.href));
  const embedded = [...div.querySelectorAll('video source[src], video[src]')].map(e => new URL(e.getAttribute('src'), ES).href);   // a video uploaded to the forum itself
  const links = [...new Set([...embedded, ...[...div.querySelectorAll('a[href^="http"]')].map(a => a.href).filter(u => (!/eroscripts\.com/.test(u) || /\.(mp4|webm|m4v|mov)(\?|$)/i.test(u)) && !UTILITY.test(u))])];
  const ranked = links.map(u => ({ u, k: hostKind(u), s: linkScore(u) })).sort((a, b) => (KIND_RANK[a.k] - KIND_RANK[b.k]) || (b.s - a.s));
  // collections: each main script file with the video link nearest to it (the link just before it, else just after)
  const all = [...div.querySelectorAll('a')], entries = [];
  const isScript = a => /\.funscript/i.test((a.textContent || '') + (a.getAttribute('href') || ''));
  const isVideo = a => { const h = a.href || ''; return /^http/.test(h) && (!/eroscripts\.com/.test(h) || /\.(mp4|webm|m4v|mov)(\?|$)/i.test(h)) && !UTILITY.test(h) && !isScript(a); };
  for (let i = 0; i < all.length; i++) {
    const a = all[i]; if (!isScript(a)) continue; const name = (a.textContent || '').trim(); if (AXIS.test(name)) continue;
    let v = null; for (let j = i - 1; j >= Math.max(0, i - 8) && !v; j--) { if (isVideo(all[j])) v = all[j].href; else if (isScript(all[j]) && !AXIS.test(all[j].textContent || '')) break; }
    if (!v) for (let j = i + 1; j < Math.min(all.length, i + 4) && !v; j++) { if (isVideo(all[j])) v = all[j].href; else if (isScript(all[j])) break; }
    entries.push({ name: name.replace(/\.funscript$/i, ''), href: new URL(a.getAttribute('href'), ES).href, video: v || '', kind: v ? hostKind(v) : 'none' });
  }
  // script index posts: links to other script posts on the forum, each one a normal post to play
  const posts = []; const seenT = new Set([String(id)]);
  for (const a of all) { const m = (a.getAttribute('href') || '').match(/^(?:https?:\/\/discuss\.eroscripts\.com)?\/t\/(?:[^/?#]+\/)?(\d+)/); if (!m || seenT.has(m[1])) continue; seenT.add(m[1]); const name = (a.textContent || '').trim(); if (name.length < 3 || /^https?:/.test(name) && name.length > 80) continue; posts.push({ topicId: +m[1], name }); }
  const d = { id, entries, posts, title: cleanTitle(t.title), tags: (t.tags || []).map(x => typeof x === 'string' ? x : x.name), likes: t.like_count, atts, links, video: ranked[0]?.u || '', kind: ranked[0]?.k || 'none', alts: ranked.slice(1, 6) };
  topicCache[id] = d; return d;
}
const dayAgo = n => new Date(Date.now() - n * 86400e3).toISOString().slice(0, 10);

// ---------- the list: a cursor over one or more feeds, infinite scroll, stale answers dropped by token ----------
let sort = '', tag = '', query = '', src = 'free';   // src: free scripts (14) or script collections (13)
const CAT = () => src === 'coll' ? 13 : 14;
let filt = { playable: true, flat: true };   // Plays here only (hide paywalled and no video posts), No VR (hide headset videos)   // sort: '' | hot | month | year | new. All three combine; none of them gates another
const L = { token: 0, items: [], next: [], busy: false, done: false, seen: new Set(), hid: { vr: 0, paid: 0, none: 0, nofile: 0, walled: 0 } };
function searchQuery() {
  const words = [query.replace(/^by:\s*(\S+)/i, 'user:$1'), tag ? tag.replace(/-/g, ' ') : ''].filter(Boolean).join(' ');
  const after = sort === 'hot' ? ` after:${dayAgo(7)}` : sort === 'month' ? ` after:${dayAgo(30)}` : sort === 'year' ? ` after:${dayAgo(365)}` : '';
  const order = sort === 'new' ? ' order:latest' : sort ? ' order:likes' : query ? '' : ' order:latest';
  return `${words} category:${CAT()}${after}${order}`;
}
function listUrl() {
  const l = { hot: 'top.json?period=weekly', month: 'top.json?period=monthly', year: 'top.json?period=yearly', new: 'latest.json' }[sort || 'new'];
  return src === 'coll' ? `${ES}/c/13/l/${l}` : `${ES}/c/scripts/free-scripts/14/l/${l}`;
}
function firstCursors() {
  const cs = [];
  if (query || tag) cs.push({ kind: 'search', q: searchQuery(), page: 1 });
  else cs.push({ kind: 'list', url: listUrl() });
  if (tag && !query && src === 'free') cs.push({ kind: 'list', url: `${ES}/tags/c/scripts/free-scripts/14/${tag}/l/${sort && sort !== 'new' ? 'top' : 'latest'}.json${sort && sort !== 'new' ? '?period=' + { hot: 'weekly', month: 'monthly', year: 'yearly' }[sort] : ''}` });
  return cs;
}
const tagNames = t => (t.tags || []).map(x => typeof x === 'string' ? x : x.name);
function pickThumb(t) {   // lists give image_url; search gives a thumbnails array (original first, then smaller sizes)
  if (t.image_url) return t.image_url;
  const th = (t.thumbnails || []).filter(x => x && x.url);
  const mid = th.filter(x => !x.width || x.width >= 150).sort((a, b) => (a.width || 9999) - (b.width || 9999));
  return (mid[0] || th[0] || {}).url || '';
}
const isVR = (title, tags) => !tags.includes('non-vr') && !/non[ -]?vr|2d version|flat version/i.test(title) && (tags.includes('vr') || /\bVR\b|\bSBS\b|\b180°?\b|\bVR180\b/i.test(title));
const isMulti = (title, tags) => tags.includes('multi-axis') || /multi[ -]?axis/i.test(title);
function itemFromTopic(t, likes, author) {
  const tags = tagNames(t), title = cleanTitle(t.title);
  return { topicId: t.id, title, author: author || '', thumb: pickThumb(t), likes: t.like_count || (likes && likes[t.id]) || 0, created: t.created_at, tags, vr: isVR(title, tags), multi: isMulti(title, tags), videoUrl: '', kind: 'pending', host: '', pending: true, coll: src === 'coll' };
}
async function fetchPage(cursor) {
  if (cursor.kind === 'list') {
    const j = await fetchJson(cursor.url); const tl = j.topic_list || {};
    const users = {}; for (const u of (j.users || [])) users[u.id] = u.username;
    const op = t => { const p = (t.posters || []).find(x => /original poster/i.test(x.description || '')) || (t.posters || [])[0]; return p ? users[p.user_id] : ''; };
    const items = (tl.topics || []).filter(t => !t.pinned).map(t => itemFromTopic(t, null, op(t)));
    const more = tl.more_topics_url ? `${ES}${tl.more_topics_url.replace(/^(\/[^?]*?)(\.json)?(\?|$)/, '$1.json$3')}` : null;
    return { items, next: more ? { kind: 'list', url: more } : null };
  }
  const j = await fetchJson(`${ES}/search.json?q=${encodeURIComponent(cursor.q)}&page=${cursor.page}`);
  const likes = {}; for (const p of (j.posts || [])) if (p.post_number === 1 || likes[p.topic_id] == null) likes[p.topic_id] = Math.max(likes[p.topic_id] || 0, p.like_count || 0);
  const authors = {}; for (const p of (j.posts || [])) if (p.post_number === 1) authors[p.topic_id] = p.username;
  const items = (j.topics || []).map(t => itemFromTopic(t, likes, authors[t.id]));
  return { items, next: j.grouped_search_result?.more_full_page_results && cursor.page < 10 ? { kind: 'search', q: cursor.q, page: cursor.page + 1 } : null };
}
function interleave(lists) { const out = []; const ls = lists.filter(l => l.length); let i = 0; while (ls.some(l => i < l.length)) { for (const l of ls) if (i < l.length) out.push(l[i]); i++; } return out; }
function takeFresh(pages) { return interleave(pages.map(p => p.items)).filter(it => { const k = 't' + it.topicId; if (L.seen.has(k)) return false; L.seen.add(k); if (filt.flat && it.vr) { L.hid.vr++; return false; } if (hiddenPosts[it.topicId]) { L.hid.mine = (L.hid.mine || 0) + 1; return false; } return true; }); }
async function gather() {
  if (mode === 'saved') return gatherSaved();
  const token = ++L.token; L.items = []; L.next = []; L.done = false; L.busy = true; L.seen = new Set(); L.hid = { vr: 0, paid: 0, none: 0, nofile: 0, walled: 0 };
  const el = $('#list'); el.innerHTML = '<div class="empty">loading…</div>'; $('#more').textContent = '';
  try {
    const results = await Promise.allSettled(firstCursors().map(fetchPage));
    if (token !== L.token) return;
    const pages = results.map(r => r.status === 'fulfilled' ? r.value : { items: [], next: null });
    const bad = results.find(r => r.status === 'rejected');
    L.next = pages.map(p => p.next).filter(Boolean);
    const fresh = takeFresh(pages);
    if (!fresh.length && L.next.length) { el.innerHTML = ''; L.busy = false; L.done = false; footer(); loadMore(); return; }
    if (!fresh.length) { const narrow = [tag && 'the ' + tag.replace(/-/g, ' ') + ' tag', sort && { hot: 'this week', month: 'this month', year: 'this year', new: '' }[sort]].filter(Boolean); el.innerHTML = `<div class="empty">${bad ? 'EroScripts did not answer (' + esc(bad.reason?.message || 'error') + '). Try again in a moment.' : query ? `Nothing for “${esc(query)}”${narrow.length ? ' with ' + esc(narrow.join(' and ')) : ''}.${narrow.length ? ' <button id="widen">Search everything instead</button>' : ''}` : 'Nothing there. Most script lists are only open to signed in members. <button id="esin">Sign in to EroScripts</button>'}</div>`; $('#widen')?.addEventListener('click', () => { tag = ''; sort = ''; refresh(); }); $('#esin')?.addEventListener('click', esSignIn); L.busy = false; L.done = true; footer(); return; }
    el.innerHTML = '';
    L.items = fresh; appendCards(fresh, token, 0);
    L.done = !L.next.length;
    if (bad) toast('part of the list failed to load: ' + (bad.reason?.message || ''), true);
    footer();
  } catch (e) { if (token === L.token) el.innerHTML = `<div class="empty">could not load: ${esc(e.message)}</div>`; }
  L.busy = false; footer(); maybeMore();
}
async function gatherSaved() {
  const token = ++L.token; L.next = []; L.done = true; L.busy = false; L.seen = new Set(); L.hid = { vr: 0, paid: 0, none: 0, nofile: 0, walled: 0 };
  L.items = Object.values(saved).sort((a, b) => b.at - a.at).map(s => ({ ...s, videoUrl: '', kind: 'pending', host: '', pending: true }));
  const el = $('#list'); el.innerHTML = L.items.length ? '' : '<div class="empty">Nothing saved yet. Hover a card and press ☆ to keep it here.</div>';
  appendCards(L.items, token, 0); $('#more').textContent = L.items.length ? `${L.items.length} saved` : '';
}
async function loadMore() {
  if (L.busy || L.done || !L.next.length) return;
  const token = L.token; L.busy = true; $('#more').textContent = 'loading more…';
  try {
    const results = await Promise.allSettled(L.next.map(fetchPage));
    if (token !== L.token) return;
    const pages = results.map(r => r.status === 'fulfilled' ? r.value : { items: [], next: null });
    L.next = pages.map(p => p.next).filter(Boolean);
    const fresh = takeFresh(pages); const base = L.items.length; L.items.push(...fresh); appendCards(fresh, token, base);
    L.done = !L.next.length;
  } catch (_) {}
  L.busy = false; footer(); maybeMore();
}
// the line under the list: what was hidden and why, and a nudge when a time window is nearly empty
function footer() {
  const shown = L.items.filter(it => !it.dead && !it.hidden).length;
  const h = L.hid, bits = [];
  if (h.paid) bits.push(`${h.paid} paywalled`); if (h.walled) bits.push(`${h.walled} on sites that want a sign in`); if (h.none) bits.push(`${h.none} without a video link`); if (h.vr) bits.push(`${h.vr} VR`); if (h.nofile) bits.push(`${h.nofile} without a script file`); if (h.mine) bits.push(`${h.mine} you hid`);
  let t = L.busy ? 'loading more…' : L.done ? (shown ? `that is all ${shown}` : 'nothing left after the filters') : '';
  if (bits.length) t += (t ? ' · ' : '') + 'hidden: ' + bits.join(', ');
  if (L.done && shown < 8 && (sort === 'hot' || sort === 'month')) t += ' · only a few in this window; try Top this year or Newest';
  else if (L.done && shown < 8 && query && tag) t += ` · the ${tag.replace(/-/g, ' ')} tag is narrowing this search`;
  $('#more').textContent = t;
}
function maybeMore() { const m = $('#main'); if (m.classList.contains('hidden') || !m.clientHeight) return; if (!L.done && !L.busy && m.scrollTop + m.clientHeight > m.scrollHeight - 900) loadMore(); }
$('#main').addEventListener('scroll', maybeMore);
$('#list').addEventListener('error', e => { if (e.target.tagName === 'IMG') { const w = e.target.closest('.thumbwrap'); e.target.remove(); if (w && !w.querySelector('.nothumb')) w.insertAdjacentHTML('afterbegin', '<div class="nothumb"></div>'); } }, true);

// heat strip: 40 slices of the script, each coloured by its fastest stroke (FunSync and MultiFunPlayer show the same at a glance)
function toggleSave(it, btn) {
  if (saved[it.topicId]) delete saved[it.topicId];
  else saved[it.topicId] = { topicId: it.topicId, title: it.title, author: it.author, thumb: it.thumb, likes: it.likes, created: it.created, tags: it.tags, vr: it.vr, multi: it.multi, at: Date.now() };
  saveSoon(['saved']); $('#savedcount').textContent = Object.keys(saved).length;
  if (btn) { btn.classList.toggle('on', !!saved[it.topicId]); btn.textContent = saved[it.topicId] ? '★' : '☆'; }
  if ($('#psave')) { $('#psave').textContent = saved[current?.topicId] ? '★ saved' : '☆ save'; }
  toast(saved[it.topicId] ? 'saved' : 'removed from saved');
}
function heatStyle(h) { if (!h || !h.length) return ''; const n = h.length; const stops = h.map((v, i) => { const c = v <= 0 ? 'rgba(255,255,255,0.06)' : `hsl(${Math.round(200 - v * 23)},90%,${38 + v * 3}%)`; return `${c} ${(i / n * 100).toFixed(1)}% ${((i + 1) / n * 100).toFixed(1)}%`; }); return `background:linear-gradient(90deg,${stops.join(',')})`; }
function heatOf(actions) {   // 0..9 per slice from the fastest move in it (script units per second)
  const end = actions[actions.length - 1].at || 1, n = 40, v = new Array(n).fill(0);
  for (let i = 1; i < actions.length; i++) { const sp = Math.abs(actions[i].pos - actions[i - 1].pos) / Math.max(1, actions[i].at - actions[i - 1].at) * 1000; const b = Math.min(n - 1, Math.floor(actions[i].at / end * n)); v[b] = Math.max(v[b], sp); }
  return v.map(s => s <= 0 ? 0 : Math.max(1, Math.min(9, Math.round(s / 55))));
}
async function heatFor(it, token) {
  if (heatCache[it.topicId]) return;
  const d = await topicDetails(it.topicId); if (!d.atts.length) return;
  const json = JSON.parse(await getScriptText(pickMain(d.atts, d.title).href)); const a = (json.actions || []).filter(x => isFinite(x.at) && isFinite(x.pos)).sort((x, y) => x.at - y.at); if (a.length < 2) return;
  heatCache[it.topicId] = { d: a[a.length - 1].at, h: heatOf(a), t: Date.now() };
  const keys = Object.keys(heatCache); if (keys.length > 1500) for (const k of keys.sort((x, y) => heatCache[x].t - heatCache[y].t).slice(0, 300)) delete heatCache[k];
  saveSoon(['heatCache']);
  if (token !== L.token) return;
  const c = $('#list').querySelector(`.vcard[data-topic="${it.topicId}"]`); if (!c) return;
  c.querySelector('.heat').setAttribute('style', heatStyle(heatCache[it.topicId].h)); c.querySelector('.slen').textContent = fmtDur(heatCache[it.topicId].d);
}
function watchedMark(id) {
  if (watched[id]) return '<span class="seen" title="watched">✓ watched</span>';
  const r = resumeAt[id]; const d = heatCache[id]?.d; if (r && d) return `<span class="prog" style="width:${Math.min(100, r.t * 1000 / d * 100).toFixed(0)}%"></span>`;
  return '';
}
function ago(iso) { const d = (Date.now() - Date.parse(iso)) / 864e5; return d < 1 ? 'today' : d < 2 ? '1 day' : d < 60 ? Math.floor(d) + ' days' : d < 730 ? Math.floor(d / 30.4) + ' months' : Math.floor(d / 365) + ' years'; }
function cardHtml(it, i) {
  return `<div class="vcard ${it.kind}" data-i="${i}" data-topic="${it.topicId}">
      <div class="thumbwrap">${it.thumb ? `<img src="${esc(it.thumb)}" loading="lazy" alt="">` : '<div class="nothumb"></div>'}
        <span class="badges">${it.vr ? '<span class="b vr">VR</span>' : ''}${it.multi ? '<span class="b multi">multi-axis</span>' : ''}</span>
        ${it.created ? `<span class="age">${esc(ago(it.created))}</span>` : ''}
        ${it.likes ? `<span class="likes">♥ ${it.likes}</span>` : ''}
        <span class="slen">${heatCache[it.topicId] ? fmtDur(heatCache[it.topicId].d) : ''}</span>
        <button class="hidepost" title="hide this post for good">×</button>
        <button class="savepost${saved[it.topicId] ? ' on' : ''}" title="save for later">${saved[it.topicId] ? '★' : '☆'}</button>
        <button class="savepost queuepost${queue.includes(it) ? ' on' : ''}" title="play this next (queue)">＋</button>
        ${watchedMark(it.topicId)}
        <span class="heat" style="${heatCache[it.topicId] ? heatStyle(heatCache[it.topicId].h) : ''}"></span>
      </div>
      <div class="vt" title="${esc(it.title)}">${esc(it.title)}</div>
      ${it.author ? `<div class="vby">by <a href="#" class="byl" data-u="${esc(it.author)}">${esc(it.author)}</a></div>` : ''}
      <div class="vmeta"><span class="host ${esc(it.kind)}${gated(it.host) ? ' gate' : ''}">${esc(it.pending ? '…' : labelFor(it) + (it.host ? ' · ' + it.host : ''))}</span><a href="${ES}/t/${it.topicId}" target="_blank" class="postlink">post</a></div>
    </div>`;
}
function appendCards(items, token, base) {
  const el = $('#list');
  el.insertAdjacentHTML('beforeend', items.map((it, i) => cardHtml(it, base + i)).join(''));
  el.querySelectorAll('.vcard:not([data-wired])').forEach(c => { c.dataset.wired = 1; c.onclick = (e) => { if (e.target.closest('.byl')) { e.preventDefault(); e.stopPropagation(); query = 'by:' + e.target.dataset.u; $('#q').value = query; mode = 'list'; refresh(); return; }
      if (e.target.closest('.queuepost')) { e.stopPropagation(); queueAdd(L.items[+c.dataset.i], e.target.closest('.queuepost')); return; }
      if (e.target.closest('.savepost')) { e.stopPropagation(); toggleSave(L.items[+c.dataset.i], e.target.closest('.savepost')); return; }
      if (e.target.closest('a')) return; if (e.target.closest('.hidepost')) { e.stopPropagation(); const it = L.items[+c.dataset.i]; hiddenPosts[it.topicId] = Date.now(); saveSoon(['hiddenPosts']); it.hidden = true; L.hid.mine = (L.hid.mine || 0) + 1; c.remove(); footer(); maybeMore(); toast('hidden. Settings can bring hidden posts back.'); return; } const it = L.items[+c.dataset.i]; if (it.coll) openCollection(it); else play(it); }; observer.observe(c); });
}
// a card is looked up when it scrolls near the screen: where the video lives and whether the post has a file. Two at a time, newest list only
const observer = new IntersectionObserver(entries => { for (const en of entries) if (en.isIntersecting) { observer.unobserve(en.target); const it = L.items[+en.target.dataset.i]; if (it && it.pending) queueResolve(it, L.token); } }, { root: $('#main'), rootMargin: '600px' });
const resolveQueue = []; let resolving = 0;
const heatQueue = []; let heating = 0;
function pumpHeat() { while (heating < 2 && heatQueue.length && resolving < 2) { const job = heatQueue.shift(); if (job.token !== L.token) continue; heating++; heatFor(job.it, job.token).catch(() => {}).finally(() => { heating--; pumpHeat(); }); } }
function queueResolve(it, token) { if (resolveQueue.some(j => j.it === it)) return; resolveQueue.push({ it, token }); pumpResolve(); }
function pumpResolve() {
  while (resolving < 2 && resolveQueue.length) {
    const job = resolveQueue.shift(); if (job.token !== L.token) continue;
    resolving++; resolveOne(job.it, job.token).catch(() => {}).finally(() => { resolving--; pumpResolve(); pumpHeat(); });
  }
}
async function resolveOne(it, token) {
  if (it.coll) return resolveColl(it, token);
  try { const d = await topicDetails(it.topicId); it.videoUrl = clean(d.video); it.kind = d.kind; it.host = hostName(d.video); it.hasFile = d.atts.length > 0; it.alts = d.alts; }
  catch (e) { it.kind = 'error'; it.host = ''; it.err = e.message; }
  it.pending = false;
  if (token !== L.token) return;
  const c = $('#list').querySelector(`.vcard[data-topic="${it.topicId}"]`); if (!c) return;
  if (it.hasFile === false) { it.dead = true; L.hid.nofile++; c.remove(); footer(); maybeMore(); return; }   // no .funscript in the post: not for us
  if (filt.playable && (it.kind === 'paid' || it.kind === 'none' || (it.kind === 'site' && walled(it.host)))) { it.hidden = true; const why = it.kind === 'site' ? 'walled' : it.kind; L.hid[why] = (L.hid[why] || 0) + 1; c.remove(); footer(); maybeMore(); return; }
  c.className = 'vcard ' + it.kind;
  if (!heatCache[it.topicId] && !it.coll) heatQueue.push({ it, token }), pumpHeat();
  const h = c.querySelector('.host'); h.className = 'host ' + it.kind + (it.kind === 'site' && gated(it.host) ? ' gate' : ''); h.textContent = it.kind === 'error' ? 'could not read the post' : labelFor(it) + (it.host ? ' · ' + it.host : '');
}
async function resolveColl(it, token) {
  try { const d = await topicDetails(it.topicId); it.count = d.entries.length + d.posts.length; it.hasFile = it.count > 0; it.kind = 'coll'; it.host = ''; }
  catch (e) { it.kind = 'error'; it.err = e.message; }
  it.pending = false; if (token !== L.token) return;
  const c = $('#list').querySelector(`.vcard[data-topic="${it.topicId}"]`); if (!c) return;
  if (it.hasFile === false) { it.dead = true; L.hid.nofile++; c.remove(); footer(); maybeMore(); return; }
  c.className = 'vcard coll'; const h = c.querySelector('.host'); h.className = 'host coll'; h.textContent = it.kind === 'error' ? 'could not read the post' : labelFor(it);
}
// a collection opens as a list of its scripts, each with the video it sits next to in the post
async function openCollection(it) {
  let d; try { d = await topicDetails(it.topicId); } catch (e) { toast('could not read that post: ' + e.message, true); return; }
  const box = $('#pcands'); if (!$('#player').classList.contains('hidden')) closePlayer();
  const ok = e => filt.playable ? !['paid', 'none'].includes(e.kind) : true;
  const rows = d.entries.map((e, k) => ({ e, k })).filter(x => ok(x.e));
  $('#colltitle').textContent = d.title; $('#collnote').textContent = [d.entries.length && `${d.entries.length} scripts in this post${rows.length < d.entries.length ? `, ${d.entries.length - rows.length} without a video here hidden (Plays here only)` : ''}`, d.posts.length && `${d.posts.length} linked script posts`].filter(Boolean).join(' · ');
  $('#colllist').innerHTML = rows.map(({ e, k }) => `<div class="coll-row" data-k="${k}"><span class="cn" title="${esc(e.name)}">${esc(e.name)}</span><span class="ch ${esc(e.kind)}">${esc(e.video ? kindLabel(e.kind) + ' · ' + hostName(e.video) : 'no video link')}</span></div>`).join('') || '<div class="empty">nothing playable in this collection</div>';
  $('#colllist').insertAdjacentHTML('beforeend', d.posts.map((p, k) => `<div class="coll-row" data-p="${k}"><span class="cn" title="${esc(p.name)}">${esc(p.name)}</span><span class="ch tab">script post</span></div>`).join(''));
  if (rows.length || d.posts.length) $('#colllist .empty')?.remove();
  $('#colllist').querySelectorAll('.coll-row[data-p]').forEach(r => r.onclick = () => { const p = d.posts[+r.dataset.p]; $('#coll').classList.remove('open'); play({ topicId: p.topicId, title: p.name, author: '', thumb: '', videoUrl: '', kind: 'pending', host: '', pending: true }); });
  $('#colllist').querySelectorAll('.coll-row[data-k]').forEach(r => r.onclick = () => { const e = d.entries[+r.dataset.k]; $('#coll').classList.remove('open');
    play({ topicId: it.topicId, title: e.name, author: it.author, thumb: it.thumb, videoUrl: clean(e.video), kind: e.kind, host: hostName(e.video), hasFile: true, pending: false, scriptHref: e.href, rkey: it.topicId + ':' + r.dataset.k, alts: [] }); });
  $('#coll').classList.add('open');
}
function debugLine() {
  const k = {}; for (const it of L.items) { const x = it.dead ? 'dropped' : it.pending ? 'pending' : it.kind; k[x] = (k[x] || 0) + 1; }
  const c = state?.clock; $(document.body.classList.contains('playing') ? '#ptitle' : '#modehint').textContent = `v${APP_VERSION}/m${chrome.runtime.getManifest().version} · cards ${L.items.length} next ${L.next.length} done ${L.done} · ` + Object.entries(k).map(([a, b]) => a + ' ' + b).join(', ') + (c?.at ? ` · clock ${c.t?.toFixed(1)}s ${c.paused ? 'paused' : 'running'} ${hostName(c.src) || c.src}` : ' · no clock') + (state?.follow ? ' · FOLLOWING' : '') + ` · last ${state?.lastCmd || ''} · dnr ${state?.dnr || ''}`;
}
if (DEBUG) setInterval(debugLine, 700);

// ---------- play: one click, everything else follows ----------
// multi-axis posts carry extra files (.roll, .twist, .vib …); cLOVER is one stroke axis, so the plain file is the one to use
const AXIS = /\.(roll|pitch|twist|surge|sway|vib|vibe|vibrate|lube|pump|suck|valve|raw|max|l1|l2|r0|r1|r2|v0|v1|v2|a0|a1|a2)\.funscript$/i;
function pickMain(atts, title) { const main = atts.filter(a => !AXIS.test(a.name)); const pool = main.length ? main : atts; return pool.length === 1 ? pool[0] : pool.slice().sort((a, b) => similarity(title, b.name) - similarity(title, a.name))[0]; }
const scriptText = {};   // attachment url -> text, so the card heat strip and the player share one download
async function getScriptText(href) { if (!scriptText[href]) scriptText[href] = fetchText(href).catch(e => { delete scriptText[href]; throw e; }); return scriptText[href]; }
async function ensureScript(topicId, href) {
  const existing = Object.values(lib).find(e => e.topicId === topicId && (!href || e.href === href) && (href || !AXIS.test(e.name))); if (existing) return existing.id;
  const d = await topicDetails(topicId);
  if (!d.atts.length) throw new Error('that post has no script file attached');
  const att = href ? (d.atts.find(a => a.href === href) || pickMain(d.atts, d.title)) : pickMain(d.atts, d.title);
  const text = await getScriptText(att.href);
  let json; try { json = JSON.parse(text); } catch (e) { throw new Error('the attachment is not a funscript'); }
  if (!Array.isArray(json.actions) || !json.actions.length) throw new Error('no actions in that script');
  const id = 'es' + topicId + (att === pickMain(d.atts, d.title) ? '' : '_' + d.atts.indexOf(att));
  lib[id] = { id, href: att.href, name: att.name || (d.title + '.funscript'), title: d.title, topicId, videoUrl: clean(d.video), kind: d.kind, added: Date.now(), points: json.actions.length, duration: json.actions[json.actions.length - 1].at, text };
  await saveLib(); return id;
}
function scriptStats(actions) {
  const dk = state?.board?.dk || [0, 223.5], span = (dk[1] - dk[0]) / 25.4;   // inches of travel for 0..100
  const sp = []; for (let i = 1; i < actions.length; i++) { const dt = actions[i].at - actions[i - 1].at; if (dt > 30) sp.push(Math.abs(actions[i].pos - actions[i - 1].pos) / 100 * span / (dt / 1000)); }
  if (!sp.length) return ''; sp.sort((a, b) => a - b);
  const typ = sp[Math.floor(sp.length * 0.5)], peak = sp[Math.floor(sp.length * 0.97)];
  const cap = state?.maxSpeed ? state.maxSpeed / 25.4 : 0;
  return `typical ${typ.toFixed(1)} in/s · peaks ${peak.toFixed(1)} in/s at your depth${cap && peak > cap ? ` · capped at ${cap.toFixed(1)}` : ''}`;
}
let chapters = [], curScriptId = '';
// chapters from the script's metadata (OpenFunscripter writes metadata.chapters with startTime as HH:MM:SS.mmm)
function readChapters(json) {
  const toMs = v => typeof v === 'number' ? (v > 1e5 || Number.isInteger(v) && v > 3600 ? v : v * 1000) : (String(v || '').split(':').reduce((a, x) => a * 60 + parseFloat(x || 0), 0) * 1000);
  const cs = json?.metadata?.chapters || json?.chapters || [];
  return (Array.isArray(cs) ? cs : []).map(c => ({ name: String(c.name || c.title || '').trim() || 'chapter', at: toMs(c.startTime ?? c.start ?? c.at ?? 0), end: c.endTime != null ? toMs(c.endTime) : null })).filter(c => isFinite(c.at)).sort((a, b) => a.at - b.at);
}
function statsLine() { const sh = state?.shortened ? ` · auto depth made ${state.shortened} of ${state.turns} turns shallower` : ''; return scriptStats(curActions) + sh; }
async function useScript(id, videoKey) {
  const e = lib[id]; if (!e) return; curScriptId = id;
  const json = JSON.parse(e.text);
  chapters = readChapters(json); chapBtn(); $('#pchaps').classList.add('hidden'); port.postMessage({ type: 'loadScript', name: e.name, json });
  curActions = (json.actions || []).map(a => ({ at: +a.at, pos: json.inverted ? 100 - a.pos : +a.pos })).filter(a => isFinite(a.at) && isFinite(a.pos)).sort((a, b) => a.at - b.at);
  if (videoKey) { pairs[videoKey] = id; await saveLib(); }
  $('#pscript').textContent = e.name.replace(/\.funscript$/i, ''); $('#pstats').textContent = statsLine(); $('#psave').textContent = saved[current?.topicId] ? '★ saved' : '☆ save';
}
const pv = $('#pvideo'), pf = $('#pframe'), pn = $('#pnote');
function note(html) { pn.innerHTML = html; pn.classList.toggle('hidden', !html); }
// Start the player's video. If the browser holds back sound until a click on this page (it can, inside the board's app),
// start it muted and say so; the machine follows either way.
function startPv() { pv.muted = false; pv.play().catch(() => { pv.muted = true; pv.play().then(() => { toast('started without sound: click anywhere for sound'); document.addEventListener('pointerdown', () => { pv.muted = false; }, { once: true, capture: true }); }).catch(() => {}); }); }
async function play(it) {
  rate = 1; $('#prslider').value = 1; $('#prval').textContent = '1.00x'; $('#prate').textContent = '1x'; $('#prate').classList.remove('on'); $('#prpop').classList.add('hidden');
  if (it.pending) { toast('reading the post…'); try { await resolveOne(it, L.token); } catch (_) {} if (it.pending || it.kind === 'error') { if (/429|too many/i.test(it.err || '')) { toast('EroScripts asked to slow down for a moment. Try that one again in a few seconds.', true); return; } if (/403|404/.test(it.err || '')) { toast('that post is not open to you (paid, private or removed)', true); return; } toast('could not read that post; opening it', true); window.open(`${ES}/t/${it.topicId}`, '_blank'); return; } }
  if (it.hasFile === false) { toast('that post has no script file'); return; }
  current = it; autoArm = false;
  openPlayer(it);
  $('#pscript').textContent = '…'; $('#pscript').style.color = '';
  port.postMessage({ type: 'unloadScript' }); curActions = [];   // never leave the last post's script running against this video
  let scriptOk = false;
  try { const id = await ensureScript(it.topicId, it.scriptHref); if (current !== it) return;   // another post was opened meanwhile: never load this script against that video
    await useScript(id, it.videoUrl || 'topic:' + it.topicId); scriptOk = true; }
  catch (e) { if (current !== it) return; $('#pscript').textContent = 'no script loaded: ' + e.message; $('#pscript').style.color = '#ffd166'; toast('no script loaded: ' + e.message + '. The machine will not move for this one.', true); }
  if (current !== it) return;
  await showVideo(it);
  offerResume(it);
  if (scriptOk && !NOFOLLOW) { autoArm = true; if (state?.follow !== true) toast('FOLLOW will start with the video'); }   // FOLLOW arms itself the moment the video's clock starts running
}
function offerResume(it) {
  const rk = it.rkey || it.topicId, at = resumeAt[rk]; if (!at || at.t < 30) return;
  const box = document.createElement('div'); box.className = 'resume'; box.innerHTML = `Pick up at ${fmtDur(at.t * 1000)}? <button>Resume</button> <button class="ghost">Start over</button>`;
  $('.pstage').appendChild(box);
  const [yes, no] = box.querySelectorAll('button');
  const go = () => { const tryIt = (n) => { vcmd('seek', { t: at.t - 3 }); if (n > 0 && !pv.classList.contains('hidden') && pv.readyState < 1) setTimeout(() => tryIt(n - 1), 500); }; tryIt(10); box.remove(); };
  yes.onclick = () => { if (!pv.classList.contains('hidden') || frameStarted) go(); else { const w = setInterval(() => { if (current !== it) return clearInterval(w); if (frameStarted) { clearInterval(w); go(); } }, 400); box.remove(); } };
  no.onclick = () => { delete resumeAt[rk]; saveSoon(['resumeAt']); box.remove(); };
  setTimeout(() => box.remove(), 12000);
}
async function showVideo(it) {
  const u = it.videoUrl, kind = it.kind;
  pv.classList.add('hidden'); pf.classList.add('hidden'); note('');
  if (kind === 'none') { note(`<b>No video link in that post.</b><br>The script is loaded and in your Library. Open the <a href="${ES}/t/${it.topicId}" target="_blank">post</a> to see where the video is, or use Local files.`); return; }
  if (kind === 'paid') { note(`<b>This video is behind ${esc(it.host)}.</b><br>The script is loaded and saved. If you own the video, use Local files and it will play here with the script.<br><a href="${esc(u)}" target="_blank" rel="noreferrer">open ${esc(it.host)} in a tab</a>${altLinks(it)}`); return; }
  if (kind === 'play') {
    pv.classList.remove('hidden');
    try {
      const html = await fetchText(u); const doc = new DOMParser().parseFromString(html, 'text/html');
      const sources = [...doc.querySelectorAll('video source')].map(s => new URL(s.getAttribute('src'), u).href);
      if (!sources.length) throw new Error('no video source on that page');
      $('#ptitle').textContent = (doc.querySelector('h1')?.textContent || it.title).trim();
      pv.src = sources[sources.length - 1]; startPv();
    } catch (e) { toast('HypnoTube page gave nothing to play (' + e.message + '); using the site player', true); frameVideo(u, it); }
    return;
  }
  if (kind === 'dl') {   // a file host: Chloe downloads it there (cLOVER never signs in or makes accounts), then the file plays here with this script
    note(`<b>This video is a download on ${esc(it.host)}.</b><br>1. <a href="${esc(u)}" target="_blank" rel="noreferrer">Open ${esc(it.host)}</a> and download the file.<br>2. Pick the downloaded file: it plays right here with this script, and Local files will recognise it next time.<br><label class="filebtn filepick">Pick the downloaded file<input type="file" id="pdlfile" accept="video/*"></label>${altLinks(it)}`);
    $('#pdlfile').onchange = async () => { const f = $('#pdlfile').files[0]; if (!f) return; note(''); pv.classList.remove('hidden'); pv.src = URL.createObjectURL(f); startPv(); if (curScriptId) { pairs['file:' + f.name] = curScriptId; await saveLib(); } toast('playing ' + f.name); };
    return;
  }
  if (kind === 'direct') { pv.classList.remove('hidden'); pv.src = directUrl(u); startPv(); return; }
  if (kind === 'tab') { note(`<b>${esc(it.host)} will not play inside another page.</b><br>It is opening in its own tab with the cLOVER strip on it: press play there, FOLLOW arms itself. Come back here for the depth gauge and the script graph.<br><button id="opentab">open it again</button>`); $('#opentab').onclick = () => bg({ type: 'openTab', url: u, clover: true }); autoArm = !NOFOLLOW; bg({ type: 'openTab', url: u, clover: true }); return; }
  frameVideo(u, it);
}
function altLinks(it) { return it.alts?.length ? '<br><span class="hint">other links in the post: ' + it.alts.map(a => `<a href="${esc(a.u)}" target="_blank" rel="noreferrer">${esc(hostName(a.u))}</a>`).join(', ') + '</span>' : ''; }
async function frameVideo(u, it) {
  // the host's own page inside the player; the content script in that frame streams its video clock to the engine
  const r = await bg({ type: 'frameRule', url: /noreferer/.test(location.hash) ? '' : frameUrl(u), bare: /norules/.test(location.hash) }); if (!r?.ok) toast('frame rule failed: ' + (r?.error || ''), true); if (DEBUG) $('#pscript').textContent = 'rule ' + JSON.stringify(r);
  if (/nosandbox/.test(location.hash)) pf.removeAttribute('sandbox');
  const fu = frameUrl(u);
  // the sandbox stops a site from breaking out of the player; YouTube's player refuses to run inside one, and it never frame busts
  pv.classList.add('hidden'); pf.classList.remove('hidden'); pf.src = fu; $('#pview').classList.remove('hidden'); $('#pview').textContent = 'site view'; frameStarted = false;
  note(`<span class="hint">Loading ${esc(it.host)}. The video starts by itself when the page has it; if it does not, press play in the player. FOLLOW arms itself.${it.kind === 'dl' ? ' If the host only offers a download, save the file and use Local files.' : ''} <a href="${esc(u)}" target="_blank" rel="noreferrer">open in a tab instead</a></span>`);
  setTimeout(() => { if (current === it && !frameStarted) pn.classList.add('faded'); }, 5000);
  setTimeout(() => {   // nothing playable showed up: say why that usually happens and offer the way out
    if (current !== it || frameStarted || pf.classList.contains('hidden')) return;
    noteHost(it.host, false);
    pn.classList.remove('faded');
    note(`<b>${esc(it.host)} has not shown a video yet.</b><br>Some sites ask for an age check or a sign in first, and some videos have been taken down. Opening it in its own tab lets you do whatever the site asks; the cLOVER strip and FOLLOW work there too, with this script already loaded.<br><button id="opentab">Open it in a tab</button> <button id="keepwait" class="ghost">keep waiting</button>`);
    $('#opentab').onclick = () => { autoArm = !NOFOLLOW; bg({ type: 'openTab', url: u, clover: true }); note(`<span class="hint">Opened in a tab. Press play there; FOLLOW arms itself. This page keeps the depth gauge and the script graph.</span>`); };
    $('#keepwait').onclick = () => note('');
  }, 9000);
}
let listScroll = 0;
let frameStarted = false;
$('#pview').onclick = () => { const toSite = $('#pview').textContent === 'site view'; pf.contentWindow?.postMessage({ __cloverView: toSite ? 'site' : 'video' }, '*'); $('#pview').textContent = toSite ? 'video only' : 'site view'; };
chrome.runtime.onMessage.addListener((m, sender) => { if (m.type === 'frameVideo' && current && !pf.classList.contains('hidden')) { if (!frameStarted) noteHost(current.host, true); frameStarted = true; note(''); toast(`${m.host.replace(/^www\./, '')} video started`); } });
function openPlayer(it) { if (!$('#main').classList.contains('hidden')) listScroll = $('#main').scrollTop; $('#player').classList.remove('hidden'); $('#main').classList.add('hidden'); $('#ptitle').textContent = it.title; $('#ppost').href = `${ES}/t/${it.topicId}`; $('#pcands').classList.add('hidden'); pn.classList.remove('faded'); document.body.classList.add('playing'); }
function closePlayer() { document.querySelectorAll('.resume').forEach(e => e.remove()); $('#pskip').classList.add('hidden'); $('#pview').classList.add('hidden'); requestAnimationFrame(() => { $('#main').scrollTop = listScroll; maybeMore(); }); pv.pause(); pv.removeAttribute('src'); pv.load(); pf.src = 'about:blank'; note(''); $('#player').classList.add('hidden'); $('#main').classList.remove('hidden'); document.body.classList.remove('playing'); current = null; autoArm = false; if (state?.follow) port.postMessage({ type: 'follow', on: false }); }
$('#pback').onclick = closePlayer;
$('#pskip').onclick = () => { if (curActions.length) vcmd('seek', { t: Math.max(0, curActions[0].at / 1000 - 2) }); $('#pskip').classList.add('hidden'); };
$('#pfull').onclick = () => { if (document.fullscreenElement) document.exitFullscreen(); else $('#player').requestFullscreen?.(); };
$('#pscripts').onclick = () => current && findScripts(current);
// video speed: a small button that opens a slider; the machine follows whatever speed the video plays at
let rate = 1;
function setRate(r) { rate = Math.round(Math.max(0.25, Math.min(2, r)) * 100) / 100; $('#prslider').value = rate; $('#prval').textContent = rate.toFixed(2) + 'x'; $('#prate').textContent = (rate === 1 ? '1' : rate.toFixed(2).replace(/0$/, '')) + 'x'; $('#prate').classList.toggle('on', rate !== 1); vcmd('rate', { r: rate }); }
$('#prate').onclick = e => { e.stopPropagation(); $('#prpop').classList.toggle('hidden'); };
$('#prslider').oninput = () => setRate(+$('#prslider').value);
$('#prreset').onclick = () => setRate(1);
document.addEventListener('click', e => { if (!e.target.closest('#prpop, #prate')) $('#prpop').classList.add('hidden'); });
$('#pchap').onclick = () => {
  const b = $('#pchaps'); if (!b.classList.contains('hidden')) { b.classList.add('hidden'); return; }
  b.innerHTML = (chapters.length ? '<h4>Chapters</h4>' + chapters.map((c, i) => `<div class="chap-row" data-i="${i}"><span class="ct">${fmtDur(c.at)}</span><span>${esc(c.name)}</span></div>`).join('') : '') +
    (myMarks().length ? '<h4>Your marks</h4>' + myMarks().map((m, i) => `<div class="chap-row" data-m="${i}"><span class="ct">${fmtDur(m.t * 1000)}</span><span>mark ${i + 1}</span><button class="ghost markx" data-x="${i}" title="remove">×</button></div>`).join('') : '');
  b.querySelectorAll('.chap-row[data-i]').forEach(r => r.onclick = () => { vcmd('seek', { t: chapters[+r.dataset.i].at / 1000 }); b.classList.add('hidden'); });
  b.querySelectorAll('.chap-row[data-m]').forEach(r => r.onclick = e => { if (e.target.closest('.markx')) { myMarks().splice(+e.target.closest('.markx').dataset.x, 1); chrome.storage.local.set({ marks }); chapBtn(); b.classList.add('hidden'); return; } vcmd('seek', { t: myMarks()[+r.dataset.m].t }); b.classList.add('hidden'); });
  b.classList.remove('hidden');
};
// the player's own clock (direct playback); framed players report through the content script
let endSeen = false;   // the engine eases cLOVER home when a video ends; here the next one is offered
let upNextOn = false; chrome.storage.local.get('upNext').then(v => { upNextOn = !!v.upNext; });
function upNext() {
  if (!upNextOn || !current) return;
  const nx = nextItem(false); if (!nx) return;
  const box = document.createElement('div'); box.className = 'resume'; let n = 8;
  box.innerHTML = `Up next: <b>${esc(nx.title.slice(0, 60))}</b> in <span>${n}</span> s <button>Play now</button> <button class="ghost">Cancel</button>`;
  $('.pstage').appendChild(box); const [go, no] = box.querySelectorAll('button');
  const t = setInterval(() => { n--; box.querySelector('span').textContent = n; if (n <= 0) { clearInterval(t); box.remove(); play(nx); } }, 1000);
  go.onclick = () => { clearInterval(t); box.remove(); play(nx); }; no.onclick = () => { clearInterval(t); box.remove(); };
}
// Next and previous. Next takes the queue first (＋ on a card), then a random playable post when Shuffle is on, else the next in the list.
let queue = [], hist = [], shuffleOn = false; chrome.storage.local.get('shuffle').then(v => { shuffleOn = !!v.shuffle; });
const playable = it => it && !it.dead && !it.hidden && !it.coll && !['paid', 'none', 'error'].includes(it.kind);
function nextItem(take) {
  if (queue.length) return take ? queue.shift() : queue[0];
  const pool = L.items.filter(it => playable(it) && it !== current);
  if (shuffleOn) { const fresh = pool.filter(it => !watched[it.rkey || it.topicId] && !hist.includes(it)); const from = fresh.length ? fresh : pool; return from[Math.floor(Math.random() * from.length)] || null; }
  const k = L.items.indexOf(current); return L.items.slice(k + 1).find(playable) || null;
}
function queueAdd(it, btn) { const i = queue.indexOf(it); if (i >= 0) queue.splice(i, 1); else queue.push(it); if (btn) btn.classList.toggle('on', i < 0); toast(i >= 0 ? 'taken off the queue' : `queued (${queue.length}): plays next`); $('#pnext').title = queue.length ? `next: ${queue.length} queued` : 'next video (queue first, then the list)'; }
$('#pnext').onclick = () => { const nx = nextItem(true); if (!nx) { toast('nothing more in the list'); return; } if (current) hist.push(current); play(nx); };
$('#pprev').onclick = () => { const pr = hist.pop(); if (!pr) { toast('no earlier video'); return; } play(pr); };
// Bookmarks: moments you mark in a video, kept per post next to the script's own chapters
let marks = {}; chrome.storage.local.get('marks').then(v => { marks = v.marks || {}; });
const markKey = () => current ? String(current.rkey || current.topicId || current.videoUrl) : '';
const myMarks = () => marks[markKey()] || [];
function chapBtn() { const n = chapters.length + myMarks().length; $('#pchap').classList.toggle('hidden', !n); $('#pchap').textContent = chapters.length && myMarks().length ? `chapters and marks (${n})` : chapters.length ? `chapters (${n})` : `marks (${n})`; }
$('#pmark').onclick = () => { const t = state?.clock?.t; if (!current || !(t >= 0)) return; const k = markKey(); (marks[k] = marks[k] || []).push({ t: Math.round(t * 10) / 10 }); marks[k].sort((a, b) => a.t - b.t); chrome.storage.local.set({ marks }); chapBtn(); toast('marked ' + fmtDur(t * 1000)); };
// intensity: a small button that opens a slider (same pattern as video speed)
setInterval(() => { if (current && !$('#player').classList.contains('hidden') && pv.src && !pv.classList.contains('hidden')) port.postMessage({ type: 'clock', t: pv.currentTime, paused: pv.paused || pv.ended, ended: pv.ended, waiting: pv.readyState < 3 || pv.seeking, rate: pv.playbackRate || 1, dur: pv.duration || 0, src: current.videoUrl || 'topic:' + current.topicId, title: current.title, depth: 0, area: 1e7, fromApp: true }); }, 100);
function onClockResume(c) {
  if (!current || !c || c.paused || !c.t) return;
  const dur = c.dur || 0, k = current.rkey || current.topicId; if (!k) return;
  if (dur > 60 && c.t > dur * 0.85 && !watched[k]) { watched[k] = Date.now(); saveSoon(['watched']); }
  if (dur && c.t > dur - 20) { if (resumeAt[k]) { delete resumeAt[k]; saveSoon(['resumeAt']); } return; }   // finished: nothing to resume
  if (c.t > 30 && (!resumeAt[k] || Math.abs(resumeAt[k].t - c.t) > 5)) { resumeAt[k] = { t: c.t, at: Date.now() }; const ks = Object.keys(resumeAt); if (ks.length > 300) delete resumeAt[ks.sort((a, b) => resumeAt[a].at - resumeAt[b].at)[0]]; saveSoon(['resumeAt']); }
}
function onClock(c) {
  onClockResume(c);
  const first = curActions[0]?.at || 0, t = (c?.t || 0) * 1000; $('#pskip').classList.toggle('hidden', !(current && first - t > 8000)); if (first) $('#pskip').textContent = `skip to the script (${fmtDur(first)})`;
  if (autoArm && state?.scriptName && !state.follow && c && !c.paused && c.t > 0.05) { autoArm = false; port.postMessage({ type: 'follow', on: true }); toast('following'); }
  // a script much longer or much shorter than the video is usually for a different cut of it
  if (current && c && c.dur > 30 && !current.durWarned && state?.scriptDuration) {
    const sd = state.scriptDuration / 1000; current.durWarned = true;
    if (sd > c.dur * 1.15 || sd < c.dur * 0.5) toast(`heads up: the script runs ${fmtDur(sd * 1000)} and this video ${fmtDur(c.dur * 1000)}. It may be for a different cut.`, true);
  }
}

async function findScripts(it) {
  const box = $('#pcands'); box.classList.remove('hidden'); box.innerHTML = `<h4>Scripts for “${esc(it.title)}”</h4><div class="empty">searching…</div>`;
  let own = []; try { if (it.topicId) own = (await topicDetails(it.topicId)).atts; } catch (_) {}
  const hit = bestInLib(it.title);
  const words = norm(it.title); const tries = [words.slice(0, 6).join(' '), words.slice(0, 4).join(' '), words.slice(0, 3).join(' ')].filter((q, i, a) => q && a.indexOf(q) === i);
  let topics = [];
  for (const q of tries) { try { const j = await fetchJson(`${ES}/search.json?q=${encodeURIComponent(q + ' category:14')}`); topics = (j.topics || []).filter(t => t.id !== it.topicId); if (topics.length) break; } catch (_) {} }
  topics = topics.map(t => ({ ...t, s: similarity(it.title, t.title) })).sort((a, b) => b.s - a.s).slice(0, 6);
  box.innerHTML = `<h4>Scripts for “${esc(it.title)}”</h4>` +
    (own.length > 1 ? '<div class="hint">files in this post</div>' + own.map(a => `<div class="cand"><div><b>${esc(a.name)}</b><div class="hint">${AXIS.test(a.name) ? 'extra axis (cLOVER uses the stroke file)' : state?.scriptName === a.name ? 'playing now' : 'stroke script'}</div></div><button data-own="${esc(a.href)}">Use</button></div>`).join('') + '<div class="hint" style="margin-top:8px">other posts</div>' : '') +
    (hit ? `<div class="cand"><div><b>${esc(hit.e.name)}</b><div class="hint">in your library</div></div><button data-lib="${hit.id}">Use</button></div>` : '') +
    topics.map(t => `<div class="cand"><div><b>${esc(cleanTitle(t.title))}</b><div class="hint">♥ ${t.like_count ?? 0} · <a href="${ES}/t/${t.id}" target="_blank">post</a></div></div><button data-topic="${t.id}">Use</button></div>`).join('') +
    (!hit && !topics.length ? '<div class="empty">nothing close on EroScripts.</div>' : '') +
    `<div class="candfoot"><label class="filebtn">Import a .funscript for this video<input type="file" id="candimport" accept=".funscript,application/json"></label><button class="ghost candclose">close</button></div>`;
  box.querySelector('.candclose').onclick = () => box.classList.add('hidden');
  box.querySelectorAll('[data-own]').forEach(b => b.onclick = async () => { b.textContent = '…'; try { const id = await ensureScript(it.topicId, b.dataset.own); await useScript(id, it.videoUrl || 'topic:' + it.topicId); box.classList.add('hidden'); autoArm = !NOFOLLOW; } catch (e) { toast(e.message, true); b.textContent = 'Use'; } });
  const key = it.videoUrl || 'topic:' + it.topicId;
  box.querySelectorAll('[data-lib]').forEach(b => b.onclick = async () => { await useScript(b.dataset.lib, key); box.classList.add('hidden'); autoArm = true; });
  box.querySelectorAll('[data-topic]').forEach(b => b.onclick = async () => { b.textContent = '…'; try { const id = await ensureScript(+b.dataset.topic); await useScript(id, key); box.classList.add('hidden'); autoArm = true; } catch (e) { toast(e.message, true); b.textContent = 'Use'; } });
  box.querySelector('#candimport').onchange = async (e) => { const f = e.target.files[0]; if (!f) return; const text = await f.text(); let json; try { json = JSON.parse(text); } catch (_) { toast('not a funscript'); return; } const id = 'f' + Date.now().toString(36); lib[id] = { id, name: f.name, title: it.title, topicId: null, videoUrl: it.videoUrl, added: Date.now(), points: json.actions?.length || 0, duration: json.actions?.length ? json.actions[json.actions.length - 1].at : 0, text }; await saveLib(); await useScript(id, key); box.classList.add('hidden'); autoArm = true; };
}

// ---------- library drawer ----------
function renderLib() {
  const el = $('#liblist'); const items = Object.values(lib).sort((a, b) => b.added - a.added);
  el.innerHTML = items.length ? items.map(e => `<div class="lib"><div><div class="t">${esc(e.name.replace(/\.funscript$/i, ''))}</div><div class="meta">${e.points} points · ${fmtDur(e.duration)}${e.videoUrl ? ' · ' + esc(hostName(e.videoUrl)) : ''}${e.topicId ? ' · <a href="' + ES + '/t/' + e.topicId + '" target="_blank">post</a>' : ''}</div></div><div class="acts">${e.topicId ? `<button data-play="${e.id}">Play</button>` : `<button data-use="${e.id}">Use</button>`}<button data-del="${e.id}" class="ghost">Remove</button></div></div>`).join('') : '<div class="empty">nothing yet. Play a script, or import a file.</div>';
  el.querySelectorAll('[data-play]').forEach(b => b.onclick = () => { const e = lib[b.dataset.play]; $('#library').classList.remove('open'); play({ topicId: e.topicId, title: e.title, thumb: '', likes: 0, videoUrl: e.videoUrl, kind: e.kind || hostKind(e.videoUrl), host: hostName(e.videoUrl), pending: false, hasFile: true }); });
  el.querySelectorAll('[data-use]').forEach(b => b.onclick = () => { useScript(b.dataset.use); toast('script loaded; play a video in Local files'); });
  el.querySelectorAll('[data-del]').forEach(b => b.onclick = async () => { delete lib[b.dataset.del]; for (const k of Object.keys(pairs)) if (pairs[k] === b.dataset.del) delete pairs[k]; await saveLib(); renderLib(); });
}

// ---------- now bar ----------
const T = 223.5;
// the depth gauge is also the Max depth control: drag anywhere on it, the pink handle shows the cap, the board gets it on release
(() => { const g = $('#gauge'); let tk = ''; for (let i = 0; i <= 8; i++) tk += `<b style="left:${i * 25.4 / T * 100}%"><em>${i}</em></b>`; $('#gticks').innerHTML = tk;
  const inchAt = e => { const r = g.getBoundingClientRect(); return Math.max(0.2, Math.min(T / 25.4, Math.round(((e.clientX - r.left) / r.width) * T / 25.4 * 10) / 10)); };
  let drag = false;
  g.addEventListener('pointerdown', e => { if (!state?.wsOk) { toast('cLOVER is not connected'); return; } drag = true; g.setPointerCapture(e.pointerId); g.classList.add('drag'); window.capPreview = inchAt(e); renderNow(); });
  g.addEventListener('pointermove', e => { if (!drag) return; window.capPreview = inchAt(e); renderNow(); });
  const done = e => { if (!drag) return; drag = false; g.classList.remove('drag'); const v = window.capPreview; window.capHold = Date.now() + 1500; window.capPreview = null;
    port.postMessage({ type: 'cmd', cmd: `dset dh=${(v * 25.4).toFixed(1)}` }); window.capSent = v; renderNow(); };
  g.addEventListener('pointerup', done); g.addEventListener('pointercancel', done); })();
function renderNow() {
  if (!state) return;
  const b = state.board || {}; const tk = b.tk || [0, 0]; let dk = b.dk || [0, T];
  const m = $('#machine'); m.classList.toggle('on', !!state.wsOk); m.classList.toggle('off', !state.wsOk); m.classList.toggle('live', tk[0] === 1);
  $('#mtext').textContent = !state.wsOk ? `cLOVER not reachable at ${state.host}` : tk[0] === 1 ? `following · ${Math.round(b.p)} mm` : tk[0] === 2 ? 'armed, waiting for the video' : (b.m || 'ready');
  $('#nscript').textContent = state.scriptName ? `${state.scriptName.replace(/\.funscript$/i, '')} · ${state.points} points · ${fmtDur(state.scriptDuration)}` : 'none loaded';
  $('#follow').disabled = !state.scriptName; $('#follow').textContent = state.follow ? 'FOLLOWING' : 'FOLLOW'; $('#follow').classList.toggle('on', !!state.follow);
  $('#sync').textContent = (state.syncMs > 0 ? '+' : '') + state.syncMs + ' ms';
  $('#hold').classList.toggle('on', !!state.hold); $('#hold').textContent = state.hold ? 'HOLDING' : 'HOLD'; $('#flip').classList.toggle('on', !!state.invert); $('#flip').title = state.invert ? 'flipped: script 0 = deep. Click for the usual way' : 'script 0 = home, 100 = deep (usual). Click to flip';
  if (window.capPreview != null) dk = [0, window.capPreview * 25.4]; else if (window.capSent != null && Date.now() < (window.capHold || 0)) dk = [0, window.capSent * 25.4];
  $('#grange').style.left = (dk[0] / T * 100) + '%'; $('#grange').style.width = ((dk[1] - dk[0]) / T * 100) + '%'; $('#gcap').style.left = (dk[1] / T * 100) + '%';
  $('#gpos').style.left = `calc(${(b.p || 0) / T * 100}% - 2px)`;
  if (state.scriptPos != null && state.scriptName) { const travel = state.invert ? (100 - state.scriptPos) / 100 : state.scriptPos / 100; $('#gtgt').style.left = ((dk[0] + travel * (dk[1] - dk[0])) / T * 100) + '%'; $('#gtgt').style.display = ''; } else $('#gtgt').style.display = 'none';
  $('#gdepth').textContent = `max depth ${(dk[1] / 25.4).toFixed(1)} in` + (state.autoTrim > 0 ? ` · auto depth holding back ${Math.round(state.autoTrim * 100)}%` : '');
}
$('#follow').onclick = () => { autoArm = false; port.postMessage({ type: 'follow', on: !state?.follow }); };
// the STOP button turns into HOME only when the carriage has sat still away from home for a moment, so mashing it always stops
let lastP = null, stillSince = 0;
function stopMode() { const b = state?.board; if (!state?.wsOk || !b || state.follow) return 'stop'; return (b.p || 0) > 2 && b.tk?.[0] === 0 && Date.now() - stillSince > 1500 ? 'home' : 'stop'; }
setInterval(() => { const p = state?.board?.p; if (p == null || lastP == null || Math.abs(p - lastP) > 0.3) stillSince = Date.now(); lastP = p; const m = stopMode(); $('#stop').textContent = m === 'home' ? 'HOME' : 'STOP'; $('#stop').classList.toggle('home', m === 'home'); }, 250);
$('#stop').onclick = () => { autoArm = false; if (stopMode() === 'home') { port.postMessage({ type: 'home' }); toast('going home'); } else { port.postMessage({ type: 'stop' }); toast(state?.follow ? 'stopped, easing home (STOP again to halt where it is)' : 'halted'); } };
$('#minus').onclick = () => port.postMessage({ type: 'sync', ms: (state?.syncMs || 0) - 50 });
$('#plus').onclick = () => port.postMessage({ type: 'sync', ms: (state?.syncMs || 0) + 50 });
$('#flip').onclick = () => port.postMessage({ type: 'invert', on: !state?.invert });
$('#hold').onclick = () => port.postMessage({ type: 'hold', on: !state?.hold });
document.addEventListener('keyup', e => { if ((e.key === 'h' || e.key === 'H') && state?.hold && !e.target.closest?.('input')) port.postMessage({ type: 'hold', on: false }); });
$('#machine').onclick = () => { $('#settings').classList.add('open'); };
setInterval(() => { if (state?.follow || DEBUG) port.postMessage({ type: 'getState' }); }, 500);

// ---------- settings drawer ----------
const dirty = new Set(); ['#sdhi', '#slead', '#shost', '#smax'].forEach(s => $(s).addEventListener('input', () => dirty.add(s)));
function renderSettings() {
  if (!state) return;
  const dk = state.board?.dk || [0, T];
  if (!dirty.has('#sdhi')) $('#sdhi').value = (dk[1] / 25.4).toFixed(1);
  $('#sdnow').textContent = state.wsOk ? `cLOVER has ${(dk[1] / 25.4).toFixed(1)} in (${dk[1].toFixed(0)} mm of ${T} mm travel)` : 'cLOVER is not reachable; the range is kept on the machine';
  document.querySelectorAll('input[name=sdir]').forEach(r => r.checked = r.value === (state.invert ? 'deep' : 'home'));
  if (!dirty.has('#slead')) $('#slead').value = state.baseLatencyMs ?? 0;
  if (!dirty.has('#smax')) $('#smax').value = state.maxSpeed ? (state.maxSpeed / 25.4).toFixed(1) : '';
  $('#sshrink').checked = !!state.shrink; $('#sautonow').textContent = state.shrink && state.autoTrim > 0 ? `Right now it is holding back ${Math.round(state.autoTrim * 100)} percent.` : ''; document.querySelectorAll('input[name=shold]').forEach(r => r.checked = r.value === (state.holdMode || 'still'));
  const tc = state.board?.tc || [0, 0]; $('#stc').checked = !!tc[0]; $('#stcinv').checked = !!tc[1]; $('#stcaddr').textContent = state.host || 'clover.local'; $('#stcnow').textContent = state.wsOk ? (state.board?.tc ? (tc[0] ? 'on' : 'off') : 'needs cLOVER firmware 0.11 or newer') : '';
  document.querySelectorAll('input[name=sstyle]').forEach(r => { if (!dirty.has('sstyle')) r.checked = r.value === (state.style || 'smooth'); }); $('#sshuffle').checked = shuffleOn;
  if (!dirty.has('#swarm')) $('#swarm').value = state.warmMin || 0; if (!dirty.has('#sdrop')) $('#sdrop').value = state.holdDrop || 0;
  $('#supnext').checked = upNextOn; $('#sfill').checked = !!state.fillGaps;
  $('#shidden').textContent = Object.keys(hiddenPosts).length ? `${Object.keys(hiddenPosts).length} posts hidden` : 'no posts hidden';
  if (!dirty.has('#shost')) $('#shost').value = state.host || 'clover.local';
}
document.querySelectorAll('input[name=sstyle]').forEach(r => r.onchange = () => dirty.add('sstyle'));
$('#sshuffle').onchange = () => { shuffleOn = $('#sshuffle').checked; chrome.storage.local.set({ shuffle: shuffleOn }); };
['#swarm', '#sdrop'].forEach(q => $(q).oninput = () => dirty.add(q));
$('#sedgeapply').onclick = () => { dirty.delete('#swarm'); dirty.delete('#sdrop'); port.postMessage({ type: 'tune', warmMin: +$('#swarm').value || 0, holdDrop: +$('#sdrop').value || 0 }); toast('saved'); };
$('#supnext').onchange = () => { upNextOn = $('#supnext').checked; chrome.storage.local.set({ upNext: upNextOn }); };
$('#sunhide').onclick = () => { hiddenPosts = {}; chrome.storage.local.set({ hiddenPosts }); toast('hidden posts are back'); renderSettings(); };
$('#setbtn').onclick = () => { renderSettings(); $('#settings').classList.add('open'); };
// settings save as they change: each section's hidden Apply runs when one of its fields is committed
document.querySelectorAll('#settings .autosave').forEach(b => b.closest('section').addEventListener('change', e => { if (e.target.matches('input')) b.click(); }));
$('#setclose').onclick = () => { $('#settings').classList.remove('open'); dirty.clear(); renderSettings(); };
$('#sdapply').onclick = () => {
  let lo = 0, hi = parseFloat($('#sdhi').value);
  if (!(lo >= 0) || !(hi > lo) || hi > T / 25.4 + 0.01) { toast('max depth goes from 0.2 to 8.8 in'); return; }
  port.postMessage({ type: 'cmd', cmd: `dset dl=${(lo * 25.4).toFixed(1)} dh=${(hi * 25.4).toFixed(1)}` }); toast(`max depth ${hi.toFixed(1)} in`); dirty.delete('#sdhi');
};
document.querySelectorAll('input[name=shold]').forEach(r => r.onchange = () => { port.postMessage({ type: 'tune', holdMode: r.value }); toast({ still: 'HOLD waits where it is', tease: 'HOLD keeps a slow short tease stroke going', home: 'HOLD eases back home' }[r.value]); });
const tcSend = () => { port.postMessage({ type: 'cmd', cmd: `tcode ${$('#stc').checked ? 'on' : 'off'} inv=${$('#stcinv').checked ? 1 : 0}` }); toast($('#stc').checked ? 'other players can drive cLOVER (TCode, port 8000)' : 'TCode off'); };
$('#stc').onchange = tcSend; $('#stcinv').onchange = tcSend;
document.querySelectorAll('input[name=sdir]').forEach(r => r.onchange = () => port.postMessage({ type: 'invert', on: r.value === 'deep' }));
$('#smotionapply').onclick = () => { const ins = parseFloat($('#smax').value); const mmps = ins > 0 ? ins * 25.4 : 0; dirty.delete('sstyle'); port.postMessage({ type: 'tune', maxSpeed: mmps, style: (document.querySelector('input[name=sstyle]:checked') || {}).value || 'smooth', fillGaps: $('#sfill').checked, shrink: $('#sshrink').checked }); dirty.delete('#smax'); toast(mmps ? `top speed ${ins} in/s` : 'no speed limit (the machine\'s own)'); };
$('#sleadapply').onclick = () => { dirty.delete('#slead'); const v = Math.max(0, Math.min(600, +$('#slead').value || 0)); port.postMessage({ type: 'lead', ms: v }); toast(`lead ${v} ms`); };
$('#shostapply').onclick = () => { dirty.delete('#shost'); const h = $('#shost').value.trim() || 'clover.local'; port.postMessage({ type: 'host', host: h }); toast('connecting to ' + h); };

// ---------- local files ----------
const lp = $('#lplayer');
$('#lvideo').onchange = async () => { const f = $('#lvideo').files[0]; if (!f) return; lp.src = URL.createObjectURL(f); const hit = bestInLib(f.name); if (hit) { await useScript(hit.id, 'file:' + f.name); $('#lmatch').textContent = 'matched ' + hit.e.name; } else if (state?.scriptName) $('#lmatch').textContent = 'using the loaded script: ' + state.scriptName; else $('#lmatch').textContent = 'no matching script in the library; pick one'; };
$('#lscript').onchange = async () => { const f = $('#lscript').files[0]; if (!f) return; const text = await f.text(); let json; try { json = JSON.parse(text); } catch (_) { toast('not a funscript'); return; } const id = 'f' + Date.now().toString(36); lib[id] = { id, name: f.name, title: f.name, topicId: null, videoUrl: '', added: Date.now(), points: json.actions?.length || 0, duration: json.actions?.length ? json.actions[json.actions.length - 1].at : 0, text }; await saveLib(); await useScript(id, $('#lvideo').files[0] ? 'file:' + $('#lvideo').files[0].name : ''); $('#lmatch').textContent = 'using ' + f.name; };
lp.addEventListener('play', () => { if (!NOFOLLOW && state?.scriptName && !state.follow) port.postMessage({ type: 'follow', on: true }); });
setInterval(() => { if (lp.src && $('#local').classList.contains('open')) port.postMessage({ type: 'clock', t: lp.currentTime, paused: lp.paused || lp.ended, waiting: lp.readyState < 3 || lp.seeking, rate: lp.playbackRate || 1, dur: lp.duration || 0, src: 'local', title: $('#lvideo').files[0]?.name || '' }); }, 100);

// ---------- wiring ----------
function syncChips() {
  $('#modes').classList.toggle('dim', mode === 'saved');
  const eff = sort || (query ? 'best' : 'new');
  $('#modes').querySelectorAll('[data-sort]').forEach(b => b.classList.toggle('sel', b.dataset.sort === eff));
  $('#modes [data-sort="best"]').classList.toggle('hidden', !query);
  $('#modes').querySelectorAll('[data-tag]').forEach(b => b.classList.toggle('sel', b.dataset.tag === tag));
  $('#modes').querySelectorAll('[data-filt]').forEach(b => b.classList.toggle('on', !!filt[b.dataset.filt]));
  chrome.storage.local.set({ view: { sort, tag, filt } });
  const bits = [query && `“${query}”`, tag && tag.replace(/-/g, ' '), { hot: 'hot this week', month: 'top this month', year: 'top this year', new: 'newest' }[sort] || (query ? 'best match' : 'newest')].filter(Boolean);
  if (!DEBUG) $('#modehint').textContent = mode === 'saved' ? 'your saved posts' : (src === 'coll' ? 'collections · ' : 'free scripts · ') + bits.join(' · ');
}
function refresh() { if (mode === 'saved') { mode = 'list'; $('#savedbtn').classList.remove('on'); } syncChips(); if (!$('#player').classList.contains('hidden')) closePlayer(); gather(); }
// every chip is a toggle. Sort chips only sort, tag chips only narrow, the search box only searches; they combine and none clears another
$('#modes').querySelectorAll('[data-sort]').forEach(b => b.onclick = () => { const v = b.dataset.sort; sort = (v === 'best' || (v === 'new' && !query) || sort === v) ? '' : v; refresh(); });
$('#modes').querySelectorAll('[data-tag]').forEach(b => b.onclick = () => { tag = tag === b.dataset.tag ? '' : b.dataset.tag; refresh(); });
$('#modes').querySelectorAll('[data-filt]').forEach(b => b.onclick = () => { filt[b.dataset.filt] = !filt[b.dataset.filt]; refresh(); });
$('#search').onsubmit = e => { e.preventDefault(); query = $('#q').value.trim(); refresh(); };
$('#q').addEventListener('input', () => { if (!$('#q').value.trim() && query) { query = ''; refresh(); } });
$('#qclear').onclick = () => { $('#q').value = ''; if (query) { query = ''; refresh(); } };
$('#home').onclick = () => { if (!$('#player').classList.contains('hidden')) closePlayer(); };
$('#collbtn').onclick = () => { src = src === 'coll' ? 'free' : 'coll'; $('#collbtn').classList.toggle('on', src === 'coll'); if (mode === 'saved') { mode = 'list'; $('#savedbtn').classList.remove('on'); } refresh(); };
$('#collclose').onclick = () => $('#coll').classList.remove('open');
$('#savedbtn').onclick = () => { mode = mode === 'saved' ? 'list' : 'saved'; $('#savedbtn').classList.toggle('on', mode === 'saved'); if (!$('#player').classList.contains('hidden')) closePlayer(); syncChips(); gather(); };
$('#psave').onclick = () => current && toggleSave(current);
// overlay: the script graph drawn over the bottom of the video (BounceX-Viewer style), or under it
let overlay = false;
function setOverlay(on) { overlay = on; const g = $('.pgraphwrap'); (on ? $('.pstage') : $('#player')).appendChild(g); g.classList.toggle('over', on); $('#poverlay').classList.toggle('on', on); chrome.storage.local.set({ overlay: on }); }
$('#poverlay').onclick = () => setOverlay(!overlay);
chrome.storage.local.get('overlay').then(v => { if (v.overlay) setOverlay(true); });
$('#libbtn').onclick = () => { renderLib(); $('#library').classList.add('open'); };
$('#libclose').onclick = () => $('#library').classList.remove('open');
$('#localbtn').onclick = () => $('#local').classList.add('open');
$('#localclose').onclick = () => { $('#local').classList.remove('open'); lp.pause(); };
$('#libimport').onchange = async () => { for (const f of $('#libimport').files) { const text = await f.text(); let json; try { json = JSON.parse(text); } catch (_) { continue; } const id = 'f' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5); lib[id] = { id, name: f.name, title: f.name, topicId: null, videoUrl: '', added: Date.now(), points: json.actions?.length || 0, duration: json.actions?.length ? json.actions[json.actions.length - 1].at : 0, text }; } await saveLib(); renderLib(); toast('imported'); };
// one way to drive whichever video is showing: the page's own player, or the site's video inside the frame
function vcmd(cmd, a = {}) {
  if (!pv.classList.contains('hidden') && pv.src) {
    if (cmd === 'toggle') pv.paused ? pv.play() : pv.pause();
    if (cmd === 'rel') pv.currentTime = Math.max(0, Math.min((pv.duration || 1e9) - 0.5, pv.currentTime + a.dt));
    if (cmd === 'seek') pv.currentTime = a.t;
    if (cmd === 'rate') pv.playbackRate = a.r;
  } else if (!pf.classList.contains('hidden')) pf.contentWindow?.postMessage({ __cloverCmd: cmd, ...a }, '*');
}
document.addEventListener('keydown', e => {
  if (e.target.closest && e.target.closest('input, textarea, select')) return;
  const inPlayer = !$('#player').classList.contains('hidden');
  if (e.key === 'Escape') { if (document.fullscreenElement) return; if ($('.drawer.open')) { $('.drawer.open').classList.remove('open'); dirty.clear(); renderSettings(); return; } if (inPlayer) closePlayer(); return; }
  if ((e.key === 'h' || e.key === 'H') && !e.repeat) { port.postMessage({ type: 'hold', on: true }); return; }
  if (e.key === 's' || e.key === 'S') { autoArm = false; port.postMessage({ type: 'stop' }); toast(state?.follow ? 'stopped, easing home (S again to halt where it is)' : 'halted'); return; }
  if (!inPlayer) { if (e.key === '/') { e.preventDefault(); $('#q').focus(); } return; }
  if (e.key === 'f' || e.key === 'F') { $('#pfull').click(); return; }
  if (e.key === ' ') { e.preventDefault(); vcmd('toggle'); }
  if (e.key === 'ArrowRight') { e.preventDefault(); vcmd('rel', { dt: 5 }); }
  if (e.key === 'ArrowLeft') { e.preventDefault(); vcmd('rel', { dt: -5 }); }
});

(async () => {
  await loadStore(); renderLib();
  const v = (await chrome.storage.local.get('view')).view; if (v) { sort = v.sort || ''; tag = v.tag || ''; filt = { playable: true, flat: true, ...(v.filt || {}) }; }
  const h = new URLSearchParams(location.hash.slice(1));
  if (h.get('find')) { query = h.get('find'); $('#q').value = query; }
  syncChips(); await gather();
  if (h.get('topic')) { const id = +h.get('topic'); const it = L.items.find(x => x.topicId === id) || { topicId: id, title: 'topic ' + id, thumb: '', likes: 0, videoUrl: '', kind: 'pending', host: '', pending: true }; play(it); }
})();
