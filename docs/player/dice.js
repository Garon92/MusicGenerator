import {circles, styles} from './catalog.js?v=1311';

// A small neon die. Android draws the same one in ui/Dice.kt.
const pips = {
  1: [[0, 0]],
  2: [[-.42, -.42], [.42, .42]],
  3: [[-.46, -.46], [0, 0], [.46, .46]],
  4: [[-.42, -.42], [.42, -.42], [-.42, .42], [.42, .42]],
  5: [[-.46, -.46], [.46, -.46], [0, 0], [-.46, .46], [.46, .46]],
  6: [[-.4, -.5], [-.4, 0], [-.4, .5], [.4, -.5], [.4, 0], [.4, .5]],
};
// Number, outward normal, the two edges and the turn that brings the face to the top.
const quarter = Math.SQRT1_2;
const faces = [
  [1, [0, 1, 0], [1, 0, 0], [0, 0, 1], [1, 0, 0, 0]],
  [6, [0, -1, 0], [1, 0, 0], [0, 0, -1], [0, 1, 0, 0]],
  [2, [0, 0, 1], [1, 0, 0], [0, -1, 0], [quarter, -quarter, 0, 0]],
  [5, [0, 0, -1], [-1, 0, 0], [0, -1, 0], [quarter, quarter, 0, 0]],
  [3, [1, 0, 0], [0, 0, -1], [0, -1, 0], [quarter, 0, 0, quarter]],
  [4, [-1, 0, 0], [0, 0, 1], [0, -1, 0], [quarter, 0, 0, -quarter]],
];
const neutral = ['#ff51ab', '#9d74ff', '#35dcff'];

const times = ([a, b, c, d], [w, x, y, z]) => [
  a * w - b * x - c * y - d * z, a * x + b * w + c * z - d * y,
  a * y - b * z + c * w + d * x, a * z + b * y - c * x + d * w,
];
const about = (x, y, z, angle) => {
  const s = Math.sin(angle / 2) / Math.hypot(x, y, z);
  return [Math.cos(angle / 2), x * s, y * s, z * s];
};
function turned([w, x, y, z], [a, b, c]) {
  const p = 2 * (y * c - z * b), q = 2 * (z * a - x * c), r = 2 * (x * b - y * a);
  return [a + w * p + y * r - z * q, b + w * q + z * p - x * r, c + w * r + x * q - y * p];
}
function between(a, b, t) {
  let dot = a.reduce((sum, v, i) => sum + v * b[i], 0);
  if (dot < 0) { b = b.map(v => -v); dot = -dot; }
  const angle = Math.acos(Math.min(1, dot));
  const [p, q] = angle < .001 ? [1 - t, t] : [Math.sin((1 - t) * angle) / Math.sin(angle), Math.sin(t * angle) / Math.sin(angle)];
  return a.map((v, i) => p * v + q * b[i]);
}
// We look at it from above and a little from the side.
const view = times(about(1, 0, 0, .62), about(0, 1, 0, -.7));
const rest = number => times(view, faces.find(face => face[0] === number)[4]);

export function dice(canvas) {
  const ctx = canvas.getContext('2d');
  const still = matchMedia('(prefers-reduced-motion: reduce)');
  let from = rest(3), to = from, colors = neutral, started = 0, frame, size;

  function draw(now = performance.now()) {
    const t = started ? Math.min(1, (now - started) / 820) : 1;
    const ease = 1 - (1 - t) ** 3;
    const pose = times(about(1, .35, .5, ease * Math.PI * 4), between(from, to, ease));
    const hop = t < .6 ? Math.sin(Math.PI * t / .6) : .2 * Math.sin(Math.PI * (t - .6) / .4);
    const scale = size * .232;
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, size, size);
    ctx.lineJoin = 'round';
    for (const [number, normal, side, down] of faces) {
      const n = turned(pose, normal);
      if (n[2] < .03) continue;
      const u = turned(pose, side), v = turned(pose, down);
      const color = colors[number === 1 || number === 6 ? 0 : number === 2 || number === 5 ? 1 : 2];
      ctx.setTransform(u[0] * scale, -u[1] * scale, v[0] * scale, -v[1] * scale,
        size / 2 + n[0] * scale, size * (.53 - .15 * hop) - n[1] * scale);
      ctx.beginPath();
      ctx.roundRect(-.93, -.93, 1.86, 1.86, .34);
      ctx.fillStyle = '#12121c';
      ctx.fill();
      ctx.fillStyle = ctx.strokeStyle = color;
      ctx.globalAlpha = .1 + .2 * Math.max(0, .75 * n[1] + .35 * n[2]);
      ctx.fill();
      for (const [width, alpha] of [[.42, .13], [.24, .32], [.115, 1]]) {
        ctx.globalAlpha = alpha;
        ctx.lineWidth = width;
        ctx.stroke();
      }
      for (const [x, y] of pips[number]) {
        for (const [radius, alpha, fill] of [[.3, .22, color], [.185, 1, '#fff']]) {
          ctx.globalAlpha = alpha;
          ctx.fillStyle = fill;
          ctx.beginPath();
          ctx.arc(x, y, radius, 0, 2 * Math.PI);
          ctx.fill();
        }
      }
      ctx.globalAlpha = 1;
    }
    if (t < 1) frame = requestAnimationFrame(draw);
    else started = 0;
  }
  function resize() {
    const next = Math.round(canvas.clientWidth * Math.min(devicePixelRatio, 3));
    if (!next || next === size) return;
    canvas.width = canvas.height = size = next;
    draw();
  }
  resize();
  new ResizeObserver(resize).observe(canvas);

  return {
    /** Shows as many pips as there are genres, in their colours. */
    roll(shades) {
      cancelAnimationFrame(frame);
      from = to;
      to = rest(shades.length);
      colors = neutral.map((_, i) => shades[i % shades.length]);
      started = still.matches ? 0 : performance.now();
      draw();
    },
  };
}

/** The same luck as on Android (model/Inspiration.kt): mostly good neighbours, now and then a bold pair. */
export function chance(now) {
  const any = list => list[Math.floor(Math.random() * list.length)];
  const all = styles.map(style => style.id);
  while (true) {
    const count = any([1, 1, 2, 2, 2, 2, 2, 2, 3, 3]);
    const pool = [...(any([0, 1, 1, 1]) ? any(circles) : all)];
    const picked = Array.from({length: count}, () => pool.splice(Math.floor(Math.random() * pool.length), 1)[0]);
    if (picked.length === now.length && picked.every(id => now.some(([key]) => key === id))) continue;
    const first = any([50, 60, 65, 70, 75]);
    const weights = [[100], [first, 100 - first], any([[50, 30, 20], [40, 35, 25], [60, 25, 15]])][count - 1];
    return picked.map((id, i) => [id, weights[i]]);
  }
}
