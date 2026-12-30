"""words.py [NAMES] — writes down what the voice says and when. Writes stems/<name>.words.json."""
import sys, os, glob, json, time
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); os.environ['HF_HUB_OFFLINE'] = '1'
from faster_whisper import WhisperModel
import soundfile as sf, numpy as np, torchaudio.functional as F, torch
def load(f): x, sr = sf.read(f, dtype='float32', always_2d=True); return F.resample(torch.from_numpy(x.mean(1)), sr, 16000).numpy()
want = sys.argv[1:]; langs = json.load(open(here + '/langs.json')) if os.path.exists(here + '/langs.json') else {}
files = [f for f in sorted(glob.glob(here + '/stems/*.vox.flac')) if (not want or any(os.path.basename(f).startswith(w) for w in want)) and not os.path.exists(f[:-9] + '.words.json')]
if files: m = WhisperModel(glob.glob(os.path.expanduser('~/.cache/huggingface/hub/models--mobiuslabsgmbh--faster-whisper-large-v3-turbo/snapshots/*'))[0], device='cpu', compute_type='int8', cpu_threads=int(os.environ.get('THREADS', 6)))
for f in files:
    t = time.time(); name = os.path.basename(f)[:-9]; lang = langs.get(name.rsplit('-', 1)[0], 'en')
    seg, _ = m.transcribe(load(f), language=lang, word_timestamps=True, beam_size=5, condition_on_previous_text=False, vad_filter=False)
    W = [{'w': w.word.strip(), 'a': w.start, 'b': w.end, 'p': w.probability} for s in seg for w in s.words]
    json.dump(W, open(f[:-9] + '.words.json', 'w'), ensure_ascii=False); print(f'{name}: {len(W)} words in {time.time() - t:.0f} s:', ' '.join(w['w'] for w in W)[:160], flush=True)
