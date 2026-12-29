// Santo Domingo, Sinaloa, Jalisco, Rio, Goiânia and San Juan.

// ---------------------------------------------------------------- bachata
void bachataBand(Style& s) {
    tempo(s, 122, 130, 137); feel(s, 0, 0, .26f, 0);
    drumkit(s, {{"kit_rock", 1}}, false);
    cast(s, {{RBass, {{"bass_finger", 1}}},
             {RComp, {{"segunda", 1}}},
             {RArp, {{"requinto", 1}}},
             {RLead, {{"requinto", 4}, {"gtr_clean", 1}}},
             {RPad, {{"strings", 1}, {"strings_synth", 1}}}});
    reply(s, {{"requinto", 1}});
    charts(s, {"minor i bVII bVI V7", "harmonic i iv V7 i", "minor i bVI bIII bVII", "harmonic i iv i V7", "minor iv bVII bIII bVI", "major I vi ii V7", "minor s: i bVII bVI V7", "harmonic b: iv i V7 i"});
    plan(s, {"i8 a16 b16 s8 a8 b16 s8 b8 o4", "i8 a8 b8 a8 b8 s16 k8 b16 s8 o4", "i4 b8 a16 b16 s16 a8 b16 o4"});
    mix(s, .22f, 1.1f, .12f, 0, .72f, .85f, .4f, .1f);
}
void bachata(Stage& s) {
    if (closing(s, Voicing::Triad, 0)) return;
    const char l = s.l;
    const bool mambo = l == 's', majao = s.peak, soft = l == 'k', open = l == 'i' && s.bar < 2;
    // Güira and bongo: derecho under the verse, majao in the chorus, mambo for the break.
    if (!open) {
        s.hand(Cabasa, mambo ? "9.669.669.669.66" : majao ? "9...8.7.9...8.7.|9...8.7.9...8.76" : "8.6.9.6.9.6.8.64", soft ? .75f : 1.05f);
        s.hand(Shaker, mambo ? "7.557.557.557.55" : "5.4.6.4.6.4.5.4.", .85f);
        if (mambo) s.hand(Cowbell, "7...7...7...7.6.", .6f);
        else s.hand(BongoH, majao ? "7..56...7..5....|7..56...7..5.55." : "7.4.5.4.7.5...5.|7.4.5.4.7.5...55", .85f);
        s.hand(BongoL, majao || mambo ? "..........6.8...|......6.....8.6." : "............9...|............9.5.", .95f);
        if (mambo) { s.hand(Conga, "..6..6..6..6.66.", .75f); s.hand(Tumba, "8.....7.....8...", .7f); }
    }
    if (s.last && l != 'o') { s.rest({CPerc}); s.hand(BongoH, "7.5.7.557.77.7.7", .95f); s.hand(BongoL, "........6...8.8.", 1); s.hand(Cabasa, "8...8...........", 1); }
    // One, the off-beat before three, three and four.
    if (!open) s.low(mambo ? s.any({"1--1..5-1--1..5-|1--1..5-1-3-5-a-", "1..1..8.1..1..5.|1..1..8.1.3.5.a."}, 1) :
                     s.any({"1-----5-1---5---|1-----5-1---a---", "1-----1-5---1---|1-----3-5---a---", "1-------5---1---|1-----5-3---a---"}, 2), 31, soft ? .74f : .9f, mambo ? .72f : .9f);
    // The second guitar keeps a dry, choked pattern on one side.
    if (!open) s.comp(CComp, mambo ? "T..T..T.T..T.TT." : majao ? "r.T.T.T.r.T.T.T." : "r...t.t.r...t.t.", Voicing::Triad, 4, 52, 72, soft ? .5f : .68f, 6, .6f);
    // The requinto never strums: arpeggios inside the shape, a figure between the lines.
    const bool sing = (l == 'a' && s.in4 < 3) || s.peak || mambo;
    const char* roll = s.each({"1 . 5 . 1' . 3' . 5' . 3' . 1' . 5 .", "5 . 1' . 3' . 5' . 3' . 1' . 5 . 3 .", "1 5 1' . 3' . 1' . 5 1' 3' . 5' . 3' ."}, 3);
    if (l == 'i' || soft || (l == 'a' && s.in4 == 3) || l == 'o') s.line(CArp, roll, 64, {.onChord = true, .v = .78f, .gate = .9f});
    else if (l == 'a' || s.peak) s.line(CArp, roll, 60, {.onChord = true, .v = .5f, .gate = .8f});
    if (l == 'i' && s.bar >= s.bars / 2) s.sing(CLead, {.cells = {"X.x.x.X---x.x.x.", "x.x.X---x.x.X---"}, .lo = 67, .hi = 86, .centre = 76, .v = .86f, .gate = .85f, .grace = .7f, .salt = 5});
    if (sing) {
        Tune t{.cells = {"..x.x.x-X---x.x.", "x-x.x.X---..x.x.", "..X-x.x.x-X---..", "x.x.x.x.X-----.."}, .lo = 64, .hi = 85, .centre = 73, .v = .86f, .gate = .9f, .under = -2, .second = CCounter, .grace = .55f, .salt = 1};
        if (l == 'a') t.second = -1;
        if (s.peak) { t.salt = 2; t.centre = 76; t.cells = {"X---x-x-X-x-x---", "X-x-x---X---x-x-", "x-x-X---x-x-X---"}; }
        if (mambo) { t.salt = 3; t.centre = 77; t.leap = 3; t.v = .9f; t.gate = .7f; t.cells = {"x.xxx.x.x.xxX---", "xxx.x.x.xxx.x.X-", "x.x.xxx.X.x.xxx.", "X.xx.xx.X.xx.xx."}; }
        s.sing(CLead, t);
    }
    if (s.peak && s.turn) s.bed(CPad, Voicing::Open, 3, 55, 77, .42f, .3f);
    if (s.last && (s.peak || l == 'a') && s.vary(2, 4)) s.stop(2, {CPerc, CLead});
}

// ---------------------------------------------------------------- merengue
void merengueBand(Style& s) {
    tempo(s, 122, 136, 156); feel(s, 0, 0, .22f, 0);
    drumkit(s, {{"lofi", 2}, {"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_pick", 1}}},
             {RComp, {{"piano_bright", 2}, {"piano", 1}}},
             {RComp2, {{"accordion", 1}, {"gtr_funk", 1}}},
             {RArp, {{"saxes", 1}}},
             {RLead, {{"saxes", 4}, {"trumpets", 2}, {"acordeon", 1}}},
             {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"sax_tenor", 2}, {"trumpet", 1}});
    charts(s, {"harmonic i V7 V7 i", "major I V7 V7 I", "minor i bVII bVI V7", "harmonic i iv V7 i", "major I IV V7 I", "major I I V7 V7", "harmonic s: i V7 i V7", "major d: I V7 I V7"});
    plan(s, {"i4 b8 a16 b8 d16 k8 a8 d16 o4", "i8 a16 d16 s8 a8 k4 d24 o4", "i4 d8 a16 d16 s8 k8 d16 o4"});
    mix(s, .18f, .9f, .06f, 0, .75f, .8f, .45f, .15f);
}
void merengue(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool jaleo = l == 'd', chorus = l == 'b', bare = l == 'k', open = l == 'i' && s.bar < 1;
    // The güira scrapes on the beat and rises into the next one; the tambora's roll falls into the downbeat.
    s.hand(Cabasa, jaleo ? "9.369.459.369.46" : s.any({"9.248.348.249.35", "9.348.249.358.24"}, 8), 1.05f);
    if (!open) {
        s.kit(Kick, bare ? "8.......8......." : "8...8...8...8...", .92f);
        s.hand(Slap, s.any({"6..3..9.3..34.8.", "7.....9...3.5.8."}, 1), .9f);
        s.hand(Tumba, s.any({"......7.......8.|......7.....7.88", "......6.......8.|......6..6....88"}, 1), 1);
    }
    if (jaleo) { s.hand(Cowbell, "8...7...8...7...", .7f); s.kit(Clap, "....5.......5...", .5f); }
    if (s.last && !open) tumble(s, 3, {Snare, High, Low, Floor}, .8f);
    if (jaleo && s.bar == 0) s.hit(Crash, 0, .75f);
    if (!open) s.low(jaleo ? s.any({"1-..5-..1-..5-a.", "1..15...1..15.a."}, 2) : s.any({"1---5---1---5---|1---5---1---5-a-", "1---8-5-1---5---|1---8---5---a---", "1---5---8---5---|1---5---8-5-a---"}, 3), 31, .92f, .8f);
    if (!bare && !open) s.comp(CComp, s.each({"T.TT.T.TT.TT.T.T", "T..TT.T.T..TT.T.", ".T.TT.T..T.TT.T."}, 4), Voicing::Octaves, 2, 62, 79, .5f);
    if (!open) {
        // Montuno: octaves outside, thirds inside.
        s.line(CComp, s.each({"1 . 3 5 . 1' . 5 3 . 5 1' . 5 3 .", "5 1' . 3' . 1' 5 . 5 1' . 3' . 1' . 5", "1' . 5 3 . 5 1' . 5 . 3 5 . 1' 5 ."}, 5), 66, {.onChord = true, .v = bare ? .85f : .68f, .gate = .7f});
        s.comp(CComp2, "..t...t...t...t.", Voicing::Triad, 3, 57, 74, .56f);
    }
    // The saxes run in sixteenths; the trumpets punch the end of each pair of bars.
    if (jaleo || (l == 'i' && s.bar >= s.bars - 4 && !open)) {
        const char* riff = s.each({"5 5 3 5 . 1' 1' 7 1' . 5 5 6 5 3 .|5 5 3 5 . 1' 1' 7 1' . 2' 2' 1' 7 1' .",
                                   "1' 5 3 5 1' . 1' 5 1' 5 3 5 1' . . .|1' 5 3 5 1' . 2' 1' 7 1' 7 6 5 . . .",
                                   ". 3 5 1' . 3 5 1' . 3 5 1' 3' 2' 1' .|. 3 5 1' . 3 5 1' 7 . 6 . 5 . . .",
                                   "5 . 5 6 5 3 . 5 1' . 1' 2' 1' 5 . .|5 . 5 6 5 3 . 5 7 . 6 5 3 1 . ."}, 6);
        s.line(CLead, riff, 65, {.onChord = true, .v = .88f, .gate = .72f, .under = -2, .second = CCounter});
    } else {
        Tune t{.cells = {"x.x.x-X-..x.x.X-", "..x.x.x.X-x-X---", "X-x.x.x-X---....", "x.x.X-..x.x.X-.."}, .lo = 60, .hi = 80, .centre = 70, .v = .85f, .gate = .8f, .under = -2, .second = CCounter, .grace = .2f, .salt = 1};
        if (l == 'a') { if (s.in4 < 3) { t.second = -1; s.sing(CLead, t); } }
        else if (chorus) { t.salt = 2; s.sing(CLead, t); }
        else if (l == 's') { t.salt = 3; t.leap = 3; t.second = -1; t.cells = {"xxx.xxx.x.xxX---", "x.xxx.x.xxx.X-..", "xx.xx.xxX-..xxx."}; s.sing(CLead, t); }
        if (l == 'a' && s.in4 == 3) s.line(CArp, "5 5 6 5 . 3 5 . 1' . 5 . 3 . . .", 65, {.onChord = true, .v = .7f, .gate = .7f});
    }
    if (jaleo || chorus) s.comp(CStab, s.any({"................|........T..T..T.", "................|....T..T....T.T."}, 7), Voicing::Triad, 4, 60, 79, .86f);
    if (bare) s.hand(Doum, "8..8..8.8..8.88.", .9f);
    if (jaleo && s.in8 == 7) s.stop(2.5f, {CPerc, CKick, CSnare, CCym});
}

// ---------------------------------------------------------------- the regional bands of northern Mexico
// Bass on the beat, chords between: a polka in four, a waltz in three.
void oompah(Stage& s, int chords, Voicing shape, int size, int lo, int hi, float v, int reg, bool walk) {
    if (s.beats == 3) {
        s.low(walk ? s.any({"3:1-----------|3:5-----------|3:1-----------|3:1---3---a---", "3:1-----------|3:5-------a---"}, 90) : "3:1-----------|3:5-----------", reg, .92f, .7f);
        if (chords >= 0) s.comp(chords, "3:....T...T...", shape, size, lo, hi, v, 5);
    } else {
        s.low(walk && s.in4 == 3 ? "1---5---3---a---" : s.any({"1---5---1---5---", "1---5---1---v---"}, 91), reg, .92f, .62f);
        if (chords >= 0) s.comp(chords, "..T...T...T...T.", shape, size, lo, hi, v, 4);
    }
}

void bandaBand(Style& s) {
    tempo(s, 104, 122, 138); feel(s, 0, 0, .34f, 0);
    s.metres = {{4, 2}, {3, 1}};
    drumkit(s, {{"kit_rock", 1}}, false);
    s.percKit = "orch_perc";
    cast(s, {{RBass, {{"tuba", 1}}},
             {RComp, {{"charchetas", 1}}},
             {RComp2, {{"brass", 1}}},
             {RArp, {{"clarinets", 1}}},
             {RLead, {{"trumpets", 2}, {"clarinets", 2}}},
             {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"trumpets", 2}, {"clarinets", 2}});
    charts(s, {"major I I V7 V7", "major I IV V7 I", "major I V7 V7 I", "harmonic i i V7 i", "major I vi ii V7", "major b: IV I V7 I", "major s: I V7 V7 I"});
    plan(s, {"i8 a16 b16 s8 a16 b16 o4 e4", "i8 b8 a16 b16 s16 b16 e4", "i4 a16 b8 s8 a8 k4 b16 e4"});
    mix(s, .22f, 1.f, .04f, 0, .66f, .8f, .35f, .1f);
}
void banda(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool waltz = s.beats == 3, full = s.peak, solo = l == 's', open = l == 'i' && s.bar < 2, bare = l == 'k';
    // Tambora with its cymbal on the beat, a restless tarola between. Two drummers on their feet, no drum kit.
    if (!open) {
        const bool roll = s.last || s.in8 == 7;
        if (waltz) {
            s.hand(BassDrum, "3:9...........", .92f);
            s.hand(Crash, full ? "3:5...4...4..." : "3:4...........", .5f);
            s.hand(Snare, roll ? "3:....5...7788" : full ? "3:....6.4.6.44|3:....6.4.6666" : "3:....5...5.33", .74f);
        } else {
            s.hand(BassDrum, full ? "9...7...9...7..." : "9.......9.......", .92f);
            s.hand(Crash, full ? "5...4...5...4..." : "4.......4.......", .5f);
            s.hand(Snare, roll ? "..6...6.6.6.7788" : full || solo ? "4.746.744.746.74|4.746.744.746677" : "..6...6...6..36.|..6...6...6.4664", .72f);
        }
        if (roll) s.hand(BassDrum, waltz ? "3:..........8." : "..............8.", .9f);
    }
    if (!open) oompah(s, CComp, Voicing::Triad, 3, 55, 74, full ? .72f : .64f, 31, true);
    if (bare) { s.rest({CPerc, CComp}); s.low(waltz ? "3:1.3.5.6.5.3." : "1.3.5.6.8.6.5.3.", 31, .95f, .6f); }
    // Clarinets flutter above, trumpets answer in thirds, trombones close the phrase.
    const bool clar = s.in8 < 4;
    Tune t{.cells = {"x.x.x-X-..x.x.X-", "X---x.x.x-X-....", "x-x-X---x.x.X---"}, .lo = 60, .hi = 82, .centre = 71, .v = .88f, .gate = .84f, .under = -2, .second = CCounter, .grace = .2f, .salt = 1};
    if (waltz) t.cells = {"3:x---x-x-X---", "3:X-------x-x-", "3:X-----x-x-x-", "3:x-x-x-x-X---"};
    if (l == 'i') { t.salt = 7; s.sing(CLead, t); }
    if (l == 'a' && s.in4 < 3) { t.second = -1; t.v = .76f; s.sing(CLead, t); }
    if (full) { t.salt = 2; t.centre = 74; s.sing(CLead, t); }
    if (solo) { t.salt = 3; t.leap = 3; t.gate = .6f; t.cells = waltz ? std::vector<const char*>{"3:xxxxxxx.x.X-", "3:x.xxx.xxX---"} : std::vector<const char*>{"xxxxx.xxx.xxX---", "x.xxxxx.xxxxX-..", "xxx.xxx.xxxxxxX-"}; s.sing(CLead, t); }
    if ((l == 'a' && s.in4 == 3) || (full && !clar)) s.line(CArp, waltz ? "3:5' 6' 5' 3' 1' 3' 5' 3' 1' 5 3 1" : "5' . 5' 6' 5' 3' 1' 3' 5' 3' 1' 5 3 5 1' .", 69, {.onChord = true, .v = .74f, .gate = .7f});
    if (full || l == 'i') s.comp(CComp2, waltz ? "3:X-----------" : "X-------x-------|X-------x-...T.T", Voicing::Open, 3, 48, 67, .6f, 0, .9f);
    if (full && s.in4 == 3) s.comp(CStab, waltz ? "3:....T...T..." : "........T..T..T.", Voicing::Triad, 4, 57, 76, .84f);
    if (s.last && (l == 'a' || full) && s.vary(2, 5)) s.stop(s.beats - 1, {CBass, CPerc});
}

void nortenoBand(Style& s) {
    tempo(s, 98, 116, 134); feel(s, 0, 0, .26f, 0);
    s.metres = {{4, 3}, {3, 1}};
    drumkit(s, {{"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_flat", 3}, {"bass_upright", 1}, {"bass_finger", 1}}},
             {RComp, {{"bajosexto", 1}}},
             {RArp, {{"acordeon", 1}}},
             {RLead, {{"acordeon", 4}, {"sax_alto", 1}}},
             {RComp2, {{"acordeon", 1}}}});
    reply(s, {{"acordeon", 2}, {"sax_alto", 1}});
    charts(s, {"major I V7 V7 I", "major I I V7 I", "major I IV V7 I", "major I vi IV V7", "harmonic i V7 V7 i", "major b: IV I V7 I"});
    plan(s, {"i8 a16 b16 s8 a16 b16 e4", "i8 a8 b8 s8 a16 b16 s8 b8 e4", "i4 b8 a16 s16 b16 e4"});
    mix(s, .16f, .8f, .06f, 0, .68f, .75f, .4f, .1f);
}
void norteno(Stage& s) {
    if (closing(s, Voicing::Triad)) return;
    const char l = s.l;
    const bool waltz = s.beats == 3, solo = l == 's', open = l == 'i' && s.bar < 1, full = s.peak;
    // Redova: the snare chatters between the bass drum's steps.
    if (!open) {
        if (waltz) { s.kit(Kick, "3:9..........."); s.kit(Snare, "3:....7...7...|3:....7...7.44", .72f); s.kit(Hat, "3:6...6.4.6.4.", .9f); }
        else {
            s.kit(Kick, "9...7...9...7...|9...7...9...7.5.");
            s.kit(Snare, full || solo ? "..558.55..558.55|..558.55..55857." : "..5.8.5...5.8.5.|..5.8.5...5.8.55", .8f);
            s.kit(Hat, "5.7.5.7.5.7.5.7.", .8f);
        }
        if (s.last || s.in8 == 7) { clear(s, CSnare, s.beats - 1); tumble(s, s.beats - 1, {Snare, High, Low, Floor}, .8f); }
        if (s.bar == 0 && (full || solo)) s.hit(Crash, 0, .72f);
    }
    if (!open) oompah(s, CComp, Voicing::Guitar, 5, 45, 72, .72f, 31, true);
    // The accordion carries the intro and every gap; the saxophone doubles it a third away.
    Tune t{.cells = {"x.x.xxx.X-x.x-..", "xxx.x.x.x.xxX---", "x.xxx.xxX---x.x.", "X-x.x.x.xxx.X-.."}, .lo = 62, .hi = 79, .centre = 71, .v = .88f, .gate = .66f, .under = -2, .second = CCounter, .grace = .35f, .salt = 1};
    if (waltz) t.cells = {"3:x.x.X---x.x.", "3:X---x.x.x-x-", "3:x-x-x-x-X---", "3:xxx.X---x-x-"};
    if (l == 'i' || solo) { t.leap = 3; s.sing(CLead, t); }
    else if (l == 'a') {
        Tune v{.cells = {"..x-x-x-X---x-..", "x-x-X-----..x-x-", "..X---x-x-X-----"}, .lo = 60, .hi = 76, .centre = 67, .v = .74f, .gate = .92f, .salt = 2};
        if (waltz) v.cells = {"3:x---X-----x-", "3:X-------x---", "3:x---x---X---"};
        if (s.in4 < 3) s.sing(CLead, v); else s.sing(CArp, t);
    } else if (full) { t.salt = 3; t.centre = 73; t.gate = .85f; t.cells = waltz ? std::vector<const char*>{"3:X---x---x---", "3:X-------x-x-", "3:x-x-X-------"} : std::vector<const char*>{"X---x-x-X---x-x-", "x-x-X---x-x-X---", "X-x-x-X---x-x-.."}; s.sing(CLead, t); }
    if (l == 'a' || full) s.comp(CComp2, waltz ? "3:....t...t..." : "..t...t...t...t.", Voicing::Triad, 3, 60, 77, .42f);
    if (s.last && l == 'a') s.stop(s.beats - 1, {CSnare, CCym, CArp});
}

void corridoBand(Style& s) {
    tempo(s, 98, 118, 142); feel(s, 0, 0, .34f, 0);
    s.metres = {{4, 2}, {3, 1}};
    drumkit(s, {{"kit_rock", 1}}, false);
    cast(s, {{RBass, {{"bass_upright", 2}, {"tuba", 1}}},
             {RComp, {{"bajosexto", 1}}},
             {RArp, {{"requinto", 1}}},
             {RLead, {{"trombone", 3}, {"requinto", 2}}},
             {RStab, {{"charchetas", 1}}}});
    reply(s, {{"trombone", 2}, {"horns", 1}});
    charts(s, {"minor i bVII bVI V7", "minor i iv bVII bIII", "major I iii IV V7", "minor i bVI bIII bVII", "harmonic i iv V7 i", "major I vi ii V7", "major I bVII IV I"});
    plan(s, {"i8 a16 b8 s8 a16 b16 s8 o4", "i8 a16 s8 a8 b16 k4 b8 o4", "i4 b8 a16 s16 a8 b16 o4"});
    mix(s, .16f, .8f, .05f, 0, .6f, .75f, .35f, .08f);
}
void corrido(Stage& s) {
    if (closing(s, Voicing::Guitar, 0)) return;
    const char l = s.l;
    const bool waltz = s.beats == 3, full = s.peak, solo = l == 's', open = l == 'i' && s.bar < 4, bare = l == 'k';
    // No drummer: the double bass is slapped, the guitars are the pulse.
    if (!open && !bare) {
        s.low(waltz ? s.any({"3:1---1-x-5-x-|3:1---x-3-5-a-", "3:1--x5--x1-a-"}, 1) : s.any({"1--x5-x-1--x5-1-|1--x5-x-3-1-5-a-", "1-1-x-5-1-x-5-x-|1-1-x-5-6-5-3-a-", "1---5-x-1-5-x-8-|1---5-x-1-3-5-a-"}, 2), 31, .94f, .72f);
        s.hand(CajonS, waltz ? "3:....5...5.3." : "..5...5...5..35.", .5f);
        s.hand(CajonB, waltz ? "3:5..........." : "5.......5.......", .42f);
    }
    if (bare) s.low(waltz ? "3:1..........." : "1...............", 31, .95f, .5f);
    if (!open) s.comp(CComp, waltz ? s.any({"3:r...D.u.D.u.", "3:r...T.T.D.u."}, 3) : s.any({"r.T.f.T.r.T.f.Tu", "r.D.fuD.r.D.fuDu", "r.T.fuT.r.TufuT."}, 4), Voicing::Guitar, 5, 45, 71, full ? .78f : .68f, 5, .5f);
    // Twelve-string runs in sixteenths, tumbling down the neck.
    const char* run = waltz ? "3:5' 3' 1' 5 1' 3' 5' 3' 1' 5 3 1" : s.each({"5' . 3' 1' 5 . 1' 3' 5' 3' 1' 5 6 5 3 .", "1' 3' 5' 3' 1' 5 1' 3' 6' 5' 3' 1' 5 . 3 .", "5 1' 3' 5' . 5' 6' 5' 3' . 1' 5 3 5 1' ."}, 5);
    if (l == 'i' || solo || bare || (l == 'a' && s.in4 == 3)) s.line(CArp, run, 64, {.onChord = true, .v = .86f, .gate = .75f});
    else if (full && s.in4 % 2) s.line(CArp, run, 64, {.onChord = true, .v = .6f, .gate = .7f});
    Tune t{.cells = {"..x-x-x-X---x-..", "x-x-x---X-----..", "..x-X---x-x-X---", "x-x-x-x-X---...."}, .lo = 48, .hi = 72, .centre = 60, .v = .84f, .gate = .9f, .under = -2, .second = CCounter, .grace = .4f, .salt = 1};
    if (waltz) t.cells = {"3:x---X---x---", "3:X-----x-x---", "3:x-x-X-------"};
    if (l == 'a' && s.in4 < 3) { t.second = -1; s.sing(CLead, t); }
    if (full) { t.salt = 2; t.centre = 64; s.sing(CLead, t); }
    if (solo && s.in4 >= 2) { t.salt = 3; t.leap = 3; t.centre = 65; s.sing(CLead, t); }
    if (!open && (full || solo)) s.comp(CStab, waltz ? "3:....T...T..." : "..T...T...T..TT.", Voicing::Triad, 3, 55, 72, .7f);
    if (s.last && l != 'o' && s.vary(2, 6)) s.stop(s.beats - 1.5f, {CArp});
}

// ---------------------------------------------------------------- mariachi and ranchera
void mariachiBand(Style& s) {
    tempo(s, 96, 114, 132); feel(s, 0, 0, .34f, 0);
    s.metres = {{6, 2}, {4, 3}, {3, 1}};
    drumkit(s, {{"kit_rock", 1}}, false);
    s.percs.clear();
    cast(s, {{RBass, {{"guitarron_ring", 1}}},
             {RComp, {{"vihuela", 1}}},
             {RComp2, {{"gtr_ring", 1}}},
             {RArp, {{"violin", 1}}},
             {RPad, {{"strings", 1}}},
             {RLead, {{"trumpets", 3}, {"violin", 1}}},
             {RStab, {{"strings", 1}}}});
    reply(s, {{"trumpets", 3}, {"violin", 1}});
    charts(s, {"major I IV V7 I", "major I V7 V7 I", "major I I V7 I", "major I IV I V7", "major b: IV I V7 I", "harmonic c: i iv V7 i", "major s: I V7 V7 I"});
    plan(s, {"i8 a16 b16 s8 a8 c8 b16 e4", "i8 b8 a16 b8 s16 b16 e4", "i4 a16 s8 b16 a8 s8 b16 e4"});
    mix(s, .26f, 1.3f, .03f, 0, .68f, .8f, .3f, .05f);
}
void mariachi(Stage& s) {
    if (closing(s, Voicing::Triad, 0)) return;
    const char l = s.l;
    const bool son = s.beats == 3 && s.o.beats == 3 && s.pick(3, 9) != 0, waltz = s.beats == 3 && !son, full = s.peak, open = l == 'i' && s.bar < 1;
    // The son mixes two metres: three quarters in the guitarrón against two dotted ones in the vihuela.
    if (!open) {
        if (son) {
            s.low(s.any({"3:1...5...8...|3:1.....5.....", "3:....5...8...|3:1...5...a...", "3:1...3...5...|3:8...5...a..."}, 1), 33, .95f, .8f);
            s.comp(CComp, s.any({"3:D.d.uuD.d.uu|3:D.D.uuD.u.d.", "3:D.uuD.D.uuD.|3:D.uuD.d.u.d."}, 2), Voicing::Triad, 4, 57, 76, full ? .82f : .72f, 5, .5f);
            s.comp(CComp2, "3:D...d.u.d.u.", Voicing::Guitar, 5, 45, 70, .5f, 6, .6f);
        } else {
            oompah(s, CComp, Voicing::Triad, 4, 57, 76, .78f, 33, true);
            s.comp(CComp2, waltz ? "3:....d...d.u." : "..d...d...d..ud.", Voicing::Guitar, 5, 45, 70, .5f, 6, .4f);
        }
    }
    // Two trumpets in thirds, the violins between their phrases.
    const bool brass = (s.in8 < 4) == (s.turn % 2 == 0);
    Tune t{.cells = {"3:x-x-x-X---x-", "3:X-----x-x-x-", "3:x-xxx-X-----", "3:x-x-X---x-x-"}, .lo = 62, .hi = 82, .centre = 72, .v = .92f, .gate = .82f, .under = -2, .second = CCounter, .grace = .15f, .salt = 1};
    if (s.beats != 3) t.cells = {"x.x.X-x-x-X-....", "X---x.x.X-x-X---", "x-xxx-x-X---x-x-"};
    if (l == 'i' || l == 's') { if (l == 's') { t.salt = 3; t.leap = 3; t.gate = .62f; if (s.beats == 3) t.cells = {"3:x.xxx.xxx.X-", "3:xxxxx.x.X-..", "3:x.x.xxxxX---"}; } s.sing(CLead, t); }
    else if (full) { t.salt = 2; if (brass) s.sing(CLead, t); }
    else if (l == 'a' && s.in4 >= 2 && s.bar >= 4) { t.salt = 4; t.v = .8f; s.sing(CLead, t); }
    if ((full && !brass) || l == 'c' || (l == 'a' && s.in4 < 3)) {
        Tune v{.cells = {"3:X-------x---", "3:x---X-------", "3:x-x-x---X---"}, .lo = 60, .hi = 84, .centre = l == 'a' ? 67 : 74, .v = l == 'a' ? .72f : .84f, .gate = .96f, .grace = .5f, .salt = 5};
        if (s.beats != 3) v.cells = {"X---x---X-------", "x-x-X---x-x-X---", "X-----x-x---X---"};
        s.sing(CArp, v);
    }
    if (full) s.bed(CPad, Voicing::Open, 3, 57, 79, .5f, .3f);
    if (s.in4 == 3 && (full || l == 's')) s.comp(CStab, s.beats == 3 ? "3:T...T...T..." : "T...T...T.......", Voicing::Triad, 4, 60, 80, .8f);
    if (s.last && l != 'i') s.stop(s.beats - 1, {CLead, CCounter});
}

void rancheraBand(Style& s) {
    tempo(s, 92, 112, 140); feel(s, 0, 0, .36f, 6);
    s.metres = {{3, 2}, {4, 2}};
    drumkit(s, {{"kit_brush", 1}}, false);
    s.percs.clear();
    cast(s, {{RBass, {{"guitarron", 2}, {"bass_upright", 1}}},
             {RComp, {{"vihuela", 2}, {"gtr_nylon", 1}}},
             {RComp2, {{"gtr_nylon", 1}}},
             {RPad, {{"strings", 1}}},
             {RArp, {{"trumpet", 1}}},
             {RLead, {{"violin", 4}, {"trumpets", 1}}}});
    reply(s, {{"violin", 1}, {"trumpet", 1}});
    charts(s, {"major I I V7 V7", "major I IV V7 I", "major V7 I V7 I", "major I V7 V7 I", "major b: IV I V7 I", "minor i iv V7 i", "major I vi ii V7"});
    plan(s, {"i8 a16 b16 s8 a8 b16 e4", "i8 a16 b16 c8 s8 b16 e4"});
    mix(s, .3f, 1.5f, .04f, 0, .58f, .8f, .3f, .05f);
    s.rubato = .25f;
}
void ranchera(Stage& s) {
    if (closing(s, Voicing::Triad, 0)) return;
    const char l = s.l;
    const bool waltz = s.beats == 3, full = s.peak, open = l == 'i' && s.bar < 1;
    if (!open) {
        oompah(s, CComp, Voicing::Triad, 4, 55, 74, full ? .8f : .68f, 33, true);
        s.comp(CComp2, waltz ? "3:r-----d.d.u.|3:r---d.u.d.u." : "r-..d.u.f-..d.u.", Voicing::Guitar, 5, 45, 69, .5f, 9, .8f);
    }
    // A singer with a long breath; trumpets fill the held notes.
    Tune t{.cells = {"3:x---X-------", "3:X-------x-x-", "3:x-x-X-------", "3:X-----x-X---"}, .lo = 58, .hi = 81, .centre = full ? 72 : 67, .v = full ? .9f : .78f, .gate = .98f, .grace = .7f, .salt = full ? 2 : 1};
    if (!waltz) t.cells = {"..x-x-X-----x-x-", "X-----x-x-X-----", "x-x-X-------x-x-"};
    if (l == 'i' || l == 's') { t.salt = 3; t.second = CCounter; t.under = -2; s.sing(CLead, t); }
    else if (full) { t.second = CCounter; t.under = -2; s.sing(CLead, t); }
    else if (l == 'a' || l == 'c') { if (s.in4 < 3) s.sing(CLead, t); }
    if ((l == 'a' && s.in4 == 3) || (full && s.in4 == 3)) s.line(CArp, waltz ? "3:. . 5 . 1' . 3' . 2' . 1' ." : ". . 5 . 1' . 3' . 2' . 1' . 7 . 5 .", 67, {.onChord = true, .v = .78f, .gate = .7f});
    if (full || l == 'c') s.bed(CPad, Voicing::Open, 4, 53, 79, .56f, .4f);
    if (s.last && full) s.stop(s.beats - 1, {CLead, CCounter, CArp});
}

// ---------------------------------------------------------------- pagode
void pagodeBand(Style& s) {
    tempo(s, 82, 92, 104); feel(s, 0, .22f, .34f, 3);
    drumkit(s, {{"kit_brush", 1}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"gtr_low7", 1}, {"bass_flat", 1}}},
             {RComp, {{"cavaquinho", 1}}},
             {RComp2, {{"gtr_nylon", 1}}},
             {RArp, {{"gtr_low7", 1}}},
             {RLead, {{"trombone", 3}, {"flute", 2}, {"clarinet", 1}, {"cavaquinho", 1}}},
             {RPad, {{"strings_synth", 1}, {"organ_soft", 1}}}});
    reply(s, {{"flute", 1}, {"clarinet", 1}});
    charts(s, {"major I6 VI7 ii7 V7", "major Imaj7 I7 IV6 iv6", "major I6 ii7 V7 I6", "minor i iv7 V7 i", "major iii7 VI7 ii7 V7", "major b: IV6 V7 iii7 VI7", "minor i i7 iv7 V7"});
    plan(s, {"i8 a16 b16 a8 b16 k8 b16 o4", "i4 b8 a16 b16 s8 a8 b16 o4", "i8 a8 b8 a8 b8 s8 k8 b16 o4"});
    mix(s, .22f, 1.f, .05f, 0, .68f, .85f, .35f, .05f);
}
void pagode(Stage& s) {
    if (closing(s, Voicing::Open, 0)) return;
    const char l = s.l;
    const bool roda = l == 'k', full = s.peak, open = l == 'i' && s.bar < 2;
    // Pandeiro in sixteenths, repique de mão in the gaps, the tantã drops on two and four.
    s.hand(Jingle, s.any({"5.285.265.285.27", "4.27..285.27..38"}, 9), open ? .85f : 1);
    s.hand(Tamb, s.any({"8......5..6.8...", "8..5..6...5.8..."}, 1), .55f);
    if (!open) {
        s.hand(Tumba, s.any({"4...9..44...9.5.", "3...9...4..59..."}, 2), roda ? 1.15f : 1.f);
        s.kit(Kick, "2...8...2...8..3", .8f);
        s.hand(Conga, s.any({"..6.55..6..5.6..", "5..6.5..5..6.55."}, 3), roda ? 1.05f : .78f);
        s.hand(Slap, "...6...6..6....6", roda ? 1.f : .7f);
        if (roda || full) s.hand(WoodH, s.any({"6.6..6.6..6.6..6", "6..6..6...6..6.."}, 4), .55f);
    }
    if (roda || (full && s.turn)) { s.hand(Clap, "....7.......7...", .8f); s.hand(AgogoH, "5..5.5..", .5f); }
    if (s.last) s.hand(Tumba, "............8.88", 1);
    if (!open) s.low(s.any({"1.......5-..1-5-|1-..1.8-5-..1-a-", "1---..1-5-----a-|1---..3-5---6-a-"}, 5), 31, .86f, .82f);
    // Cavaquinho: the teleco-teco rhythm, choked by the left hand.
    if (!roda) s.comp(CComp, s.any({"T.TT.T.T.TT.T.T.", "T.T.T.TT.T.T.TT.", "D.uT.uT.uT.uT.uT"}, 6), Voicing::Triad, 4, 62, 79, full ? .82f : .7f, 5, .45f);
    s.comp(CComp2, s.any({"r..d..d.f..d..d.", "r.d..d..f.d..d.d"}, 7), Voicing::Rootless, 4, 50, 69, .58f, 4, .6f);
    // The seven-string guitar walks between the chords.
    if (!open && s.bar % 2 == 1) s.line(CArp, s.any({". . . . . . . . 5 . 3 2 1 . 7, .", ". . . . 1 . 2 3 5 . 6 5 3 . 2 ."}, 8), 45, {.onChord = true, .v = .74f, .gate = .8f});
    Tune t{.cells = {"..x.x.x-X-x.x-..", "x.x-..x.x-X-----", "..xxx-X-..x.x-x.", "X-..x.x.x-x-X---"}, .lo = 62, .hi = 84, .centre = 70, .v = .8f, .gate = .88f, .grace = .35f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (l == 'i' && !open) { t.salt = 5; s.sing(CLead, t); }
    if (full) { t.salt = 2; t.centre = 74; t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (l == 's') { t.salt = 3; t.leap = 3; t.cells = {"x.xxxxx.x.xxX-..", "..xxx.xxX-x.xxx.", "xxxxx.x.X---..x."}; s.sing(CLead, t); }
    if (roda && s.bar >= s.bars / 2) { t.salt = 4; t.centre = 69; s.sing(CLead, t); }
    if (full && s.turn) s.bed(CPad, Voicing::Open, 4, 53, 76, .42f);
    if (s.last && l == 'a') s.stop(3, {CPerc, CArp});
}

// ---------------------------------------------------------------- sertanejo
void sertanejoBand(Style& s) {
    tempo(s, 92, 106, 132); feel(s, 0, 0, .24f, 0);
    drumkit(s, {{"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_pick", 1}}},
             {RComp, {{"gtr_steel", 1}}},
             {RComp2, {{"accordion", 1}}},
             {RArp, {{"requinto", 1}, {"gtr_steel", 1}}},
             {RLead, {{"accordion", 3}, {"gtr_lead", 1}}},
             {RPad, {{"organ", 1}, {"strings_synth", 1}}},
             {RStab, {{"gtr_crunch", 1}}}});
    reply(s, {{"accordion", 1}, {"gtr_clean", 1}});
    charts(s, {"major I V vi IV", "major vi IV I V", "minor i bVI bIII bVII", "major I ii IV V", "major I IV vi V", "major b: IV V I vi", "major p: ii IV V V"});
    plan(s, {"i8 a16 p4 b16 s8 a8 p4 b16 b8 e4", "i8 a8 b8 a8 p4 b16 k8 b16 e4", "i4 b8 a16 p4 b8 s8 k4 b16 e4"});
    mix(s, .26f, 1.2f, .12f, 0, .62f, .85f, .5f, .18f);
}
void sertanejo(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const int groove = s.pick(3, 1);            // vaneira, arrocha, or straight pop rock
    const bool full = s.peak || l == 's', soft = l == 'k' || (l == 'a' && s.turn == 0 && s.bar < s.bars / 2), open = l == 'i' && s.bar < 2;
    if (!open && !soft) {
        if (groove == 0) { s.kit(Kick, "9.....7.8.....5.|9.....7.8...5.5."); s.kit(Snare, "....8..4..4.8...|....8..4..4.8..4"); }
        else if (groove == 1) { s.kit(Kick, "9.....8...8.....|9.....8...8...6."); s.kit(full ? Snare : Rim, "....8.......8...|....8.......8.4."); }
        else { s.kit(Kick, "9.......8.8.....|9.....5.8.8....."); s.kit(Snare, "....9.......9..."); }
        s.kit(full && groove == 2 ? Open : Hat, full ? "7...6...7...6..." : "6.4.6.4.6.4.6.4.", .85f);
        s.hand(Tamb, full ? "..5...5...5...5." : "................", .7f);
        if (s.bar == 0 && full) s.hit(Crash, 0, .8f);
        if (s.last) { clear(s, CSnare, 3); tumble(s, 3, {Snare, High, Low, Floor}, .84f); }
    } else if (soft) { s.hand(CajonB, "8.....6.7.......", .8f); s.hand(CajonS, "....7.......7..4", .75f); s.hand(Shaker, "6.4.6.4.6.4.6.4.", .8f); }
    if (!open && !(l == 'k' && s.bar < s.bars / 2)) s.low(groove == 0 ? "1-----1-5---1---|1-----1-5---a---" : groove == 1 ? "1-----5---1---5-|1-----5---1---a-" : "1-1-1-1-1-1-1-1-|1-1-1-1-1-1-5-a-", 31, .88f, groove == 2 ? .85f : .9f);
    s.comp(CComp, groove == 2 ? "D.d.D.ud.uD.D.du" : s.any({"D..uD.uud.uuD.du", "D...D.u.D.uuD.u."}, 2), Voicing::Guitar, 6, 42, 74, soft ? .56f : .66f, 7, .9f);
    // The sanfona opens the song and answers the singer every fourth bar.
    Tune h{.cells = {"x-x.x-X---x.x-..", "X---x.x.x-x-X---", "x.x.X---x.x.X---"}, .lo = 62, .hi = 79, .centre = 71, .v = .86f, .gate = .88f, .under = -2, .second = CCounter, .grace = .3f, .salt = 5};
    if (l == 'i' || l == 's') s.sing(CLead, h);
    if (l == 'a') { if (s.in4 == 3) { h.second = -1; s.sing(CLead, h); } else s.line(CArp, s.each({". . 5 . 1' . 3' . 5 . 1' . 3' . 1' .", "1 . 5 . 1' . 5 . 3' . 1' . 5 . 3 ."}, 3), 57, {.onChord = true, .v = .6f, .gate = .9f}); }
    if (full || l == 'p') s.comp(CComp2, l == 'p' ? "X-------x-------" : s.any({"X-----x---x-----", "..T...T...T...T."}, 4), Voicing::Triad, 3, 60, 77, .56f);
    if (s.peak) { Tune t{.cells = {"x-x-x-X---x-x-..", "X-x-x---X---x-x-", "..x-x-x-X-x-X---"}, .lo = 62, .hi = 79, .centre = 72, .v = .9f, .gate = .94f, .under = -2, .second = CCounter, .grace = .3f, .salt = 2}; s.sing(CLead, t); }
    if (full) s.bed(CPad, Voicing::Open, 4, 53, 76, .4f);
    if (s.peak && groove == 2) s.comp(CStab, "X-------X-------", Voicing::Power, 3, 40, 60, .6f, 4);
    if (l == 'p' && s.last) s.stop(3);
}

// ---------------------------------------------------------------- funk carioca
void funkcariocaBand(Style& s) {
    loop(s);
    tempo(s, 128, 131, 150); feel(s, 0, 0, .06f, 0);
    drumkit(s, {{"electro", 2}, {"dembow", 1}, {"808", 1}});
    cast(s, {{RBass, {{"bass_808", 2}, {"bass_dirt", 2}}},
             {RComp, {{"synth_stab", 1}, {"organ_stab", 1}}},
             {RArp, {{"pluck_soft", 1}, {"arp_square", 1}, {"kalimba", 1}}},
             {RLead, {{"vocal_cut", 4}, {"flute", 2}, {"lead_square", 1}, {"bell_808", 1}}},
             {RStab, {{"vocal_cut", 1}, {"brass_stab", 1}}}});
    charts(s, {"minor i i i i", "phrygian i i bII i", "minor i i bVI bVII", "phrygdom I I bII I", "harmonic i i V V"});
    plan(s, {"i4 a8 u4 d16 k8 a8 u4 d16 o4", "i8 d8 a8 u4 d16 k8 d16 a8 d8 o4", "i4 a16 u4 d16 k4 u4 d16 o4"});
    mix(s, .1f, .7f, .1f, .08f, .66f, .75f, .6f, .45f);
    s.kind = LeadKind::Riff;
}
void funkcarioca(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, bare = l == 'k', build = l == 'u', open = l == 'i' && s.bar < 2;
    // Tamborzão: three, three, four, two, four. The beat is the song.
    if (!build && !open) {
        s.kit(Kick, s.any({"9..5..8...7.7.5.|9..5..8.7.7.7...", "9.....8..7..7..5|9.....8..7..7.7.", "9..7..7...7.8..."}, 1));
        s.kit(Clap, s.any({"...8..8...8.8...", "...8..8...8.8...|...8..8...8.8.66"}, 2), bare ? .8f : 1);
        s.kit(Snare, "...5..5...5.6...", .7f);
        if (drop) { s.hand(Conga, s.any({"6.77..7.6.77.77.", "..6.77..6.7.77.7"}, 3), .95f); s.hand(Tumba, "7.....7.....7...", .9f); }
    }
    s.hand(Shaker, bare ? "................" : "5.555.555.555.55", .55f);
    if (drop && s.vary(2, 4)) s.hand(Cowbell, "..6..6...6..6...", .55f);
    if (drop) s.low(s.any({"1-....1-..1-1---|1-....1-..h-1---", "1..1..1...1-8---|1..1..1...1-h---", "1-----..1-1-3-1-"}, 5), 29, .96f, .8f, -3);
    else if (l == 'a') s.low("1-------........|1-------....h-1-", 29, .84f, .8f);
    // A cut voice or a cheap flute repeats one hook until the drums take over.
    const std::string hook = s.pick(3, 8) == 0 ? s.riff({"xx.x..x.xx.x.x..", "x.xx.x..x.xx....", "x..x..x.xx.x....", ".xx.x.x..xx.x..."}, "1 2 3 4 5 1'", 6) : s.any({"1 1 . 1 . . 5 . 1 1 . 1 . 3 . .|1 1 . 1 . . 5 . 4 . 3 . 1 . . .", ". 5 5 . 5 . 3 . 5 . 4 . 3 . 1 .|. 5 5 . 5 . 3 . 1 . . . . . . .",
                              "1' . 1' . 7 . 1' . . 5 . 5 7 . . .|1' . 1' . 7 . 1' . . 5 . 4 3 . 1 .", "3 . . 3 . . 2 . . . 1 . 1 . . .|3 . . 3 . . 5 . . . 4 . 3 . 2 ."}, 6);
    if (!bare && (l != 'a' || s.in4 < 2)) s.line(CLead, hook, 64, {.v = drop ? .9f : .8f, .gate = .7f});
    if (drop && s.in4 == 3) s.comp(CStab, "............T.TT", Voicing::Octaves, 1, 60, 74, .8f);
    if (l == 'a' || open || build) s.line(CArp, s.any({"1' . . 5 . . 1' . . . 7 . 5 . . .", "5 . . 5 . . 3 . . . 3 . 1 . . ."}, 7), 69, {.v = .6f, .gate = .5f});
    if (drop && s.bar >= 8) s.comp(CComp, "...T..T...T.T...", Voicing::Triad, 3, 57, 74, .5f);
    if (build) { s.kit(Snare, s.last ? "6666666677778888" : s.x() < .5f ? "6...6...6...6..." : "6.6.6.6.6.6.6.6.", .85f); if (s.last) s.stop(3); }
    if (drop && s.in8 == 7) { s.stop(2.5f, {CLead}); s.kit(Clap, "..........8.8.88"); }
}

// ---------------------------------------------------------------- Latin trap
void traplatinoBand(Style& s) {
    loop(s);
    tempo(s, 98, 126, 144); feel(s, 0, 0, .1f, 0);
    drumkit(s, {{"trap", 3}, {"808", 1}});
    cast(s, {{RBass, {{"bass_808", 2}, {"bass_dirt", 1}}},
             {RComp, {{"gtr_nylon", 2}, {"piano_soft", 1}, {"pad_glass", 1}}},
             {RArp, {{"gtr_nylon", 2}, {"fm_bell", 1}, {"pluck_soft", 1}}},
             {RPad, {{"pad_dark", 2}, {"choir", 1}}},
             {RLead, {{"vocal_cut", 2}, {"lead_soft", 1}, {"gtr_echo", 1}, {"talkbox", 1}}},
             {RStab, {{"synth_stab", 1}}}});
    charts(s, {"minor i bVI i bVI", "phrygian i bII i bII", "harmonic i iv V7 i", "minor i bVI bIII bVII", "minor i v bVI bVI", "phrygdom I bII I bII", "minor iv bVI i bVII", "harmonic i bVI iv V7"});
    plan(s, {"i4 b8 a16 b16 a8 k8 b16 o4", "i8 a16 b16 k8 a8 b16 o4", "i4 a16 b8 a8 c8 b16 o4"});
    mix(s, .26f, 1.6f, .24f, .06f, .5f, .8f, .5f, .3f);
    s.kind = LeadKind::Riff;
}
void traplatino(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, bare = l == 'k' || l == 'c', open = l == 'i';
    // Half time: one snare a bar, hats that stutter, a kick glued to the 808.
    if (!open && !bare) {
        s.kit(Kick, s.any({"9.....5...7.....|9..7......7...5.", "9.......5.7..5..|9.....7.....7...", "9..5....7.....5.|9..5...5..7....."}, 1));
        s.kit(full ? Clap : Snare, "........9.......");
        if (full) s.kit(Snare, "........8.......|........8......3", .85f);
    }
    if (!open || s.bar >= 2) s.kit(Hat, s.any({"7.5.7.5.7.5.7.5.|7.5.7.557.5.7777", "7.5.7.7.5.7.7.5.|7.5.777.5.7.7.55", "7.557.5.7.557.5.|7.557.5.7.5.6789"}, 2), bare ? .6f : .95f);
    if (full && s.in4 == 3) s.steps("7.7.7.", 0, [&](char k, float at, float) { s.put(CHats, 3 + at / 4, .1f, Hat, Stage::force(k), 0); });
    if (full) s.kit(Open, "..............5.|......5.........", .8f);
    if (!open && !(bare && s.bar < 4)) s.low(s.any({"1-----..1-1-..h-|1--1----..1-8-5-", "1-------..1--5--|1-----1-..h---w-", "1--1--....1---8-|1--1----..5---a-"}, 3), 28, .97f, .94f, full ? -5 : 0);
    // A nylon loop, dry and close. It drops out so that its return matters.
    if (!(l == 'a' && s.in8 >= 6)) s.line(CArp, s.pick(3, 5) ? s.riff({"x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.", "xxx.x.xxxx.x.x..", "x.x.xx..x.x.xx.."}, "1 3 5 7 1' 3'", 4) : s.any({"1' . 5 . 3 . 5 . 1' . 7 . 5 . 3 .|1' . 5 . 3 . 5 . 6 . 5 . 3 . 2 .", "5 . . 1' . . 3' . 2' . 1' . 7 . 5 .|5 . . 1' . . 3' . 4' . 3' . 2' . 7 .",
                             "1 5 1' . 3' . 1' 5 1 5 1' . 2' . 7 5"}, 4), 60, {.onChord = true, .v = bare ? .8f : .68f, .gate = .9f});
    if (full || bare) s.comp(CComp, "X---------------", Voicing::Open, 4, 48, 72, .56f, 10);
    if (bare || full) s.bed(CPad, Voicing::Wide, 3, 41, 65, .55f);
    Tune t{.cells = {"..x.x.x.X-..x.x.", "x.x.xxx.X---....", "..xxx.x.x.X-....", "X-..x.x.x.x.X---"}, .lo = 57, .hi = 78, .centre = 65, .v = .8f, .gate = .82f, .five = true, .grace = .5f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 69; t.cells = {"X--x--x-X--x--x-", "x.x.X---x.x.X---", "X-x-x-..X-x-x-.."}; s.sing(CLead, t); }
    if (bare && s.in4 >= 2) { t.salt = 3; s.sing(CLead, t); }
    if (full && s.bar % 2) s.comp(CStab, "............T...", Voicing::Triad, 3, 55, 72, .6f);
    if (s.in8 == 7 && !open) s.stop(s.last ? 2 : 3, {CLead, CArp});
}

#define SCENES_LATIN \
    {"bachata", bachataBand, bachata}, {"merengue", merengueBand, merengue}, {"banda", bandaBand, banda}, {"norteno", nortenoBand, norteno}, \
    {"corrido", corridoBand, corrido}, {"mariachi", mariachiBand, mariachi}, {"ranchera", rancheraBand, ranchera}, {"pagode", pagodeBand, pagode}, \
    {"sertanejo", sertanejoBand, sertanejo}, {"funkcarioca", funkcariocaBand, funkcarioca}, {"traplatino", traplatinoBand, traplatino},
