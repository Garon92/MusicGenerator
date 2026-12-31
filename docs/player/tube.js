import {byId, least, most, sign} from './genres.js?v=1341';

const narrow = 42;   // px, the capsule of the smallest share (.capsule in ui.css)

/**
 * The mix as one neon tube: every genre lights a piece as long as its share. Dragging moves the nearest divide.
 * remove(id) puts a genre out, add() is the empty slot. hold(on) says that a finger comes or goes, moving(mix) where it is
 * and balance(mix) where it stays, for good or for a moment.
 */
export function tube(box, {remove, hold, moving, balance, add}) {
  let mix = [], held, dragged = false, rests, settled;
  const room = new ResizeObserver(entries => {
    for (const {target} of entries) {
      const name = target.children[1];
      target.classList.toggle('bare', name.scrollWidth > name.clientWidth || name.scrollHeight > name.clientHeight + 6);
    }
  });

  function capsule([id]) {
    const {name, color, description} = byId.get(id);
    const el = document.createElement('div');
    el.className = 'capsule';
    el.title = description;
    el.style.setProperty('--color', color);
    el.innerHTML = sign(id) + '<span></span><output></output><button><svg><use href="#i-close"/></svg></button>';
    el.querySelector('span').textContent = name;
    const button = el.querySelector('button');
    button.title = 'Vyhodit ' + name;
    button.setAttribute('aria-label', button.title);
    button.onclick = () => remove(id);
    return el;
  }

  function grip(i) {
    const el = document.createElement('div');
    el.className = 'grip';
    el.tabIndex = 0;
    el.setAttribute('role', 'slider');
    el.setAttribute('aria-label', `Podíl: ${byId.get(mix[i][0]).name} a ${byId.get(mix[i + 1][0]).name}`);
    el.onkeydown = event => {
      const step = {ArrowRight: 5, ArrowUp: 5, ArrowLeft: -5, ArrowDown: -5}[event.key];
      if (!step) return;
      event.preventDefault();
      settled ??= mix;
      shift(i, mix, step);
    };
    return el;
  }

  /** Moves percents over one divide. The other genres keep theirs. */
  function shift(i, from, percent) {
    const [left, right] = [from[i][1], from[i + 1][1]];
    const value = Math.round(Math.max(least, Math.min(left + right - least, left + percent)));
    mix = from.map(([id, share], k) => [id, k === i ? value : k === i + 1 ? left + right - value : share]);
    values();
    moving(mix);
    // The band goes by the new shares as soon as the finger rests, even if it is still there.
    clearTimeout(rests);
    rests = setTimeout(settle, 350);
  }
  function settle() {
    clearTimeout(rests);
    if (settled && String(mix) !== String(settled)) balance(mix);
    settled = held ? mix : null;
  }

  function values() {
    const capsules = box.querySelectorAll('.capsule');
    mix.forEach(([, share], i) => {
      capsules[i].style.setProperty('--share', share);
      capsules[i].querySelector('output').textContent = share + ' %';
    });
    box.querySelectorAll('.grip').forEach((el, i) => {
      el.setAttribute('aria-valuemin', least);
      el.setAttribute('aria-valuemax', mix[i][1] + mix[i + 1][1] - least);
      el.setAttribute('aria-valuenow', mix[i][1]);
      el.setAttribute('aria-valuetext', [mix[i], mix[i + 1]].map(([id, n]) => `${byId.get(id).name} ${n} %`).join(', '));
    });
  }

  box.addEventListener('pointerdown', event => {
    dragged = false;
    if (mix.length < 2 || event.button || !event.isPrimary) return;
    const away = [...box.querySelectorAll('.grip')].map(el => {
      const {left, width} = el.getBoundingClientRect();
      return Math.abs(left + width / 2 - event.clientX);
    });
    const wide = [...box.querySelectorAll('.capsule')].reduce((sum, el) => sum + el.offsetWidth, 0);
    settled = mix;
    hold(true);
    held = {
      pointer: event.pointerId, x: event.clientX, from: mix, divide: away.indexOf(Math.min(...away)),
      // Five genres on a small phone leave little room. Do not let one pixel jump over several percent.
      unit: Math.max(1.2, (wide - narrow * mix.length) / (100 - least * mix.length)),
    };
  });
  box.addEventListener('pointermove', event => {
    if (held?.pointer !== event.pointerId) return;
    const moved = event.clientX - held.x;
    if (!dragged) {
      if (Math.abs(moved) < 5) return;
      dragged = true;
      box.setPointerCapture(event.pointerId);
      box.classList.add('dragging');
      box.querySelectorAll('.grip')[held.divide].classList.add('held');
    }
    shift(held.divide, held.from, moved / held.unit);
  });
  const drop = event => {
    if (held?.pointer !== event.pointerId) return;
    const {from} = held;
    held = null;
    hold(false);
    if (!dragged) return;
    box.classList.remove('dragging');
    box.querySelector('.held')?.classList.remove('held');
    if (event.type !== 'pointerup') {
      mix = from;
      values();
      moving(mix);
    }
    settle();
  };
  box.addEventListener('pointerup', drop);
  box.addEventListener('pointercancel', drop);
  // Letting go over a cross is not a click on it.
  box.addEventListener('click', event => {
    if (dragged) event.stopPropagation();
    dragged = false;
  }, true);

  return {
    show(next) {
      const same = next.length === mix.length && next.every(([id], i) => id === mix[i][0]) && box.childElementCount;
      mix = next;
      if (!same) {
        const parts = mix.flatMap((entry, i) => i ? [grip(i - 1), capsule(entry)] : [capsule(entry)]);
        if (mix.length < most) {
          const slot = document.createElement('button');
          slot.className = 'slot';
          slot.innerHTML = '<svg><use href="#i-plus"/></svg><span></span>';
          slot.lastChild.textContent = ['Sem přijdou tvoje žánry', 'Přidej další'][mix.length] || '';
          slot.setAttribute('aria-label', 'Přidat žánr');
          slot.onclick = add;
          parts.push(slot);
        }
        room.disconnect();
        box.replaceChildren(...parts);
        for (const el of box.querySelectorAll('.capsule')) room.observe(el);
        box.dataset.count = mix.length;
      }
      values();
    },
  };
}
