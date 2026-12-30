import {songs} from './songs.js?v=131a';

// Who leads the next song and who comes as a guest. The engine draws both from the seed and the shares, so the draw is
// repeated here bit by bit (Composer::castOf in engine/src/duet.cpp) and a seed is looked for that gives the right two.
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

/** [leader, guest] of a song, the guest is undefined for a single genre. */
export function castOf(mix, seed) {
  const key = BigInt(seed), sum = mix.reduce((n, [, share]) => n + share, 0);
  return mix.map(([id, share]) => [id, -Math.log(Math.max(luck(key, id), 1e-7)) * sum / share])
    .sort((a, b) => a[1] - b[1]).slice(0, 2).map(([id]) => id);
}

const share = (mix, id) => (mix.find(([key]) => key === id)?.[1] ?? 0) / 100;

/** The genre somebody has just asked for: added to those that were there, or given the largest share. */
export function claimed(before, after, leader) {
  const had = id => before.some(([key]) => key === id);
  const added = after.filter(([id]) => !had(id));
  if (added.length && added.length < after.length) return added.at(-1)[0];
  const grown = after.filter(([id]) => leader && id !== leader && share(after, id) > share(before, id) && share(after, id) >= share(after, leader));
  return grown.sort((a, b) => b[1] - a[1])[0]?.[0];
}

/** Deals the lead so that the shares hold over a handful of songs. The last five bits of a seed count the songs of one
 * listening: whoever raps deals out his verses by them like cards, so that they come back as late as possible (vocals.cpp).
 * The sixth says that these genres have just been chosen. */
export function rotation() {
  const owed = new Map(), calls = new Map();
  let count = Math.floor(Math.random() * 32), lately = [];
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
  const most = (mix, debts, weight) => mix.map(([id, n]) => [id, n * weight / 100 + (debts.get(id) ?? 0) + .03 * Math.random()])
    .sort((a, b) => b[1] - a[1])[0]?.[0];
  return {
    /** A seed whose song is led by `asked`, or by the one whose turn it is. */
    seed(mix, asked, chosen) {
      const leader = mix.length < 2 ? mix[0]?.[0] : mix.some(([id]) => id === asked) ? asked : most(mix, owed, 1);
      const at = (chosen ? 32 : 0) + (chosen ? place(leader) : count) % 32;
      const random = () => (Math.floor(Math.random() * 0x1FFFFFF) + 1) * 64 + at;
      if (mix.length < 2) return random();
      const others = mix.filter(([id]) => id !== leader);
      const guest = most(others, calls, 1 / (1 - share(mix, leader)));
      let half;
      for (let i = 0; i < 900; i++) {
        const seed = random(), [first, second] = castOf(mix, seed);
        if (first !== leader) continue;
        if (second === guest) return seed;
        half ??= seed;
      }
      return half ?? random();
    },
    /** A song has begun. */
    heard(mix, seed) {
      count = seed % 32 + 1;
      const [leader, guest] = castOf(mix, seed);
      lately = [...lately, songs[leader]?.[seed % 32] ?? -1].slice(-3);
      const settle = (debts, list, weight, id) => {
        for (const key of debts.keys()) if (!list.some(([x]) => x === key)) debts.delete(key);
        for (const [key, n] of list) {
          debts.set(key, Math.max(-2, Math.min(2, (debts.get(key) ?? 0) + n * weight / 100 - (key === id))));
        }
      };
      settle(owed, mix, 1, leader);
      if (guest) settle(calls, mix.filter(([id]) => id !== leader), 1 / (1 - share(mix, leader)), guest);
    },
  };
}
