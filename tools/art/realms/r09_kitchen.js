/* Realm 9, the Neighbour's Kitchen (concept 09): butter-yellow tiles, a flour spill with paw prints walking out of it,
   peas and cereal, a counter with a stove and a pot, a sink, a fridge, a braided rug, pet bowls. Moves (PawAmbient.cpp):
   steam from the pot, flour dust, a rolling pea, a fly, the tap dripping. */
'use strict';
const { W, H, TAU, INK, rgba, ell, circ, rr, blob, paint, dots, line } = require('./kit');

const TILE = '#FCE38A', TILE2 = '#F8D96F', GROUT = '#E7C45A', TOMATO = '#E5402F', CREAM = '#FFF8E6', WOOD = '#C98B4F',
  WOOD2 = '#B07541', STEEL = '#C9CED6', STEEL2 = '#9AA2AE', PEA = '#8CC63F', FLOUR = '#FFFDF6', BOWL = '#4A90D9';

function paw(c, x, y, a, col) { c.save(); c.translate(x, y); c.rotate(a + Math.PI / 2); c.fillStyle = col; ell(c, 0, 2, 5, 4.2); c.fill(); for (let i = 0; i < 4; i++) { circ(c, -5.4 + i * 3.6, -5 - (i === 1 || i === 2 ? 1.8 : 0), 2); c.fill(); } c.restore(); }

function base(c, R) {
  c.fillStyle = GROUT; c.fillRect(0, 0, W, H);
  const s = 96;
  for (let y = 0; y < H; y += s) for (let x = 0; x < W; x += s) {
    const odd = (Math.round(x / s) + Math.round(y / s)) % 2;
    rr(c, x + 3, y + 3, s - 6, s - 6, 5); c.fillStyle = odd ? TILE2 : TILE; c.fill();
    c.beginPath(); c.moveTo(x + 9, y + 9); c.lineTo(x + 40, y + 9); c.lineTo(x + 9, y + 40); c.closePath(); c.fillStyle = 'rgba(255,255,255,0.22)'; c.fill();
  }
  c.fillStyle = 'rgba(140,90,0,0.18)'; ell(c, 208, 612, 160, 96); c.fill();
  const rings = [TOMATO, CREAM, '#F27A5E', CREAM, TOMATO, '#F27A5E', CREAM, TOMATO];
  rings.forEach((col, r) => { ell(c, 200, 600, 150 - r * 18, 90 - r * 11); paint(c, col, r === 0 ? 2.8 : 0); });
  for (let f = 0; f < 6; f++) { blob(c, 600 + (R() - 0.5) * 60, 400 + (R() - 0.5) * 30, 110 - f * 14, 64 - f * 8, 12, 0.18, R); c.fillStyle = rgba(FLOUR, 0.35 + f * 0.1); c.fill(); }
  dots(c, R, 160, 460, 330, 760, 480, 0.8, 2, [FLOUR], 0.8);
  let px = 560, py = 390, pa = 0.3;
  for (let k = 0; k < 14; k++) {
    pa += (R() - 0.5) * 0.3; px += Math.cos(pa) * 34; py += Math.sin(pa) * 34;
    const side = k % 2 ? 8 : -8, inF = Math.hypot(px - 600, (py - 400) * 1.7) < 100;
    paw(c, px + Math.cos(pa + Math.PI / 2) * side, py + Math.sin(pa + Math.PI / 2) * side, pa, inF ? 'rgba(236,206,128,0.95)' : rgba(FLOUR, Math.max(0.15, 0.8 - k * 0.05)));
  }
  for (let p = 0; p < 20; p++) { const ex = 300 + R() * 300, ey = 130 + R() * 140; circ(c, ex, ey, 5.5); paint(c, PEA, 1.6); circ(c, ex - 2, ey - 2, 1.5); paint(c, 'rgba(255,255,255,0.7)', 0); }
  for (let q = 0; q < 14; q++) { const cx = 700 + R() * 220, cy = 180 + R() * 160; circ(c, cx, cy, 6); paint(c, '#F2A93B', 1.6); circ(c, cx, cy, 2.2); paint(c, TILE, 0); }
}

function top(c, R) {
  c.fillStyle = 'rgba(140,90,0,0.22)'; c.fillRect(0, 76, W, 12);
  rr(c, -10, -10, W + 20, 86, 6); paint(c, WOOD, 3);
  for (let gl = 12; gl < 72; gl += 14) line(c, 0, gl, W, gl + 2, 1.2, 'rgba(150,95,50,0.5)');
  rr(c, 200, 10, 120, 58, 10); paint(c, '#E0B07A', 2.4);
  c.save(); c.translate(258, 40); c.rotate(-0.3);
  c.beginPath(); c.moveTo(-30, -6); c.lineTo(28, 0); c.lineTo(-30, 6); c.closePath(); paint(c, '#F28C28', 2);
  line(c, -30, 0, -40, -6, 2.4, '#4E9A3C'); line(c, -30, 0, -40, 4, 2.4, '#4E9A3C');
  c.restore();
  rr(c, 370, 4, 280, 66, 6); paint(c, '#3A3A44', 2.6);
  for (const b of [[412, 37], [482, 37], [552, 37], [612, 37]]) { circ(c, b[0], b[1], 22); paint(c, '#24242C', 2); circ(c, b[0], b[1], 14); paint(c, null, 2, '#55556A'); }
  circ(c, 612, 37, 14); paint(c, null, 3, '#FF6A3D');
  circ(c, 482, 37, 30); paint(c, STEEL, 2.8); circ(c, 482, 37, 22); paint(c, STEEL2, 1.6); circ(c, 482, 37, 6); paint(c, '#3A3A44', 1.6);
  rr(c, 508, 31, 26, 12, 4); paint(c, '#3A3A44', 2);
  rr(c, 760, 8, 160, 60, 10); paint(c, STEEL, 2.6); rr(c, 772, 16, 136, 44, 8); paint(c, STEEL2, 2); circ(c, 840, 46, 5); paint(c, '#6E7682', 1.4);
  rr(c, 832, 2, 16, 12, 3); paint(c, '#8E96A2', 2);
  c.fillStyle = 'rgba(140,90,0,0.22)'; rr(c, 1140, 10, 150, 160, 8); c.fill();
  rr(c, 1124, -10, 160, 164, 8); paint(c, CREAM, 3); line(c, 1124, 92, 1284, 92, 2.4, INK);
  rr(c, 1134, 100, 8, 40, 4); paint(c, STEEL2, 1.6);
  for (const m of [[1170, 30, TOMATO], [1200, 52, '#4A90D9'], [1236, 26, PEA], [1250, 62, '#F2A93B']]) { circ(c, m[0], m[1], 7); paint(c, m[2], 1.8); }
  rr(c, 1172, 54, 26, 32, 2); paint(c, '#FFFFFF', 1.6);
  c.fillStyle = 'rgba(140,90,0,0.22)'; ell(c, 908, 668, 46, 18); c.fill();
  ell(c, 900, 656, 46, 22); paint(c, BOWL, 2.8); ell(c, 900, 652, 34, 14); paint(c, '#9A6A3C', 1.6);
  for (let kb = 0; kb < 10; kb++) { circ(c, 880 + R() * 40, 646 + R() * 12, 3); paint(c, '#7A4E28', 0); }
  c.fillStyle = 'rgba(140,90,0,0.22)'; ell(c, 1008, 672, 40, 16); c.fill();
  ell(c, 1000, 660, 40, 19); paint(c, BOWL, 2.8); ell(c, 1000, 656, 29, 12); paint(c, '#BDE6FF', 1.6);
  c.fillStyle = 'rgba(140,90,0,0.22)'; rr(c, -12, 312, 90, 86, 12); c.fill();
  rr(c, -20, 300, 90, 86, 12); paint(c, WOOD, 2.8); rr(c, -20, 296, 26, 94, 6); paint(c, WOOD2, 2.4);
  c.save(); c.translate(820, 520); c.rotate(-0.6);
  rr(c, -14, -3, 56, 6, 3); paint(c, STEEL, 2.2); ell(c, -24, 0, 13, 9); paint(c, STEEL, 2.2); ell(c, -24, 0, 8, 5); paint(c, '#E6E9EE', 0);
  c.restore();
}

module.exports = { tier: 'tier_9', name: "The Neighbour's Kitchen", base, top, sprites: [] };
