/* Realm 2, the Alley (concept 02): rain at night between two brick walls, neon pink and cyan in the puddles, a dumpster,
   boxes, a fish skeleton, a manhole. Moves (PawAmbient.cpp): rain, rings in the puddles, the neon fish flickering,
   steam from the manhole. */
'use strict';
const { W, H, TAU, INK, rgba, ell, circ, rr, blob, paint, glow, dots, line } = require('./kit');

const ASPH = '#1D2130', ASPH2 = '#252A3B', CRACK = '#343B52', PUD = '#2A3350', PINK = '#FF3D8B', CYAN = '#3DE0FF',
  BRICK = '#5E2A36', BRICK2 = '#6E3341', MORTAR = '#3A1B24', BIN = '#2F5D50', BAG = '#15171F', BOX = '#8C6A48';
const PUDDLES = [[300, 210, 90, 34], [700, 170, 70, 26], [560, 420, 110, 40], [220, 470, 60, 24], [880, 470, 80, 30], [430, 620, 70, 22]];

function bricks(c, R, y0, h) {
  c.fillStyle = MORTAR; c.fillRect(0, y0, W, h);
  const bh = 14, bw = 40;
  for (let row = 0; row * bh < h; row++) { const off = (row % 2) * bw / 2; for (let x = -bw; x < W + bw; x += bw) { c.fillStyle = R() < 0.5 ? BRICK : BRICK2; rr(c, x + off + 1.5, y0 + row * bh + 1.5, bw - 3, bh - 3, 2); c.fill(); } }
}
function box(c, x, y, w, h, a) { c.save(); c.translate(x, y); c.rotate(a); rr(c, -w / 2, -h / 2, w, h, 4); paint(c, BOX, 2.6); line(c, -w / 2, 0, w / 2, 0, 2, '#6E5236'); rr(c, -w / 2 + 6, -h / 2 + 6, w - 12, 10, 2); paint(c, '#A7845E', 0); c.restore(); }

function base(c, R) {
  c.fillStyle = ASPH; c.fillRect(0, 0, W, H);
  for (let i = 0; i < 40; i++) { blob(c, R() * W, R() * H, 40 + R() * 70, 30 + R() * 50, 9, 0.2, R); c.fillStyle = rgba(ASPH2, 0.7); c.fill(); }
  dots(c, R, 2200, 0, 0, W, H, 0.6, 1.5, ['#2C3245', '#151824', '#30374C'], 0.8);
  for (let k = 0; k < 12; k++) { let x = R() * W, y = 60 + R() * (H - 120), a = R() * TAU; c.beginPath(); c.moveTo(x, y); for (let s = 0; s < 7; s++) { a += (R() - 0.5) * 1.2; x += Math.cos(a) * (12 + R() * 18); y += Math.sin(a) * (12 + R() * 18); c.lineTo(x, y); } c.strokeStyle = CRACK; c.lineWidth = 1.6; c.lineCap = 'round'; c.lineJoin = 'round'; c.stroke(); }
  glow(c, 380, 40, 300, PINK, 0.2);
  glow(c, 840, 700, 240, CYAN, 0.16);
  for (const q of PUDDLES) {
    c.save(); blob(c, q[0], q[1], q[2], q[3], 11, 0.18, R); c.fillStyle = PUD; c.fill(); c.clip();
    const near = Math.max(0, 1 - Math.hypot(q[0] - 380, q[1] - 40) / 520);
    for (let r = 0; r < 4; r++) { const rx = q[0] + (R() - 0.5) * q[2] * 1.2; const g = c.createLinearGradient(rx, q[1] - q[3], rx, q[1] + q[3]); const col = (r % 2 === 0) ? PINK : CYAN; g.addColorStop(0, rgba(col, 0)); g.addColorStop(0.5, rgba(col, 0.25 + near * 0.35)); g.addColorStop(1, rgba(col, 0)); c.fillStyle = g; c.fillRect(rx - 4 - R() * 6, q[1] - q[3], 6 + R() * 10, q[3] * 2); }
    c.restore();
  }
  circ(c, 520, 540, 36); paint(c, '#272C3C', 2.6);
  c.save(); circ(c, 520, 540, 28); c.clip(); for (let m = -30; m <= 30; m += 8) { line(c, 490, 540 + m, 550, 540 + m, 1.5, '#3B4258'); line(c, 520 + m, 510, 520 + m, 570, 1.5, '#3B4258'); } c.restore();
  circ(c, 520, 540, 28); paint(c, null, 1.5, '#3B4258');
  c.save(); c.globalAlpha = 0.28; c.strokeStyle = '#F2EEF8'; c.lineWidth = 3; c.lineCap = 'round'; c.lineJoin = 'round';
  ell(c, 730, 330, 46, 22); c.stroke(); c.beginPath(); c.moveTo(776, 330); c.lineTo(806, 308); c.lineTo(806, 352); c.closePath(); c.stroke(); circ(c, 704, 324, 3); c.stroke();
  c.restore();
  bricks(c, R, 0, 44); line(c, 0, 45, W, 45, 3.5, INK);
  bricks(c, R, 676, 44); line(c, 0, 675, W, 675, 3.5, INK);
  rr(c, 300, 8, 160, 56, 10); paint(c, '#2A1830', 3);
  rr(c, 780, 684, 130, 30, 6); paint(c, rgba(CYAN, 0.55), 3); line(c, 845, 684, 845, 714, 2.5, INK);
}

function top(c, R) {
  c.fillStyle = 'rgba(5,5,10,0.35)'; rr(c, 1078, 70, 182, 92, 10); c.fill();
  rr(c, 1070, 58, 180, 90, 10); paint(c, BIN, 3); line(c, 1070, 103, 1250, 103, 2.5, INK); rr(c, 1080, 66, 160, 30, 6); paint(c, '#386E60', 2);
  const bags = [[1020, 150, 30], [1050, 180, 24], [1218, 178, 28]];
  for (const b of bags) { blob(c, b[0], b[1], b[2], b[2] * 0.85, 9, 0.12, R); paint(c, BAG, 2.6); ell(c, b[0] - 8, b[1] - 8, 7, 4, -0.6); paint(c, 'rgba(120,130,160,0.5)', 0); }
  box(c, 70, 600, 90, 70, -0.1); box(c, 160, 630, 66, 54, 0.2);
  line(c, 250, 560, 310, 560, 2.4, '#D8DCE8');
  for (let f = 0; f < 5; f++) line(c, 262 + f * 10, 548, 262 + f * 10, 572, 2, '#D8DCE8');
  c.strokeStyle = '#D8DCE8'; c.lineWidth = 2.4; c.lineJoin = 'round';
  c.beginPath(); c.moveTo(310, 560); c.lineTo(326, 548); c.lineTo(326, 572); c.closePath(); c.stroke(); circ(c, 243, 560, 7); c.stroke();
}

module.exports = { tier: 'tier_2', name: 'Alley', base, top, sprites: [] };
