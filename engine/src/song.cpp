#include "production.h"

namespace mg {
using namespace production;

void songBook(std::vector<Style>& styles) {
    auto& boom = styles[styleIndex("hiphop")];
    boom.kits = {{"lofi",5},{"kit_rock",4},{"808",1}};
    palette(boom, RLead, {{"gtr_jazz",3},{"rhodes",3},{"piano_soft",3},{"trumpet_mute",1}});
    palette(boom, RArp, {{"strings_pizz",2},{"piano",3}});
    palette(boom, RComp, {{"rhodes_dark",4},{"piano_soft",3},{"gtr_jazz",2}});
    boom.mix[MRev] = 0.19f;
    boom.mix[MDrive] = 0.46f;
    boom.mix[MBright] = 0.42f;
    boom.mix[MBass] = 1.16f;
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
    palette(pop, RLead, {{"gtr_clean",4},{"piano",4},{"gtr_valve",2},{"rhodes",2}});
    palette(pop, RComp2, {{"gtr_funk",3},{"gtr_clean",3},{"piano_soft",2}});
    palette(pop, RArp, {{"gtr_steel",4},{"piano_bright",3},{"pluck_soft",1}});
    palette(pop, RPad, {{"pad_warm",2},{"strings",3}});
    pop.kits = {{"kit_rock",6},{"909",2},{"electro",1}};
    pop.orn = 0.11f;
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
            if (ch == CSnare || ch == CPerc) n.vel *= chorus ? 0.94f : 0.87f;
            if (ch == CComp && verse && n.dur < 1) n.dur *= 0.85f;
            if (ch == CArp || ch == CComp2) n.vel *= 0.86f;
        }
        // In synth-pop the octave sequence acts as a second hook. It
        // answers the melody in the same place every four bars.
        if (synth && (verse || chorus) && slots[CBass].on) {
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
