import {songs} from './songs.js?v=1360';

// Which genres play the next song together. The engine draws them from the seed and the shares, so the draw is repeated
// here bit by bit (castOf in engine/src/duet.cpp) and a seed is looked for that gives the right ones.
const whole = 0xFFFFFFFFFFFFFFFFn, golden = 0x9E3779B97F4A7C15n;

function mix64(x) {
  x = x + golden & whole;
  x = (x ^ x >> 30n) * 0xBF58476D1CE4E5B9n & whole;
  x = (x ^ x >> 27n) * 0x94D049BB133111EBn & whole;
  return x ^ x >> 31n;
}
const combine = (a, b) => mix64(a ^ (b * golden + 0x632BE59BD9B4E019n & whole));
function hash(text) {
  let h = 1469598103934665603n;
  for (const c of text) h = (h ^ BigInt(c.charCodeAt(0))) * 1099511628211n & whole;
  return mix64(h);
}
const names = new Map(), role = hash('cast');
const known = id => names.get(id) ?? names.set(id, hash(id)).get(id);
const luck = (seed, id) => Number(mix64(mix64(combine(combine(seed, role), known(id))) + golden & whole) >> 40n) / 16777216;

/** Up to three genres of a song, the one that writes it first. Before version 1.32 there were only two. */
export function castOf(mix, seed, most = 3) {
  const key = BigInt(seed), sum = mix.reduce((n, [, share]) => n + share, 0);
  return mix.map(([id, share]) => [id, -Math.log(Math.max(luck(key, id), 1e-7)) * sum / share])
    .sort((a, b) => a[1] - b[1]).slice(0, most).map(([id]) => id);
}

const share = (mix, id) => (mix.find(([key]) => key === id)?.[1] ?? 0) / 100;

/** The genre somebody has just added to those that were there. */
export function claimed(before, after) {
  const added = after.filter(([id]) => !before.some(([key]) => key === id));
  if (added.length && added.length < after.length) return added.at(-1)[0];
}

/** Somebody who has got clearly more than the author of the song that plays. The tempo, the chords and the form stay his,
 * so nobody else can become the main thing in it and gets a song of his own (Composer::claimed in engine/src/duet.cpp).
 * written: the shares the song was made for, before and after: those that the finger has moved. */
export function overtaken(author, written, before, after) {
  const most = after.reduce((best, [id, n]) => n > share(after, best) * 100 ? id : best, author);
  const ahead = mix => share(mix, most) / Math.max(share(mix, author), .001);
  if (most !== author && ahead(after) >= 1.4 * Math.max(1, ahead(written)) && ahead(after) > ahead(before)) return most;
}

/** Deals the songs so that the shares hold over a handful of them. The last five bits of a seed count the songs of one
 * listening: whoever raps deals out his verses by them like cards, so that they come back as late as possible (vocals.cpp).
 * The sixth says that these genres have just been chosen. The next four stay the same, they say where the round of
 * line-ups began, so that every song has another band than the one before. After them comes the pack that beats and chords
 * are dealt from, a new one after 32 songs (Composer::seedOf in duet.cpp, lineUp and card in blend.cpp). */
export function rotation() {
  const owed = new Map(), calls = new Map(), dice = n => Math.floor(Math.random() * n), round = dice(16);
  let count = dice(32), lately = [], packs = [dice(256), dice(256)];
  // Whoever has just chosen a genre hears it sung, unless he has just heard its songs (Composer::placeFor).
  const place = leader => {
    let rest;
    for (let k = 0; songs[leader] && k < 32; k++) {
      const singer = songs[leader][(count + k) % 32];
      if (singer < 0) rest ??= count + k;
      else if (!lately.includes(singer)) return count + k;
    }
    return rest ?? count;
  };
  // After the 32nd song the cards are dealt again, and the first one can be what has just been sung.
  const next = leader => count + (lately.at(-1) >= 0 && songs[leader]?.[count % 32] === lately.at(-1));
  const due = (mix, debts, weight) => mix.map(([id, n]) => [id, n * weight / 100 + (debts.get(id) ?? 0) + .03 * Math.random()])
    .sort((a, b) => b[1] - a[1]).map(([id]) => id);
  return {
    /** A seed whose song is written by `asked`, or by the one whose turn it is. */
    seed(mix, asked, chosen) {
      const leader = mix.length < 2 ? mix[0]?.[0] : mix.some(([id]) => id === asked) ? asked : due(mix, owed, 1)[0];
      const at = chosen ? place(leader) : next(leader), kept = packs[+(at > 31)] * 1024 + round * 64 + (chosen ? 32 : 0) + at % 32;
      const random = () => (dice(8191) + 1) * 262144 + kept;
      if (mix.length < 2) return random();
      const others = mix.filter(([id]) => id !== leader);
      const wanted = due(others, calls, 1 / (1 - share(mix, leader))).slice(0, 2);
      let half;
      for (let i = 0; i < 900; i++) {
        const seed = random(), [first, ...rest] = castOf(mix, seed);
        if (first !== leader) continue;
        if (rest.every(id => wanted.includes(id))) return seed;
        half ??= seed;
      }
      return half ?? random();
    },
    /** A song has begun. */
    heard(mix, seed) {
      count = seed % 32 + 1;
      if (Math.floor(seed / 1024) % 256 === packs[1]) packs = [packs[1], dice(256)];
      const [leader, ...rest] = castOf(mix, seed);
      lately = [...lately, songs[leader]?.[seed % 32] ?? -1].slice(-3);
      const settle = (debts, list, weight, ids) => {
        for (const key of debts.keys()) if (!list.some(([x]) => x === key)) debts.delete(key);
        for (const [key, n] of list) {
          debts.set(key, Math.max(-2, Math.min(2, (debts.get(key) ?? 0) + n * weight / 100 - ids.includes(key))));
        }
      };
      settle(owed, mix, 1, [leader]);
      if (rest.length) settle(calls, mix.filter(([id]) => id !== leader), rest.length / (1 - share(mix, leader)), rest);
    },
  };
}
