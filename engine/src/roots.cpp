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
    palette(s, RBass, {{"bass_upright", 5}, {"bass_flat", 2}});
    s.mix[MBass] = 0.94f;
    palette(s, RLead, {{"trumpet", 6}, {"sax_alto", 2}, {"trumpet_mute", 1}, {"sax_tenor", 1}});
    palette(s, RStab, {{"brass", 5}, {"brass_stab", 1}});
    palette(s, RComp, {{"piano", 4}, {"piano_bright", 3}});
    palette(s, RComp2, {{"gtr_nylon", 1}});
    // Consistent 2-3 son clave across the verse and the louder bell section.
    constexpr auto clave = "....6...5.......|6.....5.....6...";
    s.percs = {
        groove(0, {{75, clave}, {70, "5.3.4.3.5.3.4.3."}}, true),
        groove(1, {{75, clave}, {63, "4.3...4.5.3.....|5.3...4...4....."}, {62, "....7..........."},
                   {64, "............7.6."}, {60, "..4...3...5...3.|..5...3...4....."}}, true),
        groove(2, {{75, clave}, {63, "5.3...4.5.4.....|5.3...4...5....."}, {62, "....7..........."},
                   {64, "............7.6.|........6...7.5."}, {56, "5...3.4.5...3.4.|5.....4.5...4..."},
                   {61, "......5...4.....|..4.......5....."}}, true)
    };
    s.hatPhrases.clear();
    s.grooves = {groove(1, {{53, "4...3.4...3.4...|4.....4.3...4.3."}}),
                 groove(2, {{44, "....4.......4..."}})};
    phrases(s, RBass, {"......5---..R---", "..R-..5---..R---|......5---..R---", "......5---..R---|..3-..5---..R---"});
    phrases(s, RComp, {"..T.X...T.1...T-|X...1.T...T.x.2.", "..T.x...X...1.T-|..T...x.2.T...x-",
                       "1.3.X...2.3...T-|X...1.3...T.x.2.", "..T.1.3.X...T.x-|..1.3.X...T...x-"});
    phrases(s, RLead, {"..X-x--.X-x-x---", "X--x..X-..x-X-..", "....X-x-x-X--.x-", "X-x-X---..X-x-..",
                       "..X-.xx-X----.x-", "X---..x-X-..x-X-", "..x-X--x..x-x-X-"});
    phrases(s, RStab, {"....X---x.......|X.....x.....X...", "....X...x.......|......X.....x..."});
    s.crash = 0.1f;
    s.fill = Fill::None;
    s.sig[RPerc] = 1;
}

void brazil(Style& s, bool samba) {
    palette(s, RComp, {{"gtr_nylon", 1}});
    s.hatPhrases.clear();
    s.rimPhrases.clear();
    s.fill = Fill::None;
    if (samba) {
        // Two pairs of surdo beats in each bar. The first is higher
        // and damped, the second is open. Leave room for the agogô.
        s.s16 = 0;
        s.grooves = {
            groove(0, {{36, "....x.......x..."}, {45, "o.......o......."}}),
            groove(1, {{36, "....8......37...|...37.......8..3"}, {45, "5.......4......."}, {44, "....4.......4..."}}),
            groove(2, {{36, "...38......37..3|....8..3...37..."}, {45, "5.......5......."},
                       {38, "5236423542356235|423552364.355236"}, {44, "....4.......5..."}})
        };
        // The soft second and third subdivisions join the adjacent
        // accents. Split the two directions of the shaker between takes.
        constexpr auto down = "X.4.6.3.X.4.7.3.";
        constexpr auto up = ".3.5.3.6.3.5.3.6";
        s.percs = {
            groove(0, {{70, down}, {71, up}}, true),
            groove(1, {{70, down}, {71, up}, {63, "...4..5....5.4..|.4.5...4..5..4.5"},
                       {67, "..4...3.........|.........4.3..4."}, {68, "5.......4.......|....4..........3"}}, true),
            groove(2, {{70, down}, {71, up}, {54, "5..4..5....4.5..|.3.4...5..5..4.5"},
                       {67, "..4...3..4...4..|...3..4..4.3..4."}, {68, "5.......4.......|.4......4......."},
                       {62, ".....45......3..|.4...35.....4.5."}}, true)
        };
        phrases(s, RBass, {"R-..5---R-..5---|R-.r5---R-..5--a", "R-..5---R-.35---|R-..5---3-..5-a-",
                           "R-.r5---R-..5--r|R-..5--rR-..3---"});
        phrases(s, RComp, {"X..x.Tx.X..x.T..|.x.X..T.x.T..x.X", "X..T.x.X..x..T.x|.T.x..X..T.x..x.",
                           "x.TX.x.T.X.T..X.|.T.x..T.X..x.T.x"});
        phrases(s, RLead, {".x.X--x--x.X-x-.|X--x.x-X---..x-.", "X--x.xx-X--x..x-|.x.X-.x--X---...",
                           "...X-xx-X--x-x-.", "X-xx.X--..x-X-..", ".x-x--X-..x-.X-.", "X--x-.x-X---...."});
        palette(s, RLead, {{"clarinet", 4}, {"flute", 3}, {"trumpet", 2}});
        palette(s, RBass, {{"bass_upright", 3}, {"bass_flat", 2}});
        s.leap = 0.27f;
        s.crash = 0.04f;
        s.mix[MKick] = 0.93f;
    } else {
        // Bossa shares the low pulse but gives the fingers a different
        // rhythm. The bass alternates below a syncopated nylon guitar.
        palette(s, RBass, {{"bass_upright", 6}, {"bass_flat", 2}});
        palette(s, RLead, {{"sax_tenor", 3}, {"flute", 2}, {"piano", 3}, {"trumpet_mute", 2}});
        palette(s, RComp2, {{"piano", 2}, {"rhodes", 1}});
        s.kits = {{"kit_brush", 4}, {"kit_jazz", 1}};
        s.grooves = {
            groove(0, {{42, "3.2.4.2.3.2.4.2."}, {36, "o.....2.o.....2."}, {37, "4.....3.....4...|....3.....4....."}}),
            groove(1, {{42, "4.3.5.3.4.3.5.3."}, {36, "5.....3.5.....3."}, {37, "5.....4.....5...|....4.....5....."}}),
            groove(2, {{42, "5.3.6.3.5.3.6.4."}, {36, "6.....4.6.....4."}, {37, "6.....5.....6...|....4.....6...3."}})
        };
        s.percs = {groove(1, {{70, "4...3...4...3..."}, {71, "..3...3...3...3."}}, true),
                   groove(2, {{70, "5...4...5...4..."}, {71, "..3...4...3...4."}}, true)};
        phrases(s, RBass, {"R-----..5-----..", "R-----r.5-----..", "R-----..5-----R-|R-----..5-----.."});
        phrases(s, RComp, {"X-----x-----x---|....x-----x---x-", "X---x-x---x-----|X-----x-----x---",
                           "X-----x-..x---x-|....x---X-----x-", "X---..x-----x---|..x---x---x---x-"});
        phrases(s, RLead, {"..x-X-----..x-x-|..X-----x---....", "X---..x---x---x-|X------...x-x-..",
                           "....x-X---x---x-", "..x---X-----x-..", "X----.x-x---..x-", "..x-x-x---X---.."});
        s.leap = 0.23f;
        s.mix[MKick] = 0.54f;
        s.mix[MRev] = 0.32f;
        s.crash = 0;
    }
}

void caribbean(Style& s, bool dub) {
    palette(s, RBass, {{"bass_flat", 1}});
    palette(s, RComp, {{"gtr_clean", 1}});
    palette(s, RComp2, {{"organ", 1}});
    palette(s, RLead, {{"sax_tenor", 3}, {"trumpet_mute", 2}, {"organ", 3}, {"harmonica", 1}});
    s.kits = {{"kit_rock", 1}};
    s.rimPhrases.clear();
    s.hatPhrases.clear();
    s.fill = Fill::None;
    s.grooves = {
        groove(0, {{36, "........x......."}, {37, "........x......."}, {42, "..5...6...5...6."}}),
        groove(1, {{36, "........X......."}, {37, "........X.......|........X......3"},
                   {42, "4.6.3.734.6.4.7.|4.633.7.4.635.7."}}),
        groove(2, {{36, "........X......."}, {37, "........X.....3.|.....3..X......."},
                   {42, "4.734.6.4.735.64|4.7.4..34.635.7."}, {46, "................|......5........."}})
    };
    s.percs = {groove(1, {{63, ".....4.......3..|...4.........4.."}, {61, "..........4.....|......5.......4."}}, true),
               groove(2, {{63, "...4...3.....4..|...3.4.....3...."}, {61, "......5...4.....|......4.......5."},
                          {70, "..5...4...4...5."}}, true)};
    phrases(s, RComp2, {".o.T.o.T.o.T.o.T|.o.T...T.o.T...o", ".o.T...o.o.T.o.T|.o.T.o.T.o.T...."});
    if (dub) {
        phrases(s, RBass, {"R-----..5---..3-|R------...5-R---", "..R---5-R-----..|R-------....3-5-",
                           "R---..5-R-----..|..R---5-..3-R---"});
        phrases(s, RLead, {"..X-----..x-....|....x-X-----....", "....X---x-......", "X-----..x-x-...."});
        phrases(s, RComp, {"..X.......x.....|......x.........", "......x.......x.|..X............."});
        palette(s, RPad, {{"organ_soft", 1}});
        s.mix[MBass] = 1.48f;
        s.air = 0.09f;
        s.vinyl = 0.04f;
    } else {
        phrases(s, RBass, {"R---..5-R---3-..|R---..5-..3-5-a-", "..R---5-....5-R-|R-----..5-3-....",
                           "R----.5-R---..3-|R---..5-..7-5-..", "..R-R---5-..3---|R-----..5---3-5-"});
        phrases(s, RComp, {"..X...x...X...x.|..x...X...x...X.", "..X...x...X...x.|..x...X...x...xo"});
        phrases(s, RLead, {"..X---x-..x-X-..|....x-X---x-....", "X--x..X-..x---..|..X-----....x-x-",
                           "....x-x-X---..x-", "..X---x-x---....", "X---..x-..X-x-..", "......X-x---x-X-"});
        s.kind = LeadKind::Riff;
        s.leap = 0.21f;
        s.mix[MDly] = 0.22f;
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
            s.hatPhrases.clear();
            s.grooves = {
                groove(0, {{36, "X...x...X...x..."}, {38, "...x..x....x..x."}}),
                groove(1, {{36, "X...x...X...x..."}, {38, "...X..x....X..x."}, {42, "..x...x...x...x."}}),
                groove(2, {{36, "X...X...X...X..."}, {38, "...X..x....X..X."}, {42, "o.x.o.xoo.x.o.xo"}})
            };
            s.percs = {groove(1, {{70, "..4...5...4...5."}}, true),
                       groove(2, {{70, "3.5.3.5.3.5.3.5."}, {62, "......4.......5.|...4..5........4"},
                                  {64, "........5.......|........5...4..."}}, true)};
            palette(s, RLead, {{"gtr_nylon", 5}, {"lead_soft", 2}, {"pluck_soft", 2}});
            palette(s, RComp, {{"synth_stab", 3}, {"gtr_nylon", 4}, {"piano", 2}});
            palette(s, RArp, {{"gtr_nylon", 2}, {"pluck_soft", 2}});
            phrases(s, RArp, {"...2..3....2..1.|......2....3....", "..3...1....2....|...3..1.......2."});
            phrases(s, RBass, {"R-----R-R---..5-|R-----R-R----.O-", "R--..5--R-----..|R-----R-R--...5-",
                               "R-----R-R--...O-|R--...R-R---..5-"});
            phrases(s, RComp, {"X--T..x-...T.x..", "X..x..T.X..x..T.", "..T...x...T...x."});
            phrases(s, RLead, {"X--x..X-..x-x---|...X--x-..x---..", "X---..x-X--x--x-", "..Xx..x-...X--x-",
                               "X--x--x-X---..x-|...X--x-X---....", "X----.x-..x--x--"});
            s.leap = 0.19f;
            s.fill = Fill::None;
            s.rise = 0.22f;
            s.crash = 0.18f;
        }
        if (s.id == "tango") {
            palette(s, RBass, {{"bass_upright", 4}, {"contrabass", 2}});
            palette(s, RLead, {{"violin", 5}, {"accordion", 4}, {"cello", 2}, {"clarinet", 1}});
            palette(s, RComp, {{"accordion", 1}});
            palette(s, RComp2, {{"piano", 5}, {"gtr_nylon", 2}});
            // A pair of tresillo bars answered in four. Both hands
            // share the accents even when they choose different lines.
            phrases(s, RBass, {"R-----5-----R---|R-----5-----3---|R---5---R---5---|R---5---3---a---",
                               "R-----3-----5---|R-----5-----R---|R---3---5---3---|R---5---R---a---"});
            phrases(s, RComp, {"X---..X-....X-..|X-----X---..X...|X-..x...X-..x...|X---..x-X-----..",
                               "X-....X---..X...|X-----X-....X-..|X-..x...X-..x...|..x-X---x...X..."});
            phrases(s, RComp2, {"X-....X.....x...|X.....X.....x...|X...x...X...x...|..x-X-....x-X-..",
                                "X.....X.....X...|X-....X.....X...|X...x...X...x...|X...x...X...x..."});
            phrases(s, RLead, {"X-----x-X---x-x-|..x-X-----x-x-..", "X--xX---x-X-----", "..x-X-----x-X---",
                               "X---..x-X---x--x|X-----..x-x-X---", "....x-X-----x-x-", "X-..x-X-x-X-----"});
            s.rubato = 0.32f;
            s.orn = 0.29f;
            s.mix[MRev] = 0.32f;
            progression(s, HarmonicMinor, {"i", "V7", "V7", "i", "iv", "i/5", "V7", "i"});
        }
        if (s.id == "cumbia") {
            palette(s, RBass, {{"bass_flat", 4}, {"bass_upright", 1}});
            palette(s, RLead, {{"accordion", 5}, {"clarinet", 1}});
            palette(s, RComp, {{"gtr_nylon", 4}, {"piano", 3}});
            palette(s, RComp2, {{"accordion", 1}});
            s.kickPhrases.clear();
            s.grooves = {groove(1, {{36, "x.......x......."}}),
                         groove(2, {{36, "x.......x.....3.|x.....3.x......."}, {37, "....4.......5..."}})};
            // Keep the offbeat llamador running under the much freer
            // answering drum. Only one long scraper per turn of the wrist.
            s.percs = {
                groove(0, {{74, "4..............."}, {73, "....4.3........."}, {62, "..5...6...4...6."},
                           {70, "........5.4.3.4."}}, true),
                groove(1, {{74, "5...............|........4......."}, {73, "....4.3.........|............3.4."},
                           {70, "4.5...4.5.4...5."}, {71, "....3.......4..."}, {62, "..5...6...4...6."},
                           {64, "6.......7.......|6.......6......."}, {63, "....4......3.5..|....5.......4..3"}}, true),
                groove(2, {{74, "5.......4.......|5..............."}, {73, "....4.3.....3.4.|....4.3........."},
                           {70, "5.6...5.5.6...5."}, {71, "....4.......3..."}, {62, "..5...7...5...6."},
                           {64, "6.......7......."}, {63, "....5......3.5..|.3..5.......5..."},
                           {60, ".....4.........4|.......5...4..5."}}, true)
            };
            phrases(s, RBass, {"R---..5-R---..5-|R---5-R-5---3-a-", "R---5-R-5---..3-|R---..5-R---5-a-",
                               "R--...5-R---..5-|R---..3-5---3-a-"});
            phrases(s, RComp, {"..T...X...T...X.|..T...X...T.x.T.", "..x...X...x...X.|..T.x.T...x...X.",
                               "..T...X...T...X.|..x...X...T...x."});
            phrases(s, RComp2, {"....1.2.3---....|..2.1---....T...", "..T...x.....T...|..T.......x...T."});
            phrases(s, RLead, {"..x-X-x-X---..x-|..X-x---X---....", "X---..x-X-x-..x-", "..X--xx-X---x-x-",
                               "....x-X--x..x-X-|X---..x-X--.x-..", "X-x-x-X-..x-X---", "..X-x---..X-x-x-"});
            s.progs.clear();
            progression(s, HarmonicMinor, {"i","V7","V7","i"});
            progression(s, HarmonicMinor, {"i","i","V7","V7"});
            progression(s, Ionian, {"I","V7","IV","I"});
            progression(s, Ionian, {"I","I","V7","I"});
            s.leap = 0.24f;
            s.orn = 0.26f;
            s.s16 = 0;
            s.fill = Fill::None;
            s.crash = 0.04f;
            s.mix[MKick] = 0.66f;
            s.mix[MBass] = 0.88f;
        }
        if (s.id == "polka") {
            // Two 2/4 measures per four-beat bar. An explicitly requested
            // triple metre still has a separate bass and two answers.
            s.metres = {{4, 1}};
            palette(s, RBass, {{"bass_upright", 3}, {"bassoon", 4}, {"contrabass", 1}});
            palette(s, RComp, {{"accordion", 5}, {"brass", 2}});
            palette(s, RComp2, {{"accordion", 2}, {"horns", 3}});
            palette(s, RLead, {{"clarinet", 5}, {"trumpet", 4}});
            phrases(s, RBass, {"R-..5-..R-..5-..", "R-..5-..R-..5-..|R-..5-..3-..5-a-",
                               "R-..5-..R-..5-..|R-..3-..5-..3-a-", "3:R-.........."});
            phrases(s, RComp, {"..X...x...X...x.", "..X...x...X...x.|..X...x...X...T.", "3:....X...x..."});
            phrases(s, RComp2, {"..T...T...T...T.", "....1-2-3---....", "3:....x...x..."});
            phrases(s, RLead, {"X--xx-x-X---x-x-|X-x-x-x-X---....", "X-x-X---x-x-X---", "....x-x-X--xx-x-",
                               "X-x-x-X-x---..x-|X---x-x-X---....", "X-x-X-x-x-x-X---", "X--xx-x-X--xx-x-",
                               "3:X---x-x-X---"});
            s.leap = 0.26f;
            s.orn = 0.27f;
            s.hatPhrases.clear();
            s.grooves = {groove(1, {{36, "5.......4......."}, {44, "......3.......4."}}),
                         groove(2, {{36, "5...3...5...3..."}, {38, "..3...4...3...4.|..3...4...3..34."},
                                    {44, "......4.......4."}})};
            s.crash = 0.04f;
            s.fill = Fill::None;
        }
        if (s.id == "afrobeat") {
            palette(s, RLead, {{"sax_tenor", 6}, {"sax_alto", 3}, {"trumpet", 1}});
            palette(s, RBass, {{"bass_flat", 1}});
            palette(s, RComp, {{"gtr_clean", 4}, {"gtr_funk", 5}, {"gtr_jazz", 1}});
            palette(s, RComp2, {{"gtr_clean", 5}, {"gtr_funk", 2}, {"organ", 1}});
            palette(s, RStab, {{"brass", 6}, {"brass_stab", 1}});
            // The bass holds across the drummer's accents. Let the moving
            // inner voice come from the single-note guitar.
            phrases(s, RBass, {"R----.5--..R----|R----.5--..3-5--", "R-----..5--.3---|R----.5----..5--",
                               "R----..5--.3----|R----..5--..R---"});
            // The second guitar threads pairs of upper strings and single
            // notes through the gaps. A pickup changes the fourth ending.
            phrases(s, RComp, {"..1..3..2.3..2..|..1..3..2.3..1..|..1..3..2.3..2..|..1..3..2.1....2",
                               "..2..1..3.2..1..|..2..1..3.1..2..|..2..1..3.2..1..|..2..1....3..2.1",
                               "..3..2..1.2..3..|..3..2..1.2..1..|..3..2..1.2..3..|..3..2..1....2.3"});
            phrases(s, RComp2, {".2..T..3...T..2.|.2..T..3....T.3.", "...T..2..3..T.2.|...T..2..T.3..T."});
            phrases(s, RLead, {"...X--x---X-..x-|...X--x-X-......", "X--X..x--.X---..|..x-X--x-X-.....",
                               "..X-..X--x..X-..", "X--x..X---......", ".x.X--x--.X-X---"});
            phrases(s, RStab, {"......x--..X--..", "..x---X--.....x-", ".........X--.x-."});
            s.kickPhrases.clear();
            s.hatPhrases.clear();
            s.rimPhrases.clear();
            s.grooves = {groove(0, {{36, "7.....5........."}, {42, "4..53..44..53..4"}}),
                         groove(1, {{36, "7.....6..5......|7..4..6.......5."}, {37, "....6..3...6..3.|..3..5..3...6..3"},
                                   {42, "4.353..54.353..4|4..53.434.353..5"}}),
                         groove(2, {{36, "8.....6..5...5..|7..5..6...5...5."}, {38, "..3.7..3...6..3.|..3..6..3..37..3"},
                                   {42, "4.353..54.353..4|4..53.434.353..5"}, {46, "......5.........|..............5."}})};
            // A two-pitch bell crosses the pulse in groups of three.
            // Keep it audible under the lighter kit. The low hand drum
            // answers its higher neighbour over a longer four-bar cycle.
            constexpr auto low = "6........4......|4........6......|5........4......|4........5......";
            constexpr auto high = "...4..5.....4.3.|...3..4.....5...|...5..3.....4.3.|...4..5......4..";
            constexpr auto open = "...6...5.....5..|...6...5...4..6.|...6...5.....5..|.4.6.....5...6..";
            constexpr auto deep = "7.....5...6.....|7.....5.....6...|7.....5...6.....|7......6...5..6.";
            s.percs = {
                groove(0, {{68, low}, {67, high}, {70, "..5...4...5...4."}}, true),
                groove(1, {{68, low}, {67, high}, {70, "4.6.4.5.4.6.4.5."}, {63, open}, {64, deep}}, true),
                groove(2, {{68, low}, {67, high}, {70, "4.6.4.5.4.6.4.5."}, {71, ".3...4.3.3...4.3"},
                           {63, open}, {64, deep}, {62, ".4...5.....4...5|..4..4.........4"}}, true)
            };
            s.fill = Fill::None;
            s.crash = 0.08f;
            s.mix[MBass] = 0.94f;
            s.leap = 0.22f;
            progression(s, Dorian, {"i7", "i7", "i7", "i7", "i7", "i7", "IV7", "i7"});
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
    auto owns = [&](int channel, Role role) { return slots[channel].on && spec.src[role] == owner; };
    // Match the written beat after swing. Microtiming in milliseconds
    // is kept separate so the next voice can still recognise the cue.
    auto at = [&](int channel, float beat, int key = -1) {
        return std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
            return n.ch / 2 == channel && (key < 0 || n.key == key) && std::fabs(n.beat - warp(beat)) < 0.001f;
        });
    };
    auto hand = [&](int key, float beat, float vel, float ms = 0.f) {
        if (!owns(CPerc, RPerc) || at(CPerc, beat, key)) return;
        note(o, CPerc, beat, key == 64 || key == 61 ? 0.55f : 0.25f, key, vel, ms);
        layer[RPerc] = 1;
    };
    // A phrase has one direction of travel. Let the high register recede
    // and take a breath at the end of the answer, not after every note.
    auto line = [&](float gain, float delay, float ceiling) {
        part(CLead, [&](auto& n) {
            const float beat = (bar % 2) * 4 + n.beat;
            const float weight = beat < 3 ? 0.95f + 0.035f * beat : 1.055f - 0.045f * (beat - 3);
            n.vel *= gain * weight * (1 - 0.22f * clamp01((n.key - ceiling) / 8));
            n.ms += delay * (beat < 5 ? 1.f : 0.5f);
            if (n.dur > 0.7f && beat >= 5) n.swell = -0.28f;
            if (bar % 2 && n.beat < 3.65f && n.beat + n.dur >= 3.85f && n.beat + n.dur <= 4.01f)
                n.dur = 3.78f - n.beat;
        });
        thin(CCounter, 0.76f);
    };
    // A compact reply from two upper voices, leaving the root to the bass.
    auto reply = [&](int channel, Role role, float beat, float dur, float vel) {
        if (!owns(channel, role) || at(channel, beat)) return;
        const auto& p = patches()[slots[channel].patch];
        auto chord = chordAt(chordsAt(bar), beat);
        auto keys = voiceChord(chord, Voicing::Triad, 3, std::max(p.lo, 54), std::min(p.hi, 74), lastVoicing[channel]);
        for (size_t i = 1; i < keys.size(); ++i) if (keys[i] >= p.lo && keys[i] <= p.hi)
            note(o, channel, beat, dur * (i == 1 ? 0.9f : 1.f), (float)keys[i], vel, i == 1 ? 3 : -1);
        layer[role] = 1;
    };
    // Measured in sounding beats so a syncopated reply can fit between
    // the end of one phrase and the next attack even under swing.
    auto space = [&](float start) {
        float stop = beats;
        part(CLead, [&](const auto& m) {
            if (m.beat + m.dur <= start - 0.045f) return;
            stop = std::min(stop, m.beat - 0.08f);
        });
        return std::max(0.f, stop - start);
    };
    auto leaveLastBeat = [&] {
        std::erase_if(o.notes, [](const auto& n) {
            return (n.ch/2 == CLead || n.ch/2 == CCounter) && n.beat >= 2.8f;
        });
        for (int ch : {CLead, CCounter})
            part(ch, [](auto& n){ n.dur = std::min(n.dur, 2.8f - n.beat); });
        if (!active(CLead)) layer[RLead] = 0;
    };
    // Keep an answering instrument out of the way of a moving lead.
    auto trade = [&](int channel, Role role) {
        if (!owns(channel, role)) return;
        part(channel, [&](auto& n) {
            float room = space(n.beat);
            n.dur = room < 0.17f ? 0.f : std::min(room, n.dur);
        });
        std::erase_if(o.notes, [channel](const auto& n){ return n.ch/2 == channel && n.dur <= 0; });
        if (!active(channel)) layer[role] = 0;
    };
    // One lower voice can play under a held note, then the section
    // opens out in the rest. Stop the upper brass before the next call.
    auto horns = [&] {
        if (!owns(CStab, RStab) || !active(CStab)) return;
        const auto& p = patches()[slots[CStab].patch];
        // A wind player may join adjacent notes across a short written
        // gap. Keep that gap inside the call, including at a fast tempo.
        float lastAttack = 0;
        part(CLead, [&](const auto& m){ lastAttack = std::max(lastAttack, m.beat); });
        const float slur = 0.125f * (float)o.bpm / 60.f;
        part(CStab, [&](auto& n) {
            float room = space(n.beat);
            if (n.beat < lastAttack && space(n.beat - slur) == 0) room = 0;
            if (room < 0.14f) {
                int limit = 61;
                part(CLead, [&](const auto& m) {
                    if (m.beat + m.dur <= n.beat - (n.beat < lastAttack ? slur : 0.045f)) return;
                    if (m.beat <= n.beat + 0.12f) limit = std::min(limit, (int)m.key - 5);
                    if (m.beat >= n.beat - 0.10f) n.dur = std::min(n.dur, m.beat - n.beat - 0.07f);
                });
                if (n.key > limit) n.key -= 12;
                if (n.key > limit || n.key < p.lo || n.dur < 0.13f ||
                    std::any_of(o.notes.data(), &n, [&](const auto& m) {
                        return m.ch/2 == CStab && m.beat == n.beat && m.dur > 0;
                    })) {
                    n.dur = 0;
                    return;
                }
                n.dur = std::min(n.dur, 0.27f);
                n.legato = 0.47f;
                n.vel *= 0.88f;
            } else {
                n.dur = std::min(n.dur, room);
                n.legato = n.beat >= 2.75f ? 0.13f : 0.32f;
            }
            const float top = clamp01((n.key - 54) / 15);
            n.ms += 21 * top - 10;
            n.pan = (top * 0.47f - 0.34f) * spec.mix[MWide];
            n.vel *= (n.dur > 0.4f ? 1.f : 0.91f) * (1 - 0.13f * top);
            n.dur *= 1 - 0.29f * top;
            if (n.dur > 0.38f) n.swell = -0.38f;
        });
        std::erase_if(o.notes, [](const auto& n){ return n.ch/2 == CStab && n.dur <= 0; });
        if (!active(CStab)) layer[RStab] = 0;
    };
    if (id == "salsa") {
        // The last bass attack anticipates the new harmony and is tied
        // across the barline. A pickup in the next bar ends that tie.
        part(CBass, [&](auto& n) {
            n.vel = std::min(n.vel, 0.62f + 0.32f * (n.vel - 0.62f));
            n.legato = n.beat >= 2.99f ? 0.26f : 0.42f;
            if (n.beat >= 2.99f && full && bar + 1 < section.bars) {
                n.dur = 1.43f;
            }
        });
        // A heel-tip motion behind the slap. Leave the bongo out under
        // the first call and alternate the two open conga strokes.
        if (full && !answer && active(CLead))
            std::erase_if(o.notes, [](const auto& n) { return n.ch / 2 == CPerc && n.key == 60; });
        part(CPerc, [&](auto& n) {
            if (n.key == 56) n.vel *= n.beat == 0 || n.beat == 2 ? 1.12f : 0.82f;
            if (n.key == 75) n.vel *= 1.13f;
            if (n.key == 63) n.vel *= n.beat == std::floor(n.beat) ? 1.05f : 0.82f;
            if (n.key == 62) { n.ms -= 5; n.vel *= bar % 2 ? 0.82f : 0.97f; }
            if (n.key == 64) {
                const bool open = (n.beat == 3) != answer;
                n.vel *= open ? 0.96f : 0.69f;
                n.ms += open ? 6 : -2;
                n.dur = open ? 0.46f : 0.23f;
            }
        });
        if (full && !active(CPerc) && active(CComp)) {
            if (bar % 2) { hand(75, 0, 0.41f); hand(75, 1.5f, 0.37f); hand(75, 3, 0.44f); }
            else { hand(75, 1, 0.44f); hand(75, 2, 0.38f); }
        } else if (full && bar % 8 == 7) {
            hand(60, 2.25f, 0.50f);
            hand(61, 2.75f, 0.63f);
            hand(60, 3.25f, 0.44f);
        }
        thin(CHats, 0.93f);
        part(CComp, [&](auto& n) {
            const bool push = n.beat == warp(3.5f);
            const bool accent = bar % 2 ? n.beat == warp(1.5f) || n.beat == 3 : n.beat == 1 || n.beat == 2;
            n.ms -= push ? 8 : accent ? 3 : 0;
            n.vel *= push || accent ? 1.14f : 0.94f;
            n.dur = std::min(n.dur, push ? 0.47f : accent ? 0.38f : 0.26f);
        });
        line(0.79f, -4, 70);
        part(CLead, [&](auto& n) {
            if (n.beat != std::floor(n.beat)) n.legato = answer ? 0.53f : 0.28f;
            if (n.dur > 0.75f) n.swell = answer ? -0.33f : 0.22f;
        });
        if (full && bar % 4 == 3 && owns(CStab, RStab)) {
            // The three side of the clave ends on the fourth beat. Give
            // it to the section as a response to the solo trumpet.
            if (owns(CLead, RLead) && !spec.blend && active(CComp)) leaveLastBeat();
            reply(CStab, RStab, 1.5f, 0.38f, 0.59f);
            reply(CStab, RStab, 3, 0.55f, peak ? 0.76f : 0.66f);
        }
        horns();
    } else if (id == "samba") {
        part(CBass, [](auto& n) {
            if (n.beat == 0 || n.beat == 2) { n.dur = std::min(n.dur, 0.38f); n.vel *= 0.91f; }
            if (n.beat == 1 || n.beat == 3) { n.vel *= 1.06f; n.ms += 6; }
        });
        // Quieter inside strokes and an early last sixteenth lead into
        // the next beat. The open low drum settles just behind the hand.
        auto lift = [&](auto& n) {
            constexpr float offsets[]{0, -2, -8, -14};
            int i = (int)std::lround(4 * n.beat) % 4;
            if (have.rhythm != Steady) n.ms += offsets[i] * std::min(1.f, 110.f / (float)bpm);
        };
        part(CKick, [](auto& n) { if (n.beat == 1 || n.beat == 3) n.ms += 9; });
        const bool soloist = active(CLead);
        part(CPerc, [&](auto& n) {
            lift(n);
            if (n.key == 67 || n.key == 68) n.vel *= soloist ? 0.79f : 0.89f;
            if (n.key == 54) n.vel *= 0.90f;
            if (n.key == 71) n.vel *= std::fmod(n.beat, 1.f) > 0.66f ? 1.31f : 0.88f;
            if (n.key == 70) n.vel *= n.beat == 1 || n.beat == 3 ? 1.17f : 1.f;
        });
        part(CComp, [&](auto& n) {
            lift(n);
            bool up = std::fmod(n.beat, 1.f) > 0.66f;
            n.ms += 7;
            n.vel *= up ? 1.04f : 0.90f;
            n.dur = std::min(n.dur, up ? 0.13f : 0.24f);
        });
        part(CSnare, lift);
        thin(CSnare, 0.75f);
        // Tamborim picks up the offbeats left by the nylon guitar.
        if (full && active(CPerc) && !at(CPerc, 0, 54) && !peak) {
            for (float beat : {0.75f, 1.5f, 2.75f, answer ? 3.75f : 3.25f})
                if (!at(CComp, beat)) hand(54, beat, beat == 1.5f ? 0.39f : 0.48f, -9);
        }
        thin(CComp2, 0.78f);
        thin(CStab, 0.78f);
        line(0.86f, 9, 72);
        if (full && bar % 4 == 3 && active(CPerc)) {
            hand(61, 2.5f, 0.46f, -6);
            hand(60, 2.75f, 0.53f, -10);
            if (bar % 8 == 7) hand(61, 3.5f, 0.61f, -5);
        }
    } else if (id == "bossa") {
        thin(CPad, 0.50f);
        thin(CComp2, 0.74f);
        // The shaker returns between the guitar attacks. In a quieter
        // passage it can keep the pulse with the thumb alone.
        if (active(CComp) && (full || bar > 0) && !spec.blend) {
            for (float beat : {0.f, 1.f, 2.f, 3.f}) {
                hand(70, beat, 0.35f);
                hand(71, beat + 0.5f, 0.43f, -4);
                if (full && (beat == 1 || beat == 3)) hand(70, beat + 0.75f, 0.27f, 3);
            }
        }
        thin(CPerc, 0.96f);
        thin(CBass, 0.86f);
        thin(CKick, 0.64f);
        thin(CSnare, 0.77f);
        thin(CHats, 0.74f);
        line(slots[CLead].bank == "trumpet_mute" ? 0.76f : 0.86f, 14, 69);
        // Keep the attacks of the arranged guitar. Give the thumb its
        // own bass string and pluck the guide tones with three fingers.
        // A regular strum on four strings would double the thumb.
        if (owns(CComp, RComp) && active(CComp) && slots[CComp].bank == "gtr_nylon") {
            const auto& changes = chordsAt(bar);
            std::vector<std::pair<float, float>> fingers;
            part(CComp, [&](const auto& n) {
                if (fingers.empty() || n.beat != fingers.back().first) fingers.emplace_back(n.beat, n.vel);
                else fingers.back().second = std::max(fingers.back().second, n.vel);
            });
            std::erase_if(o.notes, [](const auto& n) { return n.ch / 2 == CComp; });
            for (size_t i = 0; i < fingers.size(); ++i) {
                auto [beat, vel] = fingers[i];
                // The hand is already swung by note(). Recover its
                // written subdivision before submitting the new grip.
                float raw = 0;
                while (raw < 3.75f && warp(raw) < beat - 0.001f) raw += 0.25f;
                auto chord = chordAt(changes, raw);
                auto grip = voiceChord(chord, Voicing::Rootless, 3, 54, 70, lastVoicing[CComp]);
                lastVoicing[CComp] = grip;
                float stop = i + 1 < fingers.size() ? fingers[i+1].first : beats;
                for (const auto& change : changes) if (change.first > raw) stop = std::min(stop, warp(change.first));
                const bool shortBeat = i % 2 == (size_t)(bar % 2) && raw != 0 && raw != 2;
                float gate = std::min(stop - beat, warp(raw + (shortBeat ? 0.41f : 0.92f)) - beat);
                // Durations have already crossed the swing grid.
                const auto start = o.notes.size();
                for (int k : grip) note(o, CComp, raw, gate, k, vel * (shortBeat ? 0.66f : 0.78f), 5);
                for (size_t j = start; j < o.notes.size(); ++j) o.notes[j].dur = gate * 0.93f;
            }
            for (float beat : {0.f, 2.f}) {
                auto c = chordAt(changes, beat);
                bool newBass = beat == 0 || c.bass != changes.front().second.bass;
                int key = production::registerAt(newBass ? c.bass : c.root + c.fifth, 40);
                note(o, CComp, beat, newBass ? 1.63f : 1.37f, (float)key, layer[RBass] ? 0.39f : 0.57f, -3);
            }
        }
    } else if (id == "reggaeton") {
        // Keep the dembow intact. Leave the second hit open for the
        // conga instead of doubling the snare with a clap on every bar.
        thin(CPad, 0.73f);
        thin(CArp, 0.68f);
        const bool variation = full && bar % 8 == 4 && active(CBass) && active(CKick);
        if (variation && owns(CArp, RArp) && owns(CLead, RLead) && !spec.blend) {
            // Hand the back half of the hook to the plucked instrument.
            std::erase_if(o.notes, [](const auto& n) {
                int ch = n.ch / 2;
                return (ch == CLead || ch == CCounter || ch == CArp) && n.beat >= 2;
            });
            for (int ch : {CLead, CCounter, CArp})
                part(ch, [](auto& n) { n.dur = std::min(n.dur, 2 - n.beat); });
            const auto c = chordAt(chordsAt(bar), 2);
            int pitch = nearestInMask(peak ? 73 : 66, c.mask());
            const auto& p = patches()[slots[CArp].patch];
            for (float beat : {2.f, 2.75f, 3.5f}) {
                if (beat != 2) pitch = stepInMask(pitch, c.mask(), -1);
                if (pitch >= p.lo && pitch <= p.hi) {
                    note(o, CArp, beat, beat == 2 ? 0.62f : 0.34f, pitch, beat == 2 ? 0.77f : 0.68f);
                    layer[RArp] = 1;
                }
            }
            if (!active(CLead)) layer[RLead] = 0;
        } else if (section.letter == 'p' && bar % 2 && !active(CLead) && !active(CArp) && owns(CArp, RArp)) {
            // Reflect the second half of the dembow as a pitched pickup.
            for (float beat : {0.75f, 1.5f, 2.75f}) {
                auto chord = chordAt(chordsAt(bar), beat);
                int k = nearestInMask(beat == 1.5f ? 65 : 61, chord.mask());
                note(o, CArp, beat, beat == 1.5f ? 0.5f : 0.21f, k, 0.61f, 4);
            }
            layer[RArp] = 1;
        }
        chop(CComp, 0.31f);
        line(1.02f, 3, 74);
        part(CSnare, [&](auto& n) {
            bool first = n.beat == warp(0.75f) || n.beat == warp(2.75f);
            n.dur = std::min(n.dur, first ? 0.21f : 0.15f);
            n.vel *= first ? (answer ? 0.78f : 0.74f) : (n.beat > 3 && !answer ? 0.54f : 0.65f);
            if (!first) n.ms += 6;
        });
        if (peak && active(CSnare) && bar % 4 == 0) hand(39, 0.75f, 0.42f, 9);
        if (full && active(CKick) && bar % 4 == 3) {
            hand(61, 3.25f, 0.39f, -4);
            hand(60, 3.75f, 0.46f, -4);
        }
    } else if (id == "tango") {
        // The middle attack of the tresillo bites into the long first
        // chord. Return to marcato in four, with an arrastre into one.
        for (int ch : {CBass, CComp, CComp2}) part(ch, [&](auto& n) {
            bool push = !answer && n.beat == warp(1.5f);
            bool heavy = n.beat == 0 || (answer && n.beat == 2);
            bool drag = ch == CComp && n.dur > 0.68f && (bar % 2 || !answer) && !push;
            n.vel *= ch == CBass ? (push ? 1.14f : heavy ? 1.05f : 0.89f) :
                     ch == CComp2 ? (heavy || push ? 1.05f : 0.87f) : (push ? 0.92f : heavy ? 0.85f : 0.72f);
            n.dur = std::min(n.dur, drag ? 1.15f : ch == CBass ? (heavy ? (answer ? 0.60f : 1.04f) : 0.41f)
                                                      : ch == CComp2 ? 0.24f : heavy ? 0.43f : 0.29f);
            if (push) n.ms -= 13;
            if (ch == CComp) { n.ms += drag ? 17 : 7; if (drag) n.swell = -0.32f; }
            if (ch == CComp2) n.ms -= 7;
            if (ch == CBass && n.beat == 0 && bar % 4 == 0 && pieceBar > 0) {
                n.slide = -1.35f;
                n.slideTime = 0.082f;
                n.ms -= 16;
            }
        });
        if (full && !spec.blend && bar % 4 == 3 && bar + 1 < section.bars &&
            active(CBass) && !at(CBass, 3.75f)) {
            const auto& patch = patches()[slots[CBass].patch];
            int below = production::registerAt(chordsAt(bar+1).front().second.bass - 1, std::max(patch.lo, 31));
            if (below <= patch.hi) {
                note(o, CBass, 3.75f, 0.21f, below, 0.59f, -21);
                o.notes.back().slide = -0.75f;
            }
        }
        thin(CPad, answer ? 0.85f : 0.64f);
        thin(CArp, 0.64f);
        thin(CStab, 0.73f);
        line(0.91f, 11, 72);
        // The middle reeds release early under a sustained melody,
        // leaving the lower finger to carry the bellows through the drag.
        part(CComp, [&](auto& n) {
            if (space(n.beat) > n.dur || n.dur < 0.39f) return;
            bool bottom = std::none_of(o.notes.begin(), o.notes.end(), [&](const auto& m) {
                return m.ch == n.ch && m.beat == n.beat && m.key < n.key;
            });
            if (!bottom) {
                n.dur *= n.beat == 0 ? 0.58f : 0.71f;
                n.vel *= 0.88f;
            }
        });
        if (slots[CLead].bank == "violin" || slots[CLead].bank == "cello") part(CLead, [&](auto& n) {
            if (n.beat != std::floor(n.beat) && n.dur > 0.24f) n.legato = 0.42f;
            if (n.dur > 0.9f) n.swell = -0.29f;
            // Hold the bow across a rising pair and lift on the repeated
            // pitch. The accented second note settles behind the bass.
            for (const auto& m : o.notes) {
                if (m.ch != n.ch || m.beat >= n.beat || m.beat + m.dur < n.beat - 0.12f) continue;
                if (m.key < n.key && n.key - m.key <= 4 && n.dur >= 0.35f) {
                    n.legato = 0.72f;
                    n.ms += 10;
                } else if (m.key == n.key) {
                    n.vel *= 0.86f;
                    n.ms += 17;
                }
            }
        });
        if (full && bar % 4 == 3 && !active(CComp2)) {
            reply(CComp2, RComp2, 1.5f, 0.32f, 0.66f);
            reply(CComp2, RComp2, 3, 0.24f, 0.69f);
        }
    } else if (id == "cumbia") {
        // Long scraper going down, two short returns. The open low
        // drum is allowed to ring while the higher drum marks the gaps.
        if (full && !active(CPerc) && active(CComp)) {
            for (float beat : {0.5f, 1.5f, 2.5f, 3.5f}) hand(62, beat, 0.52f);
            hand(64, 0, 0.62f);
            hand(64, 2, 0.58f);
        }
        // A continuous long-short-short motion, including a sparse verse.
        // The second half mirrors the first. Keep the two return
        // strokes distinct from the offbeat drum and guitar.
        if (full && active(CPerc)) for (float beat : {0.f, 2.f}) {
            if (!at(CPerc, beat, 74)) hand(69, beat, 0.56f, -9);
            hand(73, beat + 1, 0.53f);
            hand(73, beat + 1.5f, 0.44f);
        }
        part(CPerc, [&](auto& n) {
            if (n.key == 74) { n.dur = bar % 2 ? 0.53f : 0.68f; n.vel = std::min(n.vel * 0.72f, 0.32f); n.ms -= 13; }
            if (n.key == 73) {
                bool back = n.beat == warp(1.5f) || n.beat == warp(3.5f);
                n.dur = back ? 0.14f : 0.23f;
                n.vel = std::min(0.44f, n.vel * 0.54f + (back ? 0.16f : 0.21f));
                n.ms += back ? 4 : -8;
            }
            if (n.key == 70 || n.key == 71) n.vel *= 1.32f;
            if (n.key == 62) { n.ms += 13; n.vel *= n.beat < 1 ? 1.18f : 1.26f; }
            if (n.key == 64) { n.ms -= 2; n.dur = 0.62f; }
        });
        // The alegre improvises across the steady offbeat llamador.
        if (full && active(CPerc) && bar % 2) {
            hand(63, answer ? 2.75f : 1.25f, 0.57f, -8);
            hand(63, answer ? 3.75f : 2.25f, 0.44f, 3);
        }
        // The guitar picks across the chord in eighths. The bass and
        // guitar meet on one, the llamador marks the lighter upstrokes.
        if (full && owns(CComp, RComp) && active(CComp) && spec.stretch[RComp] == 1) {
            std::erase_if(o.notes, [](const auto& n){ return n.ch / 2 == CComp; });
            const auto& p = patches()[slots[CComp].patch];
            for (int i = 0; i < 8; ++i) {
                if (i == 2 || (i == 4 && !answer) || (i == 6 && !peak)) continue;
                float t = i * 0.5f;
                auto c = chordAt(chordsAt(bar), t);
                constexpr int notes[] = {52, 59, 62, 64, 59, 56, 61, 64};
                int k = nearestInMask(notes[i] + (bar % 2 ? 2 : 0), c.mask());
                if (k >= p.lo && k <= p.hi) note(o, CComp, t, i == 1 ? 0.74f : 0.44f,
                        k, i == 3 || i == 7 ? 0.74f : 0.64f);
            }
            layer[RComp] = 1;
        }
        part(CComp, [&](auto& n) {
            bool accent = n.beat == warp(1.5f) || n.beat == warp(3.5f);
            bool lift = accent && ((n.beat >= 2) != bool(bar % 2));
            n.dur = std::min(n.dur, lift ? 0.32f : accent ? 0.41f : 0.64f);
            n.vel *= lift ? 1.06f : accent ? 0.92f : 0.87f;
            n.ms += lift ? 13 : accent ? -4 : 4;
        });
        // Avoid two keyboards pumping the same reeds during the call.
        const bool doubled = slots[CLead].bank == "accordion" && active(CLead);
        // A short repeated button figure leads into the bellows change.
        // In the next pair of bars the same pickup resolves downwards.
        if (full && doubled && owns(CLead, RLead) && !spec.blend && bar % 4 == 0) {
            Rng idea(combine(pieceSeed, 0x63756d62));
            const auto& p = patches()[slots[CLead].patch];
            const auto scale = keyMask(material(section.letter).mode);
            const int shape = (idea.i(3) + (bar / 4) % 2) % 3;
            const int direction = idea.chance(0.5f) ? 1 : -1;
            const int anchor = nearestInMask(67 + idea.i(5), chordsAt(bar).front().second.mask());
            constexpr int patterns[][6] = {{0,2,3,6,8,11},{2,4,5,6,10,12},{0,3,5,6,8,10}};
            const auto& ticks = patterns[shape];
            const bool resolve = (bar / 4 + section.turn) % 2;
            const int steps[] = {0, direction, 0, 2 * direction, resolve ? -1 : direction, resolve ? -3 : 0};
            std::erase_if(o.notes, [](const auto& n){ return n.ch / 2 == CLead; });
            for (int j = 0; j < 6; ++j) {
                float t = ticks[j] * 0.25f;
                auto c = chordAt(chordsAt(bar), t);
                int k = stepInMask(anchor, chordScale(scale, c), steps[j]);
                if (!j || j == 3 || j == 5) k = nearestInMask(k, c.mask());
                if (k < p.lo || k > p.hi) continue;
                float length = j < 5 ? (ticks[j + 1] - ticks[j]) * 0.24f : (peak ? 0.96f : 0.80f);
                note(o, CLead, t, length, k, j == 3 || j == 0 ? 0.87f : j == 2 ? 0.62f : 0.78f);
            }
        }
        thin(CComp2, doubled ? 0.58f : 0.94f);
        thin(CStab, 0.76f);
        line(0.80f, 8, 72);
        // Let the clarinet release the last beat for the bellows.
        const bool exchange = full && bar % 2 && slots[CLead].bank == "clarinet" &&
                           active(CLead) && owns(CComp2, RComp2) && !spec.blend;
        if (exchange) leaveLastBeat();
        part(CLead, [&](auto& n) {
            if (doubled && bar % 4 == 3 && n.beat < 2.5f)
                n.dur = std::min(n.dur, 2.75f - n.beat);
            if (doubled) {
                bool lift = n.beat == warp(1.5f) || n.beat == warp(3.5f);
                n.ms += lift ? -15 : 6;
                n.vel *= lift ? 1.04f : 0.95f;
                if (!lift && n.dur < 0.56f) n.dur *= 0.79f;
            }
            if (n.dur > 0.78f) n.swell = answer ? -0.36f : 0.24f;
            if (n.beat != std::floor(n.beat)) n.legato = 0.42f;
        });
        if (exchange || doubled) {
            trade(CComp2, RComp2);
            if (exchange && !active(CComp2)) {
                reply(CComp2, RComp2, 3, 0.31f, 0.66f);
                reply(CComp2, RComp2, 3.5f, 0.41f, 0.74f);
            }
        }
        // Close the bellows on pairs of thirds or sixths at the end of
        // the tune. Leave short passing notes to the upper finger.
        if (answer && doubled && !spec.blend) {
            const size_t count = o.notes.size();
            for (size_t i = 0; i < count; ++i) {
                auto n = o.notes[i];
                if (n.ch / 2 != CLead || n.dur < 0.52f || n.beat > 3.45f ||
                    (n.beat < 1.f && bar % 4 != 3)) continue;
                auto c = chordAt(chordsAt(bar), n.beat);
                int k = nearestInMask((int)n.key - 4, c.mask());
                if (n.key - k < 3 || n.key - k > 4) {
                    k = nearestInMask((int)n.key - 9, c.mask());
                    if (n.key - k < 8 || n.key - k > 9) continue;
                }
                if (k < patches()[slots[CLead].patch].lo ||
                    std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& m) {
                        return m.ch / 2 == CComp2 && m.beat == n.beat && m.key == k;
                    })) continue;
                n.key = k;
                n.vel *= 0.68f;
                n.dur = std::min(n.dur * 0.65f, 0.37f);
                n.ms += 15;
                o.notes.push_back(n);
                break;
            }
        }
        // A two-bar accordion pickup when the singer rests. Single
        // notes approach the short chord from below on the return.
        if (full && owns(CComp2, RComp2) && !active(CLead) && !active(CComp2) && bar % 2) {
            const auto& p = patches()[slots[CComp2].patch];
            for (float beat : {1.5f, 2.f, 2.5f}) {
                auto chord = chordAt(chordsAt(bar), beat);
                int k = nearestInMask(beat == 2 ? 67 : beat < 2 ? 62 : 64, chord.mask());
                if (k >= p.lo && k <= p.hi) note(o, CComp2, beat, beat == 2 ? 0.39f : 0.28f, k, beat == 2 ? 0.61f : 0.54f, 9);
            }
            reply(CComp2, RComp2, 3.5f, 0.31f, 0.56f);
        }
        part(CBass, [](auto& n){
            bool down = n.beat == 0 || n.beat == 2;
            if (down) n.dur = std::min(0.82f, n.dur);
            // Softer return strokes leave room for the güiro. Keep the
            // body of the downbeat without the brightest attack layer.
            n.vel = std::min(n.vel, 0.62f + 0.36f * (n.vel - 0.62f)) * (down ? 1.f : 0.91f);
            n.legato = down ? 0.23f : 0.39f;
        });
    } else if (id == "polka") {
        // First beat of each short measure stands on the bass, the
        // second is lighter. The answering chord lifts before the turn.
        part(CBass, [&](auto& n) {
            bool down = n.beat == 0 || n.beat == 2;
            bool opening = n.beat == 0 && bar % 2 == 0;
            n.dur = std::min(n.dur, opening ? 0.48f : down ? (answer ? 0.32f : 0.39f)
                                                    : (bar % 2 ? 0.23f : 0.32f));
            n.vel *= down ? 1.01f : 0.86f;
            n.ms += opening ? 3 : down ? -2 : -8;
            if (slots[CBass].bank == "bassoon")
                n.legato = opening ? 0.15f : down ? 0.27f : 0.46f;
        });
        thin(CKick, 0.78f);
        thin(CSnare, 0.72f);
        thin(CPad, 0.59f);
        thin(CComp2, 0.65f);
        thin(CStab, 0.72f);
        part(CComp, [&](auto& n) {
            bool lift = n.beat == warp(1.5f) || n.beat == warp(3.5f);
            n.ms -= lift ? 10 : 4;
            n.dur = std::min(n.dur, lift ? 0.16f : 0.25f);
            n.vel *= lift ? 0.81f : 0.99f;
        });
        line(0.94f, 5, 73);
        part(CLead, [](auto& n){
            if (n.dur < 0.75f) n.dur *= n.beat == std::floor(n.beat) ? 0.94f : 0.72f;
            if (n.dur >= 0.9f) n.swell = -0.29f;
        });
        if (full && owns(CComp2, RComp2) && !active(CStab)) {
            // End the call with a breath. On the way back let a lower
            // player climb into the held note, then drop to the third.
            if (!spec.blend && bar % 4 == 3 && active(CBass) && active(CComp)) leaveLastBeat();
            if (active(CLead)) trade(CComp2, RComp2);
            if (bar % 2 && !active(CComp2) && space(3) >= 0.9f) {
                const auto& p = patches()[slots[CComp2].patch];
                for (float beat : {2.5f, 3.f, 3.5f}) {
                    if (space(warp(beat)) < 0.32f) continue;
                    auto chord = chordAt(chordsAt(bar), beat);
                    int degree = beat == 3 ? chord.fifth : beat > 3 ? std::max(0, chord.third) : 0;
                    int k = production::registerAt(chord.root, std::max(50, p.lo)) + degree;
                    if (k > p.hi) continue;
                    note(o, CComp2, beat, beat == 3 ? 0.35f : 0.23f, k,
                         beat == 3 ? 0.69f : 0.59f, beat == 3 ? 7 : -6);
                    layer[RComp2] = 1;
                }
            }
        }
    } else if (id == "reggae" || id == "dub") {
        bool dub = id == "dub";
        part(CComp, [&](auto& n) {
            bool strong = n.beat == warp(1.5f) || n.beat == warp(3.5f);
            bool last = std::none_of(o.notes.begin(), o.notes.end(), [&](const auto& m) {
                return m.ch == n.ch && m.beat > n.beat;
            });
            bool ring = last && (dub || answer) && (bar % 2 == 0 || !active(CLead));
            if (ring && !spec.blend && chordsAt(bar).size() == 1) {
                n.dur = std::min(beats - n.beat, dub ? 0.53f : 0.35f);
                n.legato = 0.33f;
                n.swell = -0.46f;
            } else {
                n.dur = std::min(n.dur, dub ? 0.21f : strong ? 0.19f : 0.14f);
                n.mute = std::max(n.mute, strong ? 0.08f : 0.19f);
            }
            n.vel *= dub ? 0.98f : strong ? 1.18f : 1.03f;
            n.ms += strong ? 11 : 6;
        });
        if (!dub && full && bar % 8 == 6) o.mix.echoSend[CComp] = 0.58f;
        part(CComp2, [](auto& n) {
            bool left = std::fmod(n.beat, 1.f) < 0.5f;
            n.dur = std::min(n.dur, left ? 0.095f : 0.135f);
            n.vel *= left ? 0.72f : 0.87f;
            n.ms += left ? -4 : 7;
        });
        line(dub ? 0.73f : 0.81f, 12, 72);
        thin(CPad, 0.57f);
        thin(CStab, 0.72f);
        thin(CHats, 1.13f);
        part(CBass, [](auto& n) {
            n.vel *= n.dur > 0.7f ? 1.07f : 0.95f;
            n.ms += 8;
            if (n.dur >= 0.7f) n.swell = -0.18f;
        });
        if (full && active(CKick) && bar % 8 == 7 && owns(CCym, RKick)) {
            if (dub) o.mix.echoSend[CCym] = 0.71f;
            note(o, CCym, 3.25f, 0.45f, bar % 16 == 7 ? 50 : 45, 0.46f, 5);
            if (!dub) note(o, CCym, 3.75f, 0.41f, 45, 0.56f, 2);
        }
        if (dub) {
            // Throw the last guitar or rimshot into the delay and pull
            // the soloist out for a bar so the repeats have space.
            o.mix.echoSend[CComp] = bar % 4 == 2 ? 0.96f : answer ? 0.54f : 0.27f;
            o.mix.echoSend[CComp2] = bar % 8 == 5 ? 0.82f : 0.09f;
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
        } else if (full && active(CComp) && !active(CComp2) && (answer || peak || !active(CLead))) {
            // Bubble organ fills the sixteenths either side of the chop.
            for (int i = 0; i < 4; ++i) {
                if (i % 2 == 0 || peak) reply(CComp2, RComp2, i + 0.25f, 0.10f, 0.37f);
                if (i != 3 || bar % 4 != 3) reply(CComp2, RComp2, i + 0.75f, 0.135f, 0.49f);
            }
        }
        // A right-hand answer on the organ above the softer left-hand
        // bubble. Keep the final beat clear for the one-drop tom fill.
        if (!dub && full && owns(CComp2, RComp2) && active(CComp) && bar % 4 == 1 &&
            space(warp(2.75f)) >= 1.1f && spec.stretch[RComp2] == 1) {
            std::erase_if(o.notes, [&](const auto& n){ return n.ch/2 == CComp2 && n.beat >= warp(2.75f); });
            const auto& patch = patches()[slots[CComp2].patch];
            for (float beat : {2.75f, 3.f, 3.75f}) {
                const auto c = chordAt(chordsAt(bar), beat);
                int k = nearestInMask(beat == 3 ? 73 : beat < 3 ? 69 : 65, c.mask());
                if (k < patch.lo || k > patch.hi) continue;
                note(o, CComp2, beat, beat == 3 ? 0.33f : 0.13f, k, beat == 3 ? 0.68f : 0.56f, 9);
                layer[RComp2] = 1;
            }
        }
    } else if (id == "afrobeat") {
        const bool solo = active(CLead);
        const bool turn = bar % 4 == 3;
        part(CBass, [](auto& n) {
            // Round off the pluck, especially where the kick strikes too.
            n.vel = std::min(n.vel, 0.58f + 0.31f * (n.vel - 0.58f));
            n.legato = n.beat == 0 ? 0.38f : 0.54f;
            n.ms += 6;
        });
        part(CComp, [&](auto& n) {
            bool up = n.beat == warp(1.25f) || n.beat == warp(3.25f);
            n.vel *= up ? 0.99f : 1.08f;
            n.dur = std::min(n.dur, up ? 0.29f : 0.45f);
            n.mute = up ? 0.17f : 0.f;
            n.ms -= 5;
        });
        if (full && !active(CComp2) && active(CComp) && (peak || !answer || !solo || bar % 2)) {
            // Leave room for the first guitar's pickup on the fourth bar.
            if (!turn) reply(CComp2, RComp2, 0.25f, 0.20f, 0.54f);
            reply(CComp2, RComp2, bar % 2 ? 0.75f : 1.f, 0.31f, 0.63f);
            reply(CComp2, RComp2, 1.75f, 0.19f, 0.55f);
            reply(CComp2, RComp2, answer ? 2.25f : 2.75f, 0.22f, 0.56f);
            if (!turn) reply(CComp2, RComp2, 3.5f, 0.32f, 0.61f);
        }
        part(CComp2, [&](auto& n) {
            n.dur = std::min(n.dur, n.beat == warp(1.75f) ? 0.17f : 0.34f);
            n.vel *= solo ? 0.85f : 0.94f;
            n.ms += 6;
        });
        thin(CSnare, 0.88f);
        thin(CKick, 0.99f);
        if (full && active(CComp) && !active(CPerc)) {
            for (float beat : {0.f, 2.25f}) hand(68, beat, 0.46f);
            for (float beat : {0.75f, 1.5f, 3.f, 3.5f}) hand(67, beat, 0.39f);
            for (float beat : {0.f, 1.5f, turn ? 2.75f : 2.5f}) hand(64, beat, 0.61f);
            for (float beat : {0.75f, 1.75f, turn ? 3.5f : 3.25f}) hand(63, beat, 0.55f);
        }
        part(CPerc, [&](auto& n) {
            if (n.key == 70 || n.key == 71) { n.vel *= 1.23f; n.ms -= 7; }
            if (n.key == 67 || n.key == 68) {
                n.dur = n.key == 68 ? 0.34f : 0.19f;
                n.vel *= solo ? 0.82f : 0.95f;
            }
            if (n.key >= 62 && n.key <= 64) {
                n.vel = std::min(0.90f, n.vel * 1.21f);
                n.dur = n.key == 64 ? 0.59f : n.key == 63 ? 0.34f : 0.15f;
                n.ms += n.key == 64 ? 8 : -3;
            }
        });
        line(0.82f, 4, 71);
        // Short sax pickups lean into the riff, leaving the drum and
        // second guitar exposed at the end of the four-bar phrase.
        if (turn && full && !spec.blend) leaveLastBeat();
        part(CLead, [&](auto& n) {
            if (n.dur > 0.66f) n.swell = answer ? -0.38f : 0.28f;
            if (n.beat != std::floor(n.beat)) n.legato = answer ? 0.56f : 0.33f;
        });
        if (full && owns(CStab, RStab) && !active(CStab) && bar % 2) {
            // The low brass ask a short question. Leave the start of
            // the next answer to the soloist, then open into two voices.
            if (!turn) {
                for (float beat : {0.75f, 1.5f, 2.25f}) {
                    if (solo && at(CLead, beat)) continue;
                    bool rise = bar % 8 < 4 ? beat == 1.5f : beat == 2.25f;
                    int key = nearestInMask(rise ? 61 : 55, chordAt(chordsAt(bar), beat).mask());
                    note(o, CStab, beat, beat == 2.25f ? 0.63f : 0.32f, key, solo ? 0.60f : 0.71f, -5);
                    layer[RStab] = 1;
                }
            } else {
                if (!solo) reply(CStab, RStab, 0.5f, 0.48f, 0.62f);
                reply(CStab, RStab, 1.5f, 0.32f, 0.66f);
                reply(CStab, RStab, 2.25f, 0.32f, 0.62f);
                reply(CStab, RStab, 3.f, 0.63f, 0.69f);
            }
        } else if (full && turn && active(CStab) && owns(CStab, RStab) && space(3) > 0.55f) {
            reply(CStab, RStab, 3.f, 0.58f, 0.66f);
        }
        horns();
    }
}
} // namespace mg
