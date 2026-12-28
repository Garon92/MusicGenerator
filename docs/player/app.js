import {player} from './audio.js?v=123a';
import {byId, mixer} from './mixer.js?v=123a';
import {orbit} from './orbit.js?v=123a';

const $ = id => document.getElementById(id);
const sections = {i:'Úvod', a:'Sloka', p:'Stupňování', b:'Refrén', c:'Mezihra', s:'Sólo',
                  k:'Zklidnění', u:'Gradace', d:'Vrchol', o:'Závěr', e:'Konec'};
const defaultMix = [['synthwave',65],['techno',20],['ambient',15]];
const newTrack = mix => ({seed: Math.floor(Math.random() * 2147483647) + 1, mix});
const same = (a,b) => a.seed === b.seed && JSON.stringify(a.mix) === JSON.stringify(b.mix);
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
const audio = player(receive);
const stored = read('mix', null);
let track = newTrack(validMix(stored) ? stored : defaultMix);
let past = loadTracks('recent'), likes = loadTracks('likes');
let playing = false, started = false, repeat = false, dragging = false;
let currentBar = 0, score, elapsed = 0, status = '';
// The library is ordered by recency. Going back must not put a just-replayed
// song ahead of its own predecessor in the transport history.
const back = [...past].reverse();
let navigatingBack = false;
const showMix = mixer((mix, adjust) => {
  const next = adjust ? {...track, mix} : newTrack(mix);
  select(next, adjust ? currentBar : 0);
}, ring);

function select(next, bar = 0, backStep = false) {
  navigatingBack = backStep;
  started = false;
  track = next;
  score = null;
  currentBar = bar;
  if (document.activeElement !== $('seek')) $('seek').disabled = true;
  $('status').classList.remove('error');
  setStatus('Připravuji skladbu…');
  if (!bar) {
    $('title').textContent = track.title || 'Nová skladba';
    range('seek', 0);
    $('elapsed').textContent = '0:00';
    $('duration').textContent = '–:––';
  }
  write('mix', track.mix);
  saveButton();
  audio.prepare(track, bar);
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
    setStatus([sections[bar.section], bar.bpm + ' BPM', bar.chord].filter(Boolean).join('  ·  '));
  }
}
function receive(data, analyser) {
  switch (data.type) {
    case 'score':
      score = data;
      track.title = data.title;
      $('title').textContent = data.title;
      $('duration').textContent = clock(data.duration);
      $('seek').max = data.duration;
      $('seek').disabled = false;
      position(score.bars[data.bar].start);
      saveButton();
      break;
    case 'loading':
      if (playing) setStatus(started ? 'Načítám hudbu…' : 'Načítám nástroje…');
      break;
    case 'started':
      started = true;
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
      setPlaying(false);
      $('status').classList.add('error');
      setStatus('Hudbu se nepodařilo načíst. Zkus znovu přehrát.');
      break;
  }
}
function setPlaying(value) {
  playing = value;
  button('play', value ? 'Pozastavit' : 'Přehrát', value ? 'pause' : 'play');
  $('status').classList.remove('error');
  if ('mediaSession' in navigator) navigator.mediaSession.playbackState = playing ? 'playing' : 'paused';
  if (playing) {
    if (!started) setStatus('Připravuji hudbu…');
    audio.play(track, currentBar);
  } else {
    audio.pause();
    ring.pause();
    if (score) position(elapsed);
  }
}
function openTrack(song) {
  showMix(song.mix, song.mix.length === 1);
  select(song);
}
function next() { select(newTrack(track.mix)); }
function previous() {
  if (back.length && same(track, back.at(-1))) back.pop();
  const last = back.at(-1) || track;
  showMix(last.mix, last.mix.length === 1);
  select(last, 0, true);
}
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
  select(track, Math.max(0, Math.min(score.bars.length - 1, currentBar + offset)));
};
$('seek').oninput = () => {
  dragging = true;
  const time = +$('seek').value;
  range('seek', time);
  $('elapsed').textContent = clock(time);
};
$('seek').onchange = () => {
  dragging = false;
  if (score) select(track, barAt(+$('seek').value));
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

const liked = song => likes.some(t => same(t,song));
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
    row.innerHTML = '<button class="open"><svg><use href="#i-play"/></svg><span></span></button>' +
      '<button class="heart"><svg><use href="#i-heart"/></svg></button>';
    const description = document.createElement('small');
    description.textContent = song.mix.map(([id,n]) => byId.get(id).name + ' ' + n + ' %').join(' · ');
    row.querySelector('span').append(song.title, description);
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

showMix(track.mix, track.mix.length === 1);
select(track);
