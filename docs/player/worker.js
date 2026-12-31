import createGenerator from './generator.js?v=1370';

// No shared memory, server-side render, or dependence on foreground tab timers.
// A small queue in the worklet provides backpressure, even in a hidden tab.
const wasm = new URL('generator.wasm?v=1370', import.meta.url);
const code = WebAssembly.compileStreaming(fetch(wasm))
  .catch(async () => WebAssembly.compile(await (await fetch(wasm)).arrayBuffer()));
const engine = code.then(module => createGenerator({
  instantiateWasm(imports, done) {
    WebAssembly.instantiate(module, imports).then(done);
    return {};
  },
}));
const chunk = 4096;
let api, port, rate, plan, active, ready;
let leaning = null, held = false, took = 0;   // shares newer than the plan, a finger on them, milliseconds for a plan
// Finding a place may grow the memory and detach the old view, so look at it only afterwards.
const write = (data, at) => api.HEAPU8.set(data, at);

function fail(id, error) {
  if (id !== plan?.id && plan) return;
  console.error(error);
  forget(new Map());
  active = plan = ready = null;
  postMessage({type: 'error', id});
}

// mixes: [[bar, mix], …], the shares can change on the way. Songs from before version 1.26 do not say their generation.
// seeds: of a new song, any of them will do. The one is taken whose words were heard the longest ago (lately).
function prepare({id, seed, seeds, lately, gen = 12, mixes, voices, bar, cue}) {
  const began = performance.now();
  if (seeds?.length > 1) {
    seed = api.ccall('mg_pick', 'number', ['string', 'string', 'string'], [mixes[0][1].flat().join(' '), seeds.join(' '), lately.flat().join(' ')]) >>> 0;
  }
  const score = api.ccall('mg_plan', 'string', ['number', 'number', 'string', 'number'],
    [seed, gen, mixes.map(([from, mix]) => [from, ...mix.flat()].join(' ')).join(';'), +voices]);
  if (!score) throw new Error('Empty score');
  took = performance.now() - began;
  const [title, cast, banks, said, ...rows] = score.split('\n').slice(0, -1);
  let duration = 0;
  const bars = rows.map(row => {
    const [section, bpm, seconds, chord, energy, activity, first, second, third, way, notes] = row.split(' ');
    const start = duration;
    duration += +seconds;
    return {start, beat: 60 / bpm, section, bpm: Math.round(+bpm), chord, energy: +energy, activity: +activity, notes,
      cast: second === '-' ? [] : [first, second, third].filter(id => id !== '-'), way};
  });
  const pending = new Map();
  for (const token of banks.split(' ').filter(Boolean)) {
    const [name, first] = token.split(':');
    if (!api.ccall('mg_cached', 'number', ['string'], [name])) pending.set(name, +first);
  }
  bar = Math.min(bar, bars.length - 1);
  const words = [...said.matchAll(/(\d+) (\d+)/g)].map(([, singer, block]) => [+singer, +block]);
  postMessage({type: 'score', id, seed, title, bars, duration, bar, words, voiced: cast.endsWith(' voice')});
  return {id, pending, bars, duration, bar, cue};
}

// Helpers decode parts of the instruments side by side, so that a new genre does
// not wait for a long piano. This worker meanwhile keeps the music going.
const helpers = [], tasks = [], instruments = new Map();
async function hire() {
  if (helpers.length) return;
  const count = Math.max(1, Math.min(4, (navigator.hardwareConcurrency || 3) - 2));
  const module = await code;
  for (let i = helpers.length; i < count; i++) {
    const worker = new Worker(new URL('helper.js?v=1370', import.meta.url), {type: 'module'});
    const helper = {worker, task: null, name: null};
    worker.postMessage({module});
    worker.onmessage = ({data}) => {
      const {job, from} = helper.task;
      helper.task = null;
      if (!data) job.reject(new Error('Failed to decode ' + job.name));
      else if (instruments.get(job.name) === job) {
        write(data, api.ccall('mg_place', 'number', ['string', 'number'], [job.name, from]));
        if (!--job.parts) {
          api.ccall('mg_close', null, ['string', 'number'], [job.name, 1]);
          job.resolve();
        }
      }
      work();
    };
    worker.onerror = event => { event.preventDefault(); helper.task?.job.reject(new Error(event.message)); };
    helpers.push(helper);
  }
}
function work() {
  for (const helper of helpers) {
    if (helper.task || !tasks.length) continue;
    const task = helper.task = tasks.shift();
    const {name, data} = task.job;
    helper.worker.postMessage({from: task.from, frames: task.frames, data: helper.name === name ? null : data});
    helper.name = name;
  }
}

const renewed = {vox_pops2: 130};      // banks that have changed since they were first published
async function open(job) {
  const response = await fetch(new URL('bank/' + job.name + '.mgi?v=' + (renewed[job.name] || 123), import.meta.url), {signal: job.abort.signal});
  if (!response.ok) throw new Error(job.name + ' HTTP ' + response.status);
  job.data = new Uint8Array(await response.arrayBuffer());
  await hire();
  if (instruments.get(job.name) !== job) return;
  write(job.data, api._mg_buffer(job.data.length));
  const length = api.ccall('mg_open', 'number', ['string'], [job.name]);
  if (!length) throw new Error('Bad instrument ' + job.name);
  const size = 1 << 21;
  job.parts = Math.ceil(length / size);
  for (let from = 0; from < length; from += size) tasks.push({job, from, frames: Math.min(size, length - from)});
  work();
}

// One request per instrument, even if several pieces ask for it in turn.
function load(name) {
  let job = instruments.get(name);
  if (!job) {
    job = {name, abort: new AbortController()};
    job.done = new Promise((resolve, reject) => { job.resolve = resolve; job.reject = reject; });
    instruments.set(name, job);
    const end = () => {
      if (instruments.get(name) === job) instruments.delete(name);
      job.data = null;
    };
    job.done.then(end, end);
    open(job).catch(job.reject);
  }
  return job.done;
}
// Drop what the new piece does not need.
function forget(needed) {
  for (const [name, job] of instruments) {
    if (needed.has(name)) continue;
    instruments.delete(name);
    job.abort.abort();
    job.reject(new DOMException('Another piece', 'AbortError'));
    api.ccall('mg_close', null, ['string', 'number'], [name, 0]);
    for (let i = tasks.length; i--;) if (tasks[i].job === job) tasks.splice(i, 1);
  }
}
async function fetchFor(song, name) {
  await load(name);
  song.pending.delete(name);
  if (active === song) fill();
}

async function play(song) {
  if (song.loading) return;
  song.loading = true;
  // A changed ratio goes on from the next bar, which may need one more instrument.
  const last = song.bar + (song.cue === 'bar' ? 1 : 0);
  const now = [], later = [];
  for (const [name, first] of song.pending) (first <= last ? now : later).push(name);
  if (now.length) {
    postMessage({type: 'loading', id: song.id});
    await Promise.all(now.map(name => fetchFor(song, name)));
  }
  if (song !== plan) return;
  ready = song;
  if (active) aim();
  fill();
  later.sort((a,b) => song.pending.get(a) - song.pending.get(b));
  for (const name of later) {
    if (song !== plan) return;
    await fetchFor(song, name);
  }
}

// Find the nearest beat of the playing piece at which the prepared one can take over.
// One block is just playing and the new engine needs a moment for its first one.
function aim() {
  const heard = (active.frame - (active.blocks - 2.5) * chunk) / rate;
  let i = 0;
  while (i + 1 < active.bars.length && active.bars[i + 1].start <= heard) i++;
  const bar = active.bars[i], end = active.bars[i + 1]?.start ?? active.duration;
  let cue = heard;
  if (ready.cue === 'bar') {
    cue = end;
    ready.bar = Math.min(i + 1, ready.bars.length - 1);
  } else if (ready.cue === 'beat') {
    const step = bar.beat > .55 ? bar.beat / 2 : bar.beat;
    cue = Math.min(end, bar.start + Math.ceil((heard - bar.start) / step) * step);
  }
  active.until = Math.min(active.end, Math.round(cue * rate));
}

// The prepared piece replaces the playing one, which has been rendered up to the cue.
function launch() {
  const song = ready;
  const cue = active?.until || 0;
  ready = null;
  api._mg_start(rate, song.bar);
  if (leaning) lean(leaning);
  active = song;
  song.frame = Math.round(song.bars[song.bar].start * rate);
  song.end = Math.round(song.duration * rate);
  song.at = cue;
  song.blocks = 0;
}

const lean = mix => api.ccall('mg_lean', null, ['string'], [mix.flat().join(' ')]);
// How many blocks wait for the speaker: enough to outlast a plan, which takes a phone longer than a computer. With a
// finger on the shares there are fewer, so that it is heard sooner.
const depth = () => Math.min(9, (held ? 4 : 6) + Math.ceil(took / 1000 * rate / chunk));

function fill() {
  if (ready && (!active || active.frame >= active.until)) launch();
  const s = active;
  while (s && s.blocks < depth() && s.frame < s.end) {
    // The engine looks ahead by 420 ms. If a slow connection delays a later
    // instrument, buffer at its entrance instead of silently omitting a part.
    // A piece on its way out never waits.
    if (s === plan) {
      for (const bar of s.pending.values()) {
        if (s.frame + chunk >= (s.bars[bar].start - .48) * rate) return;
      }
    }
    const count = Math.min(chunk, s.end - s.frame);
    const ptr = api._mg_audio(count) / 4;
    const pcm = api.HEAPF32.slice(ptr, ptr + 2 * count);
    s.frame += count;
    s.blocks++;
    port.postMessage({id: s.id, pcm, frame: s.frame, end: s.end, cue: s.at}, [pcm.buffer]);
    if (ready && s.frame >= s.until) return fill();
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
    } else if (data.type === 'lean') {
      held = data.held;
      if (!data.mix) return fill();
      leaning = data.mix;
      if (active) lean(leaning);
    } else if (data.type === 'plan') {
      plan = ready = leaning = null;
      if (!data.run) active = null;
      if (data.mixes.length) plan = prepare(data);
      forget(plan?.pending ?? new Map());
      if (!plan) return;
      if (data.run) await play(plan);
    } else if (data.type === 'play' && data.id === plan?.id) {
      await play(plan);
    }
  } catch (error) {
    if (error.name !== 'AbortError') fail(data.id, error);
  }
};
