import {player} from './audio.js?v=124e';
import {chance, dice} from './dice.js?v=124e';
import {byId, mixer, sign} from './mixer.js?v=124e';
import {orbit} from './orbit.js?v=124e';

const $ = id => document.getElementById(id);
const sections = {i:'Úvod', a:'Sloka', p:'Stupňování', b:'Refrén', c:'Mezihra', s:'Sólo',
                  k:'Zklidnění', u:'Gradace', d:'Vrchol', o:'Závěr', e:'Konec'};
const defaultMix = [['synthwave',65],['techno',20],['ambient',15]];
const newTrack = mix => ({seed: Math.floor(Math.random() * 2147483647) + 1, mix});
const same = (a,b) => a.seed === b.seed && JSON.stringify(a.mix) === JSON.stringify(b.mix);
// Nothing chosen is a valid state of the player, but never a track.
const validMix = mix => Array.isArray(mix) && mix.length <= 5 && mix.every(e =>
  Array.isArray(e) && byId.has(e[0]) && Number.isInteger(e[1]) && e[1] > 0) &&
  mix.reduce((n,e) => n + e[1],0) === 100;
function read(key, fallback) {
  try { return JSON.parse(localStorage.getItem('musicgenerator.' + key)) ?? fallback; }
  catch { return fallback; }
}
function write(key, value) {
  try { localStorage.setItem('musicgenerator.' + key, JSON.stringify(value)); }
  catch { $('storage').textContent = 'Prohlížeč nepovolil uložení. Skladby tu zůstanou jen do zavření stránky.'; }
}
function loadTracks(key) {
  const songs = read(key, []);
  return Array.isArray(songs) ? songs.filter(t => t?.title && validMix(t.mix) && Number.isInteger(t.seed)) : [];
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
const audio = player(receive);
const stored = read('mix', null);
const empty = () => !track.mix.length;
let track = newTrack(Array.isArray(stored) && (!stored.length || validMix(stored)) ? stored : defaultMix);
let past = loadTracks('recent'), likes = loadTracks('likes');
let playing = false, started = false, repeat = false, dragging = false;
let currentBar = 0, score, elapsed = 0, status = '', slow, noted;
// The library is ordered by recency. Going back must not put a just-replayed
// song ahead of its own predecessor in the transport history.
const back = [...past].reverse();
let navigatingBack = false;
const genres = mixer({
  ring,
  change(mix) {
    if (!mix.length) return hush();
    const waiting = empty();
    select(newTrack(mix));
    // An empty player only waits for a genre.
    if (waiting) setPlaying(true);
  },
  balance: mix => select({...track, mix}, {bar: currentBar, cue: 'bar'}),
  full: () => note('Víc než pět žánrů se do mixu nevejde. Nějaký nejdřív vyhoď.'),
});

// The running music stays until the new instruments are ready and gives way on its next beat.
function select(next, {bar = 0, cue = 'beat', back: backStep = false} = {}) {
  navigatingBack = backStep;
  started = false;
  track = next;
  score = null;
  currentBar = bar;
  document.body.classList.remove('waiting');
  $('status').classList.remove('error');
  $('next').disabled = false;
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
  started = playing = false;
  currentBar = 0;
  audio.silence();
  ring.pause();
  document.body.classList.add('waiting');
  $('title').textContent = 'Ticho';
  setStatus('Rozsviť si žánr nebo hoď kostkou.');
  $('seek').disabled = $('next').disabled = true;
  range('seek', 0);
  $('elapsed').textContent = $('duration').textContent = '–:––';
  playButton();
  write('mix', []);
  saveButton();
}
function roll() {
  const mix = chance(track.mix);
  die.roll(mix.map(([id]) => byId.get(id).color));
  genres.update(mix);
  if (!playing) setPlaying(true);
}
function note(text) {
  clearTimeout(noted);
  document.body.classList.add('noted');
  $('note').textContent = text;
  noted = setTimeout(() => document.body.classList.remove('noted'), 2600);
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
  if (!dragging) {
    range('seek', value);
    $('elapsed').textContent = clock(value);
    $('seek').setAttribute('aria-valuetext', clock(value) + ' z ' + clock(score.duration));
  }
  if (!playing || started) {
    setStatus([sections[bar.section], bar.bpm + ' BPM', czechChord(bar.chord)].filter(Boolean).join('  ·  '));
  }
}
function receive(data, analyser) {
  switch (data.type) {
    case 'score':
      score = data;
      track.title = data.title;
      $('title').textContent = $('now').textContent = data.title;
      $('duration').textContent = clock(data.duration);
      $('seek').max = data.duration;
      $('seek').disabled = false;
      position(score.bars[data.bar].start);
      saveButton();
      break;
    case 'loading':
      if (playing && started) setStatus('Načítám hudbu…');
      break;
    case 'started':
      started = true;
      clearTimeout(slow);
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
      if (playing) ring.play(analyser);
      break;
    case 'time':
      if (playing) ring.play(analyser);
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
  genres.show(song.mix);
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
  $('elapsed').textContent = clock(time);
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
  button('save', saved ? 'Odebrat z oblíbených' : 'Uložit do oblíbených');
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
    row.innerHTML = '<button class="open"><span class="lights"></span><span class="song-name"></span></button>' +
      '<button class="heart"><svg><use href="#i-heart"/></svg></button>';
    const description = document.createElement('small');
    description.textContent = song.mix.map(([id,n]) => byId.get(id).name + '\u00a0' + n + '\u00a0%').join(' · ');
    row.querySelector('.song-name').append(song.title, description);
    for (const [id] of [...song.mix].sort((a,b) => b[1] - a[1]).slice(0, 3)) {
      row.querySelector('.lights').insertAdjacentHTML('beforeend', sign(id));
      row.querySelector('.lights').lastChild.style.setProperty('--color', byId.get(id).color);
    }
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
    'Klepnutím na srdíčko u přehrávače si sem uložíš skladbu.' : 'Tady najdeš poslední přehrané skladby.';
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

// On a small screen the bar at the bottom names the piece once its title scrolls away.
new IntersectionObserver(([entry]) => document.body.classList.toggle('away', !entry.isIntersecting)).observe($('title'));

genres.show(track.mix);
if (empty()) hush();
else {
  setStatus('Připraveno');
  select(track);
}
