"""Which of 400 styles a listener trained on real records (Discogs-EffNet, MTG UPF) hears in a render.

The model is used here for checking only, it is not part of the app. Usage: style.py '.local/out/a/*.wav'
"""
import json, os, sys, glob
import numpy as np, soundfile as sf, soxr, librosa, onnxruntime
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../.local/discogs/")
CLASSES = json.load(open(D + "genre_discogs400-discogs-effnet-1.json"))["classes"]
S = onnxruntime.InferenceSession(D + "discogs-effnet-bsdynamic-1.onnx", providers=["CPUExecutionProvider"])
# What counts as a hit for each of our styles.
OK = {
 "house": "House|Disco House|Garage House|French House|Electro House|Tech House|Tribal House|Funky", "deephouse": "Deep House|House|Tech House|Minimal", "techno": "Techno|Minimal|Tech House|Acid|Hard Techno|Dub Techno|Minimal Techno", "trance": "Trance|Hard Trance|Progressive Trance|Tech Trance|Progressive House|Eurodance|Hands Up",
 "dnb": "Drum n Bass|Jungle|Breakcore|Breaks|Halftime", "dubstep": "Dubstep|Grime|Bass Music|Brostep", "futurebass": "Future Bass|Bass Music|Electro House|Dubstep|Trap|Glitch Hop|Progressive House|Synth-pop|Dance-pop", "synthwave": "Synthwave|Vaporwave|Synth-pop|Electro|Italo-Disco|Soundtrack|Berlin-School", "ambient": "Ambient|Drone|New Age|Dark Ambient|Modern Classical|Berlin-School", "downtempo": "Downtempo|Trip Hop|Future Jazz|Acid Jazz|Dub|Abstract|Chillwave",
 "lofi": "Instrumental|Boom Bap|Jazzy Hip-Hop|Trip Hop|Downtempo|Conscious|Cloud Rap|Abstract|Beatdown", "electro": "Electro|Breakbeat|Breaks|Freestyle|Miami Bass|Techno|Synth-pop", "garage": "UK Garage|Speed Garage|Bassline|2-step|Garage House|House|Bass Music", "chiptune": "Chiptune|Video Game Music|IDM|Synth-pop",
 "disco": "Disco|Nu-Disco|Italo-Disco|Euro-Disco|Soul|Boogie|Funk", "funk": "Funk|Soul|P.Funk|Jazz-Funk|Rare Groove|Soul-Jazz|Boogie|Bayou Funk|Afrobeat", "soul": "Soul|Rhythm & Blues|Funk|Neo Soul|Gospel|Northern Soul|Rare Groove", "neosoul": "Neo Soul|Contemporary R&B|RnB/Swing|Smooth Jazz|Soul|Acid Jazz|Downtempo|Jazz-Funk", "hiphop": "Boom Bap|Instrumental|Conscious|Jazzy Hip-Hop|Pop Rap|Gangsta|Hardcore Hip-Hop|Turntablism|Trip Hop|G-Funk", "trap": "Trap|Cloud Rap|Gangsta|Crunk|Instrumental|Pop Rap|Thug Rap",
 "reggae": "Reggae|Roots Reggae|Dub|Rocksteady|Dancehall|Lovers Rock|Reggae-Pop|Ska", "dub": "Dub|Roots Reggae|Reggae|Dub Techno|Dub Poetry", "afrobeat": "Afrobeat|African|Highlife|Afro-Cuban|Funk|Latin Jazz|Jazz-Funk", "swing": "Swing|Big Band|Bop|Hard Bop|Cool Jazz|Easy Listening|Dixieland|Post Bop|Soul-Jazz|Modal", "jazzballad": "Cool Jazz|Easy Listening|Smooth Jazz|Bop|Hard Bop|Contemporary Jazz|Post Bop|Modal|Big Band|Swing", "bossa": "Bossa Nova|Bossanova|Latin Jazz|MPB|Easy Listening|Samba|Smooth Jazz",
 "blues": "Blues|Electric Blues|Chicago Blues|Blues Rock|Modern Electric Blues|Texas Blues|Rhythm & Blues|Harmonica Blues", "fusion": "Fusion|Jazz-Funk|Smooth Jazz|Jazz-Rock|Acid Jazz|Contemporary Jazz|Soul-Jazz", "rock": "Rock|Pop Rock|Classic Rock|Hard Rock|Alternative Rock|Indie Rock|Blues Rock|Southern Rock|Arena Rock", "indie": "Indie Rock|Alternative Rock|Indie Pop|Post Rock|Shoegaze|Dream Pop|Pop Rock|Power Pop", "metal": "Heavy Metal|Thrash|Power Metal|Speed Metal|Hard Rock|Death Metal|Progressive Metal|Doom Metal|Metalcore|Groove Metal|Melodic Death Metal", "punk": "Punk|Pop Punk|Hardcore|Oi|Garage Rock|Melodic Hardcore|Emo", "postrock": "Post Rock|Shoegaze|Dream Pop|Space Rock|Math Rock|Ambient|Alternative Rock|Prog Rock", "country": "Country|Country Rock|Bluegrass|Folk|Honky Tonk|Folk Rock|Americana", "folk": "Folk|Acoustic|Folk Rock|Celtic|Bluegrass|Country|Neofolk|Ballad",
 "salsa": "Salsa|Son|Son Montuno|Guaracha|Mambo|Afro-Cuban|Latin Jazz|Guaguancó|Merengue|Boogaloo|Cha-Cha|Bolero|Charanga", "samba": "Samba|Bossa Nova|Bossanova|MPB|Batucada|Forró|Latin Jazz|Choro|Axé", "reggaeton": "Reggaeton|Dancehall|Trap|Latin|Reggae-Pop", "tango": "Tango|Bolero|Milonga|Folk|Klezmer|Romani", "cumbia": "Cumbia|Vallenato|Porro|Tejano|Norteño|Merengue|Folk|Champeta|Compas", "celtic": "Celtic|Folk|Highlife|Bluegrass|Nordic", "polka": "Polka|Oompah|Volksmusik|Brass Band|Schlager|Folk|Klezmer|Marches",
 "film": "Score|Soundtrack|Neo-Romantic|Romantic|Modern Classical|Modern|Neo-Classical|Theme|Contemporary|Epic", "classical": "Classical|Romantic|Baroque|Neo-Classical|Neo-Romantic|Impressionist|Score|Opera|Modern", "baroque": "Baroque|Classical|Renaissance|Early", "minimal": "Modern Classical|Contemporary|Minimal|Impressionist|Neo-Classical|Modern|Score|Post-Modern|Romantic|Ambient", "piano": "Modern Classical|Impressionist|Neo-Romantic|Romantic|Contemporary|New Age|Classical|Score|Neo-Classical|Easy Listening",
 "pop": "Dance-pop|Synth-pop|Pop Rock|Ballad|Europop|J-pop|Indie Pop|Vocal|Contemporary R&B|K-pop|Teen Pop|Eurodance", "synthpop": "Synth-pop|New Wave|Italo-Disco|Electro|Euro-Disco|Hi NRG|Coldwave|Synthwave|Europop|Minimal|Disco|Darkwave"}
MEL = librosa.filters.mel(sr=16000, n_fft=512, n_mels=96, fmin=0, fmax=8000, htk=False, norm="slaney")
WIN = np.hanning(512)
def listen(path):
    x, sr = sf.read(path, dtype="float32", always_2d=True)
    x = soxr.resample(x.mean(1), sr, 16000)
    f = np.lib.stride_tricks.sliding_window_view(x, 512)[::256] * WIN
    m = np.log10(1 + 10000 * (np.abs(np.fft.rfft(f)) ** 2 @ MEL.T)).astype(np.float32)
    p = np.stack([m[i:i + 128] for i in range(0, len(m) - 128, 64)])
    return S.run(["activations"], {"melspectrogram": p})[0].mean(0)
if __name__ == "__main__":
    from concurrent.futures import ThreadPoolExecutor
    files = [g for a in sys.argv[1:] for g in sorted(glob.glob(a))]
    groups = {}
    with ThreadPoolExecutor(4) as ex:
        for f, a in zip(files, ex.map(listen, files)): groups.setdefault(os.path.basename(f).split(".")[0].split("_")[0], []).append(a)
    hits, sure = 0, []
    for want, v in groups.items():
        ok = OK.get(want, "").split("|")
        def place(a):
            for i, k in enumerate(np.argsort(-a)):
                g, s = CLASSES[k].split("---")
                if s in ok: return i + 1
        a = np.mean(v, 0); p = place(a); hits += p <= 3
        sure.append(float(sum(a[k] for k in range(400) if CLASSES[k].split('---')[1] in ok)))
        if not os.environ.get('SHORT'): print(f"{want:11s} {'✓' if p <= 3 else '·'} {p:3d} [{' '.join(str(place(x)) for x in v)}]  " + ", ".join(f"{CLASSES[i].split('---')[1]} {a[i]:.2f}" for i in np.argsort(-a)[:7]))
    print(f"v první trojce {hits} z {len(groups)}, jistota {np.mean(np.sqrt(sure)):.3f}")
