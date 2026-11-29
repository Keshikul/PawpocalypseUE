/* Realm 11, the Pet Food Factory (concept 11): brown diamond-plate steel, hazard stripes, conveyor belts along the top and
   bottom, an orange bagging machine, sacks with a paw logo, beacons, a pipe and gauge. Moves (PawAmbient.cpp): the belts
   carrying kibble (amb_kibble_*), the hopper (amb_hopper, over the top belt) pouring, beacons sweeping, steam. */
'use strict';
const { W, H, TAU, INK, rgba, ell, circ, rr, blob, paint, line } = require('./kit');

const STEEL = '#4A3428', PLATE = '#56402F', PLATEHI = '#6A4E3A', HAZ = '#FFC21A', BLK = '#1D1A17', BELT = '#2D2B30',
  KIB = '#B5733E', KIB2 = '#8A5229', BEACON = '#FF7A1A', HOP = '#E8692A';
const B1 = [44, 128], B2 = [588, 672];
const VENTS = [[190, 330], [830, 420]], BEAC = [[1000, 178], [250, 548]];

function hazard(c, x, y, w, h) { c.save(); c.beginPath(); c.rect(x, y, w, h); c.clip(); c.fillStyle = BLK; c.fillRect(x, y, w, h); c.fillStyle = HAZ; for (let k = x - h; k < x + w + h; k += 28) { c.beginPath(); c.moveTo(k, y + h); c.lineTo(k + h, y); c.lineTo(k + h + 14, y); c.lineTo(k + 14, y + h); c.closePath(); c.fill(); } c.restore(); }
function pawLogo(c, x, y, s, col) { c.save(); c.translate(x, y); c.scale(s, s); c.fillStyle = col; ell(c, 0, 4, 10, 8); c.fill(); circ(c, -11, -6, 4.5); c.fill(); circ(c, -4, -12, 4.5); c.fill(); circ(c, 4, -12, 4.5); c.fill(); circ(c, 11, -6, 4.5); c.fill(); c.restore(); }

function base(c, R) {
  c.fillStyle = STEEL; c.fillRect(0, 0, W, H);
  for (let r = 0; r * 22 < H + 22; r++) for (let col = 0; col * 22 < W + 22; col++) {
    const y = 8 + r * 22, x = 6 + col * 22 + (r % 2) * 11, o = (r + col) % 2 ? 0.6 : -0.6;
    ell(c, x, y, 6, 2, o); c.fillStyle = PLATE; c.fill(); ell(c, x - 0.6, y - 0.6, 5, 1.2, o); c.fillStyle = PLATEHI; c.fill();
  }
  for (let sx = 0; sx < W; sx += 320) { line(c, sx, 0, sx, H, 2, '#3A271D'); for (let ry = 20; ry < H; ry += 60) { circ(c, sx + 8, ry, 3); paint(c, '#7B5D47', 1, '#3A271D'); } }
  for (let sy = 0; sy < H; sy += 240) line(c, 0, sy, W, sy, 2, '#3A271D');
  for (let s = 0; s < 8; s++) { blob(c, R() * W, 180 + R() * 360, 30 + R() * 50, 16 + R() * 26, 10, 0.25, R); c.fillStyle = 'rgba(20,10,5,0.3)'; c.fill(); }
  hazard(c, 0, B1[1] + 14, W, 16); hazard(c, 0, B2[0] - 30, W, 16);
  c.fillStyle = rgba(HAZ, 0.45); c.beginPath(); c.moveTo(420, 340); c.lineTo(520, 340); c.lineTo(520, 316); c.lineTo(570, 360); c.lineTo(520, 404); c.lineTo(520, 380); c.lineTo(420, 380); c.closePath(); c.fill();
  for (const v of VENTS) { rr(c, v[0] - 34, v[1] - 22, 68, 44, 6); paint(c, '#2A1F18', 2.6); for (let b = 0; b < 5; b++) line(c, v[0] - 26 + b * 13, v[1] - 16, v[0] - 26 + b * 13, v[1] + 16, 3, '#5A463A'); }
  c.fillStyle = BELT; c.fillRect(0, B1[0], W, B1[1] - B1[0]); c.fillRect(0, B2[0], W, B2[1] - B2[0]);
}

function top(c, R) {
  for (const yr of [B1, B2]) {
    rr(c, -10, yr[0] - 8, W + 20, 10, 4); paint(c, '#6B6F78', 2.4); rr(c, -10, yr[1] - 2, W + 20, 10, 4); paint(c, '#6B6F78', 2.4);
    for (let x = 30; x < W; x += 90) { circ(c, x, yr[0] - 3, 2.4); paint(c, '#9AA0AA', 0); circ(c, x, yr[1] + 3, 2.4); paint(c, '#9AA0AA', 0); }
  }
  c.fillStyle = 'rgba(10,5,0,0.35)'; rr(c, 22, 600, 130, 120, 8); c.fill();
  rr(c, 10, 590, 130, 130, 8); paint(c, HOP, 3); rr(c, 28, 606, 94, 40, 5); paint(c, '#2A2A30', 2);
  circ(c, 50, 672, 9); paint(c, '#E8484F', 2); circ(c, 80, 672, 9); paint(c, '#6FD36F', 2); circ(c, 110, 672, 9); paint(c, HAZ, 2);
  pawLogo(c, 75, 626, 0.8, '#FFF1D6');
  for (const b of [[1150, 640, -0.08], [1232, 652, 0.1], [1192, 598, 0.04]]) { c.save(); c.translate(b[0], b[1]); c.rotate(b[2]); c.fillStyle = 'rgba(10,5,0,0.35)'; rr(c, -36, -24, 80, 56, 8); c.fill(); rr(c, -44, -32, 80, 56, 8); paint(c, '#E9D8B4', 2.6); pawLogo(c, -4, -4, 0.75, '#C9551E'); c.restore(); }
  rr(c, 1254, 160, 40, 380, 10); paint(c, '#7A7F88', 3);
  circ(c, 1242, 300, 18); paint(c, '#FFFFFF', 2.6); line(c, 1242, 300, 1250, 290, 2, '#E8484F');
  for (const b of BEAC) { circ(c, b[0], b[1], 16); paint(c, BLK, 2.4); circ(c, b[0], b[1], 10); paint(c, BEACON, 2); }
}

// The hopper over the top belt (kibble passes under it), its centre at (1160, 33).
function hopper(c) {
  c.save(); c.translate(-1160, -33);
  c.fillStyle = 'rgba(10,5,0,0.35)'; rr(c, 1092, 12, 160, 70, 8); c.fill();
  rr(c, 1080, -10, 160, 76, 8); paint(c, HOP, 3); rr(c, 1096, 2, 80, 28, 4); paint(c, '#C9551E', 2);
  c.beginPath(); c.moveTo(1104, 66); c.lineTo(1136, 66); c.lineTo(1128, 80); c.lineTo(1112, 80); c.closePath(); paint(c, '#9AA0AA', 2.4);
  pawLogo(c, 1206, 30, 0.9, '#FFF1D6');
  c.restore();
}
function kibbleBone(c) {
  c.fillStyle = INK; circ(c, -9, -3, 4.7); c.fill(); circ(c, -9, 3, 4.7); c.fill(); circ(c, 9, -3, 4.7); c.fill(); circ(c, 9, 3, 4.7); c.fill(); rr(c, -10, -4.3, 20, 8.6, 3); c.fill();
  c.fillStyle = KIB; circ(c, -9, -3, 3.5); c.fill(); circ(c, -9, 3, 3.5); c.fill(); circ(c, 9, -3, 3.5); c.fill(); circ(c, 9, 3, 3.5); c.fill(); rr(c, -9, -3.1, 18, 6.2, 2); c.fill();
}
function kibbleRound(c) { circ(c, 0, 0, 6); paint(c, KIB, 1.4); circ(c, -1.5, -1.5, 2.2); paint(c, KIB2, 0); }

module.exports = {
  tier: 'tier_11', name: 'The Pet Food Factory', base, top,
  sprites: [
    { name: 'amb_hopper', r: 100, draw: hopper },
    { name: 'amb_kibble_bone', r: 16, draw: kibbleBone },
    { name: 'amb_kibble_round', r: 9, draw: kibbleRound },
  ],
};
