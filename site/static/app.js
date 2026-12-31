import { nilo, waveArm, clamp, lerp, mix, alpha, TAU } from './nilo.js';

const $ = (s, r = document) => r.querySelector(s), $$ = (s, r = document) => [...r.querySelectorAll(s)];
const still = matchMedia('(prefers-reduced-motion: reduce)');
const rtl = document.dir === 'rtl';
const T = JSON.parse($('#strings').textContent);
const root = document.documentElement, body = document.body;
const sections = $$('main > section'), LAST = sections.length - 1;

/* ------------------------------------------------------------ the day ---- */
// One row per section. x: where Nilo stands, s: his size (share of the height).
const DAY = [
  { sky: ['#7FB2EA', '#FFDDBF'], far: '#A9A6D6', near: '#7F7CB8', mid: '#E9A77C', dune: '#DB8258', sun: [.60, .56, '#FFF1D0'], star: 0, lamp: 0, x: .74, s: .40, xm: .5, sm: .25, mood: 'happy' },
  { sky: ['#5FB2EC', '#D5EEF3'], far: '#93BFD6', near: '#5F97B5', mid: '#F2B878', dune: '#E89A5C', sun: [.52, .30, '#FFF9E2'], star: 0, lamp: 0, x: .72, s: .25, xm: .80, sm: .15, mood: 'working' },
  { sky: ['#6DB6E8', '#F4EBCB'], far: '#9DBFCB', near: '#6A97A8', mid: '#F3BA70', dune: '#E9994F', sun: [.50, .16, '#FFFBEA'], star: 0, lamp: 0, x: .72, s: .25, xm: .80, sm: .15, mood: 'alert' },
  { sky: ['#74B4E2', '#FBE6B8'], far: '#A9BCC4', near: '#76939F', mid: '#F3B568', dune: '#E8924A', sun: [.56, .20, '#FFF6D2'], star: 0, lamp: 0, x: .70, s: .34, xm: .78, sm: .17, mood: 'idle' },
  { sky: ['#86AEDD', '#FFD08F'], far: '#B7A9BE', near: '#8A7C9E', mid: '#EFA25C', dune: '#DE8145', sun: [.60, .34, '#FFEDB4'], star: 0, lamp: 0, x: .72, s: .25, xm: .82, sm: .15, mood: 'happy', head: 'headphones' },
  { sky: ['#4B3A86', '#F4845F'], far: '#8A5488', near: '#5F3C70', mid: '#C9604F', dune: '#A84A45', sun: [.66, .60, '#FFD08A'], star: .15, lamp: .25, x: .72, s: .27, xm: .84, sm: .12, mood: 'happy', head: 'tarbouche' },
  { sky: ['#241F52', '#B4527A'], far: '#5C3B76', near: '#41295C', mid: '#7D3C57', dune: '#5E2D4B', sun: [.72, .84, '#FFB27A'], star: .55, lamp: .5, x: .90, s: .21, xm: .89, sm: .085, mood: 'idle' },
  { sky: ['#100E2E', '#3B2E63'], far: '#2C2450', near: '#1F1A3D', mid: '#33244A', dune: '#241A3A', sun: [.78, 1.1, '#FFB27A'], star: 1, lamp: .8, x: .72, s: .36, xm: .78, sm: .19, mood: 'idle' },
  { sky: ['#07071A', '#1E1A42'], far: '#171431', near: '#100E27', mid: '#1D1732', dune: '#151026', sun: [.8, 1.2, '#FFB27A'], star: 1, lamp: 1, x: .5, s: .34, xm: .5, sm: .24, mood: 'sleeping' },
];
const minutes = sections.map(s => { const [h, m] = s.dataset.time.split(':').map(Number); return h * 60 + m; });

/* ---------------------------------------------------------- the canvas --- */
const cv = $('#scene'), c = cv.getContext('2d');
let W = 0, H = 0, D = 1, small = false, p = 0, here = -1;
const me = { head: undefined, outfit: undefined, mood: null, moodTill: 0, gx: 0, gy: 0, tx: 0, ty: 0, blink: 0, blinkAt: 0, wave: -9, walk: 0, px: 0, py: 0, ps: 0, hop: -9 };
const noise = n => { const s = Math.sin(n * 127.1) * 43758.5453; return s - Math.floor(s); };
const STARS = Array.from({ length: 150 }, (_, i) => [noise(i + 1), noise(i + 201) * .66, .5 + noise(i + 401) * 1.1, .35 + noise(i + 601) * .65]);

function size() {
  W = innerWidth; H = innerHeight; D = Math.min(devicePixelRatio || 1, 2); small = W < 820 && H > W;
  cv.width = Math.round(W * D); cv.height = Math.round(H * D); draw(performance.now());
}
const at = (k, i, f) => { const a = DAY[i], b = DAY[Math.min(i + 1, LAST)]; return typeof a[k] === 'number' ? lerp(a[k], b[k], f) : mix(a[k], b[k], f); };

function ridge(base, high, step, shift, seed, fill, face) {
  const pts = [], from = Math.floor(shift / step) - 1, to = Math.ceil((shift + W) / step) + 1;
  for (let i = from; i <= to; i++) pts.push([i * step - shift + noise(i + seed) * step * .35, base - high * ((i & 1 ? .25 : .62) + noise(i * 3 + seed) * .38)]);
  c.fillStyle = fill; c.beginPath(); c.moveTo(pts[0][0], H); pts.forEach(q => c.lineTo(q[0], q[1])); c.lineTo(pts.at(-1)[0], H); c.fill();
  c.fillStyle = face; // the side away from the sun
  for (let i = 1; i < pts.length - 1; i++) if (!((i + from) & 1)) { const [x, y] = pts[i], n = pts[i + 1]; c.beginPath(); c.moveTo(x, y); c.lineTo(n[0], n[1]); c.lineTo(n[0] - step * .28, H); c.lineTo(x - step * .16, y + high * .55); c.fill(); }
}
const wave = (x, a) => Math.sin(x * a[0] + a[1]) * a[2] + Math.sin(x * a[3] + a[4]) * a[5];
function dune(base, shape, shift, fill) {
  const y = x => base + H * wave((x + shift) / H, shape);
  c.fillStyle = fill; c.beginPath(); c.moveTo(0, H + 2); for (let x = 0; x <= W + 12; x += 12) c.lineTo(x, y(x)); c.lineTo(W + 12, H + 2); c.fill();
  return y;
}
const MID = [1.7, .4, .035, 3.1, 1.2, .014], FRONT = [1.25, 2.1, .022, 2.9, .3, .008];

function draw(t) {
  const i = Math.min(Math.floor(p), LAST), f = p - i, e = f * f * (3 - 2 * f), a = DAY[i], b = DAY[Math.min(i + 1, LAST)];
  c.setTransform(D, 0, 0, D, 0, 0);
  const top = mix(a.sky[0], b.sky[0], e), low = mix(a.sky[1], b.sky[1], e), side = rtl ? -1 : 1, X = x => rtl ? 1 - x : x;
  let g = c.createLinearGradient(0, 0, 0, H * .78); g.addColorStop(0, top); g.addColorStop(1, low); c.fillStyle = g; c.fillRect(0, 0, W, H);
  const star = at('star', i, e);
  if (star > .01) for (const [x, y, r, o] of STARS) { c.globalAlpha = star * o * (1 - y); c.fillStyle = '#FFF6E6'; c.beginPath(); c.arc(x * W, y * H, r, 0, TAU); c.fill(); }
  c.globalAlpha = 1;
  // sun, then moon
  const sx = X(lerp(a.sun[0], b.sun[0], e)) * W, sy = lerp(a.sun[1], b.sun[1], e) * H, sr = Math.min(W, H) * .062, sc = mix(a.sun[2], b.sun[2], e);
  if (sy < H) { g = c.createRadialGradient(sx, sy, sr * .6, sx, sy, sr * 7); g.addColorStop(0, alpha(sc, .55)); g.addColorStop(1, alpha(sc, 0)); c.fillStyle = g; c.fillRect(0, 0, W, H); c.fillStyle = sc; c.beginPath(); c.arc(sx, sy, sr, 0, TAU); c.fill(); }
  const night = clamp((p - 6.2) / .8);
  if (night > 0) { const mx = X(small ? lerp(.84, .15, clamp(p - 7)) : .93) * W, my = lerp(.5, small ? lerp(.12, .17, clamp(p - 7)) : .2, night) * H, r = sr * .72; c.globalAlpha = night; c.fillStyle = '#FFF1D8'; c.beginPath(); c.arc(mx, my, r, -.9, 2.2); c.arc(mx - r * .43, my - r * .33, r * .84, 1.95, -.65, true); c.fill(); c.globalAlpha = 1; }

  const way = side * p * Math.min(W, H * 1.4);
  const far = at('far', i, e), near = at('near', i, e), front = at('dune', i, e), lamp = at('lamp', i, e);
  ridge(H * .85, H * .18, H * .24, way * .10, 11, far, mix(far, near, .35));
  ridge(H * .885, H * .15, H * .19, way * .22, 47, near, mix(near, '#1A1030', .14));
  dune(H * (small ? .82 : .85), MID, way * .5, at('mid', i, e));
  const y = dune(H * (small ? .875 : .905), FRONT, way * .9, front);

  // Nilo walks along the front dune
  const x = small ? lerp(a.xm, b.xm, e) : lerp(a.x, b.x, e), s = (small ? lerp(a.sm, b.sm, e) : lerp(a.s, b.s, e)) * H;
  const nx = X(x) * W, ny = y(nx) + s * .015, slope = Math.atan2(y(nx + s * .3) - y(nx - s * .3), s * .6);
  if (lamp > .01) { // at night he is the lamp
    g = c.createRadialGradient(nx, ny - s * .4, 0, nx, ny - s * .4, s * 2.1); g.addColorStop(0, alpha('#FFB48F', .34 * lamp)); g.addColorStop(1, alpha('#FFB48F', 0)); c.fillStyle = g; c.fillRect(0, 0, W, H);
    c.save(); c.translate(nx, ny + s * .03); c.scale(1, .16); g = c.createRadialGradient(0, 0, 0, 0, 0, s * 1.5); g.addColorStop(0, alpha('#FFC9A3', .5 * lamp)); g.addColorStop(1, alpha('#FFC9A3', 0)); c.fillStyle = g; c.beginPath(); c.arc(0, 0, s * 1.5, 0, TAU); c.fill(); c.restore();
  }
  const walking = me.speed > .02 ? Math.min(1, me.speed * 3) : 0, st = me.walk;
  const mood = me.moodTill > t ? me.mood : asked && here === 2 ? asked : talking ? 'happy' : DAY[here < 0 ? 0 : here].mood;
  const jump = clamp((t - me.hop) / 420), hop = jump < 1 ? Math.sin(jump * Math.PI) : 0;
  const head = me.head === undefined ? DAY[Math.max(here, 0)].head : me.head;
  nilo(c, nx, ny, s, {
    mood: walking && mood === 'sleeping' ? 'idle' : mood, head, outfit: me.outfit, aura: .5 + lamp * .5,
    gx: clamp(me.gx + walking * me.dir * side * .9, -1, 1), gy: me.gy, blink: mood === 'sleeping' ? 0 : me.blink,
    legs: walking ? [0, 1, 2, 3].map(k => Math.max(0, Math.sin(st + k * Math.PI)) * walking) : undefined,
    dy: -(Math.abs(Math.sin(st)) * .025 * walking + hop * .16) * s, lean: slope * .5 + walking * me.dir * side * .05,
    arm: !still.matches && waveArm((t - me.wave) / 1000) || 0, talk: talking ? .4 + .4 * Math.sin(t / 70) : 0,
  });
  me.px = nx; me.py = ny; me.ps = s;
  poke.style.cssText = `width:${s}px;height:${s}px;transform:translate(${nx - s / 2}px,${ny - s}px)`;
}

/* ------------------------------------------------------------- the loop -- */
let raf = 0, last = 0, lastP = 0;
me.speed = 0; me.dir = 1;
const wake = () => { if (!raf) { last = performance.now(); raf = requestAnimationFrame(frame); } };
function frame(t) {
  const dt = Math.min(.05, (t - last) / 1000) || .016; last = t; raf = 0;
  const v = (p - lastP) / dt; lastP = p;
  if (still.matches) me.speed = 0; else { me.speed = lerp(me.speed, Math.abs(v), .3); if (Math.abs(v) > .01) me.dir = Math.sign(v); }
  me.walk += Math.min(me.speed, 1.4) * dt * 16;
  me.gx = lerp(me.gx, me.tx, .14); me.gy = lerp(me.gy, me.ty, .14);
  const b = t - me.blinkAt; me.blink = b > 0 && b < 170 ? Math.sin(b / 170 * Math.PI) : 0;
  draw(t); clock();
  if (me.speed > .01 || Math.abs(me.gx - me.tx) + Math.abs(me.gy - me.ty) > .01 || b < 180 || t - me.wave < 1500 || t - me.hop < 430 || talking || me.moodTill > t || animating) raf = requestAnimationFrame(frame);
}
(function blinkNow() { setTimeout(() => { if (!document.hidden && !still.matches) { me.blinkAt = performance.now(); wake(); } blinkNow(); }, 2400 + Math.random() * 3200); })();
if (!still.matches) addEventListener('pointermove', ev => {
  if (ev.pointerType === 'touch') return;
  me.tx = clamp((ev.clientX - me.px) / (W * .4), -1, 1); me.ty = clamp((ev.clientY - me.py + me.ps * .55) / (H * .4), -1, 1); wake();
}, { passive: true });

/* ------------------------------------------------------------ the island - */
const island = $('.island'), panels = Object.fromEntries($$('[data-panel]', island).map(e => [e.dataset.panel, e])), clocks = $$('.clock'), nav = $$('.day a');
let panel = '', asked = null, talking = false;
const DEFAULT = ['calm', 'agents', 'ask', 'dictate', 'page', 'theme', 'phone', 'calm', 'night'];
let told = '';
function clock() {
  const i = Math.min(Math.floor(p), LAST), m = Math.round(lerp(minutes[i], minutes[Math.min(i + 1, LAST)], p - i) );
  const s = `${String(Math.floor(m / 60)).padStart(2, '0')}:${String(m % 60).padStart(2, '0')}`;
  if (s !== told) { told = s; clocks.forEach(e => e.textContent = s); }
}
function open(name) {
  if (!panels[name]) return;
  panel = name;
  for (const [k, e] of Object.entries(panels)) { const on = k === name; e.classList.toggle('on', on); e.inert = !on; }
  island.classList.toggle('bare', !!panels[name].dataset.bare); island.classList.toggle('alert', name === 'ask');
  fit();
}
function fit() { const e = panels[panel]; if (!e) return; island.style.width = e.offsetWidth + 'px'; island.style.height = e.offsetHeight + 'px'; }
new ResizeObserver(fit).observe(island.firstElementChild);
Object.values(panels).forEach(e => new ResizeObserver(() => { if (e.dataset.panel === panel) fit(); }).observe(e));

function face(el) { // a small Nilo in the island
  const s = 48, q = el.getContext('2d'); el.width = el.height = s * 3; q.scale(3, 3);
  nilo(q, s / 2, s * .93, s * .74, { mood: el.dataset.mood, head: el.dataset.head, ground: 0 });
}
$$('canvas[data-mood]').forEach(face);

function arrive(i) {
  if (i === here) return;
  const before = here; here = i;
  body.dataset.at = i; body.dataset.tone = sections[i].dataset.tone;
  island.dataset.at = i; me.head = me.outfit = undefined; me.moodTill = 0;
  nav.forEach((a, k) => k === i ? a.setAttribute('aria-current', 'location') : a.removeAttribute('aria-current'));
  sections.forEach((s, k) => s.classList.toggle('here', k === i));
  if (before === 2) replay(); if (before === 3) hush(true);
  if (i >= 4) $$('img[data-src]').forEach(im => { im.src = im.dataset.src; im.removeAttribute('data-src'); });
  open(DEFAULT[i]); if (i === 0) me.wave = performance.now() + 500;
  wake();
}

/* ------------------------------------------------------- one notch, one section */
let animating = 0, quiet = 0, peak = 0, tops = [];
const measure = () => { root.classList.remove('loose'); if (sections.some(s => { const k = s.querySelector('.copy'); return k.offsetTop < 0 || k.offsetTop + k.offsetHeight > s.offsetHeight + 1; })) root.classList.add('loose'); tops = sections.map(s => s.offsetTop); };
const paged = () => !root.classList.contains('loose');
function follow() {
  const y = scrollY; let i = 0; while (i < LAST && y >= tops[i + 1]) i++;
  const len = (tops[i + 1] ?? tops[i] + 1) - tops[i]; p = clamp(i + clamp((y - tops[i]) / len), 0, LAST);
  const free = !paged(); // words leave before they reach the top bar
  sections.forEach((s, k) => { s.firstElementChild.style.opacity = free ? 1 : clamp(1.25 - Math.abs(p - k) * 2.5); });
  arrive(Math.round(p)); wake();
}
addEventListener('scroll', follow, { passive: true });
function go(i, focus) {
  i = clamp(i, 0, LAST); if (animating && i === animating.to) return;
  const from = scrollY, to = tops[i], far = Math.abs(to - from); if (focus) sections[i].querySelector('h1,h2').focus({ preventScroll: true });
  if (far < 1) return;
  if (still.matches) { scrollTo({ top: to, behavior: 'instant' }); return; }
  const run = animating = { to: i }, t0 = performance.now(), ms = 900 + Math.min(900, (far / innerHeight - 1) * 160);
  root.classList.add('moving'); // snapping would fight the animation
  (function step(t) {
    if (animating !== run) return;
    const k = clamp((t - t0) / ms), e = k < .5 ? 4 * k ** 3 : 1 - (-2 * k + 2) ** 3 / 2;
    scrollTo({ top: lerp(from, to, e), behavior: 'instant' });
    if (k < 1) requestAnimationFrame(step); else { animating = 0; root.classList.remove('moving'); }
  })(t0);
}
const now = () => animating ? animating.to : Math.round(p);
addEventListener('wheel', ev => {
  if (ev.ctrlKey || Math.abs(ev.deltaX) > Math.abs(ev.deltaY) || !paged()) return;
  ev.preventDefault();
  const t = performance.now(), d = Math.abs(ev.deltaY) * (ev.deltaMode === 1 ? 33 : ev.deltaMode === 2 ? 800 : 1), rest = t - quiet; quiet = t;
  if (animating) { peak = Math.max(peak, d); return; }
  // a trackpad keeps coasting after the finger leaves: only a new push counts
  if (rest < 140 && d <= peak * 1.15 && d < 90) { peak = Math.max(d, peak * .96); return; }
  if (d < 3) return;
  peak = d; go(now() + Math.sign(ev.deltaY));
}, { passive: false });
addEventListener('keydown', ev => {
  if (ev.ctrlKey || ev.altKey || ev.metaKey || !paged() || ev.target.closest?.('input,textarea,select')) return;
  const onButton = ev.target.closest?.('button,a,summary');
  const by = { ArrowDown: 1, PageDown: 1, ArrowUp: -1, PageUp: -1, ' ': onButton ? 0 : ev.shiftKey ? -1 : 1 }[ev.key];
  if (by) { ev.preventDefault(); go(now() + by); } else if (ev.key === 'Home') { ev.preventDefault(); go(0); } else if (ev.key === 'End') { ev.preventDefault(); go(LAST); }
});
$$('a[href^="#"]').forEach(a => a.addEventListener('click', ev => { const i = sections.findIndex(s => '#' + s.id === a.getAttribute('href')); if (i >= 0) { ev.preventDefault(); go(i, true); } }));

/* ------------------------------------------------------- things to try ---- */
const poke = $('.poke'), say = $('#say');
const feel = (mood, ms) => { me.mood = mood; me.moodTill = performance.now() + ms; me.hop = still.matches ? -9 : performance.now(); wake(); };
const CLOSET = [['tarbouche'], ['jellaba', 'jellaba'], ['crown'], ['lion'], ['student'], ['engineer'], ['wizard'], ['astronaut', 'astronaut'], ['sunglasses'], [null]];
let worn = 0;
poke.addEventListener('click', () => {
  if (here === 5) { worn = (worn + 1) % CLOSET.length; [me.head, me.outfit] = CLOSET[worn]; feel('happy', 900); say.textContent = T.clothes[worn]; }
  else feel(here === LAST ? 'idle' : 'love', 1300);
});

// 11:28, a request
const status = $('#asked');
let back = 0;
function answer(yes) {
  asked = yes ? 'happy' : 'idle'; status.textContent = yes ? T.allowed : T.denied; $('#replay').hidden = false;
  open(yes ? 'allowed' : 'denied'); feel(asked, 1200); $('#replay').focus({ preventScroll: true });
}
function replay() { asked = null; status.textContent = ''; $('#replay').hidden = true; if (here === 2) { open('ask'); wake(); } }
$('#allow').addEventListener('click', () => answer(true)); $('#deny').addEventListener('click', () => answer(false)); $('#replay').addEventListener('click', () => { replay(); $('#allow').focus({ preventScroll: true }); });

// 14:05, dictation: the sentence is written in advance, the microphone stays off
const hold = $('#hold'), heard = $('#heard'), typed = $('#typed'), words = T.speech.split(' ');
let said = 0, ticking = 0, auto = false;
function speak(alone) {
  if (talking || here !== 3) return; talking = true; auto = alone; said = 0; heard.textContent = ''; typed.textContent = ''; hold.classList.add('on'); island.classList.add('rec'); wake();
  (function next() { if (!talking) return; if (said < words.length) { heard.textContent = words.slice(Math.max(0, ++said - 4), said).join(' '); ticking = setTimeout(next, 230); } else if (auto) ticking = setTimeout(hush, 350); })();
}
function hush(drop) { if (!talking) return; talking = false; clearTimeout(ticking); hold.classList.remove('on'); island.classList.remove('rec'); heard.textContent = T.listen; if (drop !== true) { typed.textContent = words.slice(0, said).join(' '); feel('happy', 900); } }
let pressed = 0;
hold.addEventListener('pointerdown', ev => { if (ev.button) return; hold.setPointerCapture(ev.pointerId); pressed = performance.now(); speak(false); });
const lift = () => { if (!pressed) return; const short = performance.now() - pressed < 450; pressed = 0; if (short && talking) auto = true; else hush(); };
hold.addEventListener('pointerup', lift); hold.addEventListener('pointercancel', lift); hold.addEventListener('contextmenu', ev => ev.preventDefault());
hold.addEventListener('click', ev => { if (ev.detail === 0) speak(true); }); // keyboard and screen readers
addEventListener('keydown', ev => { if (here !== 3) return; if (ev.key === 'Control' && !ev.repeat) speak(false); else if (talking && ev.key !== 'Control') hush(true); });
addEventListener('keyup', ev => { if (ev.key === 'Control') hush(); });
addEventListener('blur', () => hush(true));

// 16:00, the pages, and 17:45, the themes
function choose(group, cb) { const all = $$(group + ' button'); all.forEach(b => b.addEventListener('click', () => { all.forEach(o => o.setAttribute('aria-pressed', o === b)); cb(b.dataset.v, b.textContent.trim()); })); }
const show = (im, name, alt) => { im.src = T.img[name]; im.alt = alt; };
choose('#pages', (v, n) => show($('[data-panel=page] img'), 'page-' + v, n));
let theme = 'zellige', light = 'd', themeName = $('#themes [aria-pressed=true]').textContent.trim();
const dress = () => show($('[data-panel=theme] img'), `theme-${theme}-${light}`, themeName);
choose('#themes', (v, n) => { theme = v; themeName = n; dress(); }); choose('#light', v => { light = v; dress(); });
$$('.island img').forEach(im => im.addEventListener('load', fit));

// 19:20, the phone
for (const b of document.querySelectorAll('#tap, #wtap')) b.addEventListener('click', () => { $('.stage').classList.add('done'); $('#tap').hidden = $('#wtap').hidden = true; $('#phonesay').textContent = T.phoneDone; feel('happy', 1500); });

/* ----------------------------------------------------------------- start - */
addEventListener('resize', () => { const i = now(); animating = 0; root.classList.remove('moving'); measure(); if (paged()) scrollTo({ top: tops[i], behavior: 'instant' }); size(); follow(); });
root.classList.add('js'); measure(); size(); follow(); document.fonts?.ready.then(fit); requestAnimationFrame(() => island.classList.add('ready'));
