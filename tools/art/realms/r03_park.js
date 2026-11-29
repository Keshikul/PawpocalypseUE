/* Realm 3, the Neighborhood Park (concept 03 v2, the designer: "Neighborhood park should be green"): emerald grass, a
   gravel path, shade trees at the corners, flower clumps, a bench, a lamp, a blue pond. Moves (PawAmbient.cpp): leaves
   drifting down, koi circling under the lily pads (a sprite over them: amb_park_pads), ripples. */
'use strict';
const { W, H, TAU, INK, rgba, ell, circ, rr, blob, paint } = require('./kit');

const GRASS = '#5FAE6E', GRASS2 = '#55A264', GRASSHI = '#6DBB79', BLADE = '#4A9658', PATH = '#EAD9AE', PATHEDGE = '#D3BD88',
  CAN = '#3E8E56', CAN2 = '#2F7546', CANHI = '#6CBF7A', POND = '#7CC6E0', POND2 = '#5DB2D3', PAD = '#3E9B4F', BENCH = '#A0643C',
  KOI = '#FF8A3D';
const PX = 1060, PY = 590, PRX = 180, PRY = 100;
const SEGS = [[[-60, 500], [260, 380], [520, 600], [760, 430]], [[760, 430], [900, 330], [1100, 300], [1340, 340]]];
function cub(s, u) { const a = 1 - u; return [a * a * a * s[0][0] + 3 * a * a * u * s[1][0] + 3 * a * u * u * s[2][0] + u * u * u * s[3][0], a * a * a * s[0][1] + 3 * a * a * u * s[1][1] + 3 * a * u * u * s[2][1] + u * u * u * s[3][1]]; }

function canopy(c, cx, cy, r, R) {
  const parts = [];
  for (let i = 0; i < 10; i++) { const a = R() * TAU, d = R() * r * 0.55; parts.push([cx + Math.cos(a) * d, cy + Math.sin(a) * d, r * (0.38 + R() * 0.22)]); }
  c.fillStyle = 'rgba(20,60,30,0.2)'; for (const p of parts) { circ(c, p[0] + 18, p[1] + 22, p[2]); c.fill(); }
  c.fillStyle = INK; for (const p of parts) { circ(c, p[0], p[1], p[2] + 2.8); c.fill(); }
  c.fillStyle = CAN; for (const p of parts) { circ(c, p[0], p[1], p[2]); c.fill(); }
  c.fillStyle = CAN2; for (const p of parts) { circ(c, p[0] + p[2] * 0.25, p[1] + p[2] * 0.3, p[2] * 0.55); c.fill(); }
  c.fillStyle = CANHI; for (const p of parts) { circ(c, p[0] - p[2] * 0.3, p[1] - p[2] * 0.35, p[2] * 0.32); c.fill(); }
  for (let f = 0; f < 30; f++) { const a2 = R() * TAU, d2 = R() * r * 0.6; ell(c, cx + Math.cos(a2) * d2, cy + Math.sin(a2) * d2, 3.2, 1.8, R() * TAU); c.fillStyle = R() < 0.5 ? '#8FD18F' : '#4FA061'; c.fill(); }
}

function base(c, R) {
  c.fillStyle = GRASS; c.fillRect(0, 0, W, H);
  for (let i = 0; i < 34; i++) { blob(c, R() * W, R() * H, 50 + R() * 90, 40 + R() * 60, 10, 0.2, R); c.fillStyle = rgba(i % 2 ? GRASS2 : GRASSHI, 0.45); c.fill(); }
  c.save(); c.globalAlpha = 0.3; c.strokeStyle = BLADE; c.lineWidth = 1.5; c.lineCap = 'round';
  for (let g = 0; g < 1100; g++) { const x = R() * W, y = R() * H; c.beginPath(); c.moveTo(x, y); c.lineTo(x + (R() - 0.5) * 4, y - 4 - R() * 5); c.stroke(); }
  c.restore();
  c.lineCap = 'round'; c.lineJoin = 'round';
  c.beginPath(); c.moveTo(-60, 500); c.bezierCurveTo(260, 380, 520, 600, 760, 430); c.bezierCurveTo(900, 330, 1100, 300, 1340, 340);
  c.strokeStyle = PATHEDGE; c.lineWidth = 104; c.stroke(); c.strokeStyle = PATH; c.lineWidth = 92; c.stroke();
  const gcols = ['#D6C08C', '#F6ECCF', '#C9B27E'];
  c.globalAlpha = 0.8;
  for (const sg of SEGS) for (let k = 0; k < 520; k++) { const p = cub(sg, R()), ga = R() * TAU, gd = Math.sqrt(R()) * 40; circ(c, p[0] + Math.cos(ga) * gd, p[1] + Math.sin(ga) * gd, 0.8 + R() * 1.1); c.fillStyle = gcols[Math.floor(R() * 3)]; c.fill(); }
  c.globalAlpha = 1;
  const fl = ['#FFD23F', '#FFFFFF', '#FF8FB1', '#B79CFF'];
  for (let fc = 0; fc < 14; fc++) { const fx = 40 + R() * (W - 80), fy = 80 + R() * (H - 160), col = fl[Math.floor(R() * fl.length)]; for (let fd = 0; fd < 6; fd++) { circ(c, fx + (R() - 0.5) * 26, fy + (R() - 0.5) * 16, 2.4); c.fillStyle = col; c.fill(); } }
  blob(c, PX, PY, PRX + 16, PRY + 14, 14, 0.06, R); paint(c, '#CFE6C8', 0);
  ell(c, PX, PY, PRX, PRY, -0.08); paint(c, POND, 3);
  ell(c, PX + 10, PY + 10, PRX - 36, PRY - 28, -0.08); paint(c, POND2, 0);
}

// The lily pads and the lotus: a sprite over the koi (they swim under it), centred on the pond.
const PADS = [[985, 560, 22], [1015, 640, 18], [1150, 555, 20], [1125, 640, 15]];
function pads(c) {
  c.save(); c.translate(-PX, -PY);
  for (const p of PADS) { c.beginPath(); c.moveTo(p[0], p[1]); c.arc(p[0], p[1], p[2], 0.35, TAU - 0.05); c.closePath(); paint(c, PAD, 2.2); }
  for (let l = 0; l < 6; l++) { const la = l / 6 * TAU; ell(c, 1150 + Math.cos(la) * 7, 555 + Math.sin(la) * 7, 7, 4, la); paint(c, '#FFFFFF', 1.6); }
  circ(c, 1150, 555, 3.5); paint(c, '#FFD23F', 0);
  c.restore();
}

function top(c, R) {
  c.fillStyle = 'rgba(20,60,30,0.2)'; rr(c, 528, 22, 190, 46, 6); c.fill();
  for (let s = 0; s < 3; s++) { rr(c, 520, 12 + s * 14, 180, 10, 3); paint(c, BENCH, 2.2); }
  rr(c, 510, 8, 12, 46, 3); paint(c, '#4A3A40', 2); rr(c, 698, 8, 12, 46, 3); paint(c, '#4A3A40', 2);
  c.fillStyle = 'rgba(20,60,30,0.2)'; ell(c, 898, 198, 14, 7); c.fill();
  circ(c, 890, 186, 11); paint(c, '#3E4A5A', 2.4); circ(c, 890, 186, 5); paint(c, '#FFF4C2', 0);
  canopy(c, 70, 40, 170, R); canopy(c, 1210, 90, 160, R); canopy(c, 80, 700, 150, R); canopy(c, 380, -50, 110, R);
}

// A koi heading +x (the C++ turns it to its heading).
function koi(body, spot) {
  return c => {
    c.beginPath(); c.moveTo(-12, 0); c.lineTo(-22, -6); c.lineTo(-22, 6); c.closePath(); paint(c, KOI, 1.6);
    ell(c, 0, 0, 14, 6); paint(c, body, 1.8);
    circ(c, 3, -1, 3); paint(c, spot, 0);
  };
}

module.exports = {
  tier: 'tier_3', name: 'Neighborhood Park', base, top,
  sprites: [
    { name: 'amb_park_pads', r: 116, draw: pads },
    { name: 'amb_koi_orange', r: 24, draw: koi(KOI, '#FFFFFF') },
    { name: 'amb_koi_white', r: 24, draw: koi('#FFFFFF', KOI) },
  ],
};
