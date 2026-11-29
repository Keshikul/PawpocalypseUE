/* Realm 4, the City Rooftops (concept 04 v2, the designer: "Rooftops shoudlnt be set in winter"): a summer evening on a
   slate-blue gravel roof, puddles reflecting the sky, chimneys, a lit skylight and string lights, potted plants, a deck
   chair, a water tower, and in one corner the street a long drop below. Moves (PawAmbient.cpp): the string lights,
   cars far below, cloud shadows, the laundry (sprites amb_cloth_*), chimney smoke, pigeons. */
'use strict';
const { W, H, TAU, INK, rgba, ell, circ, rr, blob, paint, glow, dots, line } = require('./kit');

const ROOF = '#7D8AB0', ROOF2 = '#727FA6', SEAM = '#66729A', PUD = '#A9C6EA', SLATE = '#4D5878', SLATE2 = '#3E4866',
  CAP = '#A4AECB', BRICK = '#B8513D', BRICK2 = '#9E4232', WIN = '#FFC35C', STREET = '#1E2440', PLANT = '#4E9A5A',
  PLANT2 = '#3C8049', POT = '#C8643C', SH = 'rgba(30,36,70,0.25)';
const NX = 1010, NY = 540;
const CHIM = [[150, 170, 66, 60], [110, 560, 54, 50], [930, 200, 58, 52]];
const L0 = [690, 330], L1 = [870, 290];
const BULBS = [];
for (let bi = 0; bi <= 18; bi++) { const u = bi / 18; BULBS.push([280 + u * 720, 26 + 4 * u + Math.sin(u * Math.PI) * 46]); }

function chimney(c, x, y, w, h) {
  c.fillStyle = SH; rr(c, x - w / 2 + 12, y - h / 2 + 14, w, h, 4); c.fill();
  rr(c, x - w / 2, y - h / 2, w, h, 4); paint(c, BRICK, 0);
  c.save(); rr(c, x - w / 2, y - h / 2, w, h, 4); c.clip();
  for (let r = 0; r < 7; r++) { const yy = y - h / 2 + r * 11; line(c, x - w / 2, yy, x + w / 2, yy, 1.4, BRICK2); for (let q = 0; q < 5; q++) { const xx = x - w / 2 + (r % 2) * 9 + q * 18; line(c, xx, yy, xx, yy + 11, 1.4, BRICK2); } }
  c.restore();
  rr(c, x - w / 2, y - h / 2, w, h, 4); paint(c, null, 2.8);
  rr(c, x - w / 2 + 3, y - h / 2 - 5, w - 6, 12, 5); paint(c, CAP, 2);
  ell(c, x, y + 4, w * 0.24, h * 0.24); paint(c, '#2A2230', 2);
}
function pot(c, x, y, r, R) {
  c.fillStyle = SH; circ(c, x + 6, y + 8, r + 6); c.fill();
  for (let i = 0; i < 6; i++) { const a = i / 6 * TAU + R(); circ(c, x + Math.cos(a) * r * 0.6, y + Math.sin(a) * r * 0.6, r * 0.62); paint(c, i % 2 ? PLANT : PLANT2, 2.2); }
  circ(c, x, y, r * 0.5); paint(c, PLANT, 0);
  c.beginPath(); c.arc(x, y + r * 0.2, r * 1.02, 0.15 * Math.PI, 0.85 * Math.PI); c.lineWidth = 6; c.strokeStyle = POT; c.stroke();
}

function base(c, R) {
  c.fillStyle = ROOF; c.fillRect(0, 0, W, H);
  for (let i = 0; i < 24; i++) { blob(c, R() * W, R() * H, 60 + R() * 110, 40 + R() * 60, 10, 0.2, R); c.fillStyle = rgba(ROOF2, 0.5); c.fill(); }
  c.save(); c.globalAlpha = 0.55; for (let x = 80; x < W; x += 160) line(c, x, 0, x, H, 2, SEAM); for (let y = 60; y < H; y += 160) line(c, 0, y, W, y, 2, SEAM); c.restore();
  for (let tp = 0; tp < 6; tp++) { rr(c, 60 + R() * (W - 200), 80 + R() * (H - 200), 60 + R() * 60, 30 + R() * 30, 6); c.fillStyle = 'rgba(70,78,110,0.35)'; c.fill(); }
  dots(c, R, 2600, 0, 0, W, H, 0.7, 1.7, ['#8E9ABE', '#6B779D', '#9CA7C6'], 0.8);
  const puds = [[420, 420, 70, 26], [640, 250, 54, 18], [300, 300, 40, 14], [800, 480, 44, 16]];
  for (const q of puds) {
    blob(c, q[0], q[1], q[2], q[3], 11, 0.15, R); c.fillStyle = PUD; c.fill();
    c.save(); c.clip(); ell(c, q[0] - q[2] * 0.2, q[1] - q[3] * 0.1, q[2] * 0.5, q[3] * 0.35, -0.1); c.fillStyle = 'rgba(240,246,255,0.8)'; c.fill(); ell(c, q[0] + q[2] * 0.35, q[1] + q[3] * 0.2, q[2] * 0.3, q[3] * 0.25, -0.1); c.fillStyle = 'rgba(255,214,170,0.6)'; c.fill(); c.restore();
  }
  glow(c, 690, 110, 190, WIN, 0.2);
  c.fillStyle = STREET; c.fillRect(NX, NY, W - NX, H - NY);
  c.fillStyle = '#2B3256'; c.fillRect(NX, NY + 18, W - NX, 22); c.fillRect(NX, H - 30, W - NX, 30);
  for (let d = NX + 10; d < W; d += 34) { c.fillStyle = '#5A6390'; c.fillRect(d, NY + 104, 18, 3); }
  for (let lmp = NX + 30; lmp < W; lmp += 70) glow(c, lmp, NY + 30, 18, WIN, 0.5);
}

function top(c, R) {
  c.lineJoin = 'round';
  c.beginPath(); c.moveTo(8, 8); c.lineTo(W - 8, 8); c.lineTo(W - 8, NY - 8); c.lineTo(NX - 8, NY - 8); c.lineTo(NX - 8, H - 8); c.lineTo(8, H - 8); c.closePath();
  c.strokeStyle = INK; c.lineWidth = 24; c.stroke(); c.strokeStyle = SLATE; c.lineWidth = 18; c.stroke(); c.strokeStyle = CAP; c.lineWidth = 6; c.stroke();
  for (const ch of CHIM) chimney(c, ch[0], ch[1], ch[2], ch[3]);
  c.fillStyle = SH; rr(c, 627, 67, 150, 80, 6); c.fill();
  rr(c, 615, 55, 150, 80, 6); paint(c, SLATE2, 2.8);
  rr(c, 625, 65, 62, 60, 3); paint(c, WIN, 2); rr(c, 693, 65, 62, 60, 3); paint(c, WIN, 2);
  line(c, 625, 95, 687, 95, 1.6, '#E09A35'); line(c, 693, 95, 755, 95, 1.6, '#E09A35');
  c.fillStyle = SH; circ(c, 1194, 156, 62); c.fill();
  circ(c, 1180, 140, 62); paint(c, '#8E5B3E', 3);
  for (let p = 0; p < 16; p++) { const a = p / 16 * TAU; line(c, 1180, 140, 1180 + Math.cos(a) * 62, 140 + Math.sin(a) * 62, 1.4, '#6E4430'); }
  circ(c, 1180, 140, 62); paint(c, null, 3);
  circ(c, 1180, 140, 6); paint(c, SLATE2, 2);
  c.fillStyle = SH; rr(c, 572, 632, 92, 72, 6); c.fill();
  rr(c, 560, 620, 92, 72, 6); paint(c, '#9AA6C4', 2.6); circ(c, 606, 656, 22); paint(c, '#7B87A8', 2);
  for (let f = 0; f < 4; f++) { const fa = f / 4 * TAU + 0.4; line(c, 606, 656, 606 + Math.cos(fa) * 18, 656 + Math.sin(fa) * 18, 3, '#5E6A8C'); }
  for (let v = 0; v < 4; v++) line(c, 572 + v * 20, 684, 584 + v * 20, 684, 2, '#5E6A8C');
  line(c, 344, 156, 400, 186, 2, 'rgba(30,36,70,0.3)'); line(c, 336, 170, 392, 200, 2, 'rgba(30,36,70,0.3)');
  rr(c, 322, 140, 14, 14, 3); paint(c, SLATE2, 2);
  line(c, 329, 147, 329, 96, 3, INK);
  line(c, 305, 108, 353, 108, 2.4, INK); line(c, 311, 120, 347, 120, 2.4, INK); line(c, 317, 132, 341, 132, 2.4, INK);
  pot(c, 220, 640, 20, R); pot(c, 268, 656, 16, R); pot(c, 312, 640, 18, R);
  c.save(); c.translate(780, 600); c.rotate(-0.2);
  c.fillStyle = SH; rr(c, -20, -36, 52, 88, 6); c.fill();
  rr(c, -26, -44, 52, 88, 6); c.fillStyle = '#FFFFFF'; c.fill();
  c.save(); rr(c, -26, -44, 52, 88, 6); c.clip(); c.fillStyle = '#FF8A3D'; for (let s = -44; s < 44; s += 16) c.fillRect(-26, s, 52, 8); c.restore();
  rr(c, -26, -44, 52, 88, 6); paint(c, null, 2.6);
  c.restore();
  circ(c, L0[0], L0[1], 6); paint(c, SLATE2, 2); circ(c, L1[0], L1[1], 6); paint(c, SLATE2, 2);
  c.beginPath(); BULBS.forEach((b, i) => { if (i === 0) c.moveTo(b[0], b[1]); else c.lineTo(b[0], b[1]); });
  c.strokeStyle = INK; c.lineWidth = 1.6; c.stroke();
  BULBS.forEach((b, i) => { circ(c, b[0], b[1] + 5, 4.2); paint(c, i % 3 === 0 ? '#FF8E6E' : WIN, 1.2); });
}

// The laundry, each hung from its pins at the sprite's centre (the C++ swings it about there).
function shirt(col) { return c => { c.beginPath(); c.moveTo(-14, 0); c.lineTo(14, 0); c.lineTo(18, 8); c.lineTo(11, 10); c.lineTo(11, 30); c.lineTo(-11, 30); c.lineTo(-11, 10); c.lineTo(-18, 8); c.closePath(); paint(c, col, 2.2); line(c, -4, -2, -4, 3, 2, '#C98B4F'); line(c, 4, -2, 4, 3, 2, '#C98B4F'); }; }
function towel(col) { return c => { rr(c, -6, 0, 12, 24, 4); paint(c, col, 2.2); line(c, -4, -2, -4, 3, 2, '#C98B4F'); line(c, 4, -2, 4, 3, 2, '#C98B4F'); }; }

module.exports = {
  tier: 'tier_4', name: 'City Rooftops', base, top,
  sprites: [
    { name: 'amb_cloth_shirt_coral', r: 34, draw: shirt('#FF6F59') },
    { name: 'amb_cloth_towel_yellow', r: 28, draw: towel('#FFD23F') },
    { name: 'amb_cloth_shirt_white', r: 34, draw: shirt('#FFFFFF') },
    { name: 'amb_cloth_towel_blue', r: 28, draw: towel('#6FC3E8') },
  ],
};
