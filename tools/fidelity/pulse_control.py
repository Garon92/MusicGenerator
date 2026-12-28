"""Diagnostic control. Original test transients only, not a genre benchmark."""
import argparse
import csv
from pathlib import Path
import tempfile
import numpy as np
import soundfile as sf
from audio import extract
import essentia
import essentia.standard as es

RATE=48000

def clicks(bpm, jitter_ms, seconds=32):
    # Independent, identical attack every beat. Change the start of each
    # click, never accumulate jitter into a tempo shift.
    t=np.arange(int(.06*RATE))/RATE
    hit=np.sin(2*np.pi*150*t)*np.exp(-65*t)
    hit+=.35*np.sin(2*np.pi*2600*t)*np.exp(-240*t)
    hit*=.64
    ideal=np.arange(.23,seconds-.18,60./bpm)
    offset=np.random.default_rng(576384).uniform(-1,1,len(ideal))
    played=np.rint(RATE*(ideal+offset*jitter_ms/1000)).astype(int)
    audio=np.zeros(seconds*RATE)
    for i in played:
        audio[i:i+len(hit)]=hit
    jitter=np.std(1000*np.diff(played)/RATE)
    return audio,jitter


def run(folder):
    essentia.log.infoActive = False
    folder.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory() as work,(folder/'clicks.tsv').open('w') as f:
        wav=Path(work)/'test.wav'
        out=csv.writer(f,delimiter='\t',lineterminator='\n')
        out.writerow(('bpm','jitter_ms','interval_sd_ms','tempo_estimate','onsets','peak','bin','mass'))
        for bpm in (70,80,87,100,110,120,123,124,125,126,127,128,132,134,140,150,160,174):
            for jitter in (0,12,32):
                data,dev=clicks(bpm,jitter)
                sf.write(wav,np.column_stack([data,data]),RATE,subtype='PCM_16')
                pool, _ = es.MusicExtractor()(str(wav))
                row = extract(pool.__getitem__)
                h = pool["rhythm.bpm_histogram"]
                i = int(np.argmax(h))
                mass = float(h[max(0, i-1):i+2].sum())
                out.writerow([bpm,jitter,round(dev,5),row['tempo'],row['onsets'],row['pulse'],i,round(mass,7)])
            f.flush()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    run(parser.parse_args().folder)
