import {families, featured, styles} from './catalog.js?v=124e';
import {signs} from './signs.js?v=124e';

const $ = id => document.getElementById(id);
export const byId = new Map(styles.map(style => [style.id, style]));
export const most = 5, least = 5;   // genres in a mix, percent for each
const fold = text => text.toLowerCase().normalize('NFD').replace(/[^a-z0-9]/g, '');

// One drawing for each genre, stroked three times: glow, light and tube.
document.querySelector('.symbols').insertAdjacentHTML('beforeend', Object.entries(signs)
  .map(([id, path]) => `<symbol id="s-${id}" viewBox="0 0 24 24"><path d="${path}"/></symbol>`).join(''));
export const sign = id => '<svg class="sign" viewBox="0 0 24 24" aria-hidden="true">' +
  `<use href="#s-${id}"/>`.repeat(3) + '</svg>';

// Preserve the ratios of the untouched genres and distribute rounding error
// by largest remainder. Nobody gets less than can be heard.
function distribute(entries, total) {
  const sum = entries.reduce((acc, [, value]) => acc + value, 0);
  const fractions = entries.map(([, value]) => total * value / sum);
  const values = fractions.map(x => Math.max(least, Math.floor(x)));
  let rest = total - values.reduce((x, y) => x + y, 0);
  while (rest) {
    const sign = Math.sign(rest);
    const errors = fractions.map((x, i) => sign < 0 && values[i] <= least ? -Infinity : sign * (x - values[i]));
    values[errors.indexOf(Math.max(...errors))] += sign;
    rest -= sign;
  }
  return entries.map(([id], i) => [id, values[i]]);
}

/**
 * The genre signs, the shares of the lit ones and the picture in the ring.
 * change(mix) reports another choice, balance(mix) only other shares, full() a sixth genre.
 */
export function mixer({change, balance, full, ring}) {
  let mix = [];

  function toggle(id) {
    if (mix.some(([key]) => key === id)) {
      const rest = mix.filter(([key]) => key !== id);
      update(rest.length ? distribute(rest, 100) : []);
    } else if (mix.length === most) {
      full();
    } else {
      const share = Math.round(100 / (mix.length + 1));
      update([...(mix.length ? distribute(mix, 100 - share) : []), [id, share]]);
    }
  }
  function update(selection) {
    show(selection);
    change(mix);
  }

  function tile(id) {
    const style = byId.get(id);
    const button = document.createElement('button');
    button.className = 'tile';
    button.dataset.id = id;
    button.title = style.description;
    button.style.setProperty('--color', style.color);
    button.innerHTML = sign(id) + '<span></span>';
    button.lastChild.textContent = style.name;
    button.onclick = () => toggle(id);
    return button;
  }

  function group(name, icon, color, ids) {
    const section = document.createElement('section');
    section.style.setProperty('--color', color);
    section.innerHTML = '<h3></h3><div class="tiles"></div>';
    section.firstChild.textContent = name;
    section.lastChild.append(...ids.map(tile));
    const jump = document.createElement('button');
    jump.innerHTML = icon;
    jump.title = name;
    jump.setAttribute('aria-label', name);
    jump.style.setProperty('--color', color);
    jump.onclick = () => {
      if ($('query').value) { $('query').value = ''; filter(); }
      section.scrollIntoView({behavior: 'smooth'});
    };
    $('families').append(jump);
    $('genres').append(section);
    return {name, section, jump};
  }
  const groups = [
    group('Nejposlouchanější', '<svg class="sign" viewBox="0 0 24 24" aria-hidden="true">' + '<use href="#i-star"/>'.repeat(3) + '</svg>', '#f7f5f2', featured),
    ...families.map(({name, sign: icon}) => group(name, sign(icon), byId.get(icon).color,
      styles.filter(style => style.family === name).map(style => style.id))),
  ];

  // Light the family that is being read.
  const seen = new Map();
  const reader = new IntersectionObserver(entries => {
    for (const {target, isIntersecting} of entries) seen.set(target, isIntersecting);
    const now = groups.find(({section}) => seen.get(section));
    for (const {section, jump} of groups) jump.toggleAttribute('data-here', section === now?.section);
    if (now) {
      const rail = $('families'), {offsetLeft, offsetWidth} = now.jump;
      rail.scrollTo({left: offsetLeft - (rail.clientWidth - offsetWidth) / 2, behavior: 'smooth'});
    }
  }, {rootMargin: '-25% 0px -60%'});
  for (const {section} of groups) reader.observe(section);

  function filter() {
    const text = fold($('query').value);
    let found = 0;
    groups.forEach(({name, section}, i) => {
      let count = 0;
      for (const button of section.lastChild.children) {
        const {id, name: title} = byId.get(button.dataset.id);
        const match = !text || i > 0 && [title, id, name].some(field => fold(field).includes(text));
        button.hidden = !match;
        count += match;
      }
      section.hidden = !count;
      found += count;
    });
    $('missing').hidden = found > 0;
  }
  $('query').oninput = filter;

  function row([id]) {
    const {name, color, description} = byId.get(id);
    const box = document.createElement('div');
    box.className = 'row';
    box.style.setProperty('--color', color);
    box.innerHTML = sign(id) + '<label></label>' +
      (mix.length > 1 ? '<input type="range"><output></output>' : '<p></p>') +
      '<button class="remove"><svg><use href="#i-close"/></svg></button>';
    box.querySelector('label').textContent = name;
    const remove = box.querySelector('.remove');
    remove.title = 'Vyhodit ' + name;
    remove.setAttribute('aria-label', remove.title);
    remove.onclick = () => toggle(id);
    if (mix.length === 1) {
      box.querySelector('p').textContent = description;
      return box;
    }
    const input = box.querySelector('input');
    input.id = box.querySelector('label').htmlFor = 'weight-' + id;
    input.min = least;
    input.max = 100 - least * (mix.length - 1);
    let initial;
    input.oninput = () => {
      initial ??= mix.filter(([key]) => key !== id);
      const others = new Map(distribute(initial, 100 - input.value));
      mix = mix.map(([key]) => [key, key === id ? +input.value : others.get(key)]);
      values();
    };
    input.onchange = () => {
      initial = null;
      balance(mix);
    };
    return box;
  }

  function values() {
    if (mix.length > 1) mix.forEach(([, percent], i) => {
      const input = $('rows').children[i].querySelector('input');
      input.value = percent;
      input.setAttribute('aria-valuetext', percent + ' %');
      input.style.setProperty('--value', 100 * (percent - input.min) / (input.max - input.min) + '%');
      input.nextSibling.textContent = percent + ' %';
    });
    const ordered = [...mix].sort((a, b) => b[1] - a[1]);
    const lights = document.createElement('span'), names = document.createElement('span');
    lights.className = 'lights';
    names.className = 'labels';
    for (const [id] of ordered) {
      const {name, color} = byId.get(id);
      lights.insertAdjacentHTML('beforeend', sign(id));
      lights.lastChild.style.setProperty('--color', color);
      const label = document.createElement('span');
      label.style.setProperty('--color', color);
      label.textContent = name;
      names.append(label);
    }
    if (!mix.length) names.textContent = 'Vyber žánr';
    $('names').replaceChildren(lights, names);
    $('names').dataset.count = mix.length;
    $('lit').replaceChildren(...[...lights.children].map(light => light.cloneNode(true)));
    ring.colors(ordered.map(([id, percent]) => ({color: byId.get(id).color, share: percent / 100})));
    document.documentElement.style.setProperty('--lead', mix.length ? byId.get(ordered[0][0]).color : '#8a8ca3');
  }

  function show(selection) {
    mix = selection;
    $('rows').replaceChildren(...mix.map(row));
    $('mixTitle').textContent = mix.length ? 'Tvůj mix' : 'Co chceš slyšet?';
    $('clear').hidden = !mix.length;
    $('count').textContent = mix.length ? mix.length + ' z ' + most : '';
    $('genres').classList.toggle('full', mix.length === most);
    for (const button of $('genres').querySelectorAll('.tile')) {
      button.setAttribute('aria-pressed', mix.some(([id]) => id === button.dataset.id));
    }
    values();
  }
  $('clear').onclick = () => update([]);
  $('cover').onclick = () => {
    groups[0].section.scrollIntoView({behavior: 'smooth'});
    if (matchMedia('(hover: hover)').matches) $('query').focus({preventScroll: true});
  };
  return {show, update};
}
