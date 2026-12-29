"""Which recordings go into the bank, where they come from and under what licence.

Every source is CC0, CC BY or the Unlicense, so the result may be shipped inside the app.
`build_bank.py` downloads exactly the files matched here, nothing else.
"""

SOURCES = {
    "tabla": dict(repo="sonic-pi-net/sonic-pi", rev="308b0d89a9dfd7d02c2af66319b744ef3b310a7b",
                  title="Tabla strikes", author="dio_333 via Sonic Pi", licence="CC0 1.0",
                  url="https://github.com/sonic-pi-net/sonic-pi/blob/308b0d89a9dfd7d02c2af66319b744ef3b310a7b/etc/samples/README.md"),
    "salamander": dict(repo="sfzinstruments/SalamanderGrandPiano", title="Salamander Grand Piano V3", author="Alexander Holm", licence="CC BY 3.0", url="https://github.com/sfzinstruments/SalamanderGrandPiano"),
    "jrhodes": dict(repo="sfzinstruments/jlearman.jRhodes3c", title="jRhodes3c / jRhodes3d", author="Jeffrey Learman", licence="CC BY 4.0", url="https://github.com/sfzinstruments/jlearman.jRhodes3d"),
    "epianos": dict(repo="sfzinstruments/GregSullivan.E-Pianos", title="E-Pianos (Wurlitzer EP200)", author="Greg Sullivan", licence="CC BY 3.0", url="https://github.com/sfzinstruments/GregSullivan.E-Pianos"),
    "solosax": dict(repo="sfzinstruments/MTG.SoloSax", title="MTG Solo Saxophones", author="Music Technology Group, UPF; SFZ kinwie", licence="CC BY 4.0", url="https://github.com/sfzinstruments/MTG.SoloSax"),
    "emily": dict(repo="sfzinstruments/karoryfer.emilyguitar", title="Emilyguitar", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.emilyguitar"),
    "shiny": dict(repo="sfzinstruments/karoryfer.shinyguitar", title="Shinyguitar", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.shinyguitar"),
    "meatbass": dict(repo="sfzinstruments/karoryfer.meatbass", title="Meatbass", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.meatbass"),
    "growly": dict(repo="sfzinstruments/karoryfer.growlybass", title="Growlybass", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.growlybass"),
    "pasta": dict(repo="sfzinstruments/karoryfer.pastabass", title="Pastabass", author="Karoryfer Samples, spacecoyote", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.pastabass"),
    "cello": dict(repo="sfzinstruments/karoryfer-bigcat.cello", title="Bigcat Cello", author="Karoryfer Samples, bigcat Instruments", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer-bigcat.cello"),
    "ganjo": dict(repo="sfzinstruments/ganjo", title="Ganjo", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/ganjo"),
    "steeldrum": dict(repo="sfzinstruments/jlearman.SteelDrum", title="Steel Drum", author="Jeffrey Learman", licence="Unlicense", url="https://github.com/sfzinstruments/jlearman.SteelDrum"),
    "virtuosity": dict(repo="sfzinstruments/virtuosity_drums", title="Virtuosity Drums", author="Versilian Studios, Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/virtuosity_drums"),
    "rusty": dict(repo="sfzinstruments/karoryfer.big-rusty-drums", title="Big Rusty Drums", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.big-rusty-drums"),
    "swirly": dict(repo="sfzinstruments/karoryfer.swirly-drums", title="Swirly Drums", author="Karoryfer Samples", licence="CC0 1.0", url="https://github.com/sfzinstruments/karoryfer.swirly-drums"),
    "vcsl": dict(repo="sgossner/VCSL", title="Versilian Community Sample Library", author="Versilian Studios and contributors", licence="CC0 1.0", url="https://github.com/sgossner/VCSL"),
    "vsco": dict(repo="sgossner/VSCO-2-CE", title="VSCO 2 Community Edition", author="Versilian Studios", licence="CC0 1.0", url="https://github.com/sgossner/VSCO-2-CE"),
    "nylon": dict(archive="https://freepats.zenvoid.org/Guitar/SpanishClassicalGuitar/SpanishClassicalGuitar-SFZ+FLAC-20190618.7z", title="Spanish Classical Guitar", author="FreePats project", licence="CC0 1.0", url="https://freepats.zenvoid.org/Guitar/acoustic-guitar.html"),
    "accordion": dict(archive="https://github.com/freepats/button-accordion-HN/releases/download/2024-03-29/ButtonAccordionHN-SFZ+FLAC-20240329.7z", title="Button Accordion HN", author="FreePats project", licence="CC0 1.0", url="https://freepats.zenvoid.org/Organ/accordion.html"),
}

N = r"(?P<note>[A-Ga-g](?:#|b|s)?-?\d)"

# Options shared by every pitched instrument:
#   take   [(source, regex, {named-group value: layer or skip}), ...]; the regex names `note`, `vel`, `rr`
#   layers order of the velocity names from soft to loud; vel gives the upper velocity of each layer
#   len    longest sample in seconds (low key, high key); loop=True looks for a sustain loop
PITCHED = {
    "piano": dict(take=[("salamander", rf"Samples/{N}v(?P<vel>3|6|9|11|13|16)\.flac")],
                  layers=["3", "6", "9", "11", "13", "16"], vel=[45, 66, 85, 101, 115, 127],
                  keys=(39, 93), len=(5.65, 2.35), stereo=True, q=0.61, releases=True),
    "rhodes": dict(take=[("jrhodes", rf"As_(?P<midi>\d+)__{N}_(?P<vel>\d+)-mono\.flac")], layers="centroid:4", vel=[47, 74, 102, 127], len=(5.0, 2.3), q=0.58),
    "wurli": dict(take=[("epianos", rf"Wurlitzer EP200/Samples/{N}(?P<vel>pp|mp|f|ff)\.flac")], layers=["pp", "mp", "f", "ff"], vel=[45, 80, 108, 127], len=(3.9, 2.1), sparse=True, q=0.58),
    "harpsi": dict(take=[("vcsl", rf"Harpsichord, Flemish/.*HarpsiRH_High_Far_{N}_rr\d\.wav")], len=(3.2, 1.4), stereo=False),
    "pipeorgan": dict(take=[("vcsl", rf"Pipe Organ/.*Rode_Man3Open_{N}\.wav")], len=(4.0, 4.0), loop=0.6, stereo=True, q=0.54),
    "accordion": dict(take=[("accordion", rf"/Button Accordion HN {N}\.flac$")], len=(3.5, 3.0), loop=0.25, auto=True, q=0.54),
    "harmonica": dict(take=[("vcsl", rf"Harmonica-Hohner-Special20-C/.*Special20_(?P<vel>Soft|Normal)_{N}\.wav"), ("vcsl", rf"Harmonica-Hohner-Special20-F/.*Special20_(?P<vel>Soft|Normal)_{N}\.wav")], layers=["Soft", "Normal"], vel=[80, 127], len=(3.0, 2.4), loop=0.18, sparse=True, q=0.54),

    # Keep two takes at each extreme, and a third in the two most used dynamic layers.
    # Release paths follow the source's note names (Growlybass sounds one octave lower).
    "bass_finger": dict(take=[("growly", rf"sustain/{N}_(?!(?:pp|ff)_rr3)(?P<vel>pp|p|f|ff)_rr(?P<rr>[123])\.wav")],
                        layers=["pp", "p", "f", "ff"], vel=[67, 93, 113, 127], keys=(28, 54),
                        len=(3.3, 2.3), sr=24000, auto=True, release=(rf"release/{N}_rel_rr[12]\.wav", -12)),
    "bass_flat": dict(take=[("pasta", rf"fetuccine/{N}_vl(?![14]_rr3)(?P<vel>[1-4])_rr(?P<rr>[123])\.wav")],
                      layers=list("1234"), vel=[54, 80, 107, 127], keys=(28, 54), len=(3.2, 1.8), sr=24000, auto=True),
    "bass_upright": dict(take=[("meatbass", rf"Samples/pizz/{N}_vl(?![14]_rr3)(?P<vel>[1-4])_rr(?P<rr>[123])\.wav")],
                         layers=list("1234"), vel=[56, 82, 108, 127], keys=(27, 54), len=(2.9, 2.1), sr=24000, auto=True),

    "gtr_di": dict(take=[("emily", rf"notes/{N}_(?![pf]_rr3)(?P<vel>p|mp|mf|f)_rr(?P<rr>[123])\.wav")],
                   layers=["p", "mp", "mf", "f"], vel=[49, 75, 103, 127], len=(3.6, 2.2), sr=32000,
                   auto=True, release=(rf"release/{N}_release_rr[12]\.wav", 0)),
    "gtr_jazz": dict(take=[("shiny", rf"Samples/electric/{N}_vl(?![14]_rr3)(?P<vel>[1-4])_rr(?P<rr>[123])_2\.wav")],
                     layers=list("1234"), vel=[53, 80, 109, 127], keys=(45, 81), len=(3.4, 2.0), sr=24000,
                     auto=True, release=(rf"Samples/electric/{N}_release_rr[12]_2\.wav", 0),
                     mute=r"Samples/electric/mute_string(?P<string>[1-6])_rr[123]_2\.wav"),
    "gtr_steel": dict(take=[("shiny", rf"Samples/acoustic/{N}_vl(?![14]_rr3)(?P<vel>[1-4])_rr(?P<rr>[123])_1\.wav")],
                      layers=list("1234"), vel=[48, 76, 104, 127], keys=(40, 81), len=(3.5, 2.0), sr=32000,
                      auto=True, release=(rf"Samples/acoustic/{N}_release_rr[12]_1\.wav", 0),
                      mute=r"Samples/acoustic/mute_string(?P<string>[1-6])_rr[123]_1\.wav"),
    "gtr_nylon": dict(take=[("nylon", rf".*/{N}[^/]*\.flac")], keys=(39, 81), len=(4.2, 2.6), auto=True),
    # F#4_4 is mostly a scrape with no stable pitch.
    "banjo": dict(take=[("ganjo", rf"Common/Banjo_Common - (?!F#4_4){N}(?:_(?P<rr>[2-5]))?\.wav")], len=(1.8, 1.0), auto=True),
    "harp": dict(take=[("vcsl", rf"Concert Harp/.*KSHarp_{N}_(?P<vel>mf|f)\d\.wav")], layers=["mf", "f"],
                 vel=[82, 127], keys=(41, 93), len=(4.6, 2.8), stereo=True, sr=32000, auto=True),
    "kalimba": dict(take=[("vcsl", rf"Kalimba, Tanzania/.*Main_{N}_k\d+_\d+_\d+_rr\d\.wav")], len=(1.8, 1.0), auto=True, dedup=True),
    "vibes": dict(take=[("vcsl", rf"Vibraphone/.*Vibes_soft_{N}_(?P<vel>v\d)_rr\d_Main\.wav"), ("vcsl", rf"Vibraphone/.*Vibes_hard_{N}_(?P<vel>v3)_rr\d_Main\.wav")], layers=["v1", "v2", "v3"], vel=[60, 100, 127], len=(4.0, 2.4), auto=True),
    "marimba": dict(take=[("vcsl", rf"Marimba/.*Outrigger_{N}_(?P<vel>soft|med|loud)_\d+\.wav")], layers=["soft", "med", "loud"], vel=[60, 100, 127], len=(1.8, 0.8), auto=True),
    "glock": dict(take=[("vcsl", rf"Glockenspiel/glock_(?P<vel>soft|medium|loud)_{N}_\d+\.wav")],
                  layers=["soft", "medium", "loud"], vel=[65, 98, 127], len=(2.5, 1.9), auto=True),
    "tubular": dict(take=[("vcsl", rf"Tubular Bells 1/chimes_{N}_(?P<vel>p+|f+)_rr\d\.wav")],
                    layers=["p", "f"], alias={"pp": "p", "ff": "f", "fff": "f"}, vel=[80, 127], len=(5.0, 4.0), sr=32000, auto=True),
    "timpani": dict(take=[("vcsl", r"Timpani 1/.*Timpani(?P<drum>\d)_Hit_(?P<vel>v2|v3|v4)_rr(?P<rr>\d)_Sum\.wav")], layers=["v2", "v3", "v4"], vel=[60, 100, 127], len=(3.0, 3.0), auto=True, stereo=True, bydrum=True),
    "steelpan": dict(take=[("steeldrum", rf"flac/SteelDrum_(?P<midi>0(?:60|63|66|69|72|75|78|81|84))_+[^/]*_4\.flac")], len=(1.6, 1.0)),

    "strings": dict(take=[("vsco", rf"Cello Section/susvib/susvib_{N}_(?P<vel>v1|v3)_1\.wav"), ("vsco", rf"Viola Section/susvib/ViolaEns_susvib_{N}_(?P<vel>v1|v2)_1\.wav"), ("vsco", rf"Violin Section/susVib/VlnEns_susVib_{N}_(?P<vel>v1|v2)\.wav")], layers=["v1", "v2"], alias={"v3": "v2"}, vel=[78, 127], split=[(0, 52), (53, 64), (65, 127)], len=(4.2, 4.2), loop=0.9, stereo=True, auto=True, q=0.54),
    "strings_spic": dict(take=[("vsco", rf"Cello Section/spic/spic_{N}_(?P<vel>v\d)_RR(?P<rr>\d)\.wav"), ("vsco", rf"Viola Section/spic/Violas_spic_{N}_(?P<vel>v\d)_rr(?P<rr>\d)\.wav"), ("vsco", rf"Violin Section/Spic/VlnEns_Spic_{N}_(?P<vel>v\d)_rr(?P<rr>\d)\.wav")], layers=["v1", "v2"], vel=[84, 127], split=[(0, 52), (53, 64), (65, 127)], len=(0.9, 0.7), stereo=True, auto=True, q=0.54),
    "strings_pizz": dict(take=[("vsco", rf"Cello Section/pizzT/pizzT_{N}_(?P<vel>v1|v2)_RR(?P<rr>\d)\.wav"), ("vsco", rf"Viola Section/pizz/[A-Za-z]+_[a-z]+_{N}_(?P<vel>v1|v2)_rr(?P<rr>\d)\.wav"), ("vsco", rf"Violin Section/Pizz/VlnEns_Pizz_{N}_(?P<vel>v1|v2)_rr(?P<rr>\d)\.wav")], layers=["v1", "v2"], vel=[76, 127], split=[(0, 52), (53, 64), (65, 127)], len=(1.2, 0.8), stereo=True, auto=True, q=0.54),
    "violin": dict(take=[("vsco", rf"Solo Violin/Arco Vib/LLVln_ArcoVib_{N}_(?P<vel>p|f)\.wav")], layers=["p", "f"], vel=[80, 127], len=(3.8, 3.0), loop=0.35, auto=True, q=0.54),
    "cello": dict(take=[("cello", rf"Samples/sus/{N}_(?P<vel>p|mp|f)_d\.wav")], layers=["p", "mp", "f"], vel=[56, 88, 127], maxkey=78, len=(3.8, 3.2), loop=0.35, auto=True, q=0.54),
    "contrabass": dict(take=[("vsco", rf"Solo Contrabass/SusVib/BKCtbss_SusVib_{N}_(?P<vel>v1|v3)_rr1\.wav")], layers=["v1", "v3"], vel=[80, 127], maxkey=55, len=(3.8, 3.2), loop=0.35, sr=32000, auto=True, q=0.54),

    "trumpet": dict(take=[("vsco", rf"Trumpet/susvib/Sum_SHTrumpet_susvib_{N}_(?P<vel>v1|v2)_rr1\.wav")], layers=["v1", "v2"], vel=[84, 127], len=(3.2, 2.6), loop=0.2, auto=True, q=0.54),
    "trumpet_mute": dict(take=[("vsco", rf"harmonM-sus/Sum_SHTrumpet_harmonM-sus_{N}_(?P<vel>v1|v3)_rr1\.wav")], layers=["v1", "v3"], vel=[84, 127], len=(3.0, 2.4), loop=0.2, auto=True, q=0.54),
    "brass": dict(take=[("vsco", rf"Tuba/sus/Tuba3_sus_{N}_(?P<vel>v2|v3)_rr1_Mid\.wav"), ("vsco", rf"Tenor Trombone/sus/tenortbn_sus_{N}_(?P<vel>v2|v3)_1\.wav"), ("vsco", rf"Trumpet/sus/Sum_SHTrumpet_sus_{N}_(?P<vel>v1|v3)_rr1\.wav")], layers=["v2", "v3"], alias={"v1": "v2"}, vel=[92, 127], split=[(0, 39), (40, 57), (58, 127)], len=(3.0, 2.6), loop=0.2, auto=True, q=0.54),
    # Staccato tuba only has v1 and v2. Assign both dynamics before joining the other brass.
    "brass_stab": dict(take=[("vsco", rf"Tuba/stac/Tuba3_stac_{N}_v(?P<vel>[12])_rr(?P<rr>[12])_Sum\.wav"), ("vsco", rf"Tenor Trombone/stac/tenortbn_stac_{N}_(?P<vel>v\d)_rr(?P<rr>[12])\.wav"), ("vsco", rf"Trumpet/stac/Sum_SHTrumpet_stac_{N}_(?P<vel>v\d)_rr(?P<rr>[12])\.wav")], layers=["v2", "v3"], alias={"1": "v2", "2": "v3", "v4": None, "v1": None}, vel=[92, 127], split=[(0, 39), (40, 57), (58, 127)], len=(0.9, 0.7), auto=True, q=0.54),
    "horns": dict(take=[("vsco", rf"F Horn/sus/MOHorn_sus_{N}_(?P<vel>v1|v2|v3)_1\.wav")], layers=["v1", "v2", "v3"], vel=[60, 98, 127], len=(3.6, 3.0), loop=0.3, auto=True, sparse=True, q=0.54),
    "sax_tenor": dict(take=[("solosax", r"Samples/ten_(?P<vel>p|f)_\d+\.flac")], layers=["p", "f"], vel=[88, 127], len=(2.7, 2.4), loop=0.12, auto=True, thin=1, scale=(44, 76), keys=(47, 76), q=0.54),
    "sax_alto": dict(take=[("solosax", r"Samples/alt_(?P<vel>p|f)_\d+\.flac")], layers=["p", "f"], vel=[88, 127], len=(2.7, 2.4), loop=0.12, auto=True, thin=1, scale=(49, 81), keys=(53, 81), q=0.54),

    "flute": dict(take=[("vsco", rf"Flute/(?:susNV|susvib)/LDFlute_(?P<vel>susNV|susvib)_{N}_v1_[12]\.wav")], layers=["susNV", "susvib"], vel=[72, 127], len=(3.4, 3.0), loop=0.35, auto=True, q=0.54),
    "clarinet": dict(take=[("vsco", rf"Clarinet/susLong/DCClar_susLong_{N}_(?P<vel>v1|v2|v3)_rr1_sum\.wav")], layers=["v1", "v2", "v3"], vel=[58, 92, 127], len=(3.2, 2.8), loop=0.2, auto=True, q=0.54),
    "oboe": dict(take=[("vsco", rf"Oboe/Vib/Oboe_Vib_{N}_(?P<vel>v1|v3)_Main\.wav")], layers=["v1", "v3"], vel=[78, 127], len=(3.2, 2.8), loop=0.35, auto=True, q=0.54),
    "bassoon": dict(take=[("vsco", rf"Bassoon/vib/PSBassoon_{N}_(?P<vel>v1|v2)_[12]\.wav")], layers=["v1", "v2"], vel=[78, 127], len=(3.2, 2.8), loop=0.3, auto=True, q=0.54),
}

# Drum voices share General MIDI key numbers, so any groove can be played by any kit.
K = dict(kick=36, snare=38, stick=37, rim=40, hat=42, pedal=44, open=46, half=47, tom3=41, tom2=45, tom1=50, crash=49, crash2=57, ride=51, bell=53, stir=39,
         conga_h=62, conga_m=63, conga_l=64, bongo_h=60, bongo_l=61, cowbell=56, claves=75, shaker=70, shaker_u=71, tamb=54, tamb_s=55, guiro=73, guiro_l=74, cabasa=69,
         agogo_h=67, agogo_l=68, wood_h=76, wood_l=77, triangle=81, triangle_m=80, clap=39, darb_d=65, darb_t=66, frame=58, cajon_b=33, cajon_s=34, vibraslap=79, timb_h=52, timb_l=59, chimes=83,
         timp=47, bassdrum=35, cym_roll=84, gong=85, snare_roll=86, fingercym=82,
         ghe=90, pressure=91, ke=92, te=93, tun=100, na=110)

# Only individual acoustic strokes. The two pitched dayan attacks have
# twelve playback keys each, A3 to G#4 and its octave harmonic.
TABLA = dict(ghe=("ghe5", "ghe6"), pressure=("ghe2", "ghe3", "ghe7"),
             ke=("ke1", "ke2", "ke3"), te=("te1", "te2", "te_m"),
             tun=("tun1", "tun2", "tun3"), na=("tas1", "tas2", "tas3"))
SOURCES["tabla"]["files"] = [f"etc/samples/tabla_{x}.flac" for group in TABLA.values() for x in group]

# Parts describe actual takes. Gains mix synchronised microphones, and
# delay_ms shifts a close mic towards the first overhead transient while
# keeping the later room reflections in place.
def virt(voice, art, layers, n=2, length=1.2, mics=None, delay_ms=None, tune=0):
    m = mics or {"oh": 1.0, "mid": 0.48, "room": 0.25}
    drum = art.split("_")[0]
    return dict(voice=voice, source="virtuosity", path=f"Samples/{{mic}}/{drum}/{{mic}}_{art}_vl{{v}}{{rr}}.flac",
                layers=layers, n=n, len=length, mics=m, rr=drum in ("kick", "hh", "ride", "crash"),
                delay_ms=delay_ms or {}, tune=tune)

def rusty(voice, dir_, stem, layers, n=2, length=1.4, mics=None):
    return dict(voice=voice, source="rusty", path=f"Samples/{dir_}/{{mic}}/{stem}_vl{{v}}_rr{{r}}.flac", layers=layers, n=n, len=length, mics=mics or {"cl": 0.68, "oh": 0.83}, rr=True)

def swirly(voice, dir_, stem, layers, n=2, length=1.4, mics=None):
    return dict(voice=voice, source="swirly", path=f"Samples/{dir_}/{stem}_vl{{v}}_rr{{r}}{{mic}}.wav", layers=layers, n=n, len=length, mics=mics or {"": 1.0}, rr=True)

KITS = {
    # Jazz and funk: keep the room on the cymbals and bring the snare
    # mics into phase around the body of the drum.
    "kit_jazz": dict(stereo=True, q=0.56, parts=[
        virt("kick", "kick_snoff", [[1], [2], [3], [4]], 4, 0.88, {"kickmic": 1.0, "oh": 0.65, "mid": 0.48}),
        virt("snare", "snare_center", [[3, 5, 4, 6], [10, 12, 11, 13], [17, 19, 18, 20], [25, 27, 26, 28], [33, 35, 34, 36]], 4, 1.02,
             {"snaremic": 0.9, "oh": 0.72, "mid": 0.32, "room": 0.24}, {"snaremic": 1.83}),
        virt("rim", "snare_rimshot", [[3, 5, 4], [10, 12, 11]], 3, 0.94, {"snaremic": 0.92, "oh": 0.72, "room": 0.22}, {"snaremic": 1.55}),
        virt("stick", "snare_crossstick", [[4, 6, 5], [12, 14, 13]], 3, 0.65, {"snaremic": 0.9, "oh": 0.72, "room": 0.18}, {"snaremic": 1.45}),
        virt("hat", "hh_closed", [[1], [2], [3], [4]], 4, 0.46, {"oh": 1.0, "mid": 0.5, "snaremic": 0.2}),
        virt("pedal", "hh_pedal", [[1], [2], [3]], 4, 0.48, {"oh": 1.0, "mid": 0.5, "snaremic": 0.2}),
        virt("half", "hh_half", [[2], [3], [4]], 2, 1.0, {"oh": 1.0, "mid": 0.5, "snaremic": 0.2}),
        virt("open", "hh_open", [[2], [3], [4]], 2, 1.65, {"oh": 1.0, "mid": 0.5, "snaremic": 0.2}),
        virt("tom1", "htom_center", [[4, 5], [9, 10], [14, 15]], 2, 1.4, delay_ms={"oh": 2.04}),
        # This set has two toms. Tune separate off-centre strokes into the gap.
        virt("tom2", "ltom_offcenter", [[3, 4], [7, 8], [11, 12]], 2, 1.45, tune=4),
        virt("tom3", "ltom_center", [[4, 5], [9, 10], [14, 15]], 2, 1.6),
        virt("crash", "crash_crash", [[2], [3]], 2, 4.0),
        virt("crash2", "crash_sizzle", [[2], [3]], 2, 3.8),
        virt("ride", "ride_ride", [[1], [2], [3]], 4, 2.7),
        virt("bell", "ride_bell", [[2], [3]], 2, 2.45),
    ]),
    # The bottom mic on this snare is about 10 dB hotter than the top.
    # Let the skin carry the stroke and keep the wires underneath.
    "kit_rock": dict(stereo=True, q=0.56, parts=[
        rusty("kick", "kick_24/kick", "k", [[3], [6], [8], [11], [13]], 4, 0.78, {"kick": 1.0, "sn": 0.18, "oh": 0.48}),
        rusty("snare", "snare_14/center", "sn_center", [[1], [3], [5], [6], [8], [10]], 4, 1.0, {"top": 1.0, "btm": 0.17, "oh": 0.6}),
        rusty("rim", "snare_14/rimshot", "sn_rims", [[2], [4], [6]], 3, 1.0, {"top": 1.0, "btm": 0.22, "oh": 0.62}),
        rusty("stick", "snare_14/sidestick", "sn_ss", [[2], [4]], 3, 0.65, {"top": 0.9, "oh": 0.56}),
        rusty("hat", "hihat_14/tc", "ht_tc", [[1], [3], [4], [6], [8]], 4, 0.42),
        rusty("pedal", "hihat_14/chik", "ht_chik", [[2], [4]], 3, 0.46),
        rusty("half", "hihat_14/ho", "ht_ho", [[2], [4]], 3, 1.24),
        rusty("open", "hihat_14/open", "ht_open", [[2], [4], [6]], 2, 1.9),
        rusty("tom1", "tom_14/center", "t14", [[2], [4], [6]], 2, 1.3, {"cl": 1.0, "oh": 0.55}),
        rusty("tom2", "tom_15/center", "t15", [[2], [4], [7]], 2, 1.5, {"cl": 1.0, "oh": 0.55}),
        rusty("tom3", "tom_18/center", "t18", [[2], [4], [6]], 2, 1.8, {"cl": 1.0, "oh": 0.55}),
        rusty("crash", "crash_17/cr", "cr", [[3], [5]], 2, 4.0),
        rusty("crash2", "china_18/cn", "cn", [[3], [5]], 2, 3.0),
        rusty("ride", "ride_22/rd", "rd", [[3], [6], [9]], 3, 2.7),
        rusty("bell", "ride_22/bl", "rd_bl", [[2], [4]], 2, 2.4),
    ]),
    # The same two drum sets as they sound on a finished record, see studio.py.
    "kit_loud": dict(stereo=True, q=0.5, parts=[
        rusty("kick", "kick_24/kick", "k", [[3], [6], [8], [11], [13]], 4, 0.5, {"kick": 1.0, "sn": 0.1, "oh": 0.3}),
        rusty("snare", "snare_14/center", "sn_center", [[1], [3], [5], [6], [8], [10]], 4, 0.7, {"top": 1.0, "btm": 0.25, "oh": 0.55}),
        rusty("rim", "snare_14/rimshot", "sn_rims", [[2], [4], [6]], 3, 0.75, {"top": 1.0, "btm": 0.28, "oh": 0.6}),
        rusty("stick", "snare_14/sidestick", "sn_ss", [[2], [4]], 3, 0.5, {"top": 0.9, "oh": 0.56}),
        rusty("hat", "hihat_14/tc", "ht_tc", [[1], [3], [4], [6], [8]], 4, 0.42),
        rusty("pedal", "hihat_14/chik", "ht_chik", [[2], [4]], 3, 0.4),
        rusty("half", "hihat_14/ho", "ht_ho", [[2], [4]], 3, 1.1),
        rusty("open", "hihat_14/open", "ht_open", [[2], [4], [6]], 2, 1.6),
        rusty("tom1", "tom_14/center", "t14", [[2], [4], [6]], 2, 1.0, {"cl": 1.0, "oh": 0.4}),
        rusty("tom2", "tom_15/center", "t15", [[2], [4], [7]], 2, 1.1, {"cl": 1.0, "oh": 0.4}),
        rusty("tom3", "tom_18/center", "t18", [[2], [4], [6]], 2, 1.3, {"cl": 1.0, "oh": 0.4}),
        rusty("crash", "crash_17/cr", "cr", [[3], [5]], 2, 2.8),
        rusty("crash2", "china_18/cn", "cn", [[3], [5]], 2, 2.2),
        rusty("ride", "ride_22/rd", "rd", [[3], [6], [9]], 3, 2.0),
        rusty("bell", "ride_22/bl", "rd_bl", [[2], [4]], 2, 1.8),
    ]),
    # Brushes. The complementary cross-stick and bell are quiet takes
    # from Big Rusty, since Swirly has neither articulation.
    "kit_brush": dict(stereo=False, q=0.56, parts=[
        swirly("kick", "kick_buzz", "buzz_kick_with_snare_buzz", [[3], [6], [9]], 3, 0.8),
        swirly("snare", "snare_main", "snare_hit", [[2], [5], [8], [11]], 4, 0.91, {"_top": 1.0, "_btm": 0.28}),
        swirly("rim", "snare_dig", "snare_dig", [[2], [5]], 3, 0.86, {"_top": 1.0, "_btm": 0.28}),
        rusty("stick", "snare_14/sidestick", "sn_ss", [[1], [2]], 3, 0.6, {"top": 0.7, "oh": 0.72}),
        dict(voice="stir", source="swirly", path="Samples/snare_stir/stir_dl{v}_skin_rr{r}{mic}.wav", layers=[[1], [2], [3]], n=3, len=1.6, mics={"": 1.0}, rr=True),
        swirly("hat", "hat_closed", "hh_closed", [[3], [6], [10]], 4, 0.5),
        swirly("pedal", "hat_foot", "hh_foot", [[3], [6]], 3, 0.5),
        swirly("half", "hat_half", "hh_half", [[3], [7]], 2, 1.1),
        swirly("open", "hat_open", "hh_open", [[4], [9]], 2, 1.6),
        swirly("tom1", "tom_mhi", "tom_mhi", [[4], [8]], 2, 1.2),
        swirly("tom2", "tom_mlow", "tom_mlow", [[4], [8]], 2, 1.3),
        swirly("tom3", "tom_floor", "tom_floor", [[4], [9]], 2, 1.5),
        swirly("crash", "crash", "crash", [[4], [9]], 2, 3.6),
        swirly("crash2", "splash", "splash", [[3], [7]], 2, 1.9),
        swirly("ride", "ride", "ride", [[3], [7], [11]], 3, 2.6),
        rusty("bell", "ride_22/bl", "rd_bl", [[1], [2]], 2, 2.0),
    ]),
    "perc": dict(stereo=False, files=[
        *((voice, "tabla", r"tabla_(?:" + "|".join(takes) + r")\.flac$", 1.25)
          for voice, takes in TABLA.items()),
        ("conga_h", "vcsl", r"Conga/Quinto_HitN_v(?P<vel>[123])_rr(?P<rr>\d)_Sum", 0.8), ("conga_m", "vcsl", r"Conga/Quinto_HitFM1_v(?P<vel>[12])_rr(?P<rr>\d)_Sum", 0.4),
        ("conga_l", "vcsl", r"Conga/Conga_HitN_v(?P<vel>[123])_rr(?P<rr>\d)_Sum", 0.9), ("bongo_h", "vcsl", r"Bongos/BongoH_Hit1_v(?P<vel>[123])_rr(?P<rr>\d)_Mid", 0.5),
        ("bongo_l", "vcsl", r"Bongos/BongoL_Hit1_v(?P<vel>[123])_rr(?P<rr>\d)_Mid", 0.6), ("cowbell", "vcsl", r"Cowbells/Cowbell1_Normal_v(?P<vel>[23])_rr(?P<rr>\d)_Mid", 0.7),
        ("claves", "vcsl", r"Claves/Claves1_Hit_v(?P<vel>[123])_rr(?P<rr>\d)_Mid", 0.4), ("shaker", "vcsl", r"Shaker, Small/Mid_ShakerHighFaster_Down_rr(?P<rr>\d)", 0.4),
        ("shaker_u", "vcsl", r"Shaker, Small/Mid_ShakerHighFaster_Up_rr(?P<rr>\d)", 0.4), ("tamb", "vcsl", r"Tambourine 1/Tamb1_Hit_v(?P<vel>[12])_rr(?P<rr>\d)_Mid", 0.8),
        ("tamb_s", "vcsl", r"Tambourine 1/Tamb1_Shake_rr(?P<rr>\d)_Mid", 0.5), ("guiro", "vcsl", r"Guiro/Guiro_Hit_rr(?P<rr>\d)_Mid", 0.4), ("guiro_l", "vcsl", r"Guiro/Guiro_Slow_rr(?P<rr>\d)_Mid", 0.9),
        ("cabasa", "vcsl", r"Cabasa/Cabasa1_Rub_v(?P<vel>[12])_rr(?P<rr>\d)_Mid", 0.5), ("agogo_h", "vcsl", r"Agogo Bells/Agogo_High_v(?P<vel>[123])_rr(?P<rr>\d)_Mid", 0.8),
        ("agogo_l", "vcsl", r"Agogo Bells/Agogo_Low_v(?P<vel>[12])_rr(?P<rr>\d)_Mid", 0.9), ("wood_h", "vcsl", r"Woodblock/wood_click_f_rr(?P<rr>\d)", 0.4), ("wood_l", "vcsl", r"Woodblock/wood_click3_vl(?P<vel>\d)", 0.4),
        ("triangle", "vcsl", r"Triangles/.*triangle1_hit_mp\.", 2.4), ("triangle_m", "vcsl", r"Triangles/.*triangle1_hit_mp_muted(?P<rr>\d)", 0.4), ("clap", "vcsl", r"Claps/Clap_rr(?P<rr>\d)", 0.7),
        ("darb_d", "vcsl", r"Darbuka/Darbuka_1_hit_vl(?P<vel>\d)_rr(?P<rr>\d)", 0.8), ("darb_t", "vcsl", r"Darbuka/Darbuka_3_hit_vl(?P<vel>\d)_rr(?P<rr>\d)", 0.5), ("frame", "vcsl", r"Frame Drum/HDrumL_Hit_v(?P<vel>[23])_rr(?P<rr>\d)_Sum", 1.6),
        ("cajon_b", "vcsl", r"Cajon/Cajon_hit1_(?P<vel>mp|f|fff)_rr(?P<rr>\d)", 0.7), ("cajon_s", "vcsl", r"Cajon/Cajon_hit2_(?P<vel>pp|mp|f)_rr(?P<rr>\d)", 0.5), ("vibraslap", "vcsl", r"Vibraslap/.*vibraslap_rr(?P<rr>[12])", 1.8),
        ("fingercym", "vcsl", r"Finger Cymbals/Fing_Cymb", 2.4), ("chimes", "vcsl", r"Mark Trees/.*windchimes_slowAsc1", 4.0),
    ]),
    "orch_perc": dict(stereo=True, files=[
        ("bassdrum", "vcsl", r"Bass Drum 2/bassdrum_hit_(?P<vel>mp1|mf1|f|ff)\.", 3.0), ("crash", "vcsl", r"Suspended Cymbal 1/susCymb1_hit_(?P<vel>mp1|f1|fff1)\.", 4.5),
        ("cym_roll", "vcsl", r"Suspended Cymbal 1/susCymb1_cresc_4s", 7.0), ("gong", "vcsl", r"Gong 1/gong_(?P<vel>mp|f)\.|Gong 1/gong_2_(?P<rr>f)\.", 6.0), ("triangle", "vcsl", r"Triangles/.*triangle1_hit_mp\.", 2.4),
        ("snare", "vcsl", r"Legacy Snares/.*snare1_(?P<vel>mp|f|fff)_rr(?P<rr>[12])\.", 0.9),
    ]),
}
KITS["kit_studio"] = dict(KITS["kit_rock"], q=0.5)
