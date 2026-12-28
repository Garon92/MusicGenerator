import {featured, styles} from './catalog.js?v=123a';
const $ = id => document.getElementById(id);
export const byId = new Map(styles.map(style => [style.id, style]));
const fold = text => text.toLowerCase().normalize('NFD').replace(/[^a-z0-9]/g, '');
const groups = [...new Set(styles.map(s => s.family))];

// Preserve the ratios of the untouched genres and distribute rounding error
// by largest remainder. Keep at least one percent for each selected genre.
function distribute(entries, total) {
  const sum = entries.reduce((acc, [, value]) => acc + value, 0);
  const fractions = entries.map(([, value]) => total * value / sum);
  const values = fractions.map(x => Math.max(1, Math.floor(x)));
  let rest = total - values.reduce((x, y) => x + y, 0);
  while (rest) {
    const sign = Math.sign(rest);
    const errors = fractions.map((x, i) => sign < 0 && values[i] === 1 ? -Infinity : sign * (x - values[i]));
    values[errors.indexOf(Math.max(...errors))] += sign;
    rest -= sign;
  }
  return entries.map(([id], i) => [id, values[i]]);
}

export function mixer(change, artwork) {
  let mix, single, previousMix;
  const catalog = $('catalog');
  function decorate(el, id) {
    const style = byId.get(id);
    el.style.setProperty('--color', style.color);
    el.title = style.description;
    return style.name;
  }

  function chip(id) {
    const button = document.createElement('button');
    button.className = 'chip';
    button.dataset.id = id;
    button.textContent = decorate(button, id);
    button.onclick = () => select(id);
    return button;
  }

  function select(id) {
    const current = mix.find(([key]) => id === key);
    if (single) {
      if (!current) update([[id, 100]]);
      catalog.close();
    } else if (current && mix.length > 1) {
      update(distribute(mix.filter(([key]) => id !== key), 100));
    } else if (!current && mix.length < 5) {
      const percent = Math.round(100 / (mix.length + 1));
      update([...distribute(mix, 100 - percent), [id, percent]]);
    }
  }

  function syncChoices() {
    for (const button of document.querySelectorAll('.chip')) {
      const selected = mix.some(([id]) => id === button.dataset.id);
      button.setAttribute('aria-pressed', selected);
      button.disabled = !single && (selected ? mix.length === 1 : mix.length === 5);
      if (selected && !button.querySelector('svg')) {
        button.insertAdjacentHTML('beforeend', '<svg aria-hidden="true"><use href="#i-check"/></svg>');
      } else if (!selected) button.querySelector('svg')?.remove();
    }
    $('count').textContent = single ? '' : mix.length + ' z 5';
    $('limit').textContent = single ? 'Vyber jeden žánr' : mix.length < 5 ?
      'Vybráno ' + mix.length + ' z 5' : 'Pro výměnu nejdřív odeber žánr.';
  }

  function renderValues() {
    for (const [id, percent] of mix) {
      const input = $('weight-' + id);
      if (!input) continue;
      input.value = percent;
      input.setAttribute('aria-valuetext', percent + ' %');
      input.style.setProperty('--value', percent + '%');
      $('percent-' + id).textContent = percent + ' %';
    }
    const ordered = [...mix].sort((a,b) => b[1] - a[1]);
    const names = ordered.map(([id]) => {
      const span = document.createElement('span');
      span.textContent = decorate(span, id);
      return span;
    });
    $('names').replaceChildren(...names);
    $('names').classList.toggle('compact', mix.length > 3 || names.some(n => n.textContent.length > 13));
    artwork.colors(ordered.map(([id]) => byId.get(id).color));
  }

  function slider([id]) {
    const box = document.createElement('div');
    box.className = 'slider';
    const name = decorate(box, id);
    if (mix.length === 1) {
      box.innerHTML = '<div><div class="label"></div><p></p></div>';
      box.querySelector('.label').textContent = name;
      box.querySelector('p').textContent = byId.get(id).description + '.';
      return box;
    }
    box.innerHTML = '<label></label><button class="remove"><svg><use href="#i-close"/></svg></button><input type="range" min="1">';
    const label = box.querySelector('label');
    const remove = box.querySelector('.remove');
    const input = box.querySelector('input');
    const percent = document.createElement('output');
    label.htmlFor = input.id = 'weight-' + id;
    input.setAttribute('aria-label', name);
    percent.id = 'percent-' + id;
    input.max = 101 - mix.length;
    label.append(name, percent);
    remove.title = 'Odebrat ' + name;
    remove.setAttribute('aria-label', remove.title);
    remove.onclick = () => select(id);
    let initial;
    input.oninput = () => {
      initial ??= mix.filter(([key]) => key !== id);
      const others = new Map(distribute(initial, 100 - +input.value));
      mix = mix.map(([key]) => [key, key === id ? +input.value : others.get(key)]);
      renderValues();
    };
    input.onchange = () => {
      initial = null;
      change(mix, true);
    };
    return box;
  }

  function show(selection, solo) {
    mix = selection;
    single = solo;
    if (mix.length > 1) previousMix = mix;
    $('solo').setAttribute('aria-pressed', single);
    $('blend').setAttribute('aria-pressed', !single);
    $('random').title = single ? 'Náhodný žánr' : 'Náhodný mix';
    $('random').setAttribute('aria-label', $('random').title);
    $('random').querySelector('span').textContent = single ? 'Náhodně' : 'Zamíchat';
    document.querySelector('.choose h2').textContent = single ? 'Vyber žánr' : 'Vyber žánry';
    $('sliders').replaceChildren(...mix.map(slider));
    renderValues();
    syncChoices();
  }

  function update(selection) {
    show(selection, single);
    change(mix, false);
  }
  $('solo').onclick = () => {
    if (single) return;
    previousMix = mix;
    single = true;
    const largest = mix.reduce((a,b) => a[1] >= b[1] ? a : b);
    update([[largest[0],100]]);
  };
  $('blend').onclick = () => {
    if (!single) return;
    single = false;
    if (previousMix?.some(([id]) => mix[0][0] === id)) update(previousMix);
    else show(mix, false);
  };
  $('random').onclick = () => {
    const pool = styles.slice();
    const length = single ? 1 : 2 + Math.floor(Math.random() * 3);
    const picked = [];
    while (picked.length < length) {
      const style = pool.splice(Math.floor(Math.random() * pool.length), 1)[0];
      if (!single || style.id !== mix[0][0]) picked.push([style.id, 1 + Math.random() * 3]);
    }
    update(distribute(picked, 100));
  };

  function filter() {
    const text = fold($('query').value);
    const results = $('results');
    results.replaceChildren();
    for (const family of groups) {
      const matches = styles.filter(s => s.family === family &&
        [s.name, s.id, family].some(field => fold(field).includes(text)));
      if (!matches.length) continue;
      const h3 = document.createElement('h3');
      h3.textContent = family;
      const row = document.createElement('div');
      row.className = 'group';
      row.append(...matches.map(s => chip(s.id)));
      results.append(h3, row);
    }
    if (!results.childElementCount) results.textContent = 'Takový žánr tu není. Zkus kratší název.';
    results.scrollTop = 0;
    syncChoices();
  }

  $('quick').append(...featured.map(chip));
  $('query').oninput = filter;
  $('cover').onclick = $('all').onclick = () => {
    $('query').value = '';
    filter();
    catalog.showModal();
  };
  return show;
}
