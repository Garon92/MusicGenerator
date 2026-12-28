// Rhythm sections in the genre book. The two sides of a clave, the
// alternating surdos and the offbeat guitar all need a stable reference.
#include "production.h"

namespace mg {
namespace {
using production::palette;
using production::progression;

void phrases(Style& s, Role role, std::initializer_list<const char*> rhythms) {
    auto& line = role == RLead ? s.cells : s.part[role].pats;
    line.clear();
    for (auto rhythm : rhythms) line.push_back(genrePattern(rhythm));
}

Groove groove(int level, std::initializer_list<std::pair<int, const char*>> parts, bool perc = false) {
    Groove g;
    g.level = level;
    for (auto [key, steps] : parts) g.lines.push_back({key, perc, genrePattern(steps)});
    return g;
}

void salsa(Style& s) {
    palette(s, RLead, {{"trumpet", 6}, {"sax_alto", 2}, {"trumpet_mute", 1}, {"sax_tenor", 1}});
    palette(s, RComp, {{"piano", 4}, {"piano_bright", 3}});
    palette(s, RComp2, {{"gtr_nylon", 3}, {"vibes", 1}});
    // Consistent 2-3 son clave across the verse and the louder bell section.
    constexpr auto clave = "....x...x.......|x.....x.....x...";
    s.percs = {
        groove(0, {{75, clave}, {70, "x.x.x.x.x.x.x.x."}}, true),
        groove(1, {{75, clave}, {63, "x.o...o.x.o....."}, {62, "....X..........."}, {64, "............x.x."},
                   {60, "..x...o...x...o."}}, true),
        groove(2, {{75, clave}, {63, "x.o...o.x.o....."}, {62, "....X..........."}, {64, "............X.x."},
                   {56, "X...x.x.X...x.x."}, {73, "x...x.x.x...x.x."}}, true)
    };
    s.hatPhrases.clear();
    s.grooves = {groove(1, {{53, "x...o.x.x...o.x."}}), groove(2, {{53, "x.o...x.x...o.x."}})};
    phrases(s, RBass, {"......5---..R---", "..R-..5---..R---|......5---..R---", "......5---..R---|..3-..5---..R---"});
    phrases(s, RComp, {"..T.X...T.x...T.|X...T.x...T.X.x.", "..T.x...X...T.x.|X..T..x...T.x.x.",
                       "1.3.X...2.3...T.|X...1.3...T.x.x."});
    phrases(s, RStab, {"....X---x.......|X.....x.....X...", "....X...x.......|......X.....x..."});
    s.crash = 0.1f;
    s.sig[RPerc] = 1;
}

void brazil(Style& s, bool samba) {
    palette(s, RComp, {{"gtr_nylon", 1}});
    s.hatPhrases.clear();
    s.rimPhrases.clear();
    if (samba) {
        // Two pairs of surdo beats in each bar. The first is higher
        // and damped, the second is open. Leave room for the agogô.
        s.grooves = {
            groove(0, {{36, "....x.......x..."}, {45, "o.......o......."}}),
            groove(1, {{36, "...oX......oX..."}, {45, "x.......x......."}, {44, "....x.......x..."}}),
            groove(2, {{36, "...oX..o...oX..o"}, {45, "x.......x......."}, {38, "xooxoxoxxooxoxox"},
                        {44, "....x.......x..."}})
        };
        s.percs = {
            groove(0, {{70, "x.oxx.oxx.oxx.ox"}, {71, ".o...o...o...o.."}}, true),
            groove(1, {{70, "X.oxX.oxX.oxX.ox"}, {71, ".o...o...o...o.."}, {54, "x..x.xx.x..x.x.."},
                       {67, "..x...x..x.x..x."}, {68, "x.......x......."}}, true),
            groove(2, {{70, "X.oxX.oxX.oxX.ox"}, {71, ".o...o...o...o.."}, {54, "x..x.xx.x..x.x.x"},
                       {67, "..x...x..x.x..x."}, {68, "x.......x......."}, {62, ".....xx......xx."}}, true)
        };
        phrases(s, RBass, {"R-..5---R-..5---", "R-.r5---R-.r5--a", "R-..5--rR-..5--r"});
        phrases(s, RComp, {"X..x.xx.X..x.x.x|.x.x.xx.X.x..x.x", "x..X.x.x..x..X.x", "x.xx.x.x.X.x..x."});
        palette(s, RLead, {{"clarinet", 3}, {"flute", 3}, {"trumpet", 2}, {"gtr_nylon", 2}});
        s.mix[MKick] = 0.83f;
    } else {
        // Bossa shares the low pulse but gives the fingers a different
        // rhythm. The bass alternates below a syncopated nylon guitar.
        palette(s, RBass, {{"bass_upright", 6}, {"bass_flat", 2}});
        palette(s, RLead, {{"sax_tenor", 3}, {"flute", 2}, {"piano", 3}, {"trumpet_mute", 2}});
        s.kits = {{"kit_brush", 4}, {"kit_jazz", 1}};
        s.grooves = {
            groove(0, {{42, "o.o.o.o.o.o.o.o."}, {36, "o.......o......."}}),
            groove(1, {{42, "x.o.x.o.x.o.x.o."}, {36, "x.....o.x.....o."}, {37, "x.....x.....x...|..x.....x......."}}),
            groove(2, {{51, "x.o.x.o.x.o.x.o."}, {36, "x.....o.x.....o."}, {37, "x.....x.....x...|..x.....x......."}})
        };
        phrases(s, RBass, {"R-----..5-----..", "R-----r.5-----..", "R-----..5-----R-|R-----..5-----.."});
        phrases(s, RComp, {"X--x--x---x--x--|..x--x--X--x--x-", "X--x--x---x--x--", "X-x--x--..x--x--"});
        s.mix[MKick] = 0.54f;
        s.mix[MRev] = 0.32f;
        s.crash = 0;
    }
}

void caribbean(Style& s, bool dub) {
    palette(s, RBass, {{"bass_flat", 1}});
    palette(s, RComp, {{"gtr_clean", 5}, {"gtr_funk", 1}});
    palette(s, RComp2, {{"organ", 1}});
    palette(s, RLead, {{"sax_tenor", 3}, {"trumpet_mute", 2}, {"organ", 2}, {"harmonica", 1}});
    s.kits = {{"kit_rock", 1}};
    s.rimPhrases.clear();
    s.grooves = {
        groove(0, {{36, "........x......."}, {37, "........x......."}, {42, "..x...x...x...x."}}),
        groove(1, {{36, "........X......."}, {37, "........X......."}, {42, "o.x.o.xoo.x.o.x."}}),
        groove(2, {{36, "........X......."}, {37, "........X.....o."}, {42, "o.xoo.x.o.xoo.xo"}, {46, "......x........."}})
    };
    phrases(s, RBass, {"R---..5-R---3-..|R---..5-..3-5-..", "..R---5-....5-R-|R-----..5-3-....",
                       "R----.5-R---..3-|R---..5-..7-5-.."});
    phrases(s, RComp2, {".o.x.o.x.o.x.o.x", ".o.x...o.o.x...o"});
    if (dub) {
        phrases(s, RComp, {"..X.......x.....|......x.........", "......x.......x.|..X............."});
        palette(s, RPad, {{"organ_soft", 1}});
        s.mix[MBass] = 1.48f;
        s.air = 0.09f;
        s.vinyl = 0.04f;
    } else {
        phrases(s, RComp, {"..X...x...X...x.", "..X...x...X...x.|..x...X...x...xo"});
        s.mix[MBass] = 1.37f;
    }
    s.mix[MKick] = 0.94f;
    s.crash = 0.12f;
}
} // namespace

void rootsBook(std::vector<Style>& book) {
    for (auto& s : book) {
        if (s.id == "salsa") salsa(s);
        if (s.id == "samba" || s.id == "bossa") brazil(s, s.id == "samba");
        if (s.id == "reggae" || s.id == "dub") caribbean(s, s.id == "dub");
        if (s.id == "reggaeton") {
            s.kits = {{"dembow", 1}};
            s.grooves = {
                groove(0, {{36, "X...x...X...x..."}, {38, "...x..x....x..x."}}),
                groove(1, {{36, "X...x...X...x..."}, {38, "...X..x....X..x."}, {42, "..x...x...x...x."}}),
                groove(2, {{36, "X...X...X...X..."}, {38, "...X..x....X..X."}, {42, "o.x.o.xoo.x.o.xo"}})
            };
            palette(s, RLead, {{"gtr_nylon", 4}, {"pluck_soft", 4}, {"piano_bright", 1}});
            palette(s, RComp, {{"pluck_soft", 3}, {"gtr_nylon", 4}, {"piano", 2}});
            palette(s, RArp, {{"marimba", 1}, {"gtr_nylon", 2}, {"pluck_soft", 2}});
            phrases(s, RBass, {"R-----R-R---..5-", "R--..5--R-----..", "R-----R-R--...O-"});
            phrases(s, RComp, {"X--x..x-..x..x..", "X..x..x.X..x..x.", "..T...x...T...x."});
            phrases(s, RLead, {"X--x..X-..x-x---", "...X--x-..x---x-", "X---..x-X--x--x-", "..Xx..x-...X--x-",
                               "X--x--x-X---..x-", "X----.x-..x--x--"});
            s.fill = Fill::None;
            s.rise = 0.22f;
            s.crash = 0.18f;
        }
        if (s.id == "tango") {
            palette(s, RBass, {{"bass_upright", 4}, {"contrabass", 2}});
            palette(s, RLead, {{"violin", 5}, {"accordion", 4}, {"cello", 2}, {"clarinet", 1}});
            palette(s, RComp, {{"accordion", 1}});
            palette(s, RComp2, {{"piano", 5}, {"gtr_nylon", 2}});
            phrases(s, RBass, {"R---5---R---5---|R---5---3---a---", "R---5---R---5---|R-----5-----R---"});
            phrases(s, RComp, {"X-..x...X-..x...|X-....x-X-..x...", "X-..x...X-..x...|..x-X---x...X..."});
            phrases(s, RComp2, {"X...x...X...x...", "X-....x-....X-.."});
            s.mix[MRev] = 0.32f;
            progression(s, HarmonicMinor, {"i", "V7", "V7", "i", "iv", "i/5", "V7", "i"});
        }
        if (s.id == "cumbia") {
            palette(s, RBass, {{"bass_flat", 4}, {"bass_upright", 1}});
            palette(s, RLead, {{"accordion", 7}, {"clarinet", 3}});
            palette(s, RComp, {{"gtr_clean", 4}, {"piano", 3}, {"gtr_nylon", 2}});
            palette(s, RComp2, {{"accordion", 3}, {"gtr_nylon", 2}});
            s.kickPhrases.clear();
            s.grooves = {groove(1, {{36, "x.......x......."}}),
                         groove(2, {{36, "x.......x......."}, {37, "....x.......x..."}})};
            s.percs = {
                groove(0, {{74, "x.......x......."}, {73, "....x.x.....x.x."}}, true),
                groove(1, {{74, "x.......x......."}, {73, "....x.x.....x.x."}, {62, "..x...x...x...x."},
                           {64, "x.......x......."}}, true),
                groove(2, {{74, "x.......x......."}, {73, "....x.x.....x.x."}, {62, "..x...x...x...x."},
                           {64, "x.......x......."}, {60, ".....o......o..x"}, {55, "..x...x...x...x."}}, true)
            };
            phrases(s, RBass, {"R---..5-R---..5-", "R---..5-R---..3-|R---..5-R---..5-", "R-....5-R---..5-"});
            phrases(s, RComp, {"..x...X...x...X.", "....X.x.....X.x.", "..x...x...x...x."});
            s.mix[MKick] = 0.75f;
            s.mix[MBass] = 0.98f;
        }
        if (s.id == "polka") {
            // Two 2/4 measures per four-beat bar. An explicitly requested
            // triple metre still has a separate bass and two answers.
            s.metres = {{4, 1}};
            palette(s, RBass, {{"bass_upright", 3}, {"bassoon", 3}, {"contrabass", 1}});
            palette(s, RComp, {{"accordion", 5}, {"brass", 2}});
            palette(s, RLead, {{"clarinet", 5}, {"trumpet", 4}, {"accordion", 2}});
            phrases(s, RBass, {"R-..5-..R-..5-..", "R-..5-..R-..5-..|R-..5-..3-..5-a-", "3:R-.........."});
            phrases(s, RComp, {"..X...x...X...x.", "..X...x...X...x.|..X...x...X..xx.", "3:....X...x..."});
            s.hatPhrases.clear();
            s.grooves = {groove(1, {{36, "x...o...x...o..."}, {42, "..o...x...o...x."}}),
                         groove(2, {{36, "x...o...x...o..."}, {38, "..o...x...o...x."}, {42, "..o...x...o...x."}})};
            s.crash = 0.15f;
            s.fill = Fill::None;
        }
        if (s.id == "afrobeat") {
            palette(s, RLead, {{"sax_tenor", 4}, {"trumpet", 3}, {"sax_alto", 2}});
            palette(s, RComp, {{"gtr_funk", 2}, {"gtr_clean", 4}});
            palette(s, RComp2, {{"gtr_funk", 4}, {"clav", 2}, {"organ", 1}});
            phrases(s, RBass, {"R--...5-..7.5.R.|R--...5-..7.3.5.", "R..5..R...7..5..", "R-.R..5-..7.5..."});
            phrases(s, RComp, {"..1..3..2.3..4..|..1..3..2.4..3..", "1..3..2..4..3.2.", "..1..3..2..3..2."});
            phrases(s, RComp2, {".T..x..T...x..x.", "...x..T..x..T..."});
            phrases(s, RStab, {"X.....x...X.....|....X.....x...X.", "..x...X.....x...|......X...x....."});
            s.kickPhrases.clear();
            s.grooves = {groove(0, {{36, "X.....x........."}, {42, "x.oxx.oxx.oxx.ox"}}),
                         groove(1, {{36, "X.....x..x......|X..x..x...x...x."}, {37, "....x..o....x..."}, {42, "x.oxx.oxx.oxx.ox"}}),
                         groove(2, {{36, "X..x..x..x..x...|X.....x..x....x."}, {38, "....X..o.o..X..o"}, {42, "x.oxx.oxx.oxx.ox"}})};
            s.crash = 0.16f;
            s.mix[MBass] = 1.18f;
        }
    }
}

// The complete ensemble can coordinate a break or an answer. Preserve a
// guest's part, a forced instrument palette and the metre adaptations.
void Composer::roots(BarOut& o, int owner) {
    if (have.families || metre != 4 ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& id = book()[owner].id;
    const auto& section = form[sec];
    bool peak = section.peak >= 0, answer = bar % 4 >= 2;
    bool full = std::strchr("absdc", section.letter);
    if (section.letter == 'e' && bar + 2 >= section.bars) return;
    auto active = [&](int part) {
        return std::any_of(o.notes.begin(), o.notes.end(), [part](const auto& n){ return n.ch / 2 == part; });
    };
    auto part = [&](int channel, auto play) {
        for (auto& n : o.notes) if (n.ch / 2 == channel) play(n);
    };
    auto thin = [&](int channel, float scale) { part(channel, [&](auto& n){ n.vel *= scale; }); };
    auto chop = [&](int channel, float duration) {
        part(channel, [&](auto& n){ n.dur = std::min(n.dur, duration); });
    };
    // A compact reply from two upper voices, leaving the root to the bass.
    auto reply = [&](int channel, Role role, float beat, float dur, float vel) {
        if (!slots[channel].on || spec.src[role] < 0) return;
        const auto& p = patches()[slots[channel].patch];
        auto chord = chordAt(chordsAt(bar), beat);
        auto keys = voiceChord(chord, Voicing::Triad, 3, std::max(p.lo, 54), std::min(p.hi, 74), lastVoicing[channel]);
        for (size_t i = 1; i < keys.size(); ++i) note(o, channel, beat, dur, (float)keys[i], vel);
        layer[role] = 1;
    };
    if (id == "salsa") {
        // The last bass attack anticipates the new harmony and is tied
        // across the barline. A pickup in the next bar ends that tie.
        part(CBass, [&](auto& n) {
            if (n.beat >= 2.99f && full && bar + 1 < section.bars) {
                n.dur = 1.43f;
                n.vel *= 1.055f;
            }
        });
        part(CPerc, [](auto& n) {
            if (n.key == 75) n.vel *= 1.24f;
            else if (n.key == 62 || n.key == 64) n.vel *= 1.15f;
        });
        part(CComp, [](auto& n) {
            n.vel *= 1.13f;
            n.dur = std::min(n.dur, 0.41f);
        });
        thin(CLead, 0.94f);
        if (full && answer && !active(CStab) && bar % 4 == 3) {
            reply(CStab, RStab, 1.5f, 0.38f, 0.59f);
            reply(CStab, RStab, 3, 0.55f, peak ? 0.76f : 0.66f);
        }
    } else if (id == "samba") {
        part(CBass, [](auto& n) {
            if (n.beat == 0 || n.beat == 2) { n.dur = std::min(n.dur, 0.38f); n.vel *= 0.91f; }
            if (n.beat == 1 || n.beat == 3) n.vel *= 1.065f;
        });
        part(CPerc, [](auto& n) {
            if (n.key == 67 || n.key == 68) n.vel *= 0.86f;
            if (n.key == 54 || n.key == 71) n.vel *= 1.13f;
        });
        chop(CComp, 0.21f);
        thin(CSnare, 0.82f);
    } else if (id == "bossa") {
        thin(CPad, 0.61f);
        thin(CKick, 0.85f);
        thin(CSnare, 0.79f);
        thin(CHats, 0.80f);
        // The thumb can sound with the chord or on its own. Choose a
        // bass string below the other fingers and release it at the next
        // pulse. A present upright bass allows the thumb to play softer.
        if (active(CComp) && slots[CComp].bank == "gtr_nylon") {
            const auto& changes = chordsAt(bar);
            for (float beat : {0.f, 2.f}) {
                auto c = chordAt(changes, beat);
                bool newBass = beat == 0 || c.bass != changes.front().second.bass;
                int key = production::registerAt(newBass ? c.bass : c.root + c.fifth, 40);
                bool low = std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                    return n.ch / 2 == CComp && std::fabs(n.beat - beat) < 0.01f && n.key < 52;
                });
                if (!low) note(o, CComp, beat, 1.42f, (float)key, layer[RBass] ? 0.47f : 0.62f);
            }
        }
    } else if (id == "reggaeton") {
        // A short second snare answers the first, with a dry clap
        // reinforcing only the first half of each dembow in the hook.
        thin(CPad, 0.73f);
        thin(CArp, 0.86f);
        chop(CComp, 0.31f);
        part(CSnare, [&](auto& n) {
            n.dur = std::min(n.dur, 0.22f);
            n.vel *= n.beat == warp(0.75f) || n.beat == warp(2.75f) ? 1.f : 0.91f;
        });
        if (peak && active(CSnare) && slots[CPerc].on) {
            layer[RPerc] = 1;
            for (float beat : {0.75f, 2.75f}) note(o, CPerc, beat, 0.28f, 39, 0.7f, 7);
        }
    } else if (id == "tango") {
        // Marcato: lean into one and three. The bass drags up to the
        // return of the phrase. Keep the answering violin free to sing.
        for (int ch : {CBass, CComp, CComp2}) part(ch, [&](auto& n) {
            bool heavy = n.beat == 0 || n.beat == 2;
            n.vel *= heavy ? 1.08f : 0.94f;
            n.dur = std::min(n.dur, heavy ? 0.52f : 0.31f);
            if (ch == CBass && n.beat == 0 && bar % 4 == 0 && pieceBar > 0) {
                n.slide = -1.35f;
                n.slideTime = 0.082f;
                n.ms -= 16;
            }
        });
        thin(CPad, answer ? 0.85f : 0.64f);
        thin(CArp, 0.78f);
        if (full && bar % 4 == 3 && !active(CComp2)) {
            reply(CComp2, RComp2, 1.5f, 0.32f, 0.66f);
            reply(CComp2, RComp2, 3, 0.24f, 0.69f);
        }
    } else if (id == "cumbia") {
        // Long scraper going down, two short returns. The open low
        // drum is allowed to ring while the higher drum marks the gaps.
        part(CPerc, [](auto& n) {
            if (n.key == 74) { n.dur = 0.88f; n.vel *= 0.82f; }
            if (n.key == 73) { n.dur = 0.21f; n.vel *= 0.89f; }
            if (n.key == 55) n.vel *= 0.69f;
            if (n.key == 62 || n.key == 64) n.vel *= 1.22f;
        });
        chop(CComp, 0.26f);
        thin(CComp, 1.08f);
        part(CBass, [](auto& n){
            bool down = n.beat == 0 || n.beat == 2;
            if (down) n.dur = std::min(0.82f, n.dur);
            // Softer return strokes leave room for the güiro. Keep the
            // body of the downbeat without the brightest attack layer.
            n.vel = std::min(n.vel, 0.62f + 0.36f * (n.vel - 0.62f)) * (down ? 1.f : 0.91f);
            n.legato = down ? 0.23f : 0.39f;
        });
    } else if (id == "polka") {
        chop(CBass, 0.43f);
        chop(CComp, 0.23f);
        thin(CKick, 0.83f);
        thin(CSnare, 0.77f);
        thin(CPad, 0.73f);
        part(CComp, [](auto& n){ n.ms -= 4; n.vel *= 1.08f; });
        part(CLead, [](auto& n){ if (n.dur < 0.8f) n.dur *= 0.85f; });
    } else if (id == "reggae" || id == "dub") {
        bool dub = id == "dub";
        chop(CComp, 0.145f);
        chop(CComp2, 0.11f);
        thin(CComp, dub ? 0.96f : 0.84f);
        thin(CLead, dub ? 0.78f : 0.86f);
        thin(CPad, 0.72f);
        thin(CHats, 1.18f);
        thin(CBass, 1.09f);
        if (dub) {
            // Throw the last guitar or rimshot into the delay and pull
            // the soloist out for a bar so the repeats have space.
            o.mix.echoSend[CComp] = answer ? 0.96f : 0.36f;
            o.mix.echoSend[CSnare] = bar % 4 == 3 ? 0.92f : 0.11f;
            o.mix.echoSend[CLead] = bar % 4 == 1 ? 0.75f : 0.16f;
            if (full && active(CBass) && active(CKick)) {
                std::erase_if(o.notes, [&](const auto& n) {
                    int ch = n.ch / 2;
                    if (ch == CLead || ch == CCounter) return answer || (bar % 4 == 1 && n.beat > 1);
                    return bar % 8 == 3 && (ch == CComp || ch == CComp2 || ch == CPad);
                });
                if (!active(CLead)) layer[RLead] = 0;
                if (bar % 8 == 3) layer[RComp] = layer[RComp2] = layer[RPad] = 0;
            }
        } else if (full && active(CComp) && !active(CComp2) && (answer || peak)) {
            // Bubble organ fills the sixteenths either side of the chop.
            for (int i = 0; i < 4; ++i) {
                if (i % 2 == 0 || peak) reply(CComp2, RComp2, i + 0.25f, 0.12f, 0.49f);
                reply(CComp2, RComp2, i + 0.75f, 0.105f, 0.54f);
            }
        }
    } else if (id == "afrobeat") {
        // The single-note guitar and the higher chord stabs interlock.
        // Brass answers in the hole left at the end of the repeated riff.
        chop(CComp, 0.31f);
        chop(CComp2, 0.19f);
        thin(CSnare, 0.87f);
        thin(CKick, 0.96f);
        if (full && !active(CComp2) && active(CComp) && (peak || !answer)) {
            for (float beat : {0.25f, 1.f, 1.75f, 2.75f, 3.5f})
                reply(CComp2, RComp2, beat, 0.17f, beat == 1 ? 0.64f : 0.56f);
        }
        if (full && bar % 4 == 3 && !active(CStab)) {
            reply(CStab, RStab, 1.5f, 0.34f, 0.71f);
            reply(CStab, RStab, 2.5f, 0.46f, 0.68f);
        }
    }
}
} // namespace mg
