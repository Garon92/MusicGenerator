// The ballroom, the cellar club, the concert hall and the opera house.

// ---------------------------------------------------------------- swing
void swingBand(Style& s) {
    tempo(s, 122, 150, 200); feel(s, .62f, 0, .3f, 4);
    drumkit(s, {{"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_upright", 1}}}, {RComp, {{"gtr_jazz", 1}}}, {RComp2, {{"piano", 1}}}, {RArp, {{"piano", 1}, {"clarinets", 1}}}, {RPad, {{"saxes", 1}}},
             {RLead, {{"clarinet", 4}, {"sax_tenor", 2}, {"trumpet_mute", 2}, {"trombone", 1}, {"vibes", 1}}}, {RStab, {{"brass", 2}, {"trumpets", 1}}}});
    reply(s, {{"trumpet_mute", 1}, {"trombone", 1}});
    charts(s, {"major I6 VI7 ii7 V7", "major I6,VI7 ii7,V7 iii7,VI7 ii7,V7", "major I6 I6 II7 II7 ii7 V7 I6 V7", "harmonic i6 i6 iv6 V7", "harmonic i6,iih7 V7 i6 i6", "major I7 I7 IV7 IV7 I6 VI7 ii7,V7 I6", "major I6 #io7 ii7 V7", "major I6 I7 IV6 #ivo7 I6 VI7 ii7 V7",
               "major b: III7 III7 VI7 VI7 II7 II7 V7 V7", "major b: IV6 IV6 I6 I6 II7 II7 V7 V7", "harmonic b: iv6 iv6 i6 i6 II7 II7 V7 V7", "major b: iv6 bVII7 I6 I6 VI7 II7 V7 V7"});
    plan(s, {"i4 a8 a8 b8 a8 s16 b8 a8 o8", "i8 a8 a8 b8 a8 s8 s8 b8 o8", "i8 a16 b8 s16 a8 b8 o16"});
    mix(s, .3f, 1.3f, 0, 0, .5f, .55f, .3f, .2f);
    seats(s, {{CPad, 11}, {CStab, 5}, {CComp, -7}, {CComp2, -2}, {CKick, -4}, {CSnare, -5}, {CHats, -3}, {CCym, -4}, {CCounter, 3}});
    s.old = .75f;
}
void swing(Stage& s) {
    if (closing(s, Voicing::Open)) return;
    const char l = s.l;
    const bool solo = l == 's', bridge = l == 'b', shout = l == 'o', open = l == 'i', jungle = s.pick(3, 1) == 0 && (open || solo);      // tom-toms under a clarinet
    // The bass drum is felt on all four. The hi-hat opens on one and three and closes on two and four.
    s.kit(Kick, "5...5...5...5...", .62f);
    if (jungle) { s.kit(Floor, "9...7.7.9..77.7.", .8f); s.kit(Low, "..6...6..66...6.", .7f); s.kit(Pedal, "....7.......7...", .8f); }
    else if (shout || (solo && s.bar >= 8)) { s.kit(Ride, "7...8.5.7...8.5.", .82f); s.kit(Pedal, "....7.......7...", .8f); s.kit(Snare, "....8.......8...", .75f); }
    else { s.kit(Open, "6.......6.......", .52f); s.kit(Hat, "....8.5.....8.5.", .74f); s.kit(Snare, s.in4 == 3 ? "............5.7." : s.in2() ? "......4.....4..." : "....4.......4...", .7f); }
    if (s.last || (shout && s.in4 == 3)) { s.kit(Snare, "........7.8.7.9.", .8f); if (shout) s.kit(Crash, "..............7.", .7f); }
    // Four to the bar, bass and guitar as one instrument.
    s.low(s.any({"1---3---5---a---|1---2---3---b---", "1---5---6---a---|1---8---5---b---", "1---1---5---5---|1---3---5---w---", "1---2---3---5---|1---7---6---a---"}, 2), 30, .88f, .93f);
    s.comp(CComp, "X-..x-..X-..x-..", Voicing::Shell, 3, 50, 67, .62f, 7, .85f);
    // The leader at the piano plays two notes where anybody else would play twenty.
    if (!shout) s.comp(CComp2, s.each({"................|..........T.....", "......T.........|................", "..T.........T...|................", "................|............T.T."}, 3), Voicing::Rootless, 3, 64, 84, .6f);
    // Reeds state the tune, brass answers from behind.
    Tune reeds{.cells = {"x.x-x.x-..x-....", "..x-x.x-x-......", "x-x.x-..x.x-....", "x.x.x-x.x-..x-..", "..x.x-x-..x.X-.."}, .lo = 55, .hi = 77, .centre = 66, .v = .84f, .gate = .84f, .leap = 2, .under = -2, .second = CPad, .grace = .4f, .salt = 1};
    if (l == 'a' || shout || (open && !jungle && s.bar >= 4)) s.sing(CPad, reeds);
    else if (solo && s.bar >= 8) s.line(CPad, s.each({"1 . 3 . 5 . . . 6 . 5 . . . . .|. . . . . . . . . . . . . . . .", ". . 5 . 5 . . 3 . . 5 . . . . .|. . 5 . 5 . . 3 . . 1 . . . . ."}, 4), 64, {.onChord = true, .v = .62f, .gate = .7f, .under = -2, .second = CPad});
    else if (bridge) s.bed(CPad, Voicing::Open, 4, 52, 71, .5f, .2f);
    if (l == 'a') s.comp(CStab, s.each({"................|........T..T....", "................|......T.X---....", "................|....T..T..T....."}, 5), Voicing::Triad, 4, 58, 79, .84f, 0, .85f);
    if (shout || (solo && s.last)) s.comp(CStab, s.any({"T..X--..T..X--..|..T...T.X---....", "X---..T.X---..T.|T.T..X--........", "..T..T..X-----..|..T..T..T..X----"}, 6), Voicing::Triad, 4, 60, 82, 1.f, 0, .9f);
    // A clarinet that climbs over the band, or a horn that growls through a plunger.
    Tune t{.cells = {"x.x.x.x-X---..x.", "..x.x.x.x.x.X-..", "X---..x.x.x.x-..", "x.x-X---..x.x.x-"}, .lo = 62, .hi = 90, .centre = 74, .v = .86f, .gate = .84f, .leap = 3, .grace = .7f, .salt = 2};
    if (!s.is(CLead, "clarinet") && !s.is(CLead, "vibes")) { t.lo = 55; t.hi = 78; t.centre = 66; }
    if (bridge) { t.leap = 2; t.cells = {"X---x-x-X---....", "x-x-X-----x-x-..", "..x-x-x-X-------"}; s.sing(CLead, t); }
    if (solo || (open && jungle)) { t.salt = 3 + s.bar / 8; t.v = .92f; s.sing(CLead, t); }
    if (shout) { t.salt = 7; t.v = .8f; t.centre += 4; s.sing(CLead, t); }
    if (s.last && l == 'a' && s.turn % 2) s.stop(3, {CLead, CSnare});
}

// ---------------------------------------------------------------- jazz
void jazzBand(Style& s) {
    tempo(s, 116, 148, 208); feel(s, .60f, 0, .36f, 6);
    s.metres = {{4, 6}, {3, 1}};
    drumkit(s, {{"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_upright", 1}}}, {RComp, {{"piano", 4}, {"gtr_jazz", 1}, {"organ", 1}}}, {RArp, {{"piano", 1}}}, {RLead, {{"sax_tenor", 3}, {"trumpet", 2}, {"trumpet_mute", 2}, {"sax_alto", 2}, {"gtr_jazz", 1}, {"vibes", 1}}}});
    reply(s, {{"trumpet", 2}, {"trombone", 1}, {"sax_tenor", 2}});
    charts(s, {"minor i7 i7 i7 i7 iv7 iv7 i7 i7 bVI7 V7#9 i7 V7alt", "major ii7 V7 Imaj7 VI7alt", "major I7 IV7 I7 I7 IV7 #ivo7 I7 VI7b9 ii7 V7 I7,VI7 ii7,V7", "dorian i7 i7 i7 i7 i7 i7 i7 i7", "minor iih7 V7alt i7 i7", "major Imaj7 bIIImaj7 bVImaj7 bIImaj7", "major Imaj7 vi7 ii7 V7", "minor i7 bVII7 bVImaj7 V7b9", "major Imaj7 iih7,V7 vi7 v7,I7 IVmaj7 iv7,bVII7 iii7,VI7 ii7,V7",
               "dorian b: bii7 bii7 bii7 bii7 i7 i7 i7 i7", "major b: v7 I7 IVmaj7 IVmaj7 vi7 II7 ii7 V7", "minor b: iv7 bVII7 bIIImaj7 bVImaj7 iih7 V7alt i7 i7"});
    plan(s, {"i4 a8 a8 b8 a8 s16 s16 s16 a8 b8 a8 e4", "i8 a8 a8 b8 a8 s16 s16 b8 a8 e4", "a12 a12 s12 s12 s12 a12 e4"});
    mix(s, .3f, 1.5f, 0, 0, .54f, .75f, .22f, .04f);
    seats(s, {{CCounter, 6}, {CArp, 6}});
}
void jazz(Stage& s) {
    if (closing(s, Voicing::Rootless, Ride)) return;
    const char l = s.l;
    const bool three = s.beats < 3.5f, solo = l == 's', head = l == 'a' || l == 'b', open = l == 'i';
    const int who = s.turn % 3;                                         // the horn, the other horn, and then the piano
    const bool trade = solo && s.turn >= 2 && s.in8 >= 4 && s.pick(2, 3);        // four bars for the drummer
    // The ride cymbal carries the time, the foot closes on two and four, the snare talks back.
    if (trade) {
        const char* talk = s.each({"9..7.7.9..7.9...|..7.9..7.9.7.7..", "7.77.9..7.77.9..|9.7.9.7.77.77.9.", "9...7.7.77.9....|7.7.9..9..9.7.7."}, 4);
        s.kit(Snare, talk, .82f); s.kit(Low, "...8..8...8.....|8....8....8...8.", .8f); s.kit(Floor, "......7.....7.7.|..7...7.......9.", .8f); s.kit(Kick, "7.........7.....|....7.......7..7", .85f); s.kit(Pedal, "....7.......7...", .8f); if (s.in4 == 3) s.kit(Crash, "..............7.", .7f);
    } else {
        s.kit(Ride, three ? s.any({"3:8...7.5.7...", "3:8...7.5.7.5."}, 5) : s.each({"8...8.5.8...8.5.", "8...8.5.8.5.8.5.|8...8.5.8...8...", "8...8...8...8.5.|8...8.5.8...8.5."}, 5), solo ? .92f : .8f); s.kit(Pedal, three ? "3:....7...7..." : "....7.......7...", .8f);
        s.kit(Snare, three ? "3:......4...3." : s.each({"......3.......5.|..5.........3...", "..........5.....|......4...5.....", "...........3..4.|....3.........5.", "................|......5.....4.6."}, 6), solo ? .9f : .6f); s.kit(Kick, three ? "3:4.....3....." : s.each({"3...3...3...3...|3...3...3..53...", "3...3...3...3.6.|3...3...3...3..."}, 7), .7f);
        if (s.last || (solo && s.in8 == 7)) { s.kit(Snare, three ? "3:....5.6.5.8." : "........5.6.5.8.", .8f); s.hit(Kick, s.beats - .5f, .7f); }
    }
    if (!trade) {
        const bool two = head && s.turn == 0 && s.o.bpm < 150 && !three;
        s.low(three ? "3:1---3---5---|3:1---5---a---" : two ? "1-------5-----a-|1-----5-8---b---" : s.each({"1---3---5---a---|1---2---3---b---", "1---5---7---a---|1---8---7---b---", "1---2---3---5---|1---6---5---a---", "1---8---6-x.a---|1---3---2-x.b---"}, 1), 30, .88f, .96f);
        // The left hand of the piano never plays where you expect it.
        s.comp(CComp, three ? "3:..x-....T...|3:X---..T....." : solo ? s.each({"..T.....X--.....|......T.......T.", "......X---..T...|..T........X-...", "X-....T.......T.|....T.....X---..", "...........T....|..X-..T.....T..."}, 8) : s.each({"X-....T.........|..T.......X-....", "......X-........|..X---......T...", "..T..T..........|......T...X-...."}, 9), Voicing::Rootless, 4, 52, 73, solo ? .62f : .56f, 4, .9f);
    }
    // The head: two horns together, short, with corners.
    Tune t{.cells = {"x.x.x-..x.X---..", "..x.x.x-X-..x.x.", "x-x.x.x.x-..X-..", "..x-x.x.X---....", "X-..x.x.x-x.x-.."}, .lo = 55, .hi = 82, .centre = 67, .v = .86f, .gate = .84f, .leap = 3, .grace = .4f, .salt = 1};
    if (three) t.cells = {"3:x-x.x-X---..", "3:..x.x.x-X-..", "3:X---..x.x-.."};
    if (head) { if (l == 'b') { t.salt = 2; t.centre = 70; } t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (solo && !trade) {                                               // eighths that run through the changes, and then a breath
        t.salt = 3 + s.turn * 4 + s.bar / 8; t.leap = 3; t.grace = .3f; t.v = .9f; t.centre = 67 + (s.bar % 16) / 4; t.gate = .92f;
        t.cells = {"x.x.x.x.x.x.x-..", "..x.x.xxx.x.x.x.", "x.x.x-....x.x.x.", "xxx.x.x.x.x.X---", "..x.x.x.x.x.x.x.", "X---..x.x.x.x.x."}; if (three) t.cells = {"3:x.x.x.x.x.x.", "3:..x.x.x-..x.", "3:X---x.x.x.x."};
        s.sing(who == 0 ? CLead : who == 1 ? CCounter : CArp, t);
    }
    if (open) { if (s.bar >= s.bars / 2 || s.pick(2, 10)) s.comp(CComp, three ? "3:X---..x-...." : "X-----..T.......", Voicing::Rootless, 4, 52, 73, .6f, 4); if (s.pick(2, 10)) s.rest({CSnare}); }
    if (s.last && l == 'a' && s.turn % 2) s.stop(s.beats - 1.5f, {CSnare, CHats});
}

// ---------------------------------------------------------------- smooth jazz
void smoothBand(Style& s) {
    tempo(s, 84, 96, 110); feel(s, 0, .54f, .2f, 6);
    drumkit(s, {{"kit_studio", 2}, {"909", 1}, {"electro", 1}});
    cast(s, {{RBass, {{"bass_finger", 3}, {"bass_moog", 1}}}, {RComp, {{"rhodes", 2}, {"fm_piano", 2}, {"piano", 1}}}, {RComp2, {{"gtr_clean", 2}, {"gtr_funk", 1}}}, {RArp, {{"rhodes", 1}, {"gtr_nylon", 1}, {"piano", 1}}},
             {RPad, {{"strings_synth", 2}, {"pad_warm", 1}}}, {RLead, {{"sax_alto", 5}, {"gtr_jazz", 2}, {"sax_tenor", 2}, {"trumpet_mute", 1}, {"gtr_nylon", 1}}}, {RStab, {{"brass_stab", 1}, {"saxes", 1}}}});
    reply(s, {{"trumpet_mute", 1}, {"rhodes", 1}});
    charts(s, {"dorian i9 i9 IV13 IV13", "minor i9 iv9 bVII13 bIIImaj9", "major IVmaj9 iii7 ii9 V13", "minor bVImaj9 v7 i9 i9", "major Imaj9 vi9 ii9 V9sus4", "dorian i9 bVII9 i9 IV9", "minor i9 v7 bVImaj9 V7#9", "major ii9 V13 Imaj9 VI7alt",
               "minor b: iv9 bVII13 bIIImaj9 bVImaj9", "major b: IVmaj9 V9sus4 iii7 VI7alt", "dorian b: bVImaj7 bVII9 i9 i9", "minor b: bVImaj9 bVII9 v7 i9", "major c: ii9 ii9 V9sus4 V9sus4"});
    plan(s, {"i8 a16 b8 a8 b16 s16 b16 o8", "i8 a16 b16 s16 k8 b16 o8", "i4 a8 a8 b16 c8 s16 b16 o8"});
    mix(s, .32f, 1.9f, .16f, .02f, .62f, .85f, .4f, .06f);
}
void smoothjazz(Stage& s) {
    if (closing(s, Voicing::Rootless)) return;
    const char l = s.l;
    const bool full = s.peak || l == 'o', solo = l == 's', bare = l == 'k' || l == 'c' || (l == 'i' && s.bar < 4);
    // A pocket, not a wallpaper: ghost notes, a kick that answers the bass, sixteenths on the shaker.
    if (!bare) {
        s.kit(Kick, s.any({"9..8....2.89....|9..8....2.89...7", "9......89.8.....|9......89.8...7.", "9.....8..98.....|9.....8..98..7.."}, 1)); s.kit(s.pick(2, 2) && l == 'a' ? Rim : Snare, "....9..2.3..9..2", .92f); if (full || solo) s.kit(Clap, "....6.......6...", .6f);
        s.kit(Hat, "7.547.5.7.547.55", .72f); if (s.in2()) s.kit(Open, "..........6.....", .6f); if (s.last) tumble(s, 3, {Snare, High, Low}, .7f);
    }
    s.hand(Shaker, "5.354.535.354.53", bare ? .7f : .55f); if (full) s.hand(Conga, "..5..5.6..5..566", .55f); if (s.bar % 8 == 0) s.hand(Chimes, "5...............", .5f);
    if (!bare || s.bar >= 2) s.low(s.any({"1--1..5-..h-1-.3|1--1..5-..6-h-.a", "1-..x.1-5--8.x5-|1-..x.1-h---5-a-", "1-----1x.18-..5-|1-----1x.15-..w-"}, 3), 31, .94f, .86f);
    s.comp(CComp, s.each({"X-----..x--x----", "...X----..x-X---", "X--x------..X---"}, 4), Voicing::Rootless, 4, 53, 75, .6f, 6, .96f);
    if (!bare) s.comp(CComp2, s.any({"m.2m.3m.m.4m.3m.", "..m3.m2...m4.m3.", "2.m.3.m.4.m3.m2."}, 5), Voicing::Open, 4, 59, 79, .5f, 0, .5f);
    s.bed(CPad, Voicing::Open, 3, 57, 79, full ? .5f : .34f, .3f);
    if (full && s.in4 == 3) s.comp(CStab, s.each({"........T..T..X-", "..........T.X---", "....T..T..T....."}, 6), Voicing::Open, 4, 55, 77, .72f);
    // The horn leans into the note from below, holds it, and only then lets it shake.
    Tune t{.cells = {"..x.x-x.X-----x.", "x-x.X---..x.x-x.", "X-----..x.xxx-..", "..x-x.x-x.X-----"}, .lo = 58, .hi = 84, .centre = 70, .v = .86f, .gate = .98f, .leap = 2, .five = true, .grace = 1.f, .salt = 1};
    if (l == 'a' || (l == 'i' && s.bar >= 4)) s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 74; t.v = .94f; t.under = -2; t.second = CCounter; t.cells = {"X---x-x.X---..x-", "x-x-X-----x-x-..", "X-x.x-X-----x-x-"}; s.sing(CLead, t); }
    if (solo) { t.salt = 4 + s.bar / 8; t.five = false; t.leap = 3; t.v = .92f; t.cells = {"xxxxx-..x.xxx-..", "..xxx.x-X---xxx.", "x.xxx.xxX-----..", "X---..xxxxx.x-.."}; s.sing(CLead, t); }
    if (bare && l != 'i') { t.salt = 3; t.v = .7f; s.sing(CLead, t); }
    if (l == 'a' && s.in4 == 3) s.line(CArp, s.each({". . . . . . . . . . 3' 2' 1' 7 5 .", ". . . . . . . . 1 3 5 7 2' . 7 .", ". . . . . . . . . 5' . 3' 1' . 7 ."}, 7), 70, {.onChord = true, .v = .5f, .gate = .9f});
    if (s.last && l != 'i') s.stop(3.5f, {CLead, CPad});
}

// ---------------------------------------------------------------- classical
void classicalBand(Style& s) {
    tempo(s, 88, 124, 150); feel(s, 0, 0, .22f, 0);
    s.metres = {{4, 3}, {3, 2}};
    drumkit(s, {{"kit_brush", 1}}, false);
    s.percKit = "orch_perc";
    cast(s, {{RBass, {{"cellos_bass", 1}, {"cello", 1}}}, {RComp, {{"piano", 1}}}, {RComp2, {{"strings", 1}}}, {RArp, {{"oboe", 2}, {"flute", 1}, {"clarinet", 1}}}, {RPad, {{"strings_low", 1}}}, {RLead, {{"piano", 3}, {"violin", 2}}}, {RStab, {{"horns", 1}}}});
    reply(s, {{"violin", 1}, {"clarinet", 1}, {"bassoon", 1}});
    charts(s, {"major I I V7/7 I/3 IV I/5 V7 I", "major I I V7 V7 V7 V7 I I", "major I V7/7 I IV/6 I/5 V I/3,ii/4 I/5,V", "major I ii/4 V7 I vi ii/4 I/5,V7 I", "harmonic i i V7/7 i/b3 iio/4 i/5 V7 i", "harmonic i V/7 i V7 i iv i/5,V7 i", "major I I/3 IV I ii/4 I/5 V7 I",
               "major b: V V/7 I/5 V II7/#4 V II7 V", "major b: ii V7 I I/3 IV ii/4 I/5,V7 I", "harmonic b: bIII bVII7/2 bIII bIII/5 iv i/b3 iio/4 V7", "major s: vi III7/#5 vi II7/#4 V V7/4 I/3 V7", "harmonic s: iv V7/7 i bVI iio/4 i/5 V7 V7"});
    plan(s, {"a16 b16 a8 s16 a16 b8 e4", "a8 a8 b16 s8 a8 b16 e4", "a16 b8 a8 s16 p4 a16 e4"});
    mix(s, .34f, 1.8f, 0, 0, .58f, .85f, .1f, 0);
    seats(s, {{CCounter, 6}, {CArp, 5}, {CComp2, 3}});
    s.timp = .3f; s.rubato = .14f;
}
void classical(Stage& s) {
    const char l = s.l;
    const bool three = s.beats < 3.5f, keys = s.is(CLead, "piano"), concerto = keys && s.pick(2, 1) == 0, develop = l == 's';
    const int half = (s.bar / 4) % 2;                                   // a question that stops on the dominant, and its answer
    const bool band = concerto && (l == 'b' || (l == 'a' && s.in8 >= 4 && s.turn == 0)), loud = (l == 'b' && half == 0) || (develop && s.x() > .5f);
    const float v = loud ? .8f : .56f;
    if (l == 'e') {                                                     // two chords, a rest, one more
        const char* g = s.bar == s.bars - 1 ? (three ? "3:............" : "................") : s.bar == s.bars - 2 ? (three ? "3:X-----......" : "X-------........") : three ? "3:X-..X-..X-.." : "X---....X---....";
        if (keys) s.comp(CComp, g, Voicing::Open, 5, 43, 79, .84f); if (!keys || concerto) s.comp(CComp2, g, Voicing::Open, 4, 55, 79, .8f);
        s.steps(g, 0, [&](char, float at, float d) { s.put(CBass, at, d, (float)registerAt(s.chord(at).root, 36), .8f); });
        return;
    }
    // Left hand of the piano: broken chords. In the quartet the inner strings do the same with the bow.
    const int hand = s.pick(3, 2);
    const char* broken = three ? (hand == 0 ? "3:1.3.2.3.2.3." : hand == 1 ? "3:1...x...x..." : "3:123213231232") : hand == 0 ? "1323132313231323" : hand == 1 ? "1.3.2.3.1.3.2.3." : "1...x...1...x...";
    if (keys && !band) { s.comp(CComp, develop ? (three ? "3:X-..x-..x-.." : "x.xxx.xxx.xxx.xx") : broken, Voicing::Triad, 3, 48, 65, v * .82f, 0, hand == 2 && !three ? .7f : .98f); s.steps(three ? "3:x-----------" : "x-------x-------", 0, [&](char, float at, float d) { if (hand == 1 || develop) s.put(CComp, at, d, (float)registerAt(s.chord(at).bass, 38), v); }); }
    if (!keys || band) {
        s.comp(CComp2, three ? "3:....x-..x-.." : s.any({"..x.x.x...x.x.x.", "x.x.x.x.x.x.x.x.", "1-3-2-3-1-3-2-3-"}, 3), Voicing::Open, 3, 55, 74, v * .8f, 0, .7f);
        s.low(three ? "3:1---........" : s.any({"1---....5---....", "1-..1-..1-..5-..", "1.1.1.1.1.1.1.1."}, 4), 36, v, .85f); if (loud) s.bed(CPad, Voicing::Open, 3, 45, 64, .44f, .2f); if (band && loud) s.comp(CStab, three ? "3:X-..x-..x-.." : "X---....x---x---", Voicing::Triad, 2, 53, 69, .5f);
    }
    if (band && loud && s.in4 == 0) s.put(CTimp, 0, .8f, (float)registerAt(s.chord(0).root, 43), .5f);
    // The right hand sings, turns around a note, and runs down a scale to the cadence.
    Tune t{.cells = {"X---x-x-x-x-X-..", "x-x-X-x-xxxxx-..", "X-----xxX-..x-x-", "x-..x-x-x-x-X---", "X-x-x-x-xxxxX-.."}, .lo = 65, .hi = 91, .centre = 77, .v = v + .2f, .gate = .86f, .leap = 3, .grace = .45f, .salt = l == 'b' ? 2 : 1};
    if (three) t.cells = {"3:X---x-x-x-x-", "3:x-x-X---xxxx", "3:X-----x-X-..", "3:xxxxx-x-X-.."};
    if (l == 'b') t.centre = 80;
    if (develop) { t.salt = 1; t.bars = 2; t.centre = 72 + 2 * (s.bar / 4 % 4); t.v = .6f + .3f * s.x(); }
    if (s.in8 == 6 && !develop) s.line(band ? CArp : CLead, three ? "3:1' 7 6 5 4 3 2 1 7, 1 2 7," : "5' 4' 3' 2' 1' 7 6 5 4 3 2 1 2 3 4 2", band ? 74 : 79, {.v = v + .16f, .gate = .82f});
    else if (band) { s.sing(half ? CCounter : CArp, [&] { Tune w = t; w.lo = 60; w.centre = 74; return w; }()); }
    else s.sing(develop && s.bar / 2 % 2 && !keys ? CCounter : CLead, t);
    if (develop && s.last) s.stop(s.beats - 1);
}

// ---------------------------------------------------------------- opera
void operaBand(Style& s) {
    tempo(s, 60, 88, 114); feel(s, 0, 0, .3f, 6);
    s.metres = {{4, 3}, {3, 2}};
    drumkit(s, {{"kit_brush", 1}}, false);
    s.percKit = "orch_perc";
    cast(s, {{RBass, {{"cellos_bass", 1}, {"contrabass", 1}}}, {RComp, {{"strings_pizz", 2}, {"harp", 2}, {"strings", 1}}}, {RComp2, {{"horns", 1}}}, {RArp, {{"clarinet", 2}, {"flute", 1}, {"oboe", 1}}}, {RPad, {{"strings", 1}}},
             {RLead, {{"oboe", 3}, {"horns", 2}, {"clarinet", 1}, {"voice_ooh", 1}}}, {RStab, {{"brass", 1}}}});
    reply(s, {{"clarinet", 1}, {"cello", 1}, {"violin", 1}, {"flute", 1}});
    charts(s, {"major I I V7/2 I IV I/5 V7 I", "harmonic i i iv i/5 iio/4 V7 i V7", "major I vi ii/4 V7 iii7 vi ii/4,V7 I", "harmonic i V7/7 i iv i/5 iio/4 V7 i", "major I I/3 IV iv I/5 V7 I I", "harmonic i bVI iio/4 V7 bVI bII/4 V7 i",
               "major b: IV IV I/3 I V7/5 V7 I V7", "major b: iii vi ii/4 V7 IV #ivo7 I/5 V7", "harmonic b: bIII bIII bVII7/2 bIII iv i/5 iio/4 V7", "harmonic b: bVI bIII iv i bII/4 i/5 V7 i", "major k: vi III7/#5 vi iv I/5 #ivo7 V7 V7"});
    plan(s, {"i4 a16 b8 a8 k8 b16 e4", "i8 a16 b16 k8 a8 b16 e4", "i4 a8 a8 b8 k4 a8 b16 e4"});
    mix(s, .46f, 2.5f, 0, 0, .56f, .9f, .1f, 0);
    seats(s, {{CArp, 5}, {CCounter, 4}, {CPad, 4}});
    s.timp = .8f; s.rubato = .34f;
}
void opera(Stage& s) {
    const char l = s.l;
    const bool three = s.beats < 3.5f, storm = l == 'k', high = l == 'b', last = high && s.turn >= 1, open = l == 'i';
    const float x = s.x();
    if (l == 'e') {
        const char* g = s.bar == s.bars - 1 ? "................" : s.bar == s.bars - 2 ? "X---------......" : "X-..X-X-X---X---"; const char* h = three ? (s.bar == s.bars - 1 ? "3:............" : s.bar == s.bars - 2 ? "3:X-------...." : "3:X---X---X---") : g;
        for (int ch : {CPad, CComp2, CStab}) s.comp(ch, h, Voicing::Open, 4, ch == CPad ? 55 : 48, ch == CPad ? 82 : 72, .95f);
        s.steps(h, 0, [&](char, float at, float d) { s.put(CBass, at, d, (float)registerAt(s.chord(at).root, 33), .95f); s.put(CTimp, at, 1, (float)registerAt(s.chord(at).root, 43), .9f); });
        if (s.bar == s.bars - 2) { s.hand(Crash, "7...............", .8f); s.hand(BassDrum, "8...............", .8f); }
        return;
    }
    // The orchestra is a big guitar: bass on the beat, plucked chords after it. In the storm the bows tremble.
    s.low(three ? "3:1---........" : storm ? "1---------------" : "1-------5-------|1-------1---a---", 31, storm || last ? .9f : .7f, .95f);
    if (storm) { s.steps(three ? "3:oooooooooooooooooooooooo" : "oooooooooooooooooooooooooooooooo", 0, [&](char, float at, float d) { for (int k : s.voices(CPad, s.chord(at), Voicing::Open, 4, 52, 76)) s.put(CPad, at, d, (float)k, .4f + .4f * x); }); }
    else s.comp(CComp, three ? "3:....T...T..." : s.any({"..T...T...T...T.", "..1.2.3...1.2.3.", "x.xxx.xxx.xxx.xx"}, 1), Voicing::Open, 3, 55, 76, last ? .74f : .54f, 0, .9f);
    if (!storm && !open) s.bed(CPad, Voicing::Open, last ? 4 : 3, 52, 74, last ? .7f : .34f, .45f);
    if (high) s.bed(CComp2, Voicing::Triad, 3, 50, 67, last ? .66f : .4f, .5f);
    if (last) { s.line(CArp, "5' - - - - - - - 3' - - - - - - -|1' - - - - - - - 2' - - - 3' - - -", 78, {.onChord = true, .v = .6f, .gate = 1}); if (s.in4 == 0) { s.comp(CStab, three ? "3:X-----------" : "X-----------....", Voicing::Triad, 4, 52, 74, .8f); s.put(CTimp, 0, 1.4f, (float)registerAt(s.chord(0).root, 43), .85f); s.hand(Crash, "6...............", .7f); } }
    if (storm && s.in2()) { s.comp(CStab, three ? "3:........X-X-" : "............X-X-", Voicing::Triad, 4, 50, 70, .6f + .3f * x); for (float at = s.beats - 1; at < s.beats; at += .125f) s.put(CTimp, at, .14f, (float)registerAt(s.home() + 7, 43), .3f + .4f * x); }
    // One long breath after another. The voice climbs to the note everybody paid for and stays there.
    const bool man = s.pick(2, 2) == 0;
    Tune t{.cells = {"X-----x-X---x-..", "x-x-X-------x-x-", "X-------x-x-X---", "X---x-x-X-------"}, .lo = man ? 57 : 64, .hi = man ? 76 : 86, .centre = man ? 65 : 73, .v = .8f, .gate = 1.02f, .leap = 3, .grace = .8f, .salt = 1};
    if (three) t.cells = {"3:X-------x-x-", "3:X---x---X-..", "3:x-x-X-------"};
    if (open) { t.lo = 60; t.centre = 70; t.v = .6f; s.sing(CArp, t); return; }
    if (l == 'a') { s.sing(CLead, t); if (s.in4 == 3) s.line(CCounter, s.each({". . . . . . . . 5 - 6 - 1' - 2' -", ". . . . . . . . 3' - 2' - 1' - 5 -"}, 3), 70, {.onChord = true, .v = .5f, .gate = 1}); }
    if (storm) { t.salt = 3; t.bars = 2; t.v = .7f + .2f * x; t.centre += s.bar / 2; s.sing(CLead, t); }
    if (high) {
        t.salt = 2; t.centre += 5; t.v = .92f;
        if (s.last || (last && s.in8 == 6)) { const int top = nearestInMask(t.hi - 2, s.chord(0).mask()); s.put(CLead, 0, s.beats * .98f, (float)top, 1); s.put(CCounter, 0, s.beats * .98f, (float)(top - 12), .8f); }
        else { t.under = -7; t.second = last ? CCounter : -1; s.sing(CLead, t); }
    }
    if (s.last && l == 'k') s.stop(s.beats - 1);
}

#define SCENES_HALL \
    {"swing", swingBand, swing}, {"jazz", jazzBand, jazz}, {"smoothjazz", smoothBand, smoothjazz}, {"classical", classicalBand, classical}, {"opera", operaBand, opera},
