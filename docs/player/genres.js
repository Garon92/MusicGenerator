import {families, featured, moods, styles} from './catalog.js?v=1340';
import {signs} from './signs.js?v=1340';

export {families, featured, moods, styles};
export const byId = new Map(styles.map(style => [style.id, style]));
export const most = 5, least = 5;   // genres in a mix, percent for each

// One drawing for each genre, stroked three times: glow, light and tube.
document.querySelector('.symbols').insertAdjacentHTML('beforeend', Object.entries(signs)
  .map(([id, path]) => `<symbol id="s-${id}" viewBox="0 0 24 24"><path d="${path}"/></symbol>`).join(''));
export const neon = symbol => '<svg class="sign" viewBox="0 0 24 24" aria-hidden="true">' +
  `<use href="#${symbol}"/>`.repeat(3) + '</svg>';
export const sign = id => neon('s-' + id);

/** The signs of a mix, each in its own colour. */
export function lights(ids) {
  const box = document.createElement('span');
  box.className = 'lights';
  for (const id of ids) {
    box.insertAdjacentHTML('beforeend', sign(id));
    box.lastChild.style.setProperty('--color', byId.get(id).color);
  }
  return box;
}

/** Keeps the ratios and distributes the rounding error by largest remainder. Nobody gets less than can be heard. */
export function spread(entries, total) {
  const sum = entries.reduce((acc, [, value]) => acc + value, 0);
  const fractions = entries.map(([, value]) => total * value / sum);
  const values = fractions.map(x => Math.max(least, Math.floor(x)));
  let rest = total - values.reduce((x, y) => x + y, 0);
  while (rest) {
    const way = Math.sign(rest);
    const errors = fractions.map((x, i) => way < 0 && values[i] <= least ? -Infinity : way * (x - values[i]));
    values[errors.indexOf(Math.max(...errors))] += way;
    rest -= way;
  }
  return entries.map(([id], i) => [id, values[i]]);
}

export const sameMix = (a, b) => a.length === b.length && a.every(([id, n]) => b.some(([key, m]) => key === id && m === n));

/** Nothing chosen is a valid state of the player, but never a track. */
export const validMix = mix => Array.isArray(mix) && mix.length <= most && mix.every(e =>
  Array.isArray(e) && byId.has(e[0]) && Number.isInteger(e[1]) && e[1] > 0) &&
  mix.reduce((n, e) => n + e[1], 0) === 100;
