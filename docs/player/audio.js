// The first Play click unlocks Web Audio. Score previews need only the Wasm
// module. No sample downloads or live audio context before that click.
export function player(receive) {
  let worker, context, output, gain, ready, mark;
  let scoreReady = false, early = [];
  let revision = 0, running = false, volume = 1, voices = true;

  function reset(error) {
    if (error) console.error(error);
    revision++;
    running = false;
    worker?.terminate();
    context?.close();
    worker = context = ready = output = gain = mark = null;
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
    if (data.clock !== undefined) mark = data;
    receive(data);
    if (data.type === 'score') {
      scoreReady = true;
      for (const event of early) message({data: event});
      early = [];
    }
  }

  /** Which second of the song is leaving the speaker right now, for eyes that follow the ears. */
  function heard() {
    if (!mark || !running || context?.state !== 'running') return null;
    const {contextTime, performanceTime} = context.getOutputTimestamp?.() ?? {};
    const now = contextTime > 0 ? contextTime + (performance.now() - performanceTime) / 1000
      : context.currentTime - (context.outputLatency || context.baseLatency || 0);
    return mark.time + now - mark.clock;
  }

  // cue: when the running music gives way. 'now', at its next 'beat' or at its next 'bar'.
  // choice: seeds that a new song can have and the words that were heard lately. The score says which one it is.
  function prepare(track, bar = 0, cue = 'beat', choice) {
    try {
      if (!worker) {
        worker = new Worker(new URL('./worker.js?v=1370', import.meta.url), {type: 'module'});
        worker.onmessage = message;
        worker.onerror = reset;
      }
      const run = !!output && running;
      const id = ++revision;
      scoreReady = false;
      early = [];
      if (!run) output?.port.postMessage({clear: id - .5});
      worker.postMessage({type: 'plan', id, seed: track.seed, ...choice, gen: track.gen, mixes: track.changes ?? [[0, track.mix]], voices, bar, cue, run});
    } catch (error) { reset(error); }
  }

  async function connect(ctx, target) {
    await ctx.audioWorklet.addModule(new URL('./output.js?v=1370', import.meta.url));
    if (ctx !== context) return;
    output = new AudioWorkletNode(ctx, 'music-output', {numberOfInputs: 0, outputChannelCount: [2]});
    output.onprocessorerror = reset;
    output.port.onmessage = message;
    gain = ctx.createGain();
    gain.gain.value = volume;
    output.connect(gain).connect(ctx.destination);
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
    worker?.postMessage({type: 'plan', id, mixes: []});
    running = false;
    mark = null;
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
  /** Shares under a finger, heard at once. null: only a finger that comes (held) or goes. */
  function lean(mix, held = true) { worker?.postMessage({type: 'lean', mix, held}); }
  /** Whether the next pieces may rap and sing. */
  function sing(on) { voices = on; }
  return {prepare, play, pause, silence, level, lean, sing, heard};
}
