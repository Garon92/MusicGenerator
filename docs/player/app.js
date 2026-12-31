import {player} from './audio.js?v=1370';
import {chance, dice} from './dice.js?v=1370';
import {castOf, claimed, overtaken, rotation} from './cast.js?v=1370';
import {byId, families, lights, moods, most, sameMix, sign, spread, validMix} from './genres.js?v=1370';
import {orbit, strokes, apart} from './orbit.js?v=1370';
import {picker} from './picker.js?v=1370';
import {read, write} from './store.js?v=1370';
import {tube} from './tube.js?v=1370';
import {wave} from './wave.js?v=1370';

const $ = id => document.getElementById(id);
const sections = {i:'Úvod', a:'Sloka', p:'Stupňování', b:'Refrén', c:'Mezihra', s:'Sólo',
                  k:'Zklidnění', u:'Gradace', d:'Vrchol', o:'Závěr', e:'Konec'};
const generation = 22, guests = 13, bands = 19;     // of the composer in the engine, the first one with two genres in a song and the first one where they are one band
const turns = rotation();
/** One genre writes a song and the others play in the same band. `asked` writes this one, otherwise they take turns by
 * their shares. A mix that has just been `chosen` begins with a song that is sung, if it has one. */
function newTrack(mix, asked, chosen) {
  const seeds = turns.seeds(mix, asked, chosen), song = {seed: seeds[0], mix, gen: generation};
  if (seeds.length > 1) open.set(song, seeds);
  return song;
}
const open = new WeakMap();     // new songs that can still have another seed, the engine knows whose words are the freshest
/** The genres that play a song, up to three. In songs from before version 1.26 nobody can say who plays what. */
const cast = song => song.gen >= guests && song.mix.length > 1 ? castOf(song.changes?.[0][1] ?? song.mix, song.seed, song.gen < bands ? 2 : 3) : [];
const same = (a,b) => a.seed === b.seed && JSON.stringify(a.changes ?? a.mix) === JSON.stringify(b.changes ?? b.mix);
/** One song, maybe with other shares on the way. */
const akin = (a,b) => a.seed === b.seed && (a.gen ?? 12) === (b.gen ?? 12) && JSON.stringify(a.changes?.[0][1] ?? a.mix) === JSON.stringify(b.changes?.[0][1] ?? b.mix);
const rainbow = families.map(family => ({color: byId.get(family.sign).color, share: 1 / families.length}));
function loadTracks(key) {
  const songs = read(key, []);
  return Array.isArray(songs) ? songs.filter(t => t?.title && validMix(t.mix) && t.mix.length && Number.isInteger(t.seed) &&
    (t.gen === undefined || Number.isInteger(t.gen) && t.gen > 0 && t.gen <= generation) &&
    (t.changes === undefined || Array.isArray(t.changes) && t.changes[0]?.[0] === 0 && t.changes.every(c => Number.isInteger(c?.[0]) && validMix(c[1])))) : [];
}
function button(id, name, icon) {
  const el = $(id);
  el.title = name;
  el.setAttribute('aria-label', name);
  if (icon) el.querySelector('use').setAttribute('href', '#i-' + icon);
}
function range(id, value) {
  const input = $(id);
  input.value = value;
  input.style.setProperty('--value', (100 * value / input.max) + '%');
}

const ring = orbit($('cover').querySelector('canvas'));
const die = dice($('dice').querySelector('canvas'));
const line = wave($('wave'));
const audio = player(receive);
const stored = read('mix', []);
const empty = () => !track.mix.length;
let track = newTrack(validMix(stored) ? stored : [], undefined, true);
let past = loadTracks('recent'), likes = loadTracks('likes');
let own = read('mixes', []);
own = Array.isArray(own) ? own.filter(m => typeof m?.name === 'string' && validMix(m.mix)) : [];
let playing = false, started = false, repeat = false, dragging = false;
let currentBar = 0, score, elapsed = 0, status = '', slow, noted, dealt;
let skilled = read('skilled', false);   // has already moved a divide in the mix
let voices = read('voices', true) !== false;   // wants to hear rap and singing
// The library is ordered by recency. Going back must not put a just-replayed
// song ahead of its own predecessor in the transport history.
const back = [...past].reverse();
let navigatingBack = false;

const parts = tube($('tube'), {
  remove: toggle,
  hold: on => audio.lean(null, on),
  moving(mix) {
    paint(mix);
    audio.lean(mix);
  },
  balance(mix) {
    if (!skilled) write('skilled', skilled = true);
    if (!started && track.seed !== dealt) return change(mix, playing);
    const [author] = cast(track), next = author && overtaken(author, track.changes?.[0][1] ?? track.mix, track.mix, mix);
    if (next) return change(mix, playing, next);
    // The song goes on, from the next bar with another balance. One that has not come yet is out of date.
    const at = audio.heard(), bar = score && at !== null ? barAt(at) : currentBar;
    const before = (track.changes ?? [[0, track.mix]]).filter(([from]) => !from || from <= bar);
    select({...track, mix, changes: [...before, [bar + 1, mix]]}, {bar, cue: 'bar'});
  },
  add: () => genres.focus(),
});
const genres = picker({toggle, play: mood => {
  if (sameMix(mood.mix, track.mix)) return playing || setPlaying(true);
  const undo = returning(), before = track.mix;
  change(mood.mix);
  // Somebody has put that mix together. Do not let one tap destroy it.
  if (before.length > 1 && !known(before)) note('Hraje ' + mood.name, 'Vrátit můj mix', undo);
}, forget(mood) {
  const before = own;
  keep(own.filter(m => m !== mood));
  note('Smazáno: ' + mood.name, 'Vrátit', () => keep(before));
}});
const known = mix => [...own, ...moods].some(mood => sameMix(mood.mix, mix));

/** Lights a genre or puts it out. */
function toggle(id) {
  const {name} = byId.get(id), {mix} = track, undo = returning();
  const alone = () => change([[id, 100]]);
  if (mix.some(([key]) => key === id)) {
    const rest = mix.filter(([key]) => key !== id);
    change(rest.length ? spread(rest, 100) : [], playing);
    note(rest.length ? 'Vyhozeno: ' + name : 'Ticho', 'Vrátit', undo);
  } else if (mix.length === most) {
    note('Do mixu se vejde pět žánrů.', 'Hrát jen ' + name, alone);
  } else {
    const share = Math.round(100 / (mix.length + 1));
    change([...(mix.length ? spread(mix, 100 - share) : []), [id, share]]);
    if (mix.length) note('Přidáno: ' + name, 'Hrát jen ' + name, alone);
  }
}
/** A new choice brings a new song, and a choice is meant to be heard. next: the genre that writes it. */
function change(mix, sound = true, next = claimed(track.mix, mix)) {
  if (!mix.length) return hush();
  select(newTrack(mix, next, true));
  if (sound && !playing) setPlaying(true);
}
/** The way back to exactly what is playing now. */
function returning() {
  const song = track, bar = currentBar, sound = playing;
  return () => {
    if (!song.mix.length) return hush();
    select(song, {bar});
    if (sound && !playing) setPlaying(true);
  };
}

/** Who plays in the bar that is being heard, in the order of the numbers that its notes carry. */
const company = () => score?.bars[currentBar]?.cast ?? cast(track);
const hue = id => byId.get(id).color;
/** Those of them in the order of the mix, from left to right, and a colour for each that differs from the others. */
function lineup(ids, mix = track.mix) {
  const order = [...new Set([...mix.map(([id]) => id), ...ids])].filter(id => ids.includes(id)), colors = apart(order.map(hue));
  return new Map(order.map((id, i) => [id, colors[i]]));
}
/** Whose bar it is: all of them play together. In songs from before version 1.32 the band had a guest for a while. */
function colorsOf({cast: ids, way}) {
  if (!ids.length) return undefined;
  const colors = lineup(ids);
  return (way === 'b' || 'sftu'.includes(way) ? ids : [ids[+(way === 'g')]]).map(id => colors.get(id));
}
/** Colours of the mix. The time line and the tube go through the genres in the same order. */
function paint(mix) {
  const [lead] = mix.reduce((a, b) => b[1] > a[1] ? b : a, [null, 0]), ids = company(), colors = lineup(ids, mix);
  document.documentElement.style.setProperty('--lead', lead ? hue(lead) : '#8a8ca3');
  // The first arc is on the left and the last one on the right, like their signs. Those who wait are at the bottom.
  const [left, ...others] = mix.filter(([id]) => colors.has(id));
  const around = left ? [...others.reverse(), ...mix.filter(([id]) => !colors.has(id)), left] : mix;
  ring.mix(mix.length ? around.map(([id, n]) => ({color: colors.get(id) ?? hue(id), share: n / 100})) : rainbow,
    left ? ids.map(id => around.findIndex(([key]) => key === id)) : []);
  line.colors(mix.map(([id, n]) => [byId.get(id).color, n / 100]));
}
/** A name that never breaks between two lines. */
const whole = id => byId.get(id).name.replaceAll(' ', '\u00a0');
/** Names of genres, each in its colour. */
function labels(ids, color = hue) {
  const box = document.createElement('span');
  box.className = 'labels';
  for (const id of ids) {
    const label = document.createElement('span');
    label.style.setProperty('--color', color(id));
    label.textContent = byId.get(id).name;
    box.append(label);
  }
  return box;
}
/** In the ring: the genres that play together, as equals. Those who wait for their song are small below. */
function crew(colors, mix) {
  const box = document.createElement('span');
  box.className = 'crew';
  for (const [id, color] of colors) {
    box.insertAdjacentHTML('beforeend', '<span>' + sign(id) + '</span>');
    box.lastChild.style.setProperty('--color', color);
  }
  const rest = mix.map(([id]) => id).filter(id => !colors.has(id)), later = lights(rest);
  later.classList.add('later');
  return [box, labels([...colors.keys()], id => colors.get(id)), ...(rest.length ? [later] : [])];
}
let shown;             // whose names are in the ring
function names(mix) {
  paint(mix);
  const ids = company(), colors = lineup(ids, mix), sorted = [...mix].sort((a, b) => b[1] - a[1]).map(([id]) => id);
  $('names').replaceChildren(...(colors.size ? crew(colors, mix) : mix.length ? [lights(mix.map(([id]) => id)), labels(sorted)] : ['Co chceš slyšet?']));
  $('names').dataset.count = colors.size ? 'crew' + colors.size : mix.length;
  const signs = [...$('names').querySelectorAll('.crew .sign')], order = [...colors.keys()];
  ring.dancers(ids.map(id => signs[order.indexOf(id)]).filter(Boolean));
  shown = String(ids);
}
function show(mix) {
  parts.show(mix);
  genres.show(mix);
  names(mix);
  $('clear').hidden = !mix.length;
  $('keep').hidden = mix.length < 2 || known(mix);
  $('coach').textContent = !mix.length ? 'Klepni na náladu, nebo si rozsviť vlastní žánry.'
    : mix.length === 1 ? 'Přidej další žánr a budou hrát spolu.'
    : !skilled ? 'Táhni za předěl a určíš, čeho bude víc.'
    : 'Podíly: ' + [...mix].sort((a, b) => b[1] - a[1]).map(([id, n]) => `${whole(id)}\u00a0${n}\u00a0%`).join('\u00a0· ');
  fit();
}
/** One line if it can be read, with smaller letters for several shares. Only long names get a second line. */
function fit() {
  for (const name of $('names').querySelectorAll('.crew + .labels span')) {
    name.style.fontSize = '';
    const text = document.createRange();
    text.selectNodeContents(name);
    const part = name.parentElement.clientWidth / text.getBoundingClientRect().width;
    if (part < 1) name.style.fontSize = Math.max(9, parseFloat(getComputedStyle(name).fontSize) * part - .1) + 'px';
  }
  const line = $('coach');
  line.style.fontSize = '';
  line.classList.remove('long');
  const room = line.clientWidth / line.scrollWidth, size = parseFloat(getComputedStyle(line).fontSize) * room - .1;
  if (room >= 1) return;
  if (size < 11) return void line.classList.add('long');
  // Where letters stand on whole pixels, the width does not follow their size exactly.
  for (let px = size; ; px -= .2) {
    line.style.fontSize = px + 'px';
    if (px < 10 || line.scrollWidth <= line.clientWidth) return;
  }
}
addEventListener('resize', fit);
document.fonts?.ready.then(fit);
/** Saved mixes stay in this browser. */
function keep(next) {
  own = next;
  write('mixes', own);
  genres.saved(own);
  genres.show(track.mix);
  $('keep').hidden = track.mix.length < 2 || known(track.mix);
}

// The running music stays until the new instruments are ready and gives way on its next beat.
function select(next, {bar = 0, cue = 'beat', back: backStep = false} = {}) {
  navigatingBack = backStep;
  started = false;
  track = next;
  score = null;
  currentBar = bar;
  show(track.mix);
  document.body.classList.remove('waiting');
  // Within a song the ear knows before the eye.
  document.body.classList.toggle('turning', playing && cue !== 'bar');
  $('status').classList.remove('error');
  $('next').disabled = $('previous').disabled = false;
  clearTimeout(slow);
  // A bar of slow music takes a while, too.
  if (playing) slow = setTimeout(() => setStatus('Načítám nástroje…'), cue === 'bar' ? 5000 : 700);
  write('mix', track.mix);
  saveButton();
  audio.prepare(track, bar, cue, open.has(track) ? {seeds: open.get(track), lately: turns.lately()} : undefined);
}
// Nothing is chosen: silence, and the player waits.
function hush() {
  clearTimeout(slow);
  track = {mix: []};
  score = null;
  show([]);
  started = playing = false;
  currentBar = elapsed = 0;
  audio.silence();
  ring.pause();
  line.score([], 0);
  document.body.classList.remove('turning');
  document.body.classList.add('waiting');
  $('title').textContent = 'Vyber náladu nebo žánr';
  setStatus('Skladby vznikají přímo tady, jedna za druhou a pokaždé jiné.');
  $('seek').disabled = $('next').disabled = true;
  $('previous').disabled = !back.length;
  playButton();
  write('mix', []);
  saveButton();
}
function roll() {
  const mix = chance(track.mix);
  die.roll(mix.map(([id]) => byId.get(id).color));
  change(mix);
}
function note(text, label = '', action) {
  clearTimeout(noted);
  const [words, button] = $('note').children;
  words.textContent = text;
  button.textContent = label;
  button.hidden = !label;
  button.onclick = () => { hide(); action(); };
  document.body.classList.add('noted');
  const hide = () => document.body.classList.remove('noted');
  noted = setTimeout(hide, label ? 5500 : 2600);
}
function setStatus(text) {
  if (text !== status) $('status').textContent = status = text;
}
function clock(value) {
  return Math.floor(value/60) + ':' + String(Math.floor(value%60)).padStart(2, '0');
}
function barAt(time) {
  let index = 0;
  while (index + 1 < score.bars.length && score.bars[index+1].start <= time) index++;
  return index;
}
// The engine writes B and B♭, Czech musicians read H and B.
function czechChord(name) {
  return name?.replace(/(^|\/)B(♭?)/g, (_, before, flat) => before + (flat ? 'B' : 'H'));
}
function position(value) {
  elapsed = value;
  currentBar = barAt(value);
  const bar = score.bars[currentBar];
  if (String(bar.cast) !== shown) { names(track.mix); fit(); }
  if (!dragging) {
    range('seek', value);
    line.at(value);
    document.body.style.setProperty('--done', value / score.duration);
    $('elapsed').textContent = clock(value);
    $('seek').setAttribute('aria-valuetext', clock(value) + ' z ' + clock(score.duration));
  }
  if (!dragging && (!playing || started)) {
    setStatus([sections[bar.section], bar.bpm + ' BPM', bar.chord && 'akord ' + czechChord(bar.chord)].filter(Boolean).join('  ·  '));
  }
}
function receive(data) {
  switch (data.type) {
    case 'score':
      score = data;
      track.seed = data.seed;
      open.delete(track);
      track.title = data.title;
      $('title').textContent = $('now').textContent = data.title;
      $('duration').textContent = clock(data.duration);
      $('seek').max = data.duration;
      $('seek').disabled = false;
      line.score(data.bars.map(bar => ({...bar, colors: colorsOf(bar)})), data.duration);
      $('voice').hidden = !data.voiced;
      position(score.bars[data.bar].start);
      saveButton();
      break;
    case 'loading':
      if (playing && started) setStatus('Načítám hudbu…');
      break;
    case 'started':
      started = true;
      if (track.seed !== dealt && !navigatingBack && track.gen >= guests) turns.heard(track.mix, track.seed, score.words);
      dealt = track.seed;
      ring.score(score.bars.map(({start, notes}) => {
        let list;
        return {start, notes: () => list ??= strokes(notes)};
      }));
      clearTimeout(slow);
      document.body.classList.remove('turning');
      if (!navigatingBack && back.length && akin(back.at(-1), track)) back[back.length - 1] = track;
      else if (!navigatingBack) {
        back.push(track);
        if (back.length > 60) back.shift();
      }
      navigatingBack = false;
      past = [track, ...past.filter(t => !akin(t,track))].slice(0, 60);
      write('recent', past);
      if ('mediaSession' in navigator && window.MediaMetadata) {
        navigator.mediaSession.metadata = new MediaMetadata({title:track.title, artist:'Music Generator'});
      }
      position(elapsed);
      if (playing) ring.play(audio.heard);
      break;
    case 'time':
      if (playing) ring.play(audio.heard);
      position(data.time);
      break;
    case 'ended':
      select(repeat ? track : newTrack(track.mix));
      break;
    case 'error':
      clearTimeout(slow);
      setPlaying(false);
      $('status').classList.add('error');
      setStatus('Hudbu se nepodařilo načíst. Zkus znovu přehrát.');
      break;
  }
}
function playButton() {
  button('play', playing ? 'Pozastavit' : 'Přehrát', playing ? 'pause' : 'play');
  if ('mediaSession' in navigator) navigator.mediaSession.playbackState = playing ? 'playing' : 'paused';
}
function setPlaying(value) {
  // There is nothing to play yet, so let the die choose. A choice starts the music.
  if (value && empty()) return roll();
  playing = value && !empty();
  playButton();
  if (empty()) return;
  $('status').classList.remove('error');
  document.body.classList.toggle('turning', playing && !started);
  if (playing) {
    if (!started) slow = setTimeout(() => setStatus('Načítám nástroje…'), 300);
    audio.play(track, currentBar);
  } else {
    clearTimeout(slow);
    audio.pause();
    ring.pause();
    if (score) position(elapsed);
  }
}
function openTrack(song, backStep = false) {
  select(song, {back: backStep});
}
function next() { if (!empty()) select(newTrack(track.mix)); }
function previous() {
  if (back.length && !empty() && same(track, back.at(-1))) back.pop();
  const last = back.at(-1) || track;
  if (!last.mix.length) return;
  const waiting = empty();
  openTrack(last, true);
  if (waiting) setPlaying(true);
}
$('dice').onclick = roll;
$('next').onclick = next;
$('previous').onclick = previous;
$('play').onclick = () => setPlaying(!playing);
// The same song with its rapper or singer, or the band alone.
function voice(on) {
  voices = on;
  audio.sing(on);
  $('voice').setAttribute('aria-pressed', on);
  button('voice', on ? 'Vypnout rap a zpěv' : 'Zapnout rap a zpěv', on ? 'voice' : 'silent');
}
voice(voices);
$('voice').onclick = () => {
  voice(!voices);
  write('voices', voices);
  if (track.mix.length) select(track, {bar: currentBar, cue: 'bar'});
};
$('repeat').onclick = () => {
  repeat = !repeat;
  $('repeat').setAttribute('aria-pressed', repeat);
};
$('seek').onkeydown = event => {
  const offset = {ArrowRight: 1, ArrowUp: 1, ArrowLeft: -1, ArrowDown: -1}[event.key];
  if (!offset || !score) return;
  event.preventDefault();
  select(track, {bar: Math.max(0, Math.min(score.bars.length - 1, currentBar + offset)), cue: 'now'});
};
$('seek').oninput = () => {
  dragging = true;
  const time = +$('seek').value;
  range('seek', time);
  line.at(time);
  $('elapsed').textContent = clock(time);
  if (score) setStatus(sections[score.bars[barAt(time)].section]);
};
$('seek').onchange = () => {
  dragging = false;
  if (score) select(track, {bar: barAt(+$('seek').value), cue: 'now'});
};
$('seek').onpointercancel = () => { dragging = false; };
document.addEventListener('keydown', e => {
  if (e.code === 'Space' && !e.repeat && !document.querySelector('dialog[open]') &&
      !e.target.closest('button,a,input')) {
    e.preventDefault();
    setPlaying(!playing);
  }
});
if ('mediaSession' in navigator) {
  for (const [action, handler] of Object.entries({
    play: () => setPlaying(true), pause: () => setPlaying(false), nexttrack: next, previoustrack: previous,
  })) {
    try { navigator.mediaSession.setActionHandler(action, handler); } catch { /* Optional OS controls. */ }
  }
}

let beforeMute = 100;
function volume(value) {
  if (value) beforeMute = value;
  range('volume',value);
  button('mute', value ? 'Ztlumit' : 'Zapnout zvuk',value ? 'speaker' : 'mute');
  audio.level(value / 100);
  write('loudness', value);
}
$('volume').oninput = () => volume(+$('volume').value);
$('mute').onclick = () => volume(+$('volume').value ? 0 : beforeMute);
// The slider used to begin at 80 and remembered it for everybody. Whoever never touched it hears the music in full now.
const kept = read('loudness', read('volume', 80) === 80 ? 100 : read('volume', 100));
volume(Math.max(0, Math.min(100, Number(kept) || 0)));

const liked = song => !!song.seed && likes.some(t => same(t,song));
function saveButton() {
  const saved = liked(track);
  $('save').disabled = !track.title;
  $('save').setAttribute('aria-pressed', saved);
  button('save', saved ? 'Odebrat z oblíbených' : 'Uložit skladbu do oblíbených');
  $('save').querySelector('small').textContent = saved ? 'Uloženo' : 'Uložit';
}
function save(song) {
  likes = liked(song) ? likes.filter(t => !same(t,song)) : [song, ...likes];
  write('likes',likes);
  saveButton();
}
$('save').onclick = () => save(track);
function library(favorites) {
  $('likes').setAttribute('aria-pressed', favorites);
  $('recent').setAttribute('aria-pressed', !favorites);
  const list = $('tracks');
  list.replaceChildren();
  for (const song of favorites ? likes : past) {
    const row = document.createElement('div');
    row.className = 'song';
    row.innerHTML = '<button class="open"><span class="song-name"></span></button>' +
      '<button class="heart"><svg><use href="#i-heart"/></svg></button>';
    const description = document.createElement('small');
    const crew = [...lineup(cast(song), song.mix).keys()];
    description.textContent = crew.length ? crew.map(whole).join(' + ')
      : song.mix.map(([id,n]) => whole(id) + '\u00a0' + n + '\u00a0%').join('\u00a0· ');
    row.querySelector('.song-name').append(song.title, description);
    row.firstChild.prepend(lights(crew.length ? crew : [...song.mix].sort((a,b) => b[1] - a[1]).slice(0, 3).map(([id]) => id)));
    row.querySelector('.open').onclick = () => {
      $('collection').close();
      openTrack(song);
      setPlaying(true);
    };
    const heart = row.querySelector('.heart');
    heart.setAttribute('aria-pressed', liked(song));
    heart.setAttribute('aria-label', (liked(song) ? 'Odebrat z oblíbených ' : 'Uložit do oblíbených ') + song.title);
    heart.onclick = () => { save(song); library(favorites); };
    list.append(row);
  }
  if (!list.childElementCount) list.textContent = favorites ?
    'Když se ti skladba líbí, klepni na srdce vedle ovládání. Najdeš ji tady a kdykoli si ji pustíš znovu.' : 'Tady bude všechno, co ti zahrálo.';
}
$('likes').onclick = () => library(true);
$('recent').onclick = () => library(false);
$('library').onclick = () => { library(true); $('collection').showModal(); };
for (const dialog of document.querySelectorAll('dialog')) {
  for (const close of dialog.querySelectorAll('.close')) close.onclick = () => dialog.close();
  dialog.onclick = e => {
    if (e.target !== dialog) return;
    const rect = dialog.getBoundingClientRect();
    if (e.clientX < rect.left || e.clientX > rect.right || e.clientY < rect.top || e.clientY > rect.bottom)
      dialog.close();
  };
}

$('cover').onclick = () => genres.focus();
$('clear').onclick = () => {
  const undo = returning();
  change([]);
  note('Ticho', 'Vrátit', undo);
};
$('keep').onclick = () => {
  const names = [...track.mix].sort((a,b) => b[1] - a[1]).map(([id]) => byId.get(id).name);
  $('mixName').value = names.slice(0, 2).join(' + ');
  $('naming').returnValue = '';
  $('naming').showModal();
  $('mixName').select();
};
$('naming').onclose = () => {
  const name = $('mixName').value.trim();
  if ($('naming').returnValue !== 'save' || !name || empty()) return;
  keep([{name, mix: track.mix}, ...own.filter(m => m.name !== name)]);
  note('Mix najdeš mezi náladami.');
};

// On a small screen the bar at the bottom names the piece once its title scrolls away.
new IntersectionObserver(([entry]) => document.body.classList.toggle('away', !entry.isIntersecting)).observe($('title'));

genres.saved(own);
if (empty()) hush();
else select(track);
