/* A Canvas 2D context that records what is drawn as SVG (the realm art, 2026-11-27): the realm concepts were drawn with
   the browser's canvas (https://claude.ai/artifact/PecQKwecfTriwB18yZBcyf); this lets the same drawing code write the
   game's SourceArt/svg, which tools/art/build_art.py rasterises with resvg like every other drawing.

   What it supports is what the realm code uses: paths (moveTo, lineTo, quadratic and cubic curves, arc, ellipse, arcTo,
   rect, closePath), fill (nonzero / evenodd), stroke, clip, save / restore, translate / rotate / scale / setTransform,
   fillRect, globalAlpha, colours as #rrggbb, rgb() or rgba(), and linear / radial gradients. Paths are stored in device
   coordinates (each point through the transform when it is added, as a canvas does); arcs and ellipses become cubic
   curves first, so any transform carries them. A stroke's width is scaled by the transform's sqrt(|det|).

   It also keeps the bounds of everything drawn (bbox()), for the sprites' view boxes. */
'use strict';

const TAU = Math.PI * 2;
const fmt = v => {
  const r = Math.round(v * 100) / 100;
  return (Object.is(r, -0) ? 0 : r).toString();
};

function parseColour(s) {
  if (typeof s !== 'string') return null;
  s = s.trim();
  if (s[0] === '#') {
    const h = s.length === 4 ? s.slice(1).split('').map(c => c + c).join('') : s.slice(1, 7);
    return { hex: '#' + h.toUpperCase(), a: 1 };
  }
  const m = s.match(/^rgba?\(([^)]+)\)$/);
  if (!m) throw new Error('canvas_svg: colour not understood: ' + s);
  const p = m[1].split(',').map(x => parseFloat(x));
  const hex = '#' + p.slice(0, 3).map(v => Math.max(0, Math.min(255, Math.round(v))).toString(16).padStart(2, '0')).join('').toUpperCase();
  return { hex, a: p.length > 3 ? Math.max(0, Math.min(1, p[3])) : 1 };
}

function mul(a, b) { // a then b: the canvas's transform(b) on the current a
  return [a[0] * b[0] + a[2] * b[1], a[1] * b[0] + a[3] * b[1], a[0] * b[2] + a[2] * b[3], a[1] * b[2] + a[3] * b[3],
    a[0] * b[4] + a[2] * b[5] + a[4], a[1] * b[4] + a[3] * b[5] + a[5]];
}

class Gradient {
  constructor(kind, args) { this.kind = kind; this.args = args; this.stops = []; }
  addColorStop(o, c) { this.stops.push([o, parseColour(c)]); }
}

class SvgContext {
  constructor(w, h) {
    this.w = w; this.h = h;
    this.out = []; this.defs = []; this.nextId = 0; this.open = 0;
    this.stack = [];
    this.m = [1, 0, 0, 1, 0, 0];
    this.st = { fillStyle: '#000000', strokeStyle: '#000000', lineWidth: 1, lineCap: 'butt', lineJoin: 'miter', globalAlpha: 1 };
    this.d = []; this.cur = null; this.start = null;
    this.pb = [Infinity, Infinity, -Infinity, -Infinity]; // the current path's bounds (device), on the curves themselves
    this.bb = [Infinity, Infinity, -Infinity, -Infinity]; // everything painted
  }
  get fillStyle() { return this.st.fillStyle; } set fillStyle(v) { this.st.fillStyle = v; }
  get strokeStyle() { return this.st.strokeStyle; } set strokeStyle(v) { this.st.strokeStyle = v; }
  get lineWidth() { return this.st.lineWidth; } set lineWidth(v) { this.st.lineWidth = v; }
  get lineCap() { return this.st.lineCap; } set lineCap(v) { this.st.lineCap = v; }
  get lineJoin() { return this.st.lineJoin; } set lineJoin(v) { this.st.lineJoin = v; }
  get globalAlpha() { return this.st.globalAlpha; } set globalAlpha(v) { this.st.globalAlpha = v; }

  save() { this.stack.push({ m: this.m.slice(), st: Object.assign({}, this.st), open: this.open }); }
  restore() {
    const s = this.stack.pop();
    if (!s) return;
    while (this.open > s.open) { this.out.push('</g>'); this.open--; }
    this.m = s.m; this.st = s.st;
  }
  translate(x, y) { this.m = mul(this.m, [1, 0, 0, 1, x, y]); }
  rotate(a) { const c = Math.cos(a), s = Math.sin(a); this.m = mul(this.m, [c, s, -s, c, 0, 0]); }
  scale(x, y) { this.m = mul(this.m, [x, 0, 0, y, 0, 0]); }
  setTransform(a, b, c, d, e, f) { this.m = [a, b, c, d, e, f]; }

  tp(x, y) { const m = this.m; return [m[0] * x + m[2] * y + m[4], m[1] * x + m[3] * y + m[5]]; }
  pt(p) { return fmt(p[0]) + ' ' + fmt(p[1]); }
  beginPath() { this.d = []; this.cur = null; this.start = null; this.pb = [Infinity, Infinity, -Infinity, -Infinity]; }
  moveTo(x, y) { const p = this.tp(x, y); this.d.push('M' + this.pt(p)); this.cur = [x, y]; this.start = [x, y]; this.grow(p); }
  lineTo(x, y) {
    if (!this.cur) return this.moveTo(x, y);
    const p = this.tp(x, y); this.d.push('L' + this.pt(p)); this.cur = [x, y]; this.grow(p);
  }
  quadraticCurveTo(cx, cy, x, y) {
    if (!this.cur) this.moveTo(cx, cy);
    const s = this.tp(this.cur[0], this.cur[1]), a = this.tp(cx, cy), p = this.tp(x, y); this.d.push('Q' + this.pt(a) + ' ' + this.pt(p)); this.cur = [x, y];
    for (let i = 1; i <= 16; i++) { const u = i / 16, v = 1 - u; this.grow([v * v * s[0] + 2 * v * u * a[0] + u * u * p[0], v * v * s[1] + 2 * v * u * a[1] + u * u * p[1]]); }
  }
  bezierCurveTo(c1x, c1y, c2x, c2y, x, y) {
    if (!this.cur) this.moveTo(c1x, c1y);
    const s = this.tp(this.cur[0], this.cur[1]), a = this.tp(c1x, c1y), b = this.tp(c2x, c2y), p = this.tp(x, y);
    this.d.push('C' + this.pt(a) + ' ' + this.pt(b) + ' ' + this.pt(p)); this.cur = [x, y];
    for (let i = 1; i <= 16; i++) { const u = i / 16, v = 1 - u; this.grow([v * v * v * s[0] + 3 * v * v * u * a[0] + 3 * v * u * u * b[0] + u * u * u * p[0], v * v * v * s[1] + 3 * v * v * u * a[1] + 3 * v * u * u * b[1] + u * u * u * p[1]]); }
  }
  closePath() { if (this.d.length) this.d.push('Z'); if (this.start) this.cur = this.start.slice(); }
  rect(x, y, w, h) { this.moveTo(x, y); this.lineTo(x + w, y); this.lineTo(x + w, y + h); this.lineTo(x, y + h); this.closePath(); }

  // An elliptical arc (local coordinates), as cubic curves of at most a quarter turn each.
  ellArc(cx, cy, rx, ry, rot, a0, a1, ccw) {
    // The canvas's rule: clockwise, the sweep is (a1 - a0) brought into [0, 2pi), a whole turn when it is 2pi or more;
    // anticlockwise the same mirrored.
    let sweep;
    if (!ccw) { const d = a1 - a0; sweep = d >= TAU ? TAU : ((d % TAU) + TAU) % TAU; }
    else { const d = a0 - a1; sweep = d >= TAU ? -TAU : -(((d % TAU) + TAU) % TAU); }
    const cr = Math.cos(rot), sr = Math.sin(rot);
    const at = a => { const x = Math.cos(a) * rx, y = Math.sin(a) * ry; return [cx + x * cr - y * sr, cy + x * sr + y * cr]; };
    const d1 = a => { const x = -Math.sin(a) * rx, y = Math.cos(a) * ry; return [x * cr - y * sr, x * sr + y * cr]; };
    const s0 = at(a0);
    if (this.cur) this.lineTo(s0[0], s0[1]); else this.moveTo(s0[0], s0[1]);
    if (Math.abs(sweep) < 1e-9) return;
    const n = Math.max(1, Math.ceil(Math.abs(sweep) / (Math.PI / 2) - 1e-9));
    const step = sweep / n, k = 4 / 3 * Math.tan(step / 4);
    let a = a0;
    for (let i = 0; i < n; i++) {
      const b = a + step, p0 = at(a), p1 = at(b), t0 = d1(a), t1 = d1(b);
      this.bezierCurveTo(p0[0] + t0[0] * k, p0[1] + t0[1] * k, p1[0] - t1[0] * k, p1[1] - t1[1] * k, p1[0], p1[1]);
      a = b;
    }
  }
  arc(x, y, r, a0, a1, ccw) { this.ellArc(x, y, r, r, 0, a0, a1, !!ccw); }
  ellipse(x, y, rx, ry, rot, a0, a1, ccw) { this.ellArc(x, y, rx, ry, rot, a0, a1, !!ccw); }
  arcTo(x1, y1, x2, y2, r) {
    if (!this.cur) { this.moveTo(x1, y1); return; }
    const x0 = this.cur[0], y0 = this.cur[1];
    let v1x = x0 - x1, v1y = y0 - y1, v2x = x2 - x1, v2y = y2 - y1;
    const l1 = Math.hypot(v1x, v1y), l2 = Math.hypot(v2x, v2y);
    if (l1 < 1e-9 || l2 < 1e-9 || r <= 0) { this.lineTo(x1, y1); return; }
    v1x /= l1; v1y /= l1; v2x /= l2; v2y /= l2;
    const cross = v1x * v2y - v1y * v2x, cosA = v1x * v2x + v1y * v2y;
    if (Math.abs(cross) < 1e-9) { this.lineTo(x1, y1); return; }
    const ang = Math.acos(Math.max(-1, Math.min(1, cosA))), dist = r / Math.tan(ang / 2);
    const t1 = [x1 + v1x * dist, y1 + v1y * dist], t2 = [x1 + v2x * dist, y1 + v2y * dist];
    let bx = v1x + v2x, by = v1y + v2y; const bl = Math.hypot(bx, by); bx /= bl; by /= bl;
    const cd = r / Math.sin(ang / 2), c = [x1 + bx * cd, y1 + by * cd];
    const s = Math.atan2(t1[1] - c[1], t1[0] - c[0]), e = Math.atan2(t2[1] - c[1], t2[0] - c[0]);
    let delta = e - s; while (delta > Math.PI) delta -= TAU; while (delta < -Math.PI) delta += TAU;
    this.lineTo(t1[0], t1[1]);
    this.ellArc(c[0], c[1], r, r, 0, s, s + delta, delta < 0);
  }

  grow(p) {
    const b = this.pb;
    if (p[0] < b[0]) b[0] = p[0]; if (p[1] < b[1]) b[1] = p[1]; if (p[0] > b[2]) b[2] = p[0]; if (p[1] > b[3]) b[3] = p[1];
  }
  paintBounds(pad) { // the path's bounds, widened by pad, into everything painted (the clip is not taken into account)
    const b = this.pb, o = this.bb;
    if (!(b[0] <= b[2])) return;
    o[0] = Math.min(o[0], b[0] - pad); o[1] = Math.min(o[1], b[1] - pad); o[2] = Math.max(o[2], b[2] + pad); o[3] = Math.max(o[3], b[3] + pad);
  }
  bbox() { return this.bb.slice(); }
  scaleFactor() { return Math.sqrt(Math.abs(this.m[0] * this.m[3] - this.m[1] * this.m[2])); }

  paintOf(style, kind) {
    const a = this.st.globalAlpha;
    if (style instanceof Gradient) {
      const id = 'g' + (this.nextId++), m = this.m, args = style.args;
      const stops = style.stops.map(([o, c]) => `<stop offset="${fmt(o)}" stop-color="${c.hex}" stop-opacity="${fmt(c.a * a * 1000) / 1000}"/>`).join('');
      const tf = `gradientUnits="userSpaceOnUse" gradientTransform="matrix(${m.map(v => +v.toFixed(5)).join(' ')})"`;
      if (style.kind === 'radial') {
        const [x0, y0, r0, x1, y1, r1] = args;
        this.defs.push(`<radialGradient id="${id}" ${tf} cx="${fmt(x1)}" cy="${fmt(y1)}" r="${fmt(r1)}" fx="${fmt(x0)}" fy="${fmt(y0)}">${stops}</radialGradient>`);
      } else {
        const [x0, y0, x1, y1] = args;
        this.defs.push(`<linearGradient id="${id}" ${tf} x1="${fmt(x0)}" y1="${fmt(y0)}" x2="${fmt(x1)}" y2="${fmt(y1)}">${stops}</linearGradient>`);
      }
      return `${kind}="url(#${id})"`;
    }
    const c = parseColour(style);
    const op = c.a * a;
    return `${kind}="${c.hex}"` + (op < 0.999 ? ` ${kind}-opacity="${fmt(op * 1000) / 1000}"` : '');
  }
  fill(rule) {
    if (!this.d.length) return;
    this.out.push(`<path d="${this.d.join('')}" ${this.paintOf(this.st.fillStyle, 'fill')}${rule === 'evenodd' ? ' fill-rule="evenodd"' : ''}/>`);
    this.paintBounds(0);
  }
  stroke() {
    if (!this.d.length) return;
    const w = this.st.lineWidth * this.scaleFactor();
    const cap = this.st.lineCap === 'round' ? ' stroke-linecap="round"' : this.st.lineCap === 'square' ? ' stroke-linecap="square"' : '';
    const join = this.st.lineJoin === 'round' ? ' stroke-linejoin="round"' : this.st.lineJoin === 'bevel' ? ' stroke-linejoin="bevel"' : '';
    this.out.push(`<path d="${this.d.join('')}" fill="none" ${this.paintOf(this.st.strokeStyle, 'stroke')} stroke-width="${fmt(w)}"${cap}${join}/>`);
    this.paintBounds(w / 2);
  }
  clip() {
    if (!this.d.length) return;
    const id = 'c' + (this.nextId++);
    this.defs.push(`<clipPath id="${id}"><path d="${this.d.join('')}"/></clipPath>`);
    this.out.push(`<g clip-path="url(#${id})">`); this.open++;
  }
  fillRect(x, y, w, h) {
    const keep = [this.d, this.cur, this.start, this.pb];
    this.beginPath(); this.rect(x, y, w, h); this.fill();
    [this.d, this.cur, this.start, this.pb] = keep;
  }
  createRadialGradient(x0, y0, r0, x1, y1, r1) { return new Gradient('radial', [x0, y0, r0, x1, y1, r1]); }
  createLinearGradient(x0, y0, x1, y1) { return new Gradient('linear', [x0, y0, x1, y1]); }

  svg(viewBox, pxW, pxH) {
    while (this.open > 0) { this.out.push('</g>'); this.open--; }
    const vb = viewBox || [0, 0, this.w, this.h];
    return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="${vb.map(fmt).join(' ')}" width="${pxW || vb[2]}" height="${pxH || vb[3]}">` +
      (this.defs.length ? '<defs>' + this.defs.join('') + '</defs>' : '') + this.out.join('') + '</svg>\n';
  }
}

module.exports = { SvgContext, parseColour };
