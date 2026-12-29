// Node 24, after tools/web/build.sh: node tools/web/smoke.mjs [seed]
import assert from 'node:assert/strict';
import { readFile, stat } from 'node:fs/promises';
import { circles, families, styles } from '../../docs/player/catalog.js';
import { signs } from '../../docs/player/signs.js';
import create from '../../docs/player/generator.js';

const seed = Number(process.argv[2] ?? 1234567);
assert.ok(Number.isInteger(seed) && seed >= 1 && seed <= 0x7fffffff, 'Expected a seed in 1..2147483647');
const ids = new Set(styles.map(style => style.id));
assert.ok(styles.length === 150 && ids.size === 150, 'Expected 150 distinct styles');
assert.deepEqual(Object.keys(signs).sort(), [...ids].sort(), 'Every style needs its own sign');
assert.equal(new Set(styles.map(style => style.color)).size, 150, 'Two styles share a colour');
assert.deepEqual(families.map(f => f.name), [...new Set(styles.map(s => s.family))], 'Families in another order');
assert.deepEqual([...new Set(circles.flat())].sort(), [...ids].sort(), 'The dice never picks some style');
const mixes = [
  'piano 60 pop 40',
  'synthwave 60 techno 40',
  'dnb 65 jungle 35',
  'rock 50 orchestra 50',
  'jazz 40 bossa 35 samba 25',
  'dub 30 reggae 30 hiphop 20 funk 20',
  'house 40 disco 20 soul 20 dancepop 10 synthpop 10',
];
for (const mix of mixes) {
  for (const id of mix.split(' ').filter((_, i) => i % 2 === 0)) assert.ok(ids.has(id), id);
}

const started = performance.now();
const player = new URL('../../docs/player/', import.meta.url);
const wasmBinary = await readFile(new URL('generator.wasm', player));
let m = await create({ wasmBinary });
const helper = await create({ wasmBinary });
// Finding a place can grow the memory. A view taken before the call is dead by then.
for (const file of ['worker.js', 'helper.js']) {
  const code = await readFile(new URL(file, player), 'utf8');
  assert.ok(!/HEAPU8\.set\([^;]*(ccall|_mg_)/.test(code), `${file} writes to a view older than its place`);
}
const banks = new Map();
const rate = 44100;
const frames = 4096;

function compose(mix) {
  return m.ccall('mg_plan', 'string', ['number', 'string'], [seed, mix]);
}

async function prepare(mix) {
  const plan = compose(mix);
  const [title, instruments, ...bars] = plan.trimEnd().split('\n');
  assert.ok(title && bars.length > 1, `Missing song or bars for ${mix}`);
  for (const bar of bars) {
    const [section, bpm, seconds, chord] = bar.split(/\s+/);
    assert.ok(section && +bpm > 0 && +seconds > 0 && chord, `Invalid bar for ${mix}: ${bar}`);
  }
  const names = [];
  for (const entry of instruments.split(/\s+/).filter(Boolean)) {
    const [, name, bar] = /^(\w+):(\d+)$/.exec(entry) ?? [];
    assert.ok(name && +bar < bars.length, `Invalid bank entry for ${mix}: ${entry}`);
    if (!banks.has(name)) banks.set(name, (await stat(new URL(`bank/${name}.mgi`, player))).size);
    names.push(name);
  }
  // Group songs by their largest banks to avoid repeatedly decoding the same instruments.
  const group = names.sort((a, b) => banks.get(b) - banks.get(a)).join(' ');
  return { mix, plan, names, group, bars: bars.length };
}

function put(module, buf) {
  const ptr = module._mg_buffer(buf.length);
  assert.ok(ptr, 'Cannot allocate a file');
  module.HEAPU8.set(buf, ptr);
}

// The way of worker.js: a helper decodes parts in any order, the player puts them together.
async function loadBanks(names) {
  for (const name of names) {
    if (m.ccall('mg_cached', 'number', ['string'], [name])) continue;
    const buf = await readFile(new URL(`bank/${name}.mgi`, player));
    put(m, buf);
    put(helper, buf);
    const length = m.ccall('mg_open', 'number', ['string'], [name]);
    const channels = helper._mg_part_open();
    assert.ok(length > 0 && channels > 0, `Cannot open ${name}`);
    const size = 1 << 20;
    for (let part = Math.ceil(length / size); part--;) {
      const from = part * size, count = Math.min(size, length - from);
      const at = helper._mg_part(from, count);
      assert.ok(at, `Cannot decode ${name} from ${from}`);
      const place = m.ccall('mg_place', 'number', ['string', 'number'], [name, from]);
      m.HEAPU8.set(helper.HEAPU8.subarray(at, at + count * channels * 2), place);
    }
    m.ccall('mg_close', null, ['string', 'number'], [name, 1]);
    assert.ok(m.ccall('mg_cached', 'number', ['string'], [name]), `${name} is not ready`);
  }
}

// One instrument in a single pass.
async function loadWhole(names) {
  for (const name of names) {
    put(m, await readFile(new URL(`bank/${name}.mgi`, player)));
    assert.ok(m.ccall('mg_begin', 'number', ['string'], [name]), `Cannot open ${name}`);
    let status;
    do { status = m._mg_step(); } while (status === 0);
    assert.ok(status > 0, `Cannot decode ${name}`);
  }
}

function render(bar) {
  m._mg_start(rate, bar);
  const blocks = [];
  let left = 0, right = 0, peak = 0;
  // Four blocks normally suffice. Allow up to five seconds for slow attacks and rests.
  while (blocks.length * frames < rate * 5) {
    const ptr = m._mg_audio(frames);
    assert.ok(ptr && ptr % 4 === 0 && ptr + frames * 8 <= m.HEAPU8.length, 'Invalid PCM buffer');
    const pcm = m.HEAPF32.subarray(ptr / 4, ptr / 4 + frames * 2);
    for (let i = 0; i < pcm.length; i += 2) {
      left += pcm[i] ** 2;
      right += pcm[i + 1] ** 2;
      peak = Math.max(peak, Math.abs(pcm[i]), Math.abs(pcm[i + 1]));
    }
    assert.ok(peak <= 1, `Invalid audio at bar ${bar}, peak ${peak}`);
    // The next render call can overwrite the output or grow the Wasm heap.
    blocks.push(Buffer.from(m.HEAPU8.subarray(ptr, ptr + pcm.byteLength)));
    if (blocks.length >= 4 && Math.min(left, right) > blocks.length * frames * 1e-8) {
      return Buffer.concat(blocks);
    }
  }
  assert.fail(`Silent channel at bar ${bar}`);
}

// Parts and a single pass must give the same samples.
for (const mix of ['piano 60 rock 40', 'jazz 100']) {
  const { names } = await prepare(mix);
  await loadBanks(names);
  const parts = render(8), usual = m;
  m = await create({ wasmBinary });
  compose(mix);
  await loadWhole(names);
  assert.ok(render(8).equals(parts), `Decoding in parts changed the sound of ${mix}`);
  m = usual;
}

const songs = [];
for (const mix of [...styles.map(style => `${style.id} 100`), ...mixes]) songs.push(await prepare(mix));
songs.sort((a, b) => a.group.localeCompare(b.group));
for (const { mix, plan, names, bars } of songs) {
  try {
    assert.ok(compose(mix) === plan, 'Repeating a seed changed the plan');
    await loadBanks(names);
    const intro = render(0);
    const middle = render(Math.floor(bars / 2));
    assert.ok(!middle.equals(intro), 'Seek returned the opening again');
    assert.ok(render(0).equals(intro), 'Replay changed the PCM');
  } catch (error) {
    throw new Error(`Web player failed for "${mix}" (seed ${seed})`, { cause: error });
  }
}
const time = ((performance.now() - started) / 1000).toFixed(1);
console.log(`Web player OK: ${styles.length} styles, ${mixes.length} mixes, ${banks.size} banks, seek and replay (seed ${seed}, ${time}s)`);
