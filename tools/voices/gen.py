"""gen.py JOBS.json [--think] [--some=N] [--full] — makes songs with ACE-Step on this Mac, nothing is sent anywhere. The list is read again before every song.
A job: {"id","caption","lyrics","lang","bpm","key","seconds","seeds":[..]}; writes takes/<id>-<seed>.flac, skips those that exist."""
import json, os, sys, time, shutil, glob
here = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), '.local', 'vox')
os.environ.update(HF_HUB_OFFLINE='1', TRANSFORMERS_OFFLINE='1', ACESTEP_CHECKPOINTS_DIR=here + '/models', TOKENIZERS_PARALLELISM='false')
sys.path.insert(0, here + '/ace')
think = '--think' in sys.argv
path = [a for a in sys.argv[1:] if not a.startswith('--')][0]; few = int(next((a[7:] for a in sys.argv if a.startswith('--some=')), 10 ** 6)); failed = set()
import warnings; warnings.filterwarnings('ignore')
from loguru import logger; logger.remove(); logger.add(sys.stderr, level='WARNING')
import acestep.model_downloader as md
if not think:                                   # the language model is only needed for planning the song
    from acestep.core.generation.handler import init_service_downloads as d
    d.check_main_model_exists = lambda p=None: all(os.path.exists(f'{here}/models/{m}/' + ('model.safetensors' if m != 'vae' else 'diffusion_pytorch_model.safetensors')) for m in ('acestep-v15-turbo', 'vae', 'Qwen3-Embedding-0.6B'))
from acestep.handler import AceStepHandler
from acestep.llm_inference import LLMHandler
from acestep.inference import GenerationParams, GenerationConfig, generate_music
t = time.time(); dit = AceStepHandler(); llm = LLMHandler()
print(dit.initialize_service(project_root=here + '/ace', config_path='acestep-v15-turbo', device='auto', use_mlx_dit=True), flush=True)
# The program keeps the same model twice (PyTorch and MLX) and in full precision, about 19 GB. The weights were stored with half of it, so one copy in half precision says the same.
import gc, torch, mlx.core as mx, mlx.utils as mu
if getattr(dit, 'mlx_decoder', None) is not None and '--full' not in sys.argv:
    for p in dit.model.decoder.parameters(): p.data = torch.empty(0, dtype=p.dtype)
    gc.collect(); torch.mps.empty_cache(); D = dit.mlx_decoder
    D.update(mu.tree_map(lambda x: x.astype(mx.bfloat16) if isinstance(x, mx.array) and x.dtype == mx.float32 else x, D.parameters())); mx.eval(D.parameters()); gc.collect(); mx.clear_cache()
    mx.set_cache_limit(1 << 30)
if think: print(llm.initialize(checkpoint_dir=here + '/models', lm_model_path='acestep-5Hz-lm-1.7B', backend='mlx', device='mps'), flush=True)
print('ready in', round(time.time() - t), 's', flush=True)
def missing():
    for j in json.load(open(path)):
        for seed in j['seeds']:
            out = f"{here}/takes/{j['id']}-{seed}.flac"
            if not os.path.exists(out) and out not in failed: return j, seed, out
while few and (job := missing()):
    j, seed, out = job; few -= 1
    t = time.time(); tmp = f"{here}/takes/tmp-{os.getpid()}"; shutil.rmtree(tmp, ignore_errors=True); os.makedirs(tmp)
    p = GenerationParams(caption=j['caption'], lyrics=j['lyrics'], vocal_language=j['lang'], bpm=j['bpm'], keyscale=j['key'], timesignature='4', duration=j['seconds'],
                         inference_steps=8, shift=j.get('shift', 3.0), seed=seed, thinking=think, use_cot_metas=False, use_cot_caption=False, use_cot_language=False, reference_audio=j.get('reference'))
    r = generate_music(dit, llm if think else None, p, GenerationConfig(batch_size=1, use_random_seed=False, seeds=[seed], audio_format='flac'), save_dir=tmp)
    got = sorted(glob.glob(tmp + '/*.flac'))
    if not r.success or not got: failed.add(out); print('FAILED', j['id'], seed, r.error or r.status_message, flush=True); continue
    os.replace(got[0], out); shutil.rmtree(tmp, ignore_errors=True)
    print(f"{j['id']}-{seed}: {j['seconds']:.0f} s of music in {time.time() - t:.0f} s", flush=True)
