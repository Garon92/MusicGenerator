"""Listens to rendered music with open models and measures it.

genre     how well LAION CLAP recognises the wanted style among all styles
aesthetic Meta Audiobox Aesthetics: production quality (PQ), enjoyment (CE), usefulness (CU), complexity (PC)
"""
import json, os, sys, glob
import numpy as np, soundfile as sf, soxr, torch

HERE = os.path.dirname(os.path.abspath(__file__))
os.environ.setdefault("HF_HOME", os.path.join(HERE, "../../.local/hf"))
PROMPTS = json.load(open(os.path.join(HERE, "prompts.json")))

def load(p, sr):
    x, r = sf.read(p, dtype="float32", always_2d=True)
    return soxr.resample(x, r, sr) if r != sr else x

class Clap:
    def __init__(self):
        from transformers import ClapModel, ClapProcessor
        n = "laion/larger_clap_music"
        self.m, self.p = ClapModel.from_pretrained(n).eval(), ClapProcessor.from_pretrained(n)
        self.ids = list(PROMPTS)
        with torch.no_grad():
            t = self.p(text=[f"This is a {PROMPTS[i]} song" for i in self.ids], return_tensors="pt", padding=True)
            self.t = self._v(self.m.get_text_features(**t))
    @staticmethod
    def _v(x):
        x = x if torch.is_tensor(x) else x.pooler_output
        return torch.nn.functional.normalize(x, dim=-1)
    def rank(self, path, want):
        x = load(path, 48000).mean(1)
        n = 48000 * 10
        cuts = [x[i:i + n] for i in range(0, max(1, len(x) - n + 1), n)][:9]
        with torch.no_grad():
            a = self.p(audio=cuts, sampling_rate=48000, return_tensors="pt")
            s = (self._v(self.m.get_audio_features(**a)) @ self.t.T).mean(0).numpy()
        o = np.argsort(-s)
        return int(np.where(o == self.ids.index(want))[0][0]) + 1 if want in self.ids else None, [self.ids[k] for k in o[:4]], float(s[self.ids.index(want)]) if want in self.ids else None

class Aesthetic:
    def __init__(self):
        from audiobox_aesthetics.infer import initialize_predictor
        self.m = initialize_predictor()
    def score(self, paths):
        r = []
        for p in paths:
            x = torch.from_numpy(load(p, 16000).mean(1))[None]
            parts = [{"path": x[:, i:i + 160000], "sample_rate": 16000} for i in range(0, x.shape[1] - 80000, 160000)]
            q = self.m.forward(parts[:9])
            r.append({k: float(np.mean([v[k] for v in q])) for k in q[0]})
        return r

if __name__ == "__main__":
    torch.set_num_threads(6)
    files = [f for a in sys.argv[1:] for f in sorted(glob.glob(a))]
    clap, aes = Clap(), Aesthetic()
    rows = []
    for f, s in zip(files, aes.score(files)):
        want = os.path.basename(f).split(".")[0].split("_")[0]
        r, top, sim = clap.rank(f, want)
        rows.append((want, r, s, top, sim))
        print(f"{os.path.basename(f):26s} místo {str(r):>4s}  podobnost {sim if sim is not None else 0:.2f}  PQ {s['PQ']:.2f}  CE {s['CE']:.2f}  CU {s['CU']:.2f}  PC {s['PC']:.2f}   slyším: {', '.join(top)}", flush=True)
    k = [r for r in rows if r[1]]
    if len(k) > 1:
        print(f"průměr: místo {np.mean([r[1] for r in k]):.1f}, v první pětce {sum(r[1] <= 5 for r in k)}/{len(k)}, PQ {np.mean([r[2]['PQ'] for r in rows]):.2f}, CE {np.mean([r[2]['CE'] for r in rows]):.2f}, CU {np.mean([r[2]['CU'] for r in rows]):.2f}")
