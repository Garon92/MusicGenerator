// The ring around the chosen genres. Each of them has an arc and every note plucks the arc of the genre that plays it:
// a tune runs along it from low to high, chords and the bass bend it, a snare shakes it and a kick makes the whole ring
// jump. The wave of a pluck runs both ways like on a string. Note by note the ring, its glow and its light go over to
// the colour of whoever is just being heard.
// Drawn in a square of 400 units. The middle stays clear for the names. The app draws the same (Ribbon in Neon.kt).
const points = Array.from({length: 192}, (_, i) => {
  const a = i * Math.PI / 96;
  return {a, x: Math.cos(a), y: Math.sin(a), center: 0, span: 0, bend: 0};
});
const circle = 2 * Math.PI, each = 6;     // strands on either side of the main one
const all = 3;                            // instead of a player: the whole ring

// What a note does to the string. push: how far, wide: in radians, life: seconds, run: radians a second along the string,
// heat: how much of the ring it claims, flash: how bright its arc gets, from and to: where on the arc it falls for the
// lowest and the highest key, spark: how bright a light it leaves.
const kinds = [
  {push: 0, wide: .5, life: .14, run: 0, heat: .4, flash: .7, keys: [30, 60], from: .5, to: .5, spark: 0},            // kick
  {push: 10, wide: .42, life: .13, run: 0, heat: .38, flash: .65, keys: [30, 60], from: .62, to: .62, spark: .4},     // snare
  {push: 5, wide: .08, life: .09, run: .5, heat: .04, flash: .16, keys: [36, 84], from: .1, to: .9, spark: .3},       // hats, cymbals, percussion
  {push: -26, wide: .4, life: .26, run: .7, heat: .3, flash: .4, keys: [28, 55], from: .1, to: .42, spark: .25},      // bass
  {push: 24, wide: .27, life: .3, run: 1, heat: .32, flash: .5, keys: [45, 82], from: .22, to: .78, spark: .5},       // chords
  {push: 58, wide: .2, life: .4, run: 1.5, heat: 1.1, flash: 1, keys: [54, 88], from: .07, to: .93, spark: 1},        // tune
];

const split = hex => [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16));
const paint = (rgb, light = 1) => `rgba(${rgb.map(Math.round).join()},${Math.min(1, light).toFixed(3)})`;
const blend = (a, b, t) => a.map((x, i) => x + (b[i] - x) * t);
const white = [255, 255, 255], quiet = [66, 68, 86], quieter = [40, 42, 56];

const hueOf = ([r, g, b]) => {
  const max = Math.max(r, g, b), span = max - Math.min(r, g, b) || 1;
  return max === r ? (g - b) / span : max === g ? 2 + (b - r) / span : 4 + (r - g) / span;
};
// The same colour a little further round the circle.
function turn(rgb, degrees) {
  const max = Math.max(...rgb), min = Math.min(...rgb), span = max - min || 1, hue = hueOf(rgb);
  const at = n => {
    const k = ((n + hue + degrees / 60) % 6 + 6) % 6;
    return max - span * Math.max(0, Math.min(1, Math.min(k, 4 - k)));
  };
  return [at(5), at(3), at(1)];
}

/** Colours of those who play together. Genres of one family could not be told apart, so everybody moves away from those
 * before him, as little as it takes: a little round the circle, a little paler. */
export function apart(colors) {
  const chosen = [];
  for (const color of colors) {
    let best, most = -Infinity;
    for (const degrees of [0, 25, -25, 50, -50]) for (const pale of [0, .22, .44]) {
      const rgb = blend(turn(split(color), degrees), white, pale);
      const far = Math.min(150, ...chosen.map(other => Math.hypot(...other.map((x, i) => x - rgb[i]))));
      const worth = far - .5 * Math.abs(degrees) - 50 * pale;
      if (worth > most) most = worth, best = rgb;
    }
    chosen.push(best);
  }
  return chosen.map(rgb => '#' + rgb.map(x => Math.round(x).toString(16).padStart(2, '0')).join(''));
}

export function orbit(canvas) {
  const ctx = canvas.getContext('2d');
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  let arcs = [], notes = [], heat = [0, 0, 0], flash = [0, 0, 0], reign = [1, 0, 0], jump = 0, stir = 0, phase = 0;
  let signs = [], together = 0, heard, bars = [], at = 0, last = null, drawn = 0, size, visible = true, running = 0;

  /** entries: {color, share} from the top clockwise. players: where in the list those are who play, in the order of the
   * numbers that the notes carry. Without them nobody can say who plays what, and every note goes round the whole ring. */
  function mix(entries, players = []) {
    const old = arcs, count = players.length;
    arcs = entries.map(({color, share}, i) => ({
      rgb: split(color), share, who: count ? players.indexOf(i) : all, from: 0, size: share, light: old[i]?.light ?? .5,
    }));
    if (count !== together) reign = reign.map((_, who) => who < count ? 1 / count : 0);
    together = count;
    settle(1);
    if (size && !running) draw();
  }
  const arcOf = who => arcs.find(arc => arc.who === who) ?? {from: 0, size: 1, rgb: arcs[0]?.rgb ?? quiet, whole: true};

  /** Arcs grow and shrink with whoever is heard, but everybody keeps a piece. */
  function settle(ease) {
    const wide = arcs.map(({share, who}) => who === all ? share : who < 0 ? share * .4 : share * .5 + .5 * reign[who]);
    const sum = wide.reduce((a, b) => a + b, 0) || 1;
    let from = 0;
    arcs.forEach((arc, i) => {
      arc.size += (wide[i] / sum - arc.size) * ease;
      const [warm, lit] = arc.who === all ? [Math.max(...heat), Math.max(...flash)] : arc.who < 0 ? [0, 0] : [heat[arc.who], flash[arc.who]];
      arc.light = arc.who < 0 ? .16 : .3 + .22 * Math.min(1, warm) + .48 * lit;
    });
    const real = arcs.reduce((a, arc) => a + arc.size, 0) || 1;
    for (const arc of arcs) { arc.size /= real; arc.from = from; from += arc.size; }
  }

  function strike(kind, who, key, strength, age) {
    const {keys: [low, high], from, to, heat: claim, flash: lit} = kinds[kind];
    heat[who] = Math.min(1.25, heat[who] + claim * strength);
    flash[who] = Math.max(flash[who], lit * (.35 + .65 * strength));
    if (kind === 0) jump = Math.max(jump, strength);
    if (kind === 5) jump = Math.max(jump, .4 * strength);
    const place = Math.max(0, Math.min(1, (key - low) / (high - low)));
    notes.push({kind, who, at: from + (to - from) * place, strength, age});
    if (notes.length > 26) notes.shift();
  }

  /** Everything that has sounded since the last frame. */
  function listen(now) {
    if (last === null || now < last - .06 || now > last + .4) {
      last = now;
      at = 0;
    }
    while (at + 1 < bars.length && bars[at + 1].start <= last) at++;
    for (let i = at; i < bars.length && bars[i].start - .1 <= now; i++) {
      const {start, notes: written} = bars[i], length = (bars[i + 1]?.start ?? start + 2) - start;
      for (const {at: beat, kind, who, key, strength} of written()) {
        const time = start + beat * length;
        if (time > last && time <= now) strike(kind, who, key, strength, now - time);
      }
    }
    last = now;
  }

  function step(time) {
    const rest = Math.max(.001, Math.min(.1, (time - drawn) / 1000));
    drawn = time;
    const now = heard?.();
    if (now != null) listen(now);
    heat = heat.map(x => x * Math.exp(-rest / .22));
    flash = flash.map(x => x * Math.exp(-rest / .15));
    jump *= Math.exp(-rest / .12);
    for (const note of notes) note.age += rest;
    notes = notes.filter(note => note.age < 5 * kinds[note.kind].life);
    const loud = heat.map(x => x * x), sum = Math.min(1, heat.reduce((a, b) => a + b)), power = loud.reduce((a, b) => a + b);
    if (sum > .08) reign = reign.map((part, who) => part + (loud[who] / power - part) * (1 - Math.exp(-rest / .09)));
    stir += (sum - stir) * (1 - Math.exp(-rest / .1));
    phase += rest * (.4 + 1.1 * sum);
    settle(1 - Math.exp(-rest / .07));
  }

  // Colours go round in the order of the mix, a little warmer at one end of every arc. Mixing two far colours goes grey,
  // so the point where they meet is brightened.
  function ink() {
    const brush = ctx.createConicGradient(-Math.PI / 2, 0, 0);
    if (!arcs.length) {
      for (const [stop, rgb] of [[0, quiet], [.5, quieter], [1, quiet]]) brush.addColorStop(stop, paint(rgb, .55));
      return brush;
    }
    const wide = arcs.length === 1 ? 34 : 14, stops = [];
    for (const {rgb, from, size: length, light} of arcs) {
      for (const [place, degrees] of [[.2, -wide], [.5, 0], [.8, wide]]) stops.push([from + length * place, turn(rgb, degrees), light]);
    }
    const seam = (x, y) => {
      const middle = blend(x[1], y[1], .5);
      return [middle.map(v => v * 235 / Math.max(...middle)), (x[2] + y[2]) / 2];
    };
    const ends = seam(stops.at(-1), stops[0]);
    brush.addColorStop(0, paint(...ends));
    stops.forEach(([stop, rgb, light], i) => {
      brush.addColorStop(stop, paint(rgb, light));
      if (i % 3 === 2 && i + 1 < stops.length) brush.addColorStop((stop + stops[i + 1][0]) / 2, paint(...seam(stops[i], stops[i + 1])));
    });
    brush.addColorStop(1, paint(...ends));
    return brush;
  }

  // The broad glow and the light of a note are baked once per colour instead of blurring anything that moves.
  function lamp(rgb, ring) {
    const image = document.createElement('canvas');
    image.width = image.height = ring ? 256 : 96;
    const c = image.getContext('2d'), r = image.width / 2, fade = c.createRadialGradient(r, r, 0, r, r, r);
    const falls = ring ? [[0, 0], [.48, .03], [.64, .1], [.78, .36], [.88, .13], [1, 0]] : [[0, 1], [.14, .75], [.35, .26], [.7, .06], [1, 0]];
    for (const [stop, light] of falls) fade.addColorStop(stop, paint(ring || stop > .2 ? rgb : blend(rgb, white, .75), light));
    c.fillStyle = fade;
    c.fillRect(0, 0, 2 * r, 2 * r);
    return image;
  }
  const halo = arc => arc.halo ??= lamp(arc.rgb, true);
  const lights = new Map();
  function light(rgb) {
    const key = rgb.map(Math.round).join();
    if (!lights.has(key)) {
      if (lights.size > 24) lights.clear();
      lights.set(key, lamp(rgb, false));
    }
    return lights.get(key);
  }

  function draw() {
    ctx.clearRect(-200, -200, 400, 400);
    ctx.globalCompositeOperation = 'lighter';
    for (const arc of arcs) {
      if (arc.who < 0) continue;
      ctx.globalAlpha = Math.min(1, arc.light * (arc.who === all ? 1 / arcs.length : .15 + .85 * reign[arc.who]));
      ctx.drawImage(halo(arc), -200, -200, 400, 400);
    }
    const brush = ink(), grown = 1 + .055 * jump, open = .75 + .95 * stir, sway = .8 + .5 * stir, bold = 1 + .7 * Math.max(...flash);
    ctx.strokeStyle = brush;
    const bent = notes.map(note => {
      const {push, wide, life, run} = kinds[note.kind], arc = arcOf(note.who);
      const fade = Math.exp(-note.age / life) * Math.min(1, .5 + note.age / .03);
      return {
        ...note, wide, arc, fade, a: circle * (arc.from + arc.size * note.at) - Math.PI / 2, gone: run * note.age,
        far: push * note.strength * fade * Math.cos(circle * 3.4 * note.age), open: .03 * Math.abs(push) * note.strength * fade,
      };
    });
    for (let layer = 0; layer < 2; layer++) {
      const t = layer ? -phase * .73 + 2 : phase;
      for (const p of points) {
        const {a} = p;
        p.center = sway * (4 * Math.sin(2 * a + t * .7) + 6 * Math.sin(3 * a - t) + 4 * Math.cos((5 + layer) * a + t * 1.4));
        p.span = open * (11 * Math.cos(3 * a + t * .75) + 3 * Math.sin(7 * a - t));
        p.bend = open * (5 * Math.sin(4 * a + t) + 2 * Math.cos(9 * a - t));
        for (const note of bent) {
          let d = Math.abs(a - note.a) % circle;
          d = Math.min(d, circle - d);
          // The pluck parts into two waves, one runs left and the other one right.
          const one = (d - note.gone) / note.wide, two = (d + note.gone) / note.wide;
          if (one > 2.6) continue;
          const near = (Math.exp(-one * one) + Math.exp(-two * two)) / 2;
          p.center += note.far * near;
          p.span *= 1 + note.open * near;
        }
      }
      for (let strand = -each; strand <= each; strand++) {
        const u = strand / each;
        ctx.beginPath();
        for (const p of points) {
          // Softly limit the largest peaks to keep both the names and the edges clear.
          const offset = p.center + u * p.span + u * u * p.bend;
          const radius = grown * (150 + offset / Math.sqrt(1 + offset * offset / (offset > 0 ? 2300 : 1500)));
          ctx.lineTo(p.x * radius, p.y * radius);
        }
        ctx.closePath();
        ctx.lineWidth = bold * (strand ? Math.max(.95, 265 / size) : 2);
        ctx.globalAlpha = strand ? (layer ? .3 : .42) : (layer ? .6 : .95);
        ctx.stroke();
      }
    }
    for (const {kind, a, arc, fade, far, strength} of bent) {
      const bright = kinds[kind].spark * strength * fade;
      if (bright < .03) continue;
      const near = grown * (150 + far * .6), wide = 40 + 90 * kinds[kind].spark * strength;
      ctx.globalAlpha = Math.min(1, bright * 1.15);
      ctx.drawImage(light(arc.whole ? arcs[Math.floor(arcs.length * (a / circle + .25))]?.rgb ?? quiet : arc.rgb),
        Math.cos(a) * near - wide / 2, Math.sin(a) * near - wide / 2, wide, wide);
    }
    ctx.globalAlpha = 1;
    ctx.globalCompositeOperation = 'source-over';
  }

  function frame(time) {
    // The last notes ring out in a pause as well.
    running = heard || notes.length || stir > .02 ? requestAnimationFrame(frame) : 0;
    if (time - drawn < 30) return;       // thirty a second are enough and spare the battery
    step(time);
    draw();
    // The signs of those who play move with their own notes.
    signs.forEach((sign, i) => { sign.style.scale = (1 + .16 * flash[i]).toFixed(3); });
  }
  function schedule() {
    cancelAnimationFrame(running);
    running = 0;
    if ((heard || notes.length) && visible && !document.hidden && !reduced.matches) {
      drawn = performance.now();
      running = requestAnimationFrame(frame);
    }
  }
  function resize() {
    const next = Math.round(canvas.clientWidth * Math.min(devicePixelRatio, 2));
    if (!next || next === size) return;
    size = next;
    canvas.width = canvas.height = size;
    ctx.setTransform(size / 400, 0, 0, size / 400, size / 2, size / 2);
    draw();
  }

  resize();
  new ResizeObserver(resize).observe(canvas);
  new IntersectionObserver(([entry]) => {
    visible = entry.isIntersecting;
    schedule();
  }).observe(canvas);
  document.addEventListener('visibilitychange', schedule);
  reduced.addEventListener('change', schedule);

  return {
    mix,
    /** The signs in the middle of the ring, in the order of the numbers that the notes carry. */
    dancers(next) { signs = next; },
    /** bars: {start, notes()} of the song that is going to be heard. */
    score(next) {
      bars = next;
      last = null;
    },
    /** heard() tells which second of the song is leaving the speaker. */
    play(clock) {
      if (heard === clock) return;
      heard = clock;
      last = null;
      schedule();
    },
    pause() {
      heard = null;
      schedule();
    },
  };
}

const digits = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_';
/** The notes of one bar as the engine writes them: five characters each. */
export function strokes(text) {
  const list = [], digit = i => digits.indexOf(text[i]);
  for (let i = 0; i + 4 < text.length; i += 5) {
    const what = digit(i + 2);
    list.push({at: (digit(i) * 64 + digit(i + 1)) / 4095, kind: what % 8, who: what >> 3, key: 24 + digit(i + 3), strength: digit(i + 4) / 63});
  }
  return list;
}
