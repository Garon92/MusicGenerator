"""Which recordings go into the bank, where they come from and under what licence.

Every source is CC0, CC BY or the Unlicense, so the result may be shipped inside the app.
`build_bank.py` downloads exactly the files matched here, nothing else.
"""

SOURCES = {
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
    "piano": dict(take=[("salamander", rf"Samples/{N}v(?P<vel>4|9|13)\.flac")], layers=["4", "9", "13"], vel=[58, 98, 127], keys=(33, 100), len=(7.0, 2.2), stereo=True, q=0.45),
    "rhodes": dict(take=[("jrhodes", rf"As_(?P<midi>\d+)__{N}_(?P<vel>\d+)-mono\.flac")], layers="centroid:3", vel=[60, 100, 127], len=(5.0, 2.0)),
    "wurli": dict(take=[("epianos", rf"Wurlitzer EP200/Samples/{N}(?P<vel>pp|mp|f|ff)\.flac")], layers=["pp", "mp", "f", "ff"], vel=[45, 80, 108, 127], len=(3.6, 1.6), sparse=True),
    "harpsi": dict(take=[("vcsl", rf"Harpsichord, Flemish/.*HarpsiRH_High_Far_{N}_rr\d\.wav")], len=(3.2, 1.4), stereo=False),
    "pipeorgan": dict(take=[("vcsl", rf"Pipe Organ/.*Rode_Man3Open_{N}\.wav")], len=(4.0, 4.0), loop=0.6, stereo=True),
    "accordion": dict(take=[("accordion", rf".*/(?P<midi>\d+)?[^/]*?{N}[^/]*\.flac")], len=(3.5, 3.0), loop=0.25, auto=True),
    "harmonica": dict(take=[("vcsl", rf"Harmonica-Hohner-Special20-C/.*Special20_(?P<vel>Soft|Normal)_{N}\.wav"), ("vcsl", rf"Harmonica-Hohner-Special20-F/.*Special20_(?P<vel>Soft|Normal)_{N}\.wav")], layers=["Soft", "Normal"], vel=[80, 127], len=(3.0, 2.4), loop=0.18, sparse=True),

    "bass_finger": dict(take=[("growly", rf"sustain/{N}_(?P<vel>p|mf|f|ff)_rr(?P<rr>[12])\.wav")], layers=["p", "f", "ff"], alias={"mf": "f"}, vel=[70, 108, 127], len=(3.2, 2.0), sr=32000, transpose=-12, auto=True),
    "bass_flat": dict(take=[("pasta", rf"fetuccine/{N}_vl(?P<vel>2|3|4)_rr(?P<rr>[12])\.wav")], layers=["2", "3", "4"], vel=[70, 108, 127], len=(3.0, 1.6), sr=32000, auto=True, maxkey=62),
    "bass_upright": dict(take=[("meatbass", rf"Samples/pizz/{N}_vl(?P<vel>2|3|4)_rr(?P<rr>[12])\.wav")], layers=["2", "3", "4"], vel=[70, 108, 127], len=(2.6, 1.6), sr=32000, auto=True),

    "gtr_di": dict(take=[("emily", rf"notes/{N}_(?P<vel>mp|mf|f)_rr(?P<rr>[12])\.wav")], layers=["mp", "mf", "f"], vel=[62, 100, 127], len=(3.6, 2.0), auto=True),
    "gtr_jazz": dict(take=[("shiny", rf"Samples/electric/{N}_vl(?P<vel>2|3)_rr(?P<rr>[12])_2\.wav")], layers=["2", "3"], vel=[80, 127], len=(3.4, 1.8), auto=True),
    "gtr_steel": dict(take=[("shiny", rf"Samples/acoustic/{N}_vl(?P<vel>2|3|4)_rr(?P<rr>[12])_1\.wav")], layers=["2", "3", "4"], vel=[62, 100, 127], len=(3.4, 1.8), auto=True),
    "gtr_nylon": dict(take=[("nylon", rf".*/{N}[^/]*\.flac")], len=(3.6, 2.0), auto=True),
    "banjo": dict(take=[("ganjo", rf"Common/Banjo_Common - {N}(?:_(?P<rr>[23]))?\.wav")], len=(1.8, 1.0), auto=True),
    "harp": dict(take=[("vcsl", rf"Concert Harp/.*KSHarp_{N}_(?:mf\d|f1|p1)\.wav")], len=(4.0, 2.0), auto=True, dedup=True),
    "kalimba": dict(take=[("vcsl", rf"Kalimba, Tanzania/.*Main_{N}_k\d+_\d+_\d+_rr\d\.wav")], len=(1.8, 1.0), auto=True, dedup=True),
    "vibes": dict(take=[("vcsl", rf"Vibraphone/.*Vibes_soft_{N}_(?P<vel>v\d)_rr\d_Main\.wav"), ("vcsl", rf"Vibraphone/.*Vibes_hard_{N}_(?P<vel>v3)_rr\d_Main\.wav")], layers=["v1", "v2", "v3"], vel=[60, 100, 127], len=(4.0, 2.4), auto=True),
    "marimba": dict(take=[("vcsl", rf"Marimba/.*Outrigger_{N}_(?P<vel>soft|med|loud)_\d+\.wav")], layers=["soft", "med", "loud"], vel=[60, 100, 127], len=(1.8, 0.8), auto=True),
    "glock": dict(take=[("vcsl", rf"Glockenspiel/glock_medium_{N}_\d+\.wav")], len=(2.4, 1.6), auto=True),
    "tubular": dict(take=[("vcsl", rf"Tubular Bells 1/chimes_{N}_(?:ff|f|fff)_rr\d\.wav")], len=(5.0, 4.0), auto=True),
    "timpani": dict(take=[("vcsl", r"Timpani 1/.*Timpani(?P<drum>\d)_Hit_(?P<vel>v2|v3|v4)_rr(?P<rr>\d)_Sum\.wav")], layers=["v2", "v3", "v4"], vel=[60, 100, 127], len=(3.0, 3.0), auto=True, stereo=True, bydrum=True),
    "steelpan": dict(take=[("steeldrum", rf"flac/SteelDrum_(?P<midi>0(?:60|63|66|69|72|75|78|81|84))_+[^/]*_4\.flac")], len=(1.6, 1.0)),

    "strings": dict(take=[("vsco", rf"Cello Section/susvib/susvib_{N}_(?P<vel>v1|v3)_1\.wav"), ("vsco", rf"Viola Section/susvib/ViolaEns_susvib_{N}_(?P<vel>v1|v2)_1\.wav"), ("vsco", rf"Violin Section/susVib/VlnEns_susVib_{N}_(?P<vel>v1|v2)\.wav")], layers=["v1", "v2"], alias={"v3": "v2"}, vel=[78, 127], split=[(0, 52), (53, 64), (65, 127)], len=(4.2, 4.2), loop=0.9, stereo=True, auto=True),
    "strings_spic": dict(take=[("vsco", rf"Cello Section/spic/spic_{N}_(?P<vel>v\d)_RR(?P<rr>\d)\.wav"), ("vsco", rf"Viola Section/spic/Violas_spic_{N}_(?P<vel>v\d)_rr(?P<rr>\d)\.wav"), ("vsco", rf"Violin Section/Spic/VlnEns_Spic_{N}_(?P<vel>v\d)_rr(?P<rr>\d)\.wav")], layers=["v1", "v2"], vel=[84, 127], split=[(0, 52), (53, 64), (65, 127)], len=(0.9, 0.7), stereo=True, auto=True),
    "strings_pizz": dict(take=[("vsco", rf"Cello Section/pizzT/pizzT_{N}_(?P<vel>v2)_RR(?P<rr>\d)\.wav"), ("vsco", rf"Viola Section/pizz/[A-Za-z]+_[a-z]+_{N}_(?P<vel>v2)_rr(?P<rr>\d)\.wav"), ("vsco", rf"Violin Section/Pizz/VlnEns_Pizz_{N}_(?P<vel>v2)_rr(?P<rr>\d)\.wav")], layers=["v2"], vel=[127], split=[(0, 52), (53, 64), (65, 127)], len=(1.2, 0.8), stereo=True, auto=True),
    "violin": dict(take=[("vsco", rf"Solo Violin/Arco Vib/LLVln_ArcoVib_{N}_(?P<vel>p|f)\.wav")], layers=["p", "f"], vel=[80, 127], len=(3.8, 3.0), loop=0.35, auto=True),
    "cello": dict(take=[("cello", rf"Samples/sus/{N}_(?P<vel>mp|f)_d\.wav")], layers=["mp", "f"], vel=[84, 127], len=(3.8, 3.2), loop=0.35, auto=True),
    "contrabass": dict(take=[("vsco", rf"Solo Contrabass/SusVib/BKCtbss_SusVib_{N}_(?P<vel>v3)_rr1\.wav")], layers=["v3"], vel=[127], len=(3.8, 3.2), loop=0.35, sr=32000, auto=True),

    "trumpet": dict(take=[("vsco", rf"Trumpet/susvib/Sum_SHTrumpet_susvib_{N}_(?P<vel>v1|v2)_rr1\.wav")], layers=["v1", "v2"], vel=[84, 127], len=(3.2, 2.6), loop=0.2, auto=True),
    "trumpet_mute": dict(take=[("vsco", rf"harmonM-sus/Sum_SHTrumpet_harmonM-sus_{N}_(?P<vel>v1|v3)_rr1\.wav")], layers=["v1", "v3"], vel=[84, 127], len=(3.0, 2.4), loop=0.2, auto=True),
    "brass": dict(take=[("vsco", rf"Tuba/sus/Tuba3_sus_{N}_(?P<vel>v2|v3)_rr1_Mid\.wav"), ("vsco", rf"Tenor Trombone/sus/tenortbn_sus_{N}_(?P<vel>v2|v3)_1\.wav"), ("vsco", rf"Trumpet/sus/Sum_SHTrumpet_sus_{N}_(?P<vel>v1|v3)_rr1\.wav")], layers=["v2", "v3"], alias={"v1": "v2"}, vel=[92, 127], split=[(0, 39), (40, 57), (58, 127)], len=(3.0, 2.6), loop=0.2, auto=True),
    "brass_stab": dict(take=[("vsco", rf"Tuba/stac/Tuba3_stac_{N}_(?P<vel>v\d)_rr(?P<rr>[12])_Sum\.wav"), ("vsco", rf"Tenor Trombone/stac/tenortbn_stac_{N}_(?P<vel>v\d)_rr(?P<rr>[12])\.wav"), ("vsco", rf"Trumpet/stac/Sum_SHTrumpet_stac_{N}_(?P<vel>v\d)_rr(?P<rr>[12])\.wav")], layers=["v2", "v3"], alias={"v4": None, "v1": None}, vel=[92, 127], split=[(0, 39), (40, 57), (58, 127)], len=(0.9, 0.7), auto=True),
    "horns": dict(take=[("vsco", rf"F Horn/sus/MOHorn_sus_{N}_(?P<vel>v1|v2|v3)_1\.wav")], layers=["v1", "v2", "v3"], vel=[60, 98, 127], len=(3.6, 3.0), loop=0.3, auto=True),
    "sax_tenor": dict(take=[("solosax", r"Samples/ten_(?P<vel>p|f)_\d+\.flac")], layers=["p", "f"], vel=[88, 127], len=(3.0, 2.6), loop=0.12, auto=True, thin=2, scale=(44, 76)),
    "sax_alto": dict(take=[("solosax", r"Samples/alt_(?P<vel>p|f)_\d+\.flac")], layers=["p", "f"], vel=[88, 127], len=(3.0, 2.6), loop=0.12, auto=True, thin=2, scale=(49, 81)),

    "flute": dict(take=[("vsco", rf"Flute/susvib/LDFlute_susvib_{N}_v1_1\.wav")], len=(3.4, 3.0), loop=0.35, auto=True),
    "clarinet": dict(take=[("vsco", rf"Clarinet/susLong/DCClar_susLong_{N}_(?P<vel>v1|v3)_rr1_sum\.wav")], layers=["v1", "v3"], vel=[84, 127], len=(3.2, 2.8), loop=0.2, auto=True),
    "oboe": dict(take=[("vsco", rf"Oboe/Vib/Oboe_Vib_{N}_(?P<vel>v3)_Main\.wav")], layers=["v3"], vel=[127], len=(3.2, 2.8), loop=0.35, auto=True),
    "bassoon": dict(take=[("vsco", rf"Bassoon/vib/PSBassoon_{N}_(?P<vel>v2)_1\.wav")], layers=["v2"], vel=[127], len=(3.2, 2.8), loop=0.3, auto=True),
}

# Drum voices share General MIDI key numbers, so any groove can be played by any kit.
K = dict(kick=36, snare=38, stick=37, rim=40, hat=42, pedal=44, open=46, half=47, tom3=41, tom2=45, tom1=50, crash=49, crash2=57, ride=51, bell=53, stir=39,
         conga_h=62, conga_m=63, conga_l=64, bongo_h=60, bongo_l=61, cowbell=56, claves=75, shaker=70, shaker_u=71, tamb=54, tamb_s=55, guiro=73, guiro_l=74, cabasa=69,
         agogo_h=67, agogo_l=68, wood_h=76, wood_l=77, triangle=81, triangle_m=80, clap=39, darb_d=65, darb_t=66, frame=58, cajon_b=33, cajon_s=34, vibraslap=79, timb_h=52, timb_l=59, chimes=83,
         timp=47, bassdrum=35, cym_roll=84, gong=85, snare_roll=86, fingercym=82)

# take: list of (source, regex with groups vel, rr) and mic gains; layers: [[vel values], ...] soft to loud
def virt(voice, art, layers, n=2, length=1.2, mics=None):
    m = mics or {"oh": 1.0, "mid": 0.6, "room": 0.25}
    drum = {"kick": "kick", "snare": "snare", "hh": "hh", "ride": "ride", "crash": "crash", "htom": "htom", "ltom": "ltom"}[art.split("_")[0]]
    return dict(voice=voice, source="virtuosity", path=f"Samples/{{mic}}/{drum}/{{mic}}_{art}_vl{{v}}{{rr}}.flac", layers=layers, n=n, len=length, mics=m, rr=drum in ("kick", "hh", "ride", "crash"))

def rusty(voice, dir_, stem, layers, n=2, length=1.4, mics=None):
    return dict(voice=voice, source="rusty", path=f"Samples/{dir_}/{{mic}}/{stem}_vl{{v}}_rr{{r}}.flac", layers=layers, n=n, len=length, mics=mics or {"cl": 0.8, "oh": 0.7}, rr=True)

def swirly(voice, dir_, stem, layers, n=2, length=1.4, mics=None):
    return dict(voice=voice, source="swirly", path=f"Samples/{dir_}/{stem}_vl{{v}}_rr{{r}}{{mic}}.wav", layers=layers, n=n, len=length, mics=mics or {"": 1.0}, rr=True)

KITS = {
    # Jazz and funk: a live club kit played with sticks.
    "kit_jazz": dict(stereo=True, parts=[
        virt("kick", "kick_snoff", [[1], [2], [3], [4]], 3, 0.9, {"kickmic": 1.0, "oh": 0.45, "mid": 0.35}),
        virt("snare", "snare_center", [[4, 5, 6], [11, 12, 13], [18, 19, 20], [26, 27, 28], [33, 34, 35]], 3, 0.9, {"snaremic": 0.9, "oh": 0.6, "mid": 0.3, "room": 0.2}),
        virt("rim", "snare_rimshot", [[4, 5], [10, 11]], 2, 0.9, {"snaremic": 0.9, "oh": 0.6, "room": 0.2}),
        virt("stick", "snare_crossstick", [[4, 5, 6], [12, 13, 14]], 3, 0.6, {"snaremic": 0.9, "oh": 0.6, "room": 0.2}),
        virt("hat", "hh_closed", [[1], [2], [3], [4]], 4, 0.45, {"oh": 0.9, "mid": 0.4, "snaremic": 0.3}),
        virt("pedal", "hh_pedal", [[1], [2], [3]], 3, 0.45, {"oh": 0.9, "mid": 0.4, "snaremic": 0.3}),
        virt("half", "hh_half", [[2], [3], [4]], 2, 1.0, {"oh": 0.9, "mid": 0.4, "snaremic": 0.3}),
        virt("open", "hh_open", [[2], [3], [4]], 2, 1.7, {"oh": 0.9, "mid": 0.4, "snaremic": 0.3}),
        virt("tom1", "htom_center", [[4, 5], [9, 10], [14, 15]], 2, 1.4),
        virt("tom2", "ltom_center", [[4, 5], [9, 10], [14, 15]], 2, 1.6),
        virt("crash", "crash_crash", [[2], [3]], 2, 3.4),
        virt("crash2", "crash_sizzle", [[2], [3]], 1, 3.4),
        virt("ride", "ride_ride", [[1], [2], [3]], 4, 2.6),
        virt("bell", "ride_bell", [[2], [3]], 2, 2.4),
    ]),
    # Rock, metal, pop: a big ringing kit with close microphones.
    "kit_rock": dict(stereo=True, parts=[
        rusty("kick", "kick_24/kick", "k", [[4], [8], [11], [13]], 3, 0.8, {"kick": 1.0, "sn": 0.15, "oh": 0.4}),
        rusty("snare", "snare_14/center", "sn_center", [[2], [4], [6], [8], [10]], 3, 1.0, {"top": 0.9, "btm": 0.35, "oh": 0.6}),
        rusty("rim", "snare_14/rimshot", "sn_rims", [[3], [6]], 3, 1.0, {"top": 0.9, "btm": 0.35, "oh": 0.6}),
        rusty("stick", "snare_14/sidestick", "sn_ss", [[2], [4]], 3, 0.6, {"top": 0.9, "oh": 0.5}),
        rusty("hat", "hihat_14/tc", "ht_tc", [[2], [4], [6], [8]], 4, 0.4),
        rusty("pedal", "hihat_14/chik", "ht_chik", [[2], [4]], 3, 0.4),
        rusty("half", "hihat_14/ho", "ht_ho", [[2], [4]], 3, 1.3),
        rusty("open", "hihat_14/open", "ht_open", [[2], [4], [6]], 2, 1.9),
        rusty("tom1", "tom_14/center", "t14", [[2], [4], [6]], 2, 1.3),
        rusty("tom2", "tom_15/center", "t15", [[2], [4], [7]], 2, 1.5),
        rusty("tom3", "tom_18/center", "t18", [[2], [4], [6]], 2, 1.8),
        rusty("crash", "crash_17/cr", "cr", [[3], [5]], 2, 3.6),
        rusty("crash2", "china_18/cn", "cn", [[3], [5]], 1, 2.8),
        rusty("ride", "ride_22/rd", "rd", [[3], [6], [9]], 3, 2.6),
        rusty("bell", "ride_22/bl", "rd_bl", [[2], [4]], 2, 2.4),
    ]),
    # Ballads, bossa and quiet blues: brushes.
    "kit_brush": dict(stereo=False, parts=[
        swirly("kick", "kick_buzz", "buzz_kick_with_snare_buzz", [[3], [6], [9]], 2, 0.8),
        swirly("snare", "snare_main", "snare_hit", [[2], [5], [8], [11]], 3, 0.8, {"_top": 0.9, "_btm": 0.35}),
        swirly("rim", "snare_dig", "snare_dig", [[2], [5]], 3, 0.8, {"_top": 0.9, "_btm": 0.35}),
        dict(voice="stir", source="swirly", path="Samples/snare_stir/stir_dl{v}_skin_rr{r}{mic}.wav", layers=[[1], [2], [3]], n=3, len=1.6, mics={"": 1.0}, rr=True),
        swirly("hat", "hat_closed", "hh_closed", [[3], [6], [10]], 3, 0.5),
        swirly("pedal", "hat_foot", "hh_foot", [[3], [6]], 3, 0.5),
        swirly("open", "hat_open", "hh_open", [[4], [9]], 2, 1.6),
        swirly("tom1", "tom_mhi", "tom_mhi", [[4], [8]], 2, 1.2),
        swirly("tom3", "tom_floor", "tom_floor", [[4], [9]], 2, 1.5),
        swirly("crash", "crash", "crash", [[4], [9]], 2, 3.0),
        swirly("ride", "ride", "ride", [[3], [7], [11]], 3, 2.6),
    ]),
    "perc": dict(stereo=False, files=[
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
