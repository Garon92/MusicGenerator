import createGenerator from './generator.js?v=128a';

// Decodes parts of one instrument at a time for worker.js.
let api;
self.onmessage = async ({data: {module, data, from, frames}}) => {
  if (module) {
    api = createGenerator({
      instantiateWasm(imports, done) {
        WebAssembly.instantiate(module, imports).then(done);
        return {};
      },
    });
    return;
  }
  const m = await api;
  let channels = self.channels;
  if (data) {
    const place = m._mg_buffer(data.length);  // may grow the memory and detach the old view
    m.HEAPU8.set(data, place);
    channels = self.channels = m._mg_part_open();
  }
  const at = channels && m._mg_part(from, frames);
  if (!at) return postMessage(null);
  const pcm = m.HEAPU8.slice(at, at + frames * channels * 2);
  postMessage(pcm, [pcm.buffer]);
};
