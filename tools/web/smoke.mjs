// Node 24, after tools/web/build.sh: node tools/web/smoke.mjs [seed]
import assert from 'node:assert/strict';
import { readFile, stat } from 'node:fs/promises';
import { circles, families, styles } from '../../docs/player/catalog.js';
import { signs } from '../../docs/player/signs.js';
import { beatOf, castOf, overtaken, rotation } from '../../docs/player/cast.js';
import { drive, songs as repertoire } from '../../docs/player/songs.js';
import { apart, strokes } from '../../docs/player/orbit.js';
import create from '../../docs/player/generator.js';

const seed = Number(process.argv[2] ?? 1234567);
assert.ok(Number.isInteger(seed) && seed >= 1 && seed <= 0x7fffffff, 'Expected a seed in 1..2147483647');
const ids = new Set(styles.map(style => style.id));
assert.ok(styles.length === 150 && ids.size === 150, 'Expected 150 distinct styles');
assert.deepEqual(Object.keys(signs).sort(), [...ids].sort(), 'Every style needs its own sign');
assert.equal(new Set(styles.map(style => style.color)).size, 150, 'Two styles share a colour');
// Those who play together can be told apart, even within one family.
const rgb = hex => [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16));
for (let i = 0; i < 150; i++) for (let j = 0; j < 150; j++) {
  if (i === j) continue;
  const [a, b] = apart([styles[i].color, styles[j].color]).map(rgb);
  assert.ok(Math.hypot(...a.map((x, k) => x - b[k])) > 55, `${styles[i].id} and ${styles[j].id} look the same`);
}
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

// The page plays the newest composer in the engine. changes: '24 rock 30 orchestra 70', the shares from another bar on.
const newest = Number(/const generation = (\d+)/.exec(await readFile(new URL('app.js', player), 'utf8'))[1]);
function compose(mix, { generation = newest, changes = '', piece = seed, voices = true } = {}) {
  return m.ccall('mg_plan', 'string', ['number', 'number', 'string', 'number'], [piece, generation, `0 ${mix}${changes && ';' + changes}`, +voices]);
}
const entries = mix => mix.split(' ').flatMap((id, i, all) => i % 2 ? [] : [[id, +all[i + 1]]]);

async function prepare(mix) {
  const plan = compose(mix);
  const [title, cast, instruments, said, ...bars] = plan.split('\n').slice(0, -1);
  assert.ok(title && bars.length > 1, `Missing song or bars for ${mix}`);
  assert.match(said, /^(\d+ \d+( |$))*$/, `The words of ${mix}`);
  const [first, second = '-', third = '-'] = castOf(entries(mix), seed), company = [first, second, third].filter(id => id !== '-').length;
  assert.match(cast, new RegExp(`^${first} ${second} ${third} (voice|-)$`), `Other genres than the page shows for ${mix}`);
  const played = [0, 0, 0], away = [0, 0, 0], longest = [0, 0, 0];
  for (const bar of bars) {
    const [section, bpm, seconds, chord, , , a, b, c, way, notes] = bar.split(' '), heard = new Set();
    assert.ok(section && +bpm > 0 && +seconds > 0 && chord, `Invalid bar for ${mix}: ${bar}`);
    assert.ok(a === first && b === second && c === third && way === (company > 1 ? 'b' : '-'), `Who plays this bar of ${mix}: ${bar.slice(0, 60)}`);
    assert.ok(notes.length % 5 === 0, `Cut strokes for ${mix}`);
    let last = 0;
    for (const { at, kind, who, key, strength } of strokes(notes)) {
      assert.ok(at >= last && at <= 1 && kind < 6 && who < company && key >= 24 && key < 88 && strength >= 0 && strength <= 1, `Invalid stroke for ${mix}`);
      last = at;
      played[who]++;
      heard.add(who);
    }
    for (let who = 0; who < company; who++) longest[who] = Math.max(longest[who], away[who] = heard.has(who) ? 0 : away[who] + 1);
  }
  // They are one band: everybody is in it from the beginning to the end.
  assert.ok(played[0] > bars.length && (company < 2 || Math.max(...longest) < 4), `Somebody is missing in ${mix} for ${longest} bars`);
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

// The page draws those who play itself, bit by bit like the engine.
for (const mix of mixes) {
  for (let piece = 1; piece < 2147483647; piece = piece * 3 + 7) {
    const [first, second, third = '-'] = castOf(entries(mix), piece), beat = beatOf(entries(mix), piece);
    assert.equal(m.ccall('mg_cast', 'string', ['number', 'string'], [piece, mix]), `${first} ${second} ${third} ${beat}`, `Seed ${piece}, ${mix}`);
  }
  // They take turns in writing the songs and in giving them their rhythm as the shares say, the rhythm among those who play.
  const turns = rotation(), leads = new Map(), beats = new Map(), due = new Map(), shares = new Map(entries(mix));
  for (let i = 0; i < 20; i++) {
    const piece = turns.seed(entries(mix)), cast = castOf(entries(mix), piece), beat = beatOf(entries(mix), piece);
    turns.heard(entries(mix), piece);
    leads.set(cast[0], (leads.get(cast[0]) ?? 0) + 1);
    beats.set(beat, (beats.get(beat) ?? 0) + 1);
    for (const id of cast) due.set(id, (due.get(id) ?? 0) + shares.get(id) / cast.reduce((n, x) => n + shares.get(x), 0));
  }
  for (const [id, share] of entries(mix)) {
    assert.ok(Math.abs((leads.get(id) ?? 0) - share / 5) <= 1.5, `${id} writes ${leads.get(id)} of 20 songs in ${mix}`);
    assert.ok(Math.abs((beats.get(id) ?? 0) - (due.get(id) ?? 0)) <= 2, `${id} has the beat of ${beats.get(id)} of 20 songs in ${mix}`);
  }
  const asked = entries(mix).at(-1)[0], fresh = turns.seeds(entries(mix), asked);
  for (const piece of fresh) {
    assert.equal(castOf(entries(mix), piece)[0], asked, 'A new genre does not write its song');
    assert.equal(beatOf(entries(mix), piece), asked, 'A new genre has somebody else\'s rhythm');
  }
}
// Other shares are another balance of the same song, until somebody has clearly more than its author. The same cases as in
// engine/tests/duet.h.
{
  const two = n => [['reggae', n], ['bossa', 100 - n]], next = (author, written, before, after) => overtaken(author, two(written), two(before), two(after));
  for (const [author, written, before, after, wanted] of [
    ['bossa', 50, 50, 45], ['bossa', 50, 50, 57], ['bossa', 50, 50, 10], ['bossa', 50, 50, 60, 'reggae'], ['bossa', 50, 50, 90, 'reggae'],
    ['reggae', 70, 50, 44], ['reggae', 70, 44, 38, 'bossa'], ['bossa', 70, 70, 75], ['bossa', 70, 70, 85, 'reggae'], ['bossa', 50, 80, 60],
  ]) assert.equal(next(author, written, before, after), wanted, `${author}, ${written} ${before} ${after}`);
}
// Three play at once. Out of five everybody gets his turn soon.
{
  const mix = ['reggae', 'bossa', 'techno', 'metal', 'folk'].map(id => [id, 20]), turns = rotation(), seen = new Map();
  for (let i = 0; i < 15; i++) {
    const piece = turns.seed(mix);
    turns.heard(mix, piece);
    for (const id of castOf(mix, piece)) seen.set(id, (seen.get(id) ?? 0) + 1);
  }
  for (const [id] of mix) assert.ok(seen.get(id) >= 7 && seen.get(id) <= 11, `${id} plays in ${seen.get(id)} of 15 songs`);
}
// The next song has another band and other cards: its place in the listening goes up by one, sometimes by two, what
// belongs to the listening stays, and after 32 songs there is a new pack.
for (let run = 0; run < 20; run++) {
  const turns = rotation(), mix = [['pop', 100]], packs = new Set();
  let last;
  for (let i = 0; i < 100; i++) {
    const piece = turns.seed(mix, undefined, !i), now = { at: piece % 32, round: (piece >> 6) % 16, pack: (piece >> 10) % 256 };
    assert.ok(Number.isInteger(piece) && piece >= 1 && piece <= 0x7fffffff, `Seed ${piece}`);
    turns.heard(mix, piece);
    packs.add(now.pack);
    if (last) {
      const step = (now.at - last.at + 32) % 32;
      assert.ok(step === 1 || step === 2, `From place ${last.at} to ${now.at}`);
      assert.equal(now.round, last.round, 'The round of line-ups began again');
      if (now.at > last.at) assert.equal(now.pack, last.pack, 'Another pack in the middle of a deal');
    }
    last = now;
  }
  assert.ok(packs.size >= 3, `Only ${packs.size} packs in 100 songs`);
}
// A genre that somebody chooses begins with a song, the band has the next one for itself, and what has just been sung
// does not come back at once.
for (const { id } of styles) assert.equal(m.ccall('mg_songs', 'string', ['string'], [id]), (repertoire[id] ?? []).join(' '), `Run tools/web/songs.mjs, ${id} has other songs`);
for (const id of Object.keys(repertoire)) {
  const turns = rotation(), mix = [[id, 100]], singer = piece => repertoire[id][piece % 32];
  const play = chosen => { const piece = turns.seed(mix, undefined, chosen); turns.heard(mix, piece); return singer(piece); };
  const first = play(true);
  assert.ok(first >= 0, `Nobody sings when ${id} is chosen`);
  assert.notEqual(play(false), first, `The same song twice in ${id}`);
  assert.notEqual(play(true), first, `The song of ${id} comes back at once`);
}
// Words are dealt like cards. The page offers several seeds and the engine takes the one whose words were heard the longest ago.
for (const [mix, most] of [['rap 50 jazz 50', 1], ['trap 50 techno 50', 5], ['hiphop 40 metal 60', 1]]) {
  const turns = rotation(), heard = [];
  let soon = 0;
  for (let i = 0; i < 16; i++) {
    const seeds = turns.seeds(entries(mix), undefined, !i);
    const piece = m.ccall('mg_pick', 'number', ['string', 'string', 'string'], [mix, seeds.join(' '), turns.lately().flat().join(' ')]);
    assert.ok(seeds.includes(piece), `Seed ${piece} was not offered for ${mix}`);
    const words = (compose(mix, { piece }).split('\n')[3].match(/\d+ \d+/g) ?? []).map(word => word.split(' ').map(Number));
    turns.heard(entries(mix), piece, words);
    const last = heard.slice(-4).flat();
    soon += words.length > 0 && words.filter(word => last.includes(word.join())).length * 2 > words.length;
    heard.push(words.map(word => word.join()));
  }
  assert.ok(heard.filter(words => words.length).length >= 12, `Nobody raps in ${mix}`);
  assert.ok(soon <= most, `The same words come back after less than five songs ${soon} times in 16 songs of ${mix}`);
}
for (const [id, voice] of [['salsa', 'vox_salsaa'], ['fado', 'vox_fadoa']]) {
  const [, cast, instruments] = compose(id + ' 100', { piece: rotation().seed([[id, 100]], undefined, true) }).split('\n');
  assert.ok(cast.endsWith(' voice') && instruments.includes(voice), `The first song of ${id}: ${cast}, ${instruments}`);
}
// Shares changed on the way keep what has been played. Older songs stay as they were.
{
  const mix = 'rock 60 orchestra 40', plain = compose(mix).split('\n'), other = compose(mix, { changes: '16 rock 55 orchestra 45' }).split('\n');
  assert.deepEqual(other.slice(4, 20), plain.slice(4, 20), 'A later change reached the bars before it');
  assert.equal(compose(mix, { changes: '0 rock 50 orchestra 50' }), '', 'Two changes in one bar');
  assert.equal(compose(mix, { generation: newest + 1 }), '', 'A song from the future');
  const old = compose(mix, { generation: 12 }).split('\n');
  assert.ok(old[1] === '- - - -' && old.length > 20, 'Somebody plays an old song');
  const guest = compose(mix, { generation: 18 }).split('\n');
  assert.ok(/^(rock orchestra|orchestra rock) - /.test(guest[1]) && guest.length > 20, 'A song with a guest has changed: ' + guest[1]);
}
// The voice switch: the same song, without the recordings of the people in it.
for (const mix of ['hiphop 100', 'jazz 55 rap 45', 'techno 100']) {
  const [, cast, banks, , ...bars] = compose(mix).split('\n'), [, still, silent, , ...others] = compose(mix, { voices: false }).split('\n');
  assert.equal(cast.endsWith(' voice'), mix !== 'techno 100', `Who raps in ${mix}`);
  assert.equal(still, cast, 'The switch would vanish with the voice');
  assert.ok(/\bvox_/.test(banks) === (mix !== 'techno 100') && !/\bvox_/.test(silent), `Voices to load for ${mix}`);
  const frame = bar => bar.split(' ').slice(0, 5).join(' ');
  assert.deepEqual(others.map(frame), bars.map(frame), 'Without the voice it is another song');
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

// Shares under a finger: the same notes in another balance, from the next block on. The ones that are true already change nothing.
{
  const mix = 'rock 50 jazz 50', { names } = await prepare(mix), moved = 6;
  await loadBanks(names);
  const play = shares => {
    m._mg_start(rate, 8);
    return Array.from({ length: 12 }, (_, i) => {
      if (i === moved && shares) m.ccall('mg_lean', null, ['string'], [shares]);
      const ptr = m._mg_audio(frames);
      return Buffer.from(m.HEAPU8.slice(ptr, ptr + frames * 8));
    });
  };
  const still = play(), same = play(mix), other = play('rock 85 jazz 15');
  still.forEach((block, i) => {
    assert.ok(block.equals(same[i]), 'Shares that were true already changed the sound');
    assert.equal(block.equals(other[i]), i < moved, `Shares under a finger, block ${i} of ${still.length}`);
  });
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
