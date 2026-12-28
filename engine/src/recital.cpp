#include "production.h"

namespace mg {
using production::palette;
using production::progression;
using production::registerAt;

void recitalBook(std::vector<Style>& styles) {
    // One upright, with a rounder low register and the hammers audible
    // above middle C. Keep the same touch through the contrasting strain.
    auto& rag = styles[styleIndex("ragtime")];
    palette(rag, RBass, {{"piano", 1}});
    palette(rag, RComp, {{"piano_bright", 1}});
    palette(rag, RLead, {{"piano_bright", 1}});
    rag.mix[MRev] = .15f;
    rag.mix[MDec] = .84f;
    rag.s8 = rag.s16 = 0;
    rag.leap = .36f;
    // The contrast moves to IV, with a secondary dominant on the return.
    progression(rag, Ionian, {"IV","I7","IV","IV","ii7","II7","V7","I7"}, 'c');
    auto& chamber = styles[styleIndex("classical")];
    palette(chamber, RComp, {{"piano", 5}, {"strings_pizz", 3}, {"strings_spic", 2}});
    palette(chamber, RLead, {{"violin", 3}, {"clarinet", 4}, {"flute", 4}, {"oboe", 3}, {"piano", 2}});
    palette(chamber, RBass, {{"cello", 5}, {"bassoon", 3}});
    chamber.traits[Harmony] = 0.30f;
    chamber.rubato = 0.42f;
    chamber.mix[MRev] = 0.54f;
    progression(chamber, Ionian, {"I","V7/7","I/3","V","I","IV","V7","I"});
    auto& baroque = styles[styleIndex("baroque")];
    palette(baroque, RBass, {{"cello", 6}, {"bassoon", 3}, {"cellos_bass", 1}});
    palette(baroque, RComp, {{"harpsi", 7}, {"pipeorgan", 2}});
    palette(baroque, RLead, {{"violin", 5}, {"oboe", 2}, {"flute", 4}});
    palette(baroque, RArp, {{"strings_spic", 1}});
    baroque.traits[Harmony] = 0.31f;
    baroque.mix[MRev] = 0.48f;
    baroque.mix[MDec] = 1.8f;
    progression(baroque, HarmonicMinor, {"i","iv","bVII","bIII","bVI","iio","V7","i"});
    auto& film = styles[styleIndex("film")];
    palette(film, RComp, {{"horns", 6}, {"brass", 2}});
    palette(film, RLead, {{"strings", 5}, {"violin", 3}, {"cello", 3}, {"horns", 3}, {"oboe", 1}});
    palette(film, RArp, {{"strings_spic", 4}, {"strings_pizz", 1}});
    film.rise = 0.16f;
    film.mix[MRev] = 0.63f;
    film.mix[MDec] = 2.85f;
    progression(film, Aeolian, {"i","i","bVImaj7","bVImaj7","iv","iv","Vsus4","V"});
    auto& minimal = styles[styleIndex("minimal")];
    palette(minimal, RBass, {{"cellos_bass", 4}, {"contrabass", 3}});
    palette(minimal, RComp, {{"marimba", 4}, {"piano", 5}, {"piano_soft", 2}});
    palette(minimal, RArp, {{"harp", 3}, {"marimba", 4}, {"piano", 3}, {"strings_pizz", 2}});
    palette(minimal, RLead, {{"clarinet", 3}, {"flute", 2}, {"cello", 3}, {"strings", 2}});
    minimal.mix[MDly] = 0.07f;
    minimal.mix[MRev] = 0.44f;
    minimal.dens = 0.16f;
    auto& piano = styles[styleIndex("piano")];
    piano.mix[MDly] = 0;
    piano.mix[MRev] = 0.52f;
    piano.mix[MDec] = 2.2f;
    piano.leap = 0.32f;
    progression(piano, Ionian, {"I","I/3","IVmaj7","V7","vi7","IVadd9","V7","I"});
}

// A solo pianist keeps the existing two-hand score. Weight a phrase
// towards its destination and give the right thumb an inner voice on
// longer arrivals. Do not double a held key or reach across the left hand.
static void cantabile(BarOut& out, bool peak, int bar, bool closing, const std::vector<float>& changes) {
    std::vector<NoteOut> inner;
    const bool settle = bar % 4 == 3 || closing;
    for (auto& n : out.notes) {
        float phase = (bar % 4 + n.beat / out.beats) * 0.25f;
        float arch = std::sin(kPi * phase);
        bool treble = n.ch/2 == CLead;
        if (!treble && n.ch/2 != CComp) continue;
        n.vel *= treble ? (0.92f + 0.10f * arch) : (1.f + 0.068f * arch);
        if (!treble && !closing && n.key <= 51 && n.beat == 0) n.vel *= 1.055f;
        if (settle && n.beat > out.beats * 0.67f) n.vel *= 0.91f;
        if (!treble || n.key < 66 || n.dur < 0.70f || (!peak && !settle)) continue;
        if (!inner.empty() && (!peak || n.beat - inner.back().beat < 1.5f)) continue;
        int target = (int)n.key;
        for (int step : {4, 3, 8, 9}) {
            int pitch = target-step;
            if (pitch < 62) continue;
            bool available = false, crossing = false;
            float release = n.beat + std::min(n.dur * 0.82f, 0.85f);
            for (float end : changes) if (end > n.beat) release = std::min(release, end);
            for (const auto& k : out.notes) {
                if (k.beat >= release || k.beat+k.dur <= n.beat) continue;
                if (k.ch/2 == CComp && k.beat <= n.beat && mod((int)k.key-pitch,12) == 0) available = true;
                if (&k != &n && std::abs(k.key-pitch) <= 1) crossing = true;
            }
            if (!available || crossing || release < n.beat + 0.25f) continue;
            NoteOut copy = n;
            copy.key = (float)pitch;
            copy.vel *= 0.73f;
            copy.dur = release - n.beat;
            copy.slide = 0;
            inner.push_back(copy);
            break;
        }
    }
    out.notes.insert(out.notes.end(), inner.begin(), inner.end());
}

void Composer::recital(BarOut& o, int owner) {
    if ((!spec.blend && spec.src[RComp] != owner) || !slots[CComp].on || have.families) return;
    if (std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& id = book()[owner].id;
    const bool classical = id == "classical", baroque = id == "baroque";
    const bool film = id == "film", minimal = id == "minimal", piano = id == "piano";
    if (id == "ragtime" && !spec.blend && metre == 4 && slots[CBass].on &&
        have.rhythm == RhythmAuto && have.swing < 0) {
        const auto& strain = form[sec];
        const char letter = strain.letter;
        if (letter == 'e' && bar + 2 >= strain.bars) return;
        const bool strong = strain.peak >= 0;
        const bool variation = strain.turn > 0 || bar >= 8;
        const bool bridge = letter == 'c';
        const bool end = bar % 4 == 3;
        const auto& harmony = chordsAt(bar);
        // Keep the contour that belongs to this piece. Lean into a note
        // tied across the beat and let it go before the next answer.
        std::erase_if(o.notes, [](const auto& n) { return n.ch/2 != CLead; });
        std::vector<NoteOut> answer;
        bool ornament = variation && bar%2 && !end;
        float previous = 0;
        for (auto& n : o.notes) {
            if (n.key < 63) n.key += 12;
            const float beat = std::floor(n.beat) + 1;
            const bool off = beat - n.beat < .84f;
            const bool tied = off && n.beat + n.dur > beat + .04f;
            if (tied) n.vel *= 1.12f;
            else if (!bridge) n.dur *= off ? .91f : .79f;
            if (ornament && n.beat - previous > .18f && n.key >= 65 && n.dur >= .35f) {
                NoteOut grace = n;
                grace.beat -= .14f;
                grace.key -= 1;
                grace.dur = .10f;
                grace.vel *= .70f;
                answer.push_back(grace);
                ornament = false;
            }
            previous = n.beat + n.dur;
            // Thicken the syncopation on a return, rather than adding a
            // separate countervoice that would require a third hand.
            if (!off || n.dur < .32f || (!strong && !variation)) continue;
            const auto c = chordAt(harmony, n.beat);
            if (!c.has(int(n.key))) continue;
            int k = nearestInMask(int(n.key)-3,c.mask(),-1);
            if (strong && variation && tied && n.key >= 76) k = int(n.key) - 12;
            if (k < 63 || n.key-k > 12) continue;
            NoteOut thumb = n;
            thumb.key = (float)k;
            thumb.dur = std::min(n.dur*.78f, beat-n.beat+.05f);
            thumb.vel *= .74f;
            answer.push_back(thumb);
        }
        o.notes.insert(o.notes.end(),answer.begin(),answer.end());
        // Bass and chord are two positions of the same hand. The fifth
        // alternates with the root unless the harmony itself has moved.
        for (int half=0; half<2; ++half) {
            const float at = half * 2.f;
            const auto c = chordAt(harmony, at);
            const bool alternate = half && harmony.front().second == c;
            const int root = registerAt(alternate ? c.root+c.fifth : c.bass,40);
            const float touch = bridge ? .73f : strong ? .88f : .81f;
            note(o, CBass, at, bridge ? .64f : .49f, root, touch - .05f*half,-3.f);
            // Compact inversions. Avoid an exposed minor ninth with
            // the right hand, even when a chromatic turn crosses it.
            int used = 0;
            const int middle = registerAt(c.root + c.third, 50);
            for (int pitch : {middle,registerAt(c.root + (c.seventh>=0 ? c.seventh : c.fifth),50),
                              registerAt(c.root,50)}) {
                if (std::any_of(o.notes.begin(),o.notes.end(),[&](const auto& n){
                    return n.ch/2 == CLead && n.beat < at + 1.35f && n.beat+n.dur > at + 1.f &&
                           std::abs(n.key-pitch) == 13;
                })) continue;
                note(o, CComp, at+1, bridge ? .41f : end && half ? .24f : .32f,
                     pitch, touch * (used ? .80f : .90f), 1.f);
                ++used;
            }
            if (end && half && bar + 1 < strain.bars && variation) {
                const int next = registerAt(chordsAt(bar+1).front().second.bass,40);
                note(o, CBass, 3.5f,.26f,next == 40 ? next+1 : next-1,.64f);
            }
        }
        return;
    }
    if (!classical && !baroque && !film && !minimal && !piano) return;
    const auto& section = form[sec];
    const char letter = section.letter;
    const bool opening = letter == 'i' || letter == 'k';
    const bool peak = letter == 'b' || letter == 'd';
    const bool closing = letter == 'e' || letter == 'o';
    const bool cadence = bar % 4 == 3;
    const bool last = closing && bar >= section.bars - 2;
    const float growth = (bar + 1.f) / section.bars;
    const int shape = int(combine(pieceSeed, 652) % 4);
    if (piano) {
        std::vector<float> lifts{beats};
        for (auto& [pos, chord] : chordsAt(bar)) lifts.push_back(warp(pos));
        cantabile(o, peak, bar, closing, lifts);
        return;
    }

    auto balance = [&](int part) {
        if (part == CLead) return minimal ? -8.f : film ? -1.5f : classical ? -1.2f : -3.2f;
        if (part == CComp && baroque && slots[CComp].bank == "pipeorgan") return -6.f;
        if (part == CComp && baroque && slots[CComp].bank == "harpsi") return -4.7f;
        if (part == CCounter && baroque) return -5.3f;
        if (part == CComp && classical && slots[CComp].bank == "strings_spic") return -3.8f;
        if (part == CComp && classical && slots[CComp].bank == "strings_pizz") return -4.4f;
        if (part == CComp) return minimal ? 4.5f : classical ? 0.5f : baroque ? -1.25f : -1.5f;
        if (part == CArp) return minimal ? 1.f : film ? 3.5f : -3.f;
        if (part == CPad || part == CCounter) return minimal ? -5.f : -2.5f;
        if (part == CBass) return minimal ? -3.f : baroque ? -5.2f : classical ? -5.1f : -2.f;
        return 0.f;
    };
    // The more lightly articulated continuo leaves the trio below the
    // level matcher's input range, particularly with a solo violin.
    // Restore the ensemble at the input, before automatic gain and the
    // limiter. A guest player in a blend retains the conductor's level.
    const float ensemble = baroque && !spec.blend ? 6.f : 0.f;
    for (auto& s : o.sets) s.gain += balance(s.ch/2) + ensemble;
    for (auto& a : o.autos) if (a.kind == AutoKind::Gain) a.value += balance(a.chan) + ensemble;
    if (last) return;
    const auto& harmony = chordsAt(bar);
    bool active[ChanCount]{};
    for (auto& n : o.notes) {
        int ch = n.ch/2;
        active[ch] = true;
        if (ch == CLead) {
            if (film && n.dur > 0.88f) n.swell = cadence ? -0.29f : 0.43f;
            if (minimal) n.vel *= 0.86f;
            if (classical) n.vel *= cadence ? 1.f - 0.22f * n.beat / beats : 0.91f;
            if ((classical || baroque) && !spec.blend) {
                // Shape the pair of bars as one breath. Give the
                // answer more time on the way down to the cadence.
                float phase = (bar%2 + n.beat / beats)*0.5f;
                n.vel *= 0.84f + 0.17f * std::sin(kPi*phase);
                if (n.beat > 0) n.ms += 10.f*(phase - 0.35f);
                if (n.dur > 0.58f) n.swell = phase < 0.43f ? 0.26f : -0.29f;
            }
            if (baroque && n.dur > 0.24f && n.dur < 0.70f) {
                bool start = std::abs(n.beat - std::round(n.beat)) < 0.01f;
                n.dur *= start ? 0.98f : 0.89f;
                n.vel *= start ? 0.97f : 0.88f;
            }
        }
        if (ch == CPad && film) n.swell = 0.55f;
    }
    // At a cadence a sustained pitch can take a short trill. Split the
    // original gate so the resolution and the following rest stay put.
    if (baroque && cadence && active[CLead]) {
        std::vector<NoteOut> turn;
        for (auto& n : o.notes) {
            if (n.ch/2 != CLead || n.dur < 0.85f || n.beat < beats*0.4f || n.beat+0.55f >= beats) continue;
            int upper = stepInMask((int)n.key, keyMask(material(letter).mode), 1);
            if (upper > patches()[slots[CLead].patch].hi || upper-n.key > 2) continue;
            float len = clampf((float)o.bpm * 0.00155f, 0.11f, 0.18f);
            for (int i = 0; i < 3; ++i) {
                NoteOut grace = n;
                grace.key = i == 1 ? n.key : (float)upper;
                grace.beat += len*i;
                grace.dur = len;
                grace.vel *= i == 0 ? 0.91f : 0.80f;
                grace.slide = 0;
                turn.push_back(grace);
            }
            n.beat += 3*len;
            n.dur -= 3*len;
            break;
        }
        o.notes.insert(o.notes.end(), turn.begin(), turn.end());
    }
    bool pulse = minimal || (film && active[CArp]);
    bool rewrite = active[CComp] || minimal || (baroque && active[CBass]);
    // Keep an instrumental break if the arrangement has no continuo.
    if (!rewrite && !pulse) return;
    std::erase_if(o.notes, [&](const NoteOut& n) {
        int ch = n.ch/2;
        if (ch == CComp && rewrite) return true;
        if (ch == CArp && (pulse || ((classical || baroque) && !spec.blend))) return true;
        if (ch == CBass && (baroque || classical || minimal)) return true;
        if (ch == CPad) {
            if (minimal) return !peak || growth < 0.40f;
            if (classical || baroque) return !spec.blend;
        }
        if (minimal) {
            if (ch == CLead) return opening || (!peak && bar % 4 < 2);
            if (ch == CComp2 || ch == CCounter) return true;
        }
        if (baroque || classical) {
            if (ch == CCounter || ch == CComp2) return classical || !peak || bar % 4 < 2;
            if (ch == CTimp) return !peak || !cadence;
        }
        if (film && !peak) {
            if (ch == CStab || ch == CComp2) return true;
            if (ch == CPerc && !cadence && (opening || growth < 0.48f)) return true;
        }
        return false;
    });

    // Keep the new voicings inside the real range, avoid doubling the
    // soloist at a semitone, and lift each part at the harmony change.
    auto put = [&](int ch, float at, float gate, int key, float vel, float arc = 0.f) {
        if (!slots[ch].on || at >= beats - 0.01f) return;
        auto& p = patches()[slots[ch].patch];
        while (key < p.lo) key += 12;
        while (key > p.hi) key -= 12;
        if (key < p.lo) return;
        float end = std::min(beats, at + gate);
        for (const auto& [pos, chord] : harmony) if (pos > at) end = std::min(end, pos);
        if (end < at+0.02f) return;
        for (const auto& n : o.notes) {
            if (n.ch/2 != CLead || std::abs(n.key-key) != 1) continue;
            if (std::min(warp(end), n.beat+n.dur) - std::max(warp(at), n.beat) > 0.16f) return;
        }
        note(o, ch, at, end-at, (float)key, vel);
        o.notes.back().swell = arc;
    };
    auto tones = [](const Chord& c, int low) {
        std::array<int, 4> shape{};
        int k = low;
        for (int& target : shape) {
            while (!c.has(k)) ++k;
            target = k++;
        }
        return shape;
    };
    float touch = 0.51f + 0.26f * intensity;
    float pulseLen = metre == 6 ? 1.5f : 1.f;
    if (minimal) {
        // Repeat a short cell continuously across the barline. Add one
        // attack every two bars. A second player enters between attacks
        // and keeps the original cycle as the first player expands it.
        constexpr int contour[4][8] = {{0,2,1,3,2,1,2,0}, {1,0,2,1,3,0,2,3},
                                       {0,1,3,2,0,2,1,2}, {2,1,0,1,3,2,1,0}};
        int core = 3 + shape%2;
        int length = std::min(8, core + (bar/2)%5 + (peak ? 1 : 0));
        int count = (int)std::lround(2*beats);
        for (int i = 0; i < count; ++i) {
            int tick = bar * count + i;
            int index = tick % length;
            float at = i*0.5f;
            Chord c = chordAt(harmony, at);
            auto pitches = tones(c, 56);
            float strength = touch * (index == 0 ? 1.08f : index == length-1 ? 0.84f : 0.94f);
            put(CComp, at, 0.46f, pitches[contour[shape][index]], strength);
            if (i == 0 && active[CBass]) put(CBass, at, beats * 0.95f, registerAt(c.bass, 33), touch*0.86f, 0.31f);
            if (!opening && !closing && slots[CArp].on && (peak || bar >= 2)) {
                if (peak || tick % core != 1) {
                    auto upper = tones(c, 66);
                    int turn = (tick+core-1)%core;
                    put(CArp, at+0.25f, 0.35f, upper[contour[shape][turn]], strength*0.83f);
                }
            }
        }
        return;
    }

    for (size_t j = 0; j < harmony.size(); ++j) {
        const auto& [at, chord] = harmony[j];
        float end = j+1 < harmony.size() ? harmony[j+1].first : beats;
        float span = end-at;
        int bass = registerAt(chord.bass, 38);
        auto hand = tones(chord, 51);
        if (classical) {
            bool plucked = slots[CComp].bank == "strings_pizz";
            bool shortBow = slots[CComp].bank == "strings_spic";
            if (active[CBass]) {
                bool change = span >= 3 && !cadence && (bar+shape)%2;
                put(CBass, at, span*(change ? 0.68f : 0.91f), bass, touch*0.88f, cadence ? -0.36f : 0.33f);
                if (change)
                    put(CBass, at+span*0.75f, span*0.21f, registerAt(chord.root+chord.fifth,40), touch*0.69f, -0.22f);
            }
            // A second chamber player picks up a fragment after the
            // theme leaves a rest. Keep the answering line below it.
            if (slots[CCounter].on && !cadence && (bar % 2 || peak) && span >= 2.f) {
                float reply = end-1.f;
                bool free = std::none_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& n) {
                    return n.ch/2 == CLead && n.beat < warp(end) && n.beat+n.dur > warp(reply)+0.08f;
                });
                if (free) {
                    put(CCounter, reply, 0.46f, hand[2], touch*0.94f);
                    put(CCounter, reply+0.5f, 0.43f, hand[1], touch*0.85f);
                }
            }
            if ((plucked || shortBow) && active[CBass] && span >= 2 && active[CLead]) {
                // Let the cello carry the downbeat. Pass each offbeat
                // between viola and violin instead of plucking two full
                // sections in unison under each note of the solo.
                const int start = (shape + bar/2) % 2;
                const float offset = metre == 3 ? 1.f : 0.5f;
                const float step = metre == 6 ? 1.5f : 1.f;
                for (int i = 0; offset + step*i < span; ++i) {
                    float pos = at + offset + step*i;
                    if (i > 0 && cadence && pos >= end - 1.f) break;
                    int voice = (start + i + bar%2) % 2;
                    // Keep the two replies distinct, even in a seventh
                    // chord with a close second between the inner parts.
                    int tone = voice ? (hand[2]-hand[1] > 2 ? 2 : 3) : 1;
                    if (i == 0 && bar%2 == 0) tone = 0;
                    put(CComp, pos, plucked ? 0.57f : 0.40f, hand[tone],
                        touch * (i == 0 ? 0.87f : 0.74f));
                }
            } else if (metre == 3 && (plucked || shape%2)) {
                put(CComp, at, 0.86f, hand[0], touch);
                for (int beat = 1; beat < span; ++beat) {
                    put(CComp, at+beat, 0.38f, hand[1], touch*0.78f);
                    put(CComp, at+beat, 0.38f, hand[2], touch*0.84f);
                }
            } else {
                // A low-high-middle-high broken chord, answered by
                // paired inner voices at the punctuation of the phrase.
                constexpr int pattern[4] = {0,2,1,2};
                for (int i = 0; i*0.5f < span; ++i) {
                    float pos = at+i*0.5f;
                    if (cadence && pos >= beats-1) {
                        if (pos == beats-1) for (int k : {0,1,2}) {
                            if (k == 1 && (plucked || shortBow)) continue;
                            put(CComp, pos, 0.60f, hand[k], touch*0.80f);
                        }
                        break;
                    }
                    int tone = pattern[i%4];
                    if (peak && i%4 == 3 && bar%2 == 0) tone = 3;
                    bool echo = bar%4 == 2 && i >= 4;
                    if (echo && i%4 == 3) continue;
                    if (echo) tone = 2 - i%4;
                    float stress = i%4 == 0 ? 1.f : i%4 == 2 ? 0.89f : 0.78f;
                    put(CComp, pos, plucked ? 0.36f : i%4 == 3 ? 0.41f : 0.52f,
                        hand[tone], touch*stress*(echo ? 0.86f : 1.f));
                }
            }
        } else if (baroque) {
            // The cellist and keyboard player's left hand share one
            // bass, while the right hand moves between compact inversions.
            bool organ = slots[CComp].bank == "pipeorgan";
            const auto scale = chordScale(keyMask(material(letter).mode), chord);
            const int direction = (bar / 2 + shape) % 2 ? 1 : -1;
            int previous = bass;
            for (int i = 0; i*pulseLen < span; ++i) {
                float pos = at+i*pulseLen;
                int low = i == 0 ? bass : registerAt(chord.root + (i%2 ? chord.fifth : std::max(chord.third,0)), 39);
                bool land = cadence && pos >= beats-pulseLen;
                // Walk in the opposite direction to the treble. Join two
                // chord tones by step, with a shorter bow on the weak note.
                if (i > 0 && !land) {
                    int next = stepInMask(previous, chord.mask(), i % 3 ? direction : -direction);
                    if (next >= 38 && next <= 56) low = next;
                }
                bool walk = !land && i % 2 == (shape % 2) && pos + pulseLen < end && !opening;
                if (active[CBass]) {
                    put(CBass, pos, pulseLen * (walk ? 0.48f : i % 2 ? 0.87f : 0.98f), low,
                        touch * (i % 2 ? 0.77f : 0.91f));
                    if (walk) put(CBass, pos + pulseLen * 0.5f, pulseLen * 0.41f,
                        stepInMask(low, scale, (i+1) % 3 ? direction : -direction), touch * 0.76f);
                }
                previous = low;
                if (!active[CBass] || i == 0 || land || (peak && !organ && i%2 == 0 && !walk))
                    put(CComp, pos, pulseLen*(walk ? 0.45f : 0.78f), low, touch*0.75f);
                int inner = i%2 ? 1 : 0;
                bool run = !land && (!active[CLead] || (!walk && (i+shape+bar)%4 == 1));
                // Let the treble carry the strong beat. On alternate
                // statements the harpsichord enters after it, flowing
                // down through the inversion instead of striking a block.
                if (!organ && !land && active[CLead] && i == 0 && (bar+shape)%2 && span >= 2.f) {
                    put(CComp, pos+pulseLen*0.25f, pulseLen*0.45f, hand[2], touch*0.78f);
                    put(CComp, pos+pulseLen*0.5f, pulseLen*0.32f, hand[1], touch*0.73f);
                    put(CComp, pos+pulseLen*0.75f, pulseLen*0.22f, hand[0], touch*0.67f);
                    continue;
                }
                const float spread = (i == 0 || land) ? 0.055f * pulseLen : 0;
                put(CComp, pos + spread, pulseLen*(run ? 0.40f : 0.78f), hand[inner], touch*0.86f);
                if (land || i == 0 || (organ && i%2 == 0 && peak))
                    put(CComp, pos + 2 * spread, organ && !land ? std::min(end-pos-2*spread, pulseLen*1.78f)
                                                            : pulseLen*0.83f, hand[2], touch*0.90f);
                if (organ && run)
                    put(CComp, pos + pulseLen * 0.5f, pulseLen * 0.45f, hand[1-inner], touch*0.74f);
                if (!organ && !land && (run || !active[CLead] || !walk || i%2)) {
                    int high = i == 0 ? 1 : i%2 ? 2 : 3;
                    if (run) put(CComp, pos+pulseLen*0.25f, pulseLen*0.24f, hand[i ? 1-inner : 3], touch*0.76f);
                    put(CComp, pos+pulseLen*0.5f, pulseLen*(run ? 0.22f : 0.42f), hand[high], touch*0.85f);
                    if (run) put(CComp, pos+pulseLen*0.75f, pulseLen*0.21f, hand[inner], touch*0.79f);
                }
            }
        } else if (film) {
            // Low brass answers the tune in the gaps. Wait for the
            // reprise to add the upper octave and heavier string pulse.
            if (active[CComp] && (peak || !opening || growth > 0.5f)) {
                float cue = !peak && active[CLead] && span >= 2 ? at + span * 0.5f : at;
                put(CComp, cue, end-cue, hand[0], touch*0.88f, 0.48f);
                put(CComp, cue, end-cue, hand[2], touch*0.81f, 0.53f);
                if (peak && growth > 0.36f) put(CComp, cue, end-cue, hand[0]+12, touch*0.78f, 0.36f);
            }
            if (active[CArp]) for (int i = 0; i*0.5f < span; ++i) {
                float pos = at + i*0.5f;
                bool stress = std::fmod(pos, pulseLen) < 0.01f;
                if ((opening || (!peak && growth < 0.35f)) && !stress) continue;
                int index = (i + shape + bar/2) % 3;
                put(CArp, pos, 0.31f, hand[index], touch * (stress ? 1.06f : 0.86f));
                if (peak && !stress && growth > 0.42f && pos+0.25f < end)
                    put(CArp, pos+0.25f, 0.19f, hand[0], touch*0.82f);
            }
        }
    }
}
} // namespace mg
