// The real-time thread only copies stereo samples and requests replacement
// blocks. Keep a short crossfade when switching to an unrelated score.
class MusicOutput extends AudioWorkletProcessor {
  constructor() {
    super();
    this.queue = [];
    this.id = 0;
    this.offset = 0;
    this.fade = Math.round(sampleRate * .012);
    this.port.onmessage = ({data: {pipe, clear}}) => {
      if (clear > this.id) {
        this.old = null;
        this.incoming = 0;
        this.id = clear;
        this.queue = [];
        this.offset = 0;
      }
      if (!pipe) return;
      this.pipe = pipe;
      pipe.onmessage = ({data}) => {
        if (data.id < this.id) return;
        if (data.id !== this.id) {
          this.old = this.queue[0]?.pcm;
          this.oldAt = this.offset;
          this.queue = [];
          this.offset = 0;
          this.id = data.id;
          this.incoming = this.fade;
          this.port.postMessage({type: 'started', id: data.id});
        }
        this.queue.push(data);
      };
    };
  }
  process(inputs, outputs) {
    const [left, right] = outputs[0];
    for (let i = 0; i < left.length; i++) {
      const block = this.queue[0];
      if (!block) break;
      let l = block.pcm[this.offset++], r = block.pcm[this.offset++];
      if (this.incoming > 0) {
        const a = this.incoming-- / this.fade;
        l = l * (1 - a) + (this.old?.[this.oldAt++] || 0) * a;
        r = r * (1 - a) + (this.old?.[this.oldAt++] || 0) * a;
        if (!this.incoming) this.old = null;
      }
      if (block.frame === block.end) {
        const gain = Math.min(1, (block.pcm.length - this.offset) / (this.fade * 2));
        l *= gain;
        r *= gain;
      }
      left[i] = l;
      right[i] = r;
      if (this.offset === block.pcm.length) {
        this.queue.shift();
        this.offset = 0;
        this.pipe.postMessage(this.id);
        const ended = block.frame === block.end;
        this.port.postMessage({type: ended ? 'ended' : 'time', id: this.id, time: block.frame / sampleRate});
        if (!ended && !this.queue.length) this.port.postMessage({type: 'loading', id: this.id});
      }
    }
    return true;
  }
}
registerProcessor('music-output', MusicOutput);
