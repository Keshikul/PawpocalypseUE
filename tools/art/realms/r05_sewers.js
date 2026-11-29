/* Realm 5, the Sewers (concept 05): wet stone slabs beside a canal of glowing lime sludge, pipes, glowing mushrooms, a lit
   grate. Moves (PawAmbient.cpp): the sludge flowing and bubbling, a drip, a rubber duck (amb_duck), spores rising. */
'use strict';
const { W, H, TAU, INK, rgba, mix, ell, circ, rr, blob, paint, glow, dots, line } = require('./kit');

const STONE = '#203330', STONE2 = '#273D39', SEAM = '#142321', MOSS = '#3D5B3B', WATER = '#163F39', GLOW = '#B6F64A',
  GLOW2 = '#7FE04A', PIPE = '#5F716C', PIPE2 = '#4B5A56', RUST = '#9A5A2E', BRICK = '#33433F', BRICK2 = '#2C3A37';
const CY0 = 600, CY1 = 690;

function wall(c, R, y0) {
  c.fillStyle = SEAM; c.fillRect(0, y0, W, 40);
  for (let r = 0; r < 3; r++) for (let bx = -40 + (r % 2) * 20; bx < W + 40; bx += 40) { rr(c, bx + 1.5, y0 + r * 13 + 1.5, 37, 10, 2); c.fillStyle = R() < 0.5 ? BRICK : BRICK2; c.fill(); }
}

function base(c, R) {
  c.fillStyle = SEAM; c.fillRect(0, 0, W, H);
  const sw = 150, sh = 110;
  for (let row = 0; row * sh < CY0; row++) {
    const off = (row % 2) * sw / 2;
    for (let x = -sw; x < W + sw; x += sw) {
      const y = row * sh;
      rr(c, x + off + 4, y + 4, sw - 8, sh - 8, 12); c.fillStyle = mix(STONE, STONE2, R()); c.fill();
      if (R() < 0.5) { ell(c, x + off + 30 + R() * 80, y + 25 + R() * 50, 18 + R() * 20, 4 + R() * 4, -0.2); c.fillStyle = 'rgba(80,120,110,0.22)'; c.fill(); }
    }
  }
  for (let m = 0; m < 26; m++) { blob(c, R() * W, R() * CY0, 30 + R() * 60, 16 + R() * 30, 9, 0.25, R); c.fillStyle = rgba(MOSS, 0.55); c.fill(); }
  dots(c, R, 900, 0, 0, W, CY0, 0.6, 1.6, ['#2E4743', '#182A27'], 0.8);
  const pud = [[420, 300, 50, 18], [760, 470, 40, 14], [300, 470, 30, 10]];
  for (const p of pud) { glow(c, p[0], p[1], p[2] * 2.2, GLOW, 0.18); blob(c, p[0], p[1], p[2], p[3], 9, 0.15, R); c.fillStyle = rgba(GLOW2, 0.4); c.fill(); }
  glow(c, 124, 252, 44, GLOW, 0.3);
  glow(c, 780, 300, 150, GLOW, 0.12);
  rr(c, 720, 262, 120, 76, 8); paint(c, '#101A18', 2.8);
  for (let g = 0; g < 7; g++) line(c, 732 + g * 16, 268, 732 + g * 16, 332, 4, '#3E504B');
  wall(c, R, 0); line(c, 0, 40, W, 40, 3.5, INK);
  c.fillStyle = WATER; c.fillRect(0, CY0, W, CY1 - CY0);
  wall(c, R, CY1); c.fillStyle = SEAM; c.fillRect(0, CY1 + 39, W, H - CY1);
}

function top(c, R) {
  c.fillStyle = 'rgba(0,0,0,0.3)'; c.fillRect(0, CY0, W, 8);
  rr(c, -10, CY0 - 16, W + 20, 18, 4); paint(c, '#3B524D', 2.8);
  for (let k = 0; k < W; k += 64) line(c, k, CY0 - 15, k, CY0 + 1, 1.4, '#2C403B');
  line(c, 0, CY1, W, CY1, 3.5, INK);
  rr(c, -20, 140, 140, 44, 10); paint(c, PIPE, 3);
  rr(c, 40, 134, 14, 56, 4); paint(c, PIPE2, 2.4); rr(c, 90, 134, 14, 56, 4); paint(c, PIPE2, 2.4);
  ell(c, 120, 162, 10, 22); paint(c, '#101A18', 2.6);
  ell(c, 121, 178, 5, 4); paint(c, GLOW2, 0);
  rr(c, 960, 20, 40, 120, 10); paint(c, PIPE, 3); rr(c, 954, 60, 52, 12, 4); paint(c, PIPE2, 2.2);
  line(c, 1000, 100, 1014, 100, 5, PIPE2);
  circ(c, 1032, 100, 18); paint(c, null, 3, RUST);
  for (let s = 0; s < 4; s++) { const sa = s / 4 * TAU + 0.3; line(c, 1032, 100, 1032 + Math.cos(sa) * 17, 100 + Math.sin(sa) * 17, 2.6, RUST); }
  circ(c, 1032, 100, 4); paint(c, RUST, 1.6);
  const mush = [[200, 572, 12], [222, 580, 8], [182, 582, 7], [1120, 562, 11], [1138, 574, 7]];
  for (const q of mush) { glow(c, q[0], q[1] - 4, q[2] * 3, GLOW, 0.25); rr(c, q[0] - q[2] * 0.25, q[1] - 2, q[2] * 0.5, q[2], 2); paint(c, '#D8E6C8', 1.6); c.beginPath(); c.arc(q[0], q[1], q[2], Math.PI, 0); c.closePath(); paint(c, GLOW2, 2); circ(c, q[0] - q[2] * 0.3, q[1] - q[2] * 0.45, q[2] * 0.18); paint(c, '#EAFFC2', 0); }
  c.beginPath(); c.arc(520, 40, 18, Math.PI, 0); c.closePath(); paint(c, '#0A1210', 2.6);
  circ(c, 512, 32, 2); paint(c, GLOW, 0); circ(c, 526, 32, 2); paint(c, GLOW, 0);
}

// The rubber duck, heading +x. Also the Portal Zone's.
function duck(c) {
  ell(c, 0, 4, 18, 11); paint(c, '#FFD93B', 2.4); circ(c, 9, -8, 9); paint(c, '#FFD93B', 2.4);
  c.beginPath(); c.moveTo(16, -9); c.lineTo(25, -6); c.lineTo(16, -4); c.closePath(); paint(c, '#FF8A2A', 1.8);
  circ(c, 11, -10, 1.8); paint(c, INK, 0);
}

module.exports = { tier: 'tier_5', name: 'Sewers', base, top, sprites: [{ name: 'amb_duck', r: 28, draw: duck }], duck };
