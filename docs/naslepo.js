"use strict";

const volba = new URLSearchParams(location.search).get("archiv");
const archiv = volba === "117" || volba === "118";
const sada = archiv ? volba : "119";
const slozka = `ukazky/${sada}/`;
const verze = sada === "117" ? ["1.16", "1.17.1"] :
              sada === "118" ? ["1.17.1", "1.18.0"] : ["1.18.0", "1.19.0"];
const revize = sada === "117" ? "?v=171" : sada === "118" ? "?v=180" : "?v=190";
const $ = id => document.getElementById(id);
if (archiv) {
  $("srovnani").textContent = verze.join(" a ");
  $("archiv").textContent = "Přejít na nové ukázky z verzí 1.18.0 a 1.19.0";
  $("archiv").href = "naslepo.html";
  document.querySelector("h1").textContent = "Archiv poslechu";
}
const strany = [...document.querySelectorAll(".strana")];
const vyber = $("vyber").querySelector("select");
const vysledek = $("vysledek");
let dvojice = [], index = 0, strana = 0;
let zvuk, nacteni, zdroj, zesileni, zacatek, poloha = 0, snimek;
let pozadavek = 0, cekam = false;

function nahravka(i) {
  return dvojice[index].otocit ? 1 - i : i;
}

function odhal(ukaz) {
  const d = dvojice[index];
  vysledek.hidden = !ukaz;
  $("odhal").setAttribute("aria-expanded", String(ukaz));
  $("odhal").querySelector("span").textContent = ukaz ? "Skrýt" : "Odhalit";
  vysledek.querySelector("h2").textContent = ukaz ? d.label : "";
  vysledek.querySelectorAll(".dvojice > div").forEach((el, i) => {
    const k = nahravka(i);
    el.querySelector("b").textContent = ukaz ? "AB"[i] + " · verze " + verze[k] : "";
    el.querySelector("span").textContent = ukaz ? d.bpm[k].toLocaleString("cs-CZ") + " BPM" : "";
  });
  // The manifest counts elapsed bars, listeners count the first bar as one.
  vysledek.querySelector("p").textContent = ukaz ?
    "Od " + (d.bar + 1) + ". taktu · Číslo skladby (seed) " + d.seed : "";
}

function cas(t) {
  return Math.floor(t / 60) + ":" + String(Math.floor(t % 60)).padStart(2, "0");
}

function pozice() {
  return zdroj ? Math.min(dvojice[index].seconds, zvuk.currentTime - zacatek) : poloha;
}

function ukazCas() {
  const t = pozice();
  $("posun").value = t;
  $("posun").setAttribute("aria-valuetext", cas(t));
  $("cas").textContent = cas(t);
  $("prubeh").setAttribute("width", 480 * t / dvojice[index].seconds);
  if (zdroj) snimek = requestAnimationFrame(ukazCas);
}

function tlacitka() {
  $("stav").textContent = cekam ? "Načítám zvuk…" : "";
  strany.forEach((tl, i) => {
    const hraje = i === strana && Boolean(zdroj || cekam);
    tl.setAttribute("aria-pressed", String(hraje));
    tl.setAttribute("aria-label", (hraje ? "Pozastavit " : "Přehrát ") + "AB"[i]);
  });
}

// Read only the chosen half. Before playback the scale shows neutral ticks.
function vlna(data) {
  let cesta = "";
  for (let i = 0; i < 80; i++) {
    const pulka = data ? data[i] : i % 5 === 0 ? 9 : 4;
    cesta += "M" + (3 + 6 * i) + " " + (26 - pulka) + "v" + (2 * pulka);
  }
  $("vlna").setAttribute("d", cesta);
  $("barva").setAttribute("stroke", strana ? "var(--b)" : "var(--a)");
}

function obalka(buffer, sekundy, cast) {
  const vzorky = buffer.getChannelData(0);
  const krok = sekundy * buffer.sampleRate / 80;
  return Array.from({length: 80}, (_, i) => {
    const od = Math.round((80 * cast + i) * krok);
    const doPozice = Math.min(vzorky.length, Math.round(od + krok));
    let spicka = 0;
    for (let j = od; j < doPozice; j += 8) spicka = Math.max(spicka, Math.abs(vzorky[j]));
    return Math.max(2, Math.round(23 * Math.sqrt(spicka)));
  });
}

function zastav() {
  ++pozadavek;
  cekam = false;
  cancelAnimationFrame(snimek);
  if (zdroj) {
    poloha = pozice();
    zdroj.onended = null;
    const ted = zvuk.currentTime;
    zesileni.gain.cancelScheduledValues(ted);
    zesileni.gain.setValueAtTime(zesileni.gain.value, ted);
    zesileni.gain.linearRampToValueAtTime(0, ted + 0.006);
    zdroj.stop(ted + 0.006);
    zdroj = null;
  }
  tlacitka();
}

async function nacti(d) {
  const odpoved = await fetch(slozka + d.file + revize);
  if (!odpoved.ok) throw Error();
  const buffer = await zvuk.decodeAudioData(await odpoved.arrayBuffer());
  if (buffer.duration < 2 * d.seconds - 0.1) throw Error();
  return {buffer, vlny: [0, 1].map(k => obalka(buffer, d.seconds, k))};
}

async function hraj(i, od = pozice()) {
  zastav();
  const d = dvojice[index], cislo = pozadavek;
  strana = i;
  poloha = od >= d.seconds ? 0 : od;
  cekam = true;
  tlacitka();
  ukazCas();
  try {
    // Unlock the output in the click handler, before awaiting the file.
    zvuk ??= new (window.AudioContext || window.webkitAudioContext)();
    const pripraven = zvuk.resume();
    nacteni ??= nacti(d);
    const [{buffer, vlny}] = await Promise.all([nacteni, pripraven]);
    if (cislo !== pozadavek) return;

    const k = nahravka(i);
    vlna(vlny[k]);
    const dalsi = zvuk.createBufferSource();
    dalsi.buffer = buffer;
    zesileni = zvuk.createGain();
    dalsi.connect(zesileni);
    zesileni.connect(zvuk.destination);
    const ted = zvuk.currentTime;
    const delka = d.seconds - poloha;
    const nabeh = Math.min(0.006, delka / 2);
    zesileni.gain.setValueAtTime(0, ted);
    zesileni.gain.linearRampToValueAtTime(1, ted + nabeh);
    zesileni.gain.setValueAtTime(1, ted + delka - nabeh);
    zesileni.gain.linearRampToValueAtTime(0, ted + delka);
    dalsi.onended = () => {
      if (zdroj !== dalsi) return;
      zdroj = null;
      poloha = d.seconds;
      cancelAnimationFrame(snimek);
      tlacitka();
      ukazCas();
    };
    // Scheduling the duration in audio time keeps A from running into B
    // even if the display sleeps or the browser slows down animation frames.
    dalsi.start(ted, k * d.seconds + poloha, delka);
    zdroj = dalsi;
    zacatek = ted - poloha;
    cekam = false;
    tlacitka();
    ukazCas();
  } catch {
    if (cislo !== pozadavek) return;
    nacteni = null;
    zastav();
    $("stav").textContent = "Zvuk se nepodařilo přehrát. Zkus znovu A nebo B, případně jiný prohlížeč.";
  }
}

function prejdi(i) {
  zastav();
  nacteni = null;
  index = (i + dvojice.length) % dvojice.length;
  strana = poloha = 0;
  $("poradi").textContent = "Dvojice " + (index + 1) + " / " + dvojice.length;
  $("posun").max = dvojice[index].seconds;
  $("delka").textContent = cas(dvojice[index].seconds);
  vyber.value = "";
  odhal(false);
  vlna();
  ukazCas();
}

function zamichej() {
  for (let i = dvojice.length - 1; i > 0; --i) {
    const j = Math.floor(Math.random() * (i + 1));
    [dvojice[i], dvojice[j]] = [dvojice[j], dvojice[i]];
  }
  for (const d of dvojice) d.otocit = Math.random() < 0.5;
  $("vyber").open = false;
  prejdi(0);
}

strany.forEach((tl, i) => tl.onclick = () => {
  if (i === strana && (zdroj || cekam)) zastav();
  else hraj(i);
});
$("znovu").onclick = () => hraj(strana, 0);
$("odhal").onclick = () => {
  odhal(vysledek.hidden);
  if (!vysledek.hidden) vysledek.scrollIntoView({block: "nearest"});
};
$("predchozi").onclick = () => prejdi(index - 1);
$("dalsi").onclick = () => prejdi(index + 1);
$("los").onclick = zamichej;
$("posun").oninput = () => {
  const t = $("posun").valueAsNumber;
  if ((zdroj || cekam) && t < dvojice[index].seconds) hraj(strana, t);
  else {
    zastav();
    poloha = t;
    ukazCas();
  }
};
vyber.onchange = () => {
  const i = dvojice.findIndex(d => d.file === vyber.value);
  if (i < 0) return;
  $("vyber").open = false;
  prejdi(i);
  strany[0].focus();
};
window.addEventListener("pagehide", zastav);

async function priprav() {
  $("stav").textContent = "Načítám dvojice…";
  try {
    const odpoved = await fetch(slozka + "index.json" + revize);
    if (!odpoved.ok) throw Error();
    dvojice = await odpoved.json();
    if (!dvojice.length || dvojice.some(d => !d.file || !d.label || !(d.seconds > 0) ||
        d.bpm?.length !== 2 || !d.bpm.every(Number.isFinite))) throw Error();
    zamichej();
    $("prehravac").disabled = $("los").disabled = false;
    // Keep names out of the controls until the listener asks for the list.
    $("vyber").ontoggle = () => {
      if (!$("vyber").open || !vyber.disabled) return;
      for (const mix of [false, true]) {
        const skupina = document.createElement("optgroup");
        skupina.label = mix ? "Mixy" : "Žánry";
        const polozky = dvojice.filter(d => d.mix === mix).sort((a, b) => a.label.localeCompare(b.label, "cs"));
        for (const d of polozky) skupina.append(new Option(d.label, d.file));
        vyber.append(skupina);
      }
      vyber.disabled = false;
    };
    if ($("vyber").open) $("vyber").ontoggle();
  } catch {
    $("stav").textContent = "Seznam ukázek se nepodařilo načíst. Obnov stránku a zkus to znovu.";
  }
}
priprav();
