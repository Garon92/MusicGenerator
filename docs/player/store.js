// What the listener keeps in this browser.
export function read(key, fallback) {
  try { return JSON.parse(localStorage.getItem('musicgenerator.' + key)) ?? fallback; }
  catch { return fallback; }
}

export function write(key, value) {
  try { localStorage.setItem('musicgenerator.' + key, JSON.stringify(value)); }
  catch {
    document.getElementById('storage').textContent =
      'Prohlížeč nepovolil uložení. Skladby tu zůstanou jen do zavření stránky.';
  }
}
