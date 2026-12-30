import {player} from './audio.js?v=130a';
import {chance, dice} from './dice.js?v=130a';
import {castOf, claimed, rotation} from './cast.js?v=130a';
import {byId, families, lights, moods, most, sameMix, sign, spread, validMix} from './genres.js?v=130a';
import {orbit, strokes, apart} from './orbit.js?v=130a';
import {picker} from './picker.js?v=130a';
import {read, write} from './store.js?v=130a';
import {tube} from './tube.js?v=130a';
import {wave} from './wave.js?v=130a';

const $ = id => document.getElementById(id);
const sections = {i:'Úvod', a:'Sloka', p:'Stupňování', b:'Refrén', c:'Mezihra', s:'Sólo',
                  k:'Zklidnění', u:'Gradace', d:'Vrchol', o:'Závěr', e:'Konec'};
const generation = 17, guests = 13;     // of the composer in the engine, and the first one with a leader and a guest
const turns = rotation();
/** One genre leads a song and another one comes as its guest. `asked` leads now, otherwise they take turns by their shares.
 * A mix that has just been `chosen` begins with a song that is sung, if it has one. */
const newTrack = (mix, asked, chosen) => ({seed: turns.seed(mix, asked, chosen), mix, gen: generation});
/** [leader, first guest]. In songs from before version 1.26 all the genres played at once. */
const cast = song => song.gen >= guests && song.mix.length > 1 ? castOf(song.changes?.[0][1] ?? song.mix, song.seed) : [];
const same = (a,b) => a.seed === b.seed && JSON.stringify(a.changes ?? a.mix) === JSON.stringify(b.changes ?? b.mix);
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
  moving: paint,
  balance(mix) {
    if (!skilled) write('skilled', skilled = true);
    const [leader] = cast(track), asked = claimed(track.mix, mix, leader);
    if (asked && asked !== leader || !started) {
      // The largest share takes the lead at once, with a band of its own.
      const undo = returning();
      change(mix, playing);
      if (asked) note('Teď vede ' + byId.get(asked).name, 'Vrátit', undo);
      return;
    }
    const before = (track.changes ?? [[0, track.mix]]).filter(([bar]) => !bar || bar <= currentBar);
    select({...track, mix, changes: [...before, [currentBar + 1, mix]]}, {bar: currentBar, cue: 'bar'});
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
    if (mix.length) note('Teď vede ' + name, 'Hrát jen ' + name, alone);
  }
}
/** A new choice brings a new song, and a choice is meant to be heard. */
function change(mix, sound = true) {
  if (!mix.length) return hush();
  select(newTrack(mix, claimed(track.mix, mix, cast(track)[0]), true));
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

/** [leader, guest] in the bar that is being heard. Several guests take turns, and until the song is written only the first one is known. */
const duo = () => score?.bars[currentBar]?.cast ?? cast(track);
const hue = id => byId.get(id).color, beside = (leader, guest) => apart(hue(leader), hue(guest));
/** Whose bar it is: the band's, the guest's on the stage, or both. */
function colorsOf({cast: [leader, guest], way}) {
  if (!guest) return undefined;
  return way === 'g' ? [beside(leader, guest)] : 'sftu'.includes(way) ? [hue(leader), beside(leader, guest)] : [hue(leader)];
}
/** Colours of the mix. The time line and the tube go through the genres in the same order. */
function paint(mix) {
  const [leader, guest] = duo();
  const lead = leader ?? mix.reduce((a, b) => b[1] > a[1] ? b : a, [null, 0])[0];
  document.documentElement.style.setProperty('--lead', lead ? byId.get(lead).color : '#8a8ca3');
  // The leader's arc is on the left and the guest's on the right, like their signs.
  const side = ([id]) => id === guest ? 0 : id === leader ? 2 : 1;
  const arcs = (guest ? [...mix].sort((a, b) => side(a) - side(b)) : mix).map(([id, n]) => ({color: byId.get(id).color, share: n / 100}));
  if (guest) ring.mix(arcs, arcs.length - 1, 0); else ring.mix(mix.length ? arcs : rainbow);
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
/** In the ring: the leading genre and its guest, those who wait for their song below. */
function pair([leader, guest], mix) {
  const color = id => id === guest ? beside(leader, guest) : hue(id);
  const box = document.createElement('span');
  box.className = 'pair';
  for (const [id, role] of [[leader, 'vede'], [guest, 'host']]) {
    box.insertAdjacentHTML('beforeend', '<span>' + sign(id) + '<small></small></span>');
    box.lastChild.style.setProperty('--color', color(id));
    box.lastChild.lastChild.textContent = role;
  }
  const rest = mix.map(([id]) => id).filter(id => id !== leader && id !== guest), later = lights(rest);
  later.classList.add('later');
  later.prepend('potom');
  return [box, labels([leader, guest], color), ...(rest.length ? [later] : [])];
}
let shown;             // whose names are in the ring
function names(mix) {
  paint(mix);
  const two = duo(), ids = [...mix].sort((a, b) => b[1] - a[1]).map(([id]) => id);
  $('names').replaceChildren(...(two.length ? pair(two, mix) : mix.length ? [lights(mix.map(([id]) => id)), labels(ids)] : ['Co chceš slyšet?']));
  $('names').dataset.count = two.length ? 'two' : mix.length;
  ring.dancers([...$('names').querySelectorAll('.pair .sign')]);
  shown = String(two);
}
function show(mix) {
  parts.show(mix);
  genres.show(mix);
  names(mix);
  $('clear').hidden = !mix.length;
  $('keep').hidden = mix.length < 2 || known(mix);
  $('coach').textContent = !mix.length ? 'Klepni na náladu, nebo si rozsviť vlastní žánry.'
    : mix.length === 1 ? 'Přidej další žánr. Budou se ve skladbě střídat i hrát spolu.'
    : !skilled ? 'Táhni za předěl a určíš, čeho bude víc.'
    : 'Podíly: ' + [...mix].sort((a, b) => b[1] - a[1]).map(([id, n]) => `${whole(id)}\u00a0${n}\u00a0%`).join('\u00a0· ');
  fit();
}
/** One line if it can be read, with smaller letters for several shares. Only long names get a second line. */
function fit() {
  for (const name of $('names').querySelectorAll('.pair + .labels span')) {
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
  document.body.classList.toggle('turning', playing);
  $('status').classList.remove('error');
  $('next').disabled = $('previous').disabled = false;
  clearTimeout(slow);
  if (playing) slow = setTimeout(() => setStatus('Načítám nástroje…'), 700);
  write('mix', track.mix);
  saveButton();
  audio.prepare(track, bar, cue);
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
      if (track.seed !== dealt && !navigatingBack && track.gen >= guests) turns.heard(track.mix, track.seed);
      dealt = track.seed;
      ring.score(score.bars.map(({start, notes}) => {
        let list;
        return {start, notes: () => list ??= strokes(notes)};
      }));
      clearTimeout(slow);
      document.body.classList.remove('turning');
      if (!navigatingBack && (!back.length || !same(back.at(-1), track))) {
        back.push(track);
        if (back.length > 60) back.shift();
      }
      navigatingBack = false;
      past = [track, ...past.filter(t => !same(t,track))].slice(0, 60);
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

let beforeMute = 80;
function volume(value) {
  if (value) beforeMute = value;
  range('volume',value);
  button('mute', value ? 'Ztlumit' : 'Zapnout zvuk',value ? 'speaker' : 'mute');
  audio.level(value / 100);
  write('volume', value);
}
$('volume').oninput = () => volume(+$('volume').value);
$('mute').onclick = () => volume(+$('volume').value ? 0 : beforeMute);
volume(Math.max(0, Math.min(100, Number(read('volume',80)) || 0)));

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
    const two = cast(song);
    description.textContent = two.length ? two.map(whole).join('\u00a0· host\u00a0')
      : song.mix.map(([id,n]) => whole(id) + '\u00a0' + n + '\u00a0%').join('\u00a0· ');
    row.querySelector('.song-name').append(song.title, description);
    row.firstChild.prepend(lights(two.length ? two : [...song.mix].sort((a,b) => b[1] - a[1]).slice(0, 3).map(([id]) => id)));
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
