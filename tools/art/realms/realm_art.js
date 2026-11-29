/* The realms' art (2026-11-27, the designer: "The realms look great. I love the animations and the movement. Can you change
   the game to look like those?"): the twelve realm concepts' drawing code, run through a canvas that records SVG.

       node tools/art/realms/realm_art.js <out-dir>

   writes, under <out-dir> (tools/art/build_art.py passes its SourceArt/svg build):
     realms/realm_<tier>.svg   each realm's still picture: the floor and its props, a 1280 x 720 drawing at 1920 x 1080 (the
                               logical view; build_art rasterises it to backdrops/backdrop_<tier>.png, T_backdrop_<tier>)
     ambient/amb_<name>.svg    the drawings that move or must lie over what moves (koi, butterflies, the Portal's holes and
                               what falls through them, the hopper, the scoop...): a square of 2r concept units round the
                               drawing's origin, for the field atlas (tools/pack_atlas.py). The C++ (Realm/PawAmbient.cpp)
                               draws each at 2r * (the view's scale) with its centre where the concept drew its origin.
   Each realm's picture is its concept's base layer (the stream rng(7)) and its top layer (rng(13)), exactly as the concept
   page laid them out, so the picture is the concept's. */
'use strict';
const fs = require('fs');
const path = require('path');
const { SvgContext } = require('./canvas_svg');
const { rng, W, H } = require('./kit');

const REALMS = ['r01_backyard', 'r02_alley', 'r03_park', 'r04_rooftops', 'r05_sewers', 'r06_rival', 'r07_portal', 'r08_mythic',
  'r09_kitchen', 'r10_vet', 'r11_factory', 'r12_litterbox'].map(m => require('./' + m));
const PICTURE_PX = [1920, 1080];   // the logical view (APawRealmView::LogicalHeight 1080 at 16:9)
const SMALL_DENSITY = 0.75, LARGE_DENSITY = 0.75; // the SVG's px per concept unit: pack_atlas doubles it (1x at 1080p: they move; the field atlas stays one page)

function write(file, text) { fs.mkdirSync(path.dirname(file), { recursive: true }); fs.writeFileSync(file, text); }

function main(out) {
  const seen = new Set();
  for (const r of REALMS) {
    const c = new SvgContext(W, H);
    r.base(c, rng(7));
    c.setTransform(1, 0, 0, 1, 0, 0); c.globalAlpha = 1;
    r.top(c, rng(13));
    write(path.join(out, 'realms', 'realm_' + r.tier + '.svg'), c.svg([0, 0, W, H], PICTURE_PX[0], PICTURE_PX[1]));
    for (const s of r.sprites) {
      if (seen.has(s.name)) throw new Error('realm_art: two sprites named ' + s.name);
      seen.add(s.name);
      const sc = new SvgContext(2 * s.r, 2 * s.r);
      s.draw(sc);
      const bb = sc.bbox();
      if (bb[0] < -s.r || bb[1] < -s.r || bb[2] > s.r || bb[3] > s.r) {
        throw new Error('realm_art: ' + s.name + ' reaches past its r ' + s.r + ': ' + bb.map(v => v.toFixed(1)).join(', '));
      }
      const px = Math.round(2 * s.r * (s.r > 60 ? LARGE_DENSITY : SMALL_DENSITY));
      write(path.join(out, 'ambient', s.name + '.svg'), sc.svg([-s.r, -s.r, 2 * s.r, 2 * s.r], px, px));
    }
  }
  // The duck swims in the Sewers and falls through the Portal Zone's holes: one drawing.
  process.stdout.write('realm_art: ' + REALMS.length + ' realms, ' + seen.size + ' sprites -> ' + out + '\n');
}

if (require.main === module) {
  if (process.argv.length < 3) { process.stderr.write('usage: node realm_art.js <out-dir>\n'); process.exit(2); }
  main(process.argv[2]);
}
module.exports = { REALMS, main };
