"""hear.py FILE.wav:lang … — what a listener would understand from the whole mix"""
import sys, os, glob; os.environ['HF_HUB_OFFLINE'] = '1'
from faster_whisper import WhisperModel
import soundfile as sf, torch, torchaudio.functional as F
m = WhisperModel(glob.glob(os.path.expanduser('~/.cache/huggingface/hub/models--mobiuslabsgmbh--faster-whisper-large-v3-turbo/snapshots/*'))[0], device='cpu', compute_type='int8', cpu_threads=int(os.environ.get('THREADS', 6)))
for a in sys.argv[1:]:
    f, lang = a.rsplit(':', 1); x, sr = sf.read(f, dtype='float32', always_2d=True); seg, _ = m.transcribe(F.resample(torch.from_numpy(x.mean(1)), sr, 16000).numpy(), language=lang, beam_size=5, condition_on_previous_text=False)
    print(os.path.basename(f)); [print(f'   {s.start:5.1f} {s.text.strip()}') for s in seg]
