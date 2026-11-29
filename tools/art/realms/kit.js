/* The realm concepts' drawing helpers (https://claude.ai/artifact/PecQKwecfTriwB18yZBcyf, 2026-11-27), shared by the twelve
   realm modules. The same functions the concept pages drew with: a seeded random stream, colour mixing, rounded rects,
   wobbly blobs, the ink line, soft glows, speckle. Units are the concept's: a 1280 x 720 screen (the game scales it by
   1.5 to 1920 x 1080). The C++ side's twin is Source/Pawpocalypse/Realm/PawAmbient.cpp (the moving parts). */
'use strict';

const W = 1280, H = 720, TAU = Math.PI * 2, INK = '#2B2233';

// mulberry32: the concepts' stream. PawAmbient.cpp has the same one (the moving parts' particles are laid out with it).
function rng(a) {
  return function () {
    a |= 0; a = a + 0x6D2B79F5 | 0;
    let t = Math.imul(a ^ a >>> 15, 1 | a);
    t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t;
    return ((t ^ t >>> 14) >>> 0) / 4294967296;
  };
}
function hx(h) { return [parseInt(h.slice(1, 3), 16), parseInt(h.slice(3, 5), 16), parseInt(h.slice(5, 7), 16)]; }
function rgba(h, a) { const v = hx(h); return 'rgba(' + v[0] + ',' + v[1] + ',' + v[2] + ',' + a + ')'; }
function mix(a, b, k) { const A = hx(a), B = hx(b); return 'rgb(' + Math.round(A[0] + (B[0] - A[0]) * k) + ',' + Math.round(A[1] + (B[1] - A[1]) * k) + ',' + Math.round(A[2] + (B[2] - A[2]) * k) + ')'; }
function wrap(v, m) { return ((v % m) + m) % m; }
function ell(c, x, y, rx, ry, rot) { c.beginPath(); c.ellipse(x, y, Math.max(0.1, rx), Math.max(0.1, ry), rot || 0, 0, TAU); }
function circ(c, x, y, r) { c.beginPath(); c.arc(x, y, Math.max(0.1, r), 0, TAU); }
function rr(c, x, y, w, h, r) {
  r = Math.max(0, Math.min(r, w / 2, h / 2));
  c.beginPath(); c.moveTo(x + r, y); c.arcTo(x + w, y, x + w, y + h, r); c.arcTo(x + w, y + h, x, y + h, r);
  c.arcTo(x, y + h, x, y, r); c.arcTo(x, y, x + w, y, r); c.closePath();
}
function blob(c, cx, cy, rx, ry, n, j, R) {
  const p = [];
  for (let i = 0; i < n; i++) { const a = i / n * TAU, k = 1 + (R() * 2 - 1) * j; p.push([cx + Math.cos(a) * rx * k, cy + Math.sin(a) * ry * k]); }
  c.beginPath(); const l = p[n - 1]; c.moveTo((l[0] + p[0][0]) / 2, (l[1] + p[0][1]) / 2);
  for (let i = 0; i < n; i++) { const q = p[i], s = p[(i + 1) % n]; c.quadraticCurveTo(q[0], q[1], (q[0] + s[0]) / 2, (q[1] + s[1]) / 2); }
  c.closePath();
}
function paint(c, fill, lw, stroke) {
  if (fill) { c.fillStyle = fill; c.fill(); }
  if (lw) { c.lineJoin = 'round'; c.lineCap = 'round'; c.lineWidth = lw; c.strokeStyle = stroke || INK; c.stroke(); }
}
function glow(c, x, y, r, col, a) {
  const g = c.createRadialGradient(x, y, 0, x, y, r); g.addColorStop(0, rgba(col, a)); g.addColorStop(1, rgba(col, 0));
  c.fillStyle = g; c.beginPath(); c.arc(x, y, r, 0, TAU); c.fill();
}
function dots(c, R, n, x0, y0, x1, y1, r0, r1, cols, a) {
  c.globalAlpha = a;
  for (let i = 0; i < n; i++) { c.fillStyle = cols[Math.floor(R() * cols.length)]; circ(c, x0 + R() * (x1 - x0), y0 + R() * (y1 - y0), r0 + R() * (r1 - r0)); c.fill(); }
  c.globalAlpha = 1;
}
function line(c, x0, y0, x1, y1, w, col) { c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth = w; c.strokeStyle = col; c.lineCap = 'round'; c.stroke(); }

module.exports = { W, H, TAU, INK, rng, hx, rgba, mix, wrap, ell, circ, rr, blob, paint, glow, dots, line };
