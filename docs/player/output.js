// The real-time thread only copies stereo samples and requests replacement
// blocks. A new piece waits for its cue, a beat of the old one, and then takes
// over with a short crossfade.
class MusicOutput extends AudioWorkletProcessor {
  constructor() {
    super();
    this.queue = [];
    this.id = 0;
    this.offset = 0;
    this.next = null;
    this.leaving = 0;
    this.fade = Math.round(sampleRate * .012);
    this.port.onmessage = ({data: {pipe, clear, soft}}) => {
      if (clear > this.id) {
        this.next = null;
        this.id = clear;
        this.old = null;
        this.incoming = 0;
        this.leaving = soft && this.queue.length ? this.silence = Math.round(sampleRate * .16) : 0;
        if (!this.leaving) this.empty();
      }
      if (!pipe) return;
      this.pipe = pipe;
      pipe.onmessage = ({data}) => {
        if (data.id === this.id) this.queue.push(data);
        else if (data.id === this.next?.id) this.next.queue.push(data);
        else if (data.id > Math.max(this.id, this.next?.id || 0)) {
          // The cue counts in the piece before. If that one was never heard, take its own cue.
          this.next = {id: data.id, cue: this.next ? this.next.cue : data.cue, queue: [data]};
        }
      };
    };
  }
  empty() {
    this.queue = [];
    this.offset = 0;
  }
  // True as soon as the old piece reaches the beat where the new one starts.
  due() {
    const block = this.queue[0];
    return !block || this.leaving || block.frame - (block.pcm.length - this.offset) / 2 >= this.next.cue;
  }
  turn(i) {
    this.old = this.leaving ? null : this.queue[0]?.pcm;
    this.oldAt = this.offset;
    this.leaving = 0;
    this.queue = this.next.queue;
    this.offset = 0;
    this.id = this.next.id;
    this.next = null;
    this.incoming = this.fade;
    const block = this.queue[0];
    this.port.postMessage({type: 'started', id: this.id, ...this.heard(block.frame - block.pcm.length / 2, i)});
  }
  // Which second of the song goes out at which time of the audio clock.
  heard(frame, i) {
    return {time: frame / sampleRate, clock: currentTime + i / sampleRate};
  }
  process(inputs, outputs) {
    const [left, right] = outputs[0];
    for (let i = 0; i < left.length; i++) {
      if (this.next && this.due()) this.turn(i);
      const block = this.queue[0];
      if (!block) break;
      let l = block.pcm[this.offset++], r = block.pcm[this.offset++];
      if (this.incoming > 0) {
        const a = this.incoming-- / this.fade;
        l = l * (1 - a) + (this.old?.[this.oldAt++] || 0) * a;
        r = r * (1 - a) + (this.old?.[this.oldAt++] || 0) * a;
        if (!this.incoming) this.old = null;
      }
      if (this.leaving) {
        const gain = (--this.leaving / this.silence) ** 2;
        l *= gain;
        r *= gain;
        if (!this.leaving) this.empty();
      } else if (block.frame === block.end) {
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
        this.port.postMessage({type: ended ? 'ended' : 'time', id: this.id, ...this.heard(block.frame, i + 1)});
        if (!ended && !this.queue.length && !this.next) this.port.postMessage({type: 'loading', id: this.id});
      }
    }
    return true;
  }
}
registerProcessor('music-output', MusicOutput);
