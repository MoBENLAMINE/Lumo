// Nilo, drawn from the app's own numbers (qml/Mascot.qml, qml/Clothes.js).
import { CLOTHES } from './clothes.js';
export const TAU = Math.PI * 2;
export const clamp = (x, a = 0, b = 1) => Math.min(b, Math.max(a, x));
export const lerp = (a, b, t) => a + (b - a) * t;
export const rgb = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
export const mix = (a, b, k) => { const A = rgb(a), B = rgb(b); return '#' + A.map((x, i) => Math.round(lerp(x, B[i], k)).toString(16).padStart(2, '0')).join(''); };
export const alpha = (h, a) => { const c = rgb(h); return `rgba(${c[0]},${c[1]},${c[2]},${a})`; };
function rr(c, x, y, w, h, r) { c.beginPath(); c.roundRect(x, y, w, h, r); }
const BODY = '#D97757', SHADE = '#2A0D06';
const P = new Map(), path = d => P.get(d) || (P.set(d, new Path2D(d)), P.get(d));
export const LIGHT = { working: '#8FE3FF', thinking: '#C4B8FF', alert: '#FFC85C', sad: '#8FB0FF', love: '#FF7AA8', sleeping: '#9AA9C2' };
const glows = new Map();
function glow(c, x, y, r, col, a, sy = 1) {
  let g = glows.get(col); if (!g) { g = document.createElement('canvas'); g.width = g.height = 128; const k = g.getContext('2d'), q = k.createRadialGradient(64, 64, 0, 64, 64, 64); q.addColorStop(0, alpha(col, 1)); q.addColorStop(1, alpha(col, 0)); k.fillStyle = q; k.fillRect(0, 0, 128, 128); glows.set(col, g); }
  c.save(); c.globalAlpha *= a; c.drawImage(g, x - r, y - r * sy, 2 * r, 2 * r * sy); c.restore();
}
function cloths(c, list) {
  for (const q of list || []) {
    c.save(); c.globalAlpha *= q.o ?? 1; const p = path(q.d);
    if (q.f) { if (q.to) { const m = q.d.match(/-?\d+(\.\d+)?/g).map(Number), g = q.across ? c.createLinearGradient(20, 0, 80, 0) : c.createLinearGradient(0, span(q)[0], 0, span(q)[1]); g.addColorStop(0, q.f); g.addColorStop(1, q.to); c.fillStyle = g; } else c.fillStyle = q.f; c.fill(p, 'evenodd'); }
    if (q.s) { c.strokeStyle = q.s; c.lineWidth = q.w || 1; c.lineCap = 'round'; c.lineJoin = 'round'; if (q.dash) { c.setLineDash([q.dash, q.dash]); c.lineCap = 'butt'; } c.stroke(p); }
    c.restore();
  }
}
const spans = new Map();
function span(q) { // top and bottom of a path, through the browser's own geometry
  if (!spans.has(q.d)) { const s = document.createElementNS('http://www.w3.org/2000/svg', 'svg'), e = document.createElementNS('http://www.w3.org/2000/svg', 'path'); e.setAttribute('d', q.d); s.append(e); document.body.append(s); const b = e.getBBox(); s.remove(); spans.set(q.d, [b.y, b.y + b.height]); }
  return spans.get(q.d);
}
function nub(c, x, y, reach, out, rot, arm) {
  c.save(); c.translate(out < 0 ? x + reach : x, y + 7); c.rotate(rot * Math.PI / 180); c.translate(out < 0 ? -reach : 0, -7);
  if (arm && arm[0]) { c.fillStyle = arm[0]; rr(c, -1, -1, reach + 1, 16, 5); } else { c.fillStyle = mix(BODY, SHADE, .08); rr(c, 0, 0, reach, 14, 5); } c.fill();
  if (arm && arm[1]) { c.fillStyle = arm[1]; rr(c, out < 0 ? -1.2 : reach - 4.2, -1.2, 5.4, 16.4, 2.2); c.fill(); }
  c.restore();
}
/** opts: mood, gx, gy (gaze −1…1), blink 0…1 (1 closed), sq (squash), lean (rad), dy, arm (deg, right arm raised), armL, head, outfit, legs [4 lifts], aura, open (eye height) */
export function nilo(c, x, y, s, o = {}) {
  const m = o.mood || 'idle', light = LIGHT[m] || '#EEF8FF', ink = mix(light, '#FFFFFF', .12), G = m === 'happy' || m === 'wink' ? '#6FE3A5' : LIGHT[m] || mix(BODY, '#FFFFFF', .42);
  const H = CLOTHES.heads[o.head] || {}, O = CLOTHES.outfits[o.outfit] || {}, sq = o.sq || 0, u = s / 100;
  c.save(); c.translate(x, y);
  if (o.ground !== 0) { const lift = clamp(1 + (o.dy || 0) / s * 1.2, .3, 1); c.save(); c.globalAlpha *= .26 * lift; c.fillStyle = '#000'; c.beginPath(); c.ellipse(0, 1 * u, 36 * u * lift, 5 * u * lift, 0, 0, TAU); c.fill(); c.restore(); }
  c.translate(0, o.dy || 0); if (o.lean) c.rotate(o.lean); c.scale(1 + sq * .7, 1 - sq); if (o.turn !== undefined) c.scale(o.turn, 1); c.scale(u, u); c.translate(-50, -98);
  if (o.aura) glow(c, 50, 48, 78, G, .34 * o.aura);
  cloths(c, O.back); cloths(c, H.back);
  const up = m === 'happy' || m === 'love' || m === 'wink';
  nub(c, up ? -1.5 : 0, m === 'sad' ? 53 : 50, up ? 15.5 : 14, -1, (up ? -14 : 0) - (o.armL || 0) * -1, O.arm);
  if (!o.arm) nub(c, 86, m === 'sad' ? 53 : 50, up || m === 'alert' ? 15.5 : 14, 1, up ? 14 : m === 'alert' ? -20 : 0, O.arm);
  [20, 34, 57, 71].forEach((lx, i) => {
    const l = (o.legs && o.legs[i]) || 0; c.save(); c.translate(0, -l * 6); c.fillStyle = mix(BODY, SHADE, .18); rr(c, lx, 80, 9, 17, 3.3); c.fill();
    if (O.leg) { const [cl, to, hem, shoe, sole, low] = O.leg, q = z => z && z !== '0' ? '#' + z.slice(4).toLowerCase() : null, T = parseFloat(to); const b = (z, a, t, w, h, r) => { if (z = q(z)) { c.fillStyle = z; rr(c, lx + a, t, w, h, r); c.fill(); } };
      b(cl, -.8, 79, 10.6, 1 + 17 * T, 2.2); b(hem, -1.6, 79 + 16 * T, 12.2, 3.4, 1.6); b(shoe, -1.2, low === 'true' ? 92.5 : 89.5, 11.4, low === 'true' ? 5 : 8, 2.6); b(sole, -1.4, 95.4, 11.8, 2.2, 1.1); }
    c.restore();
  });
  let g = c.createLinearGradient(0, 3.5, 0, 86); g.addColorStop(0, mix(BODY, '#FFFFFF', .17)); g.addColorStop(.55, BODY); g.addColorStop(1, mix(BODY, SHADE, .22)); c.fillStyle = g; rr(c, 5.5, 3.5, 89, 82.5, 24); c.fill();
  c.save(); c.clip(); glow(c, 50, 45, 50, G, .24, .9); c.restore();
  c.strokeStyle = alpha(mix(G, '#FFFFFF', .3), .34); c.lineWidth = 1.5; rr(c, 6.6, 4.6, 86.8, 80.3, 23); c.stroke();
  c.save(); c.translate(32.5, 11.5); c.rotate(-9 * Math.PI / 180); c.globalAlpha *= .33; c.fillStyle = '#fff'; rr(c, -13, -3.5, 26, 7, 3.5); c.fill(); c.restore();
  cloths(c, O.body); cloths(c, H.body);
  g = c.createLinearGradient(0, 22, 0, 70); g.addColorStop(0, '#1C1C26'); g.addColorStop(1, '#09090E'); c.fillStyle = g; rr(c, 13, 22, 74, 48, 21.5); c.fill(); c.strokeStyle = alpha(G, .72); c.lineWidth = 1.5; rr(c, 13.75, 22.75, 72.5, 46.5, 20.8); c.stroke();
  if (up) { c.save(); c.globalAlpha *= .7; c.fillStyle = '#FF8FA3'; rr(c, 18, 55.5, 8.5, 4.5, 2.25); c.fill(); rr(c, 73.5, 55.5, 8.5, 4.5, 2.25); c.fill(); c.restore(); }
  const gx = (o.gx || 0) * 4.5, gy = (o.gy || 0) * 3.5, bl = 1 - .92 * (o.blink || 0);
  for (const i of [0, 1]) {
    const ex = (i ? 65.7 : 34.3) + gx, ey = 44 + gy, k = m === 'happy' || (m === 'wink' && i) ? 'arc' : m === 'love' ? 'heart' : m === 'sleeping' ? 'closed' : 'open';
    c.save(); c.translate(ex, 45.5); c.scale(1, bl); c.translate(0, ey - 45.5);
    glow(c, 0, 0, 18, G, .4); c.fillStyle = ink; c.strokeStyle = ink; c.lineCap = 'round';
    if (k === 'open') { const z = m === 'alert' ? 1.17 : 1, w = 14 * z, h = 21.5 * z * (o.open ?? (m === 'working' ? .78 : 1)); rr(c, -w / 2, -h / 2, w, h, Math.min(w, h) * .43); c.fill(); if (h > 11) { c.fillStyle = '#fff'; c.beginPath(); c.arc(2.24 * z, -h / 2 + h * .28, 2.4 * z, 0, TAU); c.fill(); }
      if (m === 'alert') { c.fillStyle = ink; c.save(); c.translate(0, -17.5); c.rotate((i ? 1 : -1) * -8 * Math.PI / 180); rr(c, -5.5, -1.3, 11, 2.6, 1.3); c.fill(); c.restore(); } }
    else if (k === 'arc') { c.lineWidth = 4.9; c.beginPath(); c.moveTo(-10.5, 5.8); c.quadraticCurveTo(0, -14, 10.5, 5.8); c.stroke(); }
    else if (k === 'closed') { c.lineWidth = 4; c.beginPath(); c.moveTo(-10.5, -3); c.quadraticCurveTo(0, 6.5, 10.5, -3); c.stroke(); }
    else { c.scale(1 + .1 * (o.pump || 0), 1 + .1 * (o.pump || 0)); c.scale(.99, .99); c.translate(-12, -12); c.fill(path('M12 21l-1.5 -1.4c-5.2 -4.7 -8.5 -7.7 -8.5 -11.4c0 -3 2.4 -5.2 5.4 -5.2c1.7 0 3.4 0.8 4.6 2.1c1.2 -1.3 2.9 -2.1 4.6 -2.1c3 0 5.4 2.2 5.4 5.2c0 3.7 -3.3 6.7 -8.5 11.4z')); }
    c.restore();
  }
  c.strokeStyle = ink; c.fillStyle = ink; c.lineCap = 'round';
  if (up) { c.lineWidth = 3.2; c.beginPath(); c.moveTo(42.8, 58.2); c.quadraticCurveTo(50, 65.4, 57.2, 58.2); c.stroke(); }
  else if (m === 'alert') { c.lineWidth = 2.4; c.beginPath(); c.arc(50, 60.2, 2.55, 0, TAU); c.stroke(); }
  else if (o.talk) { c.lineWidth = 2.4; rr(c, 45, 60.2 - 1.4 - o.talk * 2.6, 10, 2.8 + o.talk * 5.2, 2.6); c.fill(); }
  else { const w = m === 'working' || m === 'sleeping' ? 6 : 9; c.globalAlpha *= .85; rr(c, 50 - w / 2, 58.8, w, 2.8, 1.4); c.fill(); c.globalAlpha /= .85; }
  cloths(c, O.front); cloths(c, H.front);
  if (o.arm) nub(c, 88, 50, 26, 1, o.arm, O.arm);
  c.restore();
}
// The wave the app plays: up, three swings, down. t in seconds.
export function waveArm(t) { if (t < 0 || t > 1.46) return 0; if (t < .22) return -55 * (t / .22) || -.1; const k = (t - .22) / .34; if (k < 3) { const f = k % 1; return lerp(-45, -100, f < .5 ? .5 - .5 * Math.cos(f * TAU) : .5 - .5 * Math.cos(f * TAU)); } return -45 * (1 - (t - 1.24) / .22); }
