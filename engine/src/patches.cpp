#include "patches.h"
#include <unordered_map>

namespace mg {

// clang-format off
static const std::vector<Patch> kPatches = {
    // Keyboards
    {.id="piano", .fam="piano", .bank="piano", .lo=40, .hi=90, .r=0.29f, .dyn=24, .cutVel=1, .voicing=Voicing::Open, .size=4, .hp=45, .midHz=320, .midDb=-2, .highDb=0.6f, .poly=26},
    {.id="piano_soft", .fam="piano", .bank="piano", .lo=40, .hi=86, .r=0.45f, .dyn=16, .cut=2100, .cutVel=1.2f, .track=0.5f, .voicing=Voicing::Open, .size=4, .hp=50, .midHz=400, .midDb=-2, .rev=0.08f, .poly=26},
    {.id="piano_bright", .fam="piano", .bank="piano", .lo=45, .hi=93, .r=0.16f, .dyn=18, .voicing=Voicing::Triad, .size=4, .hp=130, .midHz=2500, .midDb=2.5f, .highDb=3, .comp=0.5f, .poly=24},
    {.id="rhodes", .fam="keys", .bank="rhodes", .acoustic=0.7f, .lo=43, .hi=84, .r=0.18f, .dyn=18, .voicing=Voicing::Rootless, .size=4, .hp=70, .midHz=350, .midDb=-1.5f, .chorus=0.35f, .trem=0.28f, .tremHz=4.4f, .poly=20},
    {.id="rhodes_dark", .fam="keys", .bank="rhodes", .acoustic=0.6f, .lo=43, .hi=80, .r=0.25f, .dyn=14, .cut=1500, .cutVel=1, .voicing=Voicing::Rootless, .size=4, .hp=70, .chorus=0.5f, .trem=0.35f, .tremHz=3.1f, .sat=0.25f, .rev=0.05f, .poly=20},
    {.id="wurli", .fam="keys", .bank="wurli", .acoustic=0.7f, .lo=43, .hi=84, .r=0.1f, .dyn=18, .voicing=Voicing::Rootless, .size=4, .hp=90, .trem=0.35f, .tremHz=5.4f, .sat=0.3f, .poly=18},
    {.id="fm_piano", .fam="keys", .kind=Kind::Fm, .acoustic=0.2f, .lo=45, .hi=86, .a=0.002f, .d=1.7f, .s=0, .r=0.25f, .r1=1, .i1=1.1f, .d1=0.9f, .r2=14, .i2=0.45f, .d2=0.12f, .voicing=Voicing::Open, .size=4, .hp=80, .chorus=0.6f, .rev=0.06f},
    {.id="clav", .fam="keys", .kind=Kind::Pluck, .acoustic=0.5f, .lo=43, .hi=76, .d=0.9f, .s=0, .r=0.03f, .cut=4200, .cutVel=1, .res=0.3f, .voicing=Voicing::Rootless, .size=3, .hp=160, .midHz=1300, .midDb=4, .sat=0.35f},
    {.id="harpsi", .fam="keys", .bank="harpsi", .lo=40, .hi=84, .r=0.08f, .dyn=8, .voicing=Voicing::Triad, .size=4, .hp=80, .midHz=2850, .midDb=-2.6f, .highDb=-2.5f, .rev=0.17f, .poly=20},
    {.id="organ", .fam="organ", .kind=Kind::Organ, .acoustic=0.6f, .lo=45, .hi=84, .a=0.004f, .r=0.05f, .dyn=8, .voicing=Voicing::Rootless, .size=4, .hp=90, .leslie=0.8f, .sat=0.3f},
    {.id="organ_soft", .fam="organ", .kind=Kind::Organ, .acoustic=0.6f, .lo=43, .hi=79, .a=0.03f, .r=0.12f, .dyn=8, .cut=3200, .voicing=Voicing::Open, .size=4, .hp=70, .leslie=0.4f},
    {.id="pipeorgan", .fam="organ", .bank="pipeorgan", .lo=36, .hi=84, .a=0.03f, .r=0.35f, .dyn=6, .voicing=Voicing::Open, .size=4, .hp=40, .rev=0.25f},
    {.id="accordion", .fam="folk", .bank="accordion", .lo=50, .hi=79, .a=0.02f, .r=0.07f, .dyn=12, .voicing=Voicing::Triad, .size=3, .hp=150, .midHz=1810, .midDb=-2.1f, .highDb=-2.f, .rev=0.11f},

    // Basses
    {.id="bass_upright", .fam="bass", .bank="bass_upright", .lo=28, .hi=52, .r=0.09f, .dyn=14, .mono=true, .hp=34, .lowDb=1.5f, .midHz=900, .midDb=2, .comp=0.5f, .poly=3},
    {.id="bass_finger", .fam="bass", .bank="bass_finger", .lo=28, .hi=52, .r=0.06f, .dyn=14, .mono=true, .hp=34, .lowDb=2, .midHz=750, .midDb=1.5f, .highDb=-2, .sat=0.2f, .comp=0.65f, .poly=3},
    {.id="bass_pick", .fam="bass", .bank="bass_finger", .lo=28, .hi=50, .r=0.05f, .dyn=10, .mono=true, .hp=38, .lowDb=1, .midHz=1500, .midDb=4, .highDb=2, .sat=0.6f, .comp=0.7f, .poly=3},
    {.id="bass_flat", .fam="bass", .bank="bass_flat", .lo=28, .hi=50, .r=0.07f, .dyn=12, .cut=1900, .cutVel=1, .mono=true, .hp=32, .lowDb=3, .comp=0.6f, .poly=3},
    {.id="bass_moog", .fam="bass", .kind=Kind::Analog, .acoustic=0.1f, .lo=26, .hi=50, .a=0.003f, .d=0.4f, .s=0.75f, .r=0.07f, .dyn=10, .cut=240, .cutVel=1, .cutEnv=2.4f, .fd=0.22f, .fs=0.2f, .res=0.3f, .wave=0, .wave2=1, .det2=0.05f, .mix2=0.6f, .sub=0.35f, .glide=0.04f, .drive=0.35f, .pole4=true, .mono=true, .hp=28, .comp=0.4f, .poly=2},
    {.id="bass_sub", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=26, .hi=45, .a=0.006f, .r=0.08f, .dyn=6, .cut=420, .wave=3, .wave2=2, .det2=0, .mix2=0.25f, .glide=0.05f, .drive=0.3f, .mono=true, .hp=24, .sat=0.15f, .poly=2},
    {.id="bass_808", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=26, .hi=45, .a=0.002f, .d=1.5f, .s=0.0f, .r=0.12f, .dyn=6, .cut=900, .cutEnv=1.5f, .fd=0.05f, .wave=3, .glide=0.07f, .drive=0.55f, .mono=true, .hp=24, .sat=0.55f, .poly=2},
    {.id="bass_saw", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=28, .hi=50, .a=0.002f, .d=0.25f, .s=0.6f, .r=0.05f, .dyn=8, .cut=420, .cutVel=1, .cutEnv=2.2f, .fd=0.16f, .fs=0.1f, .res=0.25f, .wave=0, .wave2=0, .det2=0.09f, .mix2=0.9f, .sub=0.45f, .drive=0.3f, .pole4=true, .mono=true, .hp=28, .comp=0.4f, .poly=2},
    {.id="bass_acid", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=31, .hi=55, .a=0.002f, .d=0.3f, .s=0.7f, .r=0.03f, .dyn=8, .cut=300, .cutVel=1.8f, .cutEnv=3.0f, .fd=0.14f, .fs=0, .res=0.78f, .wave=0, .glide=0.05f, .drive=0.5f, .pole4=true, .mono=true, .hp=45, .sat=0.4f, .dly=0.08f, .poly=2},
    {.id="bass_reese", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=26, .hi=45, .a=.006f, .d=.24f, .s=.91f, .r=.066f, .dyn=7, .cut=760, .cutVel=.49f, .cutEnv=.52f, .fd=.096f, .res=.52f, .track=.44f, .sub=.99f, .glide=.048f, .drive=2.1f, .mono=true, .hp=26, .comp=.20f, .poly=2, .circuit=BassCircuit::Reese},
    {.id="bass_wobble", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=26, .hi=45, .a=0.004f, .r=0.05f, .dyn=6, .cut=380, .cutEnv=2.6f, .fd=0.2f, .fs=0.35f, .res=0.45f, .wave=0, .wave2=1, .det2=0.14f, .mix2=0.8f, .uni=2, .spread=0.2f, .sub=0.7f, .drive=0.7f, .pole4=true, .mono=true, .hp=26, .sat=0.6f, .poly=2},
    {.id="bass_fm", .fam="bass", .kind=Kind::Fm, .acoustic=0.1f, .lo=28, .hi=50, .a=0.001f, .d=0.7f, .s=0.25f, .r=0.05f, .dyn=12, .r1=1, .i1=1.9f, .d1=0.16f, .r2=3, .i2=0.8f, .d2=0.05f, .mono=true, .hp=32, .lowDb=1, .comp=0.5f, .poly=2},
    {.id="bass_pluck", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=28, .hi=52, .a=0.001f, .d=0.22f, .s=0.1f, .r=0.06f, .dyn=10, .cut=260, .cutVel=1, .cutEnv=3.2f, .fd=0.09f, .res=0.2f, .wave=1, .wave2=3, .det2=-12, .mix2=0.9f, .mono=true, .hp=28, .comp=0.3f, .poly=2},
    {.id="bass_chip", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=33, .hi=57, .a=0.001f, .r=0.02f, .dyn=4, .wave=2, .mono=true, .hp=40, .lowDb=2, .poly=1},

    // Guitars and plucked strings
    {.id="gtr_clean", .fam="guitar", .bank="gtr_di", .acoustic=0.8f, .lo=45, .hi=79, .r=0.12f, .dyn=16, .strum=true, .voicing=Voicing::Open, .size=4, .hp=110, .midHz=400, .midDb=-1.5f, .highDb=3.5f, .chorus=0.45f, .comp=0.5f, .rev=0.05f},
    {.id="gtr_funk", .fam="guitar", .bank="gtr_di", .acoustic=0.8f, .lo=52, .hi=81, .r=0.03f, .dyn=14, .strum=true, .voicing=Voicing::Rootless, .size=3, .hp=230, .midHz=2400, .midDb=3, .highDb=4, .comp=0.8f},
    {.id="gtr_crunch", .fam="guitar", .bank="gtr_di", .acoustic=0.75f, .lo=40, .hi=76, .r=0.07f, .dyn=12, .strum=true, .voicing=Voicing::Guitar, .size=4, .hp=90, .midHz=900, .midDb=1, .amp=0.22f, .rev=0.03f},
    {.id="gtr_dist", .fam="guitar", .bank="gtr_di", .acoustic=0.7f, .lo=38, .hi=64, .r=0.04f, .dyn=8, .strum=true, .voicing=Voicing::Power, .size=3, .hp=85, .midHz=500, .midDb=-1.5f, .highDb=2.8f, .amp=0.72f},
    {.id="gtr_lead", .fam="guitar", .bank="gtr_di", .acoustic=0.7f, .lo=55, .hi=86, .r=0.1f, .dyn=8, .vib=0.22f, .vibHz=5.6f, .vibDelay=0.28f, .mono=true, .hp=160, .midHz=1100, .midDb=2.5f, .amp=0.8f, .rev=0.08f, .dly=0.14f, .poly=3},
    {.id="gtr_jazz", .fam="guitar", .bank="gtr_jazz", .acoustic=0.9f, .lo=45, .hi=81, .r=0.09f, .dyn=16, .cut=2600, .cutVel=1, .strum=true, .voicing=Voicing::Rootless, .size=4, .hp=80, .rev=0.05f},
    {.id="gtr_steel", .fam="guitar", .bank="gtr_steel", .lo=40, .hi=79, .r=0.14f, .dyn=16, .strum=true, .voicing=Voicing::Guitar, .size=6, .hp=95, .midHz=250, .midDb=-2, .highDb=0.5f, .comp=0.35f, .poly=18},
    {.id="gtr_nylon", .fam="guitar", .bank="gtr_nylon", .lo=40, .hi=79, .r=0.16f, .dyn=16, .strum=true, .voicing=Voicing::Open, .size=4, .hp=80, .midHz=280, .midDb=-1.5f, .highDb=2, .rev=0.05f, .poly=18},
    {.id="banjo", .fam="folk", .bank="banjo", .lo=50, .hi=77, .r=0.08f, .dyn=12, .strum=true, .voicing=Voicing::Triad, .size=3, .hp=170, .highDb=1.5f},
    {.id="harp", .fam="folk", .bank="harp", .lo=43, .hi=91, .r=0.6f, .dyn=16, .voicing=Voicing::Open, .size=4, .hp=70, .rev=0.14f, .poly=22},
    {.id="kalimba", .fam="mallet", .bank="kalimba", .lo=52, .hi=78, .r=0.3f, .dyn=14, .voicing=Voicing::Triad, .size=3, .hp=140, .rev=0.08f, .dly=0.06f},

    // Mallets
    {.id="vibes", .fam="mallet", .bank="vibes", .lo=53, .hi=88, .r=0.35f, .dyn=16, .voicing=Voicing::Rootless, .size=4, .hp=110, .trem=0.3f, .tremHz=5.0f, .rev=0.1f, .poly=18},
    {.id="marimba", .fam="mallet", .bank="marimba", .lo=48, .hi=88, .r=0.2f, .dyn=16, .voicing=Voicing::Triad, .size=3, .hp=90, .rev=0.08f, .poly=18},
    {.id="glock", .fam="mallet", .bank="glock", .lo=77, .hi=103, .r=0.5f, .dyn=14, .voicing=Voicing::Triad, .size=2, .hp=400, .highDb=-2, .rev=0.18f, .dly=0.05f},
    {.id="tubular", .fam="mallet", .bank="tubular", .lo=60, .hi=77, .r=1.0f, .dyn=12, .voicing=Voicing::Octaves, .size=1, .hp=120, .rev=0.2f},
    {.id="steelpan", .fam="mallet", .bank="steelpan", .lo=60, .hi=84, .r=0.3f, .dyn=12, .voicing=Voicing::Triad, .size=3, .hp=170, .rev=0.08f},

    // Strings
    {.id="strings", .fam="strings", .bank="strings", .lo=43, .hi=84, .a=0.09f, .r=0.35f, .dyn=14, .voicing=Voicing::Open, .size=4, .hp=70, .highDb=1.5f, .rev=0.16f, .poly=20},
    {.id="strings_low", .fam="strings", .bank="strings", .lo=36, .hi=60, .a=0.08f, .r=0.35f, .dyn=14, .voicing=Voicing::Wide, .size=3, .hp=38, .rev=0.14f, .poly=12},
    {.id="strings_spic", .fam="strings", .bank="strings_spic", .lo=40, .hi=84, .r=0.2f, .dyn=16, .voicing=Voicing::Triad, .size=3, .hp=60, .highDb=1, .rev=0.14f, .poly=20},
    {.id="strings_pizz", .fam="strings", .bank="strings_pizz", .lo=43, .hi=84, .r=0.3f, .dyn=14, .voicing=Voicing::Triad, .size=3, .hp=60, .rev=0.14f, .poly=18},
    {.id="violin", .fam="strings", .bank="violin", .lo=57, .hi=93, .a=0.05f, .r=0.18f, .dyn=12, .mono=true, .hp=180, .midHz=3050, .midDb=-2.2f, .highDb=-2.f, .rev=0.18f, .poly=3},
    {.id="cello", .fam="strings", .bank="cello", .lo=40, .hi=72, .a=0.04f, .r=0.2f, .dyn=12, .vib=0.14f, .vibHz=5.2f, .vibDelay=0.35f, .mono=true, .hp=60, .midHz=790, .midDb=-2.7f, .highDb=-1.7f, .rev=0.23f, .poly=3},
    {.id="contrabass", .fam="bass", .bank="contrabass", .lo=30, .hi=50, .a=0.05f, .r=0.2f, .dyn=10, .mono=true, .hp=30, .lowDb=2, .rev=0.08f, .poly=3},
    {.id="cellos_bass", .fam="bass", .bank="strings", .lo=36, .hi=52, .a=0.05f, .r=0.25f, .dyn=12, .mono=true, .hp=34, .lowDb=2.5f, .rev=0.1f, .poly=4},

    // Brass, saxophones, woodwinds
    {.id="trumpet", .fam="brass", .bank="trumpet", .lo=57, .hi=82, .a=0.012f, .r=0.09f, .dyn=14, .mono=true, .hp=170, .highDb=-1, .rev=0.12f, .poly=3},
    {.id="trumpet_mute", .fam="brass", .bank="trumpet_mute", .lo=58, .hi=81, .a=0.012f, .r=0.09f, .dyn=14, .mono=true, .hp=250, .rev=0.16f, .dly=0.04f, .poly=3},
    {.id="brass", .fam="brass", .bank="brass", .lo=43, .hi=79, .a=0.02f, .r=0.12f, .dyn=16, .voicing=Voicing::Triad, .size=4, .hp=90, .highDb=1, .rev=0.12f},
    {.id="brass_stab", .fam="brass", .bank="brass_stab", .lo=48, .hi=79, .r=0.12f, .dyn=14, .voicing=Voicing::Triad, .size=4, .hp=110, .highDb=2, .comp=0.4f, .rev=0.09f},
    {.id="horns", .fam="brass", .bank="horns", .lo=41, .hi=74, .a=0.04f, .r=0.25f, .dyn=16, .voicing=Voicing::Open, .size=3, .hp=70, .rev=0.2f},
    {.id="sax_tenor", .fam="sax", .bank="sax_tenor", .lo=48, .hi=75, .a=0.012f, .r=0.08f, .dyn=12, .vib=0.16f, .vibHz=5.0f, .vibDelay=0.4f, .mono=true, .hp=120, .midHz=1200, .midDb=-1, .highDb=-1, .comp=0.3f, .rev=0.13f, .poly=3},
    {.id="sax_alto", .fam="sax", .bank="sax_alto", .lo=54, .hi=80, .a=0.012f, .r=0.08f, .dyn=12, .vib=0.16f, .vibHz=5.2f, .vibDelay=0.4f, .mono=true, .hp=150, .midHz=1400, .midDb=-1, .highDb=-1, .comp=0.3f, .rev=0.13f, .poly=3},
    {.id="flute", .fam="wind", .bank="flute", .lo=62, .hi=93, .a=0.03f, .r=0.12f, .dyn=10, .mono=true, .hp=250, .rev=0.18f, .dly=0.04f, .poly=3},
    {.id="clarinet", .fam="wind", .bank="clarinet", .lo=52, .hi=86, .a=0.02f, .r=0.1f, .dyn=12, .vib=0.06f, .mono=true, .hp=120, .rev=0.16f, .poly=3},
    {.id="oboe", .fam="wind", .bank="oboe", .lo=60, .hi=88, .a=0.02f, .r=0.1f, .dyn=10, .mono=true, .hp=200, .midHz=2150, .midDb=-2.8f, .highDb=-2.f, .rev=0.18f, .poly=3},
    {.id="bassoon", .fam="wind", .bank="bassoon", .lo=40, .hi=69, .a=0.02f, .r=0.1f, .dyn=10, .mono=true, .hp=70, .rev=0.14f, .poly=3},
    {.id="harmonica", .fam="folk", .bank="harmonica", .lo=55, .hi=84, .a=0.02f, .r=0.08f, .dyn=10, .vib=0.12f, .vibHz=5.6f, .mono=true, .hp=260, .midHz=2370, .midDb=-2.5f, .highDb=-1.6f, .sat=0.12f, .rev=0.1f, .poly=3},

    // Synthesisers: chords, pads, plucks and leads
    {.id="synth_stab", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=48, .hi=80, .a=0.002f, .d=0.22f, .s=0.15f, .r=0.14f, .dyn=12, .cut=700, .cutVel=1.4f, .cutEnv=2.4f, .fd=0.13f, .res=0.25f, .wave=0, .wave2=1, .det2=0.1f, .uni=2, .spread=0.14f, .voicing=Voicing::Rootless, .size=4, .hp=170, .chorus=0.3f, .rev=0.06f, .dly=0.16f},
    {.id="organ_stab", .fam="synth", .kind=Kind::Fm, .acoustic=0.05f, .lo=48, .hi=79, .a=0.001f, .d=0.25f, .s=0.2f, .r=0.05f, .dyn=10, .r1=2, .i1=0.7f, .d1=0.12f, .r2=3, .i2=0.5f, .d2=0.06f, .voicing=Voicing::Triad, .size=3, .hp=160, .rev=0.05f, .dly=0.06f},
    {.id="supersaw", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=52, .hi=86, .a=0.008f, .d=0.5f, .s=0.85f, .r=0.22f, .dyn=8, .cut=5200, .cutVel=0.6f, .cutEnv=0.6f, .fd=0.3f, .fs=0.5f, .wave=0, .uni=7, .spread=0.30f, .noise=0.02f, .voicing=Voicing::Open, .size=4, .hp=180, .highDb=1.5f, .rev=0.16f, .dly=0.12f, .poly=10},
    {.id="saw_pluck", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=55, .hi=91, .a=0.001f, .d=0.28f, .s=0, .r=0.2f, .dyn=12, .cut=900, .cutVel=1.6f, .cutEnv=2.8f, .fd=0.12f, .res=0.2f, .wave=0, .uni=5, .spread=0.2f, .voicing=Voicing::Triad, .size=3, .hp=230, .rev=0.12f, .dly=0.26f, .poly=12},
    {.id="pluck_soft", .fam="synth", .kind=Kind::Analog, .acoustic=0.05f, .lo=55, .hi=88, .a=0.001f, .d=0.35f, .s=0, .r=0.3f, .dyn=12, .cut=800, .cutVel=1.2f, .cutEnv=1.8f, .fd=0.10f, .wave=2, .wave2=1, .det2=0.06f, .mix2=0.35f, .voicing=Voicing::Triad, .size=3, .hp=200, .rev=0.16f, .dly=0.28f, .poly=12},
    {.id="fm_bell", .fam="synth", .kind=Kind::Fm, .acoustic=0.05f, .lo=60, .hi=93, .a=0.001f, .d=1.5f, .s=0, .r=0.7f, .dyn=14, .r1=3.5f, .i1=0.9f, .d1=0.5f, .r2=1, .i2=0.4f, .d2=0.8f, .voicing=Voicing::Triad, .size=2, .hp=300, .rev=0.2f, .dly=0.2f},
    {.id="arp_saw", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=48, .hi=84, .a=0.002f, .d=0.16f, .s=0.2f, .r=0.08f, .dyn=10, .cut=850, .cutVel=1.2f, .cutEnv=2.0f, .fd=0.12f, .res=0.35f, .wave=0, .wave2=1, .det2=0.08f, .pole4=true, .hp=170, .rev=0.06f, .dly=0.24f, .poly=8},
    {.id="arp_square", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=52, .hi=88, .a=0.001f, .d=0.14f, .s=0.12f, .r=0.07f, .dyn=10, .cut=1500, .cutVel=1.0f, .cutEnv=1.4f, .fd=0.10f, .res=0.2f, .wave=1, .pw=0.32f, .hp=220, .rev=0.08f, .dly=0.22f, .poly=8},
    {.id="chip_arp", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=57, .hi=93, .a=0.001f, .d=0.10f, .s=0.35f, .r=0.02f, .dyn=6, .wave=1, .pw=0.25f, .voicing=Voicing::Triad, .size=3, .hp=200, .highDb=-2, .poly=6},
    {.id="pad_warm", .fam="synth", .kind=Kind::Analog, .acoustic=0.1f, .lo=45, .hi=79, .a=0.5f, .r=1.0f, .dyn=8, .cut=900, .cutVel=0.7f, .cutEnv=0.7f, .fd=2.5f, .fs=0.5f, .wave=0, .wave2=2, .det2=0.05f, .uni=4, .spread=0.16f, .voicing=Voicing::Open, .size=4, .hp=130, .chorus=0.6f, .rev=0.2f, .poly=12},
    {.id="pad_saw", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=48, .hi=81, .a=0.25f, .r=0.8f, .dyn=8, .cut=2600, .cutVel=0.5f, .cutEnv=0.6f, .fd=2, .fs=0.6f, .wave=0, .uni=6, .spread=0.24f, .voicing=Voicing::Open, .size=4, .hp=170, .rev=0.2f, .poly=10},
    {.id="pad_glass", .fam="synth", .kind=Kind::Fm, .acoustic=0.05f, .lo=52, .hi=84, .a=0.6f, .d=4, .s=0.75f, .r=1.6f, .dyn=8, .r1=2, .i1=0.35f, .d1=5, .r2=5, .i2=0.18f, .d2=4, .voicing=Voicing::Open, .size=4, .hp=200, .chorus=0.6f, .rev=0.28f, .dly=0.08f, .poly=12},
    {.id="pad_dark", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=36, .hi=65, .a=1.1f, .r=1.8f, .dyn=6, .cut=380, .cutEnv=0.8f, .fd=4, .fs=0.4f, .res=0.25f, .wave=0, .uni=3, .spread=0.18f, .sub=0.3f, .voicing=Voicing::Wide, .size=3, .hp=45, .chorus=0.4f, .rev=0.26f, .poly=8},
    {.id="strings_synth", .fam="synth", .kind=Kind::Analog, .acoustic=0.1f, .lo=50, .hi=84, .a=0.14f, .r=0.5f, .dyn=8, .cut=3400, .wave=0, .wave2=1, .det2=0.1f, .mix2=0.4f, .uni=3, .spread=0.13f, .voicing=Voicing::Open, .size=4, .hp=230, .chorus=0.9f, .rev=0.16f, .poly=12},
    {.id="brass_synth", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=46, .hi=79, .a=0.03f, .d=0.4f, .s=0.75f, .r=0.18f, .dyn=10, .cut=650, .cutVel=1, .cutEnv=2.1f, .fd=0.5f, .fs=0.5f, .wave=0, .wave2=0, .det2=0.12f, .mix2=1, .uni=3, .spread=0.14f, .voicing=Voicing::Open, .size=4, .hp=120, .chorus=0.4f, .rev=0.14f, .poly=10},
    {.id="choir", .fam="voice", .kind=Kind::Choir, .acoustic=0.4f, .lo=48, .hi=79, .a=0.35f, .r=0.8f, .dyn=8, .vib=0.12f, .voicing=Voicing::Open, .size=4, .hp=120, .chorus=0.5f, .rev=0.26f, .poly=10},
    {.id="voice_ooh", .fam="voice", .kind=Kind::Choir, .acoustic=0.4f, .lo=55, .hi=82, .a=0.09f, .r=0.3f, .dyn=8, .vib=0.2f, .glide=0.05f, .mono=true, .hp=200, .chorus=0.25f, .rev=0.2f, .dly=0.12f, .poly=3},
    {.id="lead_saw", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=57, .hi=86, .a=0.004f, .d=0.4f, .s=0.8f, .r=0.12f, .dyn=8, .cut=2300, .cutVel=0.8f, .cutEnv=1.0f, .fd=0.3f, .fs=0.5f, .res=0.2f, .vib=0.13f, .vibDelay=0.3f, .wave=0, .uni=3, .spread=0.13f, .glide=0.045f, .mono=true, .hp=200, .rev=0.12f, .dly=0.24f, .poly=3},
    {.id="lead_super", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=60, .hi=89, .a=0.004f, .d=0.6f, .s=0.8f, .r=0.18f, .dyn=6, .cut=7000, .wave=0, .uni=7, .spread=0.26f, .mono=true, .hp=230, .rev=0.18f, .dly=0.22f, .poly=3},
    {.id="lead_square", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=60, .hi=88, .a=0.004f, .d=0.3f, .s=0.8f, .r=0.1f, .dyn=8, .cut=2600, .cutEnv=0.8f, .fd=0.2f, .fs=0.4f, .vib=0.14f, .wave=1, .wave2=1, .det2=0.07f, .mix2=0.6f, .glide=0.05f, .mono=true, .hp=220, .rev=0.12f, .dly=0.22f, .poly=3},
    {.id="lead_soft", .fam="synth", .kind=Kind::Analog, .acoustic=0.05f, .lo=60, .hi=88, .a=0.03f, .r=0.2f, .dyn=8, .cut=1900, .vib=0.12f, .wave=2, .wave2=3, .det2=0.03f, .mix2=0.6f, .noise=0.015f, .glide=0.06f, .mono=true, .hp=200, .rev=0.2f, .dly=0.22f, .poly=3},
    {.id="lead_whistle", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=67, .hi=93, .a=0.01f, .r=0.12f, .dyn=6, .vib=0.2f, .vibHz=5.8f, .wave=3, .wave2=0, .det2=0.05f, .mix2=0.12f, .glide=0.09f, .mono=true, .hp=300, .rev=0.14f, .dly=0.16f, .poly=2},
    {.id="lead_chip", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=60, .hi=91, .a=0.001f, .r=0.02f, .dyn=5, .vib=0.18f, .vibHz=6, .vibDelay=0.18f, .wave=1, .pw=0.5f, .mono=true, .hp=200, .highDb=-3, .dly=0.1f, .poly=2},
    {.id="lead_fm", .fam="synth", .kind=Kind::Fm, .acoustic=0.1f, .lo=60, .hi=88, .a=0.006f, .d=0.6f, .s=0.6f, .r=0.12f, .dyn=10, .vib=0.12f, .r1=2, .i1=1.2f, .d1=0.35f, .r2=1, .i2=0.6f, .d2=0.8f, .mono=true, .hp=220, .chorus=0.3f, .rev=0.12f, .dly=0.18f, .poly=3},
    {.id="talkbox", .fam="voice", .kind=Kind::Choir, .acoustic=0.2f, .lo=50, .hi=76, .a=0.01f, .r=0.06f, .dyn=6, .vib=0.1f, .glide=0.05f, .drive=0.8f, .mono=true, .hp=180, .sat=0.4f, .rev=0.06f, .dly=0.1f, .poly=2},

    // Kits: the bank is chosen per piece, the strip per role
    {.id="drums", .fam="drums", .bank="kit_jazz", .r=0.25f, .dyn=26, .poly=26},
    {.id="perc", .fam="perc", .bank="perc", .r=0.3f, .dyn=22, .poly=18},

    {.id="orch_perc", .fam="perc", .bank="orch_perc", .r=0.6f, .dyn=22, .rev=0.2f, .poly=12},
    {.id="timpani", .fam="perc", .bank="timpani", .lo=30, .hi=43, .r=0.5f, .dyn=18, .hp=32, .rev=0.22f, .poly=6},

    // Effects and atmosphere
    {.id="fx_riser", .fam="fx", .kind=Kind::Riser, .acoustic=0, .r=0.05f, .dyn=6, .hp=200, .rev=0.3f, .dly=0.1f, .poly=2},
    {.id="fx_impact", .fam="fx", .kind=Kind::Impact, .acoustic=0.2f, .r=1.5f, .dyn=6, .hp=26, .rev=0.35f, .poly=3},
    {.id="fx_vinyl", .fam="fx", .kind=Kind::Vinyl, .acoustic=0.3f, .a=1.0f, .r=1.5f, .dyn=6, .hp=120, .poly=2},
    {.id="fx_air", .fam="fx", .kind=Kind::Air, .acoustic=0.3f, .a=2.5f, .r=3.0f, .dyn=6, .hp=180, .rev=0.3f, .poly=3},

    // Keep earlier patch indices stable for the saved arrangements.
    {.id="bass_roll", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=28, .hi=48, .a=0.002f, .d=0.19f, .s=0.72f, .r=0.055f, .dyn=9, .cut=285, .cutVel=0.85f, .cutEnv=2.1f, .fd=0.052f, .res=0.47f, .track=0.5f, .sub=0.79f, .glide=0.020f, .drive=2.8f, .mono=true, .hp=28, .comp=0.37f, .poly=2, .circuit=BassCircuit::Roll},
    {.id="bass_squelch", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=29, .hi=54, .a=0.002f, .d=0.40f, .s=0.69f, .r=0.058f, .dyn=10, .cut=158, .cutVel=1.1f, .cutEnv=3.6f, .fd=0.108f, .res=0.918f, .track=0.4f, .sub=0.64f, .glide=0.064f, .drive=2.2f, .mono=true, .hp=28, .comp=0.33f, .poly=2, .circuit=BassCircuit::Acid},
    {.id="bass_neuro", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=28, .hi=48, .a=0.004f, .d=0.26f, .s=0.91f, .r=0.074f, .dyn=9, .cut=1070, .cutVel=0.66f, .cutEnv=0.9f, .fd=0.093f, .res=0.58f, .track=0.38f, .sub=0.79f, .glide=0.042f, .drive=2.6f, .mono=true, .hp=28, .comp=0.32f, .poly=2, .circuit=BassCircuit::Neuro},
    // The same DI takes through four different guitar rigs.
    {.id="gtr_heavy", .fam="guitar", .bank="gtr_di", .acoustic=0.7f, .lo=38, .hi=67, .r=0.052f, .dyn=12, .cut=4800, .strum=true, .voicing=Voicing::Power, .size=3, .hp=68, .lowDb=1.5f, .midHz=425, .midDb=-1.2f, .highDb=3.5f, .amp=0.84f},
    {.id="gtr_valve", .fam="guitar", .bank="gtr_di", .acoustic=0.8f, .lo=52, .hi=81, .r=0.13f, .dyn=15, .cut=5200, .vib=0.20f, .vibHz=5.1f, .vibDelay=0.20f, .mono=true, .hp=115, .midHz=1600, .midDb=1, .highDb=-2, .amp=0.245f, .rev=0.09f, .dly=0.10f, .poly=3},
    {.id="gtr_echo", .fam="guitar", .bank="gtr_di", .acoustic=0.85f, .lo=43, .hi=81, .a=0.012f, .r=0.34f, .dyn=15, .cut=5600, .cutVel=0.6f, .strum=true, .voicing=Voicing::Open, .size=4, .hp=136, .highDb=1, .chorus=0.36f, .sat=0.14f, .comp=0.42f, .rev=0.28f, .dly=0.60f, .poly=20},
    {.id="gtr_twang", .fam="guitar", .bank="gtr_di", .acoustic=0.9f, .lo=48, .hi=80, .r=0.085f, .dyn=16, .vib=0.15f, .vibDelay=0.19f, .mono=true, .hp=127, .midHz=2160, .midDb=0.4f, .highDb=-1.5f, .sat=0.06f, .comp=0.40f, .rev=0.065f, .dly=0.045f, .poly=3},
    // Short, overdriven pulse against a slightly flat saw. The pitch stays
    // fixed on retriggers so the gaps in the sequence remain audible.
    {.id="bass_ebm", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=28, .hi=52, .a=0.001f, .d=0.127f, .s=0.57f, .r=0.035f, .dyn=10, .cut=560, .cutVel=0.74f, .cutEnv=2.1f, .fd=0.038f, .res=0.37f, .wave=1, .wave2=0, .det2=-0.14f, .mix2=0.88f, .sub=0.7f, .pw=0.33f, .drive=1.6f, .pole4=true, .mono=true, .hp=31, .midHz=880, .midDb=2, .sat=0.35f, .comp=0.31f, .poly=2},
    // Individually modelled attacks baked to MGI. The phone only reads a sample.
    {.id="sitar", .fam="folk", .bank="sitar", .lo=48, .hi=84, .a=.001f, .r=.33f, .dyn=15, .vib=.074f, .vibHz=4.5f, .vibDelay=.28f, .mono=true, .hp=92, .rev=.07f, .poly=4},
    {.id="tanpura", .fam="folk", .bank="tanpura", .lo=35, .hi=72, .a=.003f, .r=.92f, .dyn=14, .voicing=Voicing::Open, .size=2, .hp=62, .rev=.10f, .poly=8},
    {.id="oud", .fam="folk", .bank="oud", .lo=44, .hi=78, .a=.001f, .r=.16f, .dyn=17, .vib=.056f, .vibHz=5.1f, .vibDelay=.23f, .size=2, .hp=80, .rev=.06f, .poly=6},
    {.id="guitarra_pt", .fam="folk", .bank="guitarra_pt", .lo=50, .hi=84, .a=.001f, .r=.23f, .dyn=17, .size=3, .hp=115, .rev=.09f, .poly=8},
    {.id="cavaquinho", .fam="guitar", .bank="cavaquinho", .lo=50, .hi=79, .a=.001f, .r=.086f, .dyn=18, .strum=true, .size=4, .hp=139, .rev=.045f, .poly=8},
    // A weightier fundamental under the moving upper pair. Leave a notch
    // around the snare body without filtering the entire break.
    {.id="bass_roller", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=26, .hi=45, .a=.006f, .d=.26f, .s=.96f, .r=.057f, .dyn=7, .cut=990, .cutVel=.47f, .cutEnv=.59f, .fd=.082f, .res=.50f, .track=.44f, .sub=1.39f, .glide=.042f, .drive=2.22f, .mono=true, .hp=26, .midHz=296, .midDb=-2.4f, .comp=.20f, .poly=2, .circuit=BassCircuit::Reese},
    // The short upper partials strike on the skip. One operator carries
    // the root under the glide even when the phrase opens the FM depth.
    {.id="bass_skip", .fam="bass", .kind=Kind::Fm, .acoustic=.1f, .lo=28, .hi=49, .a=.003f, .d=.53f, .s=.54f, .r=.052f, .dyn=9, .glide=.043f, .r1=1, .i1=.38f, .d1=.087f, .r2=4, .i2=1.05f, .d2=.047f, .mono=true, .hp=27, .midHz=330, .midDb=-2.3f, .comp=.41f, .poly=2},
    {.id="vocal_cut", .fam="voice", .kind=Kind::Chop, .acoustic=.26f, .lo=55, .hi=78, .a=.005f, .d=.21f, .s=.73f, .r=.038f, .dyn=9, .vib=.09f, .vibHz=5.1f, .vibDelay=.12f, .mono=true, .hp=240, .midHz=1920, .midDb=1.4f, .comp=.15f, .rev=.07f, .dly=.04f, .poly=2},
    // The written arrangements in scenes.cpp. A log drum is a wooden knock on
    // a sine that falls into pitch; the score supplies the fall as a slide.
    {.id="bass_log", .fam="bass", .kind=Kind::Fm, .acoustic=.1f, .lo=28, .hi=55, .a=.001f, .d=.56f, .s=.10f, .r=.085f, .dyn=10, .glide=.02f, .r1=1, .i1=1.7f, .d1=.12f, .r2=2, .i2=1.2f, .d2=.045f, .mono=true, .hp=30, .lowDb=2, .midHz=360, .midDb=3, .sat=.55f, .comp=.45f, .poly=2},
    // Hard clipped 808: the harmonics carry the note on a phone.
    {.id="bass_dirt", .fam="bass", .kind=Kind::Analog, .acoustic=0, .lo=26, .hi=47, .a=.001f, .d=1.3f, .s=.12f, .r=.07f, .dyn=5, .cut=1500, .cutEnv=1.2f, .fd=.06f, .res=.12f, .wave=3, .wave2=2, .det2=0, .mix2=.3f, .glide=.06f, .drive=1.7f, .mono=true, .hp=26, .midHz=700, .midDb=2.5f, .sat=1.05f, .comp=.3f, .poly=2},
    // The two squares of a drum machine's cowbell, a flat fifth apart, played on a keyboard.
    {.id="bell_808", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=58, .hi=88, .a=.001f, .d=.30f, .s=.05f, .r=.10f, .dyn=8, .cut=3600, .cutVel=.6f, .cutEnv=1.1f, .fd=.05f, .res=.30f, .wave=1, .wave2=1, .det2=6.95f, .mix2=.85f, .hp=420, .midHz=1500, .midDb=4.5f, .highDb=1.5f, .sat=.8f, .rev=.08f, .dly=.05f, .poly=4},
    {.id="bell_dirt", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=58, .hi=88, .a=.001f, .d=.5f, .s=.1f, .r=.2f, .dyn=8, .cut=2200, .cutVel=.6f, .cutEnv=1, .fd=.08f, .res=.2f, .wave=1, .wave2=1, .det2=6.95f, .mix2=.7f, .drive=2, .hp=300, .midHz=1200, .midDb=2, .highDb=-2, .sat=1.6f, .rev=.16f, .dly=.06f, .poly=4},
    {.id="tuba", .fam="brass", .bank="brass", .lo=29, .hi=55, .a=.016f, .r=.07f, .dyn=11, .mono=true, .hp=34, .lowDb=3, .midHz=520, .midDb=1.5f, .highDb=-3, .comp=.45f, .rev=.05f, .poly=3},
    {.id="trombone", .fam="brass", .bank="brass", .lo=43, .hi=74, .a=.014f, .r=.08f, .dyn=12, .vib=.05f, .mono=true, .hp=110, .midHz=900, .midDb=1.5f, .rev=.10f, .poly=3},
    {.id="charchetas", .fam="brass", .bank="horns", .lo=50, .hi=76, .a=.012f, .r=.05f, .dyn=11, .voicing=Voicing::Triad, .size=3, .hp=170, .midHz=1300, .midDb=2, .highDb=1.5f, .rev=.07f, .poly=8},
    // Steel strings through a small amplifier: the lead guitar of a bachata, and a bajo sexto's double courses.
    {.id="requinto", .fam="guitar", .bank="gtr_steel", .acoustic=.9f, .lo=55, .hi=88, .r=.13f, .dyn=12, .hp=190, .midHz=2600, .midDb=2.5f, .highDb=3.5f, .chorus=.42f, .comp=.6f, .rev=.09f, .dly=.07f, .poly=8},
    {.id="segunda", .fam="guitar", .bank="gtr_steel", .acoustic=.9f, .lo=48, .hi=79, .r=.05f, .dyn=12, .strum=true, .voicing=Voicing::Triad, .size=4, .hp=210, .midHz=1800, .midDb=1.5f, .highDb=2.5f, .chorus=.2f, .comp=.6f, .rev=.04f, .poly=12},
    {.id="bajosexto", .fam="guitar", .bank="gtr_steel", .lo=40, .hi=74, .r=.06f, .dyn=11, .strum=true, .voicing=Voicing::Guitar, .size=5, .hp=120, .midHz=1400, .midDb=2, .highDb=3, .chorus=.34f, .comp=.55f, .rev=.03f, .poly=16},
    {.id="gtr_low7", .fam="guitar", .bank="gtr_nylon", .lo=33, .hi=64, .r=.08f, .dyn=13, .mono=true, .hp=60, .lowDb=1, .midHz=1700, .midDb=2, .rev=.05f, .poly=3},
    {.id="vihuela", .fam="guitar", .bank="gtr_nylon", .lo=52, .hi=81, .r=.045f, .dyn=11, .strum=true, .voicing=Voicing::Triad, .size=4, .hp=230, .midHz=2300, .midDb=2.5f, .highDb=3, .rev=.05f, .poly=14},
    {.id="guitarron", .fam="bass", .bank="gtr_nylon", .lo=33, .hi=55, .r=.10f, .dyn=11, .mono=true, .hp=38, .lowDb=4, .midHz=700, .midDb=-1, .highDb=-4, .comp=.5f, .rev=.03f, .poly=3},
    // Festival synths: a hollow, detuned pluck and a wide chord with a hard front.
    {.id="lead_room", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=52, .hi=86, .a=.001f, .d=.17f, .s=.10f, .r=.09f, .dyn=6, .cut=2300, .cutVel=.6f, .cutEnv=2.2f, .fd=.075f, .res=.22f, .wave=1, .wave2=0, .det2=.13f, .mix2=.85f, .uni=3, .spread=.13f, .drive=.55f, .mono=true, .hp=170, .midHz=1100, .midDb=2, .sat=.35f, .comp=.3f, .rev=.20f, .dly=.10f, .poly=3},
    {.id="saw_wall", .fam="synth", .kind=Kind::Analog, .acoustic=0, .lo=48, .hi=88, .a=.002f, .d=.6f, .s=.82f, .r=.13f, .dyn=6, .cut=8200, .cutVel=.4f, .cutEnv=.7f, .fd=.25f, .fs=.4f, .wave=0, .uni=7, .spread=.38f, .drive=.35f, .voicing=Voicing::Triad, .size=4, .hp=190, .highDb=2.5f, .sat=.3f, .comp=.35f, .rev=.14f, .dly=.05f, .width=1.2f, .poly=14},
    // A plugged-in saz: the oud's strokes with a wire edge.
    {.id="saz", .fam="folk", .bank="oud", .lo=50, .hi=82, .a=.001f, .r=.10f, .dyn=13, .vib=.05f, .vibHz=5.6f, .vibDelay=.2f, .hp=190, .midHz=2700, .midDb=4.5f, .highDb=5, .chorus=.22f, .sat=.22f, .comp=.55f, .rev=.08f, .dly=.05f, .poly=6},
    // A reed organ on the floor: the accordion's bank an octave closer to the voice, without its tremolo stops.
    {.id="harmonium", .fam="folk", .bank="accordion", .lo=48, .hi=79, .a=.05f, .r=.12f, .dyn=8, .cut=2600, .cutVel=.5f, .voicing=Voicing::Triad, .size=3, .hp=140, .midHz=900, .midDb=2, .rev=.09f, .poly=10},
    // The button accordion of a norteño: two dry reeds, all edge. Sections of a village band: several players, never quite together.
    {.id="acordeon", .fam="folk", .bank="accordion", .lo=53, .hi=88, .a=.008f, .r=.045f, .dyn=9, .voicing=Voicing::Triad, .size=3, .hp=230, .midHz=2700, .midDb=3, .highDb=2.5f, .chorus=.16f, .comp=.55f, .rev=.045f, .poly=8},
    {.id="clarinets", .fam="wind", .bank="clarinet", .lo=52, .hi=88, .a=.012f, .r=.07f, .dyn=9, .vib=.05f, .mono=true, .hp=190, .midHz=2100, .midDb=2, .highDb=2.5f, .chorus=.55f, .comp=.45f, .rev=.10f, .poly=4},
    {.id="trumpets", .fam="brass", .bank="trumpet", .lo=55, .hi=84, .a=.008f, .r=.07f, .dyn=9, .vib=.05f, .mono=true, .hp=200, .midHz=2300, .midDb=1.5f, .highDb=1.5f, .chorus=.42f, .comp=.45f, .rev=.10f, .poly=4},
    // Two saxes of a dance band on one line, close to the microphone.
    {.id="saxes", .fam="sax", .bank="sax_alto", .lo=52, .hi=82, .a=.010f, .r=.05f, .dyn=9, .vib=.05f, .mono=true, .hp=170, .midHz=1700, .midDb=2, .highDb=2, .chorus=.42f, .comp=.5f, .rev=.06f, .poly=4},
    // The guitars of a mariachi let their chords ring, the guitarrón too. A sitar in the room, its wire edge in front, over a tanpura that never starts a note.
    {.id="guitarron_ring", .fam="bass", .bank="gtr_nylon", .lo=33, .hi=55, .r=.50f, .dyn=11, .mono=true, .hp=38, .lowDb=4, .midHz=700, .midDb=-1, .highDb=-4, .comp=.5f, .rev=.03f, .poly=3},
    {.id="gtr_ring", .fam="guitar", .bank="gtr_nylon", .lo=40, .hi=79, .r=.80f, .dyn=14, .strum=true, .voicing=Voicing::Guitar, .size=5, .hp=80, .midHz=280, .midDb=-1.5f, .highDb=2, .rev=.08f, .poly=14},
    {.id="sitar_live", .fam="folk", .bank="sitar", .lo=48, .hi=88, .a=.001f, .r=.45f, .dyn=13, .vib=.074f, .vibHz=4.5f, .vibDelay=.28f, .mono=true, .hp=92, .midDb=4, .highDb=2, .sat=.35f, .rev=.09f, .poly=6},
    {.id="tanpura_live", .fam="folk", .bank="tanpura", .lo=35, .hi=72, .a=.030f, .r=1.2f, .dyn=12, .voicing=Voicing::Open, .size=2, .hp=62, .chorus=.5f, .rev=.12f, .poly=10},
    // One guitar in a hall. The left hand holds a shape and every string rings until it is played again.
    {.id="gtr_concert", .fam="guitar", .bank="gtr_nylon", .lo=40, .hi=83, .r=1.4f, .dyn=15, .voicing=Voicing::Guitar, .size=5, .hp=75, .midHz=280, .midDb=-1.5f, .highDb=1, .rev=.16f, .poly=9},
    {.id="gtr_thumb", .fam="guitar", .bank="gtr_nylon", .lo=33, .hi=64, .r=1.1f, .dyn=13, .hp=60, .lowDb=1, .midHz=1700, .midDb=1, .rev=.14f, .poly=3},
    // More rigs for the same guitar: a wall tuned far down, a stack that still tells the strings apart, a sludge of a cheap pedal,
    // the thin frost of a black metal cellar, one fuzz lead and the jangle of a compressed twelve-string. And a bass that keeps up with them.
    {.id="gtr_wall", .fam="guitar", .bank="gtr_di", .acoustic=.6f, .lo=31, .hi=64, .r=.05f, .dyn=6, .strum=true, .voicing=Voicing::Power, .size=3, .hp=60, .lowDb=2.5f, .midHz=377, .midDb=-2.9f, .highDb=-1.6f, .cab=4500, .amp=.75f},
    {.id="gtr_stack", .fam="guitar", .bank="gtr_di", .acoustic=.7f, .lo=38, .hi=72, .r=.07f, .dyn=9, .strum=true, .voicing=Voicing::Guitar, .size=4, .hp=46, .lowDb=4.6f, .midHz=447, .midDb=.6f, .cab=4500, .amp=.24f, .rev=.04f},
    {.id="gtr_sludge", .fam="guitar", .bank="gtr_di", .acoustic=.7f, .lo=34, .hi=67, .r=.09f, .dyn=6, .cut=3600, .strum=true, .voicing=Voicing::Power, .size=3, .hp=62, .lowDb=6, .midHz=523, .midDb=-1.9f, .highDb=-2, .cab=5000, .amp=.94f, .rev=.04f},
    {.id="gtr_frost", .fam="guitar", .bank="gtr_di", .acoustic=.6f, .lo=40, .hi=84, .r=.08f, .dyn=6, .strum=true, .voicing=Voicing::Triad, .size=3, .hp=105, .lowDb=2, .midHz=2600, .midDb=4, .highDb=-1, .cab=6100, .amp=.71f, .rev=.24f, .poly=16},
    {.id="gtr_fuzz", .fam="guitar", .bank="gtr_di", .acoustic=.7f, .lo=48, .hi=88, .r=.12f, .dyn=6, .vib=.24f, .vibHz=5.2f, .vibDelay=.22f, .mono=true, .hp=130, .midHz=760, .midDb=3, .highDb=-1, .amp=.93f, .sat=.4f, .rev=.12f, .dly=.12f, .poly=3},
    {.id="gtr_jangle", .fam="guitar", .bank="gtr_di", .acoustic=.85f, .lo=48, .hi=91, .r=.30f, .dyn=10, .strum=true, .voicing=Voicing::Guitar, .size=4, .hp=210, .midHz=2700, .midDb=3, .highDb=6, .chorus=.62f, .comp=.85f, .rev=.08f, .poly=16},
    {.id="gtr_drive", .fam="guitar", .bank="gtr_di", .acoustic=.6f, .lo=38, .hi=69, .r=.045f, .dyn=8, .strum=true, .voicing=Voicing::Power, .size=3, .hp=60, .lowDb=4.6f, .midHz=1180, .midDb=2.1f, .highDb=-5.5f, .cab=4700, .amp=.56f},
    {.id="bass_grit", .fam="bass", .bank="bass_finger", .lo=26, .hi=50, .r=.05f, .dyn=7, .mono=true, .hp=34, .lowDb=2, .midHz=1100, .midDb=5, .highDb=4, .sat=1.2f, .comp=.85f, .poly=3},
    {.id="bass_break", .fam="bass", .bank="bass_finger", .lo=26, .hi=50, .r=.05f, .dyn=7, .mono=true, .hp=28, .lowDb=12, .midHz=1100, .midDb=4, .highDb=3, .sat=1.2f, .comp=.85f, .poly=3},
    // A recorded performance (vocals.cpp). Last, because the others are known by their place in the list.
    {.id="words", .fam="voice", .kind=Kind::Words, .acoustic=.6f, .lo=40, .hi=84, .a=.004f, .s=1, .r=.05f, .dyn=9, .hp=95, .lowDb=-1.5f, .midHz=3100, .midDb=1.6f, .highDb=1.2f, .comp=.45f, .rev=.02f, .dly=.02f, .poly=2},
};
// clang-format on

const std::vector<Patch>& patches() { return kPatches; }

int patchIndex(std::string_view id) {
    static const std::unordered_map<std::string_view, int> index = [] {
        std::unordered_map<std::string_view, int> m;
        for (size_t i = 0; i < kPatches.size(); i++) m[kPatches[i].id] = (int)i;
        return m;
    }();
    auto it = index.find(id);
    return it == index.end() ? -1 : it->second;
}

}  // namespace mg
