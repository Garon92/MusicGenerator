// Rhythm sections for a live dance band and a small jazz group.
#include "production.h"

namespace mg {
namespace {
using production::palette;
using production::progression;

void line(Style& s, Role role, std::initializer_list<const char*> rhythms) {
    auto& p = role == RLead ? s.cells : s.part[role].pats;
    p.clear();
    for (auto rhythm : rhythms) p.push_back(genrePattern(rhythm));
}

Groove kit(int level, std::initializer_list<std::pair<int, const char*>> parts, bool perc = false) {
    Groove g;
    g.level = level;
    for (auto [key, steps] : parts) g.lines.push_back({key, perc, genrePattern(steps)});
    return g;
}

void disco(Style& s) {
    s.kits = {{"kit_rock", 1}};
    palette(s, RBass, {{"bass_flat", 1}});
    palette(s, RComp, {{"gtr_funk", 6}, {"gtr_clean", 2}});
    palette(s, RLead, {{"strings", 5}, {"sax_alto", 3}, {"brass", 2}, {"trumpet", 1}});
    palette(s, RPad, {{"strings", 1}});
    palette(s, RArp, {{"strings_spic", 4}, {"clav", 2}});
    // Offbeat hats and octave answers to a short bass note. The next
    // closed hit stops the open hat on each quarter.
    s.grooves = {
        kit(0, {{36,"X...x...X...x..."}, {42,"x.x.x.x.x.x.x.x."}}),
        kit(1, {{36,"X...x...X...x..."}, {38,"....X.......X..."}, {42,"x...x...x...x..."}, {46,"..x...x...x...x."}}),
        kit(2, {{36,"X...X...X...X..."}, {38,"....X.......X..."}, {39,"....x.......x..."},
                {42,"xo..xo..xo..xo.."}, {46,"..X...x...X...x."}})
    };
    s.percs = {
        kit(1, {{54,"..x.X.x...x.X.x."}}, true),
        kit(2, {{54,"x.x.X.x.x.x.X.x."}, {62,"..x..x....x..x.."}, {64,"x......x.x.....x"}}, true)
    };
    line(s, RBass, {"R.O-r.O.R.O-r.O.|R.O-r.O.5.7.O.a.", "R.Or..O.R.O.5.O.", "R.O.R.O.R.O.5.O.|R.O.R.O.5-..O.7."});
    line(s, RComp, {".mXmm.xm.mXmm.xm", ".mxm.mX..mxm..X.", "..X.mmx...X.mmxm"});
    line(s, RComp2, {"X--...x-X--.x...", "X--x--..X--..x.."});
    line(s, RArp, {"........3.4.3.2.|1-..............", "....3.2.1...2.3."});
    line(s, RStab, {"....X.....x...X.|....X...........", "........X..x..X."});
    s.mix[MSide] = 0.09f;
    s.mix[MBass] = 1.01f;
    s.crash = 0.24f;
    s.rise = 0;
}

void funk(Style& s) {
    palette(s, RBass, {{"bass_finger", 6}, {"bass_flat", 1}, {"bass_moog", 1}});
    palette(s, RComp, {{"gtr_funk", 5}, {"gtr_clean", 1}});
    palette(s, RComp2, {{"clav", 5}, {"organ", 2}, {"wurli", 1}});
    palette(s, RLead, {{"sax_tenor", 3}, {"sax_alto", 3}, {"trumpet", 2}, {"organ", 1}, {"gtr_clean", 1}});
    // The band comes down on the one. The kick follows two later
    // bass accents, leaving space for ghost strokes and the clavinet.
    s.grooves = {
        kit(0, {{36,"X.....x........."}, {38,"....x.......x..."}, {42,"x.x.x.x.x.x.x.x."}}),
        kit(1, {{36,"X.....x...x.....|X.....x...x..x.."}, {38,"....X..o.o..X..o"}, {42,"x.oxx.oxx.oxx.ox"}}),
        kit(2, {{36,"X..o..x...x...x.|X.....x..ox..x.."}, {38,"....X..o.o..X..o"},
                {42,"xoxoxoxoxoxoxo.."}, {46,"..............x."}})
    };
    line(s, RBass, {"R--g..O.g.5..7O.|R--g..O..g5..Ra.", "R.gO..5.g.O..7g.", "R-.g..rO.g5...R."});
    line(s, RComp, {".mXm.mxm.m.Xm.xm", ".mxmm..X.m.xm.X.", "m.xm..Xm.m.xm..X|.mXm.mxm.m.X..x."});
    line(s, RComp2, {"...x..X...x..X..", "X..x...o..X..x.."});
    line(s, RStab, {"X.....x...X.....|..........X..x..", "X.....X.........|......x...X...x."});
    line(s, RLead, {"X--...x...Xx....", "...x--X...x--x..", "X..x..x-X---....", "X-x...X..x---...",
                    "..X..x..X-x--...", "...X..x-x..x--.."});
    s.mix[MRev] = 0.15f;
    s.mix[MBass] = 1.12f;
    s.crash = 0.17f;
}

void soul(Style& s, bool neo) {
    if (neo) {
        s.kits = {{"kit_rock", 3}, {"kit_jazz", 2}};
        palette(s, RComp, {{"rhodes", 5}, {"rhodes_dark", 3}, {"wurli", 2}});
        palette(s, RBass, {{"bass_flat", 5}, {"bass_finger", 3}, {"bass_moog", 1}});
        palette(s, RLead, {{"sax_tenor", 3}, {"trumpet_mute", 3}, {"gtr_jazz", 3}, {"piano_soft", 2}});
        palette(s, RArp, {{"vibes", 3}, {"piano_soft", 2}});
        palette(s, RPad, {{"organ_soft", 3}, {"strings", 1}});
        s.grooves = {
            kit(0, {{36,"X......x........"}, {37,"....x.......x..."}, {42,"o.x.o.x.o.x.o.x."}}),
            kit(1, {{36,"X......x..x.....|X.....o.x.....x."}, {37,"....X.......X..."},
                    {42,"x.oxx.x.x.oxx.xo|x.x.x.oxx.xox.x."}}),
            kit(2, {{36,"X......x..x..x..|X..x....x.x...x."}, {38,"....X..o.o..x..o"},
                    {42,"x.oxx.xox.oxx..o"}, {46,"..............o."}})
        };
        line(s, RBass, {"R----..5..7--.a.|R---..g.O---..5-", "R-----gR..5-..a.", "R--g...5..7--O.."});
        line(s, RComp, {"X------..x---...|..x-----..o--.x-", "X-----..o.x----.", "..X------..x---."});
        line(s, RComp2, {"...T--.....T--..", ".....3-..2-...3-"});
        line(s, RLead, {"...x-X-----..x--", "..X----..x----..", "X----..x-X---...", ".x--x-X--..x--..",
                        "......x-X----.x-", "X--..x---..X--.."});
        progression(s, Dorian, {"i11", "i9", "IV13", "IV9sus4"});
        progression(s, Ionian, {"IVmaj9", "iii7", "ii9", "V13", "Imaj9", "vi9", "ii9", "V9sus4"}, 'b');
        s.crash = 0.10f;
        s.mix[MRev] = 0.29f;
        s.mix[MDly] = 0.13f;
    } else {
        s.kits = {{"kit_rock", 4}, {"kit_jazz", 1}};
        palette(s, RBass, {{"bass_flat", 1}});
        palette(s, RComp, {{"piano", 4}, {"wurli", 4}, {"organ", 2}});
        palette(s, RComp2, {{"gtr_clean", 5}, {"gtr_funk", 2}, {"organ", 2}});
        palette(s, RLead, {{"sax_tenor", 5}, {"trumpet", 2}, {"organ", 2}, {"sax_alto", 2}});
        s.grooves = {
            kit(0, {{36,"X.......x......."}, {42,"x.x.x.x.x.x.x.x."}, {37,"....x.......x..."}}),
            kit(1, {{36,"X.....x.x......."}, {38,"....X.......X..."}, {42,"x.x.X.x.x.x.X.x."}}),
            kit(2, {{36,"X.....x.x..x..x."}, {38,"x...X...x...X..."}, {42,"x.x.X.x.x.x.X.x."}})
        };
        s.percs = {
            kit(1, {{54,"....X.......X..."}}, true),
            kit(2, {{54,"x.x.X.x.x.x.X.x."}, {39,"....x.......x..."}}, true)
        };
        line(s, RBass, {"R---3-5-R-..5-3-|R---3-5-R--.7-a-", "R-.r..3-5---O-7-", "R--.3-5-R-.37-a-", "6:R---3-5---a-"});
        line(s, RComp, {"X---..x-X---..x-", "X---..x-....X-..", "X-..X-..x-..X-..", "6:X---x-X---x-"});
        line(s, RComp2, {"....x.......x...", "..x...x...x...x."});
        line(s, RStab, {"........x-x-X---|....X---........", "..x-X---....x-X-|X---............"});
        progression(s, Ionian, {"I", "iii7", "IV", "iv6", "I/3", "vi7", "ii7", "V7"});
        s.mix[MBass] = 0.96f;
        s.crash = 0.22f;
    }
}

void jazz(Style& s, bool ballad) {
    if (ballad) {
        palette(s, RComp, {{"piano_soft", 5}, {"gtr_jazz", 3}, {"rhodes_dark", 1}, {"piano", 2}});
        palette(s, RLead, {{"sax_tenor", 4}, {"trumpet_mute", 4}, {"piano", 3}, {"clarinet", 2}, {"gtr_jazz", 1}});
        palette(s, RArp, {{"vibes", 3}, {"piano_soft", 4}});
        // Key 139 selects a brush sweep from the kit, not a hand clap.
        s.grooves = {
            kit(0, {{139,"x...x...x...x..."}, {44,"....o.......o..."}}),
            kit(1, {{139,"x...x...x...x..."}, {44,"....o.......o..."}, {36,"o.......o......."}, {38,"....o.......o..."}}),
            kit(2, {{139,"x...x...x...x..."}, {44,"....x.......x..."}, {36,"o.......o......."}, {38,"......o.......o."}})
        };
        line(s, RBass, {"R-------5-----..", "R-------3-----a-", "R-----------..a-", "3:R---------a-"});
        line(s, RComp, {"X----------.o--.", "..X--------.x---", "X-------..x----.", "3:X-------..o-"});
        line(s, RArp, {"..............3.|2-----..........", "..........2.3---"});
        line(s, RLead, {"..x-X-------x---", "X-------..x-x---", "X-----..x-X-----", "....X---x-----..",
                        "..x-X----.x---..", "X----------.x-x-", "3:..x-X-----x-"});
        s.mix[MRev] = 0.41f;
        s.mix[MDec] = 1.9f;
        s.mix[MKick] = 0.37f;
        s.crash = 0;
    } else {
        palette(s, RComp, {{"piano", 5}, {"gtr_jazz", 4}, {"vibes", 2}});
        // The second eighth is moved by warp(). Keep the skip beat
        // written straight so it follows the actual amount of swing.
        s.grooves = {
            kit(0, {{51,"x...X.x.x...X.x."}, {44,"....x.......x..."}}),
            kit(1, {{51,"x...X.x.x...X.x."}, {44,"....x.......x..."}, {36,"o...o...o...o..."}, {38,"......o.......o."}}),
            kit(2, {{51,"x...X.x.x...X.x.|x...X.x.x.x.X.x."}, {44,"....X.......X..."},
                    {36,"o...o...o...o..."}, {38,"..o.......x.....|......o.....x..."}})
        };
        line(s, RBass, {"walk", "3:R---5---3-a-"});
        line(s, RComp, {"..x---....X-....|....x-----....x-", "X-----x-....x-..", "......x---X-....",
                       "x---....x-----x-", "3:X-----..x---"});
        line(s, RComp2, {"x...x...x...x..."});
        line(s, RStab, {"......x-....X---", "..x---........x-"});
        progression(s, Ionian, {"I6", "vi7", "ii7", "V9", "iii7", "VI7b9", "ii9", "V13"});
        s.mix[MKick] = 0.43f;
        s.crash = 0.13f;
    }
}

void fusion(Style& s) {
    palette(s, RComp, {{"rhodes", 5}, {"wurli", 2}, {"organ", 2}, {"rhodes_dark", 1}});
    palette(s, RComp2, {{"gtr_funk", 3}, {"clav", 1}, {"gtr_clean", 2}});
    palette(s, RLead, {{"sax_alto", 3}, {"gtr_lead", 4}, {"sax_tenor", 2}, {"trumpet", 1}, {"rhodes", 1}});
    palette(s, RPad, {{"organ_soft", 2}, {"pad_warm", 1}});
    // A sixteenth-note 3+3+2 cell shared by the low instruments.
    // The second bar answers in 3+2+3. Keep the snare in four.
    s.grooves = {
        kit(0, {{36,"X.....x...x....."}, {42,"x.xxx.xxx.xxx.xx"}, {37,"....x.......x..."}}),
        kit(1, {{36,"X..x..x.X.....x.|X..x.x..X..x.x.."}, {38,"....X..o....X..o"}, {42,"x.oxx.oxx.oxx.ox"}}),
        kit(2, {{36,"X..x..x.X..x..x.|X..x.x..X..x.x.."}, {38,"....X..o.o..X..o"},
                {51,"x..x..x.x..x..x."}, {44,"....X.......X..."}})
    };
    line(s, RBass, {"R--5..7.O--5..7.|R--5.7..O--5.a..", "R--O..5.R--3..7.|R--5.O..R--7.a.."});
    line(s, RComp, {"X--...x-X-----x-|...X-x--..x--X--", "X--x--..X--x--x-|X----x--...x-X--"});
    line(s, RComp2, {".mx..m.x.mX..m.x", "..x..x....X..x.."});
    line(s, RStab, {"X..x..X.........|........X..x.x..", "........X..x..X."});
    progression(s, Dorian, {"i11", "i9", "IV13", "IV9", "i9", "bIIImaj9", "IV13", "IV13"});
    progression(s, Lydian, {"Imaj7#11", "II", "iii7", "II", "Imaj7#11", "II", "vi9", "II"}, 'b');
    s.crash = 0.32f;
    s.mix[MRev] = 0.27f;
    s.mix[MDly] = 0.13f;
}
} // namespace

void bandBook(std::vector<Style>& book) {
    for (auto& s : book) {
        if (s.id == "disco") disco(s);
        else if (s.id == "funk") funk(s);
        else if (s.id == "soul" || s.id == "neosoul") soul(s, s.id == "neosoul");
        else if (s.id == "swing" || s.id == "jazzballad") jazz(s, s.id == "jazzballad");
        else if (s.id == "fusion") fusion(s);
        else continue;
        s.kickPhrases.clear();
        s.hatPhrases.clear();
        s.rimPhrases.clear();
        s.peakHats.clear();
    }
}

void Composer::band(BarOut& o, int owner) {
    if (have.families || metre != 4 ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& id = book()[owner].id;
    const bool dance = id == "disco" || id == "funk" || id == "soul";
    const bool jazz = id == "swing" || id == "jazzballad";
    if (!dance && !jazz && id != "neosoul" && id != "fusion") return;
    const auto& section = form[sec];
    if (section.letter == 'e' && bar + 2 >= section.bars) return;
    bool full = std::strchr("absdc", section.letter);
    bool peak = section.peak >= 0, turn = bar % 4 == 3;
    auto active = [&](int part) {
        return std::any_of(o.notes.begin(), o.notes.end(), [part](const auto& n){ return n.ch / 2 == part; });
    };
    auto play = [&](int part, auto action) {
        for (auto& n : o.notes) if (n.ch / 2 == part) action(n);
    };
    auto balance = [&](int part, float scale) { play(part, [&](auto& n){ n.vel *= scale; }); };
    auto shortChord = [&](int part, float gate) {
        play(part, [&](auto& n){ n.dur = std::min(n.dur, gate); });
    };
    // Place answers in gaps or under held notes. Avoid conflict with a
    // soloist changing notes, and keep both voices within the instrument.
    auto reply = [&](int part, Role role, float beat, float dur, float vel, bool single = false) {
        if (!slots[part].on || spec.src[role] < 0) return;
        auto& p = patches()[slots[part].patch];
        float start = warp(beat), end = warp(beat + dur);
        auto c = chordAt(chordsAt(bar), beat);
        int third = c.third < 0 ? 0 : c.third;
        int other = c.seventh < 0 ? c.fifth : c.seventh;
        for (int degree : {third, other}) {
            if (single && degree != (beat >= 3 ? third : other)) continue;
            int k = production::registerAt(c.root + degree, std::max(p.lo, single ? 63 : 55));
            if (k > p.hi) continue;
            bool free = std::none_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                if (n.beat >= end || n.beat + n.dur <= start) return false;
                if (n.ch / 2 == part) return n.key == k;
                return n.ch / 2 == CLead && (n.beat >= start || std::abs(n.key - k) <= 1);
            });
            if (free) {
                layer[role] = 1;
                note(o, part, beat, dur, (float)k, vel);
            }
        }
    };
    // After an opening hook, let the bass player pick up the groove
    // with the drummer even when the arranger holds other players back.
    if (full && active(CKick) && !active(CBass) && slots[CBass].on && spec.src[RBass] >= 0 &&
        (!section.openingHook || bar > 0) && (dance || id == "fusion" || id == "neosoul")) {
        layer[RBass] = 1;
        bass(o);
    }
    // Flatwounds have a velocity-dependent low-pass filter. Pluck near
    // the neck, letting the fundamental outlive the click of the attack.
    if (id == "disco" || id == "soul") play(CBass, [&](auto& n) {
        float weight = clamp01((n.key - 36) / 12);
        float pressure = id == "disco" ? 0.71f : 0.66f;
        n.vel = std::min(n.vel, pressure + 0.36f * (n.vel - pressure)) - 0.035f * weight;
        n.legato = (id == "disco" ? 0.14f : 0.26f) + 0.19f * weight;
    });
    if (id == "disco") {
        play(CHats, [](auto& n){ n.vel *= n.key == 46 ? 1.58f : 1.04f; });
        play(CBass, [](auto& n) {
            if (n.key >= 40) { n.dur = std::min(n.dur, 0.28f); n.vel *= 0.9f; }
            else if (n.beat == 0 || n.beat == 2) n.vel *= 1.05f;
        });
        balance(CSnare, 0.88f);
        balance(CComp, 0.87f);
        balance(CLead, 0.92f);
        shortChord(CComp, 0.16f);
        // Keep a sustained string line in the chorus and a shorter
        // response in the turn. No blanket of strings in the verse.
        play(CPad, [&](auto& n) {
            n.vel *= peak ? 1.02f : 0.83f;
            n.swell = 0.36f;
        });
        if (full && (turn || (peak && bar % 2)) && !active(CArp)) {
            reply(CArp, RArp, 2.5f, 0.31f, 0.62f, true);
            reply(CArp, RArp, 3, 0.46f, 0.68f, true);
        }
    } else if (id == "funk") {
        balance(CSnare, 0.87f);
        balance(CHats, 1.16f);
        balance(CLead, 0.91f);
        balance(CPad, 0.56f);
        play(CComp, [](auto& n) {
            n.dur = std::min(n.dur, 0.125f);
            n.vel *= n.mute ? 1.24f : 0.94f;
        });
        play(CBass, [](auto& n) {
            if (n.beat == 0) n.vel *= 1.065f;
            else if (n.dur > 0.1f) n.dur = std::min(n.dur, 0.39f);
        });
        // Second hand on the clavinet or organ. Interrupt the scratch
        // guitar only at the end of the phrase to leave room for brass.
        if (full && active(CComp) && !active(CComp2) && bar % 2 == 0) {
            reply(CComp2, RComp2, 0.75f, 0.19f, 0.68f);
            reply(CComp2, RComp2, 2.5f, 0.20f, 0.64f);
        }
        if (full && turn && !active(CStab)) {
            reply(CStab, RStab, 2.5f, 0.23f, 0.74f);
            reply(CStab, RStab, 3.25f, 0.24f, 0.68f);
        }
        if (turn && active(CStab)) play(CComp, [](auto& n){ if (n.beat >= 2.5f) n.vel *= 0.56f; });
    } else if (id == "soul") {
        balance(CSnare, 0.87f);
        balance(CLead, 0.85f);
        balance(CComp, 1.06f);
        play(CPerc, [](auto& n) {
            if (n.key == 54 && (n.beat == 1 || n.beat == 3)) {
                n.vel *= 1.32f;
                n.ms -= 5;
            }
        });
        // The snare and tambourine share beats two and four. The guitar
        // reinforces the same pulse in the verse. Horns answer the singer.
        if (full && active(CSnare) && !active(CComp2) && !turn) {
            reply(CComp2, RComp2, 1, 0.21f, 0.61f);
            reply(CComp2, RComp2, 3, 0.19f, 0.59f);
        }
        if (full && (turn || (peak && bar % 2)) && !active(CStab)) {
            reply(CStab, RStab, 2.5f, 0.34f, 0.65f);
            reply(CStab, RStab, 3, 0.82f, 0.7f);
        }
        play(CPad, [](auto& n){ n.swell = 0.39f; });
    } else if (id == "neosoul") {
        // The kick is the reference. The right hand keeps time just
        // ahead of a deliberately late backbeat and a rolled key chord.
        play(CHats, [](auto& n){ n.vel *= 1.12f; n.ms -= 4; });
        play(CSnare, [](auto& n){
            if (n.beat == 1 || n.beat == 3) { n.ms += 10; n.vel *= 0.88f; }
        });
        play(CComp, [&](auto& n){
            n.ms += 3.f + clampf((n.key - 51) * 0.74f, 0, 17);
            n.vel *= n.key >= 63 ? 1.12f : 1.045f;
        });
        balance(CBass, 0.91f);
        balance(CPad, 0.61f);
        balance(CLead, 0.95f);
        if (full && bar % 2 && !active(CComp2)) {
            reply(CComp2, RComp2, 2.25f, 0.37f, 0.52f, true);
            reply(CComp2, RComp2, 3, 0.62f, 0.59f, true);
        }
    } else if (id == "swing") {
        // Walking in four, accenting the foot hi-hat and the ride.
        // Leave the kick at feathering level under the upright bass.
        balance(CKick, 0.79f);
        balance(CSnare, 0.74f);
        balance(CLead, 0.88f);
        balance(CComp, 1.08f);
        shortChord(CComp2, 0.24f);
        play(CBass, [](auto& n){
            if (n.beat == std::floor(n.beat)) n.ms -= 3;
            else n.vel *= 0.85f;
        });
        if (full && turn && active(CComp) && !active(CStab)) {
            reply(CStab, RStab, 1.5f, 0.31f, 0.58f);
            reply(CStab, RStab, 2, 0.7f, 0.62f);
        }
    } else if (id == "jazzballad") {
        // Keep a two-feel bass and a brush sweep audible under the
        // tune. The piano can answer at the end of a long breath.
        balance(CKick, 0.74f);
        balance(CSnare, 0.76f);
        balance(CPad, peak ? 0.68f : 0.54f);
        balance(CComp, 1.06f);
        balance(CLead, slots[CLead].bank == "trumpet_mute" ? 0.78f : 0.89f);
        play(CHats, [](auto& n){ n.vel *= n.key == 39 ? 1.12f : 0.92f; });
        if (full && !active(CLead) && !active(CArp) && bar % 2 == 0) {
            // A two-bar exchange with the accompaniment in the bridge.
            // On the second bar leave the time to the drummer and bass.
            reply(CArp, RArp, 1.5f, 0.32f, 0.53f, true);
            reply(CArp, RArp, 2, 0.86f, 0.59f);
            reply(CArp, RArp, 3, 0.82f, 0.55f, true);
        } else if (full && active(CLead) && turn && !active(CArp)) {
            reply(CArp, RArp, 2.5f, 0.32f, 0.49f, true);
            reply(CArp, RArp, 3, 0.84f, 0.55f, true);
        }
    } else {
        balance(CPad, 0.54f);
        balance(CSnare, 0.86f);
        balance(CLead, 0.88f);
        balance(CBass, 0.83f);
        shortChord(CComp2, 0.22f);
        // Make a band hit out of a shared accent. The last bar before
        // the next eight leaves a beat for the soloist and the drummer.
        if (full && active(CBass) && active(CKick)) {
            play(CBass, [&](auto& n){
                if (std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& m){
                    return m.ch / 2 == CKick && m.beat == n.beat;
                })) n.vel *= 1.075f;
            });
            if (bar % 8 == 7) {
                std::erase_if(o.notes, [](const auto& n){
                    int ch = n.ch / 2;
                    return n.beat >= 3 && (ch == CBass || ch == CComp || ch == CComp2 || ch == CStab || ch == CKick);
                });
                for (int ch : {CBass, CComp, CComp2, CStab})
                    play(ch, [](auto& n){ n.dur = std::min(n.dur, 3 - n.beat); });
            }
        }
    }
}
} // namespace mg
