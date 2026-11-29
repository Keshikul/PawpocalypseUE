/* Realm 6, the Rival Cat Turf (concept 06): another cat's living room, a crimson rug clawed to ribbons with their crest
   woven in the middle, a cardboard fort, a scratching post, gold fish-bone trophies, a food bowl. Moves (PawAmbient.cpp):
   dust and fur tufts drifting, a teal yarn ball (amb_yarn) rolling back and forth. */
'use strict';
const { W, H, TAU, INK, rgba, ell, circ, rr, paint, dots, line } = require('./kit');

const RUG = '#B3263A', RUG2 = '#9E2034', BORDER = '#F3E2C7', BORDER2 = '#7A1426', MOTIF = '#C94456', FLOOR = '#5A3A2A',
  FLOOR2 = '#4A2F22', BOX = '#C99A60', BOX2 = '#A97B42', GOLD = '#F2B630', GOLD2 = '#C98A14', FUR = '#EFE6DA', YARN = '#2EC4B6';
const RX = 60, RY = 50, RW = 1160, RH = 620;

function diamond(c, x, y, r) { c.beginPath(); c.moveTo(x, y - r); c.lineTo(x + r, y); c.lineTo(x, y + r); c.lineTo(x - r, y); c.closePath(); c.fill(); }
function crest(c, x, y) {
  c.save(); c.translate(x, y); c.globalAlpha = 0.45; c.fillStyle = MOTIF;
  for (let i = 0; i < 12; i++) { const a = i / 12 * TAU; c.beginPath(); c.moveTo(Math.cos(a - 0.12) * 120, Math.sin(a - 0.12) * 120); c.lineTo(Math.cos(a) * 170, Math.sin(a) * 170); c.lineTo(Math.cos(a + 0.12) * 120, Math.sin(a + 0.12) * 120); c.closePath(); c.fill(); }
  circ(c, 0, 0, 122); c.fill();
  c.fillStyle = RUG2; circ(c, 0, 0, 100); c.fill();
  c.fillStyle = MOTIF;
  ell(c, 0, 22, 40, 32); c.fill();
  circ(c, -42, -18, 15); c.fill(); circ(c, -15, -42, 15); c.fill(); circ(c, 15, -42, 15); c.fill(); circ(c, 42, -18, 15); c.fill();
  c.beginPath(); c.moveTo(-40, -112); c.lineTo(-40, -150); c.lineTo(-20, -128); c.lineTo(0, -160); c.lineTo(20, -128); c.lineTo(40, -150); c.lineTo(40, -112); c.closePath(); c.fill();
  c.restore();
}
function scratch(c, x, y, a, len) { c.save(); c.translate(x, y); c.rotate(a); c.lineCap = 'round'; for (let i = -1; i <= 1; i++) { c.beginPath(); c.moveTo(-len / 2, i * 9); c.quadraticCurveTo(0, i * 9 - 6, len / 2, i * 9 + 2); c.strokeStyle = '#6E1222'; c.lineWidth = 4; c.stroke(); c.strokeStyle = '#E8798A'; c.lineWidth = 1.6; c.stroke(); } c.restore(); }
function tuft(c, x, y, a, s, col) { c.save(); c.translate(x, y); c.rotate(a); c.scale(s, s); c.strokeStyle = col; c.lineWidth = 2; c.lineCap = 'round'; for (let i = 0; i < 4; i++) { c.beginPath(); c.moveTo(0, 0); c.quadraticCurveTo(6 + i * 2, -6 + i * 3, 14 + i * 2, -2 + i * 4); c.stroke(); } c.restore(); }
function boxTop(c, x, y, w, h, a) {
  c.save(); c.translate(x, y); c.rotate(a);
  c.fillStyle = 'rgba(20,5,5,0.3)'; rr(c, -w / 2 + 8, -h / 2 + 10, w, h, 4); c.fill();
  c.beginPath(); c.moveTo(-w / 2, -h / 2); c.lineTo(-w / 2 + 10, -h / 2 - 22); c.lineTo(w / 2 - 10, -h / 2 - 22); c.lineTo(w / 2, -h / 2); c.closePath(); paint(c, BOX2, 2.4);
  c.beginPath(); c.moveTo(-w / 2, h / 2); c.lineTo(-w / 2 + 10, h / 2 + 22); c.lineTo(w / 2 - 10, h / 2 + 22); c.lineTo(w / 2, h / 2); c.closePath(); paint(c, BOX2, 2.4);
  rr(c, -w / 2, -h / 2, w, h, 3); paint(c, BOX, 2.6);
  rr(c, -w / 2 + 8, -h / 2 + 8, w - 16, h - 16, 2); paint(c, '#5A3A22', 0);
  c.restore();
}
function trophy(c, x, y, s) {
  c.save(); c.translate(x, y); c.scale(s, s);
  rr(c, -14, 10, 28, 8, 2); paint(c, GOLD2, 2);
  rr(c, -4, 0, 8, 12, 2); paint(c, GOLD, 2);
  c.beginPath(); c.moveTo(-16, -22); c.lineTo(16, -22); c.quadraticCurveTo(16, 2, 0, 2); c.quadraticCurveTo(-16, 2, -16, -22); c.closePath(); paint(c, GOLD, 2.4);
  c.lineWidth = 2.4; c.strokeStyle = INK;
  c.beginPath(); c.arc(-17, -14, 6, Math.PI * 0.5, Math.PI * 1.5); c.stroke();
  c.beginPath(); c.arc(17, -14, 6, -Math.PI * 0.5, Math.PI * 0.5); c.stroke();
  line(c, -8, -12, 6, -12, 1.6, GOLD2); for (let i = 0; i < 3; i++) line(c, -5 + i * 4, -16, -5 + i * 4, -8, 1.4, GOLD2);
  c.restore();
}

function base(c, R) {
  c.fillStyle = FLOOR; c.fillRect(0, 0, W, H);
  for (let y = 0; y < H; y += 46) { line(c, 0, y, W, y, 2, FLOOR2); let x = R() * 200; while (x < W) { line(c, x, y, x, y + 46, 2, FLOOR2); x += 220 + R() * 200; } }
  dots(c, R, 300, 0, 0, W, H, 0.6, 1.4, ['#6B4836', '#3F281D'], 0.6);
  c.fillStyle = 'rgba(20,5,5,0.35)'; rr(c, RX + 8, RY + 10, RW, RH, 14); c.fill();
  for (let f = RY + 10; f < RY + RH - 10; f += 9) { line(c, RX - 14, f, RX + 2, f, 2.4, BORDER); line(c, RX + RW - 2, f, RX + RW + 14, f, 2.4, BORDER); }
  rr(c, RX, RY, RW, RH, 14); paint(c, RUG, 3);
  rr(c, RX + 22, RY + 22, RW - 44, RH - 44, 8); c.lineWidth = 22; c.strokeStyle = BORDER2; c.stroke();
  const bx0 = RX + 22, by0 = RY + 22, bw = RW - 44, bh = RH - 44;
  c.fillStyle = BORDER;
  for (let d = bx0 + 20; d < bx0 + bw - 10; d += 30) { diamond(c, d, by0, 6); diamond(c, d, by0 + bh, 6); }
  for (let d2 = by0 + 20; d2 < by0 + bh - 10; d2 += 30) { diamond(c, bx0, d2, 6); diamond(c, bx0 + bw, d2, 6); }
  rr(c, RX + 40, RY + 40, RW - 80, RH - 80, 6); paint(c, null, 2, BORDER);
  c.save(); rr(c, RX + 42, RY + 42, RW - 84, RH - 84, 6); c.clip();
  c.globalAlpha = 0.5; c.strokeStyle = RUG2; c.lineWidth = 2;
  for (let k = -H; k < W + H; k += 60) { c.beginPath(); c.moveTo(k, 0); c.lineTo(k + H, H); c.stroke(); c.beginPath(); c.moveTo(k, H); c.lineTo(k + H, 0); c.stroke(); }
  c.globalAlpha = 1;
  const corners = [[RX + 42, RY + 42], [RX + RW - 42, RY + 42], [RX + 42, RY + RH - 42], [RX + RW - 42, RY + RH - 42]];
  for (const q of corners) { circ(c, q[0], q[1], 90); paint(c, rgba(MOTIF, 0.6), 0); circ(c, q[0], q[1], 60); paint(c, null, 2, rgba(BORDER, 0.5)); }
  crest(c, 560, 360);
  c.restore();
  for (let s = 0; s < 16; s++) scratch(c, RX + 80 + R() * (RW - 160), RY + 80 + R() * (RH - 160), R() * TAU, 40 + R() * 40);
  for (let tf = 0; tf < 14; tf++) tuft(c, RX + 60 + R() * (RW - 120), RY + 60 + R() * (RH - 120), R() * TAU, 0.7, FUR);
}

function top(c, R) {
  boxTop(c, 70, 540, 84, 70, 0.08); boxTop(c, 90, 646, 120, 96, -0.06); boxTop(c, 214, 672, 90, 74, 0.12);
  c.fillStyle = 'rgba(20,5,5,0.3)'; circ(c, 1176, 128, 64); c.fill();
  circ(c, 1160, 110, 64); paint(c, '#D9C3A0', 3);
  for (let r = 50; r > 10; r -= 9) { circ(c, 1160, 110, r); paint(c, null, 2, '#B89B6E'); }
  circ(c, 1160, 110, 10); paint(c, '#8A6A46', 2);
  rr(c, 480, 6, 300, 22, 6); paint(c, '#7A5236', 2.6);
  trophy(c, 540, 40, 1); trophy(c, 630, 46, 1.25); trophy(c, 720, 40, 1);
  c.fillStyle = 'rgba(20,5,5,0.3)'; ell(c, 968, 664, 52, 22); c.fill();
  ell(c, 960, 652, 52, 24); paint(c, GOLD, 2.8); ell(c, 960, 648, 38, 15); paint(c, BORDER2, 2);
  ell(c, 956, 648, 18, 7); paint(c, '#9ED0E6', 1.6); c.beginPath(); c.moveTo(972, 648); c.lineTo(982, 641); c.lineTo(982, 655); c.closePath(); paint(c, '#9ED0E6', 1.6);
}

function yarn(c) {
  circ(c, 0, 0, 22); paint(c, YARN, 2.6);
  c.strokeStyle = '#1E9C90'; c.lineWidth = 1.8; for (let i = -2; i <= 2; i++) { ell(c, 0, 0, 20, Math.abs(i) * 4 + 3, i * 0.6); c.stroke(); }
}

module.exports = { tier: 'tier_6', name: 'Rival Cat Turf', base, top, sprites: [{ name: 'amb_yarn', r: 26, draw: yarn }] };
