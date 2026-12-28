#include "production.h"

namespace mg {

using production::palette;
using production::progression;
using production::registerAt;

void guitarBook(std::vector<Style>& styles) {
    auto style = [&](const char* id) -> Style& { return styles[styleIndex(id)]; };
    auto& rock = style("rock");
    palette(rock, RComp, {{"gtr_crunch", 6}, {"gtr_heavy", 3}});
    palette(rock, RComp2, {{"gtr_clean", 5}, {"organ", 2}});
    palette(rock, RLead, {{"gtr_valve", 5}, {"gtr_lead", 3}});
    progression(rock, Mixolydian, {"I", "bVII", "IV", "I"});
    auto& indie = style("indie");
    palette(indie, RComp, {{"gtr_clean", 6}, {"gtr_echo", 3}});
    palette(indie, RComp2, {{"gtr_crunch", 4}, {"gtr_steel", 3}});
    palette(indie, RArp, {{"gtr_echo", 4}, {"gtr_clean", 2}});
    palette(indie, RLead, {{"gtr_clean", 4}, {"gtr_valve", 4}, {"gtr_echo", 3}});
    progression(indie, Ionian, {"Iadd9", "IVmaj7", "vi7", "IVadd9"});
    auto& metal = style("metal");
    // The amp is already double tracked. Excessive side gain makes a
    // dense pair collapse behind the centred kick on a small speaker.
    metal.mix[MWide] = 0.39f;
    metal.mix[MKick] = 0.98f;
    palette(metal, RBass, {{"bass_pick", 6}, {"bass_finger", 3}});
    palette(metal, RComp, {{"gtr_heavy", 5}, {"gtr_dist", 3}});
    palette(metal, RComp2, {{"gtr_dist", 3}, {"gtr_heavy", 7}, {"gtr_crunch", 1}});
    palette(metal, RArp, {{"gtr_valve", 1}});
    palette(metal, RLead, {{"gtr_lead", 5}, {"gtr_valve", 4}});
    progression(metal, Phrygian, {"i5", "i5", "bII5", "bVII5", "i5", "iv5", "bVI5", "bII5"});
    auto& punk = style("punk");
    palette(punk, RComp, {{"gtr_crunch", 3}, {"gtr_dist", 4}});
    palette(punk, RLead, {{"gtr_valve", 6}, {"gtr_clean", 2}});
    palette(punk, RComp2, {{"gtr_crunch", 1}});
    punk.dens = 0.39f;
    auto& post = style("postrock");
    palette(post, RComp, {{"gtr_echo", 5}, {"gtr_clean", 2}});
    palette(post, RArp, {{"gtr_echo", 1}});
    palette(post, RLead, {{"gtr_echo", 5}, {"gtr_valve", 2}, {"cello", 1}});
    palette(post, RPad, {{"strings", 3}, {"gtr_echo", 2}});
    post.mix[MDly] = 0.72f;
    post.dens = 0.26f;
    auto& blues = style("blues");
    palette(blues, RComp, {{"gtr_crunch", 3}, {"gtr_clean", 4}});
    palette(blues, RLead, {{"gtr_valve", 6}, {"harmonica", 3}, {"gtr_twang", 2}});
    palette(blues, RBass, {{"bass_flat", 5}, {"bass_upright", 3}});
    progression(blues, Blues, {"I7", "I7", "I7", "I7", "IV7", "IV7", "I7", "I7", "V7", "IV7", "I7", "V7"});
    auto& country = style("country");
    palette(country, RComp, {{"gtr_steel", 1}});
    palette(country, RLead, {{"gtr_twang", 5}, {"violin", 4}, {"banjo", 1}});
    palette(country, RComp2, {{"banjo", 4}, {"gtr_clean", 2}});
    palette(country, RBass, {{"bass_upright", 4}, {"bass_flat", 3}});
    auto& folk = style("folk");
    palette(folk, RLead, {{"gtr_steel", 4}, {"gtr_nylon", 6}, {"harmonica", 1}, {"violin", 2}});
    palette(folk, RArp, {{"gtr_nylon", 3}, {"harp", 1}});
    palette(folk, RComp2, {{"gtr_nylon", 2}, {"gtr_steel", 2}});
    auto& celtic = style("celtic");
    palette(celtic, RComp, {{"gtr_steel", 4}, {"gtr_nylon", 1}});
    palette(celtic, RLead, {{"violin", 5}, {"flute", 4}, {"accordion", 1}});
    palette(celtic, RBass, {{"bass_upright", 1}});
    celtic.metres = {{6, 6}, {4, 4}};
    celtic.dens = 0.72f;
    celtic.leap = 0.25f;
}

namespace {
// Search the neck for an upper triad the player can hold above a bass
// string. Open strings can ring outside the four frets under the hand.
std::array<int, 3> treble(const Chord& chord, int low, int target) {
    int score = -10000;
    std::array<int, 3> result{};
    const int open[] = {40, 45, 50, 55, 59, 64};
    for (int s = 1; s <= 3; ++s) for (int pos = 1; pos <= 12; ++pos) {
        bool thumb = false;
        for (int j = 0; j < s; ++j)
            if (low == open[j] || (low - open[j] >= pos && low - open[j] < pos+4)) thumb = true;
        std::array<int, 3> keys{};
        int merit = (thumb ? 32 : 0) - pos;
        int seen = 0, last = low;
        for (int j = 0; j < 3; ++j) {
            int best = -1000;
            for (int fret : {0, pos, pos+1, pos+2, pos+3}) {
                int k = open[s+j] + fret;
                if (k <= last || k > 76 || !chord.has(k)) continue;
                int interval = mod(k - chord.root, 12);
                int value = ((seen >> interval) & 1 ? -9 : 8) - std::abs(k - (target+4*j));
                if (interval == chord.third || interval == chord.ninth - 12) value += 5;
                if (value > best) { best = value; keys[j] = k; }
            }
            if (!keys[j]) break;
            last = keys[j];
            seen |= 1 << mod(last - chord.root, 12);
            merit += best;
        }
        if (keys[2] && merit > score) { score = merit; result = keys; }
    }
    if (!result[2]) {
        int k = nearestInMask(std::max(low+3, target), chord.mask(), 1);
        for (auto& x : result) { x = k; k = stepInMask(k, chord.mask(), 1); }
    }
    return result;
}

// D = open power chord, p = palm on a fifth, m = low string only,
// f = answer on the fifth. The final beat of a phrase turns the riff.
std::string_view riff(bool metal, bool punk, bool peak, int shape, int bar) {
    if (punk) {
        if (bar % 4 == 3) return peak ? "D-D-D-D-D---D-D-" : "D-p-p-p-D---..D-";
        return peak ? "D-D-D-D-D-D-D-D-" : shape ? "D-p-p-D-p-p-D-p-" : "D-p-p-p-D-p-p-p-";
    }
    if (metal) {
        if (bar % 4 == 3) return "D--.mmD-mmD-D-..";
        if (peak) return bar % 2 ? "D---m.mmD---D-D-" : "D---D-D-D---m.mm";
        constexpr std::string_view gallops[] = {"D-mmD-mmD---m.mm", "D..mm.m.D-mmD-..", "D-mmm.D-mmD-m.mm",
            "D---mmD-f-m.D-mm", "D.mmD.mmD.mmD-f-", "D--mmm..D--mmmD-"};
        constexpr std::string_view answers[] = {"D-mmD-..m.mmD-f-", "D-f-mmD---m.D-..", "D.D.mmD-f-mmf-..",
            "Dm..mmD---m.f-D-", "D-m.m.D-m.D-mmD-", "D---m.mmD-f-D-mm"};
        return bar % 2 ? answers[shape / 6] : gallops[shape % 6];
    }
    if (bar % 4 == 3) return "D---..D-D--.f-D-";
    if (peak) return bar % 2 ? "D---D-D-D---..D-" : "D---..D-D---D-D-";
    constexpr std::string_view roots[] = {"D---m.m.D--.f-m-", "D--.D-f-m.m.D---", "D-m-m.f-D---..D-"};
    return bar % 2 ? "D---..f-D--.m.D-" : roots[shape];
}
} // namespace

void Composer::guitars(BarOut& o, int owner) {
    if (spec.src[RComp] != owner || !slots[CComp].on) return;
    if (std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& style = book()[owner];
    const auto& id = style.id;
    const bool metal = id == "metal", punk = id == "punk", rock = id == "rock";
    const bool loud = metal || punk || rock;
    const bool indie = id == "indie", post = id == "postrock", blues = id == "blues";
    const bool country = id == "country", folk = id == "folk", celtic = id == "celtic";
    if (!loud && !indie && !post && !blues && !country && !folk && !celtic) return;
    const auto& guitar = patches()[slots[CComp].patch];
    if (std::string_view(guitar.fam) != "guitar") return;

    const auto& section = form[sec];
    const char letter = section.letter;
    const bool peak = letter == 'b' || letter == 'd';
    const bool opening = letter == 'i' || letter == 'k';
    const bool ending = letter == 'e' && bar >= section.bars - 2;
    const bool solo = letter == 's';
    const int shape = int(combine(pieceSeed, 4971) % (metal ? 36 : 3));
    const float growth = (bar + 1.f) / section.bars;

    // Balance the amp against the kit. Gain automation is absolute dB
    // and must receive the same adjustment as initial channel setup.
    auto level = [&](int part) {
        if (metal && part == CComp) return 8.2f;
        if (metal && part == CComp2) return 6.3f;
        if (metal && part == CBass) return 1.9f;
        if (metal && part == CKick) return -2.f;
        if (part == CComp) return loud ? 3.8f : country ? 3.5f : folk ? 2.5f : 3.2f;
        if (part == CLead) return rock || punk || celtic ? -2.2f : -3.2f;
        if (part == CComp2 && post) return 3.f;
        if (part == CCounter || part == CPad) return -3.5f;
        if (part == CBass) return loud ? -1.3f : folk || celtic ? -2.f : 0.f;
        if (part == CSnare || part == CKick) return folk ? -4.f : country ? -1.f : 0.f;
        return 0.f;
    };
    for (auto& setup : o.sets) setup.gain += level(setup.ch / 2);
    for (auto& a : o.autos) if (a.kind == AutoKind::Gain) a.value += level(a.chan);
    if (ending) return;

    bool present[ChanCount]{};
    for (auto& n : o.notes) {
        int chan = n.ch / 2;
        present[chan] = true;
        if (chan == CLead) {
            // Reserve the upper frets for high points and instrumental breaks.
            const auto& lead = patches()[slots[chan].patch];
            bool strings = std::string_view(lead.fam) == "guitar";
            if (strings && !solo && !peak && n.key > 78 && n.key-12 >= lead.lo) n.key -= 12;
            if (post) n.swell = n.dur > 0.75f ? 0.58f : 0.f;
            if (loud && !peak && !solo) n.vel *= bar % 4 < 2 ? 0.98f : 0.87f;
            if (strings && (blues || country) && !n.slide && n.dur > 0.74f && n.beat > 0.3f) {
                n.slide = blues ? -0.83f : -0.49f;
                n.slideTime = blues ? 0.146f : 0.065f;
            }
            if (celtic) {
                float subdivision = metre == 6 ? 1.5f : 1.f;
                n.vel *= std::fmod(n.beat, subdivision) < 0.03f ? 1.08f : 0.91f;
            }
        }
        if (chan == CPad && post) n.swell = 0.58f;
        if (folk && (chan == CPerc || chan == CSnare)) n.vel *= 0.73f;
    }
    if (!present[CComp]) return;

    const auto& changes = chordsAt(bar);
    const bool bass = (loud || country) && present[CBass] && spec.src[RBass] == owner;
    const bool pedal = metal && present[CKick] && spec.src[RKick] == owner && metre == 4;
    const bool answer = !peak && !solo && bar % 4 == 2;
    const bool crest = post && peak && (growth > 0.42f || section.turn);
    const bool wall = crest && slots[CComp2].on && patches()[slots[CComp2].patch].amp > 0;
    const bool roll = country && slots[CArp].on && !present[CArp] &&
                      std::string_view(patches()[slots[CArp].patch].id) == "banjo" &&
                      (bar % 4 == 3 || (peak && bar % 4 == 2));
    std::erase_if(o.notes, [&](const NoteOut& n) {
        int ch = n.ch / 2;
        if (ch == CComp || (bass && ch == CBass) || (pedal && ch == CKick)) return true;
        if (ch == CComp2 && (metal || punk || wall || (post && !peak && letter != 'p'))) return true;
        if (ch == CArp && (metal || (post && opening))) return true;
        if (ch == CPad && (punk || metal || (celtic && !peak))) return true;
        if (ch == CLead && loud && !solo && !peak && !section.openingHook && bar % 4 == 3)
            return n.beat >= beats * 0.5f;
        return false;
    });

    const float stop = (rock && metre == 4 && bar % 8 == 7 && changes.size() == 1 &&
                        std::strchr("abs", letter)) ? 3.5f : beats;
    auto play = [&](int channel, float at, float dur, int pitch, float vel, float mute = 0.f) {
        if (at >= stop || !slots[channel].on) return;
        float end = std::min(stop, at+dur);
        for (const auto& change : changes) if (change.first > at) end = std::min(end, change.first);
        if (end-at < 0.02f) return;
        if (channel == CComp || channel == CComp2 || channel == CArp) {
            const auto& instrument = patches()[slots[channel].patch];
            if (pitch < instrument.lo || pitch > instrument.hi) return;
            // Cut off an upper string if the melody is about to pass a
            // semitone away. Leave the low anchor of the chord in place.
            if (pitch >= 53) for (const auto& n : o.notes) {
                if (n.ch / 2 != CLead || std::abs(n.key-pitch) != 1) continue;
                if (std::min(warp(end), n.beat+n.dur) - std::max(warp(at), n.beat) > 0.16f) return;
            }
        }
        note(o, channel, at, end-at, (float)pitch, vel);
        o.notes.back().mute = mute;
    };
    auto low = [&](float at, float dur, int pc, float vel) {
        if (!bass) return;
        int key = registerAt(pc, patches()[slots[CBass].patch].lo);
        play(CBass, at, dur, key, vel);
        lastBass = key;
    };

    float force = 0.57f + 0.31f * intensity;
    if (loud) {
        auto phrase = riff(metal, punk, peak, shape, bar);
        // A second player answers the low riff in the open space on a
        // turnaround. Some bands leave it to the drums and solo guitar.
        bool second = metal && !opening && slots[CComp2].on && patches()[slots[CComp2].patch].amp > 0;
        bool harmony = second && !solo && bar % 2 &&
                       (shape % 3 == 0 || (bar % 4 == 3 && shape % 3 == 1));
        if (harmony) {
            for (int j = 0; j < 3; ++j) {
                float at = beats - 1.5f + j * 0.5f;
                auto chord = chordAt(changes, at);
                int high = registerAt(chord.root, 50);
                int pitch = (j == (shape%2 ? 0 : 1)) ? high + chord.fifth - 12 : high;
                play(CComp2, at, j == 2 ? 0.38f : 0.27f, pitch, force + 0.05f);
            }
        }
        int steps = (int)std::lround(4 * stop);
        for (int i = 0; i < steps; ++i) {
            float at = i * 0.25f;
            auto hit = [&](int tick) {
                if (metre == 6 && tick == 6) return 'D';
                return phrase[tick % 16];
            };
            char stroke = hit(i);
            if (stroke == '-' || stroke == '.') continue;
            bool mute = stroke == 'm' || stroke == 'p';
            bool accent = i % (metre == 6 ? 6 : 8) == 0;
            int width = 1;
            while (i+width < steps && hit(i+width) == '-') ++width;
            float length = width * 0.25f * (mute ? (metal ? 0.91f : 0.83f) : 0.95f);
            Chord c = chordAt(changes, at);
            int k = registerAt(c.root, guitar.lo);
            float strength = force + (accent ? 0.13f : mute ? -0.035f : 0.035f);
            float damping = !mute ? 0.f : metal ? 0.65f : punk ? 0.34f : 0.56f;
            if (stroke == 'f') {
                play(CComp, at, length, k+c.fifth, force);
            } else {
                play(CComp, at, length, k, strength, damping);
                if (stroke != 'm' || (metal && (i%4 == 0 || (i%4 == 3 && answer))))
                    play(CComp, at, length, k+c.fifth, strength*0.94f, damping);
                if (!mute && (peak || accent)) play(CComp, at, length, k+12, strength*0.81f);
            }
            int pc = stroke == 'f' ? c.root+c.fifth : c.bass;
            low(at, metal && mute ? width * 0.24f : length, pc, force * (accent ? 1.10f : 0.92f));
            // Hold the lower string through a pair of short downstrokes
            // on the other amp. Keep the written holes in the riff.
            if (second && (!harmony || at < beats - 1.5f) && stroke != 'f' && (i%2 == 0 || !mute)) {
                bool pair = mute && i+1 < steps && hit(i+1) == 'm';
                int lo = patches()[slots[CComp2].patch].lo;
                play(CComp2, at, pair ? 0.46f : length, registerAt(c.root, lo), strength * 0.94f, mute ? 0.28f : 0);
            }
            if (pedal && (stroke != 'f' || answer))
                play(CKick, at, 0.18f, 36, accent ? 0.94f : mute ? 0.75f : 0.84f);
        }
        return;
    }

    // One register for the thumb and a movable shape for the upper
    // strings. Release a string when the left hand changes position.
    float unit = metre == 6 ? 1.5f : 1.f;
    if (wall) {
        // Bring in the second amp only as the clean tremolo crests.
        // A held fifth leaves the fast attacks audible above it.
        for (auto& [at, chord] : changes) {
            int k = registerAt(chord.root, patches()[slots[CComp2].patch].lo);
            play(CComp2, at, beats-at, k, force);
            play(CComp2, at, beats-at, k+chord.fifth, force*0.92f);
        }
    }
    for (int i = 0; i * 0.5f < beats; ++i) {
        float at = 0.5f * i;
        Chord c = chordAt(changes, at);
        int root = registerAt(c.bass, guitar.lo);
        int fifth = registerAt(c.root+c.fifth, guitar.lo+3);
        auto top = treble(c, root, indie || post ? 57 : 53);
        auto brush = [&](float gate, float strength) {
            for (int k : top) play(CComp, at, gate, k, strength);
        };
        bool down = std::fmod(at, unit) < 0.01f;
        bool alternate = metre == 6 ? at >= 1.5f : at >= 2.f;
        if (blues) {
            // Shuffle across a stationary bass string, moving the upper
            // finger between a fifth and sixth on the major changes.
            int reach = c.fifth;
            if (c.dominant() && (i / 2) % 2 && !solo) reach = 9;
            if (c.minor() && c.seventh == 10 && (i / 2) % 2 && !solo) reach = 10;
            if (solo && (i % 4 == 1 || i % 4 == 2)) continue;
            float gate = down ? 0.45f : 0.33f;
            float accent = down ? force : force * 0.81f;
            play(CComp, at, gate, root, accent, down ? 0.f : 0.28f);
            play(CComp, at, gate, root+reach, accent, down ? 0.f : 0.28f);
        } else if (country) {
            bool boom = metre == 6 ? down : down && (at == 0 || (metre != 3 && at == 2) || at == 4);
            if (boom) {
                int k = alternate ? fifth : root;
                play(CComp, at, 0.66f, k, force);
                low(at, 0.78f, k, force+0.07f);
            } else if (down || (metre == 6 && i%3 == 2)) brush(0.35f, force+0.03f);
            else if (i%4 == 3 && (peak || (bar+shape)%2 == 0)) brush(0.21f, force*0.78f);
            if (roll && at >= 1.f) {
                constexpr int fingers[] = {0, 2, 1, 0, 1, 2};
                for (int j = 0; j < 2; ++j) {
                    int k = top[fingers[(i*2+j)%6]];
                    play(CArp, at+j*0.25f, 0.42f, k, force*(j ? 0.80f : 0.91f));
                }
            }
        } else if (folk) {
            if (down) {
                int k = metre == 6 ? (alternate ? fifth : root) : (i%4 == 0 ? root : fifth);
                play(CComp, at, unit*0.87f, k, force*0.95f);
                if ((i == 0 && !opening) || peak) play(CComp, at, 0.84f, top[2], force);
            } else {
                int j = (i/2 + shape + (answer ? 1 : 0)) % 3;
                play(CComp, at, 0.94f, top[j], force * (j == 2 ? 1.f : 0.83f));
                if (peak && i % 4 == 3) play(CComp, at, 0.43f, top[(j+1)%3], force*0.79f);
            }
        } else if (celtic) {
            // Jig in two groups of three, or the bouncing duple of a reel.
            if (down) {
                play(CComp, at, 0.84f, alternate ? fifth : root, force);
                if (peak || i%4 == 0) play(CComp, at, 0.62f, top[1], force*0.86f);
            } else if (metre == 6 && i%3 == 1) {
                play(CComp, at, 0.46f, top[0], force*0.68f);
            } else brush(0.34f, force*0.89f);
        } else if (indie) {
            constexpr int pattern[][8] = {{0,2,1,2,0,1,2,1}, {1,2,0,2,1,0,2,0}, {0,1,2,0,2,1,2,1}};
            int index = pattern[shape][i%8];
            if (peak && (i == 0 || i == 3 || i == 6)) brush(0.82f, force);
            else if (!peak || down) play(CComp, at, 0.86f, top[index], force*(down ? 0.92f : 1.03f));
        } else if (post) {
            int j = (i/2 + shape + (bar/2)%2) % 3;
            if (crest) {
                int high = top[1+(i/4)%2];
                play(CComp, at, 0.23f, high, force*0.92f);
                play(CComp, at+0.25f, 0.22f, high, force*0.76f);
            } else if (down || (!opening && growth > 0.5f)) {
                play(CComp, at, 1.75f, top[j], force*(0.78f+growth*0.21f));
            }
        }
    }
}
} // namespace mg
