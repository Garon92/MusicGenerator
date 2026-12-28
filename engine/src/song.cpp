#include "production.h"

namespace mg {
using namespace production;

void songBook(std::vector<Style>& styles) {
    auto& boom = styles[styleIndex("hiphop")];
    boom.kits = {{"breaks",4},{"kit_rock",3},{"808",1}};
    palette(boom, RLead, {{"gtr_jazz",3},{"rhodes",3},{"piano_soft",3},{"trumpet_mute",1}});
    palette(boom, RArp, {{"strings_pizz",2},{"piano",3}});
    palette(boom, RComp, {{"piano",3},{"rhodes",3},{"strings",2}});
    boom.mix[MRev] = 0.19f;
    boom.mix[MDrive] = 0.46f;
    boom.mix[MBright] = 0.42f;
    boom.mix[MBass] = 1.07f;
    boom.s16 = 0.57f;
    boom.lay = 14;
    auto& trap = styles[styleIndex("trap")];
    palette(trap, RLead, {{"strings_pizz",3},{"piano_soft",4},{"gtr_nylon",2},{"saw_pluck",2}});
    palette(trap, RComp, {{"piano_soft",4},{"strings_pizz",3},{"pad_dark",1}});
    palette(trap, RPad, {{"pad_dark",5},{"strings_low",2}});
    palette(trap, RArp, {{"harp",2},{"gtr_nylon",2},{"saw_pluck",1}});
    palette(trap, RBass, {{"bass_808",1}});
    trap.mix[MBass] = 1.43f;
    trap.mix[MRev] = 0.25f;
    trap.traits[Valence] = 0.12f;
    trap.progs.clear();
    progression(trap, Phrygian, {"i","i","bII","i"});
    progression(trap, HarmonicMinor, {"i","i","bVI","V"});
    progression(trap, Aeolian, {"i","bVI","iv","v"});
    progression(trap, Aeolian, {"i","i","bVI","bVI"});
    auto& pop = styles[styleIndex("pop")];
    // A compact keyboard band. Let the piano sing over a darker
    // midrange, reserving strummed attacks for a second texture.
    palette(pop, RLead, {{"piano",5},{"piano_bright",2},{"rhodes",1}});
    palette(pop, RComp, {{"rhodes_dark",4},{"piano_soft",3},{"pluck_soft",1}});
    palette(pop, RComp2, {{"gtr_clean",2},{"pluck_soft",3},{"rhodes",2}});
    palette(pop, RArp, {{"piano_soft",3},{"pluck_soft",3}});
    palette(pop, RPad, {{"pad_warm",3},{"strings",2}});
    palette(pop, RBass, {{"bass_moog",2},{"bass_flat",4},{"bass_sub",3}});
    pop.kits = {{"electro",3},{"909",2},{"kit_rock",4}};
    pop.orn = 0.07f;
    pop.rise = 0.12f;
    pop.mix[MRev] = 0.31f;
    pop.mix[MBright] = 0.54f;
    pop.mix[MKick] = 0.97f;
    pop.mix[MBass] = 1.1f;
    auto& synth = styles[styleIndex("synthpop")];
    palette(synth, RLead, {{"lead_saw",4},{"saw_pluck",3},{"brass_synth",2}});
    palette(synth, RArp, {{"arp_saw",4},{"arp_square",1},{"pluck_soft",2}});
    palette(synth, RPad, {{"strings_synth",4},{"pad_warm",1}});
    synth.mix[MRev] = 0.36f;
    synth.mix[MBright] = 0.53f;
    synth.mix[MBass] = 1.15f;
}

void Composer::song(BarOut& out, int owner) {
    if (have.families || metre != 4 ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& id = book()[owner].id;
    const bool trap = id == "trap", boom = id == "hiphop", synth = id == "synthpop";
    if (!trap && !boom && !synth && id != "pop") return;
    const auto& section = form[sec];
    const char l = section.letter;
    const bool chorus = section.peak >= 0, pickup = bar % 4 == 3, answer = bar % 4 >= 2;
    const bool first = l == 'i' && bar < 2;
    auto& harmony = chordsAt(bar);
    Rng loop(combine(pieceSeed, 0x484f4f4b));
    const int pattern = loop.i(4), lift = loop.i(4), turn = loop.i(3);
    const bool anticipate = loop.chance(0.5f);
    if (!trap && !boom) {
        // Leave the pickup and the end of a sung phrase exposed. The
        // backing voice returns only on the last climb to the hook.
        const bool verse = l == 'a' || section.openingHook;
        std::erase_if(out.notes, [&](const NoteOut& n) {
            switch (n.ch / 2) {
                case CCounter: return true;
                case CComp: return verse && !synth && n.beat > 0.25f && n.beat < 1.45f && !answer;
                case CComp2: return !chorus || (!answer && section.peak < 1);
                case CPad: return verse || (chorus && section.peak == 0 && !answer);
                case CArp: return synth ? (!chorus && !answer) : (!chorus || !answer || section.peak <= 0);
                case CPerc: return !chorus;
                case CStab: return !synth || !chorus;
                default: return false;
            }
        });
        if (verse) out.mix.expressionDb -= 0.45f;
        if (chorus) out.mix.expressionDb += 0.25f + 0.73f * section.peak;
        if (synth) {
            out.autos.push_back({0, CLead, AutoKind::Cut, chorus ? 0.72f : 0.42f, 1.2f});
            out.mix.echoSend[CLead] = pickup ? 0.19f : 0.05f;
        }
        for (auto& n : out.notes) {
            int ch = n.ch / 2;
            if (ch == CLead) {
                const auto& p = patches()[slots[ch].patch];
                if (n.key > (synth ? 81 : 79) && n.key - 12 >= p.lo) n.key -= 12;
                if (verse) n.vel *= 0.97f;
                if (synth) n.vel *= 0.87f;
            }
            if (ch == CSnare || ch == CPerc) n.vel *= chorus ? 0.89f : 0.82f;
            if (ch == CComp && verse && n.dur < 1) n.dur *= 0.85f;
            if (ch == CArp || ch == CComp2) n.vel *= 0.86f;
        }
        // Keep the verse motif from the songwriter. At the refrain,
        // give it a recurring pickup, a sustained high point and a
        // shorter answering line. The four-bar rhythm survives a change
        // of harmony. The last refrain lifts only its second half.
        if (chorus && slots[CLead].on) {
            std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CLead; });
            const auto& p = patches()[slots[CLead].patch];
            constexpr int calls[][5] = {{0,3,6,8,11},{0,2,5,6,10},{2,4,6,9,12},{0,3,5,8,10}};
            constexpr int responses[][5] = {{0,3,6,10,14},{0,4,6,8,13},{0,2,5,10,13},{0,4,7,9,12}};
            const auto& rhythm = bar % 2 ? responses[(turn + lift) % 4] : calls[pattern];
            const int direction = motif.size() > 1 && motif.back().steps != motif.front().steps ?
                (motif.back().steps > motif.front().steps ? 1 : -1) : (anticipate ? 1 : -1);
            const auto scale = keyMask(material(l).mode);
            const int target = 68 + lift + (answer && section.peak > 0.5f ? 3 : 0) +
                ((bar % 8 == 5 || bar % 8 == 6) ? 2 * direction : 0);
            const auto& firstChord = harmony.front().second;
            int anchor = nearestInMask(target, firstChord.mask());
            const int variation = bar % 8 == 6 ? -direction : direction;
            int count = pickup ? 3 : bar % 2 ? 4 : 5;
            const int motion[] = {0, turn == 0 ? variation : 0, variation * (turn == 2 ? 3 : 2),
                                  variation, answer ? -2 * variation : 0};
            for (int j = 0; j < count; ++j) {
                int t = rhythm[j];
                auto c = chordAt(harmony, t * 0.25f);
                int pitch = stepInMask(anchor, chordScale(scale, c),
                    (bar % 2 ? -1 : 1) * motion[j]);
                if (j == 0 || j == count - 1) pitch = nearestInMask(pitch, c.mask());
                else if (j == 2 && !c.has(pitch))
                    pitch = stepInMask(anchor, c.mask(), pitch > anchor ? 1 : -1);
                while (pitch > p.hi) pitch -= 12;
                while (pitch < p.lo) pitch += 12;
                int next = j + 1 == count ? (pickup ? 13 : 16) : rhythm[j + 1];
                float gate = (next - t) * 0.25f - (j + 1 == count ? 0.15f : 0.046f);
                float v = j == 0 ? 0.85f : j == 2 ? 0.88f : j == count - 1 ? 0.81f : 0.72f;
                note(out, CLead, 0.25f * t, gate, pitch, synth ? 0.87f * v : v);
            }
            layer[RLead] = 1;
        }
        if (!synth && (verse || chorus || l == 'p') && slots[CComp].on) {
            const bool writtenDrums = have.rhythm == HalfTime;
            std::erase_if(out.notes, [writtenDrums](const auto& n) {
                int ch = n.ch / 2;
                return ch == CComp || (!writtenDrums && (ch == CSnare || ch == CKick));
            });
            const bool exposed = section.openingHook && bar < 4;
            if (!exposed && !writtenDrums) {
                for (int t : {0, anticipate ? 6 : 7, 8, 10 + turn}) {
                    if (t >= 10 && ((!chorus && !answer) || (turn == 2 && pickup))) continue;
                    if (t == 8 && !chorus && anticipate) continue;
                    note(out, CKick, t * 0.25f, 0.49f, 36, t % 8 ? 0.79f : 0.93f);
                }
                const bool clap = chorus && slots[CSnare].bank.starts_with("syn:");
                for (int t : {1,3}) note(out, CSnare, t, 0.38f, clap ? 39 : 38,
                    (clap ? 0.72f : chorus ? 0.78f : 0.68f) - (t == 1 && !answer ? 0.048f : 0), chorus ? 0 : 7);
            }
            const auto& p = patches()[slots[CComp].patch];
            constexpr int backing[][3] = {{0,6,12},{0,7,10},{0,6,10},{0,3,8}};
            for (int i = 0; i < 3; ++i) {
                if (i && (exposed || (!chorus && i == 2) || (pickup && i == 2))) continue;
                int t = backing[pattern][i];
                auto c = chordAt(harmony, t * 0.25f);
                auto keys = voiceChord(c, Voicing::Triad, 3, std::max(p.lo, 48), std::min(p.hi, 65), lastVoicing[CComp]);
                lastVoicing[CComp] = keys;
                int next = i < 2 && !exposed ? backing[pattern][i + 1] : 16;
                for (int k : keys) note(out, CComp, t * 0.25f, (next - t) * (chorus ? 0.195f : 0.229f),
                    k, i == 0 ? 0.72f : 0.61f);
            }
            layer[RComp] = 1;
            if (chorus && !exposed && slots[CPad].on && (answer || section.peak > 0.35f)) {
                std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CPad; });
                const auto& pad = patches()[slots[CPad].patch];
                auto held = voiceChord(harmony.front().second, Voicing::Open, 3,
                    std::max(pad.lo, 48), std::min(pad.hi, 74), lastVoicing[CPad]);
                for (int k : held) note(out, CPad, 0, pickup ? 3.06f : 3.94f, k, 0.67f);
                lastVoicing[CPad] = held;
                layer[RPad] = 1;
            }
        }
        // In synth-pop the octave sequence acts as a second hook. It
        // answers the melody in the same place every four bars.
        if (synth && (verse || chorus) && slots[CBass].on && !(section.openingHook && bar < 4)) {
            std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CBass; });
            for (int i = 0; i < 8; ++i) {
                if (i == lift * 2 + 1 && !chorus) continue;
                auto c = chordAt(harmony, i * 0.5f);
                int up = i % 2 && (chorus || i % 4 == 3) ? 12 : i == 6 && answer ? c.fifth : 0;
                int k = registerAt(c.bass, 29) + up;
                const auto& p = patches()[slots[CBass].patch];
                if (k > p.hi) k -= 12;
                note(out, CBass, i * 0.5f, i % 2 ? 0.24f : 0.42f, k, i % 2 ? 0.71f : 0.87f);
            }
            layer[RBass] = 1;
        }
        if (std::none_of(out.notes.begin(), out.notes.end(), [](const auto& n) {
            return n.ch / 2 <= CLead && n.beat + n.dur >= 1.8f;
        })) note(out, CComp, 0, 3.1f, registerAt(harmony.front().second.root, 51), 0.64f);
        return;
    }

    if (!slots[CBass].on || !slots[CComp].on || !slots[CLead].on) return;
    if (l == 'o' || l == 'e' || l == 'k' || l == 'c') {
        for (auto& n : out.notes) if (n.ch / 2 == CLead) n.vel *= 0.83f;
        return;
    }
    // A one- or two-bar sample-like phrase, sliced with the drums. Use
    // thirds and sevenths above the bass rather than playing every chord
    // tone each time the sample re-enters.
    std::erase_if(out.notes, [&](const auto& n) {
        int ch = n.ch / 2;
        if (ch == CPad) return !trap || (!first && !chorus);
        return ch <= CStab && !(ch == CCym && n.key == 49 && chorus && !bar);
    });
    auto hit = [&](int ch, int tick, int key, float v, float gate) {
        note(out, ch, tick * 0.25f, gate, key, v);
    };
    constexpr int boomGrid[][4] = {{0,6,10,15},{0,3,8,11},{0,7,10,14},{0,6,9,11}};
    constexpr int trapGrid[][4] = {{0,6,10,13},{0,3,7,12},{0,5,11,14},{0,7,10,15}};
    const auto& kicks = trap ? trapGrid[pattern] : boomGrid[pattern];
    for (int i = 0; i < 4; ++i) {
        int tick = kicks[i];
        if ((i > 0 && first) || (i == 3 && !pickup && !chorus) || (i == 1 && answer && !chorus)) continue;
        hit(CKick, tick, 36, i == 0 ? 0.98f : i % 2 ? 0.8f : 0.92f, 0.51f);
        if (first || (i == 1 && !trap && !anticipate)) continue;
        auto c = chordAt(harmony, tick * 0.25f);
        int root = registerAt(c.bass, trap ? 27 : 29);
        int up = i == 3 && pickup ? c.fifth : i == 1 && answer ? 7 : 0;
        int pitch = root + up;
        if (pitch > patches()[slots[CBass].patch].hi) pitch -= 12;
        float len = ((i < 3 ? kicks[i + 1] : 16) - tick) * (trap ? 0.246f : 0.192f);
        hit(CBass, tick, pitch, i ? 0.83f : 0.94f, len);
        if (trap && pickup && i == 3) {
            out.notes.back().slide = (float)(root - pitch);
            out.notes.back().slideTime = 0.105f;
        }
    }
    if (trap) {
        hit(CSnare, 8, 39, 0.9f, 0.54f);
        if (pickup || (chorus && anticipate)) hit(CSnare, 14, 38, 0.52f, 0.18f);
    } else {
        for (int t : {4,12}) hit(CSnare, t, 38, 0.93f, 0.59f);
        if (!first && (answer || chorus)) hit(CSnare, anticipate ? 7 : 11, 38, 0.46f, 0.21f);
    }
    for (int i = 0; i < 8; ++i) {
        if (first && i % 2) continue;
        bool roll = trap && ((pickup && i == 7) || (i == 2 + turn && (chorus || answer)));
        if (roll) {
            int count = i == 7 ? 4 : 3;
            for (int j = 0; j < count; ++j)
                note(out, CHats, i * 0.5f + j * 0.5f / count, 0.49f / count, 42, 0.66f + 0.083f * j);
        } else {
            bool open = i == 3 && (pickup || (chorus && anticipate));
            hit(CHats, i * 2, open ? 46 : 42, i % 2 ? 0.67f : 0.77f, open ? 0.41f : 0.17f);
            if (boom && (i == lift || (answer && i == 6))) hit(CHats, 2 * i + 1, 42, 0.49f, 0.12f);
        }
    }
    for (int t : {0, 6 + turn, 11 + (anticipate ? 0 : 2)}) {
        if (t > 9 && (!chorus || trap)) continue;
        if (t && trap && !answer) continue;
        auto c = chordAt(harmony, t * 0.25f);
        auto& p = patches()[slots[CComp].patch];
        auto notes = voiceChord(c, trap ? Voicing::Power : Voicing::Shell, trap ? 2 : 3,
            std::max(p.lo, 48), std::min(p.hi, 69), lastVoicing[CComp]);
        lastVoicing[CComp] = notes;
        float dur = t ? 0.34f : trap ? 1.83f : 0.89f;
        for (int k : notes) hit(CComp, t, k, t ? 0.63f : 0.73f, dur);
    }
    if (boom) {
        // Repeat a short slice, then drop the sample before the fill.
        if (answer && !pickup) {
            auto c = chordAt(harmony, 0.5f);
            for (int k : lastVoicing[CComp]) if (c.has(k)) hit(CComp, 2, k, 0.63f, 0.26f);
        }
        for (auto& n : out.notes) {
            if (n.ch / 2 == CComp && n.beat < 0.01f && answer) n.dur = 0.38f;
            if (n.ch / 2 == CSnare) n.vel *= n.beat < 1.1f ? 0.87f : 0.93f;
        }
        out.autos.push_back({0, CComp, AutoKind::Cut, pickup ? 0.31f : 0.56f, 0.21f});
    }
    if (trap || chorus || answer || first) {
        const auto& p = patches()[slots[CLead].patch];
        // Every track has its own pickup and three-note contour. Keep
        // their rhythm constant until the end of the four-bar answer.
        int upbeat = loop.i(3), landing = 9 + loop.i(4);
        const int times[] = {turn, 3 + upbeat, 7, landing, 14};
        int tone = loop.i(3);
        if (pickup && !first) tone = (tone + 1) % 3;
        for (int j = 0; j < 5; ++j) {
            if ((j == 4 && !pickup) || (j == 2 && !chorus) || (boom && j == 1 && !answer)) continue;
            int tick = times[j];
            auto c = chordAt(harmony, tick * 0.25f);
            int up[] = {c.fifth, c.third, tone == 0 ? 0 : c.fifth, 0, tone == 2 ? c.fifth : c.third};
            int k = registerAt(c.root + up[(j + lift) % 5], std::max(p.lo, 57));
            if (k > p.hi) k -= 12;
            hit(CLead, tick, k, j % 2 ? 0.57f : 0.69f, trap ? 0.47f : 0.36f);
        }
    }
    out.mix.echoSend[CLead] = trap ? 0.21f : pickup ? 0.15f : 0;
    layer[RKick] = layer[RSnare] = layer[RHats] = layer[RComp] = 1;
    layer[RBass] = !first;
}
} // namespace mg
