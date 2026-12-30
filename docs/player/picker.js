import {byId, families, featured, lights, moods, most, neon, sameMix, sign, styles} from './genres.js?v=1340';

const $ = id => document.getElementById(id);
const fold = text => text.toLowerCase().normalize('NFD').replace(/[^a-z0-9]/g, '');
const groups = [
  {name: 'Nálady', short: 'Nálady', icon: neon('i-mood'), color: '#f7f5f2', ids: []},
  ...families.map(({name, short, sign: id}) => ({
    name, short, icon: sign(id), color: byId.get(id).color,
    ids: styles.filter(style => style.family === name).map(style => style.id),
  })),
];

const pen = document.createElement('canvas').getContext('2d');

/** The longest word of a name in multiples of its letter size. ui.css makes the letters of a tile so small that it fits. */
function widest(name) {
  pen.font = '700 100px Manrope, system-ui, sans-serif';
  return Math.max(...name.split(/[\s-]/).map(word => pen.measureText(word).width)) / 100;
}

/**
 * Moods and genres to choose from. All groups are in sight, one is open.
 * toggle(id) lights a genre or puts it out, play(mood) replaces the whole mix, forget(mood) deletes a saved one.
 */
export function picker({toggle, play, forget}) {
  let mix = [], own = [], now = 0;

  const doors = groups.map(({short, icon, color}, i) => {
    const door = document.createElement('button');
    door.style.setProperty('--color', color);
    door.innerHTML = `<span class="disc">${icon}</span><span></span>`;
    door.lastChild.textContent = short;
    door.onclick = () => { open(i); reveal(); };
    return door;
  });
  $('families').append(...doors);

  function tile(id) {
    const {name, color, description} = byId.get(id);
    const button = document.createElement('button');
    button.className = 'tile';
    button.dataset.id = id;
    button.title = description;
    button.style.setProperty('--color', color);
    button.innerHTML = sign(id) + '<span></span>';
    button.lastChild.textContent = name;
    button.lastChild.style.setProperty('--wide', widest(name));
    button.onclick = () => hold(button, () => toggle(id));
    return button;
  }

  function card(mood, mine) {
    const box = document.createElement('div');
    box.className = 'mood';
    box.mix = mood.mix;
    const [first, last] = [mood.mix[0], mood.mix.at(-1)].map(([id]) => byId.get(id).color);
    box.style.setProperty('--first', first);
    box.style.setProperty('--last', last);
    const button = document.createElement('button');
    button.title = mood.mix.map(([id, n]) => `${byId.get(id).name} ${n} %`).join(' · ');
    button.append(lights(mood.mix.map(([id]) => id)), mood.name);
    button.onclick = () => hold(box, () => play(mood));
    box.append(button);
    if (mine) {
      box.insertAdjacentHTML('beforeend', '<button class="forget"><svg><use href="#i-close"/></svg></button>');
      box.lastChild.title = 'Smazat mix ' + mood.name;
      box.lastChild.setAttribute('aria-label', box.lastChild.title);
      box.lastChild.onclick = () => forget(mood);
    }
    return box;
  }

  function part(name, color, kind, items) {
    const section = document.createElement('section');
    section.style.setProperty('--color', color);
    section.innerHTML = `<h3></h3><div class="${kind}"></div>`;
    section.firstChild.textContent = name;
    section.lastChild.append(...items);
    return section;
  }

  // The panel scrolls on a wide screen, the whole page on a phone.
  function scroller() {
    const panel = $('shelf').closest('.mixer');
    return getComputedStyle(panel).overflowY === 'visible' ? document.scrollingElement : panel;
  }

  /** Whoever opens a group wants to see what is in it. The groups themselves stay in sight. */
  function reveal() {
    const box = scroller(), page = box === document.scrollingElement;
    const {top, bottom} = page ? {top: 0, bottom: innerHeight - document.querySelector('.bar').offsetHeight} : box.getBoundingClientRect();
    const groups = $('families').getBoundingClientRect(), tube = $('tube').parentElement.offsetHeight;
    const way = Math.min(groups.bottom + 230 - bottom, groups.top - top - tube - 8);
    if (way > 0) box.scrollBy({top: way, behavior: 'smooth'});
  }

  // The mix above may get taller. What was tapped stays under the finger.
  function hold(element, change) {
    const box = scroller();
    // On a phone the keyboard would cover what has just been chosen.
    if (!matchMedia('(hover: hover)').matches) $('query').blur();
    const before = element.getBoundingClientRect().top;
    change();
    if (box.scrollTop > 60) box.scrollTop += element.getBoundingClientRect().top - before;
  }

  function find(text) {
    // Names that begin with the words come first, the rest of a group with such a name last.
    const rank = ({id, name, family}) => fold(name).startsWith(text) ? 0 : [name, id].some(field => fold(field).includes(text)) ? 1 :
      fold(family).includes(text) ? 2 : 3;
    const found = styles.filter(style => rank(style) < 3).sort((a, b) => rank(a) - rank(b));
    const fitting = [...own, ...moods].filter(({name}) => fold(name).includes(text));
    const parts = [];
    if (fitting.length) parts.push(part('Nálady', groups[0].color, 'moods', fitting.map(mood => card(mood, own.includes(mood)))));
    if (found.length) parts.push(part('Žánry', groups[0].color, 'tiles', found.map(({id}) => tile(id))));
    if (parts.length) return parts;
    const none = document.createElement('p');
    none.className = 'none';
    none.textContent = 'Nic takového tu není. Zkus kratší název.';
    return [none];
  }

  function shelf() {
    if (!now) return [
      ...(own.length ? [part('Moje mixy', groups[0].color, 'moods', own.map(mood => card(mood, true)))] : []),
      part('Nálady', groups[0].color, 'moods', moods.map(mood => card(mood))),
      part('Nejposlouchanější žánry', groups[0].color, 'tiles', featured.map(tile)),
    ];
    const {name, color, ids} = groups[now], next = (now + 1) % groups.length;
    const onward = document.createElement('button');
    onward.className = 'onward';
    onward.style.setProperty('--color', groups[next].color);
    onward.innerHTML = groups[next].icon + '<span></span><svg><use href="#i-onward"/></svg>';
    onward.querySelector('span').textContent = groups[next].name;
    onward.setAttribute('aria-label', 'Další skupina: ' + groups[next].name);
    onward.onclick = () => {
      open(next);
      $('search').scrollIntoView({behavior: 'smooth'});
    };
    return [part(name, color, 'tiles', ids.map(tile)), onward];
  }

  function draw() {
    const text = fold($('query').value);
    $('families').hidden = !!text;
    $('shelf').replaceChildren(...(text ? find(text) : shelf()));
    mark();
  }
  function open(i) {
    now = i;
    draw();
  }
  $('query').oninput = draw;
  $('query').onkeydown = event => { if (event.key === 'Enter') $('query').blur(); };

  function mark() {
    const lit = new Set(mix.map(([id]) => id));
    doors.forEach((door, i) => {
      door.setAttribute('aria-pressed', i === now);
      door.toggleAttribute('data-lit', groups[i].ids.some(id => lit.has(id)));
    });
    $('shelf').classList.toggle('full', mix.length === most);
    for (const button of $('shelf').querySelectorAll('.tile')) button.setAttribute('aria-pressed', lit.has(button.dataset.id));
    for (const box of $('shelf').querySelectorAll('.mood')) box.firstChild.setAttribute('aria-pressed', sameMix(box.mix, mix));
  }

  draw();
  return {
    show(next) {
      mix = next;
      mark();
    },
    saved(next) {
      own = next;
      if (!now || $('query').value) draw();
    },
    /** Goes to the choice, on a computer straight to writing. */
    focus() {
      $('search').scrollIntoView({behavior: 'smooth'});
      if (matchMedia('(hover: hover)').matches) $('query').focus({preventScroll: true});
    },
  };
}
