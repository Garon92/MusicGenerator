import createGenerator from './generator.js?v=123a';

// No shared memory, server-side render, or dependence on foreground tab timers.
// A small queue in the worklet provides backpressure, even in a hidden tab.
const engine = createGenerator({
  locateFile: name => new URL(name + '?v=123a', import.meta.url).href,
});
const chunk = 4096;
let api, port, rate, plan, active;

function fail(id, error) {
  if (id !== plan?.id && plan) return;
  console.error(error);
  api?._mg_cancel();
  plan?.abort.abort();
  active = plan = null;
  postMessage({type: 'error', id});
}

function prepare({id, seed, mix, bar}) {
  const score = api.ccall('mg_plan', 'string', ['number', 'string'], [seed, mix.flat().join(' ')]);
  if (!score) throw new Error('Empty score');
  const [title, banks, ...rows] = score.trimEnd().split('\n');
  let duration = 0;
  const bars = rows.map(row => {
    const [section, bpm, seconds, chord] = row.split(' ');
    const start = duration;
    duration += +seconds;
    return {start, section, bpm: Math.round(+bpm), chord};
  });
  const pending = new Map();
  for (const token of banks.split(' ').filter(Boolean)) {
    const [name, first] = token.split(':');
    if (!api.ccall('mg_cached', 'number', ['string'], [name])) pending.set(name, +first);
  }
  bar = Math.min(bar, bars.length - 1);
  postMessage({type: 'score', id, title, bars, duration, bar});
  return {id, pending, bars, duration, bar, decoding: Promise.resolve(), start: bars[bar].start, abort: new AbortController()};
}

// Only one Vorbis stream at a time. Yield between slices so a long piano
// sample cannot block the output or delay a new selection. Unlike timers,
// a MessageChannel also works at normal speed in background tabs.
const jobs = new MessageChannel();
const resume = [];
jobs.port1.onmessage = () => resume.shift()();
function giveWay() {
  return new Promise(resolve => {
    resume.push(resolve);
    jobs.port2.postMessage(null);
  });
}

async function decode(song, name, data) {
  if (song !== plan) return;
  const ptr = api._mg_buffer(data.length);
  api.HEAPU8.set(data, ptr);
  if (!api.ccall('mg_begin', 'number', ['string'], [name])) throw new Error('Bad instrument ' + name);
  while (song === plan) {
    const until = performance.now() + 14;
    do {
      const status = api._mg_step();
      if (status < 0) throw new Error('Failed to decode ' + name);
      if (status > 0) {
        song.pending.delete(name);
        if (active === song) fill();
        return;
      }
    } while (performance.now() < until);
    await giveWay();
  }
}

async function load(song, name) {
  const url = new URL('bank/' + name + '.mgi?v=123', import.meta.url);
  const response = await fetch(url, {signal: song.abort.signal});
  if (!response.ok) throw new Error(name + ' HTTP ' + response.status);
  const data = new Uint8Array(await response.arrayBuffer());
  if (song !== plan) return;
  song.decoding = song.decoding.then(() => decode(song, name, data));
  return song.decoding;
}

async function play(song) {
  if (song.loading) return;
  song.loading = true;
  const now = [], later = [];
  for (const [name, first] of song.pending) (first <= song.bar ? now : later).push(name);
  if (now.length) {
    postMessage({type: 'loading', id: song.id});
    await Promise.all(now.map(name => load(song, name)));
  }
  if (song !== plan) return;
  api._mg_start(rate, song.bar);
  active = song;
  song.frame = Math.round(song.start * rate);
  song.end = Math.round(song.duration * rate);
  song.blocks = 0;
  fill();
  later.sort((a,b) => song.pending.get(a) - song.pending.get(b));
  for (const name of later) {
    if (song !== plan) return;
    await load(song, name);
  }
}

function fill() {
  const s = active;
  while (s && s.blocks < 9 && s.frame < s.end) {
    // The engine looks ahead by 420 ms. If a slow connection delays a later
    // instrument, buffer at its entrance instead of silently omitting a part.
    for (const bar of s.pending.values()) {
      if (s.frame + chunk >= (s.bars[bar].start - .48) * rate) return;
    }
    const count = Math.min(chunk, s.end - s.frame);
    const ptr = api._mg_audio(count) / 4;
    const pcm = api.HEAPF32.slice(ptr, ptr + 2 * count);
    s.frame += count;
    s.blocks++;
    port.postMessage({id: s.id, pcm, frame: s.frame, end: s.end}, [pcm.buffer]);
  }
}

self.onmessage = async ({data}) => {
  try {
    api = await engine;
    if (data.type === 'connect') {
      port = data.port;
      rate = data.rate;
      port.onmessage = ({data: id}) => {
        if (active?.id !== id) return;
        active.blocks--;
        try { fill(); } catch (error) { fail(id, error); }
      };
    } else if (data.type === 'plan') {
      plan?.abort.abort();
      api._mg_cancel();
      plan = null;
      if (!data.run) active = null;
      plan = prepare(data);
      if (data.run) await play(plan);
    } else if (data.type === 'play' && data.id === plan?.id) {
      await play(plan);
    }
  } catch (error) {
    if (error.name !== 'AbortError') fail(data.id, error);
  }
};
