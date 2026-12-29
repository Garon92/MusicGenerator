// The shape of the piece along its time line: quiet intro, verses, high choruses, in the colour of whoever plays there.
// Android draws the same (ui/Wave.kt).
const step = 5, stick = 3;

export function wave(canvas) {
  const ctx = canvas.getContext('2d');
  let bars = [], duration = 1, now = 0, colors = [['#8a8ca3', 1]];
  let levels = [], tints = [], width = 0, height = 0, ratio = 1, ink;

  /** The same height as in the song map: intensity of the section and density of the notes. */
  function shape() {
    const count = Math.max(1, Math.floor((width + step - stick) / step));
    const top = Math.max(.01, ...bars.map(bar => bar.activity));
    const high = bars.map(({energy, activity}) => .06 + .5 * energy + .44 * Math.sqrt(activity / top));
    let i = 0;
    tints = [];
    levels = Array.from({length: count}, (_, k) => {
      if (!bars.length) return .06;
      const from = duration * k / count, to = duration * (k + 1) / count;
      let sum = 0;
      while (i + 1 < bars.length && bars[i + 1].start <= from) i++;
      for (let j = i; j < bars.length && bars[j].start < to; j++) {
        const end = bars[j + 1]?.start ?? duration;
        sum += high[j] * (Math.min(end, to) - Math.max(bars[j].start, from));
        // Where both play their sticks take turns.
        if (bars[j].start <= (from + to) / 2) tints[k] = bars[j].colors?.[k % bars[j].colors.length];
      }
      // A little grain, so that equal bars do not look like a fence.
      return sum / (to - from) * (.8 + .2 * Math.abs(Math.sin(k * 12.9898 + duration)));
    });
  }

  function paint() {
    ink = ctx.createLinearGradient(0, 0, width, 0);
    let from = 0;
    for (const [color, share] of colors) {
      ink.addColorStop(Math.min(1, from + share * .3), color);
      ink.addColorStop(Math.min(1, from + share * .7), color);
      from += share;
    }
  }

  function draw() {
    if (!width) return;
    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
    ctx.clearRect(0, 0, width, height);
    const at = now / duration * levels.length;
    levels.forEach((level, k) => {
      const tall = Math.max(stick, level * height);
      ctx.fillStyle = tints[k] ?? ink;
      ctx.globalAlpha = !bars.length ? .2 : k < Math.floor(at) ? 1 : tints[k] ? .42 : .3;
      ctx.beginPath();
      ctx.roundRect(k * step, (height - tall) / 2, stick, tall, stick / 2);
      ctx.fill();
    });
    ctx.globalAlpha = 1;
  }

  new ResizeObserver(() => {
    ratio = Math.min(devicePixelRatio, 3);
    width = canvas.clientWidth;
    height = canvas.clientHeight;
    canvas.width = Math.round(width * ratio);
    canvas.height = Math.round(height * ratio);
    shape();
    paint();
    draw();
  }).observe(canvas);

  return {
    /** bars: {start, energy, activity, colors}. Without colors of its own a bar takes them from the mix, from left to right. */
    score(next, length) {
      bars = next;
      duration = length || 1;
      now = 0;
      shape();
      draw();
    },
    /** Colours of the genres with their shares, the same order as in the mix. */
    colors(next) {
      colors = next.length ? next : [['#8a8ca3', 1]];
      paint();
      draw();
    },
    at(time) {
      const old = Math.floor(now / duration * levels.length);
      now = time;
      if (Math.floor(now / duration * levels.length) !== old) draw();
    },
  };
}
