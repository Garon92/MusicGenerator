// The first Play click unlocks Web Audio. Score previews need only the Wasm
// module. No sample downloads or live audio context before that click.
export function player(receive) {
  let worker, context, output, analyser, gain, ready;
  let scoreReady = false, early = [];
  let revision = 0, running = false, volume = .8;

  function reset(error) {
    if (error) console.error(error);
    revision++;
    running = false;
    worker?.terminate();
    context?.close();
    worker = context = ready = output = analyser = gain = null;
    receive({type: 'error'});
  }

  function message({data}) {
    if (data.id !== revision) return;
    if (data.type === 'error') return reset();
    // Metadata and audio come from different ports with independent clocks.
    if (!scoreReady && data.type !== 'score') {
      early.push(data);
      return;
    }
    receive(data, analyser);
    if (data.type === 'score') {
      scoreReady = true;
      for (const event of early) message({data: event});
      early = [];
    }
  }

  // cue: when the running music gives way. 'now', at its next 'beat' or at its next 'bar'.
  function prepare(track, bar = 0, cue = 'beat') {
    try {
      if (!worker) {
        worker = new Worker(new URL('./worker.js?v=125a', import.meta.url), {type: 'module'});
        worker.onmessage = message;
        worker.onerror = reset;
      }
      const run = !!output && running;
      const id = ++revision;
      scoreReady = false;
      early = [];
      if (!run) output?.port.postMessage({clear: id - .5});
      worker.postMessage({type: 'plan', id, seed: track.seed, mix: track.mix, bar, cue, run});
    } catch (error) { reset(error); }
  }

  async function connect(ctx, target) {
    await ctx.audioWorklet.addModule(new URL('./output.js?v=125a', import.meta.url));
    if (ctx !== context) return;
    output = new AudioWorkletNode(ctx, 'music-output', {numberOfInputs: 0, outputChannelCount: [2]});
    output.onprocessorerror = reset;
    output.port.onmessage = message;
    analyser = ctx.createAnalyser();
    analyser.fftSize = 512;
    gain = ctx.createGain();
    gain.gain.value = volume;
    output.connect(analyser).connect(gain).connect(ctx.destination);
    const {port1, port2} = new MessageChannel();
    output.port.postMessage({pipe: port1}, [port1]);
    target.postMessage({type: 'connect', rate: ctx.sampleRate, port: port2}, [port2]);
  }

  async function play(track, bar) {
    if (!worker) prepare(track, bar);
    if (!worker) return;
    running = true;
    try {
      if (!context) {
        context = new AudioContext({sampleRate: 44100, latencyHint: 'playback'});
        ready = connect(context, worker);
      }
      const ctx = context;
      await Promise.all([ctx.resume(), ready]);
      if (running && context === ctx) worker.postMessage({type: 'play', id: revision});
    } catch (error) { reset(error); }
  }

  // Nothing is chosen: fade out at once and forget the piece.
  function silence() {
    const id = ++revision;
    scoreReady = false;
    early = [];
    output?.port.postMessage({clear: id - .5, soft: running});
    worker?.postMessage({type: 'plan', id, mix: []});
    running = false;
    setTimeout(() => { if (!running) context?.suspend(); }, 300);
  }

  function pause() {
    running = false;
    context?.suspend();
  }
  function level(value) {
    volume = value;
    if (gain) gain.gain.setTargetAtTime(volume, context.currentTime, .015);
  }
  return {prepare, play, pause, silence, level};
}
