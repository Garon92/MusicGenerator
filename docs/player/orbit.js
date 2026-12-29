// Draw in a 400-unit square. Leave the middle clear for the accessible HTML labels.
const points = Array.from({ length: 192 }, (_, i) => {
  const a = i * Math.PI / 96;
  return { a, x: Math.cos(a), y: Math.sin(a) };
});

const split = hex => [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16));
const join = rgb => 'rgb(' + rgb.map(Math.round).join(',') + ')';

// The same colour a little further round the circle.
function turn(rgb, degrees) {
  const max = Math.max(...rgb), min = Math.min(...rgb), span = max - min || 1;
  const [r, g, b] = rgb;
  const hue = max === r ? (g - b) / span : max === g ? 2 + (b - r) / span : 4 + (r - g) / span;
  const at = n => {
    const k = ((n + hue + degrees / 60) % 6 + 6) % 6;
    return max - span * Math.max(0, Math.min(1, Math.min(k, 4 - k)));
  };
  return [at(5), at(3), at(1)];
}

// Every genre lights an arc as long as its share of the mix.
function arcs(mix) {
  if (!mix.length) return [[0, [66, 68, 86]], [.5, [40, 42, 56]], [1, [66, 68, 86]]];
  const stops = [];
  let from = 0;
  for (const {color, share} of mix) {
    const rgb = split(color), wide = mix.length === 1 ? 34 : 16;
    for (const [at, degrees] of [[.18, -wide], [.5, 0], [.82, wide]]) stops.push([from + share * at, turn(rgb, degrees)]);
    from += share;
  }
  // Mixing two far colours goes grey. Brighten the point where they meet.
  const last = stops.at(-1)[1], first = stops[0][1];
  const seam = (x, y) => {
    const middle = x.map((v, i) => (v + y[i]) / 2), top = Math.max(...middle);
    return middle.map(v => v * 235 / top);
  };
  const out = [[0, seam(last, first)]];
  stops.forEach((stop, i) => {
    out.push(stop);
    if (i % 3 === 2 && i + 1 < stops.length) out.push([(stop[0] + stops[i + 1][0]) / 2, seam(stop[1], stops[i + 1][1])]);
  });
  return [...out, [1, out[0][1]]];
}

export function orbit(canvas) {
  const ctx = canvas.getContext('2d');
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  const glow = document.createElement('canvas');
  glow.width = glow.height = 256;
  const halo = glow.getContext('2d');
  const wave = points.map(() => ({}));
  let ink, palette, analyser, bins, timer, size;
  let bass = 0, mid = 0, high = 0, phase = 0;
  let visible = true, lit = 1;

  function colors(mix) {
    const key = mix.map(({color, share}) => color + share).join();
    if (palette === key) return;
    palette = key;
    lit = mix.length ? 1 : .55;
    ink = ctx.createConicGradient(-Math.PI / 2, 0, 0);
    for (const [stop, rgb] of arcs(mix)) ink.addColorStop(stop, join(rgb));

    // Bake the broad glow once per mix instead of blurring every moving stroke.
    halo.setTransform(0.64, 0, 0, 0.64, 128, 128);
    halo.clearRect(-200, -200, 400, 400);
    halo.fillStyle = ink;
    halo.fillRect(-200, -200, 400, 400);
    const fade = halo.createRadialGradient(0, 0, 0, 0, 0, 200);
    for (const [stop, opacity] of [
      [0, 0], [0.48, 0.025], [0.64, 0.083], [0.78, 0.32], [0.88, 0.12], [1, 0],
    ]) fade.addColorStop(stop, 'rgba(0,0,0,' + opacity * lit + ')');
    halo.globalCompositeOperation = 'destination-in';
    halo.fillStyle = fade;
    halo.fillRect(-200, -200, 400, 400);
    halo.globalCompositeOperation = 'source-over';
    if (size) draw();
  }

  function draw() {
    ctx.clearRect(-200, -200, 400, 400);
    ctx.drawImage(glow, -200, -200, 400, 400);
    ctx.globalCompositeOperation = 'lighter';
    ctx.strokeStyle = ink;
    for (let layer = 0; layer < 2; layer++) {
      // The bass moves the whole ribbon. Higher frequencies open its fine strands.
      const t = layer ? -phase * 0.73 + 2 : phase;
      for (let i = 0; i < points.length; i++) {
        const { a } = points[i];
        const p = wave[i];
        p.center = bass * 4 + 5 * Math.sin(2 * a + t * 0.7)
          + (8 + 4 * bass) * Math.sin(3 * a - t)
          + (5 + 2 * mid) * Math.cos((5 + layer) * a + t * 1.4);
        p.span = (14 + 3 * mid) * Math.cos(3 * a + t * 0.75)
          + (4 + 3 * high) * Math.sin(7 * a - t);
        p.bend = 6 * Math.sin(4 * a + t) + 2 * Math.cos(9 * a - t);
      }

      const count = size < 300 ? 6 : 9;
      for (let strand = -count; strand <= count; strand++) {
        const u = strand / count;
        ctx.beginPath();
        for (let i = 0; i < points.length; i++) {
          const p = wave[i];
          // Softly limit the largest peaks to keep both the text and edges clear.
          const offset = p.center + u * p.span + u * u * p.bend;
          const radius = 155 + offset / Math.sqrt(1 + offset * offset / 1800);
          ctx.lineTo(points[i].x * radius, points[i].y * radius);
        }
        ctx.closePath();
        ctx.lineWidth = strand ? Math.max(0.9, 255 / size) : 1.9;
        ctx.globalAlpha = lit * (strand ? (layer ? 0.24 : 0.35) : (layer ? 0.55 : 0.85));
        ctx.stroke();
      }
    }
    ctx.globalAlpha = 1;
    ctx.globalCompositeOperation = 'source-over';
  }

  function band(from, to, previous) {
    const hz = analyser.context.sampleRate / analyser.fftSize;
    const start = Math.floor(from / hz);
    const end = Math.min(bins.length, Math.ceil(to / hz));
    let sum = 0;
    for (let i = start; i < end; i++) sum += bins[i] * bins[i];
    const level = sum / (Math.max(1, end - start) * 255 * 255);
    return previous + (level - previous) * (level > previous ? 0.72 : 0.25);
  }

  function frame() {
    analyser.getByteFrequencyData(bins);
    bass = band(24, 180, bass);
    mid = band(180, 2400, mid);
    high = band(2400, 12000, high);
    phase += 0.025 + bass * 0.04 + mid * 0.02;
    draw();
  }

  function schedule() {
    clearInterval(timer);
    if (analyser && visible && !document.hidden && !reduced.matches) {
      timer = setInterval(frame, 50);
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

  colors([]);
  resize();
  new ResizeObserver(resize).observe(canvas);
  new IntersectionObserver(([entry]) => {
    visible = entry.isIntersecting;
    schedule();
  }).observe(canvas);
  document.addEventListener('visibilitychange', schedule);
  reduced.addEventListener('change', schedule);

  return {
    colors,
    play(node) {
      if (analyser === node && bins.length === node.frequencyBinCount) return;
      analyser = node;
      bins = new Uint8Array(node.frequencyBinCount);
      schedule();
    },
    pause() {
      analyser = null;
      schedule();
    },
  };
}
