/* Realm 8, the Mythic Realm (concept 08 v2, the designer: "no books of pages or signs or summoning rings. Just dust clouds
   and stuff. Conceptual not literal"): deep violet nowhere, dust banks at the edges, star dust. Everything that moves (the
   clouds, the mote currents, the wisps, the sparkles) is drawn by PawAmbient.cpp. */
'use strict';
const { W, H, glow, dots } = require('./kit');

const VOID = '#1A0E2C', DEEP = '#251443', VIOLET = '#3A2163', HAZE = '#6B4FA8', LILAC = '#CDB8FF';

function base(c, R) {
  c.fillStyle = VOID; c.fillRect(0, 0, W, H);
  const neb = [[300, 220, 420, DEEP, 0.9], [900, 480, 460, VIOLET, 0.55], [560, 640, 320, DEEP, 0.8], [1100, 120, 300, HAZE, 0.22], [120, 620, 300, VIOLET, 0.45]];
  for (const n of neb) glow(c, n[0], n[1], n[2], n[3], n[4]);
  for (let e = 0; e < 48; e++) {
    const side = e % 4;
    let x, y;
    if (side === 0) { x = R() * W; y = R() * 60; } else if (side === 1) { x = R() * W; y = H - R() * 60; } else if (side === 2) { x = R() * 80; y = R() * H; } else { x = W - R() * 80; y = R() * H; }
    glow(c, x, y, 70 + R() * 100, R() < 0.5 ? HAZE : VIOLET, 0.22 + R() * 0.18);
  }
  dots(c, R, 700, 0, 0, W, H, 0.4, 1.3, [LILAC, '#FFFFFF', '#9E86E0'], 0.5);
}
function top() { }

module.exports = { tier: 'tier_8', name: 'Mythic Realm', base, top, sprites: [] };
