/* Realm 1, the Backyard (concept 01, with the designer's notes of 2026-11-27: "The backyard stripes are too distinct. More
   bushes. Less stripes."): a lawn at noon ringed with bushes, faint mowing stripes, clover and daisies, a hedge, a garden
   hose and its sprinkler. Moves (PawAmbient.cpp): the sprinkler's spray, dandelion seeds, two butterflies. */
'use strict';
const { W, H, TAU, INK, mix, ell, circ, blob, paint } = require('./kit');

const LAWN = '#7CC657', STRIPE = '#82CA5E', DEEP = '#5EA844', CLOVER = '#4E9A3C', HEDGE = '#3F8A3A', HEDGEHI = '#4E9C45',
  SOIL = '#8A5A3C', DAISY = '#FFF8E8', YEL = '#FFD23F', HOSE = '#E4572E', STONE = '#BDB7A6';

function clover(c, x, y, s, a) { c.save(); c.translate(x, y); c.rotate(a); c.scale(s, s); c.globalAlpha = 0.6; c.fillStyle = CLOVER; for (let i = 0; i < 3; i++) { const b = i / 3 * TAU; circ(c, Math.cos(b) * 4.5, Math.sin(b) * 4.5, 4.2); c.fill(); } c.restore(); }
function daisy(c, x, y, s, a) { c.save(); c.translate(x, y); c.rotate(a); c.scale(s, s); c.fillStyle = DAISY; for (let i = 0; i < 7; i++) { const b = i / 7 * TAU; ell(c, Math.cos(b) * 5, Math.sin(b) * 5, 3.6, 1.9, b); c.fill(); } c.fillStyle = YEL; circ(c, 0, 0, 2.6); c.fill(); c.restore(); }
function tulip(c, x, y, col) { c.fillStyle = '#4E9A3C'; ell(c, x - 10, y + 7, 9, 4, -0.5); c.fill(); ell(c, x + 10, y + 7, 9, 4, 0.5); c.fill(); for (let i = 0; i < 5; i++) { const a = i / 5 * TAU; circ(c, x + Math.cos(a) * 6, y + Math.sin(a) * 6, 6.5); paint(c, col, 2); } circ(c, x, y, 4); paint(c, mix(col, '#2B2233', 0.25), 0); }
function bush(c, x, y, r, R) {
  const parts = [];
  for (let i = 0; i < 7; i++) { const a = i / 7 * TAU + R() * 0.5, d = r * (0.35 + R() * 0.25); parts.push([x + Math.cos(a) * d, y + Math.sin(a) * d * 0.8, r * (0.42 + R() * 0.2)]); }
  parts.push([x, y, r * 0.55]);
  c.fillStyle = 'rgba(30,70,20,0.2)'; for (const p of parts) { circ(c, p[0] + 10, p[1] + 14, p[2]); c.fill(); }
  c.fillStyle = INK; for (const p of parts) { circ(c, p[0], p[1], p[2] + 2.8); c.fill(); }
  c.fillStyle = HEDGE; for (const p of parts) { circ(c, p[0], p[1], p[2]); c.fill(); }
  c.fillStyle = '#357A31'; for (const p of parts) { circ(c, p[0] + p[2] * 0.25, p[1] + p[2] * 0.3, p[2] * 0.5); c.fill(); }
  c.fillStyle = HEDGEHI; for (const p of parts) { circ(c, p[0] - p[2] * 0.3, p[1] - p[2] * 0.35, p[2] * 0.38); c.fill(); }
  const berry = R() < 0.5 ? '#E8484F' : '#FFF8E8';
  for (let b = 0; b < 5; b++) { const ba = R() * TAU, bd = R() * r * 0.6; circ(c, x + Math.cos(ba) * bd, y + Math.sin(ba) * bd * 0.8, 2.6); paint(c, berry, 1.2); }
}

function base(c, R) {
  c.fillStyle = LAWN; c.fillRect(0, 0, W, H);
  c.save(); c.translate(W / 2, H / 2); c.rotate(-0.32); c.fillStyle = STRIPE;
  for (let k = -6; k <= 6; k += 2) c.fillRect(k * 190, -900, 190, 1800);
  c.restore();
  c.fillStyle = 'rgba(70,140,60,0.22)'; ell(c, 170, 420, 150, 90, -0.4); c.fill();
  c.save(); c.globalAlpha = 0.35; c.strokeStyle = DEEP; c.lineWidth = 1.6; c.lineCap = 'round';
  for (let i = 0; i < 1400; i++) { const x = R() * W, y = R() * H; c.beginPath(); c.moveTo(x, y); c.lineTo(x + (R() - 0.5) * 5, y - 4 - R() * 6); c.stroke(); }
  c.restore();
  for (let p = 0; p < 16; p++) { const cx = 60 + R() * (W - 120), cy = 80 + R() * (H - 160); for (let j = 0; j < 7; j++) clover(c, cx + (R() - 0.5) * 70, cy + (R() - 0.5) * 40, 0.8 + R() * 0.5, R() * TAU); }
  for (let d = 0; d < 30; d++) daisy(c, 40 + R() * (W - 80), 60 + R() * (H - 120), 0.8 + R() * 0.4, R() * TAU);
}

function top(c, R) {
  const bumps = [];
  for (let x = -20; x < W + 40; x += 46) bumps.push([x + (R() - 0.5) * 14, 30 + (R() - 0.5) * 10, 28 + R() * 8]);
  c.fillStyle = INK; c.fillRect(0, 0, W, 30);
  for (const b of bumps) { circ(c, b[0], b[1], b[2] + 2.8); c.fill(); }
  c.fillStyle = HEDGE; c.fillRect(0, 0, W, 28);
  for (const b of bumps) { circ(c, b[0], b[1], b[2]); c.fill(); }
  c.fillStyle = HEDGEHI; for (const b of bumps) { circ(c, b[0] - 7, b[1] - 6, b[2] * 0.45); c.fill(); }
  for (let b = 0; b < 18; b++) { circ(c, R() * W, 8 + R() * 40, 3); paint(c, '#E8484F', 1.4); }
  const BUSH = [[16, 240, 46], [26, 330, 34], [1262, 250, 48], [1248, 370, 36], [1266, 460, 30], [610, 716, 44], [700, 708, 34], [830, 716, 42], [370, 210, 24], [780, 300, 28], [560, 540, 20]];
  for (const b of BUSH) bush(c, b[0], b[1], b[2], R);
  blob(c, 90, 690, 190, 95, 14, 0.08, R); paint(c, SOIL, 3);
  blob(c, 90, 702, 160, 70, 12, 0.1, R); paint(c, '#7A4D33', 0);
  const tul = [[40, 640, '#E8484F'], [95, 625, '#FFD23F'], [150, 645, '#FF8FB1'], [205, 668, '#E8484F'], [60, 690, '#FFF8E8'], [130, 688, '#E8484F'], [250, 702, '#FFD23F']];
  for (const t of tul) tulip(c, t[0], t[1], t[2]);
  c.beginPath(); c.moveTo(460, 740); c.bezierCurveTo(430, 640, 260, 640, 210, 560); c.bezierCurveTo(170, 500, 120, 520, 92, 486);
  c.lineCap = 'round'; c.lineJoin = 'round'; c.strokeStyle = INK; c.lineWidth = 15; c.stroke(); c.strokeStyle = HOSE; c.lineWidth = 10; c.stroke(); c.strokeStyle = 'rgba(255,196,170,0.7)'; c.lineWidth = 2.5; c.stroke();
  circ(c, 80, 476, 15); paint(c, '#8E97A0', 2.6); circ(c, 80, 476, 6); paint(c, '#C9CED6', 2);
  const st = [[1240, 560], [1170, 610], [1095, 650], [1015, 690], [935, 714]];
  for (const s of st) { blob(c, s[0], s[1], 34, 24, 9, 0.12, R); paint(c, STONE, 2.6); blob(c, s[0] - 6, s[1] - 5, 16, 9, 7, 0.15, R); paint(c, '#D3CEBF', 0); }
  c.fillStyle = 'rgba(20,40,10,0.18)'; ell(c, 864, 142, 13, 5); c.fill();
  circ(c, 860, 130, 11); paint(c, '#D7F04A', 2.4); c.beginPath(); c.arc(851, 130, 9, -1, 1); c.strokeStyle = '#FFFFFF'; c.lineWidth = 2; c.stroke();
}

function butterfly(col) {
  return c => {
    for (const s of [1, -1]) { c.save(); c.scale(s, 1); ell(c, -8, -4, 8, 6); paint(c, col, 2); ell(c, -6, 6, 6, 4.5); paint(c, col, 2); c.restore(); }
    ell(c, 0, 0, 1.8, 7); paint(c, INK, 0);
  };
}

module.exports = {
  tier: 'tier_1', name: 'Backyard', base, top,
  sprites: [
    { name: 'amb_butterfly_yellow', r: 18, draw: butterfly(YEL) },
    { name: 'amb_butterfly_pink', r: 18, draw: butterfly('#FF8FB1') },
  ],
};
