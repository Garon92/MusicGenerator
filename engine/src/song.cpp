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
    palette(trap, RPad, {{"pad_dark",5},{"strings_low",1}});
    palette(trap, RArp, {{"gtr_nylon",2},{"saw_pluck",3},{"piano_soft",1}});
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
    palette(pop, RComp, {{"gtr_steel",4},{"piano_soft",2},{"gtr_clean",3}});
    palette(pop, RComp2, {{"gtr_clean",2},{"pluck_soft",3},{"rhodes",2}});
    palette(pop, RArp, {{"piano_soft",3},{"pluck_soft",3}});
    palette(pop, RPad, {{"pad_warm",3},{"strings",2}});
    palette(pop, RBass, {{"bass_flat",4},{"bass_finger",5}});
    pop.kits = {{"electro",2},{"kit_rock",7}};
    pop.orn = 0.07f;
    pop.s16 = 0.08f;
    pop.s8 = 0.f;
    pop.lay = 1;
    pop.progs.clear();
    progression(pop, Ionian, {"I","V","vi","IV"});
    progression(pop, Ionian, {"vi","IV","I","V"});
    progression(pop, Ionian, {"I","iii","IV","V"});
    progression(pop, Ionian, {"IV","I","V","vi"});
    progression(pop, Aeolian, {"i","bVI","bIII","bVII"});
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
    if (id == "popballad" && !spec.blend && have.rhythm == RhythmAuto) {
        const auto& s = form[sec];
        const bool verse = s.letter=='a', chorus = s.peak>=0;
        const bool returnHook = chorus && s.peak>0;
        const bool question = bar%4 < 2;
        const bool opening = (s.letter=='i' && bar < 2) ||
                             (verse && !s.turn && bar < 2);
        // Keep the written hook and piano flourishes. The sustained
        // players wait for the answer in a verse, and breathe before
        // the next phrase. A reprise can sustain through that gap.
        std::erase_if(out.notes, [&](const NoteOut& n) {
            const int ch=n.ch/2;
            if (ch==CPad && (opening || (verse && question && !s.turn))) return true;
            if (opening && (ch==CBass || ch==CComp2 || ch<=CCym)) return true;
            return false;
        });
        for (auto& n : out.notes) {
            const int ch=n.ch/2;
            if (ch==CPad && !returnHook) {
                n.vel *= chorus ? .90f : .76f;
                if (bar%4==3) n.dur=std::min(n.dur,std::max(.08f,3.55f-n.beat));
            }
            if (ch==CBass && (verse || bar%4==3))
                n.dur=std::min(n.dur,bar%4==3 ? 1.62f : 2.45f);
        }
        // A two-note upper answer in the pianist's free hand.
        // Leave an occupied register or a repeated hammer alone.
        if (slots[CComp].on && !question && (verse || chorus) && bar+1<s.bars) {
            const auto& harmony=chordsAt(bar);
            const int top=69 + int(pieceSeed%4);
            for (int j=0;j<2;++j) {
                const float at = (bar%4==3 ? 2.5f : 1.5f) + .5f*j;
                const auto c=chordAt(harmony,at);
                const int pitch=nearestInMask(top+(returnHook ? 4 : 0)+(j ? -2 : 2),c.mask());
                const float t=warp(at);
                if (std::any_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& n) {
                    const int ch=n.ch/2;
                    if (ch!=CComp && ch!=CLead) return false;
                    if (ch==CLead && std::abs(n.beat-t)<.23f) return true;
                    return std::abs(n.key-pitch)<2.f && n.beat<t+.41f && n.beat+n.dur>t;
                })) continue;
                note(out,CComp,at,j ? .69f : .37f,pitch,j ? .50f : .57f,7.f);
            }
        }
        // Ease the low end out of the piano. Bring forward the
        // sound of the pick and brush without doubling the bass.
        out.mix.lowDb -= 1.4f;
        out.mix.presenceDb += 1.8f;
        out.mix.airDb += 1.1f;
        return;
    }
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
            if (synth && ch == CComp && verse && n.dur < 1) n.dur *= 0.85f;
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
            const bool finalAnswer = answer && (section.peak > 0.55f || bar % 8 >= 6);
            int count = pickup ? 3 : bar % 2 ? 4 : 5;
            const int motion[] = {0, turn == 0 ? variation : 0, variation * (turn == 2 ? 3 : 2),
                                  variation, answer ? -2 * variation : 0};
            for (int j = 0; j < count; ++j) {
                int t = rhythm[j];
                if (finalAnswer && j == 1 && t + 1 < rhythm[2]) ++t;
                auto c = chordAt(harmony, t * 0.25f);
                int pitch = stepInMask(anchor, chordScale(scale, c),
                    (bar % 2 ? -1 : 1) * motion[j]);
                // Save the resolution for the fourth bar. The high point
                // returns later with a longer, stepwise descent into it.
                if (pickup && j == count-1)
                    pitch = nearestInMask(anchor - (finalAnswer ? 4 : 2), c.mask());
                if (j == 0 || j == count - 1) pitch = nearestInMask(pitch, c.mask());
                else if (j == 2 && !c.has(pitch))
                    pitch = stepInMask(anchor, c.mask(), pitch > anchor ? 1 : -1);
                while (pitch > p.hi) pitch -= 12;
                while (pitch < p.lo) pitch += 12;
                int next = j + 1 == count ? (pickup ? 13 : 16) : rhythm[j + 1];
                float gate = (next - t) * 0.25f - (j + 1 == count ? 0.15f : 0.028f);
                float v = j == 0 ? 0.82f : j == 2 ? 0.88f : j == count - 1 ? 0.76f : 0.68f;
                if (pickup && j == count-1) {
                    gate += finalAnswer ? 0.47f : 0.22f;
                    v = finalAnswer ? 0.81f : 0.76f;
                }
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
                for (int t : {1,3}) {
                    bool clap = chorus && t == 3 && !pickup && slots[CSnare].bank.starts_with("syn:");
                    note(out, CSnare, t, 0.38f, clap ? 39 : 38,
                         (clap ? 0.70f : chorus ? 0.77f : 0.68f) - (t == 1 && !answer ? 0.048f : 0),
                         chorus ? 0 : 7);
                }
            }
            const auto& p = patches()[slots[CComp].patch];
            constexpr int backing[][3] = {{0,6,12},{0,7,10},{0,6,10},{0,3,8}};
            // Sustain the chord through a skipped strum. Re-articulate the
            // upper voices at the offbeat while a common lower note rings.
            int strums = exposed ? 1 : chorus && !pickup ? 3 : 2;
            std::vector<int> attacks(backing[pattern], backing[pattern] + strums);
            for (const auto& change : harmony) {
                int tick = int(std::round(4 * change.first));
                if (tick > 0 && tick < 16) attacks.push_back(tick);
            }
            std::sort(attacks.begin(), attacks.end());
            attacks.erase(std::unique(attacks.begin(), attacks.end()), attacks.end());
            for (size_t i = 0; i < attacks.size(); ++i) {
                int t = attacks[i];
                auto c = chordAt(harmony, t * 0.25f);
                auto keys = voiceChord(c, Voicing::Triad, 3, std::max(p.lo, 48), std::min(p.hi, 65), lastVoicing[CComp]);
                lastVoicing[CComp] = keys;
                int next = i + 1 < attacks.size() ? attacks[i + 1] : 16;
                for (int k : keys) {
                    if (k == keys.front() && i && t % 4) {
                        auto last = std::find_if(out.notes.rbegin(), out.notes.rend(), [&](auto& n) {
                            return n.ch / 2 == CComp && n.key == k;
                        });
                        if (last != out.notes.rend() && last->beat + last->dur >= t * 0.25f - 0.12f) {
                            last->dur = next * 0.25f - last->beat - 0.055f;
                            continue;
                        }
                    }
                    float space = next == 16 && pickup ? 0.27f : t % 4 && chorus ? 0.10f : 0.048f;
                    note(out, CComp, t * 0.25f, std::max(0.16f, (next - t) * 0.25f - space),
                         k, !t ? 0.69f : t % 4 ? 0.54f : 0.63f);
                }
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
        // Give the verse a sustained bass note. The answer anticipates
        // the backbeat with the kick, then walks into the next phrase.
        if (!synth && !spec.pianoPop && (verse || chorus || l == 'p') && slots[CBass].on &&
            have.rhythm != HalfTime && spec.src[RBass] == owner && !(section.openingHook && bar < 4)) {
            std::erase_if(out.notes, [](const auto& n){ return n.ch / 2 == CBass; });
            const auto& p = patches()[slots[CBass].patch];
            std::vector<int> line{0};
            if (chorus || answer) line.push_back(anticipate ? 6 : 7);
            if (!anticipate || !answer || chorus) line.push_back(8);
            if (chorus || pickup) line.push_back(10 + turn);
            if (pickup && !turn) line.push_back(14);
            for (auto& [pos, chord] : harmony) {
                if (pos > 0 && pos < 4) line.push_back(int(std::round(pos * 4)));
            }
            std::sort(line.begin(), line.end());
            line.erase(std::unique(line.begin(), line.end()), line.end());
            for (size_t i = 0; i < line.size(); ++i) {
                int t = line[i], next = i + 1 == line.size() ? 16 : line[i+1];
                auto c = chordAt(harmony, t*0.25f);
                int key = registerAt(c.bass, std::max(p.lo, 31));
                if (t >= 10 && answer) key = registerAt(c.root + (t == 14 ? std::max(0,c.third) : c.fifth), key);
                if (key > p.hi) key -= 12;
                note(out, CBass, t*0.25f, (next-t)*(t%8 ? 0.222f : 0.24f), key,
                     t == 0 ? 0.86f : t == 8 ? 0.78f : 0.67f);
            }
            layer[RBass] = 1;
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
    // Keep a recognisable start across the verse, hook and stripped
    // middle eight. Only the answering rhythm and landing change.
    const auto& soloist = patches()[slots[CLead].patch];
    auto motif = [&](bool stripped) {
        Rng phrase = loop;
        const int upbeat = phrase.i(3), landing = 9 + phrase.i(4);
        const int contour = phrase.i(3);
        const bool returning = (section.turn + bar / 4) % 2;
        const bool push = answer && (returning || pickup);
        const int times[] = {turn, 3 + upbeat, 7, landing - (push ? 1 : 0), 14};
        const int low = std::max(soloist.lo, trap ? 54 : 55);
        const int centre = std::min(low + 5 + lift, soloist.hi - 3);
        int previous = centre;
        for (int j = 0; j < 5; ++j) {
            if (stripped && (j == 2 || (j == 1 && !answer) || (j == 0 && !answer))) continue;
            if ((j == 4 && !pickup) || (j == 2 && !chorus) || (boom && j == 1 && !answer)) continue;
            const int tick = times[j];
            const auto c = chordAt(harmony, tick * 0.25f);
            const int third = c.third >= 0 ? c.third : 0;
            const int degrees[] = {c.fifth, third, contour == 0 ? 0 : c.fifth, 0,
                                   contour == 2 ? c.fifth : third};
            int degree = degrees[(j + lift) % 5];
            if (j == 3 && answer) degree = pickup ? c.fifth : third;
            if (j == 4) degree = returning ? third : 0;
            int key = nearestInMask(j ? previous : centre, 1u << mod(c.root + degree, 12));
            if (j == 2 && chorus && (answer || key == previous)) {
                // Lift the last statement of the hook by one chord tone.
                key = stepInMask(previous, c.mask(), previous > centre + 3 ? -1 : 1);
            }
            if (key < low) key += 12;
            if (key > std::min(soloist.hi, low + 14)) key -= 12;
            if (key < soloist.lo || key > soloist.hi) continue;
            previous = key;
            float length = j == 3 && !pickup ? (trap ? 0.83f : 0.75f) :
                           j == 1 || j == 4 ? 0.4f : 0.57f;
            if (j < 4) length = std::min(length, 0.25f * (times[j + 1] - tick) - 0.03f);
            float velocity = j == 0 ? 0.69f : j == 1 ? 0.51f : j == 4 ? 0.54f : 0.62f;
            note(out, CLead, tick * 0.25f, length, key, velocity * (stripped ? 0.87f : 1.f));
        }
        layer[RLead] = 1;
    };
    if ((trap || boom) && (l == 'k' || l == 'c') && have.rhythm != HalfTime) {
        // Strip down to the record and a broken version of the beat.
        // Keep the 808 answers and the half-time clap in the same pocket
        // as the verse, including during a long instrumental middle eight.
        const bool back = bar * 2 >= section.bars;
        const bool breath = bar + 1 == section.bars;
        std::erase_if(out.notes, [&](const NoteOut& n) {
            int ch = n.ch / 2;
            return ch <= CBass || ch == CRiser || ch == CCounter || ch == CComp2 ||
                   ch == CArp || ch == CStab || (ch == CPad && bar % 4) ||
                   (ch == CComp && n.beat > (answer ? 2.1f : 0.9f)) ||
                   (ch == CLead && (n.beat >= 3 || (!answer && n.beat < 0.5f)));
        });
        // A sample cut can leave several bars of nothing but the kit.
        // Let the response from the main loop sound in the gaps.
        if (!breath && (answer || back) && std::none_of(out.notes.begin(), out.notes.end(),
                [](const NoteOut& n) { return n.ch / 2 == CLead; }))
            motif(true);
        else for (auto& n : out.notes) if (n.ch / 2 == CLead) n.vel *= 0.84f;
        auto beat = [&](int part, float at, int key, float v, float gate) {
            if (slots[part].on && (!breath || at < 2.6f)) note(out, part, at, gate, key, v);
        };
        if (!breath && (bar % 2 == 0 || back)) beat(CKick, 0, 36, 0.89f, 0.46f);
        if (answer || back) beat(CKick, trap ? 2.75f : 2.5f, 36, 0.77f, 0.38f);
        if (trap) beat(CSnare, 2, slots[CSnare].bank.starts_with("syn:") ? 39 : 38, 0.79f, 0.4f);
        else for (int t : {1,3}) beat(CSnare, t, 38, t == 1 ? 0.74f : 0.81f, 0.36f);
        for (int i = 0; i < 8; ++i) {
            if (!back && (i + turn) % 4 == 0) continue;
            bool roll = trap && i == (pickup ? 4 : 2 + turn) && (answer || back);
            int count = roll ? (pickup ? 4 : 3) : 1;
            for (int j = 0; j < count; ++j)
                beat(CHats, i * 0.5f + j * 0.5f / count, 42,
                     roll ? 0.57f + 0.068f*j : i%2 ? 0.58f : 0.73f, 0.19f / count);
        }
        if (bar%2 || back) {
            auto c = chordAt(harmony, 0);
            const auto& p = patches()[slots[CBass].patch];
            int root = registerAt(c.bass, std::max(p.lo, trap ? 27 : 29));
            beat(CBass, 0, root, 0.83f, trap ? 1.78f : 0.89f);
            if (answer && !breath) {
                int next = registerAt(chordAt(harmony, 2.5f).bass, std::max(p.lo, trap ? 27 : 29));
                beat(CBass, trap ? 2.75f : 2.5f, next, 0.85f, trap ? 1.1f : 0.7f);
                if (trap) {
                    out.notes.back().slide = pickup ? 12.f : 7.f;
                    out.notes.back().slideTime = 0.098f;
                }
            }
        }
        return;
    }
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
        // If a kick is omitted, its bass release disappears too.
        int next = i + 1;
        if (next == 1 && ((answer && !chorus) || (!trap && !anticipate))) ++next;
        if (next == 3 && !pickup && !chorus) ++next;
        float len = ((next < 4 ? kicks[next] : 16) - tick) * (trap ? 0.246f : 0.192f);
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
    if (trap || chorus || answer || first) motif(false);
    out.mix.echoSend[CLead] = trap ? 0.21f : pickup ? 0.15f : 0;
    layer[RKick] = layer[RSnare] = layer[RHats] = layer[RComp] = 1;
    layer[RBass] = !first;
}
} // namespace mg
