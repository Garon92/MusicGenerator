"""split.py [NAMES] — takes the voice and the drums out of takes/*.flac and finds the beats. Writes stems/<name>.vox.flac, .drums.flac, .band.flac and .beats.json."""
import sys, os, glob, json, time, warnings, numpy as np; warnings.filterwarnings('ignore')
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox'); os.makedirs(here + '/stems', exist_ok=True)
import torch, soundfile as sf, soxr
from demucs.pretrained import get_model
from demucs.apply import apply_model
from beat_this.inference import Audio2Beats
want = sys.argv[1:]
files = [f for f in sorted(glob.glob(here + '/takes/*.flac')) if (not want or any(os.path.basename(f).startswith(w) for w in want)) and not os.path.exists(here + '/stems/' + os.path.basename(f)[:-5] + '.beats.json')]
if files:
    model = get_model('htdemucs'); model.eval(); ab = Audio2Beats(checkpoint_path='final0', device='cpu', dbn=False)
for f in files:
    t = time.time(); name = os.path.basename(f)[:-5]; x, sr = sf.read(f, dtype='float32', always_2d=True)
    if x.shape[1] == 1: x = np.repeat(x, 2, 1)
    y = soxr.resample(x, sr, 44100).astype('float32'); w = torch.from_numpy(y.T.copy()); m, s = w.mean(), w.std() + 1e-8
    with torch.no_grad(): out = apply_model(model, ((w - m) / s)[None], device='mps', shifts=1, overlap=.25, split=True)[0] * s + m
    st = {n: out[i].cpu().numpy().T for i, n in enumerate(model.sources)}
    for n, a in (('vox', st['vocals']), ('drums', st['drums']), ('band', st['bass'] + st['other'])): sf.write(f'{here}/stems/{name}.{n}.flac', np.clip(a, -1, 1), 44100, subtype='PCM_16')
    b, d = ab(x.mean(1), sr); json.dump({'beats': [float(v) for v in b], 'down': [float(v) for v in d], 'seconds': len(x) / sr}, open(f'{here}/stems/{name}.beats.json', 'w'))
    print(f'{name}: split in {time.time() - t:.0f} s, {len(b)} beats', flush=True)
