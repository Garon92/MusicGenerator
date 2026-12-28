"""Render individual string attacks, not tunes, into the normal MGI sample format.

The acoustic models are deliberately offline. The phone needs no extra oscillators
or oversampling. Body resonances are design choices, not measured impulse responses.
"""
from dataclasses import dataclass
import math

import numpy as np
from scipy.signal import butter, iirpeak, lfilter, sosfilt


@dataclass(frozen=True)
class String:
    low: int
    high: int
    pick: float          # fraction of string length from bridge
    stiffness: float
    decay: float         # seconds to 1/e for the lowest mode at middle C
    colour: float        # bandwidth of the initial attack, Hz
    body: tuple          # wood and air resonances, Hz
    mate: float = 0      # strength of second string struck in the same gesture
    contact: float = 0   # amount of buzzing at the curved bridge


STRINGS = {
    "sitar":       String(46, 85, .152, .000033, .52, 5550, (149, 284, 472, 840, 1720, 2660), contact=1.16),
    "tanpura":     String(34, 73, .197, .000045, .84, 3100, (102, 182, 233, 530, 1070, 2130), contact=.92),
    "oud":         String(43, 79, .205, .000010, .28, 2300, (118, 181, 275, 405, 740, 1280), mate=.78),
    "guitarra_pt": String(49, 85, .110, .000054, .49, 5450, (170, 268, 440, 730, 1390, 2930), mate=.87),
    "cavaquinho":  String(49, 79, .165, .000048, .17, 5100, (245, 381, 630, 975, 1990, 3410)),
}
SR = 32000


def course(name, key, hard, direction, rng):
    s = STRINGS[name]
    hz = 440 * 2 ** ((key - 69) / 12)
    tau = s.decay * (262 / hz) ** .25
    t = np.arange(round(SR * min(4.2, 5.4 * tau + .08))) / SR
    pick = s.pick * rng.uniform(.91, 1.08) * (1 if hard else 1.12)
    attack = rng.uniform(.002, .004) * (1 if hard else 1.46)

    def wire(frequency, delay, strength):
        # The spectrum of the force at the end of a displaced, released
        # string has nodes at multiples of the reciprocal pick position.
        dt = np.maximum(0., t - delay)
        phase = 2*np.pi*frequency * (dt + .00019*(1 - np.exp(-dt/.041))*strength)
        signal = np.zeros_like(dt)
        for k in range(1, min(64, int(12400/frequency) + 1)):
            ratio = k * math.sqrt(1 + s.stiffness*(k*k - 1))
            relative = ratio*frequency / (s.colour * (.68 + .32*hard))
            weight = math.sin(math.pi * k * pick) / (k * (1 + relative*relative))
            decay = (1 + .071*(k - 1) + .002*k*k + 1.1*relative) / tau
            # The two planes of vibration decay and drift independently.
            wave = np.sin(ratio*phase + rng.uniform(-.24, .24))
            if k <= 6:
                wave += .26*np.sin(ratio*phase*1.0018 + .6)
            signal += weight * wave * np.exp(-dt*decay)
        return signal * strength * (1-np.exp(-dt/attack))

    x = wire(hz, 0., 1.)
    if s.mate:
        octave = 2 if name == "guitarra_pt" and key < 64 else 1
        ratio = octave * 2 ** ((1 if direction else -1)*rng.uniform(2.4, 6.)/1200)
        x += wire(hz*ratio, rng.uniform(.0018, .0042), s.mate)

    if s.contact:
        # A soft, unilateral bridge contact. The fraction of a cycle
        # touching the bridge shrinks as string displacement dies away.
        # Evaluate at four times the rate before low-pass and decimation.
        tt = np.arange(4*len(t)) / (4*SR)
        phi = 2*np.pi*hz*(tt + .00034*(1-np.exp(-tt/.08)))
        # Contributions from upper modes slowly move in and out of
        # phase. The contact narrows and shifts within each cycle.
        movement = np.sin(phi) + .20*np.sin(2.004*phi - .71) + .11*np.sin(3.008*phi)
        movement += .065*np.sin(5.017*phi-.3)*np.exp(-tt/tau)
        gap = .28 + .58*(1 - np.exp(-tt/(1.18*tau)))
        force = np.maximum(0., movement-gap)**1.11 * np.exp(-tt/(1.37*tau))
        click = np.diff(force, prepend=0.) * (4*SR)/(hz*2*np.pi)
        buzz = sosfilt(butter(6, 11200, fs=SR*4, output="sos"), click)[::4]
        # Bridge radiation favours the high partials of the pulse over
        # its fundamental. Soften the highest frequencies on the drone.
        upper = 6200 if name == "sitar" else 3300
        edge = butter(2, (1300, upper), fs=SR, btype="bandpass", output="sos")
        buzz = .65*buzz + (.89 if name == "sitar" else .62)*sosfilt(edge, buzz)
        x += buzz * s.contact * (.73 + .27*hard) * (1-np.exp(-t/.021))
        # Late sympathetic ringing. Keep only the frequencies excited
        # by this pitch so that a key change doesn't introduce a stale drone.
        for ratio in [1.001, 1.998, 3.004, 4.009, 5.997]:
            x += .154/ratio * np.sin(2*np.pi*hz*ratio*t + rng.uniform(0, 6.28)) * \
                (1-np.exp(-t/.084)) * np.exp(-t/(tau*1.81))

    # A short scrape, the pick leaving the string, and the response
    # of the instrument body. Avoid imposing the same transient on repeats.
    noise = rng.normal(size=t.size)
    flick = sosfilt(butter(2, (700, s.colour*1.7), fs=SR, btype="bandpass", output="sos"), noise)
    x += (.15 + .095*hard) * flick * np.exp(-t/(attack*1.7))
    x[0] = 0.
    dry = x.copy()
    for i, centre in enumerate(s.body):
        b, a = iirpeak(centre, 12 + i, fs=SR)
        x += (.81 if i < 3 else .57) * lfilter(b, a, dry)
    x = sosfilt(butter(2, hz*.73, fs=SR, btype="highpass", output="sos"), x)
    x *= np.minimum(1., t/.00065) * np.minimum(1., (t[-1]-t)/.137)
    return x[:, None]


def render(name, out, store, loudness, write_mgi):
    s = STRINGS[name]
    zones, blocks = [], []
    for key in range(s.low, s.high+1, 3):
        for hard in (0, 1):
            for direction in (0, 1):
                seed = [ord(c) for c in name] + [key, hard, direction]
                x = course(name, key, hard, direction, np.random.default_rng(seed))
                y, gain = store(x)
                level = max(loudness(x, SR), .22*np.max(abs(x)))
                zones.append(dict(key_lo=0 if key == s.low else key-1,
                                  key_hi=127 if key+3 > s.high else key+1,
                                  vel_lo=82 if hard else 0, vel_hi=127 if hard else 81,
                                  rr=direction, rr_n=2, root=key, block=len(blocks),
                                  gain=gain*(.16 if hard else .15)/level))
                blocks.append(y)
    path = out / (name + ".mgi")
    seconds = write_mgi(path, SR, 1, zones, blocks, 0., .45)
    return f"{name:14s} {len(blocks):4d} attacks {seconds:6.0f} s {path.stat().st_size/1e6:5.2f} MB"
