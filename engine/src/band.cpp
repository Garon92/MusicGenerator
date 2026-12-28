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
    palette(s, RComp2, {{"piano", 4}, {"rhodes", 2}});
    palette(s, RLead, {{"strings", 5}, {"brass", 2}, {"piano", 1}});
    palette(s, RPad, {{"strings", 1}});
    palette(s, RArp, {{"strings", 1}});
    // Offbeat hats and octave answers to a short bass note. The next
    // closed hit stops the open hat on each quarter.
    s.grooves = {
        kit(0, {{36,"X...x...X...x..."}, {42,"x.x.x...x.x.x..."}, {46,"......x.......x."}}),
        kit(1, {{36,"X...8...X...8..."}, {38,"....X.......X..."}, {42,"x...x...x...x..."}, {46,"..x...X...x...X."}}),
        kit(2, {{36,"X...X...X...X..."}, {38,"....X.......X..."}, {39,"....6.......7..."},
                {42,"xo..x...xo..x...|x...xo..x...xo.."}, {46,"..X...x...X...x.|..x...X...x...X."}})
    };
    s.percs = {
        kit(1, {{54,"..x.X.x...x.X.x."}}, true),
        kit(2, {{54,"x.x.X.x.x.x.X.x."}, {62,"..x..x....x..x..|..x..x.........."}, {64,".......x.x.....x"}}, true)
    };
    // Let the lower octave ring, then walk into the next root. Keep
    // the guitar's prominent upstrokes out of the way of those pickups.
    line(s, RBass, {"R-O.R.O.R-O.R.O.|R-O.R.O.5-7-O.a.", "R-O.r.O.R.O.5-O.|R-O.r.O.5-3-5.a.",
                    "R-O.R.O.R-O.5-7-|R-O.R-O.5..3R-a-", "R-O.5-O.R-O.r.O.|R-O.5-O.R.35O-a-"});
    line(s, RComp, {"..xm..X...xm..X.|..xm..X...X..mx.", "..x...X...xm..X.", "..X.mm.x..X...x."});
    line(s, RComp2, {"X--...x-X-------|..x---..X--..x..", "X------.X--...x-"});
    line(s, RLead, {"..x-X-------....", "X-----..x-X-----", "..X---x-X-------", "....X---..x-X---",
                    "X---..x---X-....", "..x-x-X-----x---"});
    line(s, RArp, {"........3---4---|3-----....2-----", "..3---4---3---..|2-------........"});
    line(s, RStab, {"....X.....x...X.", "........X..x..X.", "....X..........."});
    s.mix[MSide] = 0.09f;
    s.mix[MKick] = 1.10f;
    s.leap = 0.26f;
    s.mix[MBass] = 1.08f;
    s.crash = 0.24f;
    s.rise = 0;
}

void funk(Style& s) {
    palette(s, RBass, {{"bass_finger", 6}, {"bass_flat", 1}, {"bass_moog", 1}});
    palette(s, RComp, {{"gtr_funk", 5}, {"gtr_clean", 1}});
    palette(s, RComp2, {{"clav", 6}, {"organ", 1}, {"wurli", 1}});
    palette(s, RLead, {{"sax_tenor", 3}, {"brass", 2}, {"organ", 2}, {"gtr_clean", 2}});
    // The band comes down on the one. The kick follows two later
    // bass accents, leaving space for ghost strokes and the clavinet.
    s.grooves = {
        kit(0, {{36,"X.....x........."}, {38,"....x.......x..."}, {42,"x.x.x.x.x.x.x.x."}}),
        kit(1, {{36,"X.....x...x.....|X.....x...x..x.."}, {38,"....X..o.o..X...|...oX..o....X..o"},
                {42,"x.oxx.x.x.oxx.x.|x.x.x.oxx.x.x.ox"}}),
        kit(2, {{36,"X..o..x...x...x.|X.....x..ox..x.."}, {38,"....X..o.o..X..o|.o..X..o..o.X..."},
                {42,"xoxox.xoxoxoxo..|x.xoxoxox.oxo..."}, {46,"..............x."}})
    };
    s.percs = {kit(1, {{54,"....x.......x..."}}, true), kit(2, {{56,"x.....x...x.....|x.....x......x.."}}, true)};
    line(s, RBass, {"R--g..O.g.5..7O.|R--g..O..g5..Ra.", "R-gO..5.g.O..7g.|R-gO..5...r..35.",
                    "R-.g..rO.g5...R.|R-.g..rO..7..5a.", "R--g..5..gO..g7.|R--g..5..gO..3-5"});
    line(s, RComp, {".mXm.mxm.m.Xm.xm|.mXm..mX.m.xm..X", ".mxmm..X.m.xm.X.", "m.xm..Xm.m.xm..X|.mXm.mxm.m.X..x."});
    line(s, RComp2, {"...3..T...2..T..|...3..T..2...1..", "X..3...o..T..2..", "...1..3...T..2.."});
    line(s, RStab, {"X.....x...X.....", "..........X..x..", "X.....X.........", "......x...X...x."});
    line(s, RLead, {"X-....x...X.....", "...x..X......x..", "X..x..x-X-......", "X-....X..x-.....",
                    "......x..xX--...", "...X..x-x.......", "X..x..X........."});
    s.dens = 0.37f;
    s.leap = 0.23f;
    s.orn = 0.17f;
    s.mix[MRev] = 0.15f;
    s.mix[MBass] = 1.03f;
    s.crash = 0.17f;
}

void soul(Style& s, bool neo) {
    if (neo) {
        s.kits = {{"kit_rock", 3}, {"kit_jazz", 2}};
        palette(s, RComp, {{"rhodes", 4}, {"rhodes_dark", 5}, {"wurli", 2}});
        palette(s, RBass, {{"bass_flat", 6}, {"bass_finger", 2}, {"bass_moog", 1}});
        palette(s, RLead, {{"gtr_jazz", 4}, {"piano_soft", 3}, {"rhodes_dark", 2}, {"gtr_clean", 1}});
        palette(s, RArp, {{"piano_soft", 3}, {"rhodes_dark", 2}});
        palette(s, RPad, {{"organ_soft", 1}});
        s.grooves = {
            kit(0, {{36,"X......x........"}, {37,"....x.......x..."}, {42,"o.x.o.x.o.x.o.x."}}),
            kit(1, {{36,"X......x..x.....|X.....o.x.....x."}, {37,"....X.......7...|....7.......X..."},
                    {42,"x.oxx.x.x.oxx.xo|x.x.x.oxx.xox.x."}}),
            kit(2, {{36,"X......x..x..x..|X..x....x.x...x."}, {37,"....X..........."}, {38,".......o.o..8..o|.......o....8..."},
                    {42,"x.oxx.xox.oxx...|x.xox..xx.x.xo.."}, {46,"..............o."}})
        };
        // A sparse shaker behind the rim, leaving the pickup exposed.
        s.percs = {kit(2, {{70,"o.x...xo..x...x.|..x.o.x...xo..x."}}, true)};
        line(s, RBass, {"R----..5..7--.a.|R---..g.3---..5-", "R-----gR..5-..a.|R--5..g.R-----..",
                        "R--g...5..7--O..|R----.g.5---..a."});
        line(s, RComp, {"X------..x---...|..x-----..o--.x-", "X-----..o.x----.|...X------..x-..",
                        "..X------..x---.|X----..o..x-----", "X---..o..x----..|...X----..o..x--"});
        line(s, RComp2, {"...T--.....T--..|......2--..3....", ".....3-..2-...3-|...T-......T-..."});
        line(s, RArp, {"...........3.2..|................", ".......2.3......|.............2--"});
        line(s, RLead, {"...x-X-----.....", "..X----..x----..", "X----..x-X---...", ".x--x-X--.......",
                        "......x-X----.x-", "X--..x---..X--..", ".......x..X---.."});
        s.leap = 0.21f;
        s.orn = 0.25f;
        s.dens = 0.32f;
        progression(s, Dorian, {"i11", "i9", "IV13", "IV9sus4"});
        progression(s, Ionian, {"IVmaj9", "iii7", "ii9", "V13", "Imaj9", "vi9", "ii9", "V9sus4"}, 'b');
        s.crash = 0.10f;
        s.mix[MRev] = 0.29f;
        s.mix[MDly] = 0.13f;
    } else {
        s.kits = {{"kit_rock", 1}};
        palette(s, RBass, {{"bass_flat", 1}});
        palette(s, RComp, {{"piano", 3}, {"wurli", 5}, {"organ", 3}});
        palette(s, RComp2, {{"gtr_clean", 4}, {"gtr_funk", 3}});
        palette(s, RLead, {{"organ", 6}, {"sax_tenor", 2}, {"sax_alto", 1}});
        palette(s, RStab, {{"brass", 5}, {"brass_stab", 1}});
        palette(s, RPad, {{"organ_soft", 1}});
        s.grooves = {
            kit(0, {{36,"X.....o.x......."}, {42,"x.o.x.o.x.o.x.o."}, {38,"....x.......x..."}}),
            kit(1, {{36,"X.....x.x.......|X.....x.x.....x."}, {38,"....X.......X...|5...X...5...X..."}, {42,"x.o.X.x.x.o.X.x."}}),
            kit(2, {{36,"X.....x.x..x..x.|X..x..x.X.....x."}, {38,"6...X...5...X...|x...X...6...X..."},
                    {42,"x.x.X.x.x.x.X.x."}})
        };
        s.percs = {
            kit(1, {{54,"....X.......X...|..o.X.......X.o."}}, true),
            kit(2, {{54,"x.o.X.x.o.x.X.o.|x.x.X.o.x.x.X.x."}}, true)
        };
        line(s, RBass, {"R---3-5-R-..5-3-|R--r..3-5--.3-a-", "R-.r..3-5---O-7-|R---5-3-R..r..a-",
                        "R--.3-5-R-.37-a-|R---..5-3---R-a-", "R---..3-5-..7-O-|R-.g3-5-R--.5-a-", "6:R---3-5---a-"});
        line(s, RComp, {"X---..x-X---..x-|X-------..x-X-..", "X-----x-....X-..|X-----..x-X---..",
                        "X---x-..x---X-..|X-----x-..x---..", "6:X---x-X---x-"});
        line(s, RComp2, {"....T.......T...|....T.....o.T...", "....x.......T...", "6:......x....."});
        // stab() already selects the last bar of a phrase.
        line(s, RStab, {"........x-x-X---", "..x-X---....x-X-", "..........x-X---"});
        line(s, RLead, {"..x-X-----x-X-..", "X---..x-x-X-....", "..X-x-X---......", "X-x---..x-X-----",
                        "X-----x-x---....", "..x-X---x-x-X---", "6:..x-X---x-x-"});
        s.leap = 0.22f;
        s.orn = 0.24f;
        s.dens = 0.40f;
        progression(s, Ionian, {"I", "iii7", "IV", "iv6", "I/3", "vi7", "ii7", "V7"});
        progression(s, Ionian, {"I", "I/3", "IV", "I/3", "ii7", "IV", "I", "V7"});
        s.mix[MRev] = 0.24f;
        s.mix[MBass] = 1.01f;
        s.crash = 0.22f;
    }
}

void jazz(Style& s, bool ballad) {
    if (ballad) {
        palette(s, RComp, {{"piano_soft", 6}, {"gtr_jazz", 2}, {"rhodes_dark", 1}, {"piano", 2}});
        palette(s, RLead, {{"sax_tenor", 3}, {"trumpet_mute", 2}, {"piano", 4}, {"clarinet", 2}, {"gtr_jazz", 2}});
        palette(s, RArp, {{"vibes", 1}, {"piano_soft", 4}});
        // Key 139 selects a brush sweep from the kit, not a hand clap.
        s.grooves = {
            kit(0, {{139,"x...x...x...x..."}, {44,"....o.......o..."}}),
            kit(1, {{139,"x...x...x...x..."}, {44,"....o.......o..."}, {36,"o.......o......."}, {38,"....o.......o..."}}),
            kit(2, {{139,"x...x...x...x...|x...x...x...x.o."}, {44,"....x.......x..."},
                    {36,"o.......o......."}, {38,"......o.......o.|....o.....o....."}})
        };
        line(s, RBass, {"R-------5-----..|R-----------..a-", "R-------3-----a-|R-------5-------",
                        "R-----------..a-|R-------3---5---", "3:R---------a-"});
        line(s, RComp, {"X----------.o--.|..x-----..x-----", "..X--------.x---|X-------------..",
                       "X-------..x----.|....x-----..x---", "3:X-------..o-"});
        line(s, RArp, {"..............3.|2-----..........", "..........2.3---"});
        line(s, RLead, {"..x-X-------....", "X-----..x-x-X---", "X-----..x-X-----", "....X---x-----..",
                        "..x-X----.x---..", "X----------.x-x-", "..x-x-X---......", "3:..x-X-----x-"});
        s.orn = 0.30f;
        s.leap = 0.27f;
        s.mix[MRev] = 0.41f;
        s.mix[MDec] = 1.9f;
        s.mix[MKick] = 0.37f;
        s.crash = 0;
    } else {
        palette(s, RComp, {{"piano", 7}, {"gtr_jazz", 3}, {"vibes", 1}});
        palette(s, RStab, {{"brass", 4}, {"horns", 2}, {"brass_stab", 1}});
        palette(s, RLead, {{"sax_tenor", 5}, {"clarinet", 3}, {"sax_alto", 2}, {"trumpet", 2},
                           {"trumpet_mute", 1}, {"piano", 2}, {"vibes", 1}});
        // The second eighth is moved by warp(). Keep the skip beat
        // written straight so it follows the actual amount of swing.
        s.grooves = {
            kit(0, {{51,"x...X.x.x...X.x."}, {44,"....x.......x..."}}),
            kit(1, {{51,"x...X.x.x...X.x."}, {44,"....x.......x..."}, {36,"o...o...o...o..."}, {38,"......o.......o.|..o.......o....."}}),
            kit(2, {{51,"x...X.x.x...X.x.|x...X.x.x.x.X.x."}, {44,"....X.......X..."},
                    {36,"o...o...o...o..."}, {38,"..o.......x.....|......o.....x..."}})
        };
        line(s, RBass, {"walk", "3:R---5---3-a-"});
        line(s, RComp, {"..x---....X-....|....x-----....x-", "X-----x-....x-..|..x-....X---....",
                       "......x---X-....|x---....x-----x-", "x---....x-----x-|....x-....x-----", "3:..x-..X-....|....x-----..", "3:X---......x-|..x---..x-.."});
        line(s, RComp2, {"x...X...x...X...", "3:x...X...x..."});
        line(s, RStab, {"......x-....X---", "..x---........x-"});
        line(s, RLead, {"..x-X---x-x-X---", "X---..x-x---x-x-", "..x-X-x-..x-X---", "X-x-x-X-----....",
                        "X-----x-x-x-X-..", "....x-x-X---..x-", "..x-x-X---x-x-x-", "3:..x-X---x-x-"});
        progression(s, Ionian, {"I6", "vi7", "ii7", "V9", "iii7", "VI7b9", "ii9", "V13"});
        s.mix[MKick] = 0.43f;
        s.crash = 0.13f;
    }
}

void fusion(Style& s) {
    palette(s, RBass, {{"bass_finger", 4}, {"bass_flat", 2}});
    palette(s, RComp, {{"rhodes", 5}, {"wurli", 2}, {"organ", 2}, {"rhodes_dark", 1}});
    palette(s, RComp2, {{"gtr_clean", 4}, {"clav", 2}});
    palette(s, RLead, {{"gtr_lead", 6}, {"sax_tenor", 2}, {"rhodes", 2}, {"sax_alto", 1}});
    palette(s, RPad, {{"organ_soft", 2}, {"pad_warm", 1}});
    // A sixteenth-note 3+3+2 cell shared by the low instruments.
    // The second bar answers in 3+2+3. Keep the snare in four.
    s.grooves = {
        kit(0, {{36,"X..x..x.X.......|X..x.x..X......."}, {42,"x.xox.x.x.xox.x."}, {37,"....x.......x..."}}),
        kit(1, {{36,"X..x..x.X.....x.|X..x.x..X..x.x.."}, {38,"....X..o....X..o"}, {51,"x..x..x.x..x..x.|x..x.x..x..x.x.."},
                {44,"....x.......x..."}}),
        kit(2, {{36,"X..x..x.X..x..x.|X..x.x..X..x.x.."}, {38,"....X..o.o..X..o|....X..o....X..."},
                {51,"X..x..x.X..x..x.|X..x.x..X..x.x.."}, {44,"....X.......X..."}})
    };
    s.percs = {kit(2, {{70,"x.o.x.o.x.o.x.o."}}, true)};
    line(s, RBass, {"R--5..7.O--5..7.|R--5.7..O--5.3..", "R--O..5.R--3..7.|R--5.O..R--7.5..",
                    "R--3..5-R-.3..5.|R--3.5--7..5.3.."});
    line(s, RComp, {"X--...x-X-----x-|...X-x--..x--X--", "X--x--..X--x--x-|X----x--...x-X--"});
    line(s, RComp2, {"...T..x.....T...|...T.x.....T....", "......T....x..T.|.....T.....x.T.."});
    line(s, RLead, {"X--x..x-X-----..", "...x.x--X--x-x--", "X-----x-x--x..X-", "..xX--x-X-------",
                    "X--x-x--..x-X-..", "...x..X---..x-x-", "X---..x-x--x..x-"});
    line(s, RStab, {"X..x..X.........", "........X..x.x..", "........X..x..X."});
    progression(s, Dorian, {"i11", "i9", "IV13", "IV9", "i9", "bIIImaj9", "IV13", "IV13"});
    progression(s, Lydian, {"Imaj7#11", "II", "iii7", "II", "Imaj7#11", "II", "vi9", "II"}, 'b');
    s.crash = 0.32f;
    s.leap = 0.29f;
    s.orn = 0.24f;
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
    if (have.families || (metre != 4 && !(metre == 3 && book()[owner].id == "swing") &&
                         !(metre == 6 && book()[owner].id == "soul")) ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& id = book()[owner].id;
    const bool dance = id == "disco" || id == "funk" || id == "soul";
    const bool jazz = id == "swing" || id == "jazzballad";
    if (!dance && !jazz && id != "neosoul" && id != "fusion") return;
    const auto& section = form[sec];
    if (section.letter == 'e' && bar + 2 >= section.bars) return;
    const bool full = std::strchr("absdc", section.letter) || (dance && section.letter == 'p');
    const bool peak = section.peak >= 0, turn = bar % 4 == 3;
    const auto& changes = chordsAt(bar);
    const bool answer = bar % 2;
    Rng phrasing(combine(combine(pieceSeed, sec), bar + 0x62616e64));
    const float lift = phrasing.range(0.94f, 1.04f) * (turn ? 0.94f : 1.f);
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
    if (id == "soul" && metre == 6) {
        // A slow compound metre has two big beats. Keep the answering
        // triplet in the hand percussion and lay the snare behind four.
        balance(CLead, slots[CLead].bank.starts_with("sax") ? 0.79f : 0.91f);
        balance(CComp2, 0.78f);
        if (!full || have.rhythm == HalfTime || !slots[CKick].on || !slots[CSnare].on) return;
        std::erase_if(o.notes, [](const auto& n) {
            int ch = n.ch/2;
            return ch == CKick || ch == CSnare || ch == CHats || ch == CPerc;
        });
        note(o, CKick, 0, 0.60f, 36, 0.89f);
        if (answer || peak) note(o, CKick, 1, 0.36f, 36, 0.69f);
        if (peak && !turn) note(o, CKick, 2.5f, 0.36f, 36, 0.79f);
        note(o, CSnare, 1.5f, 0.41f, 38, 0.74f*lift, 11);
        if (turn) note(o, CSnare, 2.5f, 0.20f, 38, 0.45f, 4);
        if (slots[CHats].on) for (int i = 0; i < 6; ++i) {
            if (i == 4 && !peak) continue;
            note(o, CHats, i*0.5f, 0.22f, 42, (i%3 == 0 ? 0.65f : i%3 == 1 ? 0.40f : 0.53f)*lift);
        }
        if (slots[CPerc].on && spec.src[RPerc] == owner) {
            layer[RPerc] = 1;
            note(o, CPerc, 1.5f, 0.25f, 54, 0.54f, -6);
            if (peak || answer) note(o, CPerc, 1.5f, 0.32f, 39, 0.56f, 16);
            if (answer) note(o, CPerc, 2.5f, 0.16f, 54, 0.43f);
        }
        layer[RKick] = layer[RSnare] = 1;
        if (slots[CHats].on) layer[RHats] = 1;
        return;
    }
    // Place answers in gaps or under held notes. Avoid conflict with a
    // soloist changing notes, and keep both voices within the instrument.
    auto reply = [&](int part, Role role, float beat, float dur, float vel, bool single = false) {
        if (!slots[part].on || spec.src[role] != owner) return;
        auto& p = patches()[slots[part].patch];
        float start = warp(beat), end = warp(beat + dur);
        auto c = chordAt(changes, beat);
        int third = c.third < 0 ? 0 : c.third;
        int other = c.seventh < 0 ? c.fifth : c.seventh;
        // The horns move from an open fifth to the guide tones. Put
        // a single answer near the middle of the instrument's register.
        bool pickup = part == CStab && beat < 3;
        for (int degree : {pickup ? 0 : third, pickup ? c.fifth : other}) {
            if (single && degree != (beat >= 3 ? third : other)) continue;
            int k = production::registerAt(c.root + degree, std::max(p.lo, single ? 60 : 55));
            if (k > p.hi) continue;
            bool free = std::none_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                if (n.beat >= end || n.beat + n.dur <= start) return false;
                if (n.ch / 2 == part) return n.key == k;
                return n.ch / 2 == CLead && (n.beat >= start || std::abs(n.key - k) <= 1);
            });
            if (free) {
                layer[role] = 1;
                note(o, part, beat, dur, (float)k, vel * lift);
            }
        }
    };
    // Let one finger resolve a suspended fourth into the third while
    // the rest of the chord rings. Use the existing attack and release,
    // and leave a neighbour out if the melody or another finger owns it.
    auto suspension = [&](float hold) {
        if (!slots[CComp].on || spec.src[RComp] != owner) return;
        const auto& patch = patches()[slots[CComp].patch];
        const auto& c = changes.front().second;
        if ((c.third != 3 && c.third != 4) || c.eleventh == 18) return;
        for (auto& n : o.notes) {
            if (n.ch / 2 != CComp || n.beat > 0.75f || n.dur < hold + 0.28f ||
                mod((int)n.key - c.root, 12) != c.third) continue;
            float upper = n.key + 5 - c.third;
            if (upper > patch.hi || std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& m) {
                if (&m == &n || m.beat >= n.beat + hold || m.beat + m.dur <= n.beat) return false;
                int ch = m.ch / 2;
                return (ch == CLead || ch == CComp || ch == CComp2) && std::abs(m.key - upper) <= 1;
            })) continue;
            auto resolution = n;
            resolution.beat += hold;
            resolution.dur -= hold;
            resolution.vel *= 0.92f;
            n.key = upper;
            n.dur = hold * 0.91f;
            n.vel *= 0.88f;
            o.notes.push_back(resolution);
            return;
        }
    };
    // After an opening hook, let the bass player pick up the groove
    // with the drummer even when the arranger holds other players back.
    if (full && !active(CBass) && slots[CBass].on && spec.src[RBass] == owner &&
        (!section.openingHook || bar > 0) && (active(CKick) || (jazz && active(CHats)))) {
        layer[RBass] = 1;
        bass(o);
    }
    // Keep the open downbeat and soften the finger noise on pickups.
    // Flatwounds also have a velocity-dependent low-pass filter.
    if (dance || id == "neosoul" || id == "fusion") play(CBass, [&](auto& n) {
        if (n.vel < 0.4f || n.dur < 0.09f) return;
        float weight = clamp01((n.key - 36) / 12);
        float pressure = id == "soul" ? 0.68f : id == "neosoul" ? 0.63f : id == "funk" ? 0.80f : 0.72f;
        n.vel = std::min(n.vel, pressure + 0.36f * (n.vel - pressure)) - 0.035f * weight;
        n.legato = (id == "funk" ? 0.05f : id == "disco" ? 0.12f : 0.26f) + 0.19f * weight;
        if (slots[CBass].bank == "bass_finger") {
            n.legato += n.beat == 0 ? 0.15f : 0.32f;
            n.vel *= n.beat == 0 ? 0.96f : 0.92f;
        }
    });
    if (id == "disco") {
        play(CHats, [&](auto& n) {
            if (n.key == 46) {
                bool open = (n.beat >= 2) != answer;
                n.vel *= open ? (peak ? 1.22f : 1.14f) : (turn ? 0.90f : 1.01f);
                n.ms += open ? -4 : 2;
            } else n.vel *= 1.04f;
        });
        // The general bass player stays near the previous pitch. Make
        // room for an actual octave leap after a high pickup.
        if (active(CBass) && spec.stretch[RBass] == 1) {
            const auto& p = patches()[slots[CBass].patch];
            for (float beat : {0.f, 1.f, 2.f, 3.f}) {
                if (beat >= 2 && answer) break;
                NoteOut *low = nullptr, *high = nullptr;
                play(CBass, [&](auto& n) {
                    if (n.beat == beat) low = &n;
                    if (n.beat == warp(beat + 0.5f)) high = &n;
                });
                if (!low || !high || low->key != high->key || high->vel < 0.46f) continue;
                int root = production::registerAt((int)low->key, p.lo);
                if (root + 12 <= p.hi) { low->key = root; high->key = root + 12; }
            }
        }
        play(CBass, [&](auto& n) {
            if (n.beat == 0 || n.beat == 2) n.vel *= 1.05f;
            else if (n.key >= 40) {
                n.dur = std::min(n.dur, answer ? 0.24f : 0.32f);
                n.vel *= answer ? 0.98f : 0.93f;
            }
        });
        balance(CSnare, 0.84f);
        balance(CPerc, 0.84f);
        balance(CLead, 0.83f);
        balance(CArp, 0.82f);
        balance(CStab, 0.76f);
        play(CComp, [](auto& n) {
            const bool up = std::fmod(n.beat * 2, 1.f) > 0.3f;
            n.vel *= n.mute ? 0.89f : up ? 0.93f : 0.91f;
            n.dur = std::min(n.dur, up ? 0.115f : 0.22f);
        });
        // Keep a sustained string line in the chorus and a shorter
        // response in the turn. No blanket of strings in the verse.
        play(CPad, [&](auto& n) {
            n.vel *= peak ? 0.97f : 0.81f;
            n.swell = 0.36f;
        });
        // The high desk rises above the offbeat guitar, then leans
        // down into a long answer. Leave a bar free around the fill.
        if (full && !turn && (answer || peak || bar % 4 == 2) &&
            slots[CArp].on && spec.src[RArp] == owner && !active(CArp)) {
            const auto& p = patches()[slots[CArp].patch];
            const bool returning = (bar / 4 + section.turn) % 2;
            int pitch = nearestInMask((answer ? 77 : 70) - (returning ? 4 : 0), changes.front().second.mask());
            auto bow = [&](float beat, float dur, int steps, float vel) {
                const auto c = chordAt(changes, beat);
                pitch = stepInMask(nearestInMask(pitch, c.mask()), c.mask(), steps);
                while (pitch > std::min(p.hi, 82)) pitch -= 12;
                while (pitch < std::max(p.lo, 66)) pitch += 12;
                if (pitch > p.hi) return;
                for (auto& n : o.notes) if (n.ch / 2 == CLead && std::abs(n.key - pitch) <= 1 &&
                    n.beat < warp(beat + dur) && n.beat + n.dur > warp(beat)) return;
                layer[RArp] = 1;
                note(o, CArp, beat, dur, pitch, vel * lift, -9);
                o.notes.back().swell = steps < 0 ? -0.24f : 0.31f;
            };
            if (returning && answer) {
                bow(0.5f, 0.91f, 0, 0.58f);
                bow(1.5f, 1.94f, -1, 0.69f);
            } else if (answer) {
                bow(0, 1.85f, 0, 0.74f);
                bow(2, 0.90f, -1, 0.65f);
                bow(3, 0.91f, -1, 0.61f);
            } else {
                bow(1, 0.91f, 0, 0.62f);
                bow(2, 0.47f, 1, 0.66f);
                bow(2.5f, 1.46f, 1, 0.73f);
            }
        }
        // Let the walking bass answer the strings over the open hi-hat.
        // Keep the longer solo phrases in the instrumental break.
        if (full && turn && active(CBass) && active(CKick) && !spec.blend && section.letter != 's') {
            const float stop = bar % 8 == 3 ? 2 : 3;
            auto upper = [](int ch) { return ch == CArp || ch == CLead || ch == CCounter; };
            std::erase_if(o.notes, [&](const auto& n) { return upper(n.ch / 2) && n.beat >= stop; });
            for (auto& n : o.notes) if (upper(n.ch / 2)) n.dur = std::min(n.dur, stop - n.beat);
            if (!active(CArp)) layer[RArp] = 0;
            if (!active(CLead)) layer[RLead] = 0;
        }
    } else if (id == "funk") {
        balance(CSnare, 0.86f);
        balance(CHats, 1.11f);
        balance(CPerc, 0.71f);
        balance(CStab, 0.78f);
        balance(CLead, 0.81f);
        balance(CPad, 0.56f);
        // Bring the left hand up from the snare head into the accent.
        // The guitar leaves the muted return out of that sixteenth.
        if (full && active(CSnare) && spec.src[RSnare] == owner && spec.stretch[RSnare] == 1 &&
            have.rhythm != Steady && slots[CSnare].bank.starts_with("kit_")) {
            const float beat = answer ? 1.f : 3.f;
            const float tap = warp(beat - 0.25f);
            bool accent = false, busy = false;
            play(CSnare, [&](auto& n) {
                if (n.beat == beat && n.key == 38 && n.vel > 0.55f) accent = true;
                if (n.beat < beat && n.beat >= tap - 0.12f) busy = true;
            });
            if (accent && !busy && (turn || phrasing.chance(0.66f)))
                note(o, CSnare, beat - 0.25f, 0.15f, 38, turn ? 0.46f : 0.39f, -4);
            std::erase_if(o.notes, [&](auto& n) {
                return n.ch / 2 == CComp && n.mute && accent && n.beat == tap;
            });
        }
        play(CComp, [&](auto& n) {
            // Catch a few open strings on the accent, but release the
            // fretting hand quickly on the next muted return stroke.
            const bool accent = n.beat < 1 ? !answer : n.beat >= 2 && answer;
            n.dur = std::min(n.dur, accent ? 0.153f : 0.103f);
            n.vel *= n.mute ? 1.18f : accent ? 1.06f : 0.87f;
            n.ms -= 3;
        });
        shortChord(CComp2, 0.24f);
        balance(CComp2, 0.88f);
        if (full && section.letter != 's') play(CLead, [&](auto& n) {
            n.dur = std::min(n.dur, answer ? 0.84f : 0.60f);
            n.vel *= n.beat < 0.1f ? 1.09f : n.dur < 0.35f ? 0.85f : lift;
        });
        play(CBass, [&](auto& n) {
            if (n.beat == 0) {
                n.vel *= answer ? 0.99f : 1.065f;
                if (answer) {
                    n.mute = 0.18f;
                    n.dur *= 0.75f;
                }
            } else if (n.dur > 0.1f) {
                bool accent = n.beat == warp(1.5f) || (answer && n.beat == warp(2.5f));
                bool pop = n.key >= 43 && accent && (bar % 4 == 2 || turn);
                n.dur = std::min(n.dur, pop ? 0.17f : accent ? 0.39f : 0.26f);
                if (pop) {
                    n.legato = 0.08f;
                    n.ms -= 5;
                } else if (!accent && n.key < 42) {
                    n.mute = std::max(n.mute, turn ? 0.21f : 0.36f);
                    n.vel *= 0.87f;
                } else if (accent && bar % 4 == 0) {
                    // Hold the opening syncopation until the next finger
                    // actually stops the string, including a dead note.
                    float stop = std::min(beats, n.beat + 0.58f);
                    for (const auto& m : o.notes)
                        if (m.ch/2 == CBass && m.beat > n.beat) stop = std::min(stop, m.beat);
                    for (const auto& change : changes)
                        if (warp(change.first) > n.beat) stop = std::min(stop, warp(change.first));
                    n.dur = std::max(n.dur, stop - n.beat - 0.06f);
                }
            }
        });
        // Second hand on the clavinet or organ. Interrupt the scratch
        // guitar only at the end of the phrase to leave room for brass.
        if (full && active(CComp) && !active(CComp2) && bar % 2 == 0) {
            reply(CComp2, RComp2, 0.75f, 0.19f, 0.68f);
            reply(CComp2, RComp2, 2.5f, 0.20f, 0.64f);
        }
        if (full && turn && !active(CStab)) {
            reply(CStab, RStab, 2.5f, 0.23f, 0.69f);
            reply(CStab, RStab, bar % 8 == 3 ? 3.25f : 3.5f, peak ? 0.31f : 0.18f, 0.61f);
        }
        if (turn && active(CStab)) play(CComp, [](auto& n){ if (n.beat >= 2.5f) n.vel *= 0.56f; });
    } else if (id == "soul") {
        play(CSnare, [&](auto& n) {
            n.vel *= n.beat == 1 || n.beat == 3 ? 0.84f : 0.50f;
            n.ms += 6;
        });
        balance(CLead, slots[CLead].bank.starts_with("sax") ? 0.72f : 0.86f);
        balance(CComp, 1.06f);
        balance(CComp2, 0.81f);
        // Keep the tambourine leaning into the backbeat in a sparse
        // verse. On the answer let the hand clap land just behind it.
        if (full && active(CSnare) && slots[CPerc].on && spec.src[RPerc] == owner) {
            for (float beat : {1.f, 3.f}) {
                auto has = [&](int key) {
                    return std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                        return n.ch / 2 == CPerc && n.beat == beat && n.key == key;
                    });
                };
                layer[RPerc] = 1;
                if (!has(54)) note(o, CPerc, beat, 0.28f, 54, 0.57f);
                if ((answer || peak) && !has(39)) note(o, CPerc, beat, 0.31f, 39, 0.66f * lift, 15);
            }
        }
        balance(CCounter, 0.78f);
        if (full && !answer) suspension(peak ? 0.48f : 0.26f);
        play(CPerc, [](auto& n) {
            if (n.key == 54 && (n.beat == 1 || n.beat == 3)) {
                n.vel *= 1.06f;
                n.ms -= 7;
            } else n.vel *= 0.80f;
        });
        // The guitar and tambourine share two and four. Give an
        // instrumental response the end of alternate vocal phrases.
        if (full && active(CSnare) && !active(CComp2) && !turn && (!answer || peak)) {
            reply(CComp2, RComp2, 1, 0.21f, 0.67f);
            reply(CComp2, RComp2, 3, 0.19f, 0.64f);
        }
        shortChord(CComp2, 0.19f);
        if (full && !active(CPad) && (!answer || !turn) && spec.src[RPad] == owner && slots[CPad].on) {
            // A gospel organ holds the third and fifth through the
            // handoff from the keyboard's suspension to the horns.
            for (size_t j = 0; j < changes.size(); ++j) {
                const auto& [at, c] = changes[j];
                const auto end = j + 1 == changes.size() ? beats : changes[j + 1].first;
                for (int degree : {c.third < 0 ? 0 : c.third, c.fifth}) {
                    int pitch = production::registerAt(c.root + degree, 53);
                    layer[RPad] = 1;
                    note(o, CPad, at, (end - at) * (answer ? 0.48f : 0.91f), pitch, 0.69f * lift);
                }
            }
        }
        if (full && answer && slots[CStab].on && spec.src[RStab] == owner) {
            play(CLead, [](auto& n) {
                if (n.beat < 2.25f) n.dur = std::min(n.dur, 2.25f - n.beat);
            });
            if (!active(CStab)) {
                reply(CStab, RStab, turn ? 2.5f : 2, turn ? 0.36f : 0.77f, 0.67f);
                reply(CStab, RStab, 3, turn ? 0.91f : 0.44f, 0.72f);
            }
        }
        // Only carry a common tone across the bar. A changing harmony
        // releases the section before the organ takes over.
        if (active(CStab)) {
            const auto next = chordsAfter().front().second.mask();
            play(CStab, [&](auto& n) {
                float high = clamp01((n.key - 55) / 13);
                n.ms += 11 * high - 4;
                n.vel *= 1.04f - 0.14f * high;
                n.legato = 0.22f + 0.23f * high;
                if (turn && n.beat == 3 && bar + 1 < section.bars &&
                    (next & (1u << mod((int)n.key, 12))) && slots[CStab].bank == "brass") {
                    n.dur = 1.47f - 0.24f * high;
                    n.swell = -0.41f;
                } else n.dur *= 1 - 0.17f * high;
            });
        }
        play(CPad, [](auto& n){ n.swell = 0.32f; n.vel *= 0.88f; });
    } else if (id == "neosoul") {
        // The kick is the reference. The right hand keeps time just
        // ahead of a deliberately late backbeat and a rolled key chord.
        float drag = (answer ? 14.f : 10.f) * std::min(1.f, 98.f / (float)o.bpm);
        play(CHats, [](auto& n){ n.vel *= 1.08f; n.ms -= 4; });
        play(CSnare, [&](auto& n){
            if (n.beat == 1 || n.beat == 3) {
                n.ms += drag + (n.beat == 3 ? 5 : 0);
                bool lateAccent = (n.beat == 3) != answer;
                n.vel *= (n.key == 37 ? 0.81f : 0.77f) * (lateAccent ? 1.f : 0.86f);
            }
        });
        play(CComp, [&](auto& n){
            n.ms += n.beat < 0.75f ? 5.f + drag : drag * 0.65f;
            n.vel *= n.key >= 63 ? 1.055f : 1.08f;
        });
        if (full && bar % 4 != 2 && phrasing.chance(0.6f)) suspension(answer ? 0.24f : 0.42f);
        balance(CBass, 0.96f);
        balance(CPad, 0.61f);
        balance(CArp, 0.73f);
        balance(CLead, 0.88f);
        balance(CComp2, 0.78f);
        balance(CCounter, 0.66f);
        if (full && bar % 2 && !active(CComp2)) {
            reply(CComp2, RComp2, 2.25f, 0.37f, 0.52f, true);
            reply(CComp2, RComp2, 3, 0.62f, 0.59f, true);
        }
    } else if (id == "swing") {
        // Walking in four, accenting the foot hi-hat and the ride.
        // Leave the kick at feathering level under the upright bass.
        if (metre == 3) {
            // The generic waltz loses the pedal and accents the snare
            // on two. Put the accent on the foot and skip into three.
            balance(CKick, 0.41f);
            balance(CSnare, 0.46f);
            if (active(CHats) && spec.src[RHats] == owner) {
                std::erase_if(o.notes, [&](const auto& n) {
                    return n.ch / 2 == CHats && n.key == 51 && n.beat == warp(0.5f);
                });
                note(o, CHats, 1, 0.23f, 44, 0.61f * lift, -4);
                if (answer) note(o, CHats, 2, 0.22f, 44, 0.50f * lift, -4);
            }
        } else {
            balance(CKick, 0.79f);
            balance(CSnare, 0.74f);
        }
        // Only the soloist's quarter-note attacks sit behind the ride.
        // Catch up at the swung eighth so the two hands meet there.
        play(CLead, [&](auto& n) {
            if (std::abs(n.beat - std::round(n.beat)) < 0.01f) {
                n.ms += 0.038f * (60000.f / (float)o.bpm) * spec.s8;
            } else n.vel *= n.dur < 0.43f ? 0.94f : 1.035f;
            n.vel *= slots[CLead].bank.starts_with("trumpet") ? 0.74f : 0.86f;
            if (n.dur > 0.84f) {
                n.vel *= 1 - 0.17f * clamp01((n.key - 69) / 10);
                if (answer || n.beat >= 2) n.swell = -0.32f;
            }
        });
        balance(CStab, 0.71f);
        play(CHats, [](auto& n) {
            n.vel *= n.key == 51 && n.beat != std::floor(n.beat) ? 1.65f : 1.30f;
        });
        if (slots[CComp].bank == "gtr_jazz") {
            shortChord(CComp, 0.36f);
            balance(CComp, 0.70f);
        } else balance(CComp, 1.025f);
        balance(CComp2, 0.80f);
        balance(CCounter, 0.70f);
        shortChord(CComp2, 0.24f);
        if (metre == 4 && active(CBass) && spec.src[RBass] == owner && spec.stretch[RBass] == 1) {
            // Start a quiet phrase in two. Keep walking into the next
            // chord and let the ride mark the unplayed quarter notes.
            bool inTwo = !peak && changes.size() == 1 && bar % 4 < 2 &&
                         (section.letter == 'i' || section.letter == 'c' ||
                          (section.letter == 'a' && bar % 8 < 2));
            if (inTwo) {
                std::erase_if(o.notes, [answer](const auto& n) {
                    return n.ch/2 == CBass && n.beat != 0 && n.beat != 2 && !(answer && n.beat >= 3);
                });
            }
            const auto& p = patches()[slots[CBass].patch];
            std::vector<NoteOut*> walk;
            play(CBass, [&](auto& n){ walk.push_back(&n); });
            std::sort(walk.begin(), walk.end(), [](auto a, auto b){ return a->beat < b->beat; });
            for (size_t i = 0; i < walk.size(); ++i) {
                auto& n = *walk[i];
                auto* next = i + 1 < walk.size() ? walk[i + 1] : nullptr;
                const float space = (next ? next->beat : beats) - n.beat;
                if (n.beat != std::floor(n.beat)) {
                    // A weak repeated pluck can lead by a semitone into
                    // the next step. Preserve written harmonic changes.
                    if (i && next && walk[i - 1]->key == n.key && std::abs(n.key - next->key) >= 2 &&
                        changes.size() == 1 && phrasing.chance(0.65f)) {
                        n.key = next->key + (n.key < next->key ? -1 : 1);
                        n.vel *= 1.08f;
                        n.legato = 0.46f;
                    } else {
                        n.vel *= 0.79f;
                        n.mute = 0.28f;
                    }
                    continue;
                }
                bool foot = n.beat == 1 || n.beat == 3;
                bool arrive = n.beat == 0 || (changes.size() > 1 && n.beat == 2);
                if (inTwo && n.beat == 2 && space > 1) {
                    // A long passing note is exposed in two. Aim for
                    // the fifth or the third instead, near the first note.
                    const auto& c = changes.front().second;
                    int degree = c.third > 0 && bar % 8 == 4 ? c.third : c.fifth;
                    int target = production::registerAt(c.root + degree, std::max(p.lo, (int)walk.front()->key - 5));
                    if (target <= p.hi) n.key = target;
                }
                const bool shortStep = !arrive && (turn || (foot && !answer && n.beat == 1));
                const float length = space > 1 ? (answer ? 1.47f : 1.76f) :
                                     shortStep ? 0.68f : foot ? 0.85f : 0.95f;
                n.dur = inTwo || changes.size() == 1 ? std::min(space - 0.04f, length) : std::min(n.dur, length);
                n.ms += foot ? -6 : arrive ? 1 : -2;
                n.legato = shortStep ? 0.10f : arrive ? 0.18f : 0.37f;
                n.vel *= arrive ? 1.f : shortStep ? 0.84f : foot ? 0.93f : 0.90f;
            }
        }
        if (full && turn && active(CComp) && !active(CStab)) {
            reply(CStab, RStab, 1.5f, 0.31f, 0.58f);
            reply(CStab, RStab, 2, 0.7f, 0.62f);
        }
        // Answer in the upper hand when the soloist leaves a whole
        // beat free. Quote the last pitch, then take the nearest guide
        // tone into the next chord. Don't cover a written piano pickup.
        if (metre == 4 && full && answer && !turn && active(CLead) && active(CComp) &&
            spec.src[RComp] == owner && slots[CComp].bank == "piano" && changes.size() == 1) {
            const NoteOut* last = nullptr;
            play(CLead, [&](auto& n){ if (!last || n.beat > last->beat) last = &n; });
            bool free = last->beat + last->dur <= 3.05f;
            play(CComp, [&](auto& n){ if (n.beat >= 3 || (n.key >= 65 && n.beat + n.dur > 3)) free = false; });
            if (free) {
                const auto& c = changes.front().second;
                int first = nearestInMask((int)clampf(last->key, 63, 74), c.mask());
                int second = stepInMask(first, c.mask(), bar % 8 == 1 ? -1 : 1);
                note(o, CComp, 3, 0.46f, first, 0.65f * lift, 8);
                note(o, CComp, 3.5f, 0.42f, second, 0.58f * lift, -3);
            }
        }
        // The rhythm player and the horns answer a sustained note
        // without playing the soloist's pitch again in their top voice.
        for (int ch : {CComp, CStab}) play(ch, [&](auto& n) {
            for (const auto& m : o.notes) {
                if (m.ch / 2 != CLead || m.beat >= n.beat + n.dur || m.beat + m.dur <= n.beat) continue;
                if (std::abs(m.key - n.key) <= 2) {
                    n.vel *= 0.58f;
                    n.dur = std::min(n.dur, 0.23f);
                    break;
                }
            }
            if (ch == CStab) {
                n.legato = 0.36f;
                n.ms += (n.key - 60) * 0.85f;
            }
        });
    } else if (id == "jazzballad") {
        // Keep a two-feel bass and a brush sweep audible under the
        // tune. The piano can answer at the end of a long breath.
        balance(CKick, 0.74f);
        balance(CSnare, 0.76f);
        balance(CPad, peak ? 0.51f : 0.43f);
        balance(CArp, 0.80f);
        balance(CCounter, 0.65f);
        play(CComp, [&](auto& n) {
            if (n.vel > 0.66f) n.vel = 0.66f + (n.vel - 0.66f) * 0.45f;
            else n.vel = lerp(n.vel, 0.61f, 0.18f);
            if (slots[CComp].bank.starts_with("piano") || slots[CComp].bank.starts_with("rhodes")) {
                bool upper = std::none_of(o.notes.begin(), o.notes.end(), [&](const auto& m) {
                    return m.ch / 2 == CComp && m.beat == n.beat && m.key > n.key;
                });
                n.vel *= upper ? 1.05f : n.key < 52 ? 0.93f : 0.83f;
                if (!upper && n.dur > 0.8f) n.dur *= turn ? 0.79f : 0.92f;
            }
        });
        play(CLead, [&](auto& n) {
            n.vel *= slots[CLead].bank == "trumpet_mute" ? 0.71f : slots[CLead].bank.starts_with("sax") ? 0.80f : 0.87f;
            if (n.dur > 1.3f) {
                n.ms += answer ? 7.f : 12.f;
                n.swell = answer ? -0.37f : 0.29f;
            }
        });
        play(CHats, [](auto& n){
            n.vel *= n.key != 39 ? 0.89f : n.beat == 0 || n.beat == 2 ? 1.03f : 0.83f;
        });
        if (full && !active(CLead) && !active(CArp) && bar % 2 == 0) {
            // A two-bar exchange with the accompaniment in the bridge.
            // On the second bar leave the time to the drummer and bass.
            reply(CArp, RArp, 1.5f, 0.32f, 0.53f, true);
            reply(CArp, RArp, 2, 0.86f, 0.59f);
            reply(CArp, RArp, 3, 0.82f, 0.55f, true);
        } else if (full && active(CLead) && answer && !active(CArp)) {
            reply(CArp, RArp, 2.5f, 0.32f, 0.49f, true);
            reply(CArp, RArp, 3, 0.84f, 0.55f, true);
        }
    } else {
        balance(CPad, 0.54f);
        balance(CSnare, 0.85f);
        balance(CLead, 0.89f);
        balance(CBass, 0.88f);
        balance(CStab, 0.72f);
        balance(CComp2, 0.81f);
        balance(CCounter, 0.69f);
        shortChord(CComp2, 0.23f);
        if (slots[CLead].patch == patchIndex("gtr_lead")) play(CLead, [&](auto& n) {
            const bool held = n.dur * 60 / o.bpm > 0.32;
            n.vel *= (held ? 0.97f : 0.89f) * (1 - 0.17f * clamp01((n.key - 70) / 11));
            if (!held) return;
            n.arc = 0.56f;
            n.swell = turn || n.beat >= 2 ? -0.30f : 0.13f;
            const NoteOut* previous = nullptr;
            for (const auto& m : o.notes) if (m.ch == n.ch && m.beat < n.beat &&
                (!previous || m.beat > previous->beat)) previous = &m;
            if (previous && !n.slide && n.key > previous->key && n.key - previous->key <= 3 &&
                previous->beat + previous->dur + 0.19f >= n.beat) {
                n.slide = std::max(-1.35f, previous->key - n.key);
                n.slideTime = answer ? 0.14f : 0.085f;
                n.legato = 0.34f;
            }
        });
        // Make a band hit out of a shared accent. The last bar before
        // the next eight leaves a beat for the soloist and the drummer.
        if (full && active(CBass) && active(CKick)) {
            play(CBass, [&](auto& n){
                if (std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& m){
                    return m.ch / 2 == CKick && m.beat == n.beat;
                })) n.vel *= 1.075f;
            });
            // An octave line for the second guitarist or clavinet. Read
            // the actual bass pitches after its pickups and substitutions,
            // including the shorter middle group in alternate bars.
            if (slots[CComp2].on && spec.src[RComp2] == owner && spec.src[RBass] == owner &&
                spec.stretch[RBass] == 1 && (bar % 4 < 2 || (turn && peak))) {
                const auto& guitar = patches()[slots[CComp2].patch];
                const float end = turn ? 3.f : 2.f;
                std::erase_if(o.notes, [end](const NoteOut& n) { return n.ch / 2 == CComp2 && n.beat < end; });
                for (float at : {0.f, 0.75f, answer ? 1.25f : 1.5f, 2.f, 2.75f}) {
                    if (at >= end) break;
                    auto low = std::find_if(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                        return n.ch / 2 == CBass && n.beat == warp(at) && n.vel > 0.34f;
                    });
                    if (low == o.notes.end()) continue;
                    float k = low->key + 24;
                    if (k < guitar.lo) k += 12;
                    if (k > guitar.hi) continue;
                    layer[RComp2] = 1;
                    note(o, CComp2, at, at == 0 || at == 2 ? 0.59f : 0.20f, k,
                         (at == 0 || at == 2 ? 0.72f : 0.62f) * lift, -3);
                }
            }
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
