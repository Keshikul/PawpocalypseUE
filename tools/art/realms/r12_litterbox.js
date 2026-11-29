/* Realm 12, the Litterbox Dimension (concept 12): a litter box adrift in space, its sand raked like a zen garden round
   clumps, the void with stars at the edges. Moves (PawAmbient.cpp): the rim's colours travelling round (drawn there, under
   the scoop and the planet: amb_scoop, amb_planet), twinkling stars, grains floating up, clumps drifting in the void. */
'use strict';
const { W, H, TAU, INK, ell, circ, rr, blob, paint, glow, dots } = require('./kit');

const SAND = '#E9D8B4', SAND2 = '#DDC89D', RAKE = '#CDB585', RAKEHI = '#F6EAD0', VOID = '#0F0A1A', NEB1 = '#3B1A5A',
  NEB2 = '#13324A', CLUMP = '#BFA77A', CLUMP2 = '#9E8858', SCOOP = '#FF6F59';
const BX = 40, BY = 30, BW = 1200, BH = 660, BR = 90, RIMW = 34;
const ZEN = [[360, 300, 34], [780, 470, 42], [980, 210, 28]];

function rakeRow(c, y, dy) { c.beginPath(); for (let x = BX; x <= BX + BW; x += 20) { const yy = y + dy + Math.sin(x * 0.01 + y * 0.05) * 1.5; if (x === BX) c.moveTo(x, yy); else c.lineTo(x, yy); } }

function base(c, R) {
  c.fillStyle = VOID; c.fillRect(0, 0, W, H);
  glow(c, 120, 60, 260, NEB1, 0.9); glow(c, 1200, 680, 300, NEB2, 0.9); glow(c, 1220, 40, 200, NEB1, 0.7); glow(c, 60, 700, 220, NEB2, 0.7);
  dots(c, R, 260, 0, 0, W, H, 0.5, 1.5, ['#FFFFFF', '#E0D0FF', '#C0F0FF'], 0.8);
  c.save(); rr(c, BX + RIMW, BY + RIMW, BW - 2 * RIMW, BH - 2 * RIMW, BR - RIMW); c.clip();
  c.fillStyle = SAND; c.fillRect(0, 0, W, H);
  c.lineCap = 'round'; c.lineJoin = 'round';
  for (let y = BY + RIMW + 10; y < BY + BH - RIMW; y += 14) { rakeRow(c, y, -2); c.strokeStyle = RAKEHI; c.lineWidth = 1.2; c.stroke(); rakeRow(c, y, 0); c.strokeStyle = RAKE; c.lineWidth = 2; c.stroke(); }
  for (const z of ZEN) {
    const [zx, zy, zr] = z;
    ell(c, zx, zy, zr + 116, (zr + 116) * 0.92); c.fillStyle = SAND; c.fill();
    for (let ring = 1; ring <= 9; ring++) { const rad = zr + ring * 12; ell(c, zx, zy - 2, rad, rad * 0.92); c.strokeStyle = RAKEHI; c.lineWidth = 1.2; c.stroke(); ell(c, zx, zy, rad, rad * 0.92); c.strokeStyle = RAKE; c.lineWidth = 2; c.stroke(); }
  }
  dots(c, R, 1400, BX, BY, BX + BW, BY + BH, 0.6, 1.5, [SAND2, RAKEHI, '#D3BE90'], 0.6);
  c.restore();
}

function top(c, R) {
  for (const z of ZEN) {
    const [zx, zy, zr] = z;
    blob(c, zx + 8, zy + 10, zr, zr * 0.8, 10, 0.18, R); c.fillStyle = 'rgba(60,40,10,0.25)'; c.fill();
    blob(c, zx, zy, zr, zr * 0.82, 10, 0.18, R); paint(c, CLUMP, 2.8);
    blob(c, zx + zr * 0.2, zy + zr * 0.2, zr * 0.55, zr * 0.42, 8, 0.2, R); paint(c, CLUMP2, 0);
    dots(c, R, 14, zx - zr * 0.6, zy - zr * 0.5, zx + zr * 0.4, zy + zr * 0.3, 1, 2.2, ['#D8C69E', CLUMP2], 0.8);
  }
}

// The scoop stuck in the corner, its handle out over the rim into the void (to just past the screen's edge). The concept
// placed its head at (1060, 570), turned -0.55; the sprite's centre is SCOOP_MID along it (PawAmbient.cpp places it so).
const SCOOP_MID = 100;
function scoop(c) {
  c.save(); c.rotate(-0.55); c.translate(-SCOOP_MID, 0);
  c.fillStyle = 'rgba(60,40,10,0.28)'; rr(c, -50, -30, 120, 88, 16); c.fill();
  rr(c, 56, -12, 206, 24, 12); paint(c, SCOOP, 3);
  rr(c, -60, -44, 120, 88, 16); paint(c, SCOOP, 3);
  for (let s = 0; s < 5; s++) { rr(c, -46 + s * 20, -30, 9, 60, 4.5); paint(c, '#B83A2E', 0); }
  c.restore();
}
function planet(c) {
  circ(c, 0, 0, 40); paint(c, '#7B5CFF', 3);
  c.save(); circ(c, 0, 0, 40); c.clip(); for (let bnd = -30; bnd <= 30; bnd += 16) { ell(c, 0, bnd, 44, 5); c.fillStyle = 'rgba(255,255,255,0.18)'; c.fill(); } c.restore();
  ell(c, 0, 0, 78, 14, -0.35); c.strokeStyle = INK; c.lineWidth = 8; c.stroke(); c.strokeStyle = '#FFD9A8'; c.lineWidth = 4; c.stroke();
}

module.exports = {
  tier: 'tier_12', name: 'The Litterbox Dimension', base, top,
  sprites: [
    { name: 'amb_scoop', r: 172, draw: scoop },
    { name: 'amb_planet', r: 84, draw: planet },
  ],
};
