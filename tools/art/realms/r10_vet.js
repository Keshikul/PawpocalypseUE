/* Realm 10, the Vet's Waiting Room (concept 10): speckled mint lino, paw-print stickers from the door to the desk, coral
   chairs, a pet carrier with eyes in the dark, a plant, a scale, a magazine table. Moves (PawAmbient.cpp): a ceiling
   fan's shadow turning over everything, pet hair drifting round in its draft. */
'use strict';
const { W, H, TAU, INK, ell, circ, rr, paint, dots, line } = require('./kit');

const LINO = '#BFE8DC', LINO2 = '#AEDFD1', SP1 = '#8FCFBE', SP2 = '#E4F6F0', WALL = '#F6FBF9', PAWC = '#76C9B6',
  CORAL = '#FF8A65', CORAL2 = '#E8714D', FRAME = '#5A6B73', DESK = '#D9A066', DESK2 = '#C4874E', PLANT = '#3E9B6A',
  PLANT2 = '#2F7D54', POT = '#E07A5F', SH = 'rgba(30,80,70,0.18)';

function paw(c, x, y, a) { c.save(); c.translate(x, y); c.rotate(a + Math.PI / 2); c.fillStyle = PAWC; ell(c, 0, 3, 7, 6); c.fill(); for (let i = 0; i < 4; i++) { circ(c, -7.5 + i * 5, -7 - (i === 1 || i === 2 ? 2.5 : 0), 2.9); c.fill(); } c.restore(); }
function chair(c, x, y) {
  c.fillStyle = SH; rr(c, x - 24, y - 16, 68, 70, 9); c.fill();
  line(c, x - 26, y + 30, x - 26, y + 40, 3, FRAME); line(c, x + 26, y + 30, x + 26, y + 40, 3, FRAME);
  rr(c, x - 32, y - 26, 64, 52, 10); paint(c, CORAL, 2.6);
  rr(c, x - 32, y + 24, 64, 16, 7); paint(c, CORAL2, 2.6);
}

function base(c, R) {
  c.fillStyle = LINO; c.fillRect(0, 0, W, H);
  c.save(); c.globalAlpha = 0.6; for (let x = 0; x < W; x += 240) line(c, x, 0, x, H, 1.6, LINO2); for (let y = 0; y < H; y += 240) line(c, 0, y, W, y, 1.6, LINO2); c.restore();
  dots(c, R, 3200, 0, 0, W, H, 0.7, 1.8, [SP1, SP2, '#A6DCCD'], 0.75);
  c.fillStyle = 'rgba(255,250,225,0.35)'; c.beginPath(); c.moveTo(590, 34); c.lineTo(690, 34); c.lineTo(770, 270); c.lineTo(510, 270); c.closePath(); c.fill();
  rr(c, 590, 42, 100, 44, 8); paint(c, '#3E7F73', 2.4);
  for (let m = 0; m < 6; m++) line(c, 602 + m * 15, 50, 602 + m * 15, 78, 2, '#2F6359');
  const pts = [];
  for (let k = 0; k <= 80; k++) { const u = k / 80, a = 1 - u; pts.push([a * a * a * 640 + 3 * a * a * u * 640 + 3 * a * u * u * 900 + u * u * u * 1010, a * a * a * 100 + 3 * a * a * u * 360 + 3 * a * u * u * 420 + u * u * u * 548]); }
  let dist = 0, next = 0, side = 1;
  for (let i = 1; i < pts.length; i++) {
    const dx = pts[i][0] - pts[i - 1][0], dy = pts[i][1] - pts[i - 1][1]; dist += Math.hypot(dx, dy);
    if (dist >= next) { const ang = Math.atan2(dy, dx); paw(c, pts[i][0] + Math.cos(ang + Math.PI / 2) * 10 * side, pts[i][1] + Math.sin(ang + Math.PI / 2) * 10 * side, ang); side = -side; next += 44; }
  }
}

function top(c, R) {
  c.fillStyle = WALL; c.fillRect(0, 0, W, 34); line(c, 0, 34, W, 34, 3, INK);
  rr(c, 586, -6, 108, 40, 4); paint(c, '#D7EEF0', 2.6); line(c, 640, -6, 640, 34, 2, INK);
  c.fillStyle = SH; circ(c, 78, 394, 46); c.fill();
  for (let l = 0; l < 7; l++) { const a = l / 7 * TAU + 0.3; c.save(); c.translate(66 + Math.cos(a) * 20, 380 + Math.sin(a) * 20); c.rotate(a); ell(c, 22, 0, 26, 13); paint(c, l % 2 ? PLANT : PLANT2, 2.4); line(c, 2, 0, 42, 0, 1.4, 'rgba(255,255,255,0.4)'); c.restore(); }
  circ(c, 66, 380, 22); paint(c, POT, 2.8); circ(c, 66, 380, 15); paint(c, '#6E4B3A', 0);
  c.fillStyle = SH; rr(c, 1102, 76, 120, 84, 8); c.fill();
  rr(c, 1090, 64, 120, 84, 8); paint(c, '#A9B4BA', 2.8); rr(c, 1100, 74, 100, 64, 6); paint(c, '#C9D2D6', 1.6);
  circ(c, 1150, 54, 16); paint(c, '#FFFFFF', 2.4); line(c, 1150, 54, 1158, 46, 2, CORAL2);
  c.fillStyle = SH; circ(c, 96, 574, 52); c.fill();
  circ(c, 86, 562, 50); paint(c, '#E9F3F0', 2.8);
  c.save(); c.translate(76, 556); c.rotate(-0.25); rr(c, -20, -26, 40, 52, 3); paint(c, '#4A90D9', 2); c.restore();
  c.save(); c.translate(100, 570); c.rotate(0.3); rr(c, -18, -24, 36, 48, 3); paint(c, CORAL, 2); c.restore();
  for (let ch = 0; ch < 6; ch++) chair(c, 270 + ch * 86, 640);
  c.save(); c.translate(442, 628);
  rr(c, -28, -30, 56, 44, 8); paint(c, '#8E9AA0', 2.6); rr(c, -20, -22, 40, 28, 4); paint(c, '#2A3438', 2);
  for (let gb = 0; gb < 4; gb++) line(c, -14 + gb * 9, -22, -14 + gb * 9, 6, 1.8, '#8E9AA0');
  circ(c, -5, -10, 2.2); paint(c, '#F2D24E', 0); circ(c, 6, -10, 2.2); paint(c, '#F2D24E', 0);
  rr(c, -10, -38, 20, 10, 4); paint(c, '#6E7A80', 2);
  c.restore();
  c.fillStyle = SH; c.beginPath(); c.moveTo(992, 572); c.lineTo(1300, 572); c.lineTo(1300, 642); c.lineTo(1052, 642); c.lineTo(1052, 740); c.lineTo(992, 740); c.closePath(); c.fill();
  c.beginPath(); c.moveTo(980, 560); c.lineTo(1300, 560); c.lineTo(1300, 630); c.lineTo(1040, 630); c.lineTo(1040, 740); c.lineTo(980, 740); c.closePath(); paint(c, DESK, 3);
  line(c, 988, 568, 1290, 568, 2, 'rgba(255,240,215,0.6)');
  rr(c, 1120, 572, 70, 46, 6); paint(c, '#3A4A52', 2.4); rr(c, 1126, 578, 58, 34, 3); paint(c, '#9FE0D2', 0);
  circ(c, 1080, 598, 11); paint(c, '#F2C14E', 2.2); circ(c, 1080, 592, 3); paint(c, '#F2C14E', 1.6);
  rr(c, 1212, 576, 40, 48, 2); paint(c, '#FFFFFF', 2); rr(c, 1220, 570, 40, 48, 2); paint(c, '#FFFFFF', 2);
  circ(c, 1010, 662, 16); paint(c, 'rgba(255,255,255,0.75)', 2.2); circ(c, 1010, 662, 10); paint(c, DESK2, 0);
}

module.exports = { tier: 'tier_10', name: "The Vet's Waiting Room", base, top, sprites: [] };
