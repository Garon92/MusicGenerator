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
    palette(rock, RLead, {{"gtr_valve", 6}, {"gtr_lead", 2}});
    progression(rock, Mixolydian, {"I", "bVII", "IV", "I"});
    auto& indie = style("indie");
    palette(indie, RComp, {{"gtr_clean", 7}, {"gtr_echo", 2}});
    palette(indie, RComp2, {{"gtr_crunch", 5}, {"gtr_clean", 2}});
    palette(indie, RArp, {{"gtr_echo", 4}, {"gtr_clean", 2}});
    palette(indie, RLead, {{"gtr_clean", 3}, {"gtr_echo", 5}});
    indie.mix[MDly] = 0.19f;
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
    // Let the pick and the fretting hand shape the solo. At full drive
    // even the quietest pull-off hits the same ceiling as the first note.
    palette(metal, RLead, {{"gtr_valve", 8}, {"gtr_lead", 2}});
    progression(metal, Phrygian, {"i5", "i5", "bII5", "bVII5", "i5", "iv5", "bVI5", "bII5"});
    auto& punk = style("punk");
    punk.bpm = 189;
    punk.bpmLo = 174;
    punk.bpmHi = 200;
    palette(punk, RComp, {{"gtr_dist", 5}, {"gtr_crunch", 2}, {"gtr_heavy", 1}});
    punk.mix[MWide] = 0.56f;
    palette(punk, RLead, {{"gtr_valve", 5}, {"gtr_lead", 3}});
    palette(punk, RComp2, {{"gtr_crunch", 1}});
    punk.dens = 0.39f;
    // The rhythm player never fills in the third over a moving fifth.
    // The second half of a line changes grip twice as fast, giving the
    // bassist a destination even when the lead sits on one repeated note.
    punk.progs.clear();
    auto punches = [&](Mode mode, char part, const char* a, const char* b,
                       const char* c, const char* d, const char* turn) {
        progression(punk, mode, {a, b, c, d}, part);
        punk.progs.back().bars.back().push_back(parseRoman(turn));
    };
    punches(Mixolydian, 'a', "I5", "bVII5", "I5", "IV5", "bVII5");
    punches(Mixolydian, 'a', "I5", "IV5", "bVII5", "I5", "IV5");
    punches(Ionian, 'a', "I5", "IV5", "I5", "IV5", "V5");
    punches(Aeolian, 'a', "i5", "bIII5", "iv5", "bVI5", "bVII5");
    punches(Mixolydian, 'b', "IV5", "I5", "bVII5", "IV5", "I5");
    punches(Ionian, 'b', "IV5", "V5", "I5", "V5", "IV5");
    punches(Aeolian, 'b', "bVI5", "bVII5", "i5", "bIII5", "bVII5");
    punches(Mixolydian, 'c', "bVII5", "IV5", "bVII5", "IV5", "V5");
    punches(Ionian, 'c', "vi5", "IV5", "I5", "IV5", "V5");
    punches(Aeolian, 'c', "iv5", "i5", "bVI5", "iv5", "bVII5");
    auto& post = style("postrock");
    palette(post, RComp, {{"gtr_echo", 1}});
    palette(post, RComp2, {{"gtr_crunch", 3}, {"gtr_dist", 4}});
    palette(post, RBass, {{"bass_finger", 5}, {"bass_pick", 3}, {"bass_flat", 2}});
    palette(post, RArp, {{"gtr_echo", 1}});
    palette(post, RLead, {{"gtr_valve", 4}, {"gtr_echo", 1}});
    // Slow harmonic turns leave a common high string over the bass change.
    post.progs.clear();
    progression(post, Dorian, {"i7", "i7", "IVadd9", "IVadd9", "i7", "i7", "bVIIsus2", "bVII"});
    progression(post, Aeolian, {"iadd9", "iadd9", "bVImaj7", "bVImaj7", "iv7", "iv7", "bVIIsus4", "bVII"});
    progression(post, Lydian, {"Iadd9", "Iadd9", "II", "II", "Imaj7", "Imaj7", "Vsus4", "V"});
    progression(post, Ionian, {"IVmaj7", "IVmaj7", "Iadd9", "Iadd9", "IVmaj7", "IVmaj7", "vi7", "vi7"});
    progression(post, Aeolian, {"bVImaj7", "bVImaj7", "iadd9", "iadd9", "bVII", "bVII", "iv7", "iv7"}, 'b');
    progression(post, Mixolydian, {"Iadd9", "Iadd9", "bVIIadd9", "bVIIadd9", "IV", "IV", "Isus4", "I"}, 'b');
    palette(post, RPad, {{"strings", 4}, {"pad_warm", 1}});
    post.mix[MDly] = 0.78f;
    post.mix[MDec] = 4.8f;
    post.dens = 0.26f;
    auto& blues = style("blues");
    palette(blues, RComp, {{"gtr_crunch", 6}, {"gtr_clean", 1}});
    palette(blues, RLead, {{"gtr_valve", 6}, {"harmonica", 4}, {"gtr_twang", 2}});
    palette(blues, RBass, {{"bass_flat", 5}, {"bass_upright", 3}, {"bass_finger", 2}});
    progression(blues, Blues, {"I7", "I7", "I7", "I7", "IV7", "IV7", "I7", "I7", "V7", "IV7", "I7", "V7"});
    auto& country = style("country");
    palette(country, RComp, {{"gtr_steel", 1}});
    palette(country, RLead, {{"gtr_twang", 6}, {"violin", 3}, {"gtr_steel", 2}});
    palette(country, RComp2, {{"gtr_twang", 1}});
    country.sig[RComp2] = 0.76f;
    palette(country, RBass, {{"bass_upright", 4}, {"bass_flat", 3}, {"bass_finger", 2}});
    country.kits = {{"kit_brush", 5}, {"kit_rock", 1}};
    country.bpm = 122;
    country.bpmHi = 146;
    country.s8 = 0.06f;
    auto& folk = style("folk");
    palette(folk, RComp, {{"gtr_nylon", 5}, {"gtr_steel", 3}});
    palette(folk, RLead, {{"gtr_nylon", 4}, {"harmonica", 2}, {"violin", 2}, {"gtr_steel", 1}});
    palette(folk, RArp, {{"gtr_nylon", 3}, {"harp", 1}});
    palette(folk, RComp2, {{"gtr_nylon", 2}, {"gtr_steel", 2}});
    auto& celtic = style("celtic");
    palette(celtic, RComp, {{"gtr_steel", 4}, {"gtr_nylon", 1}});
    palette(celtic, RLead, {{"violin", 5}, {"flute", 5}});
    palette(celtic, RBass, {{"bass_upright", 1}});
    celtic.metres = {{6, 7}, {4, 3}};
    celtic.bpm = 132;
    celtic.bpmHi = 151;
    celtic.bpmLo = 114;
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

// The written melody supplies the accented notes. Connect them with
// fingers of the same hand, in threes for a jig, pairs for a reel.
// A cut takes time from the repeated note and never moves the next beat.
template<class ChordAt, class Play>
void dance(const std::vector<NoteOut>& tune, ChordAt chord, Play play, uint16_t scale,
           int bar, int metre, int shape, bool peak, float strength) {
    const bool jig = metre == 6;
    const int groups = jig ? 2 : 4;
    const float unit = jig ? 1.5f : 1.f;
    int last = 0;
    for (int j = 0; j < groups; ++j) {
        float at = j * unit;
        auto source = std::min_element(tune.begin(), tune.end(), [=](auto& a, auto& b) {
            return std::abs(a.beat-at) < std::abs(b.beat-at);
        });
        auto c = chord(at);
        const uint16_t local = chordScale(scale, c);
        int centre = peak ? 77 : 73;
        int k = registerAt((int)source->key, centre-6);
        if (last && std::abs(k-last) > 7) k += k > last ? -12 : 12;
        int anchor = nearestInMask(std::clamp(k, 67, 83), j % 2 && !jig ? local : c.mask());
        int dir = (shape + j + bar%2) % 2 ? -1 : 1;
        if (anchor < 70 || anchor > 80) dir = anchor < 70 ? 1 : -1;
        bool cadence = j == groups-1 && bar%4 == 3;
        bool breath = j == groups-1 && bar%4 == 1;
        bool cut = !cadence && (anchor == last || (bar + 2*j + shape) % 5 == 0);
        float start = at;
        if (cut) {
            play(at, 0.102f, stepInMask(anchor, local, 1), strength*0.77f);
            start += 0.11f;
        }
        bool stress = jig || !(j%2);
        float weight = strength * (stress ? (j ? 1.01f : 1.07f) : 0.93f);
        if (cadence) {
            play(start, unit*0.74f, anchor, weight);
            break;
        }
        // Sometimes leave a long first note in the group. In the answer,
        // either turn back to the anchor or step on through the scale.
        bool longFirst = jig && ((bar + shape + j) % 4 == 1 || breath);
        play(start, at + (longFirst ? 0.96f : 0.48f) - start, anchor, weight);
        last = stepInMask(anchor, local, dir);
        if (breath) break;
        if (!longFirst) play(at+0.5f, 0.45f, last, strength*(jig ? 0.8f : 0.87f));
        if (jig) {
            if (!longFirst) last = (shape+j+bar/2)%3 ? stepInMask(last, local, dir) : anchor;
            play(at+1.f, 0.42f, last, strength*0.90f);
        }
    }
}

// D = open power chord, p = palm on a fifth, m = low string only,
// f = answer on the fifth. The final beat of a phrase turns the riff.
std::string_view riff(bool metal, bool punk, bool peak, int shape, int bar) {
    if (punk) {
        // Open the left hand for the chant. Keep the piece's original
        // accent pattern under the downstrokes in all later verses.
        constexpr std::string_view calls[] = {"D-p-p-p-D-p-p-p-", "D-p-p-D-p-p-D-p-", "D-D-p-p-D---p-p-"};
        constexpr std::string_view replies[] = {"D-p-p-p-D-D-p-D-", "D-p-p-D-p-p-D-D-", "D-D-p-p-D-D-D-p-"};
        constexpr std::string_view chants[] = {"D-D-D-D-D-D-p-D-", "D-D-p-D-D-D-D-D-", "D---D-D-D-D-p-D-"};
        if (bar % 4 == 3) return peak ? "D-D-D-D-D---D-D-" : "D-p-p-p-D---..D-";
        if (peak) return chants[shape];
        return bar%2 ? replies[shape] : calls[shape];
    }
    if (metal) {
        if (bar % 4 == 3) return bar % 8 == 7 ? "D-mmD-mmD-..D..." : "D--.mmD-mmD-D-..";
        if (peak) return bar % 2 ? "D---m.mmD-mmD-mm" : "D-mmD-mmD-mmm.mm";
        constexpr std::string_view gallops[] = {"D-mmD-mmD---m.mm", "D..mm.m.D-mmD-..", "D-mmm.D-mmD-m.mm",
            "D---mmD-f-m.D-mm", "D.mmD.mmD.mmD-f-", "D--mmm..D--mmmD-"};
        constexpr std::string_view answers[] = {"D-mmD-..m.mmD-f-", "D-f-mmD---m.D-..", "D.D.mmD-f-mmf-..",
            "Dm..mmD---m.f-D-", "D-m.m.D-m.D-mmD-", "D---m.mmD-f-D-mm"};
        return bar % 2 ? answers[shape / 6] : gallops[shape % 6];
    }
    if (bar % 4 == 3) return shape ? "D---..D-D--.f-D-" : "D-D-..f-D---m.D-";
    if (peak) return bar % 2 ? "D---D-D-D---..D-" : "D---..D-D---D-D-";
    constexpr std::string_view roots[] = {"D---m.m.D--.f-m-", "D--.D-f-m.m.D---", "D-m-m.f-D---..D-"};
    constexpr std::string_view answers[] = {"D---..f-D--.m.D-", "D--.D-f-m.D-..f-", "D-m-m.f-D--.D-f-"};
    return bar % 2 ? answers[shape] : roots[shape];
}

// Keep the opening of a riff intact. On its return the player can
// stretch across the snare, leave a hole or anticipate the next chord.
std::string_view response(bool metal, bool punk, int variant) {
    constexpr std::string_view gallop[] = {"D--.m.mm", "mmD-f-D-", "D-mm....", "D---..mm"};
    constexpr std::string_view eighths[] = {"D-p-p-D-", "D---p-D-", "D-p-D-..", "p-p-D-D-"};
    constexpr std::string_view backbeat[] = {"D----.f-", "D-m.f-D-", "D---..m.", "f-D---.."};
    return (metal ? gallop : punk ? eighths : backbeat)[variant];
}

// Connect a leap into a sustained solo note with one quick change of
// finger. Take the time from the previous note, never from a written
// rest or from the landing. The melody has already been swung.
void leadIn(BarOut& o, uint16_t scale) {
    const float beatMs = 60000.f / float(o.bpm);
    NoteOut* previous = nullptr;
    for (auto& n : o.notes) {
        if (n.ch/2 != CLead) continue;
        auto* from = previous;
        previous = &n;
        if (!from || n.dur*beatMs < 260.f || from->dur*beatMs < 190.f) continue;
        const int leap = int(n.key - from->key);
        const float span = n.beat - from->beat;
        if (std::abs(leap) < 3 || std::abs(leap) > 5 || span*beatMs < 200.f ||
            std::abs(span-from->dur)*beatMs > 50.f) continue;
        const int fret = stepInMask(int(n.key), scale, leap > 0 ? -1 : 1);
        if ((fret-from->key)*leap <= 0 || std::abs(fret-from->key) > 3) continue;
        const float time = std::min(span * 0.32f, 92.f / beatMs);
        NoteOut grace = n;
        grace.beat -= time;
        grace.dur = time;
        grace.key = float(fret);
        grace.vel *= 0.81f;
        grace.slide = grace.swell = grace.scatter = 0;
        grace.legato = 0.64f;
        from->dur = span-time;
        o.notes.push_back(grace);
        return;
    }
}
} // namespace

void Composer::guitars(BarOut& o, int owner) {
    if (std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    // The guest soloist keeps the blues melody over the country rhythm
    // section. In a blend only the owner's pass reaches the lead channel.
    if (spec.blend && spec.src[RComp] == styleIndex("country") && owner == styleIndex("blues") &&
        spec.src[RLead] == owner && slots[CLead].on) {
        const auto& lead = patches()[slots[CLead].patch];
        for (auto& n : o.notes) if (n.ch/2 == CLead) {
            if (n.key > 74 && n.key-12 >= lead.lo) n.key -= 12;
            n.vel *= std::string_view(lead.id) == "harmonica" ? 0.79f : 0.89f;
        }
    }
    if (spec.src[RComp] != owner || !slots[CComp].on) return;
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
    // Keep the response recognisable across sections. Advance the turn
    // every four bars, including the first time a section comes back.
    const int turn = bar/4 + section.turn + (peak ? 1 : 0);
    const int variant = (int(combine(pieceSeed, 0x7461696c) % 4) + turn) % 4;
    const float growth = (bar + 1.f) / section.bars;

    // Balance the amp against the kit. Gain automation is absolute dB
    // and must receive the same adjustment as initial channel setup.
    auto level = [&](int part) {
        if (metal && part == CComp) return 6.8f;
        if (metal && part == CComp2) return 3.8f;
        if (metal && part == CBass) return -4.4f;
        if ((metal || punk) && part == CKick) return punk ? -1.2f : -1.7f;
        if ((metal || punk) && part == CSnare) return punk ? 2.8f : 2.5f;
        if (punk && part == CComp) return slots[CComp].patch == patchIndex("gtr_crunch") ? 2.5f : 3.7f;
        if (punk && part == CComp2) return -3.4f;
        if (punk && part == CBass) return -3.1f;
        if (punk && part == CLead) return -2.8f;
        if (punk && (part == CHats || part == CCym)) return -0.4f;
        if (post && part == CSnare) return -3.4f;
        if (part == CComp) return loud ? 4.1f : celtic ? -0.5f : post ? 3.6f : blues ? 2.4f : country ? 1.4f : 3.1f;
        if (part == CLead) return celtic ? 0.f : blues ? -3.4f : country ? -2.5f : rock ? -2.2f : -3.2f;
        if (part == CComp2 && post) return 6.f;
        if (part == CComp2 && indie) return 2.5f;
        if (part == CComp2 || part == CArp) return celtic || folk || post ? -4.f : country ? -0.5f : -2.f;
        if (part == CCounter || part == CPad) return post || folk ? -5.7f : -3.5f;
        if (part == CBass) return celtic ? -4.5f : folk ? -3.8f : country || post ? -2.f : -1.3f;
        if (part == CSnare) return folk ? -7.f : country ? -5.2f : blues ? -2.6f : 0.f;
        if (part == CKick) return folk ? -6.f : country ? -3.6f : post || blues ? -1.6f : 0.f;
        if (part == CHats || part == CCym) return metal || country || indie ? -2.6f : -1.f;
        if (part == CPerc) return country || folk || celtic ? -4.f : -1.5f;
        return 0.f;
    };
    for (auto& setup : o.sets) setup.gain += level(setup.ch / 2);
    for (auto& a : o.autos) if (a.kind == AutoKind::Gain) a.value += level(a.chan);
    if (ending) return;

    bool present[ChanCount]{};
    std::vector<NoteOut> tune;
    const bool ownLead = spec.src[RLead] == owner && slots[CLead].on && !have.families;
    const bool dancing = celtic && ownLead && (metre == 4 || metre == 6);
    for (auto& n : o.notes) {
        int chan = n.ch / 2;
        present[chan] = true;
        if (chan == CLead && ownLead) {
            // Reserve the upper frets for high points and instrumental breaks.
            const auto& lead = patches()[slots[chan].patch];
            bool strings = std::string_view(lead.fam) == "guitar";
            if (blues && !strings) {
                if (n.key > 74 && n.key-12 >= lead.lo) n.key -= 12;
                n.vel *= 0.86f;
                if (n.dur > 0.65f && n.beat > 0.2f) {
                    n.slide = -0.72f;
                    n.slideTime = 0.19f;
                }
            }
            if (folk && !strings) n.vel *= 0.89f;
            if (strings && !loud && !blues && !solo && !peak && n.key > 78 && n.key-12 >= lead.lo) n.key -= 12;
            if (post) {
                n.swell = n.dur > 0.75f ? 0.92f : 0.46f;
                n.slide = 0;
            }
            if (indie) n.slide = 0;
            if (loud && !peak && !solo) n.vel *= bar % 4 < 2 ? 0.98f : 0.87f;
            if (dancing) tune.push_back(n);
        }
        if (chan == CPad && post) n.swell = 0.58f;
        if (folk && chan <= CPerc) n.vel *= chan == CKick ? 0.79f : 0.69f;
        if (country && chan == CKick) n.vel *= 0.86f;
        // The verse keeps the kick and snare accents. Ease the lighter
        // strokes between them, opening the hats towards the chorus.
        if (indie && !peak && chan <= CPerc && n.vel < 0.67f && n.beat != std::floor(n.beat))
            n.vel *= letter == 'p' ? 0.86f + 0.14f*growth : 0.91f;
        if (chan == CSnare && rock && n.key == 38) {
            bool lift = n.beat > beats * 0.6f;
            n.vel *= lift ? (bar%2 ? 1.f : 0.94f) : (peak ? 0.94f : 0.87f);
        }
    }
    if (!present[CComp]) return;

    const auto& changes = chordsAt(bar);
    const bool bass = (loud || country || blues || celtic || indie || post) &&
                      present[CBass] && spec.src[RBass] == owner;
    const bool pedal = metal && present[CKick] && spec.src[RKick] == owner && metre == 4;
    const bool straightPunk = punk && !spec.blend && !have.families && metre == 4 &&
                              have.rhythm == RhythmAuto && (peak || letter == 'a' || letter == 'c');
    const bool answer = !peak && !solo && bar % 4 == 2;
    // Slow the hands against the double pedal. Leave the last bar for
    // the drummer's fill and honour explicit rhythm settings.
    const bool half = pedal && !spec.blend && !opening && present[CSnare] &&
                      have.rhythm == RhythmAuto && bar%4 != 3 &&
                      (letter == 'c' || (letter == 'a' && bar%8 < 4));
    const bool roll = country && slots[CArp].on && spec.src[RArp] == owner &&
                      std::string_view(patches()[slots[CArp].patch].id) == "banjo" &&
                      (present[CArp] || bar%4 == 1 || (peak && bar%4 == 2));
    const bool train = country && metre == 4 && present[CSnare] && spec.src[RSnare] == owner &&
                       !opening && bar%8 != 7 && have.rhythm == RhythmAuto;
    const bool fill = ownLead && present[CLead] && metre == 4 && !opening &&
                      ((country && bar%4 == 3) || (blues && bar%2 == 1));
    const float replyAt = blues && bar%4 == 3 ? 1.5f : 2.f;
    std::erase_if(o.notes, [&](const NoteOut& n) {
        int ch = n.ch / 2;
        if (post && ownLead && (ch == CLead || ch == CCounter)) return true;
        if (ch == CComp || (bass && ch == CBass) || (pedal && ch == CKick)) return true;
        if (ch == CSnare && (train || half)) return true;
        if (half && ch == CHats && n.beat == 2 && present[CCym]) return true;
        if (ch == CComp2 && (metal || punk || post || indie || country ||
                            (celtic && !peak) || (folk && (!peak || present[CLead])))) return true;
        if (ch == CArp && (metal || country || indie || post ||
                          (celtic && present[CLead]) || (folk && present[CLead]))) return true;
        if (ch == CPad && (punk || metal || indie || (celtic && !peak))) return true;
        if (ch == CLead && (dancing || (fill && n.beat >= warp(replyAt)))) return true;
        if (ch == CCounter && (dancing || (fill && n.beat >= warp(replyAt)))) return true;
        if (ch == CPerc && (country || folk) && n.key == 54 && bar%4 != 3) return true;
        if (ch == CKick && indie && have.rhythm == RhythmAuto && metre == 4 && bar%4 != 3 &&
            (n.beat == 1.f || n.beat == 3.f)) return true;
        if (ch == CLead && loud && !solo && !peak && !section.openingHook && bar % 4 == 3)
            return n.beat >= beats * 0.5f;
        return false;
    });

    const float stop = (rock && metre == 4 && bar % 8 == 7 && changes.size() == 1 &&
                        std::strchr("abs", letter)) ? 3.5f : beats;
    auto play = [&](int channel, float at, float dur, int pitch, float vel, float mute = 0.f) -> NoteOut* {
        if (at >= stop || !slots[channel].on) return nullptr;
        float end = std::min(stop, at+dur);
        for (const auto& change : changes) if (change.first > at) end = std::min(end, change.first);
        if (end-at < 0.02f) return nullptr;
        if (channel >= CBass) {
            const auto& instrument = patches()[slots[channel].patch];
            if (pitch < instrument.lo || pitch > instrument.hi) return nullptr;
        }
        if (channel == CComp || channel == CComp2 || channel == CArp) {
            // Cut off an upper string if the melody is about to pass a
            // semitone away. Leave the low anchor of the chord in place.
            if (pitch >= 53) for (const auto& n : o.notes) {
                if (n.ch / 2 != CLead || std::abs(n.key-pitch) != 1) continue;
                if (std::min(warp(end), n.beat+n.dur) - std::max(warp(at), n.beat) > 0.16f) return nullptr;
            }
        }
        note(o, channel, at, end-at, (float)pitch, vel);
        o.notes.back().mute = mute;
        return &o.notes.back();
    };
    auto low = [&](float at, float dur, int pc, float vel) {
        if (!bass) return;
        int key = registerAt(pc, patches()[slots[CBass].patch].lo);
        play(CBass, at, dur, key, vel);
        lastBass = key;
    };

    const float force = 0.57f + 0.31f * intensity;
    if (half) play(CSnare, 2.f, 0.38f, 38, force+0.12f);
    const auto scale = keyMask(material(letter).mode);
    auto harmony = [&](float at) { return chordAt(changes, at); };
    if (!tune.empty()) {
        dance(tune, harmony, [&](float at, float dur, int pitch, float vel) {
            play(CLead, at, dur, pitch, vel);
        }, scale, bar, metre, shape + (bar%4 >= 2 ? variant : 0), peak, force);
    }
    if (train) {
        // A light return of the stick between accents. The foot marks
        // one and three and the other hand can still play the hi-hat.
        for (int i = 0; i < 8; ++i) {
            float at = i*0.5f;
            bool accent = i%4 == 2;
            if (!accent && (i == 0 || (i == 4 && !peak) || (i+bar+shape)%5 == 0)) continue;
            bool crash = std::any_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& n) {
                return n.ch/2 == CCym && std::abs(n.beat-warp(at)) < 0.001f;
            });
            if (!crash) play(CSnare, at, 0.21f, 38, force * (accent ? (i == 6 ? 0.93f : 0.86f) : 0.47f));
        }
    }
    // A pick-up on the fifth and a bent third against the acoustic
    // stroke. Look for an actual breath in the melody, including a
    // guest's line, so the two players can trade the front of the band.
    bool twang = country && slots[CComp2].on && spec.src[RComp2] == owner &&
                 slots[CComp2].patch == patchIndex("gtr_twang");
    if (twang && !fill && !opening && (bar%2 || (!present[CLead] && !roll))) {
        for (float at = beats-1.5f; at >= 0.5f; at -= 1.f) {
            const auto c = harmony(at);
            if (c.third < 0 || !(harmony(at+1.f) == c)) continue;
            int third = registerAt(c.root+c.third, 59);
            bool rise = (bar/2+shape+variant)%2;
            bool space = true;
            for (const auto& n : o.notes) {
                if ((n.ch/2 != CLead && n.ch/2 != CCounter) ||
                    n.beat >= warp(at+1.4f) || n.beat+n.dur <= warp(at)+0.13f) continue;
                // A long chord tone can ring above the answer. Avoid
                // doubling the melody with the pick or the bend.
                if (n.beat > warp(at)-0.25f || !c.has((int)n.key) || n.key == third) {
                    space = false;
                    break;
                }
                rise = n.key > third;
            }
            if (!space) continue;
            play(CComp2, at, 0.44f, third+(rise ? -c.third : c.fifth-c.third), force*0.84f);
            if (auto* n = play(CComp2, at+0.5f, 0.96f, third, force*0.98f)) {
                n->slide = c.third == 4 ? -1.86f : -0.91f;
                n->slideTime = 0.19f;
            }
            break;
        }
    }
    if (fill) {
        // Keep the start of the singer's line. Answer in its register
        // and aim for a chord tone under the next bar.
        int from = 67;
        for (auto& n : o.notes) if (n.ch/2 == CLead) {
            n.dur = std::min(n.dur, warp(replyAt) - n.beat);
            from = (int)n.key;
        }
        const auto next = chordsAfter().front().second;
        const auto& p = patches()[slots[CLead].patch];
        const bool strings = std::string_view(p.fam) == "guitar";
        const auto c = harmony(replyAt);
        const uint16_t tones = blues && have.mode < 0 && !spec.blend ? scaleMask(tonic, Blues) : chordScale(scale, c);
        const uint16_t common = next.mask() & tones;
        int target = nearestInMask(std::clamp(from, 62, 71), common ? common : c.mask());
        int direction = (shape + bar/2 + section.turn)%2 ? 1 : -1;
        if (target > 68 || target < 64) direction = target > 68 ? -1 : 1;
        const int steps = (int)((beats-replyAt)*2);
        const bool hold = (bar/2 + variant)%3 == 1;
        for (int j = 0; j < steps; ++j) {
            float at = replyAt + j*0.5f;
            int distance = steps-1-j;
            if (hold && distance == 1) continue;
            if (blues && !solo && !distance && bar%4 == 1) continue;
            int move = distance;
            if (distance == 3 && (shape+bar/4)%2) move = 1;
            if (distance == 4) move = shape == 0 ? 2 : 0;
            int pitch = stepInMask(target, tones, move*direction);
            if (country && distance == 1 && shape != 1) pitch = target + direction;
            if (pitch < p.lo || pitch > p.hi) pitch += pitch < p.lo ? 12 : -12;
            float gate = hold && distance == 2 ? 0.95f :
                         distance == 1 && blues && !solo && bar%4 == 1 ? 0.82f : distance ? 0.48f : 0.41f;
            float vel = force*(distance%2 ? 0.85f : distance == 2 ? 1.04f : 0.95f);
            if (auto* n = play(CLead, at, gate, pitch, !strings && blues ? vel*0.86f : vel)) {
                if (distance == 2 && (blues || strings)) {
                    n->slide = blues ? -1.25f : -0.85f;
                    n->slideTime = strings ? (blues ? 0.23f : 0.095f) : 0.16f;
                }
            }
            if (twang && distance != 1) {
                int lower = stepInMask(pitch, tones, -2);
                if (auto* n = play(CComp2, at, gate, lower, vel*0.86f)) {
                    if (distance == 2 && !strings) {
                        n->slide = -1.64f;
                        n->slideTime = 0.17f;
                    }
                }
            }
        }
    }
    if (loud) {
        if ((metal || rock) && ownLead && (solo || (answer && !section.openingHook)) &&
            std::string_view(patches()[slots[CLead].patch].fam) == "guitar")
            leadIn(o, scale);
        if (straightPunk && ownLead && present[CLead]) {
            // The guitar takes the place of a shouted line. Follow
            // the written contour in a narrow register around the first
            // chord tone. Pick short syllables and leave room for a breath.
            const int centre = peak ? 69 : 64;
            const int anchor = nearestInMask(centre, changes.front().second.mask());
            int first = -1;
            for (auto& n : o.notes) if (n.ch/2 == CLead) {
                if (first < 0) first = (int)n.key;
                Chord here = chordAt(changes,n.beat);
                bool stress = n.beat == 0 || n.beat == 2;
                int motion = (int)std::lround((n.key-first)*.52f);
                int pitch = anchor + std::clamp(motion,-4,4);
                n.key = nearestInMask(pitch, stress ? here.mask() : chordScale(scale,here));
                bool release = peak && bar%4==2 && n.beat>=1.5f;
                n.dur = std::min(n.dur, release ? 1.48f : peak && n.beat >= 2 ? .91f : .63f);
                n.slide = 0;
            }
        }
        if (straightPunk && !section.openingHook && bar+1<section.bars &&
            present[CKick] && present[CSnare] && bar%8<6 && (peak || letter=='a')) {
            // The drummer doubles the returning pick in the gap before
            // the backbeat. Avoid a four-on-the-floor kick under the chant.
            // Leave the last two bars to the original fast snare and fill.
            std::erase_if(o.notes, [](const auto& n){ return n.ch/2==CKick; });
            play(CKick,0,.32f,36,.94f);
            play(CKick,2,.32f,36,.88f);
            const bool early = (shape+bar)%2;
            if (peak || early)
                play(CKick,early ? 1.5f : 2.5f,.28f,36,.83f);
            if (peak && slots[CHats].on) {
                // Step from the hats to a wash of open eighths or an
                // insistent ride. One stick still plays the backbeat.
                std::erase_if(o.notes, [](const auto& n){ return n.ch/2==CHats; });
                const bool ride = (section.turn + shape)%2;
                for (int i=0; i<8; ++i) {
                    if (i==0 && present[CCym]) continue;
                    const bool accent = i%2 == 0;
                    if (ride && !accent && i!=7) continue;
                    const int cymbal = ride ? 51 : accent ? 46 : 42;
                    play(CHats, .5f*i, accent ? .61f : .34f, cymbal, accent ? .79f : .49f);
                }
            }
        }
        const bool choke = straightPunk && bar%8==7 && (peak || letter=='a');
        auto phrase = riff(metal, punk, peak, shape, bar);
        auto tail = response(metal, punk, variant);
        if (straightPunk && peak && bar%4==0)
            phrase = shape == 2 ? "D---D-D-D---D-D-" : "D-----D-D-D-p-D-";
        if (straightPunk && letter == 'c' && bar < section.bars/2)
            phrase = bar%2 ? "D---..D-D---..D-" : "D-----..D-----..";
        const bool vary = bar%4 == 2 || (bar%4 == 1 && turn%2) || (bar%8 == 7 && variant == 2);
        // A second player answers the low riff in the open space on a
        // turnaround. Some bands leave it to the drums and solo guitar.
        bool second = metal && !opening && slots[CComp2].on && spec.src[RComp2] == owner &&
                      patches()[slots[CComp2].patch].amp > 0;
        bool harmony = second && !solo && bar % 2 &&
                       (shape % 3 == 0 || (bar % 4 == 3 && shape % 3 == 1));
        if (harmony) {
            for (int j = 0; j < 3; ++j) {
                float at = beats - 1.5f + j * 0.5f;
                auto chord = chordAt(changes, at);
                int high = registerAt(chord.root, 50);
                int pitch = (j == (shape%2 ? 0 : 1)) ? high + chord.fifth - 12 : high;
                play(CComp2, at, j == 2 ? 0.46f : 0.31f, pitch, force * (j == 1 ? 0.81f : 0.96f));
            }
        }
        // The four-string bass bottoms out at E. Its D and Eb are
        // in the dropped guitar's register, so take the next octave.
        int floor = bass ? std::max(guitar.lo, patches()[slots[CBass].patch].lo + 12) : guitar.lo;
        int steps = (int)std::lround(4 * stop);
        size_t bassNote = 0;
        int through = -1;
        for (int i = 0; i < steps; ++i) {
            float at = i * 0.25f;
            auto hit = [&](int tick) {
                if (choke && tick >= 10) return '.';
                if (metre == 6 && tick == 6) return 'D';
                if (tick >= 8 && tick < 16 && vary) return tail[tick-8];
                return phrase[tick % 16];
            };
            char stroke = hit(i);
            if (stroke == '-' || stroke == '.') continue;
            bool mute = stroke == 'm' || stroke == 'p';
            bool accent = i % (metre == 6 ? 6 : 8) == 0;
            int width = 1;
            while (i+width < steps && hit(i+width) == '-') ++width;
            const bool lift = i+width < steps && hit(i+width) == '.';
            const bool pickup = (metal && i%2) || (!metal && i%4 == 2);
            // Thin the grip only on a real backbeat. A low stroke
            // keeps the riff locked to the kick, while the stick gets
            // the space normally occupied by a doubled upper string.
            const bool backbeat = (metal || punk) && std::any_of(o.notes.begin(), o.notes.end(),
                [&](const NoteOut& n) {
                    return n.ch/2 == CSnare && (n.key == 38 || n.key == 40) &&
                           n.vel > 0.55f && std::abs(n.beat-warp(at)) < 0.001f;
                });
            const float gate = mute ? (metal ? (pickup ? 0.78f : 0.90f) : punk ? 0.78f : 0.66f)
                                    : lift ? (accent ? 0.92f : 0.76f) : 0.99f;
            float length = width * 0.25f * gate;
            Chord c = chordAt(changes, at);
            int k = registerAt(c.root, floor);
            const bool push = i && hit(i-1) == '.';
            float strength = force + (accent ? 0.12f : push ? 0.08f : mute ? -0.035f : 0.025f);
            if (pickup && !push) strength -= metal ? 0.13f : 0.085f;
            if (metal) strength += mute ? 0.10f : 0.035f;
            if (straightPunk && mute && !peak) strength -= .06f;
            float damping = !mute ? 0.f : metal ? (pickup ? 0.73f : accent ? 0.46f : 0.62f) :
                            punk ? (pickup ? 0.61f : 0.46f) : 0.56f;
            // Return to the low pedal between the moving power chords.
            // Keep the open chords on the actual root on accented beats.
            // The bassist holds one note under two sixteenths. On a
            // downbeat both strokes must stay on the new chord root.
            const bool underOneBass = metal && mute && i%2 && hit(i-1) == 'm';
            const int groupStart = underOneBass ? i-1 : i;
            if (metal && stroke == 'm' && !accent && groupStart%4 && !spec.blend && c.fifth == 7)
                k = registerAt(tonic, floor);
            // Put the fifth below a high root on the dropped string.
            // The upper two strings stay free for fast chord changes.
            bool inverted = metal && c.fifth == 7 && k-5 >= floor && !mute && stroke != 'f';
            if (inverted) play(CComp, at, length, k-5, strength*0.88f, damping);
            if (stroke == 'f') {
                // A short descending answer instead of another chord.
                int upper = k+c.fifth;
                if (rock && (bar+shape)%2 && !spec.blend) {
                    int approach = stepInMask(upper, chordScale(scale, c), 1);
                    if (auto* n = play(CComp, at, 0.125f, approach, force*0.84f))
                        n->legato = 0.31f;
                    play(CComp, at+0.125f, length-0.125f, upper, force);
                } else play(CComp, at, length, upper, force);
            } else {
                auto* attack = play(CComp, at, length, k, strength, damping);
                if (attack && !mute && !accent && lift && !punk && bar%2) {
                    attack->slide = -0.86f;
                    attack->slideTime = 0.072f;
                }
                // When the pick comes back across a ringing rock chord,
                // brush only the octave and fifth. The low string can
                // decay while the bass maintains the root.
                if (rock && !mute && width >= 4 && !lift && (bar+variant)%2 && !solo &&
                    chordAt(changes, at+0.5f) == c) {
                    play(CComp, at, length, k+c.fifth, strength*0.91f);
                    play(CComp, at+0.5f, length-0.5f, k+c.fifth, force*0.68f);
                    play(CComp, at+0.5f, length-0.5f, k+12, force*0.82f);
                } else if (metal && stroke == 'm' && !pickup && !backbeat && (accent || !lift)) {
                    // The heel covers two strings on the downstroke.
                    // On the return only the low string is picked.
                    play(CComp, at, length*0.91f, k+c.fifth, strength*0.79f, 0.49f);
                } else if (stroke != 'm' && (!mute || !pickup || accent || (punk && !backbeat))) {
                    play(CComp, at, length, k+c.fifth, strength*0.94f, damping);
                    if (!inverted && !mute && !backbeat && (peak || accent || (punk && !pickup)))
                        play(CComp, at, length, k+12, strength*0.81f);
                }
            }
            int pc = stroke == 'f' ? c.root+c.fifth : metal && mute ? k : c.bass;
            if (punk && i == steps-2 && bar%2) pc = c.root+c.fifth;
            // Under a space in the chant, the bassist steps out of
            // unison with a brief root-fifth-octave answer.
            const bool walking = straightPunk && bass && bar%4==2 && changes.size()==1 &&
                                 (letter=='a' || (peak && section.turn));
            if (walking && (i==6 || i==10)) pc = c.root+c.fifth;
            // Keep the eighths going when the guitarist lets a chord
            // ring. One pickup connects the two roots instead of blindly
            // re-attacking the fifth at the end of every second bar.
            const bool pickupBass = straightPunk && bass && i == 14 && bar%4 == 1;
            if (pickupBass) {
                const int next = chordsAt(bar+1).front().second.bass;
                const int step = mod(next-c.bass+6,12)-6;
                pc = std::abs(step)>=3 ? stepInMask(next,scale,step>0?-1:1) : c.root+c.fifth;
            }
            // The bassist sustains through a pair of sixteenths. The
            // short attacks come from the right palm and the two pedals.
            bool pair = metal && mute && i+1 < steps && hit(i+1) == 'm' && i%2 == 0;
            bool locked = punk && !peak && !walking && !(straightPunk && bar%2);
            bool carry = locked && i%4 == 0 && i+2 < steps && hit(i+2) == 'p';
            bool held = locked && pickup && stroke == 'p' && (hit(i-2) == 'D' || hit(i-2) == 'p');
            if (bass && !held && !underOneBass) {
                // Sustain the downbeat through a gallop on the same
                // fret. The pick and kick supply the subdivisions.
                // A rest, a different pedal or a new chord breaks the tie.
                bool press = straightPunk && width == 4 && !lift && letter!='c';
                float span = press ? .47f : carry ? 0.93f : pair ? 0.45f : length;
                bool tie = metal && mute && i%4 && through == i &&
                           mod(pc-(int)o.notes[bassNote].key, 12) == 0 &&
                           chordAt(changes, at-0.25f) == c;
                if (tie) {
                    auto& heldBass = o.notes[bassNote];
                    heldBass.dur = warp(at+span) - heldBass.beat;
                } else {
                    bassNote = o.notes.size();
                    if (walking && i == 8) {
                        auto& patch = patches()[slots[CBass].patch];
                        int octave = registerAt(pc,patch.lo) + 12;
                        if (octave > patch.hi) octave -= 12;
                        play(CBass, at, span, octave, force);
                        lastBass = octave;
                    } else low(at, span, pc, force * (accent ? 1.05f : pickup ? 0.79f : 0.92f));
                    if (press) low(at+.5f,.44f,walking ? c.root+c.fifth : pc,force*.80f);
                }
                through = bassNote < o.notes.size() ? i + (pair ? 2 : width) : -1;
            }
            // Both players stop together. Keep the low-string gallop
            // clear of the second player's ringing fifth.
            if (second && !backbeat && (!harmony || at < beats - 1.5f) && stroke == 'D') {
                int lo = std::max(floor, patches()[slots[CComp2].patch].lo);
                int pitch = registerAt(!accent ? k+c.fifth : k, lo);
                if (auto* n = play(CComp2, at, length, pitch, strength * 0.88f))
                    n->ms += 8.f;
            }
            if (pedal && (stroke != 'f' || answer))
                play(CKick, at, 0.18f, 36, accent ? 0.98f : mute ? (i%2 ? 0.79f : 0.89f) : 0.88f);
        }
        return;
    }

    if (post) {
        // A short roll emerges from a sustained double stop. Stretch it
        // across the bar as the band rises, then leave the delay ringing.
        const bool quiet = opening || letter == 'o' || letter == 'e';
        const float rise = quiet ? 0.24f*growth : peak ? 0.76f+0.24f*growth :
                           letter == 'p' ? 0.36f+0.54f*growth : 0.13f+0.47f*growth;
        const bool crest = rise > 0.76f;
        const bool release = bar%8 == 7 && !section.turn;
        const int steps = int(beats*4);
        // Keep the contour and space between swells recognisable when
        // the clean guitar returns above the distorted second player.
        Rng phrase(combine(pieceSeed, 0x524f4c4c));
        const int pause = phrase.i(4), length = phrase.i(3), contour = phrase.i(4);
        const int pickup = (phrase.i(3) + turn)%3;
        const int strokes = std::min(steps, 3 + int(rise*steps) + (bar+shape)%3 +
                                     (bar%4 == pause ? -1 : length));
        const int gap = steps - strokes;
        const int start = bar%4 == pause ? gap : (bar+shape)%2 ? std::min(gap,pickup) : gap/2;
        const int end = release ? std::min(start+strokes, steps-3) : start+strokes;
        const bool wall = slots[CComp2].on && spec.src[RComp2] == owner &&
                          patches()[slots[CComp2].patch].amp > 0 &&
                          (rise > 0.34f || (!quiet && bar%4 != 0) || (opening && bar%4 == 3));
        static constexpr int movement[][4] = {{0,0,2,4},{0,3,2,0},{2,2,0,-2},{0,-2,-2,2}};
        const int centre = registerAt(tonic + (shape == 1 ? 7 : 0), 61) +
                           int(rise*5) + movement[contour][bar%4];
        auto upper = [&](const Chord& chord) {
            return nearestInMask(std::min(78, centre+7+(bar/2%2)*2), chord.mask());
        };
        o.mix.echoSend[CLead] = release ? 0.59f : 0.32f;
        o.mix.echoSend[CComp2] = crest ? 0.09f : 0.24f;
        for (auto& [at, chord] : changes) {
            float span = beats-at;
            // Keep the low octave in reserve. The second player enters
            // with a volume swell, then digs into the fifth on the lift.
            float pulse = metre == 6 ? 1.5f : std::ceil(beats/2);
            bool strike = crest && changes.size() == 1 && !release;
            low(at, strike ? pulse : span, chord.bass, force*0.94f);
            if (strike) low(pulse, beats-pulse, chord.bass, force);
            if (wall) {
                int root = registerAt(chord.root, patches()[slots[CComp2].patch].lo);
                auto chordHit = [&](float beat, float length, float strength) {
                    for (int interval : {0, chord.fifth, 12}) {
                        if (interval == 12 && !crest) continue;
                        if (auto* n = play(CComp2, beat, length, root+interval, strength))
                            n->swell = crest ? 0.09f : 0.94f-rise*0.48f;
                    }
                };
                chordHit(at, strike ? pulse : span, force*(0.62f+rise*0.42f));
                if (strike) chordHit(pulse, beats-pulse, force*0.94f);
            }
            // Let the high voice hang over the moving inner string.
            // In a blend the other soloist keeps the written melody.
            int high = upper(chord);
            if (ownLead && present[CLead]) {
                if (auto* n = play(CLead, at, span, high, force*(0.86f+rise*0.13f)))
                    n->swell = 0.96f-rise*0.45f;
            } else if (spec.src[RArp] == owner && !present[CLead] && !quiet && bar%4 != 3) {
                if (auto* n = play(CArp, at, span, high, force)) n->swell = 0.93f;
            }
            int anchor = nearestInMask(centre-8, chord.mask());
            if (auto* n = play(CComp, at, span, anchor, force*(0.82f+rise*0.15f)))
                n->swell = 0.88f-rise*0.48f;
        }
        // The wrist accelerates on one string. A change of fret widens
        // the interval against the held note without outlining a triad.
        for (int i = start; i < end; ++i) {
            float at = i*0.25f;
            auto chord = harmony(at);
            int k = nearestInMask(centre, chord.mask());
            int changeFret = start + (end-start)*((shape+turn)%3+2)/6;
            // Turn down before running into the held upper voice.
            if (i >= changeFret && end-start >= 6) {
                int next = stepInMask(k, chord.mask(), 1);
                k = bar%4 == 3 || next >= upper(chord)-1 ? stepInMask(k, chord.mask(), -1) : next;
            }
            float arc = float(i-start)/std::max(1, end-start-1);
            bool ring = i+1 == end;
            bool up = (i-start)%2;
            // Fade the last few strokes into the return of the echo.
            float envelope = 0.73f + 0.22f*std::min(1.f, 1.6f*arc) - (release ? 0.32f : 0.17f)*arc*arc;
            float weight = force*(envelope + rise*0.14f)*(up ? 0.87f : 1.f);
            if (auto* n = play(CComp, at, ring ? beats-at : up ? 0.21f : 0.249f, k, weight)) {
                n->legato = ring ? 0.79f : up ? 0.72f : 0.63f-rise*0.27f;
                n->ms += up ? 3.f : 0;
            }
        }
        return;
    }
    float unit = metre == 6 ? 1.5f : 1.f;
    // Solve the grip once per change. A repeated high string in the
    // arpeggio is still part of the same hand position.
    Chord grip;
    std::array<int, 3> top{};
    const int nextBass = country || blues ? chordsAfter().front().second.bass : 0;
    int ringingPedal = -1;
    for (int i = 0; i * 0.5f < beats; ++i) {
        float at = 0.5f * i;
        Chord c = harmony(at);
        int root = registerAt(c.bass, guitar.lo);
        int fifth = registerAt(c.root+c.fifth, guitar.lo+3);
        if (!i || !(grip == c)) {
            grip = c;
            top = treble(c, root, indie ? 58 : 53);
        }
        bool down = std::fmod(at, unit) < 0.01f;
        bool alternate = metre == 6 ? at >= 1.5f : at >= 2.f;
        if (blues) {
            // The bass walks in quarters while the right hand plays both
            // ends of the swung beat. Hold the root, rock 5–6–b7–6 above it.
            int step = (i/2)%4;
            int sixth = c.minor() ? 10 : 9;
            int third = c.third > 0 ? c.third : 3;
            int line[] = {c.bass, c.root+third, c.root+c.fifth, c.root+sixth};
            if (down) {
                int pc = line[step];
                if (at+unit >= beats && bar%2 && nextBass != c.root)
                    pc = nextBass + ((shape+bar/2)%2 ? -1 : 1);
                low(at, unit*(step%2 ? 0.77f : 0.91f), pc, force*(step ? 0.89f : 1.f));
            }
            bool leave = (solo && step%2 == 0) || (bar%4 == 3 && step >= 2) ||
                         (bar + step + variant)%4 == 1;
            if (!down && leave) continue;
            int reach = step%2 ? sixth : step == 2 && c.dominant() && (bar+shape)%3 ? 10 : c.fifth;
            float gate = down ? (leave ? 0.90f : 0.48f) : 0.39f;
            float accent = force * (down ? (step%2 ? 1.01f : 0.93f) : 0.76f);
            int pedalKey = registerAt(c.root, guitar.lo);
            // Hold the bass string under a hammer-on from the fifth
            // to the sixth. Release it before the next walking note.
            bool hammer = !leave && metre == 4 && step%2 == 0 && sixth == 9 &&
                          (bar/2+step/2+shape)%2 && harmony(std::floor(at)+0.5f) == c;
            if (down || !hammer)
                play(CComp, at, hammer ? 0.88f : leave ? 0.54f : gate, pedalKey, accent, down ? 0.f : 0.28f);
            if (hammer && !down) {
                if (auto* n = play(CComp, at, gate, pedalKey+sixth, accent*1.12f))
                    n->legato = 0.73f;
            } else if (down || (bar+i+shape)%3) {
                if (auto* n = play(CComp, at, gate, pedalKey+reach, accent*0.95f)) {
                    if (leave && reach != c.fifth) {
                        n->slide = -0.65f;
                        n->slideTime = 0.13f;
                    }
                }
            }
        } else if (country) {
            bool boom = metre == 6 ? down : down && (at == 0 || (metre != 3 && at == 2) || at == 4);
            bool run = at >= beats-1.f && nextBass != c.bass && (bar%2 || peak) && !fill;
            bool light = fill && at >= replyAt;
            bool returnPick = !light && (peak || (bar+variant+int(at/2))%3 == 0);
            if (run) {
                // Pick a short run into the next chord in place of the
                // final brush, giving the upright player space to follow.
                int target = registerAt(nextBass, guitar.lo+4);
                int dir = (shape+bar/2)%2 ? -1 : 1;
                int pitch = stepInMask(target, scale, at == beats-1.f ? 2*dir : dir);
                if (pitch < guitar.lo) pitch += 12;
                play(CComp, at, 0.46f, pitch, force*0.95f);
                if (at == beats-0.5f) low(at, 0.39f, pitch, force*0.75f);
            } else if (boom) {
                int k = alternate ? fifth : root;
                play(CComp, at, alternate ? 0.87f : 0.97f, k, force*(alternate ? 0.87f : 0.94f),
                     alternate ? 0.11f : 0.f);
                low(at, metre == 6 ? 1.05f : 1.29f, k, force*0.91f);
            } else if (down || (metre == 6 && i%3 == 2)) {
                // Leave the fretting hand down. Only the strings caught
                // on the way back need to stop for the pick. play() cuts
                // the ringing strings at a change of harmony.
                float strength = force*(light ? 0.56f : alternate ? 0.71f : 0.81f);
                play(CComp, at, 0.83f, top[0], strength*0.93f);
                play(CComp, at, 1.06f, top[1], strength);
                if (!light && (peak || (bar+variant)%3 || !alternate))
                    play(CComp, at, 1.31f, top[2], strength*1.07f);
            } else if (i%4 == 3 && returnPick) {
                play(CComp, at, 0.74f, top[2], force*0.69f);
                if (peak && !roll) play(CComp, at, 0.55f, top[1], force*0.63f);
            }
            if (roll && !fill && (peak || !present[CLead] || at < 3)) {
                constexpr int fingers[][8] = {{0,1,2,0,1,2,0,2}, {0,2,1,0,2,0,1,2}, {0,1,2,1,0,2,1,2}};
                int finger = fingers[(shape+bar/2)%3][i%8];
                int k = top[finger];
                if (k < 58) k += 12;
                play(CArp, at, 0.7f, k, force*(finger ? 0.89f : 0.99f));
            }
        } else if (folk) {
            // Alternating thumb. On top, pinch, anticipate or miss a
            // stroke altogether so the melody can continue over the bass.
            constexpr int pattern[][8] = {{2,0,-1,1,-1,2,0,1}, {-1,1,2,0,-1,1,2,-1}, {1,-1,-1,2,1,0,-1,2}};
            int patternIndex = (shape + (answer ? 1 : 0) + (alternate && bar%2 ? variant+1 : 0))%3;
            int index = pattern[patternIndex][i%8];
            int thumb = metre == 6 ? (alternate ? fifth : root) : (i%4 == 0 ? root : fifth);
            if (down) {
                play(CComp, at, unit*(i ? 0.67f : 0.84f), thumb, force*(i ? 0.74f : 0.84f));
            }
            if (index >= 0 && down && top[index] <= thumb) index = 2;
            if (index >= 0 && !(bar%4 == 3 && at >= beats-0.5f)) {
                play(CComp, at, index == 2 ? 1.65f : 1.13f, top[index],
                     force*(index == 2 ? (present[CLead] ? 0.82f : 0.96f) : 0.76f));
            }
            if (peak && i%4 == 3 && index != 2 && !present[CLead])
                play(CComp, at+0.25f, 0.43f, top[2], force*0.72f);
        } else if (celtic) {
            // A low drone and fifth keep the thirds clear for fiddle
            // or flute. Pick the last eighth up into the next group.
            bool jig = metre == 6;
            bool stamp = jig ? down : i%4 == 0;
            int drone = c.has(tonic) ? registerAt(tonic, guitar.lo) : root;
            if (stamp) {
                play(CComp, at, jig ? 1.36f : 1.83f, drone, force*(i ? 0.86f : 0.96f));
                play(CComp, at, 1.15f, registerAt(c.root+c.fifth, drone+3), force*0.77f);
                if (!i || peak) low(at, jig ? 1.13f : 1.52f, i ? fifth : root, force*0.8f);
            } else if ((jig && i%3 == 2) || (!jig && i%4 == 3)) {
                bool reply = bar%2 && at >= beats-0.5f && present[CLead];
                int voice = (bar+i+variant)%2;
                if (reply) {
                    play(CComp, at, 0.23f, top[voice+1], force*0.82f);
                    play(CComp, at+0.25f, 0.21f, top[voice], force*0.71f);
                } else play(CComp, at, 0.37f, top[voice], force*0.69f);
            } else if (!present[CLead] || (peak && down)) {
                play(CComp, at, 0.53f, top[1], force*0.68f);
            }
        } else if (indie) {
            // Leave a common high string ringing while the inner voices
            // move. The second guitar opens out on the chorus downbeats.
            constexpr int motif[][8] = {{0,2,1,-1,2,0,1,2}, {1,0,2,0,-1,2,1,-1}, {0,1,-1,2,0,2,1,-1}};
            int pattern = alternate && bar%4 >= 1 ? (shape+variant+bar%2)%3 : shape;
            int index = motif[pattern][i%8];
            if (bar%4 == 3 && i >= 5) index = i == 6 ? 1 : -1;
            int pedalKey = nearestInMask(registerAt(tonic+7, 64), c.mask());
            if (index >= 0) {
                int k = index == 2 ? pedalKey : top[index];
                // Tie the pedal under the inner voices. A single high
                // string struck twice in quick succession masks the tune.
                bool tied = index == 2 && i <= 2 && ringingPedal == k;
                if (!tied) play(CComp, at, index == 2 ? 1.76f : 0.94f, k,
                                force*(index == 2 ? 0.78f : index == 1 ? 0.84f : 0.96f));
                if (!i && k != pedalKey && bar%4 != 3 &&
                    play(CComp, at, 1.59f, pedalKey, force*(present[CLead] ? 0.68f : 0.80f)))
                    ringingPedal = pedalKey;
            }
            if (i == 0 || i == 4 || i == 3 || (i == 7 && bar%2)) {
                int pc = i == 3 ? c.root+c.fifth : i == 7 && c.third > 0 ? c.root+c.third : c.bass;
                low(at, i%2 ? 0.42f : 1.41f, pc, force*(i%2 ? 0.77f : 0.97f));
            }
            if ((peak || letter == 'p') && slots[CComp2].on && (i == 0 || i == 4)) {
                int lo = registerAt(c.root, patches()[slots[CComp2].patch].lo);
                play(CComp2, at, 1.87f, lo, force*0.95f);
                play(CComp2, at, 1.83f, lo+c.fifth, force*0.86f);
            }
        }
    }
}
} // namespace mg
