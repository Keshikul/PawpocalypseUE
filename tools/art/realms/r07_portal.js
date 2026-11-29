/* Realm 7, the Portal Zone (concept 07, the designer: "Portal realm orange is way too bright": a muted burnt orange). The
   floor alone is drawn here: the turning spiral, the holes (amb_portal_hole, over the spiral) and what falls through them
   (amb_sock, amb_fish, amb_clock, amb_duck, amb_cup) move in PawAmbient.cpp. */
'use strict';
const { W, H, INK, ell, circ, rr, paint, glow, dots, line, TAU } = require('./kit');
const { duck } = require('./r05_sewers');

const OR = '#B8693F', HOLE = '#1A1030', HOLE2 = '#2E1B52';

function base(c, R) {
  c.fillStyle = OR; c.fillRect(0, 0, W, H);
  dots(c, R, 1200, 0, 0, W, H, 0.6, 1.5, ['#C47A52', '#A75C36'], 0.5);
}
function top() { }

// A hole of radius 86 (the C++ scales it to each portal's): the star-filled dark, its ink edge.
function hole(c) {
  const R = require('./kit').rng(13), r = 86;
  const g = c.createRadialGradient(0, 0, 0, 0, 0, r);
  g.addColorStop(0, '#05030A'); g.addColorStop(0.7, HOLE); g.addColorStop(1, HOLE2);
  circ(c, 0, 0, r); c.fillStyle = g; c.fill();
  c.save(); circ(c, 0, 0, r); c.clip();
  for (let s = 0; s < 34; s++) { const a = R() * TAU, d = R() * r; circ(c, Math.cos(a) * d, Math.sin(a) * d, 0.8 + R() * 1.8); c.fillStyle = 'rgba(255,255,255,' + (0.4 + R() * 0.6) + ')'; c.fill(); }
  c.restore();
  circ(c, 0, 0, r); paint(c, null, 3);
}
function sock(c) {
  c.beginPath(); c.moveTo(-8, -24); c.lineTo(8, -24); c.lineTo(8, 6); c.quadraticCurveTo(8, 16, 20, 16); c.quadraticCurveTo(26, 16, 26, 22); c.quadraticCurveTo(26, 28, 18, 28); c.lineTo(0, 28); c.quadraticCurveTo(-8, 28, -8, 18); c.closePath();
  c.fillStyle = '#FFFFFF'; c.fill();
  c.save(); c.clip(); c.fillStyle = '#E8484F'; c.fillRect(-10, -20, 20, 6); c.fillRect(-10, -8, 20, 6); c.fillRect(14, 16, 14, 14); c.restore();
  c.beginPath(); c.moveTo(-8, -24); c.lineTo(8, -24); c.lineTo(8, 6); c.quadraticCurveTo(8, 16, 20, 16); c.quadraticCurveTo(26, 16, 26, 22); c.quadraticCurveTo(26, 28, 18, 28); c.lineTo(0, 28); c.quadraticCurveTo(-8, 28, -8, 18); c.closePath();
  c.lineWidth = 2.4; c.strokeStyle = INK; c.lineJoin = 'round'; c.stroke();
}
function fish(c) {
  c.beginPath(); c.moveTo(-18, 0); c.lineTo(-30, -10); c.lineTo(-30, 10); c.closePath(); paint(c, '#5BC0EB', 2.2);
  ell(c, 0, 0, 22, 11); paint(c, '#5BC0EB', 2.4); circ(c, 11, -3, 3); paint(c, '#FFFFFF', 1.4); circ(c, 12, -3, 1.4); paint(c, INK, 0);
}
// The clock's face: its hands are drawn by the C++ (they turn).
function clock(c) {
  circ(c, 0, 0, 19); paint(c, '#FFF6E0', 2.6);
  for (let i = 0; i < 12; i++) { const a = i / 12 * TAU; line(c, Math.cos(a) * 14, Math.sin(a) * 14, Math.cos(a) * 17, Math.sin(a) * 17, 1.4, INK); }
  rr(c, -5, -27, 10, 6, 2); paint(c, '#E8484F', 1.8);
  circ(c, 0, 0, 2.4); paint(c, INK, 0);
}
function cup(c) {
  ell(c, 0, 14, 26, 7); paint(c, '#FFFFFF', 2.2);
  c.beginPath(); c.moveTo(-16, -10); c.lineTo(16, -10); c.quadraticCurveTo(15, 12, 0, 12); c.quadraticCurveTo(-15, 12, -16, -10); c.closePath(); paint(c, '#FFFFFF', 2.4);
  c.beginPath(); c.arc(19, 0, 6, -Math.PI / 2, Math.PI / 2); c.lineWidth = 2.4; c.strokeStyle = INK; c.stroke();
  line(c, -14, -4, 14, -4, 2, '#7B5CFF');
}

module.exports = {
  tier: 'tier_7', name: 'Portal Zone', base, top,
  sprites: [
    { name: 'amb_portal_hole', r: 90, draw: hole },
    { name: 'amb_sock', r: 40, draw: sock },
    { name: 'amb_fish', r: 34, draw: fish },
    { name: 'amb_clock', r: 30, draw: clock },
    { name: 'amb_cup', r: 32, draw: cup },
  ],
};
