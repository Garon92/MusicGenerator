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
    plant.mix[MBass] = 1.18f;
    plant.mix[MSide] = 0.16f;
    plant.mix[MKick] = 0.9f;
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
        s.mix[MKick] = floor ? 1.12f : 1.06f;
        s.mix[MBass] = floor ? 1.21f : 1.42f;
        s.progs.clear();
        if (floor) {
            s.bpm = 136;
            s.bpmHi = 145;
            progression(s, Phrygian, {"i","i","i","bII"});
            progression(s, Aeolian, {"i","i","i","bVII"});
            progression(s, Dorian, {"i","i","i","iv"});
            progression(s, Phrygian, {"i","i","i","i","i","i","bII","i"});
            palette(s, RBass, {{"bass_roll",5},{"bass_squelch",3}});
        } else {
            progression(s, Aeolian, {"i","i","bVI","bVII"});
            progression(s, Phrygian, {"i","i","bII","i"});
            progression(s, Aeolian, {"i","i","iv","bVI"});
            progression(s, Dorian, {"i","bVII","i","IV"});
            progression(s, Aeolian, {"i","bVI","iv","v"});
            if (step) palette(s, RBass, {{"bass_neuro",4},{"bass_wobble",3}});
            else palette(s, RBass, {{"bass_neuro",7},{"bass_reese",2}});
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
    // Keep transitions from the conductor. The sequencer owns all musical
    // attacks, including the deliberate hole before the drop.
    if (!spec.blend) effects(out);
    else out.notes.clear();
    if ((breaks && build) || plant) {
        // Reveal the break by opening its hats and bass, rather than a
        // full-band noise riser over a snare roll.
        std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CRiser; });
    }
    std::erase_if(out.autos, [](const auto& a) { return a.kind != AutoKind::Gain; });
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
    auto snare = [&](int tick, float v) { put(CSnare, tick, 0.53f, floor ? 39 : 38, v, v < 0.6f ? 3.f : 0.f); };
    // The press returns on the backbeat, just behind the snare. Its
    // short anvil pickup and the displaced guitar share a two-bar rhythm.
    const int stroke = 5 + (movement % 3);
    if (plant && !final) {
        if (!space || bar % 4 == 0)
            put(CCym, 3, 0.36f, 37, space ? 0.56f : thin ? 0.69f : 0.82f);
        if (!thin && !space) {
            put(CCym, 4, 0.79f, 39, answer ? 0.8f : 0.94f, 17.f);
            put(CCym, 12, 0.84f, pickup ? 50 : 45, 0.93f, 13.f);
            if (answer || peak) put(CCym, stroke, 0.48f, 41, 0.81f);
            if (peak && pickup) put(CCym, 14, 0.47f, 39, 0.84f);
        }
        if ((space && answer) || build || (!thin && bar % 4 == skip))
            put(CCym, reverse ? 4 : 8, 1.45f, 54, space ? 0.67f : 0.83f);
        if (!thin && (!answer || space)) {
            // A second, much lower impact. Its long rattling decay
            // bridges the first beat of the break when the kick stops.
            if (!space || bar % 4 == 0) put(CCym, 0, 1.14f, space ? 39 : 41, space ? 0.78f : 0.87f);
        }
    }
    if (drive) {
        if (plant) {
            for (int t = 0; t < 16; t += 4) kick(t, t % 8 ? 0.72f : t ? 0.91f : 0.99f);
            if (!thin && !pickup) kick(answer ? 10 : stroke, 0.86f);
            snare(4, thin ? 0.76f : 0.99f);
            snare(12, pickup ? 1.f : 0.94f);
            if (pickup && !stop) kick(15, 0.76f);
        } else if (floor) {
            for (int i = 0; i < 16; i += 4) kick(i, i ? 0.94f : 0.98f);
            if (!thin) {
                if (!sparse || peak) snare(4, 0.68f);
                snare(12, 0.79f);
            }
        } else if (breaks) {
            kick(0, 0.99f);
            kick(10, 0.95f);
            snare(4, 0.99f);
            snare(12, 0.97f);
            if (!thin) {
                if (pickup || (accents == 1 && answer)) kick(3, 0.77f);
                if (turnaround || (peak && movement == 3 && !answer)) kick(14, 0.83f);
                if (answer || peak) snare(7, 0.45f);
                if (!sparse || pickup) snare(9, 0.34f);
                if (bar % 2 || (peak && reverse)) snare(15, 0.49f);
            }
        } else {
            kick(0, 1.f);
            snare(8, answer ? 0.93f : 0.90f);
            if (answer) kick(6, 0.86f);
            if (!thin) kick(pickup ? 11 : reverse ? 14 : 13, 0.87f);
            if (peak && pickup && !turnaround) snare(15, 0.54f);
        }
        for (int i = 0; i < 16; ++i) {
            if (plant && (i % 2 || (i % 4 == 2 && !peak && !answer))) continue;
            bool open = (floor && i % 4 == 2 && !thin) || (!floor && i == (answer ? 6 : 14) && !thin);
            if (i % 2 && ((!peak && !breaks) || thin || (i / 4 == skip && i % 4 == 1))) continue;
            if (floor && i % 4 == 0 && !peak) continue;
            if (step && i % 2 && !pickup) continue;
            const float weight = open ? 0.9f : i % 4 == 2 ? 0.81f : i % 2 ? (i + accents) % 4 < 2 ? 0.52f : 0.38f : 0.63f;
            put(CHats, i, open ? 0.46f : 0.18f, open ? 46 : 42, weight);
        }
        if (!plant && peak && (section.peak > 0.5f || progress > 0.55f) && !turnaround)
            for (int i = 0; i < 16; i += floor ? 4 : 2) put(CCym, i, 0.53f, 51, i % 4 ? 0.5f : 0.68f);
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
            // Let the rumble recede under the opening acid filter. The
            // last four beats are an echo of the riff with no kick.
            if (!stop) for (int i = 0; i < 16; i += 4) {
                if (progress < 0.74f || i % 8 == 0) kick(i, 0.9f - 0.35f * progress);
                put(CHats, i + 2, 0.23f, 42, 0.65f + 0.15f * progress);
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
    } else if (space && progress > 0.45f) {
        for (int i = 2; i < 16; i += 4) put(CHats, i, 0.2f, 42, 0.52f);
        if (breaks) {
            snare(4, 0.71f);
            snare(12, 0.79f);
            if (answer) snare(7, 0.41f);
            kick(10, 0.69f);
        } else if (!floor && !plant) snare(8, 0.62f);
    } else if (final && bar == section.bars - 2) kick(0, 0.9f);

    auto bass = [&](int tick, float length, int offset, float vel) {
        const auto c = chord(tick);
        int root = registerAt(c.bass, floor ? 29 : 28);
        put(CBass, tick, length, root + offset, vel);
    };
    float opening = (thin ? 0.41f : 0.53f + push * 0.92f) *
                    (answer ? 0.84f : 1.f) * riff.range(0.82f, 1.18f);
    // A low-pass with no envelope (Reese) otherwise disappears behind
    // the snare on small speakers. Leave a moving midrange on it.
    if (slots[CBass].patch == patchIndex("bass_reese")) opening *= 2.45f;
    if (slots[CBass].patch == patchIndex("bass_wobble")) opening *= 1.68f;
    cut(CBass, 0, opening, 0.24f);
    out.autos.push_back({0, CBass, AutoKind::Wobble, 0, 0});
    if (build && floor && !stop) {
        for (int tick = 2; tick < 16; tick += 4)
            bass(tick, 0.24f, tick / 4 == accents ? 12 : 0, 0.74f);
        cut(CBass, 0, 0.26f + 1.58f * progress, 3.8f);
    }
    if (breaks && (build || (space && progress > 0.45f))) {
        if (!stop && (answer || build)) {
            bass(0, 1.41f, 0, 0.81f);
            bass(10, 0.91f, pickup ? 7 : 0, 0.86f);
        }
        cut(CBass, 0, opening * (0.32f + progress * 0.58f), 1.8f);
    }
    if (plant && (drive || build || space)) {
        // A two-beat cell with an octave accent and one moving silence.
        // Pull the filter back in the break, open it into the next hit.
        Rng sequence(combine(pieceSeed, 0x45424d));
        const int lift = 1 + 2 * accents;
        const int replyAt = 9 + sequence.i(6);
        const int rest = 9 + sequence.i(6);
        const int approach = sequence.i(3);
        const int shift = 1 + sequence.i(3);
        for (int t = 0; t < 16; ++t) {
            int cell = t % 8;
            if (thin && t % 2) continue;
            if (space && progress < 0.5f && t % 2) continue;
            if (t < 8 && cell == movement + 1 && cell != lift) continue;
            if (pickup && t >= 13 && t != 15) continue;
            if (t == rest && t != replyAt) continue;
            if (sparse && !peak && cell == 7 && t != lift) continue;
            bool high = t == lift || (t == 8 + lift && !answer && !sparse);
            int jump = high ? 12 : 0;
            if (t == replyAt) jump = answer ? 12 : chord(t).fifth;
            if (t == (replyAt + shift) % 8 && bar % 4 == 1 && !high)
                jump = approach == 0 ? 7 : approach == 1 ? 12 : std::max(0, chord(t).third);
            if (pickup && t == 15) jump = reverse ? 7 : 12;
            float weight = jump ? 0.93f : t % 4 == 0 ? 0.99f : t % 2 ? 0.66f : 0.86f;
            bass(t, high ? 0.132f : t % 2 ? 0.155f : 0.198f, jump, weight);
        }
        cut(CBass, 0, space ? 0.18f + 0.64f * progress : build ? 0.30f + 1.84f * progress : opening, 0.56f);
        if (drive) cut(CBass, 8, opening * (answer ? 1.51f : 0.69f), 1.84f);
    }
    if (!plant && drive && !(outro && progress > 0.75f)) {
        if (floor) {
            // Different rest/slide combinations against a fixed four on
            // the floor. A late accent is answered by a displaced octave.
            bool acid = slots[CBass].patch == patchIndex("bass_squelch");
            for (int i = 0; i < 4; ++i) {
                int tick = i * 4;
                bool extra = (i + bar) % 4 == skip;
                bool high = i == accents && (answer || peak);
                if (pickup && i == 3 && !peak) continue;
                if (!thin && (i != skip || pickup) && (!sparse || answer || peak))
                    bass(tick + 1, high && acid ? 0.31f : 0.185f, high ? 12 : 0, 0.68f);
                bool late = !thin && (i != anchor || !extra) && (movement != 0 || extra);
                if (!extra || thin || movement != 1)
                    bass(tick + 2, late ? (acid && high ? 0.32f : 0.21f) : 0.4f, 0, extra ? 0.87f : 0.96f);
                if (late) {
                    int jump = pickup && i == 3 ? 7 : extra && movement >= 3 ? 12 : 0;
                    bass(tick + 3, 0.19f, jump, extra ? 0.86f : 0.66f);
                }
            }
            cut(CBass, 6, opening * (pickup ? 1.5f : answer ? 0.6f : 1.1f), 2.35f);
        } else {
            // Call, breath, response. The second voice is the same bass
            // circuit with a different filter rate, not a second low end.
            int first = anchor == 1 && !step ? 1 : 0;
            int second = (step ? 9 : 6) + (movement % 3);
            int length = sparse || thin ? second - 2 : second - 1;
            bass(first, (length - first) * 0.25f, 0, 0.97f);
            if (thin) {
                bass(10, 1.12f, 0, 0.84f);
            } else {
                const int gap = movement >= 3 && answer ? 2 : 0;
                int change = pickup ? chord(second).fifth : (answer && movement % 2 ? chord(second).third : 0);
                if (!sparse && answer) bass(length, 0.2f, 12, 0.69f);
                bass(second + gap, (14 - second - gap) * 0.25f + (pickup ? 0.08f : -0.07f), change, 0.96f);
                if (pickup || peak || accents == 2) bass(14, 0.42f, pickup && reverse ? 12 : 0, 0.84f);
            }
            float rate = step ? (answer ? 1.f : 0.5f) : (reverse ? 2.f : 1.f);
            out.autos.push_back({0, CBass, AutoKind::Wobble, rate, step ? 0.89f : 0.48f});
            out.autos.push_back({second * 0.25f, CBass, AutoKind::Wobble,
                pickup ? 0.25f : answer ? 0.5f : 1.f, step ? 0.95f : 0.65f});
            cut(CBass, second, opening * (answer ? 1.52f : 0.53f), 0.68f);
        }
    }

    // A syncopated two-note response is part of the track's identity.
    // The second half of an eight-bar cycle echoes it on a different pitch.
    if (floor && !thin && drive && !pickup) {
        Rng phrase(combine(pieceSeed, 0x746f6d));
        int where = phrase.i(3), start = phrase.i(4) * 2 + 1;
        int distance = phrase.i(3) + 3;
        if (bar % 4 == where) {
            int degree = phrase.chance(0.5f) ? chord(start).third : chord(start).fifth;
            int k = registerAt(chord(start).root, 48);
            put(CComp, start, 0.19f, k + (bar % 8 < 4 ? degree : 0), 0.62f);
            put(CComp, start + distance, 0.13f, k + (peak ? 12 : 0), 0.54f);
            out.mix.echoSend[CComp] = 0.2f;
        }
    }

    // A short answer in a different register, with the filter moving in
    // the opposite direction. Keep it out of the half-bar before a fill.
    if (!plant && drive && !thin && !pickup && answer && (peak || !sparse)) {
        cut(CArp, 0, 0.21f + 0.26f * (1 - progress), 0.5f);
        int t = floor ? 11 : 4 + accents;
        int fifth = registerAt(chord(t).root + chord(t).fifth, 48);
        put(CArp, t, 0.17f, fifth, 0.63f);
        if (peak) put(CArp, t + 3, 0.15f, fifth, 0.54f);
        out.mix.echoSend[CArp] = 0.25f;
    }

    // One metallic figure, tuned to the bass. The repetitions are tied
    // to the piece rather than regenerated on every instrument change.
    cut(CLead, 0, build ? 0.23f + progress * 1.32f : 0.22f + 0.56f * push, 1.25f);
    cut(CComp, 0, 0.17f + 0.32f * push, 0.5f);
    if (plant && !final && !thin) {
        cut(CComp, 0, space ? 0.52f : 0.91f + push * 0.48f, 0.4f);
        // The clipped DI/guitar figure answers the bass. The first
        // downstroke rings into the break, the others are choked short.
        if (peak || build || space || answer || !intro) {
            auto grind = [&](int t, float gate, float v, bool lift = false) {
                const auto c = chord(t);
                int root = registerAt(c.root, 44) + (lift ? c.fifth : 0);
                put(CComp, t, gate, root, v);
                put(CComp, t, gate, root + (lift ? 5 : c.fifth), v * 0.89f, 5.f);
            };
            grind(0, space ? 3.56f : answer && !peak ? 1.12f : 0.36f, space ? 0.75f : 0.98f);
            if (!space) {
                if (!answer || peak) grind(3, 0.17f, 0.9f);
                grind(stroke, 0.18f, 0.91f);
                if (answer || peak) grind(8, answer && !pickup ? 1.73f : 0.32f, 0.96f);
                if (!stop && pickup) grind(11, 0.86f, 0.92f, true);
            }
        }
        if ((peak || build) && answer) {
            int k = registerAt(chord(0).root, 49);
            put(CLead, 2 + 2 * skip, 0.27f, k, 0.65f);
            put(CLead, 10 + 2 * (movement % 3), 0.21f, k + (pickup ? 7 : 0), 0.57f);
        }
    }
    if (!plant && !final && !thin && (floor || !answer || build)) {
        constexpr int shapes[][4] = {{3,6,9,14}, {2,5,11,14}, {1,7,10,13}, {3,7,10,15},
                                     {2,6,9,12}, {1,4,7,13}};
        int count = build || (peak && floor) ? 4 : floor ? 2 : 1;
        if (space) count = 1;
        for (int i = 0; i < count; ++i) {
            int t = shapes[movement][i];
            if (pickup && i == 1) t += 1;
            const auto c = chord(t);
            const int pitch = registerAt(c.root, 48) + (i == accents && answer ? c.fifth : 0);
            put(CLead, t, floor ? 0.16f : 0.31f, pitch, floor ? i == accents ? 0.66f : 0.53f : 0.49f);
            if ((i == 0 && !answer && !sparse) || (build && i == 2))
                put(CComp, t, 0.24f, pitch + c.fifth, 0.55f);
        }
    }
    if (space || final || (intro && !floor) || build || (answer && !floor && !peak && !sparse)) {
        cut(CPad, 0, build ? 0.31f + progress * 0.81f : 0.54f, 1.4f);
        int base = registerAt(chord(0).root, 43);
        for (int up : {0, 7}) put(CPad, 0, stop ? 2.5f : 3.78f, base + up, space || final ? 0.78f : 0.58f);
    }
    if (!plant && (space || final || (drive && !floor && answer && (peak || sparse)))) {
        int start = final || space ? 0 : 6 + accents;
        for (int tick = start; tick < 16; tick += 6) {
            int p = registerAt(chord(tick).root, 48);
            put(CComp, tick, space || final ? 0.95f : 0.32f, p, space || final ? 0.71f : 0.57f);
        }
    }
    static constexpr Role role[] = {RKick, RSnare, RHats, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp, RLead};
    for (auto& n : out.notes) if (n.ch / 2 <= CLead) layer[role[n.ch / 2]] = 1;
    return true;
}
} // namespace mg
