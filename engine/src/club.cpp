#include "production.h"

namespace mg {
using namespace production;

void clubBook(std::vector<Style>& book) {
    auto& plant = book[styleIndex("industrial")];
    palette(plant, RBass, {{"bass_ebm",1}});
    palette(plant, RComp, {{"gtr_heavy",5},{"gtr_crunch",2},{"gtr_dist",3}});
    palette(plant, RLead, {{"synth_stab",4},{"brass_synth",2},{"arp_saw",2}});
    // Leave room between the strokes of the press. At techno tempos
    // the tail of the steel disappears into the next bass attack.
    plant.bpmLo = 99;
    plant.bpm = 112;
    plant.bpmHi = 123;
    plant.mix[MBass] = 1.17f;
    plant.mix[MSide] = 0.19f;
    plant.mix[MKick] = 0.94f;
    // Let the bass provide the hook. Do not select a second, singing
    // soloist, even in the middle eight or while preloading the next song.
    for (const char* id : {"techno", "dnb", "dubstep"}) {
        auto& s = book[styleIndex(id)];
        const bool floor = s.id == "techno", step = s.id == "dubstep";
        s.kits = {{floor ? "warehouse" : step ? "dub" : "breaks", 1}};
        s.s16 = floor ? 0 : step ? 0.02f : 0.10f;
        s.traits[Valence] = floor ? 0.15f : 0.22f;
        s.traits[Harmony] = floor ? 0.08f : 0.2f;
        s.mix[MRev] = floor ? 0.22f : 0.25f;
        s.mix[MDly] = floor ? 0.34f : 0.23f;
        s.mix[MDrive] = floor ? 0.52f : 0.38f;
        s.mix[MSide] = floor ? 0.45f : 0.29f;
        s.mix[MKick] = floor ? 1.17f : 1.06f;
        s.mix[MBass] = floor ? 1.21f : step ? 1.42f : 1.18f;
        s.progs.clear();
        if (floor) {
            s.bpm = 136;
            s.bpmHi = 145;
            progression(s, Phrygian, {"i","i","i","bII"});
            progression(s, Aeolian, {"i","i","i","bVII"});
            progression(s, Dorian, {"i","i","i","iv"});
            progression(s, Phrygian, {"i","i","i","i","i","i","bII","i"});
            palette(s, RBass, {{"bass_roll",7},{"bass_squelch",2}});
        } else {
            progression(s, Aeolian, {"i","i","bVI","bVII"});
            progression(s, Phrygian, {"i","i","bII","i"});
            progression(s, Aeolian, {"i","i","iv","bVI"});
            progression(s, Dorian, {"i","bVII","i","IV"});
            progression(s, Aeolian, {"i","bVI","iv","v"});
            if (step) palette(s, RBass, {{"bass_neuro",4},{"bass_wobble",3}});
            else palette(s, RBass, {{"bass_roller",7},{"bass_reese",2}});
        }
        palette(s, RComp, {{"synth_stab",4},{"arp_saw",2}});
        palette(s, RLead, {{"synth_stab",4},{"arp_saw",2},{"arp_square",1}});
        palette(s, RPad, {{"pad_dark",4},{"pad_saw",1}});
        palette(s, RArp, {{"arp_saw",4},{"arp_square",2}});
    }
}

// One riff per piece. The four-bar response and the cutoff trajectory
// change between drops, while the placement of the main attacks stays put.
bool Composer::club(BarOut& out, int owner) {
    const auto& id = book()[owner].id;
    const bool floor = id == "techno", step = id == "dubstep", breaks = id == "dnb";
    const bool plant = id == "industrial";
    if ((!floor && !step && !breaks && !plant) || metre != 4 || have.families ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock) { return lock; })) return false;
    const auto& section = form[sec];
    const char l = section.letter;
    const float progress = (float)bar / std::max(1, section.bars - 1);
    const bool intro = l == 'i', build = l == 'u', space = l == 'k';
    const bool outro = l == 'o' || l == 'e';
    const bool peak = l == 'd' || section.peak >= 0;
    const bool final = outro && bar >= section.bars - 2;
    const bool pickup = bar % 4 == 3, turnaround = bar % 8 == 7;
    const bool stop = (build || l == 'a' || intro) && bar + 1 == section.bars;
    const auto& changes = chordsAt(bar);
    auto chord = [&](int tick) { return chordAt(changes, tick * 0.25f); };
    Rng riff(combine(pieceSeed, 0x72696666));
    int accents = riff.i(4), movement = riff.i(6), skip = riff.i(4);
    int anchor = riff.i(2) + 1;
    bool sparse = riff.chance(0.35f), reverse = riff.chance(0.5f);
    const float push = clamp01(intensity + (peak ? 0.14f : 0.f));
    const bool thin = (intro && bar < 2) || (outro && progress > 0.42f);
    const bool drive = !space && !build && !final;
    const bool answer = ((bar + (reverse ? 2 : 0)) % 4 >= 2);
    const bool variation = (bar / 4 + section.turn) % 2;
    // Keep transitions from the conductor. The sequencer owns all musical
    // attacks, including the deliberate hole before the drop.
    if (!spec.blend) effects(out);
    else out.notes.clear();
    if ((breaks && build) || plant) {
        std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CRiser; });
    }
    if (floor) {
        // Rise under the last phrase. Leave the final subdivision
        // clear for the returning kick.
        if (build) {
            std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CRiser; });
            int span = std::min(4, section.bars);
            if (!spec.blend && bar + span == section.bars && slots[CRiser].on)
                note(out, CRiser, 0.f, beats * span - 0.32f, 60, 0.54f);
        } else for (auto& n : out.notes) if (n.ch / 2 == CRiser) {
            n.dur = std::max(0.1f, n.dur - 0.18f);
            n.vel *= 0.76f;
        }
    }
    std::erase_if(out.autos, [](const auto& a) { return a.kind != AutoKind::Gain; });
    auto trim = [&](int ch, float db) {
        for (auto& s : out.sets) if (s.ch / 2 == ch) s.gain += db;
        for (auto& a : out.autos) if (a.chan == ch) a.value += db;
    };
    if (breaks) {
        trim(CHats, -.55f);
        trim(CLead, -2.0f);
        trim(CComp, -1.2f);
        trim(CKick, -.30f);
        if (slots[CBass].patch == patchIndex("bass_reese")) trim(CBass, 3.35f);
    }
    if (breaks || step) trim(CSnare, step ? -1.1f : .12f);
    if (floor) {
        trim(CCym, 1.75f);
        trim(CHats, 1.1f);
        trim(CLead, -2.35f);
        trim(CComp, -1.25f);
        trim(CKick, .8f);
    }
    if (plant) {
        // Keep the steel audible between the bass and the amp, including
        // when only the steel and snare are guests on the warehouse kit.
        trim(CCym, 2.1f);
        trim(CHats, 1.8f);
        if (slots[CComp].bank == "gtr_di") trim(CComp, -0.9f);
    }
    std::fill_n(layer, RStab + 1, 0.f);
    if (space || pickup) out.mix.echoSend[CLead] = floor ? 0.24f : 0.17f;
    auto put = [&](int ch, int tick, float dur, int pitch, float vel, float ms = 0.f) {
        if (!slots[ch].on || tick >= (stop ? 13 : 16)) return;
        if (ch >= CBass) {
            const auto& p = patches()[slots[ch].patch];
            while (pitch < p.lo) pitch += 12;
            while (pitch > p.hi) pitch -= 12;
        }
        note(out, ch, tick * 0.25f, dur, pitch, vel, ms);
        if (ch == CKick || ch == CBass || ch == CLead) out.notes.back().ms = ms;
    };
    auto cut = [&](int ch, int tick, float to, float len) {
        out.autos.push_back({tick * 0.25f, ch, AutoKind::Cut, to, len});
    };
    auto kick = [&](int tick, float v) { put(CKick, tick, floor ? 0.97f : 0.61f, 36, v); };
    auto snare = [&](int tick, float v) {
        // Keep the main backbeats exactly in time. A ghost preceding a
        // downbeat is shorter and slightly early, the answering one late.
        bool ghost = v < .6f;
        float offset = ghost ? (tick%4 == 3 ? -5.f : 6.f) : 0.f;
        // Keep the ring of the sampled ghost. On the full backbeat the
        // skin is damped so the next slice has room to cut through.
        bool tight = breaks && !ghost && slots[CSnare].bank.starts_with("syn:roller:");
        put(CSnare, tick, breaks && ghost ? .18f : tight ? .33f : .53f, floor ? 39 : tight ? 40 : 38, v,
            breaks ? offset : ghost ? 3.f : 0.f);
        if (breaks && slots[CSnare].on && tick < (stop ? 13 : 16))
            out.notes.back().ms = offset;
    };
    // The anvil leads the press. The valve opens between two hits and
    // the barrel answers it, leaving the snare free on the backbeat.
    const int stroke = 5 + (movement % 3);
    const bool iron = spec.src[RPerc] == styleIndex("industrial");
    const bool guest = plant && spec.src[RKick] != owner;
    if (plant && !final) {
        if (!space || bar % 4 == 0)
            put(CCym, 3, 0.32f, 37, space ? 0.53f : thin ? 0.65f : answer ? 0.71f : 0.81f);
        if (!thin && !space) {
            put(CCym, 4, answer ? 0.48f : 0.83f, 39, answer ? 0.72f : 0.84f, 17.f);
            put(CCym, 12, pickup ? 1.14f : 0.72f, pickup ? 50 : 45, answer ? 0.86f : 0.75f, 13.f);
            if (answer != variation || peak) put(CCym, stroke, 0.48f, 41, 0.71f);
            if (pickup || peak) {
                put(CCym, pickup ? 14 : 10, 0.38f, pickup ? 39 : 37, pickup ? 0.77f : 0.59f);
                if (turnaround) put(CCym, 15, 0.16f, 41, 0.81f);
            }
        }
        if (!thin && (!answer || space) && (!space || bar % 4 == 0))
            put(CCym, 0, 1.14f, space ? 39 : 41, space ? 0.76f : 0.82f);
        if (!thin && (space || build || answer || peak)) {
            int release = space ? stroke : answer != variation ? 9 : 13;
            put(CCym, release, space ? 1.7f : 0.81f, 54, space ? 0.65f : build ? 0.81f : 0.72f);
        }
        out.mix.echoSend[CCym] = space ? 0.28f : pickup ? 0.18f : 0.04f;
    }
    if (drive) {
        if (plant) {
            for (int t = 0; t < 16; t += 4) kick(t, t % 8 ? 0.72f : t ? 0.91f : 0.99f);
            if (!thin && !pickup) kick(answer ? 10 : stroke, 0.83f);
            snare(4, thin ? 0.69f : answer ? 0.84f : 0.78f);
            snare(12, pickup ? 0.88f : answer ? 0.74f : 0.82f);
            if (pickup && !stop) kick(15, 0.76f);
        } else if (floor) {
            for (int i = 0; i < 16; i += 4) kick(i, i ? 0.94f : 0.98f);
            if (!thin) {
                if (peak && !sparse && !answer) snare(4, 0.62f);
                if (peak || pickup || answer) snare(12, pickup ? 0.76f : 0.65f);
            }
        } else if (breaks) {
            kick(0, 0.99f);
            kick(10, 0.95f);
            snare(4, answer ? 0.83f : 0.91f);
            snare(12, answer ? 0.92f : 0.84f);
            if (!thin) {
                if (pickup || (accents == 1 && answer)) kick(3, 0.77f);
                if (turnaround || (peak && movement == 3 && !answer)) kick(14, 0.83f);
                // Alternate two little cuts of a break over the fixed
                // two-step. Leave the first bar of a drop to the bass.
                const bool splice = answer != variation;
                if (bar % 4 || !peak) snare(splice ? 7 : 9, splice ? .48f : .39f);
                if (splice && (pickup || !sparse)) kick(6, pickup ? .8f : .65f);
                if ((bar%2 || (peak && reverse)) && !turnaround) snare(15, .41f);
                if (variation && answer && !pickup) snare(5, .34f);
                if (pickup && !stop) snare(turnaround ? 13 : 11, .46f);
            }
        } else {
            kick(0, 1.f);
            snare(8, answer ? 0.93f : 0.90f);
            if (answer) kick(6, 0.86f);
            if (!thin) kick(pickup ? 11 : reverse ? 14 : 13, 0.87f);
            if (peak && pickup && !turnaround) snare(15, 0.54f);
        }
        for (int i = 0; i < 16; ++i) {
            if (plant) {
                if (i % 2 && (thin || i % 4 != 1 || i / 4 == skip)) continue;
                if (thin && i % 4 == 2) continue;
                bool vent = !thin && (i == (answer ? 6 : 14) || (variation && peak && i == 2));
                put(CHats, i, vent ? 0.41f : 0.16f, vent ? 46 : i % 2 ? 44 : 42,
                    vent ? 0.87f : i % 4 == 2 ? 0.77f : i % 2 ? 0.56f : 0.49f);
                continue;
            }
            if (floor) {
                // Pedal closes the long hat. The quiet leading stroke
                // moves against that pair, crossing the four kicks.
                int beat = i / 4;
                if (i % 4 == 2) {
                    bool open = !thin && (peak || beat != (skip + bar) % 4);
                    bool longHat = (beat + bar) % 2 == variation;
                    put(CHats, i, open && longHat ? 0.44f : 0.22f, open ? 46 : 42,
                        open ? (longHat ? 0.89f : 0.74f) : 0.68f);
                } else if (!thin && i % 4 == 3 && (beat + bar) % 2 != variation) {
                    put(CHats, i, 0.13f, 44, answer ? 0.72f : 0.58f);
                } else if (!thin && i % 4 == 1 && (peak || beat == skip)) {
                    put(CHats, i, 0.15f, 42, (i + pieceBar + accents) % 3 ? 0.46f : 0.71f);
                }
                continue;
            }
            if (breaks) {
                // A clean eighth-note clock. Occasional short sixteenths
                // pick up into the backbeat instead of masking the snare.
                const bool off = (i&1) != 0;
                if (off && (thin || !(i==3 || (i==11 && !pickup)) || answer==variation)) continue;
                bool vent = !thin && i==(answer ? 6 : 14);
                bool back = i==4 || i==12;
                float weight = vent ? .77f : off ? .39f : back ? .33f : i%4 ? .71f : .61f;
                put(CHats,i,vent ? .39f : .15f,vent ? 46 : 42,weight,off ? -3.f : 0.f);
                continue;
            }
            bool open = i == (answer ? 6 : 14) && !thin;
            if (i % 2 && ((!peak && !breaks) || thin || (i / 4 == skip && i % 4 == 1))) continue;
            if (step && i % 2 && !pickup) continue;
            const float weight = open ? 0.9f : i % 4 == 2 ? 0.81f : i % 2 ? (i + accents) % 4 < 2 ? 0.52f : 0.38f : 0.63f;
            put(CHats, i, open ? .46f : .18f, open ? 46 : 42, weight);
        }
        if (!plant && peak && (section.peak > 0.5f || progress > 0.55f) && !turnaround)
            for (int i = 0; i < 16; i += floor ? 4 : 2) {
                if (breaks && (i%4 || !variation)) continue;
                put(CCym, i, .53f, 51, i % 4 ? .5f : .68f);
            }
        if (turnaround && !thin) {
            if (floor) put(CCym, 11, 0.4f, 45, 0.73f);
            if (!plant) put(CCym, 14, 0.4f, 41, 0.76f);
            if (!breaks || !(bar % 2)) snare(15, 0.65f);
        }
    } else if (build) {
        if (plant) {
            if (!stop) {
                for (int t = 0; t < 16; t += progress > 0.6f ? 8 : 4) kick(t, 0.93f);
                snare(12, 0.86f);
            }
            if (progress > 0.44f) for (int t = 2; t < 16; t += 4) put(CHats, t, 0.27f, 46, 0.71f);
        } else if (floor) {
            // Pull the rumble down while the pitched percussion opens.
            if (!stop) for (int i = 0; i < 16; i += 4) {
                kick(i, 0.95f - 0.27f * progress);
                put(CHats, i + 2, 0.31f, progress > 0.5f ? 46 : 42, 0.65f + 0.15f * progress);
                if (progress > 0.46f) put(CHats, i + 3, 0.14f, 42, 0.51f);
            }
            if (!stop && (progress > 0.42f || reverse)) snare(12, 0.65f);
            out.mix.echoSend[CLead] = 0.37f;
        } else if (breaks) {
            // Fragment the break, then close up the spaces at the end.
            kick(0, 0.81f);
            if (!stop) kick(10, 0.66f);
            snare(4, 0.86f);
            snare(12, 0.9f);
            if (progress > 0.27f) for (int i : {3,7,9,15}) snare(i, i == 7 ? 0.58f : 0.43f);
            if (progress > 0.7f && pickup) for (int i : {5,6,11}) snare(i, i == 6 ? 0.58f : 0.45f);
            for (int i = 0; i < 16; ++i) {
                if (i % 2 && (!answer || i % 4 == 1)) continue;
                put(CHats, i, 0.2f, i == 6 ? 46 : 42, i % 2 ? 0.54f : i % 4 ? 0.77f : 0.61f);
            }
        } else {
            if (progress < 0.75f) kick(0, 0.87f);
            int rate = progress < 0.36f ? 4 : progress < 0.78f ? 2 : 1;
            for (int i = 0; i < 16; i += rate) snare(i, 0.49f + 0.23f * progress + (i % 4 == 0 ? 0.14f : 0));
        }
    } else if (space && floor) {
        // The middle eight loses the sub, not the clock. Answer the
        // crossing tom phrase with a short hat, then let the kick return
        // under it. A whole beat of silence cues the next phrase.
        for (int tick : {2,6,10,14}) {
            if (bar+1 == section.bars && tick == 14) break;
            bool vent = progress > .46f && tick == (answer ? 6 : 14);
            put(CHats, tick, vent ? .33f : .16f, vent ? 46 : 42, .44f + .29f*progress);
        }
        if (progress >= .46f) {
            for (int tick : {0,4,8,12}) {
                if (tick==12 && bar+1==section.bars) continue;
                if (progress < .72f && tick%8) continue;
                kick(tick, .64f + .25f*progress);
            }
        }
    } else if (space && (progress > 0.45f || breaks)) {
        if (breaks) {
            // Pull out the downbeat, keeping the backbeat at full speed.
            // Bring the missing slices back in ahead of the next build.
            snare(4, 0.71f + progress * 0.05f);
            snare(12, answer ? 0.74f : 0.71f);
            snare(7, answer ? 0.47f : 0.41f);
            if (progress > 0.45f || pickup) snare(9, 0.47f);
            kick(10, 0.72f + progress * 0.10f);
            if (progress > 0.45f && !answer) kick(0, 0.82f);
            for (int i = 0; i < 16; ++i) {
                if (i % 2 && (progress < 0.5f || i % 4 == 1)) continue;
                put(CHats, i, 0.18f, i == 6 && answer ? 46 : 42, i % 4 == 2 ? 0.74f : 0.52f);
            }
        } else {
            for (int i = 2; i < 16; i += 4) put(CHats, i, 0.2f, 42, 0.52f);
            if (!floor && !plant) snare(8, 0.62f);
        }
    } else if (final && bar == section.bars - 2) kick(0, 0.9f);

    auto bass = [&](int tick, float length, int offset, float vel) {
        const auto c = chord(tick);
        if (!slots[CBass].on) return;
        const auto& patch = patches()[slots[CBass].patch];
        int root = registerAt(c.bass, patch.lo);
        if (offset == 12 && root + 12 > patch.hi) offset = c.fifth;
        put(CBass, tick, length, root + offset, vel);
    };
    float opening = (thin ? 0.41f : 0.53f + push * 0.92f) *
                    (answer ? 0.84f : 1.f) * riff.range(0.82f, 1.18f);
    // The filter's release answers the next snare. There is more room
    // for the detuned pair at the peak than under the first break.
    if (slots[CBass].patch == patchIndex("bass_reese") || slots[CBass].patch == patchIndex("bass_roller"))
        opening *= peak ? 1.35f : .69f;
    if (slots[CBass].patch == patchIndex("bass_wobble")) opening *= 1.68f;
    if (!floor && !plant) cut(CBass, 0, opening, 0.24f);
    out.autos.push_back({0, CBass, AutoKind::Wobble, 0, 0});
    if (breaks && (build || (space && progress > 0.45f))) {
        if (!stop && (answer || build)) {
            bass(0, 1.41f, 0, 0.81f);
            bass(10, 0.91f, pickup ? 7 : 0, 0.86f);
        }
        cut(CBass, 0, opening * (0.32f + progress * 0.58f), 1.8f);
    }
    if (plant && (drive || build || space)) {
        // Keep both downbeats on the pedal and leave the snare clear.
        // One raised tooth repeats every two beats. On the answer it
        // moves to a different step and the fifth trades with the octave.
        constexpr int teeth[][5] = {{0,1,3,5,6}, {0,2,3,5,7}, {0,2,3,6,7},
                                    {0,1,2,5,6}, {0,1,3,6,7}, {0,1,2,5,7}};
        Rng sequence(combine(pieceSeed, 0x45424d));
        const int call = sequence.i(6), reply = (call + 1 + sequence.i(5)) % 6;
        const int lift = 1 + sequence.i(4), echo = 1 + (lift + sequence.i(3)) % 4;
        const bool octave = sequence.chance(0.6f);
        const int approach = 1 + sequence.i(2);
        for (int half : {0,8}) {
            const bool responding = half && answer;
            const auto& cell = teeth[responding ? reply : call];
            for (int j = 0; j < 5; ++j) {
                int t = half + cell[j];
                if ((thin || (space && progress < 0.5f)) && (j == 1 || j == 4)) continue;
                if (pickup && t >= 13) continue;
                bool stress = !j || t == stroke || cell[j] == 3;
                bool hold = j < 4 && cell[j+1] - cell[j] > 1 && (stress || variation);
                int up = 0;
                if (j == (responding ? echo : lift)) up = octave != responding ? 12 : chord(t).fifth;
                else if (half && bar % 4 == 1 && j == approach) up = std::max(0, chord(t).third);
                bass(t, up ? 0.17f : hold ? 0.42f : stress ? 0.21f : 0.145f,
                     up, up ? 0.9f : stress ? 0.98f : j % 2 ? 0.73f : 0.84f);
            }
        }
        if (pickup && !stop) {
            bass(13, turnaround ? 0.42f : 0.16f, answer ? chord(13).fifth : 0, 0.87f);
            if (!turnaround) bass(14, 0.18f, variation ? 12 : 0, 0.75f);
            bass(15, 0.19f, 0, 0.96f);
        }
        cut(CBass, 0, space ? 0.18f + 0.64f * progress : build ? 0.30f + 1.84f * progress : opening, 0.56f);
        if (drive) cut(CBass, 8, opening * (answer ? 1.51f : 0.69f), 1.84f);
    }
    if (!plant && (drive || (floor && build && !stop)) && !(outro && progress > 0.75f)) {
        if (floor) {
            // The kick already carries a delayed sub. Let it surface
            // under the rests of a two-beat bass figure. Move the reply
            // by a sixteenth, keeping the opening attack for the drop.
            constexpr int cells[][3] = {{2,5,7}, {1,3,6}, {2,3,6}, {1,5,6}, {2,5,6}, {1,3,7}};
            bool acid = slots[CBass].patch == patchIndex("bass_squelch");
            for (int half : {0,8}) {
                int shape = movement;
                if (half && (answer || variation)) shape = (shape + anchor + (variation ? 2 : 0)) % 6;
                const auto& cell = cells[shape];
                for (int j = 0; j < 3; ++j) {
                    int t = half + cell[j];
                    if (thin && j == 1) continue;
                    if (half && pickup && j == 2 && (turnaround || !peak)) continue;
                    if (iron && t == stroke) continue; // steel lands in the gap
                    bool stress = j == 0 || (half && j == 2);
                    bool shortGate = cell[j] % 4 == 3 || (j < 2 && cell[j+1] == cell[j] + 1);
                    float gate = shortGate ? 0.18f : stress ? 0.42f : 0.31f;
                    if (acid && shortGate && j == 1 && answer && !half) gate = 0.29f;
                    int jump = half && pickup && j == 1 ? chord(t).fifth :
                        half && variation && j == 2 && answer ? 12 : 0;
                    bass(t, gate, jump, stress ? 0.94f : shortGate ? 0.73f : 0.81f);
                }
            }
            // One opening gesture over the phrase, interrupted only by
            // a quick close before the kick returns.
            float rise = (bar % 8 + 1) / 8.f;
            float edge = thin ? 0.32f : build ? 0.24f + 0.91f * progress :
                (0.32f + 0.56f * rise) * (peak ? 1.36f : 1.f);
            cut(CBass, 0, edge * (acid ? 1.34f : 1.f), 3.8f);
            if (pickup && !thin) cut(CBass, 13, 0.23f, 0.69f);
        } else if (breaks) {
            // Leave space for the ghost snares. Alternate a sustained
            // Reese with a clipped, pitched answer across the second kick.
            const int start = anchor - 1;
            const int replyAt = 6 + movement % 3;
            const bool chop = !thin && (variation != answer || pickup);
            bass(start, (replyAt - start) * 0.25f - (chop ? 0.37f : 0.14f), 0, 0.97f);
            if (chop) {
                bass(replyAt, 0.33f, variation ? std::max(0, chord(replyAt).third) : 12, 0.81f);
                bass(10, pickup ? 0.39f : 0.87f, 0, 0.95f);
                if (!stop && (pickup || peak || !sparse))
                    bass(pickup ? 13 : 14, 0.41f, pickup ? chord(13).fifth : 12, 0.85f);
            } else {
                bass(replyAt + 1, (15 - replyAt) * 0.25f, answer ? chord(replyAt + 1).fifth : 0, 0.92f);
            }
            cut(CBass, replyAt, opening * (chop ? 1.05f : 0.77f), 1.71f);
        } else {
            // Call, breath, response. The second voice is the same bass
            // circuit with a different filter rate, not a second low end.
            // Leave a larger pocket either side of the half-time hit
            // on the answering phrase. The bass returns as two growls.
            bool split = !thin && (pickup || (variation && answer));
            int second = 9 + (movement + (variation ? 1 : 0)) % 3;
            int length = split ? 6 + accents % 2 : sparse || thin ? second - 2 : second - 1;
            bass(0, length * 0.25f, 0, 0.97f);
            if (thin) {
                bass(10, 1.12f, 0, 0.84f);
            } else {
                const int gap = !split && movement >= 3 && answer ? 2 : 0;
                int change = pickup ? chord(second).fifth : (answer && movement % 2 ? std::max(0, chord(second).third) : 0);
                if (!split && !sparse && answer) bass(length, 0.2f, 12, 0.69f);
                if (split) {
                    bass(second, 0.36f, change, 0.96f);
                    bass(13, turnaround ? 0.31f : 0.66f, reverse ? 12 : 0, 0.88f);
                } else {
                    bass(second + gap, (14 - second - gap) * 0.25f - 0.07f, change, 0.96f);
                    if (peak || accents == 2) bass(14, 0.42f, 0, 0.84f);
                }
            }
            float rate = answer != variation ? 1.f : 0.5f;
            out.autos.push_back({0, CBass, AutoKind::Wobble, rate, 0.89f});
            out.autos.push_back({second * 0.25f, CBass, AutoKind::Wobble,
                pickup ? 0.25f : answer ? 0.5f : 1.f, 0.95f});
            cut(CBass, second, opening * (answer ? 1.52f : 0.53f), 0.68f);
        }
    }

    if (floor && !final) {
        // A three- or five-step sequence runs across the bar line.
        // The break exposes the tom under it. After the drop the upper
        // stab takes over every other accent, then resolves to the pedal.
        const int cycle = movement % 2 ? 3 : 5;
        // The pitch sequence has its own length, independent of both
        // the tom accents and the bar. Leave one weak step unplayed.
        Rng phrase(combine(pieceSeed, 0x746f6d));
        const int length = 5 + phrase.i(5);
        const int rest = phrase.i(length), lift = phrase.i(length);
        const int response = (lift + 1 + phrase.i(length - 1)) % length;
        const bool majorLift = phrase.chance(0.5f);
        const float open = build ? progress : space ? 0.18f + 0.42f * progress : push;
        const bool returning = peak && bar < 4;
        // The figure keeps running through rests. Bring it back in phase
        // after a drum-only phrase instead of restarting it on every one.
        const int cycleBar = (bar + 2 * accents + (int)section.turn * 2) % 8;
        const bool sequence = build ? (progress > .43f || pickup) :
            space ? (progress >= .7f && (answer || pickup)) :
            peak ? (returning ? bar >= (sparse ? 3 : 2) : cycleBar >= (sparse ? 5 : 3)) :
            !intro && !outro && cycleBar >= (sparse ? 6 : 5);
        const float colour = build ? 0.23f + progress * 1.36f :
            returning ? 1.04f - 0.11f * bar : 0.18f + open * (variation ? 0.82f : 0.62f);
        cut(CLead, 0, colour, build ? 1.25f : 2.4f);
        cut(CComp, 0, 0.18f + open * (build ? 0.92f : 0.49f), 1.4f);
        out.mix.echoSend[CLead] = build ? 0.31f + 0.14f * progress :
            space ? 0.41f : pickup || returning ? 0.27f : 0.13f;
        for (int t = 0; t < 16; ++t) {
            const int pos = 16 * pieceBar + t + accents;
            if (pos % cycle) continue;
            const int index = (pos / cycle) % length;
            const bool strong = (pos / cycle) % 3 == skip % 3;
            if (!strong && (thin || (space && t < 8 && !answer && progress < 0.5f))) continue;
            const auto c = chord(t);
            int root = registerAt(c.root, 48);
            if ((strong || space || build || (!thin && t % 4 && index != rest)) &&
                !(drive && turnaround && (t == 11 || t == 14)))
                put(CCym, t, strong ? 0.37f : 0.19f, strong ? 41 : 45, strong ? 0.84f : 0.62f);
            // Thin the repeated pedal between drops, keeping both
            // pitched notes audible even in the quieter half of the call.
            if (!sequence) continue;
            const bool pitched = index == lift || index == response;
            if (thin || (!strong && !pitched && (index == rest || (drive && !returning && !answer)))) continue;
            if (iron && drive && (t == 3 || t == stroke || t % 8 == 4)) continue;
            int interval = index == lift ? c.fifth : index == response && c.third >= 0 ? c.third : 0;
            if (majorLift && interval && c.third >= 0) interval = interval == c.fifth ? c.third : c.fifth;
            if (!build && !returning && variation && answer && t >= 8) {
                put(CComp, t, pickup ? 0.32f : 0.16f, root + (strong ? 12 : c.fifth), strong ? 0.79f : 0.66f);
            } else {
                bool exposed = build || space || returning;
                put(CLead, t, exposed ? (strong ? 0.34f : 0.19f) : (strong ? 0.21f : 0.13f),
                    root + interval,
                    strong ? 0.78f : exposed ? 0.67f : 0.57f);
                if (exposed && strong && t < 12)
                    put(CComp, t, space ? 0.86f : 0.33f, root + c.fifth, space ? 0.65f : 0.54f);
            }
        }
        out.mix.echoSend[CComp] = pickup ? 0.32f : 0.14f;
    }

    // A short answer in a different register, with the filter moving in
    // the opposite direction. Keep it out of the half-bar before a fill.
    if (!plant && drive && !thin && !pickup && answer && (peak || !sparse)
        && (!breaks || (peak && variation))) {
        cut(CArp, 0, 0.21f + 0.26f * (1 - progress), 0.5f);
        int t = floor ? 11 : 4 + accents;
        int fifth = registerAt(chord(t).root + chord(t).fifth, 48);
        put(CArp, t, 0.17f, fifth, 0.63f);
        if (peak) put(CArp, t + 3, 0.15f, fifth, 0.54f);
        out.mix.echoSend[CArp] = 0.25f;
    }

    // One metallic figure, tuned to the bass. The repetitions are tied
    // to the piece rather than regenerated on every instrument change.
    if (!floor) {
        cut(CLead, 0, build ? 0.23f + progress * 1.32f : 0.22f + 0.56f * push, 1.25f);
        cut(CComp, 0, 0.17f + 0.32f * push, 0.5f);
    }
    if (plant && !final && !thin) {
        cut(CComp, 0, space ? 0.52f : 0.91f + push * 0.48f, 0.4f);
        // Let the steel lead the first half of each call. The amp
        // catches the next stroke, then bites off the reply. A bleed
        // into the break is the only chord held through a backbeat.
        const bool ring = answer != variation;
        if ((!guest || answer || pickup || space) && slots[CComp].on) {
            auto grind = [&](int t, float gate, float v, bool muted, bool invert = false) {
                const auto c = chord(t);
                int root = registerAt(c.root, 44);
                if (stop && t >= 13) return;
                // Lift the root above the fifth on the answering stroke.
                if (invert && root + 12 > patches()[slots[CComp].patch].hi) root -= 12;
                for (int i : {0,1}) {
                    int up = invert ? (i ? 12 : c.fifth) : (i ? c.fifth : 0);
                    put(CComp, t, gate, root + up, i ? v * 0.89f : v, i ? 4.f : 0.f);
                    if (muted && slots[CComp].bank == "gtr_di") out.notes.back().mute = 0.72f;
                }
            };
            if (space) {
                if (!answer || !pickup) grind(0, ring ? 2.73f : 1.51f, 0.78f, false);
            } else {
                if (ring || peak) grind(0, ring ? 0.92f : 0.25f, 0.91f, !ring);
                grind(stroke, ring || turnaround ? 0.23f : 0.59f,
                      0.89f, ring, answer && variation);
                if (pickup) {
                    grind(turnaround ? 8 : 10, turnaround ? 0.84f : 0.31f, 0.91f, !turnaround);
                    if (!turnaround) grind(14, 0.23f, 0.84f, true, !variation);
                } else if (answer || peak) {
                    grind(9, ring ? 0.71f : 0.21f, 0.88f, !ring);
                    if (!ring && !sparse) grind(11, 0.19f, 0.78f, true);
                }
            }
        }
        // A two-stroke pitched answer to the anvil. Let it through the
        // filter first in the intro, then repeat it above the full riff.
        if (answer && (peak || build || ((intro || l == 'a') && !pickup))) {
            Rng clang(combine(pieceSeed, 0x636c616e67));
            const int a = 1 + clang.i(6), b = 9 + clang.i(6);
            const int shape = clang.i(4);
            const auto one = chord(a), two = chord(b);
            const int home = registerAt(one.root, 51);
            const int up = shape == 0 ? one.fifth : shape == 1 ? std::max(0, one.third) : 0;
            const int finish = pickup || shape == 2 ? two.fifth : shape == 3 ? std::max(0, two.third) : 0;
            const float hit = peak ? 0.69f : build ? 0.62f : 0.54f;
            put(CLead, a, peak ? 0.39f : 0.22f, home + up, hit);
            put(CLead, b, 0.24f, nearestInMask(home + finish, 1u << mod(two.root + finish, 12)), hit * 0.86f);
        }
    }
    // At half time, leave whole phrases to the wobble bass. The short
    // treble answer is a signpost at the turn, not a second bass rhythm.
    bool call = step ? (build || (!answer && bar%4==0 && (variation || peak))) : (!answer || build);
    if (!plant && !floor && !final && !thin && call && (!breaks || build || bar%4==1)) {
        constexpr int shapes[][4] = {{3,6,9,14}, {2,5,11,14}, {1,7,10,13}, {3,7,10,15},
                                     {2,6,9,12}, {1,4,7,13}};
        int count = build ? (breaks && progress < .65f ? 2 : 4) : 1;
        if (space) count = 1;
        for (int i = 0; i < count; ++i) {
            int t = shapes[movement][i];
            if (pickup && i == 1) t += 1;
            const auto c = chord(t);
            const int pitch = registerAt(c.root, 48) + (i == accents && answer ? c.fifth : 0);
            put(CLead, t, 0.31f, pitch, 0.49f);
            if ((i == 0 && !answer && !sparse) || (build && i == 2))
                put(CComp, t, 0.24f, pitch + c.fifth, 0.55f);
        }
    }
    if (final || space || build || (!floor && (intro || (!breaks && answer && !peak && !sparse)))) {
        cut(CPad, 0, build ? 0.31f + progress * 0.81f : 0.54f, 1.4f);
        int base = registerAt(chord(0).root, 43);
        float weight = space || final ? 0.78f : floor ? 0.66f + 0.09f*progress : 0.58f;
        for (int up : {0, 7}) put(CPad, 0, stop ? 2.5f : 3.78f, base + up, weight);
    }
    if (!plant && !floor && (space || final || (drive && answer && (peak || sparse)))) {
        int start = final || space ? 0 : 6 + accents;
        for (int tick = start; tick < 16; tick += 6) {
            int p = registerAt(chord(tick).root, 48);
            if (step && space && variation && tick == 6) continue;
            const int up = step && space && tick && answer ? chord(tick).fifth : 0;
            put(CComp, tick, space || final ? 0.95f : 0.32f, p + up, space || final ? 0.71f : 0.57f);
        }
        if (step && space && progress > 0.5f)
            bass(6 + accents, pickup ? 0.59f : 1.33f, 0, 0.72f);
    }
    if (breaks && !final) {
        // Leave the first half of each build to a thin break, then close
        // up the slices and pull everything except the pickup out before
        // the drop. The tonic lands with the first full kick and snare.
        if (build && progress < .5f) {
            std::erase_if(out.notes, [](const auto& n) {
                return n.ch/2==CBass || (n.ch/2==CComp && n.beat>0);
            });
        }
        if (build && stop)
            std::erase_if(out.notes, [](const auto& n) { return n.beat >= 2.5f; });
        if (!peak) {
            for (auto& n : out.notes) {
                int ch=n.ch/2;
                if (ch>CStab) continue;
                if (space && (ch==CSnare || ch==CKick)) continue;
                if (space || build) n.vel *= .86f + .13f*progress;
                else if (drive && ch!=CSnare) n.vel *= .86f + .06f*progress;
            }
        } else {
            // Different replies on consecutive drops, always with the
            // same two-step anchors. The filter closes on the pickup.
            bool hold = ((bar/4 + section.turn + accents) % 2)==0;
            cut(CBass, 4, opening*(hold ? .46f : .95f), .69f);
            cut(CBass, 9, opening*(hold ? 1.19f : .53f), .44f);
            if (pickup) cut(CBass, 13, .32f, .57f);
        }
    }
    static constexpr Role role[] = {RKick, RSnare, RHats, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp, RLead};
    for (auto& n : out.notes) if (n.ch / 2 <= CLead) layer[role[n.ch / 2]] = 1;
    return true;
}
} // namespace mg
