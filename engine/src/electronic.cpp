#include "production.h"

namespace mg {
using namespace production;

void electronicBook(std::vector<Style>& styles) {
    auto& house = styles[styleIndex("house")];
    palette(house, RBass, {{"bass_moog",3},{"bass_pluck",3},{"bass_fm",2}});
    palette(house, RLead, {{"organ_stab",5},{"piano_bright",3},{"rhodes",1}});
    palette(house, RComp, {{"piano_bright",5},{"organ_stab",4},{"synth_stab",1}});
    house.mix[MBass] = 1.15f;
    house.s16 = 0.33f;
    auto& deep = styles[styleIndex("deephouse")];
    palette(deep, RLead, {{"organ_stab",3},{"rhodes_dark",4},{"pluck_soft",1}});
    palette(deep, RPad, {{"pad_dark",2},{"pad_warm",5}});
    palette(deep, RBass, {{"bass_moog",5},{"bass_fm",2},{"bass_sub",2}});
    deep.s16 = 0.43f;
    deep.mix[MBass] = 1.21f;
    deep.progs.clear();
    progression(deep, Dorian, {"i9","i9","IV9","v7"});
    progression(deep, Aeolian, {"i9","bVImaj7","iv7","v7"});
    progression(deep, Dorian, {"i9","i9","bVIImaj7","IV9"});
    progression(deep, Aeolian, {"i9","iv9","i9","v7"});
    auto& garage = styles[styleIndex("garage")];
    palette(garage, RBass, {{"bass_fm",4},{"bass_sub",3},{"bass_moog",2}});
    palette(garage, RLead, {{"organ_stab",4},{"synth_stab",2},{"rhodes",1}});
    garage.s16 = 0.72f;
    garage.mix[MRev] = 0.23f;
    garage.mix[MBass] = 1.31f;
    auto& electro = styles[styleIndex("electro")];
    palette(electro, RBass, {{"bass_fm",3},{"bass_squelch",2},{"bass_moog",4}});
    palette(electro, RLead, {{"talkbox",2},{"synth_stab",3},{"arp_square",2}});
    electro.mix[MBass] = 1.23f;
    electro.s16 = 0.09f;
    auto& trance = styles[styleIndex("trance")];
    palette(trance, RLead, {{"lead_super",5},{"saw_pluck",3}});
    palette(trance, RBass, {{"bass_saw",4},{"bass_roll",2},{"bass_pluck",2}});
    palette(trance, RPad, {{"pad_saw",3},{"strings_synth",2}});
    trance.mix[MBass] = 1.12f;
    auto& future = styles[styleIndex("futurebass")];
    palette(future, RLead, {{"saw_pluck",4},{"pluck_soft",3},{"lead_super",1}});
    palette(future, RComp, {{"supersaw",7},{"brass_synth",2}});
    palette(future, RArp, {{"saw_pluck",3},{"arp_saw",2}});
    future.mix[MRev] = 0.34f;
    future.mix[MSide] = 0.32f;
    future.mix[MBass] = 1.28f;
    auto& wave = styles[styleIndex("synthwave")];
    palette(wave, RLead, {{"lead_saw",4},{"lead_super",2},{"brass_synth",2}});
    palette(wave, RBass, {{"bass_saw",4},{"bass_moog",4}});
    wave.mix[MRev] = 0.39f;
    wave.mix[MBass] = 1.2f;
    auto& trip = styles[styleIndex("downtempo")];
    palette(trip, RLead, {{"gtr_echo",5},{"piano_soft",3}});
    palette(trip, RComp, {{"piano_soft",3},{"gtr_echo",2},{"rhodes_dark",1}});
    palette(trip, RPad, {{"pad_dark",5},{"strings",2}});
    palette(trip, RBass, {{"bass_moog",4},{"bass_sub",3}});
    trip.kits = {{"breaks",3},{"lofi",2}};
    trip.bpm = 81;
    trip.progs.clear();
    progression(trip, Aeolian, {"i","i","iv","iv"});
    progression(trip, Phrygian, {"i","i","bIImaj7","i"});
    progression(trip, HarmonicMinor, {"i","i","bVI","V7"});
    progression(trip, Aeolian, {"i7","i7","bVImaj7","bVImaj7"});
    trip.mix[MBright] = 0.31f;
    trip.mix[MRev] = 0.54f;
    trip.traits[Valence] = 0.16f;
    trip.mix[MBass] = 1.27f;
    trip.mix[MDly] = 0.63f;
    auto& lofi = styles[styleIndex("lofi")];
    palette(lofi, RLead, {{"piano_soft",4},{"gtr_jazz",3},{"rhodes",2},{"vibes",1}});
    lofi.mix[MBright] = 0.26f;
    lofi.vinyl = 0.95f;
    auto& air = styles[styleIndex("ambient")];
    palette(air, RLead, {{"vibes",2},{"piano_soft",4},{"harp",3}});
    palette(air, RBass, {{"bass_sub",1}});
    palette(air, RComp, {{"rhodes_dark",3},{"piano_soft",4},{"pad_glass",2}});
    palette(air, RPad, {{"pad_warm",4},{"strings",3},{"pad_dark",3}});
    air.mix[MRev] = 0.93f;
    air.mix[MDec] = 8.2f;
    auto& chip = styles[styleIndex("chiptune")];
    chip.mix[MRev] = 0;
    chip.mix[MDly] = 0;
    chip.mix[MWide] = 0.12f;
}

void Composer::electronic(BarOut& out, int owner) {
    const auto& style = book()[owner];
    if (style.family != "electronic" || have.families ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock) { return lock; })) return;
    const auto& id = style.id;
    auto& section = form[sec];
    const char l = section.letter;
    const bool peak = section.peak >= 0 || l == 'd', ending = l == 'e' || l == 'o';
    const bool fill = bar % 4 == 3, reply = bar % 4 >= 2;
    const bool intro = l == 'i', build = l == 'u' || l == 'p';
    const bool air = l == 'k' || l == 'c' || ending || build;
    const float energy = clamp01(intensity + (peak ? 0.1f : 0));
    const auto& chords = chordsAt(bar);
    Rng seq(combine(pieceSeed, 0x616d70));
    const int shape = seq.i(4), lift = seq.i(4), offset = seq.i(3);
    const bool flip = seq.chance(0.5f);
    const float colour = seq.range(0.8f, 1.2f);
    auto remove = [&](auto reject) {
        std::erase_if(out.notes, [&](const NoteOut& n) { return reject(n.ch / 2, n); });
    };
    auto filter = [&](int ch, float at, float value, float len) {
        out.autos.push_back({at, ch, AutoKind::Cut, value, len});
    };
    auto put = [&](int ch, float at, float duration, int pitch, float vel) {
        if (!slots[ch].on || at >= beats) return;
        const auto& p = patches()[slots[ch].patch];
        if (ch >= CBass) {
            while (pitch < p.lo) pitch += 12;
            while (pitch > p.hi) pitch -= 12;
        }
        note(out, ch, at, duration, (float)pitch, vel);
    };

    // Do not retrigger a whole stack of strings just to keep the bar busy.
    if (id == "ambient") {
        remove([&](int ch, const NoteOut& n) {
            if (ch <= CPerc || ch == CCounter || ch == CStab || ch == CRiser || ch == CImpact) return true;
            if (ch == CArp) return !fill || n.beat > 0.6f * beats;
            if (ch == CLead) return (bar + lift) % 4 == 1 || n.dur < 0.45f;
            return ch == CComp && reply && n.beat > beats * 0.3f;
        });
        for (auto& n : out.notes) {
            if (n.ch / 2 == CPad) {
                n.swell = 0.48f + 0.19f * std::sin(n.key * 0.77f + bar);
                n.dur += n.key < 55 ? 0.43f : 1.08f;
            }
            if (n.ch / 2 == CLead) { n.vel *= 0.79f; n.dur *= 1.25f; }
        }
        if (std::none_of(out.notes.begin(), out.notes.end(), [](const auto& n) {
            return n.ch / 2 >= CBass && n.ch / 2 <= CLead;
        })) put(CComp, 0, beats, registerAt(chords.front().second.root, 51), 0.53f);
        filter(CPad, 0, 0.38f + (0.32f + energy * 0.45f) * (reply ? 1.f : 0.54f), beats);
        out.mix.echoSend[CComp] = 0.21f;
        out.mix.echoSend[CLead] = 0.17f;
        return;
    }
    if (metre != 4) return;
    const bool house = id == "house", deep = id == "deephouse", uk = id == "garage", robot = id == "electro";
    auto chord = [&](int tick) { return chordAt(chords, tick * 0.25f); };
    auto low = [&](int tick, float length, int shift, float vel) {
        put(CBass, tick * 0.25f, length, registerAt(chord(tick).bass, 29) + shift, vel);
    };

    if (id == "downtempo" || id == "lofi") {
        // Leave the spaces in the break available for a piano pickup.
        const bool trip = id == "downtempo";
        if (trip && have.rhythm == HalfTime) return;
        remove([&](int ch, const NoteOut& n) {
            if (ch == CArp || ch == CStab || ch == CPerc) return true;
            if (ch == CPad) return !trip || (!air && !peak);
            if (ch == CLead) return (!peak && !reply && !air) || (trip && n.dur < 0.5f);
            return ch == CComp && n.beat > 2.8f && !fill && !peak;
        });
        for (auto& n : out.notes) {
            int ch = n.ch / 2;
            if (ch == CSnare) { n.ms += trip ? 7.f : 12.f; n.vel *= trip ? 0.96f : 0.87f; }
            if (ch == CHats) n.vel *= 0.91f;
            if (ch == CLead) { n.vel *= trip ? 0.84f : 0.88f; n.ms += 6.f; }
            if (ch == CComp && !trip) n.dur = std::min(n.dur, n.beat < 0.2f ? 1.41f : 0.71f);
        }
        if (trip) {
            // Let the drone hang over the loop. The late backbeat and
            // the clipped second half of the break pull against it.
            remove([&](int ch, const NoteOut& n) {
                if (ch == CCounter || ch == CComp2 || ch == CPad) return true;
                if (ch == CComp) return n.beat > 0.4f || (!fill && reply);
                return ch <= CBass && !ending;
            });
            if (!ending) {
                int root = registerAt(chord(0).root, 46);
                put(CPad, 0, 4.18f, root, 0.71f);
                put(CPad, 0, 3.64f, root + chord(0).fifth, 0.61f);
                filter(CPad, 0, reply ? 0.82f : 0.40f, 3.5f);
                if (!intro || bar > 1) {
                    low(0, reply ? 1.54f : 2.19f, 0, 0.94f);
                    low(10, fill ? 0.61f : 1.29f, reply ? chord(10).fifth : 0, 0.88f);
                    if (fill) low(14, 0.33f, 0, 0.78f);
                    layer[RBass] = 1;
                }
                if (!air || reply) {
                    put(CKick, 0, 0.51f, 36, 0.95f);
                    if (reply || peak) put(CKick, flip ? 1.75f : 1.5f, 0.39f, 36, 0.73f);
                    put(CKick, 2.5f, 0.49f, 36, 0.88f);
                    if (fill) put(CKick, 3.75f, 0.21f, 36, 0.67f);
                    for (int i : {4,12}) if (!intro || i == 12) note(out, CSnare, i * 0.25f,
                        fill && i == 12 ? 0.18f : 0.59f, 38, i == 12 ? 0.87f : 0.81f, 18);
                    if (!intro) put(CSnare, flip ? 2.25f : 1.75f, 0.16f, 38, 0.49f);
                    for (int t = 0; t < 16; t += 2) {
                        if (t / 4 == lift && !peak) continue;
                        put(CHats, 0.25f * t, 0.22f, t == 6 && reply ? 46 : 42, t % 4 ? 0.68f : 0.56f);
                    }
                }
            }
            filter(CSnare, 0, fill ? 0.44f : 0.28f, 0.42f);
            filter(CHats, 0, 0.46f, 0.34f);
            out.mix.echoSend[CSnare] = fill ? 0.23f : 0.08f;
            out.mix.echoSend[CLead] = 0.29f;
            filter(CBass, 0, 0.58f + 0.37f * energy, 3.8f);
        } else {
            // Slight tape-speed drift is shared by the notes of each chop.
            for (auto& n : out.notes) {
                int ch = n.ch / 2;
                if (ch != CComp && ch != CLead && ch != CComp2) continue;
                n.slide += 0.088f * std::sin(0.82f * (bar * beats + n.beat) + shape);
                n.slideTime = 0.36f;
                if (ch == CComp && !reply && n.beat < 0.3f) n.dur += 0.39f;
            }
            filter(CComp, 0, fill ? 0.44f : 0.66f, 1.8f);
            filter(CSnare, 0, 0.41f, 0.19f);
        }
        if (!ending && !build && !intro && slots[CBass].on && !air && !layer[RBass])
            low(0, 2.1f, 0, 0.78f);
        if (std::none_of(out.notes.begin(), out.notes.end(), [](const auto& n) {
            return n.ch / 2 <= CLead && n.beat + n.dur >= 1.8f;
        })) put(CComp, 0, 2.6f, registerAt(chord(0).root, 50), 0.61f);
        return;
    }
    // Preserve the composer's transitions and cadences. Taper the hook
    // during the riser instead of running a solo through every build.
    if (l == 'u' && id == "futurebass") {
        // Keep a wide, opening chord under the buildup and leave a full
        // beat of silence. Reserve the roll for the very end.
        const bool stop = bar + 1 == section.bars;
        float progress = (float)(bar + 1) / section.bars;
        remove([](int ch, const NoteOut&) { return ch <= CStab; });
        auto v = voiceChord(chord(0), Voicing::Open, 4, 52, 80, lastVoicing[CComp]);
        for (int k : v) put(CComp, 0, stop ? 2.81f : 3.78f, k, 0.65f);
        filter(CComp, 0, 0.08f + progress * 0.52f, 3.1f);
        out.autos.push_back({0, CComp, AutoKind::Wobble, stop ? 0.5f : 1.f, 0.68f});
        if (!stop) put(CKick, 0, 0.41f, 36, 0.76f);
        int rate = stop ? 1 : progress > 0.68f ? 2 : 4;
        for (int i = 0; i < (stop ? 12 : 16); i += rate)
            put(CSnare, i * 0.25f, 0.28f, 38, i % 4 == 0 ? 0.71f : 0.46f + i * 0.012f);
        return;
    }
    if (build && (house || deep || robot || uk || id == "chiptune")) {
        // Keep the characteristic break and its syncopation through the
        // build. Strip away the bottom octave before the new downbeat.
        if (have.rhythm == HalfTime) return;
        const bool stop = bar + 1 == section.bars;
        float progress = (float)(bar + 1) / section.bars;
        remove([&](int ch, const NoteOut& n) {
            if (ch <= CBass || ch == CCounter || ch == CStab) return true;
            if (ch == CRiser && (uk || robot || id == "chiptune")) return true;
            if (ch == CLead && (!reply || n.dur < 0.28f)) return true;
            return stop && ch <= CStab && n.beat >= 3;
        });
        if (!stop) {
            put(CKick, 0, 0.54f, 36, 0.90f);
            if (uk || robot) {
                put(CKick, 2.5f, 0.41f, 36, 0.86f);
                if (robot) put(CKick, 1.5f, 0.33f, 36, 0.72f);
            } else if (house || deep) {
                for (int t = 1; t < 4; ++t) if (progress < 0.7f || t == 2) put(CKick, t, 0.46f, 36, 0.84f);
            }
            for (int t : {1,3}) put(CSnare, t, 0.31f, robot || id == "chiptune" || !slots[CSnare].bank.starts_with("syn:") ? 38 : 39, 0.75f);
            for (int t = 2; t < 16; t += 4) {
                put(CHats, 0.25f * t, 0.24f, t == 6 ? 46 : 42, 0.68f);
                if (uk || robot) put(CHats, 0.25f * (t + 1), 0.12f, 42, 0.54f);
            }
            if (uk || robot) {
                low(0, 0.43f, 0, 0.80f);
                low(robot ? 3 : 5, 0.22f, robot ? 12 : 7, 0.74f);
                low(11, 0.51f, 0, 0.81f);
            }
        } else {
            put(CHats, 0.5f, 0.35f, 46, 0.76f);
            put(CSnare, 1, 0.43f, 38, 0.81f);
            put(CHats, 2.5f, 0.32f, 46, 0.64f);
            out.mix.echoSend[CSnare] = 0.18f;
        }
        filter(CComp, 0, 0.16f + progress * 0.69f, 3.6f);
        return;
    }
    if (air) {
        if (id == "futurebass") out.autos.push_back({0, CComp, AutoKind::Wobble, 0, 0});
        for (auto& n : out.notes) if (n.ch / 2 == CLead) n.vel *= build ? 0.75f : 0.86f;
        return;
    }
    const bool thin = intro && bar < 2;
    if (house || deep || uk || robot) {
        if (!slots[CComp].on || !slots[CKick].on) return;
        remove([](int ch, const NoteOut&) { return ch <= CStab && ch != CCym; });
        auto hit = [&](int ch, int tick, int key, float vel, float gate) {
            put(ch, tick * 0.25f, gate, key, vel);
        };
        // Garage and electro share the backbeat with house. Moving the
        // kick changes both the shuffle and where the sub can answer it.
        hit(CKick, 0, 36, 0.98f, 0.68f);
        if (uk || robot) {
            const int second = uk ? (reply && flip ? 9 : 10) : 6;
            hit(CKick, second, 36, 0.91f, 0.53f);
            if (!thin && robot) hit(CKick, reply ? 11 : 10, 36, 0.87f, 0.51f);
            if (!thin && (fill || (peak && lift == bar % 4))) hit(CKick, flip ? 14 : 3, 36, 0.72f, 0.36f);
        } else for (int i = 4; i < 16; i += 4) hit(CKick, i, 36, 0.96f, 0.68f);
        for (int i : {4,12}) if (!thin || i == 12) {
            const float accent = i == 4 ? -0.024f : fill ? 0.041f : 0.f;
            hit(CSnare, i, robot || !slots[CSnare].bank.starts_with("syn:") ? 38 : 39, (deep ? 0.68f : robot ? 0.78f : 0.735f) + accent,
                uk && i == 4 ? 0.22f : 0.50f);
        }
        for (int t = 0; t < 16; ++t) {
            bool open = t % 4 == 2 && !robot && (!uk || (t == 6 || (reply && t == 14)));
            if (t % 2 && (thin || (t / 4 == lift && !peak) || (!uk && !robot && (t % 4 == 1 || !peak)))) continue;
            if (t % 4 == 0 && !robot && !peak && !uk) continue;
            if (uk && t % 4 == 0 && t != 8) continue;
            float v = open ? 0.87f : (t + offset) % 4 == 0 ? 0.62f : t % 2 ? 0.46f : 0.68f;
            if (uk && !open) v += (t % 4 == 3 && reply) ? 0.23f : 0.14f;
            hit(CHats, t, open ? 46 : 42, v, open ? 0.42f : 0.18f);
        }
        if (uk && !thin) for (int t : {3,7,15})
            if (t == 7 || reply) hit(CSnare, t, 37, t == 7 ? 0.68f : 0.56f, 0.19f);
        if (peak && fill) hit(CSnare, 14, 38, 0.61f, 0.32f);
        Rng hook(combine(pieceSeed, 0x636c6176));
        const int pickup = hook.i(4), echo = hook.i(3), displacement = hook.i(3);
        const bool liftBass = hook.chance(0.5f);
        if (!thin) {
            if (house) {
                for (int beat = 0; beat < 4; ++beat) {
                    int t = beat * 4 + 2;
                    if (beat == lift && (fill || (bar % 4 == pickup && peak))) { low(t - 1, 0.21f, 0, 0.66f); low(t + 1, 0.19f, 12, 0.75f); }
                    else if (beat == pickup && bar % 2 && liftBass) low(t - 1, 0.57f, 0, 0.86f);
                    else low(t, 0.39f, beat == shape && reply ? 7 : 0, 0.88f);
                }
            } else if (deep) {
                low(0, 1.1f, 0, 0.94f);
                low(5 + (flip ? 1 : 0), 0.44f, reply ? chord(6).fifth : 0, 0.74f);
                low(9 + offset, 0.69f, 0, 0.87f);
                if (fill || peak) low(14, 0.42f, fill ? 12 : 7, 0.78f);
            } else if (uk) {
                low(0, 0.72f, 0, 0.9f);
                low(5, 0.43f, reply ? 7 : 0, 0.82f);
                if (flip || peak) low(7, 0.21f, reply ? 0 : 7, 0.74f);
                low(11, 0.62f, 0, 0.97f);
                if (reply || peak) low(13 + displacement, 0.24f, fill && liftBass ? 12 : 0, 0.77f);
            } else {
                for (int t : {0,3,6,8,11,14}) {
                    if (t == 8 && flip && !peak) continue;
                    if (t == 11 && bar % 4 == pickup) t += liftBass ? 1 : -1;
                    low(t, t == 0 || t == 8 ? 0.44f : 0.21f, t == 3 || (t == 11 && reply) ? 12 :
                        (t == 14 ? chord(t).fifth : 0), t % 2 ? 0.74f : 0.91f);
                }
                filter(CBass, 0, colour * (reply ? 1.45f : 0.65f), 1.3f);
            }
        }
        // A short, repeatable chord hook. Each inversion is shared by
        // the syncopated attacks until the harmony actually changes.
        constexpr int rhythm[][4] = {{2,5,10,14}, {3,6,9,13}, {2,7,10,13}, {3,6,10,15}};
        auto& p = patches()[slots[CComp].patch];
        for (int j = 0; j < 4; ++j) {
            if (j == 3 && (!peak || fill)) continue;
            if ((deep || thin || robot) && j % 2) continue;
            // Keep the opening pair of chords intact. Displace the
            // answer after four bars, then leave a gap before the fill.
            if (fill && j >= 2 && !peak) continue;
            int t = rhythm[shape][j];
            if (bar % 8 >= 4 && j == 2) t += flip ? -1 : 1;
            if (bar % 8 == 6 && j == 3 && uk) continue;
            auto c = chord(t);
            auto pitches = voiceChord(c, deep ? Voicing::Rootless : Voicing::Triad, deep ? 4 : 3,
                std::max(p.lo, 50), std::min(p.hi, 75), lastVoicing[CComp]);
            lastVoicing[CComp] = pitches;
            float length = deep ? (j == 0 ? 1.1f : 0.6f) : uk || robot ? 0.17f : 0.28f;
            for (int k : pitches) put(CComp, t * 0.25f, length, k, j == 0 ? 0.78f : 0.65f);
        }
        if (!thin && bar % 4 == pickup) {
            // The answer belongs in the holes between the chord hits.
            int t = (robot ? 5 : uk ? 7 : 4) + displacement;
            int k = registerAt(chord(t).root + (liftBass ? chord(t).third : 0), deep ? 52 : 58);
            put(CLead, t * 0.25f, deep ? 0.69f : 0.17f, k, 0.66f);
            put(CLead, (t + echo + 3) * 0.25f, 0.21f, k + (reply ? 0 : 7), 0.57f);
        } else if ((reply || peak) && !thin) {
            int t = flip ? 1 : 4;
            auto c = chord(t);
            int k = registerAt(c.root + (lift % 2 ? c.fifth : c.third), 58);
            put(CLead, t * 0.25f, deep ? 0.86f : 0.25f, k, 0.64f);
            if (peak || fill) put(CLead, (t + 3) * 0.25f, deep ? 0.71f : 0.22f, registerAt(c.root, 57), 0.61f);
            if (peak && pickup == 0 && !fill)
                put(CLead, 2.75f, 0.27f, k + (reply ? 0 : 12), 0.56f);
            if (fill) out.mix.echoSend[CLead] = 0.25f;
        }
        if (!thin && bar % 8 >= 4 && !fill) {
            filter(CComp, 0, colour * (reply ? 1.08f : 0.51f), 2.8f);
            if (bar % 8 == 6) out.mix.echoSend[CComp] = deep ? 0.22f : 0.14f;
        } else filter(CComp, 0, 1.f, 0.45f);
        if (deep && (peak || bar % 4 == 0)) {
            auto c = chord(0);
            for (int k : {0, c.fifth}) put(CPad, 0, 3.5f, registerAt(c.root, 47) + k, 0.56f);
        }
        layer[RKick] = layer[RSnare] = layer[RHats] = layer[RComp] = 1;
        layer[RBass] = layer[RLead] = !thin;
        return;
    }
    if (id == "chiptune") {
        // Share one pulse channel between the harmony and the arpeggio.
        // Changes of register are encoded as short notes on a single line.
        remove([](int ch, const NoteOut&) {
            return ch == CComp || ch == CArp || ch == CStab || ch == CCounter || ch == CCym || ch == CPad;
        });
        filter(CLead, 0, 0.28f, 0.07f);
        filter(CComp, 0, 0.23f, 0.07f);
        const int speed = peak && reply && !fill ? 8 : 4;
        for (int t = 0; t < 4 * speed; ++t) {
            if (thin && t >= speed * 2) break;
            if (t / speed == lift && (fill || !peak)) continue;
            const auto c = chordAt(chords, (float)t / speed);
            int k[] = {0, c.third, c.fifth, flip ? 12 : c.third};
            put(CComp, (float)t / speed, 0.79f / speed, registerAt(c.root, 55) + k[(t + shape) % 4], 0.51f);
        }
        for (auto& n : out.notes) {
            if (n.ch / 2 == CLead) { n.dur *= 0.85f; n.vel *= 0.91f; }
            if (n.ch / 2 == CKick) n.vel *= 0.88f;
        }
    } else if (id == "trance" || id == "synthwave") {
        const bool trance = id == "trance";
        // Separate the moving octave ostinato from the long rising hook.
        // In the first half there is room for the delayed pluck instead.
        remove([&](int ch, const NoteOut& n) {
            if (ch == CBass || ch == CArp) return true;
            if (ch == CLead && !peak) return thin || (!reply && (!section.turn || intro));
            if (ch == CComp) return trance ? !peak || n.beat > 0.01f : reply && n.beat > 1.99f;
            return ch == CStab || (ch == CPad && !peak && !thin);
        });
        if (trance) {
            for (int t = 0; t < 16; t += 4) {
                if (!thin && (peak || t / 4 != lift)) low(t + 1, 0.19f, 0, 0.74f);
                low(t + 2, 0.22f, flip && (peak || reply) ? 12 : 0, 0.94f);
                if (!thin) low(t + 3, 0.18f, 0, 0.77f);
            }
            filter(CLead, 0, (peak ? 0.85f : 0.38f) * colour, 2.8f);
        } else {
            for (int t = 0; t < 16; t += 2) {
                int degree = t % 8 == 6 ? 12 : t == 10 && reply ? 7 : 0;
                low(t, 0.39f, degree, t % 4 ? 0.72f : 0.85f);
            }
            filter(CLead, 0, 0.45f + 0.3f * energy, 2.4f);
            for (auto& n : out.notes) if (n.ch / 2 == CSnare) n.vel *= 0.91f;
        }
        constexpr int sequence[][8] = {
            {0,2,1,0,3,1,2,1}, {0,1,2,3,2,1,3,1}, {1,2,0,1,3,2,0,2}, {0,3,2,1,0,2,1,2}
        };
        if (trance || thin || (peak && reply) || flip) {
            int inc = trance ? 1 : 2;
            for (int t = 0; t < 16; t += inc) {
                if (trance && (t % 4 == 0 || (thin && t % 2))) continue;
                if (fill && t >= 13) continue;
                auto c = chord(t);
                int up[] = {0, c.third, c.fifth, 12};
                int k = sequence[shape][(t / inc + (reply ? offset : 0)) % 8];
                put(CArp, t * 0.25f, trance ? 0.16f : 0.28f, registerAt(c.root, 53) + up[k], t % 4 == 2 ? 0.75f : 0.58f);
            }
        }
        filter(CArp, 0, colour * (0.25f + 0.57f * energy), 2.8f);
        out.mix.echoSend[CArp] = trance ? 0.18f : 0.07f;
        layer[RBass] = 1;
    } else if (id == "futurebass") {
        // The chord itself breathes at changing subdivisions. Leave one
        // full beat to the halftime snare before the second chord opens.
        remove([&](int ch, const NoteOut& n) {
            return ch == CComp || ch == CBass || ch == CStab || (ch == CArp && !thin) ||
                (ch == CLead && (thin || (peak && !reply) || n.dur < 0.3f)) ||
                (ch == CSnare && std::abs(n.beat - 2) > 0.15f);
        });
        for (auto& n : out.notes) if (n.ch / 2 == CLead) n.vel *= 0.82f;
        if (!thin && std::none_of(out.notes.begin(), out.notes.end(), [](auto& n) { return n.ch / 2 == CSnare; }))
            put(CSnare, 2, 0.65f, 38, 0.93f);
        const int back = 9 + offset;
        low(0, 1.73f, 0, 0.9f);
        low(back, (16 - back) * 0.21f, reply ? chord(back).fifth : 0, 0.89f);
        int start = reply && !thin ? 1 : 0;
        for (int t : {start, back}) {
            float duration = (t < 8 ? 8 - t : 16 - t) * 0.23f;
            auto voicing = voiceChord(chord(t), Voicing::Open, 4, 52, 80, lastVoicing[CComp]);
            lastVoicing[CComp] = voicing;
            for (int pitch : voicing) put(CComp, t * 0.25f, duration, pitch, peak ? 0.77f : 0.64f);
        }
        filter(CComp, 0, (peak ? 0.61f : thin ? 0.25f : 0.42f) * colour, 0.09f);
        out.autos.push_back({0, CComp, AutoKind::Wobble, reply ? 0.5f : 1.f, 1.07f});
        out.autos.push_back({2, CComp, AutoKind::Wobble, fill ? 0.25f : flip ? 1.f : 0.5f, 0.91f});
        layer[RComp] = layer[RBass] = 1;
    }
}
} // namespace mg
