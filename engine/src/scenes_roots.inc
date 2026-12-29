// Kingston, Detroit, Memphis, Chicago, church, the hills and the pub.

// ---------------------------------------------------------------- reggae
void reggaeBand(Style& s) {
    tempo(s, 67, 74, 84); feel(s, .55f, .56f, .3f, 9);
    drumkit(s, {{"kit_jazz", 1}, {"kit_studio", 1}});
    cast(s, {{RBass, {{"bass_sub", 3}, {"bass_flat", 1}}}, {RComp, {{"gtr_funk", 1}}}, {RComp2, {{"organ_soft", 1}}}, {RArp, {{"piano", 2}, {"clav", 1}}},
             {RPad, {{"voice_ooh", 2}, {"organ_soft", 1}}}, {RLead, {{"trombone", 2}, {"sax_tenor", 2}, {"harmonica", 1}, {"acordeon", 1}}}, {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"saxes", 2}, {"trombone", 1}});
    charts(s, {"major I IV I IV", "major I V vi IV", "minor i iv i iv", "minor i bVII i bVII", "dorian i IV i IV", "major I ii I ii", "minor i bVI bVII i", "major I iii IV V",
               "major b: IV V I vi", "major b: ii V I IV", "minor b: iv bVII bIII bVI", "minor b: bVI bVII i i"});
    plan(s, {"i4 b8 a16 b8 a8 b8 k8 s8 b16 o8", "i8 a16 b8 a16 b8 s16 k8 b16 o8", "i4 a8 b8 a16 b16 k8 b16 o8"});
    mix(s, .26f, 1.5f, .2f, 0, .44f, .75f, .4f, .16f);
    s.overheads = 700;
}
void reggae(Stage& s) {
    if (closing(s, Voicing::Triad, Splash)) return;
    const char l = s.l;
    const bool roll = l == 'i' && s.bar == 0, bare = l == 'k', full = s.peak || l == 's' || l == 'o';
    if (roll) {                                                             // everything starts with the drummer rolling down the toms
        s.kit(High, "........9.799.97", 1.f); s.kit(Low, "............9.79", .95f); s.kit(Floor, "...............9", .9f); s.kit(Rim, "....7..77.......", .9f); s.low("............5-a-", 28, .9f);
        return;
    }
    const int kind = s.pick(5, 1);                                           // one drop, steppers, or rockers
    const bool step = kind == 3, rock = kind == 4;
    s.kit(Kick, step ? "9...9...9...9..." : rock ? "9...9..6....9..." : "....9.......9...", 1.f); s.kit(Rim, s.in4 == 3 ? "....9.......9.67" : "....9....5..9...", .95f); if (rock || s.in8 == 7) s.kit(Snare, "............8...", .9f);
    s.kit(Hat, s.any({"6.8.6.846.8.6.84", "5.846.845.846.84", "4.8.4.8.4.8.4.88"}, 2), .82f); if (s.in2()) s.kit(Open, "..............7.", .7f);
    if (s.in4 == 3) { s.kit(High, s.any({"..........7.77..", "..........7.....", "..............77"}, 3 + s.passed / 4 % 3), .8f); s.kit(Low, "..............7.", .7f); }
    if (s.bar == 0) s.hit(Crash, 0, .75f);
    if (!bare) { s.hand(Shaker, "4.6.4.6.4.6.4.6.", .7f); s.hand(BongoH, s.any({"..5..5.4..5..45.", "5..5..5.5..5.45."}, 4), .62f); s.hand(BongoL, "....5......5....", .6f); if (s.in4 == 2) s.hand(Scrape, "........6.......", .5f); }
    // The bass is the singer of the band: it leaves holes and never hurries.
    const char* walk = s.each({"1--1-3-5---.5-3-|1--1-3-5--6-5-3-", "..1-1-1-3-5-3-1-|..1-1-1-5-5-3-a-", "1-1-5-5---3-1---|1-1-5-5-6-5-3-1-", "1---1-5-8-5---3-|1---1-5-3---a---", "..1-3-5---5-3-1-|..1-3-5-6---5-a-", "1--5--8---7-5-3-|1--5--8-5---3-a-"}, 5);
    s.low(walk, 28, .98f, .74f);
    // Skank on every off-beat, and the organ bubbling on both sides of it.
    if (!bare || s.bar % 4 >= 2) { s.comp(CComp, s.any({"..T...T...T...T.", "..Tt..T...Tt..T.", "..T...Tt..T...Tt"}, 6), Voicing::Triad, 3, 57, 74, bare ? .62f : .7f, 5, .7f); s.comp(CArp, "..T...T...T...T.", Voicing::Triad, 3, 57, 74, .62f, 0, .7f); }
    if (bare) { s.echo(CComp, .5f); s.echo(CSnare, .3f); }
    if (!bare) s.comp(CComp2, ".tTt.tTt.tTt.tTt", Voicing::Triad, 3, 55, 72, full ? .78f : .66f, 0, .8f);
    if (full) s.bed(CPad, Voicing::Open, 3, 57, 77, .5f, .3f);
    const char* horns = s.each({"5 5 . 6 5 . 3 . 5 - . . . . . .|. . . . 5 5 . 6 1' . 6 . 5 - - -", "1' - . 1' 7 . 6 . 5 - - - . . . .|. . 5 . 6 . 7 . 1' - - - . . . .", ". . 3 . 5 . 5 6 . 5 . 3 . . . .|. . 3 . 5 . 1' - 7 . 5 - - - . .", "5 . . 5 . . 6 . 5 . 3 . 1 . . .|1' . . 1' . . 7 . 6 . 5 . . . . ."}, 7);
    if (l == 'b' || l == 'i' || l == 'o') { if (s.in4 >= 2) s.line(CCounter, horns, 65, {.v = .84f, .gate = .8f}); }
    if (s.peak && s.in4 == 1) s.comp(CStab, "........T..T....", Voicing::Triad, 3, 60, 79, .7f);
    Tune t{.cells = {"..x-x-x-X---x-..", "x-x-X-----x-x-..", "..X---x-x-x-....", "X-----x-x-X-...."}, .lo = 53, .hi = 77, .centre = 65, .v = .8f, .gate = .9f, .leap = 2, .five = true, .grace = .7f, .salt = 1};
    if (l == 'a') s.sing(CLead, t);
    if (l == 'b') { t.salt = 2; t.centre = 68; t.v = .88f; t.cells = {"X-x-X---x-x-X---", "x-x-x-x-X-------", "X---x-x-X---...."}; if (s.in4 < 2) s.sing(CLead, t); }
    if (l == 's') { t.salt = 3 + s.bar / 8; t.v = .88f; t.leap = 3; t.cells = {"X-x-xx..X---x-xx", "..xxx-x-X-----x-", "x-X---xx.xx-X---"}; s.sing(CLead, t); }
    if (s.last && (l == 'a' || l == 's') && s.vary(2, 8)) s.stop(3, {CSnare, CCym});
}

// ---------------------------------------------------------------- dub
void dubBand(Style& s) {
    tempo(s, 66, 72, 78); feel(s, .55f, .56f, .3f, 10);
    drumkit(s, {{"kit_studio", 2}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_sub", 1}}}, {RComp, {{"gtr_funk", 1}, {"organ_stab", 1}}}, {RComp2, {{"organ_soft", 1}}}, {RArp, {{"piano", 1}, {"clav", 1}}},
             {RPad, {{"voice_ooh", 1}, {"pad_dark", 1}}}, {RLead, {{"acordeon", 3}, {"trombone", 1}, {"lead_soft", 1}}}, {RStab, {{"brass_stab", 1}, {"synth_stab", 1}}}});
    reply(s, {{"trombone", 1}, {"lead_soft", 1}});
    charts(s, {"minor i i i i", "minor i iv i iv", "minor i bVII i bVII", "dorian i i IV IV", "minor i i bVI bVII", "phrygian i i bII i"});
    plan(s, {"i8 a16 b16 k16 a16 b16 k8 o8", "i4 a16 k8 b16 a16 k16 b16 o8", "a16 b16 k16 b16 a16 o8"});
    mix(s, .45f, 2.7f, .52f, 0, .36f, .95f, .5f, .3f);
    s.overheads = 600;
    s.tape = .3f;
}
void dub(Stage& s) {
    if (closing(s, Voicing::Triad, Splash)) return;
    const char l = s.l;
    const bool bare = l == 'k', open = l == 'i' && s.bar < 2;
    Rng r(combine(combine(s.seed, 911), (uint64_t)s.passed));                // the engineer's hands: a different pair of faders every bar
    const int hand = r.i(6);
    s.echo(CSnare, hand == 0 ? .95f : .12f); s.echo(CComp, hand == 1 || bare ? .9f : .35f); s.echo(CArp, .7f); s.echo(CLead, .55f); s.echo(CStab, .9f); s.echo(CHats, hand == 2 ? .5f : 0);
    if (!open) {
        const bool step = s.pick(3, 1) == 0;
        s.kit(Kick, step ? "9...9...9...9..." : "....9.......9...", 1.f); s.kit(Rim, hand == 0 ? "....9..9....9..9" : "....9.......9...", .95f); if (s.in4 == 3) s.kit(Snare, "............9..7", .95f);
        if (hand != 3 || !bare) s.kit(Hat, s.any({"5.8.5.8.5.8.5.84", "4.854.844.854.84"}, 2), .85f); s.kit(Open, s.in2() ? "......7.........|" : "..............7.", .75f);
        if (s.in4 == 3) { s.kit(High, "........7..7....", .85f); s.kit(Floor, "..............8.", .85f); }
        if (s.in8 == 0) s.hit(Splash, 0, .75f);
        s.hand(BongoH, "..4..4....4..45.", .55f); s.hand(WoodH, s.in4 == 1 ? "......7..7......" : "................", .5f);
    }
    // Drums and bass are the song. Everything else is a ghost of it.
    s.low(s.each({"1--1-1-3---..1--|1--1-1-5---3-1--", "1---..1-3-1---..|1---..5-3-1-h---", "..1-1---1-5-3---|..1-1---h-1---..", "1-1---1---5-3-1-|1-1---1---......", "1--8--5---3-1---|1--8--5-3---h-1-"}, 3), 26, 1.f, .78f);
    if (open || bare ? s.in2() : true) s.comp(CComp, hand == 1 ? "..T............." : hand == 4 ? "......T...T....." : s.any({"..T...T...T...T.", "..T.......T....."}, 4), Voicing::Triad, 3, 58, 76, .8f, 4, .6f);
    if (!bare && hand != 5 && !open) s.comp(CComp2, ".tTt.tTt.tTt.tTt", Voicing::Triad, 3, 53, 70, .56f, 0, .8f);
    if (hand == 2) s.comp(CArp, "..T...........T.", Voicing::Triad, 3, 60, 77, .8f);
    if (l == 'b') s.bed(CPad, Voicing::Open, 3, 50, 69, .5f, .6f);
    if (hand == 3 && s.in2()) s.comp(CStab, "........T.......", Voicing::Triad, 3, 57, 76, .85f);
    const float turn = (float)(s.passed % 8) / 8; s.cut(CComp2, .3f + .5f * turn, .36f + .5f * turn); s.cut(CPad, .25f, .55f);
    Tune t{.cells = {"X---x-x-....X---", "..x-x-X-----....", "X-------..x-x-..", "x-X-----........"}, .lo = 60, .hi = 82, .centre = 69, .v = .74f, .gate = .92f, .leap = 2, .grace = .6f, .salt = 1};
    if ((l == 'a' && s.in8 < 4) || (l == 'b' && s.in4 < 2)) s.sing(CLead, t);
    if (hand == 5 && s.in4 == 2 && !open) s.stop(2, {CBass, CLead}); else if (s.in8 == 7 && s.vary(2, 5)) s.stop(3, {CSnare, CCym});
}

// ---------------------------------------------------------------- motown
void motownBand(Style& s) {
    tempo(s, 104, 118, 132); feel(s, 0, .06f, .24f, 2);
    drumkit(s, {{"kit_studio", 1}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_flat", 1}}}, {RComp, {{"gtr_funk", 1}}}, {RComp2, {{"piano", 3}, {"piano_bright", 1}}}, {RArp, {{"vibes", 2}, {"glock", 1}, {"gtr_clean", 1}}},
             {RPad, {{"strings", 1}}}, {RLead, {{"sax_tenor", 1}, {"voice_ooh", 2}, {"strings", 1}, {"trumpets", 1}}}, {RStab, {{"saxes", 2}, {"brass_stab", 1}}}});
    reply(s, {{"saxes", 1}});
    charts(s, {"major I iii IV V", "major I vi ii V", "major I I IV IV", "major I I/3 IV V", "mixolydian I I bVII IV", "minor i i iv V7", "major vi ii V I", "major b: IV V I vi", "major b: ii V iii vi", "major b: IV iii ii V", "major b: vi V IV V", "major c: ii iii IV V"});
    plan(s, {"i4 a16 b8 a16 b8 s8 c8 b16 o8", "i8 a8 p4 b16 a8 p4 b16 s8 b16 o8", "i4 b8 a16 b16 c8 b8 s8 b16 o8"});
    mix(s, .28f, 1.1f, 0, 0, .56f, .45f, .5f, .34f);
    s.overheads = 900;
}
void motown(Stage& s) {
    if (closing(s, Voicing::Triad, 0)) return;
    const char l = s.l;
    const bool intro = l == 'i', full = s.peak || l == 'o' || l == 's', hum = l == 'c';
    // The stomp: snare and tambourine on all four beats, the kick pushes into two and four.
    const bool four = s.pick(3, 1) < 2;
    s.kit(Kick, s.any({"9.....9.9.......", "9..9..9.9..9....", "9...9...9...9..."}, 2)); s.kit(Snare, four ? "8...8...8...8..." : "....9.......9...", .95f); if (s.in4 == 3) s.kit(Snare, "..............78", .85f);
    s.kit(Hat, "6.4.6.4.6.4.6.4.", .62f);
    s.hand(Tamb, four ? "7.5.8.5.7.5.8.5." : "5.5.9.5.5.5.9.5.", 1.05f); if (full) { s.hand(Clap, "....8.......8...", .85f); s.hand(Conga, "..5..5.5..5..55.", .5f); }
    if (s.bar == 0 && !intro) s.hit(Crash, 0, .55f);
    if (s.last) { s.rest({CSnare}); s.kit(Snare, s.any({"8...8.8.8.888888", "8...8...8.8.8888", "8...8...88888888"}, 3), .95f); }
    // The bass runs the show: chromatic, syncopated, never the same bar twice.
    s.low(s.each({"1--11-5-6-5-3-a-|1--11-8-7-6-5-a-", "1-1--1-3-5--6-a-|1-1--1-8-6-5-3-a", "1--1-35-8--5-6a-|1--1-35-6--5-3a-", "1---1-1-5-6-8-b-|1---1-1-3-4-5-a-", "1-11-1-1-3-5-a-|1-11-1-1-6-5-a-"}, 4), 31, .96f, .72f);
    // Guitars chop the back beat; the piano hammers eighths under them.
    s.comp(CComp, s.any({"....T.......T...", "....T.....t.T...", "....T..t....T..t"}, 5), Voicing::Triad, 4, 57, 74, .58f, 6, .8f);
    if (!intro || s.bar >= 2) s.comp(CComp2, s.any({"X-x-X-x-X-x-X-x-", "X---X-x-X---X-x-", "X--X--X-X--X--X-"}, 6), Voicing::Triad, 4, 52, 73, full ? .66f : .52f, 0, .7f);
    const char* bell = s.any({"1' . . . 3' . . . 5 . . . 3' . . .", "3' . 5' . 3' . 1' . 3' . 5' . 3' . 1' .", "5 . . 1' . . 3' . . . 2' . 1' . . ."}, 7);
    if (full || intro) s.line(CArp, bell, 72, {.onChord = true, .v = .55f, .gate = 1.2f});
    if (s.peak || hum || l == 'p') s.bed(CPad, Voicing::Open, 4, 58, 82, hum ? .66f : .54f, .3f);
    if (full && s.in2()) s.line(CCounter, s.each({". . . . . . 5 6 7 1' 2' 3' 5' - - -", ". . . . . . . . 5 6 1' 2' 3' - - -", "5' - 3' - 2' - 1' - 6 - 5 - - - - -"}, 8), 74, {.v = .6f, .gate = .95f});
    const char* horns = s.each({"T..T............|........T.T.T...", "T.....T.T.......|T.....T.........", "..T...T...T...T.|T..T..T.T......."}, 9);
    if (full || (intro && s.bar >= s.bars / 2)) s.comp(CStab, horns, Voicing::Triad, 4, 55, 76, .82f, 0, .8f);
    Tune t{.cells = {"x-x-X---x-x-X---", "..x-x-x-X---x-..", "X-x-x-x-X---....", "x-X---x-x-X-..x-"}, .lo = 57, .hi = 79, .centre = 67, .v = .82f, .gate = .92f, .leap = 2, .grace = .6f, .salt = 1};
    if (l == 'a' || l == 'p' || hum) s.sing(CLead, t);
    if (s.peak) { t.salt = 2; t.centre = 71; t.v = .92f; t.cells = {"X---x-x-X-------", "x-x-x-x-X---x-..", "X-x-X-x-X-------"}; s.sing(CLead, t); }
    if (l == 's') { t.salt = 3; t.leap = 3; t.v = .9f; t.cells = {"X-xx.xx-X---x-xx", "x-xxX---..xx.xx-", "X-----xxx-x-X---"}; s.sing(CLead, t); }
    if (l == 'p' && s.last) s.stop(3, {CSnare, CKick});
}

// ---------------------------------------------------------------- soul
void soulBand(Style& s) {
    tempo(s, 72, 92, 112); feel(s, .54f, .55f, .34f, 9);
    s.metres = {{4, 4}, {6, 1}};
    drumkit(s, {{"kit_jazz", 2}, {"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_flat", 3}, {"bass_finger", 1}}}, {RComp, {{"gtr_clean", 1}}}, {RComp2, {{"organ", 3}, {"piano", 1}, {"wurli", 1}}}, {RArp, {{"piano", 2}, {"gtr_clean", 1}}},
             {RPad, {{"organ_soft", 1}, {"strings", 1}}}, {RLead, {{"sax_tenor", 3}, {"trumpet", 1}, {"voice_ooh", 1}, {"sax_alto", 1}}}, {RStab, {{"brass_stab", 1}, {"saxes", 2}}}});
    reply(s, {{"trumpets", 2}, {"saxes", 1}});
    charts(s, {"major I IV I IV", "major I iii IV V", "major I I7 IV iv", "mixolydian I7 IV7 I7 IV7", "minor i iv i V7", "major I vi IV V", "major I V/7 vi IV,V", "major b: IV I IV V", "major b: ii V I vi", "minor b: iv bVII i V7", "major b: vi IV I V"});
    plan(s, {"i4 a16 b8 a8 b8 s8 k8 b16 o8", "i4 a8 b8 a16 b8 c8 s8 b16 o8", "i8 a16 b16 s8 a8 b16 o8"});
    mix(s, .22f, 1.2f, .02f, 0, .46f, .5f, .4f, .3f);
    s.overheads = 700;
}
void soul(Stage& s) {
    if (closing(s, Voicing::Triad, Ride)) return;
    const char l = s.l;
    const bool slow = s.beats < 3.5f, full = s.peak || l == 'o', solo = l == 's', down = l == 'k' || l == 'c';
    const auto kit = [&](int key, const char* four, const char* six, float gain = 1) { s.kit(key, slow ? six : four, gain); };
    kit(Kick, s.any({"9..7....8.7.....", "9.....7.8.......", "9..7..7.8..7...."}, 1), "3:9.......7...|3:............"); kit(down ? Rim : Snare, s.in4 == 3 ? "....9..3.3..9.4." : "....9..3....9...", "3:............|3:9...........", .95f);
    kit(full || solo ? Ride : Hat, "7.5.7.5.7.5.7.5.", "3:7.5.6.5.6.5.", .72f); s.hand(Tamb, full ? "..5.8.5...5.8.5." : "....6.......6...", .8f); if (s.bar == 0 && full) s.hit(Crash, 0, .6f);
    if (s.last) tumble(s, s.beats - 1, {Snare, High, Low, Floor}, .78f);
    s.low(slow ? s.any({"3:1---3-5---6-|3:5---3-1---a-", "3:1-----5-6-8-|3:7---5-3---a-"}, 2) : s.each({"1--1--5-6-5-3-a-|1--1--5-8-7-5-a-", "1---1-35---.6-a-|1---1-35--5-3-a-", "1--x1--5-x5-6-a-|1--x1--8-x6-5-a-", "1---..5-1--13-5-|1---..5-6--5-a--"}, 3), 29, .94f, .76f);
    // The organ holds, the guitar answers in sixths, the horns close the line together.
    s.bed(CComp2, Voicing::Triad, 3, 53, 72, full ? .72f : .52f, .25f); s.cut(CComp2, full ? .7f : .4f, full ? .95f : .6f);
    s.comp(CComp, slow ? "3:....T...T...|3:....T...T..." : s.any({"....T.......T..t", "....T..t....T...", "..t.T.....t.T..."}, 4), Voicing::Triad, 3, 57, 74, .56f, 8, .9f);
    if (!full && !slow) s.line(CArp, s.each({". . . . . . . . . . 5 . 6 . 1' -|. . . . . . . . 3' - 2' . 1' . 6 .", ". . . . . . 3 5 6 . 5 . 3 - - -|. . . . . . . . 5 . 6 . 1' - . .", ". . 5' - 3' . . . . . . . . . . .|. . . . . . 6 1' . 6 5 . 3 - . ."}, 5), 67, {.onChord = true, .v = .6f, .gate = 1.1f, .under = -5, .second = CArp});
    if (full && !slow) s.comp(CArp, "x-x-x-x-x-x-x-x-", Voicing::Triad, 3, 60, 79, .5f, 0, .8f);
    if (slow) s.comp(CArp, "3:x-x-x-x-x-x-", Voicing::Triad, 3, 57, 76, .5f, 0, .8f);
    const char* horns = slow ? s.each({"3:............|3:....T.T.X---", "3:X-----T.....|3:............"}, 6) : s.each({"........T..TX---|................", "T..T............|..........T.T.X-", "..............T.|X-----T.T.......", "T.......T..T..T.|T..............."}, 6);
    if (full || s.in4 == 3 || l == 'i') s.comp(CStab, horns, Voicing::Triad, 4, 55, 77, .84f, 0, .92f);
    if (down || full) s.bed(CPad, Voicing::Open, 3, 57, 79, .42f, .5f);
    Tune t{.cells = {"..x-x-x-X---x-..", "x-x-X-----..x-x-", "..X---x-x-X-....", "X---..x-x-x-X---"}, .lo = 53, .hi = 77, .centre = 65, .v = .84f, .gate = .97f, .leap = 3, .five = true, .grace = .95f, .salt = 1};
    if (slow) t.cells = {"3:x-x-X---x-x-|3:X-----......", "3:..x-x-X---x-", "3:X---x-x-X---"};
    if (l == 'a' || l == 'c') s.sing(CLead, t);
    if (s.peak) { t.salt = 2; t.centre = 69; t.v = .92f; t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (solo) { t.salt = 3 + s.bar / 4; t.v = .92f; t.centre = 68; if (!slow) t.cells = {"X-----xxx-x-X---", "x-xx.xx-X-----xx", "..xxx-xxX---x-x-"}; s.sing(CLead, t); }
    if (s.last && l == 'a' && s.vary(2, 7) && !slow) s.stop(3.5f, {CSnare});
}

// ---------------------------------------------------------------- blues
void bluesBand(Style& s) {
    tempo(s, 66, 96, 124); feel(s, .65f, 0, .36f, 8);
    drumkit(s, {{"kit_jazz", 2}, {"kit_brush", 1}, {"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_upright", 2}, {"bass_finger", 2}, {"bass_flat", 1}}}, {RComp, {{"gtr_crunch", 3}, {"gtr_clean", 1}}}, {RComp2, {{"piano", 3}, {"organ", 1}}}, {RArp, {{"piano", 1}}},
             {RLead, {{"harmonica", 3}, {"gtr_valve", 3}, {"sax_tenor", 1}}}});
    reply(s, {{"gtr_valve", 2}, {"harmonica", 2}});
    // Twelve bars, always: three lines, the second one a repeat, the third one the way home.
    charts(s, {"mixolydian I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "mixolydian I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7,IV7 I7,V7", "mixolydian I7 IV7 I7 I7 IV7 #ivo7 I7 VI7 II7 V7 I7,IV7 I7,V7", "minor i7 iv7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7,iv7 i7,V7"});
    plan(s, {"i4 a12 a12 s12 a12 s12 a12 e4", "a12 a12 s12 s12 a12 e4", "i4 a12 s12 a12 b12 s12 a12 e4"});
    mix(s, .2f, 1.f, .04f, 0, .44f, .45f, .3f, .4f);
    s.overheads = 600;
}
void blues(Stage& s) {
    if (closing(s, Voicing::Rootless, Ride)) return;
    const char l = s.l;
    const int in12 = s.bar % 12, line = in12 / 4, half = in12 % 4;
    const bool solo = l == 's', stop = l == 'b' && in12 < 4, turn = in12 >= 10 || l == 'i', slow = s.o.bpm < 80;
    if (stop) {                                                             // stop time: the band hits once and leaves the singer alone
        s.hit(Kick, 0, .9f); s.hit(Snare, 0, .7f); s.comp(CComp, "X--.............", Voicing::Guitar, 5, 40, 64, .95f, 5); s.low("1-----..........", 28, .95f); s.comp(CComp2, "X--.............", Voicing::Rootless, 4, 53, 72, .7f);
    } else {
        s.kit(Kick, slow ? "9.......8......." : s.any({"8...7...8...7...", "9.....6.8.......", "8.....7.8..7...."}, 1), .92f); s.kit(Snare, s.in4 == 3 ? "....9.....3.9.5." : "....9.......9...", .92f); s.kit(solo ? Ride : Hat, slow ? "7.x.7.x.7.x.7.x." : "7.5.8.5.7.5.8.5.", .78f); s.kit(Pedal, "....5.......5...", .6f);
        // Root, fifth, sixth, seventh: the hand rocks on the low strings while the bass walks through the chord.
        if (s.on(CComp)) for (int i = 0; i < 8; ++i) {
            const float at = .5f * (float)i; const Chord h = s.chord(at); const int root = production::registerAt(h.root, 40), top = i % 4 < 2 ? 7 : s.pick(2, 3) && i >= 4 && i < 6 ? 10 : 9;
            const float v = (i % 2 ? .6f : .82f) * (solo ? .88f : 1); s.put(CComp, at, i % 2 ? .3f : .42f, (float)root, v); s.put(CComp, at, i % 2 ? .3f : .42f, (float)(root + top), v * .95f, 4);
        }
        s.low(s.any({"1---3---5---6---|8---7---6---5---", "1---3---5---a---|1---5---6---a---", "1---1---3---5---|6---5---3---a---"}, 4), 28, .9f, .74f);
        if (!turn) s.comp(CComp2, solo ? s.each({"..x...X-..x.....", "....x-..X---....", "x.....x...X-...."}, 5) : s.each({"......x-......x-", "..X-......x-....", "......X---......"}, 5), Voicing::Rootless, 4, 53, 74, .58f, 0, .9f);
    }
    // The last two bars turn around with a line that walks down in sixths.
    if (turn && (l != 'i' || s.bar >= s.bars - 2) && (in12 % 2 == 0 || l == 'i')) s.line(CArp, s.minor() ? ". . 1' 1' 7 7 6 6 5 5 5 5 . . . ." : ". . 1' 1' 7 7 6 6 b6 b6 5 5 . . . .", 67, {.v = .74f, .gate = .9f, .index = 0, .own = false});
    if (solo && !turn && half >= 2) s.line(CArp, s.each({". . . . 3' 3' 3' 3' 3' 3' 1' . 5 . . .", ". . 2 3 5 . 6 1' . . 3' 1' 6 5 . .", "5 6 1' 5 6 1' 5 6 1' . . . . . . ."}, 6 + s.turn), 72, {.onChord = true, .v = .55f, .gate = .8f});
    // Two bars of singing, two bars of answer. The second line repeats the first one over another chord.
    Tune t{.cells = {"..x.x.x.X---x.X-", "x.x.X-----..x.x.", "..X-x.x.x.X-....", "x.X---x.x.X-...."}, .lo = 55, .hi = 82, .centre = 67, .v = .88f, .gate = .95f, .bars = 2, .leap = 3, .five = true, .grace = 1.f, .salt = 1 + (line == 2 ? 1 : 0) + 3 * (s.turn % 3)};
    if (solo) { t.salt = 10 + s.turn * 4 + s.bar / 4; t.v = .94f; t.centre = 70 + 2 * line; t.cells = {"X-----xxx.x.X---", "x.xx.xx.X-----x.", "..xxx.x.X---x.x.", "xxxxxx..X-------", "X-X-X-X-X---...."}; if (half < 3) s.sing(CLead, t); else if (s.pick(2, 9)) s.sing(CCounter, t); }
    else if (l != 'i') { if (half < 2) s.sing(CLead, t); else { t.salt += 5; t.v = .74f; t.centre = 69; t.cells = {"X-..xxx.x.X-....", "..xxx.x.X-------", "x.xxX---..x.X-.."}; s.sing(CCounter, t); } }
    else if (s.bar < 2) { t.salt = 9; t.cells = {"X---xxx.x.x.X---", "xxx.x.x.X---x.x."}; s.sing(CLead, t); }
    if (s.last && !stop) { clear(s, CSnare, 3); s.kit(Snare, "............7.89", .85f); }
}

// ---------------------------------------------------------------- funk
void funkBand(Style& s) {
    tempo(s, 96, 107, 118); feel(s, 0, .54f, .26f, 5);
    drumkit(s, {{"kit_rock", 1}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_finger", 3}, {"bass_flat", 1}}}, {RComp, {{"gtr_funk", 1}}}, {RComp2, {{"clav", 3}, {"wurli", 1}}}, {RArp, {{"gtr_funk", 1}, {"gtr_clean", 1}}},
             {RPad, {{"organ", 2}, {"organ_soft", 1}}}, {RLead, {{"saxes", 2}, {"sax_alto", 2}, {"trumpets", 1}, {"sax_tenor", 1}}}, {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"trombone", 1}, {"sax_tenor", 1}});
    charts(s, {"dorian i9 i9 i9 i9", "mixolydian I9 I9 I9 I9", "dorian i7 IV9 i7 IV9", "mixolydian I7#9 I7#9 I7#9 I7#9", "dorian i7 i7 bVII9 IV9", "dorian b: IV9 IV9 i7 i7", "mixolydian b: IV9 IV9 I9 V9", "dorian c: bVII9 IV9 i7 i7", "mixolydian c: II9 II9 IV9 V9"});
    plan(s, {"i4 a16 b8 a8 k8 b8 s16 c8 b16 o8", "i8 a8 b8 a16 s16 k8 b16 o8", "i4 b8 a16 b8 c8 s16 k8 b16 o8"});
    mix(s, .12f, .8f, .02f, 0, .58f, .6f, .5f, .32f);
    s.overheads = 900;
}
void funk(Stage& s) {
    if (closing(s, Voicing::Rootless)) return;
    const char l = s.l;
    const bool bare = l == 'k', full = s.peak || l == 'o', solo = l == 's', start = l == 'i' && s.bar == 0;
    if (start) { s.kit(Snare, "........8.x88.88", .95f); s.kit(Kick, "9.........8.....", .95f); s.low("............h-a-", 31, .95f); s.comp(CStab, "........T.......", Voicing::Rootless, 4, 58, 77, .85f); return; }
    // Everything lands on the one. The snare whispers between its two big strokes.
    const int beat = s.pick(4, 1);
    static constexpr const char* foot[] = {"9..9....9.8.....|9..9....8.8..7..", "9.8.....x.9..8..|9.8.......9.....", "9.....89..8.....|9.....8...9..8..", "9..8...8..9.....|9..8...8..9..8.7"};
    s.kit(Kick, foot[beat]); s.kit(Snare, s.any({"....9..3.3..9..3", "....9..2.4.29.3.", "...39..3.3.39..."}, 2)); if (s.in4 == 3) s.kit(Snare, "..............78", .9f);
    s.kit(full && s.pick(2, 3) ? Ride : Hat, s.any({"7.5.7.5.7.5.7.5.", "7355735573557355", "7.557.557.557.55"}, 4), .78f); if (s.in2()) s.kit(Open, s.any({"..............7.", "......7.........", ".......7........"}, 5), .8f);
    s.hand(Tamb, full ? "4.7.4.7.4.7.4.7." : "....7.......7...", .8f); if (full || bare) { s.hand(Conga, "..6..56...6..566", .72f); s.hand(Tumba, "6......6..6.....", .7f); } if (full && s.pick(2, 6)) s.hand(Cowbell, "7...6...7...6...", .5f);
    if (s.bar == 0 && full) s.hit(Crash, 0, .7f);
    if (s.last) { clear(s, CSnare, 2); tumble(s, 2, {Snare, High, Snare, Low, Floor}, .82f); }
    // A bass that pops: the root on the one, a hole, then the octave and the way back.
    s.low(s.each({"1--.x.8-x.h-1-x.|1--.x.5-6-h-8-h-", "1-1-.x3-5-..h-1-|1-1-.x8-h-5-6-a-", "1--x1--8x.h-5-a-|1--x1--8x.6-5-h-", "1-..1-h-1-x.3-4-|1-..1-h-1-8-h-5-", "1--1-.h-x.1-3-a-|1--1-.8-x.h-5-6-"}, 7), 31, .98f, .85f);
    // Scratch on one side, clavinet on the other, both in sixteenths and never on the same ones.
    if (!bare || s.bar % 8 >= 4) s.comp(CComp, s.any({"mmTmmTmmmmTmmTmm", "Tmmmt.mTmmmmTmmt", "mmmmTmmtmmmmTmTm", "mTmmTmmTmmTmmmTm"}, 8), Voicing::Rootless, 3, 62, 80, .82f, 3, .8f);
    s.line(CComp2, s.each({"1 . 1, 3 . 4 . 5 . 7, 1 . 3 1 7, .|1 . 1, 3 . 4 . 5 . 7 5 . 4 3 1 .", ". 1 . 1' . 7 5 . 1 . 1' 7 . 5 4 3|. 1 . 1' . 7 5 . 4 . 3 1 . 7, 1 .", "1 1' . 1 7 . 1 5 . 1 4 . 3 . 1 7,|1 1' . 1 7 . 1 5 . 4 3 . 1 . 7, 1"}, 9), 55, {.onChord = true, .v = bare ? .85f : .72f, .gate = .8f, .under = 4, .second = CComp2});
    if (!bare) { s.bed(CPad, Voicing::Rootless, 3, 57, 74, full ? .58f : .4f, .15f); if (solo) s.comp(CArp, "..T...T.....T.T.", Voicing::Rootless, 3, 64, 82, .6f, 4); }
    if (l == 'a' && s.in4 >= 2) s.line(CArp, s.each({". . . . . . 5 6 1' . 6 5 . 3 . .", "1' . . 6 . . 5 . 3 . 5 . 6 . . .", ". . 3 5 . 6 . 5 . . 3 . 1 . . ."}, 10), 69, {.v = .6f, .gate = .75f});
    // Horns: short, together, off the beat, one long fall to close the line.
    const char* horns = s.each({"..T..T......T...|..T..T....X-----", "T.....T..T......|T.....T..T.TX---", "......T.T.......|....T.T..T.TX---", ".T.T......T..T..|.T.T......X-----"}, 11);
    if (full || (l == 'i' && s.bar >= 2) || (solo && s.in4 == 3)) s.comp(CStab, horns, Voicing::Rootless, 4, 58, 79, .92f, 0, .8f);
    const std::string head = s.riff({"x.xx..x.x.xx....", "..x.x.xx..x.X-..", "xx.x..x.xx.x....", "x..x..x.x-x.xx.."}, "1 3 4 5 7 1'", 3);
    if (full) { if (s.in4 < 2 || s.pick(2, 12)) s.line(CLead, head, 67, {.v = .9f, .gate = .7f, .under = -2, .second = CCounter}); }
    Tune t{.cells = {"x.xxX-..x.x.X---", "..x.x.xxX---..x.", "X-..x.xxx-x-....", "xx.xX---..xx.x.."}, .lo = 58, .hi = 82, .centre = 69, .v = .9f, .gate = .82f, .leap = 3, .five = true, .grace = .9f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (l == 'c') { t.salt = 4; t.centre = 72; t.cells = {"X---x-x-X-------", "x-x-X-----x-x-X-"}; s.sing(CLead, t); }
    if (solo) { t.salt = 5 + s.bar / 4; t.centre = 71; t.v = .95f; t.cells = {"xxx.xxX---x.xxx.", "x.xxx.xxX-..xx.x", "X-----xx.xxxx.X-", "x.x.xxxxxx.xX---"}; s.sing(CLead, t); }
    if (s.last && (l == 'a' || full) && s.vary(2, 13)) s.stop(3, {CSnare, CCym, CKick});
}

// ---------------------------------------------------------------- disco
void discoBand(Style& s) {
    tempo(s, 114, 121, 128); feel(s, 0, 0, .18f, 0);
    drumkit(s, {{"kit_rock", 2}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_pick", 1}}}, {RComp, {{"gtr_funk", 1}}}, {RComp2, {{"piano_bright", 2}, {"rhodes", 1}, {"clav", 1}}}, {RArp, {{"strings_spic", 1}, {"strings", 2}}},
             {RPad, {{"strings", 3}, {"strings_synth", 1}}}, {RLead, {{"strings", 1}, {"voice_ooh", 2}, {"saxes", 1}, {"trumpets", 2}}}, {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"flute", 1}, {"trumpets", 1}});
    charts(s, {"minor i7 iv7 i7 iv7", "dorian i7 i7 IV9 IV9", "minor i7 bVII bVImaj7 v7", "major Imaj7 iii7 vi7 ii7,V7", "minor i7 iv7 bVII bIIImaj7", "major vi7 ii7 V7 Imaj7", "minor bVImaj7 bVII i7 i7", "minor b: iv7 bVII bIIImaj7 bVImaj7", "major b: IVmaj7 V iii7 vi7", "minor b: bVImaj7 bVII v7 i7", "minor c: iv7 iv7 v7 v7"});
    plan(s, {"i8 a16 b16 a8 b16 k8 s8 u4 b16 o8", "i8 b8 a16 b16 k8 a8 b16 s16 b8 o8", "i16 a16 b16 k8 s8 b16 o16"});
    mix(s, .2f, 1.2f, .03f, .1f, .62f, .8f, .55f, .2f);
    s.overheads = 900;
}
void disco(Stage& s) {
    if (closing(s, Voicing::Open)) return;
    const char l = s.l;
    const bool bare = l == 'k', full = s.peak || l == 'o' || l == 's', build = l == 'u', open = l == 'i' && s.bar < 4;
    // Four on the floor, hats that open on every off-beat, sixteenths rustling underneath.
    s.kit(Kick, "9...9...9...9...", bare && s.bar < 4 ? .8f : 1); if (!bare || s.bar >= 4) { s.kit(Snare, s.in4 == 3 ? "....9.......9..6" : "....9.......9...", .92f); s.hand(Clap, "....8.......8...", .8f); }
    s.kit(Open, "..9...9...9...9.", .9f); s.kit(Hat, s.pick(2, 9) ? "5...5...5...5..." : "5..45..45..45..4", .6f); if (full) s.hand(Tamb, "..6...6...6...6.", .7f);
    if (full && s.pick(2, 1)) { s.hand(Conga, "..5..55...5..5.5", .6f); s.hand(Tumba, "......6.6.......", .6f); }
    if (s.bar % 8 == 0 && !open) s.hit(Crash, 0, .7f); if (build || s.last) { s.rest({CSnare}); s.kit(Snare, build ? "8.8.8.8.8888888888888888" : "....9.....8.8888", build ? .6f + .1f * (float)s.in4 : .9f); }
    // Octaves, or a line that skips across the beat.
    const char* bass = s.each({"1-8-1-8-1-8-1-8-|1-8-1-8-1-8-a-8-", "1--1.8-1.1-8.5-6|1--1.8-1.6-5.3-a", "1-1-8-1-5-6-8-5-|1-1-8-1-5-6-h-a-", "1---1-81--5-6-8-|1---1-81--h-5-a-"}, 3);
    if (!open || s.bar >= 2) s.low(bass, 31, .94f, .78f);
    s.comp(CComp, s.any({"mmTmmTmTmmTmmTmT", "TmmTmmTmTmmTmmTm", "m.TmtmTmm.TmtmTt"}, 4), Voicing::Rootless, 3, 62, 80, .8f, 3, .8f);
    s.comp(CComp2, s.each({"X--x--x---x-x---", "X-----x-X---x---", "x-X---x-x-X---x-"}, 5), Voicing::Rootless, 4, 55, 75, full ? .62f : .5f, 0, .95f);
    // Strings: a high held line, and a run that climbs into the next four bars.
    s.bed(CPad, Voicing::Open, 4, 60, 86, open ? .42f : full ? .66f : .54f, .25f);
    if (!bare && !open && s.in4 == 3) s.line(CArp, s.each({". . . . . . . . 1 2 3 4 5 6 7 1'", ". . . . 5' 4' 3' 2' 1' 7 6 5 6 7 1' 2'", "1' . 7 . 6 . 5 . 6 7 1' 2' 3' 4' 5' -"}, 6), 74, {.v = .74f, .gate = .85f, .under = -7, .second = CArp});
    if (full && s.in4 < 3) s.line(CArp, s.each({"5' - - - - - 3' - 2' - 3' - - - - -|1' - - - - - 2' - 3' - 5' - - - - -", ". . 5' . 5' . 3' . 5' - - - . . . .|. . 3' . 3' . 2' . 3' - - - . . . ."}, 7), 74, {.onChord = true, .v = .66f, .gate = .95f, .under = -7, .second = CArp});
    const char* horns = s.each({"T..T..T.........|........T.T.T...", "..........T.T.T.|T..T............", "T...............|......T..T..TX--"}, 8);
    if (full || (l == 'i' && s.bar >= 4)) s.comp(CStab, horns, Voicing::Triad, 4, 58, 79, .88f, 0, .8f);
    Tune t{.cells = {"x-x-X---x-x-X---", "..x-x-x-X---x-x-", "X---x-x-x-X-....", "x-X---x-X-----x-"}, .lo = 62, .hi = 84, .centre = 72, .v = .84f, .gate = .94f, .leap = 2, .grace = .4f, .salt = 1};
    if (l == 'a' || l == 's') { t.salt = l == 's' ? 5 : 1; s.sing(CLead, t); }
    if (s.peak) { t.salt = 2; t.centre = 75; t.v = .94f; t.under = -2; t.second = CCounter; t.cells = {"X---x-x-X-------", "x-x-X-x-X---x---", "X-x-x-X-X-------"}; s.sing(CLead, t); }
    if (s.last && l == 'a') s.stop(3.5f, {CSnare, CCym, CArp});
}

// ---------------------------------------------------------------- gospel
void gospelBand(Style& s) {
    tempo(s, 72, 96, 132); feel(s, .6f, .57f, .32f, 6);
    s.metres = {{4, 3}, {6, 2}};
    drumkit(s, {{"kit_rock", 2}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_flat", 1}}}, {RComp, {{"piano_bright", 2}, {"piano", 1}}}, {RComp2, {{"organ", 1}}}, {RArp, {{"piano_bright", 1}, {"gtr_clean", 1}}},
             {RPad, {{"choir", 3}, {"voice_ooh", 1}}}, {RLead, {{"choir", 3}, {"voice_ooh", 2}, {"organ", 1}}}, {RStab, {{"choir", 1}}}});
    reply(s, {{"choir", 1}});
    charts(s, {"major I I7 IV #ivo7", "major I IV I/5 V7", "major I vi7 ii7 V7", "major I III7 vi IV,#ivo7", "major IV I/3 ii7 I", "major I7 IV7 I7 IV7", "major b: IV #ivo7 I/5 VI7", "major b: IV I/3 ii7,V7 I", "major b: IV,iv I/5,VI7 ii7,V7 I", "major c: I7 I7 IV7 IV7"});
    plan(s, {"i4 a8 a8 b16 a8 b8 s8 b16 c8 b16 o8", "i4 a16 b8 a8 b16 k8 b16 c8 o8", "i8 a8 b16 a8 b16 c16 b8 o8"});
    mix(s, .34f, 1.7f, 0, 0, .56f, .75f, .4f, .16f);
    s.overheads = 800;
}
void gospel(Stage& s) {
    if (closing(s, Voicing::Triad)) return;
    const char l = s.l;
    const bool six = s.beats < 3.5f, full = s.peak || l == 'o' || l == 's' || l == 'c', shout = !six && s.o.bpm > 104, soft = l == 'k' || (l == 'a' && s.turn == 0 && s.bar < 8);
    // The congregation claps on two and four; when it lifts off, the tambourine never stops.
    if (six) { s.kit(Kick, "3:9.....6.....|3:9.....6...7.", .92f); s.kit(Snare, soft ? "3:............" : "3:......9.....", .92f); if (soft) s.kit(Rim, "3:......8.....", .8f); s.kit(full ? Ride : Hat, "3:7.5.5.7.5.5.", .72f); s.hand(Tamb, "3:5.4.4.8.4.4.", full ? .85f : .55f); if (!soft) s.hand(Clap, "3:......8.....", .7f); }
    else {
        s.kit(Kick, shout ? "9...8...9...8...|9...8...9.8.8..." : s.any({"9.....8.9.......", "9..7....8.8....."}, 1)); s.kit(soft ? Rim : Snare, "....9.......9...", soft ? .8f : .95f); s.kit(full ? Ride : Hat, "7.5.7.5.7.5.7.5.", .72f);
        s.hand(Tamb, full || shout ? "4.6.8.6.4.6.8.6." : "....7.......7...", .9f); s.hand(Clap, shout && full ? "..7...7...7...7." : "....8.......8...", soft ? .5f : .82f);
    }
    if (s.bar == 0 && full) s.hit(Crash, 0, .7f); if (s.last) tumble(s, s.beats - 1, {Snare, High, Low, Floor}, .82f);
    s.low(six ? s.any({"3:1-----5---6-|3:8---5-3---a-", "3:1---1-5---a-|3:1---3-5---b-"}, 2) : shout ? s.any({"1---3---5---6---|8---6---5---a---", "1---1---3---4---|5---5---6---a---"}, 2) : s.each({"1--1--5-6-5-3-a-|1--1--8-6-5-3-a-", "1-----5-1-3-5-a-|1-----6-5-3-2-b-"}, 2), 30, .96f, .9f);
    // Two hands of church piano, the Hammond held right through with the Leslie turning.
    s.comp(CComp, six ? s.any({"3:X-x-x-X-x-x-", "3:X---x-x-x-x-"}, 3) : shout ? "..T...T...T...T." : s.each({"X---x-..x-X-..x-", "X--x--X---x-x-x-"}, 3), Voicing::Triad, 4, 55, 77, full ? .84f : .68f, 6, .9f);
    if (shout) s.comp(CComp, "r...f...r...f...", Voicing::Triad, 4, 55, 77, .8f);
    s.bed(CComp2, Voicing::Triad, 4, 55, 77, full ? .74f : .56f, .2f);
    if (!full || s.in4 == 3) s.line(CArp, six ? s.each({"3:. . . . . . 5 6 1' 2' 3' .", "3:. . . . 3' 2' 1' 6 5 6 1' ."}, 4) : s.each({". . . . . . . . . . 5 6 1' 2' 3' 5'", ". . . . . . . . 3' 2' 1' 6 5 6 1' .", ". . . . . . 1' 6 5 6 1' . 3' - . ."}, 4), 72, {.v = .7f, .gate = .8f, .under = -2, .second = CArp});
    // The choir answers the singer in block chords.
    const char* choir = six ? s.each({"3:............|3:X-----X-----", "3:X-----------|3:X---x-X-----"}, 5) : s.each({"........X---X---|X-------........", "X---x-X-----....|........x-x-X---", "x-x-X-----------|....x-x-X-------"}, 5);
    if (full) s.comp(CPad, choir, Voicing::Triad, 4, 57, 79, .92f, 8, .97f); else if (!soft && s.in2()) s.comp(CPad, six ? "3:......X-----" : "........X-------", Voicing::Triad, 4, 55, 76, .74f, 8, .97f); else s.bed(CPad, Voicing::Triad, 3, 53, 72, .36f, .5f);
    Tune t{.cells = six ? std::vector<const char*>{"3:X---x-x-x-x-", "3:x-x-X-------", "3:..x-x-X---x-", "3:X-------x-x-"} : std::vector<const char*>{"..x-x-x-X---x-x-", "X-----x-x-X-....", "x-x-X-------x-x-", "..X---x-x-x-X---"}, .lo = 58, .hi = 82, .centre = 69, .v = .88f, .gate = .97f, .leap = 3, .five = true, .grace = 1.f, .salt = 1};
    if (l == 'a' || l == 'k' || (l == 'i' && s.bar >= 2)) s.sing(CLead, t);
    if (full) { t.salt = 2 + (l == 's' ? s.bar / 4 + 3 : 0); t.centre = 74; t.v = .96f; s.sing(CLead, t); }
}

// ---------------------------------------------------------------- bluegrass
void bluegrassBand(Style& s) {
    tempo(s, 104, 122, 140); feel(s, 0, 0, .22f, -2);
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RBass, {{"bass_upright", 1}}}, {RComp, {{"gtr_steel", 1}}}, {RComp2, {{"cavaquinho", 1}}}, {RArp, {{"banjo", 1}}}, {RLead, {{"violin", 3}, {"banjo", 2}, {"guitarra_pt", 1}}}, {RPad, {{"violin", 1}}}});
    reply(s, {{"violin", 2}, {"guitarra_pt", 1}});
    charts(s, {"major I I IV I", "major I IV I V", "major I I V I", "major I IV V I", "mixolydian I bVII I V", "major I vi IV V", "major b: IV I V I", "major b: IV IV I I", "major b: V IV I V", "mixolydian b: bVII IV I V"});
    plan(s, {"i4 a16 b8 s8 a8 b8 s16 b8 a8 o4", "i8 a16 s8 a8 b8 s16 a16 o4", "a16 b8 s16 a8 b8 s8 b8 o4"});
    mix(s, .14f, .8f, 0, 0, .66f, .7f, .25f, .05f);
}
void bluegrass(Stage& s) {
    if (closing(s, Voicing::Guitar, 0)) return;
    const char l = s.l;
    const bool solo = l == 's' || l == 'i', full = s.peak || l == 'o';
    const int who = solo ? (s.turn + s.bar / 8 + s.pick(3, 1)) % 3 : -1;       // breaks go round: fiddle, banjo, mandolin
    s.low(s.in4 == 3 ? "1---5---1---a---" : s.any({"1---5---1---5---", "1---v---1---5---"}, 2), 29, .96f, .82f);
    // No drums: the mandolin chops where the snare would be, the guitar plays bass, strum, bass, strum.
    s.comp(CComp2, "..T...T...T...T.", Voicing::Guitar, 4, 57, 77, full ? .95f : .84f, 4, .5f);
    s.comp(CComp, s.any({"r-D-f-DuD-Duf-Du", "r-DuD-Duf-DuD-Du", "r-D-D-Duf-D-DuDu"}, 3), Voicing::Guitar, 5, 47, 72, .7f, 6, .95f);
    if (s.in4 == 3) s.line(CComp, ". . . . . . . . 5, 6, 7, 1 . . . .", 48, {.v = .8f, .gate = .8f});
    // The banjo rolls through everything, three and three and two.
    const char* roll = s.each({"3! 5 1' 3! 5 1' 3! 5 1' 3 5! 1' 3 5! 1' 5|3! 5 1' 3! 5 1' 5! 3 1' 5 3! 1' 5 3 1' 5", "1! 3 5 1' 3! 5 1' 1 3! 5 1' 3 5! 1' 3 5|1! 3 5 1' 3! 5 1' 5 6! 5 1' 6 5! 3 1' 5", "5! 1' 3 5! 1' 3 5 1' 5! 1' 3 5! 1' 3 1' 5|5! 1' 3 5! 1' 3 6 1' 5! 3 1' 5! 3 1 5 1'"}, 4);
    s.line(CArp, roll, 60, {.onChord = true, .v = who == 1 ? .98f : full ? .72f : .64f, .gate = 1.3f});
    if (!solo && s.in2()) s.line(CPad, "5 - - - - - - - 3 - - - 1 - - -", 69, {.onChord = true, .v = .4f, .gate = .98f, .under = -2, .second = CPad});
    Tune t{.cells = {"x-x-X---x-x-X---", "X-x-x-x-X---x-x-", "x-X---x-X-x-X---", "X---x-x-x-x-X---"}, .lo = 60, .hi = 84, .centre = 71, .v = .88f, .gate = .94f, .leap = 2, .five = true, .grace = .7f, .salt = 1};
    if (l == 'a') s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 74; t.under = -2; t.second = CCounter; t.v = .94f; s.sing(CLead, t); }
    if (solo && who != 1) { t.salt = 5 + s.bar / 4; t.v = .94f; t.five = false; t.gate = .9f; t.leap = 3; t.cells = {"xxxxxxxxX-xxxxxx", "X-xxxxxxxxxxX---", "xxxxX-xxxxxxxxX-", "xxxxxxxxxxxxX-x-"}; s.sing(who == 2 ? CCounter : CLead, t); }
}

// ---------------------------------------------------------------- Irish session
void irishBand(Style& s) {
    tempo(s, 100, 112, 124); feel(s, 0, 0, .24f, -3);
    s.metres = {{4, 3}, {6, 3}};
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RBass, {{"bass_upright", 1}}}, {RComp, {{"gtr_steel", 1}}}, {RComp2, {{"accordion", 1}}}, {RArp, {{"banjo", 1}, {"harp", 1}}}, {RLead, {{"violin", 2}, {"flute", 1}}}, {RPad, {{"harmonium", 1}}}});
    reply(s, {{"flute", 2}, {"accordion", 1}, {"violin", 1}});
    charts(s, {"dorian i i bVII bVII", "dorian i bVII i bVII,i", "major I I V V,I", "major I IV V I", "mixolydian I bVII I bVII", "minor i bVII bVI bVII", "dorian b: bIII bVII i bVII", "major b: IV I V I", "major b: vi IV I V", "mixolydian b: bVII I IV bVII"});
    plan(s, {"a16 b16 a16 b16 a16 b16 o4", "i8 a16 b16 a16 b16 k8 a16 b16 o4", "a16 b16 k8 a16 b16 a16 b16 o4"});
    mix(s, .2f, 1.1f, 0, 0, .62f, .7f, .3f, .05f);
}
void irishfolk(Stage& s) {
    if (closing(s, Voicing::Open, 0)) return;
    const char l = s.l;
    const bool jig = s.beats < 3.5f, second = s.turn > 0 || s.bar >= 8, bare = l == 'k' || (l == 'a' && !s.turn && s.bar < 8 && s.pick(2, 1));
    // Bodhrán and a guitar in an open tuning that drives rather than strums.
    if (!bare) { s.hand(Frame, jig ? "3:9.5.6.8.5.6.|3:9.5.6.8.566." : "9.549.659.549.66|9.549.659.5495.6", .95f); s.hand(Tek, jig ? "3:....4.....4." : "...4...4...4..4.", .6f); if (s.peak) s.hand(Tamb, jig ? "3:......6....." : "....5.......5...", .6f); }
    if (!bare) s.comp(CComp, jig ? s.any({"3:D-duD-D-duD-", "3:D-u-D-D-u-Du"}, 2) : s.any({"D-duD-duD-duD-du", "D--uD-duD--uDudu"}, 2), Voicing::Open, 5, 45, 71, second ? .78f : .64f, 6, .97f); else s.comp(CComp, jig ? "3:X-----------" : "X-------X-------", Voicing::Open, 5, 45, 71, .56f, 16);
    if (!bare) s.low(jig ? "3:1-----5-----|3:1-----1---a-" : "1-------5---1---|1-------5---a---", 31, .82f, .9f);
    s.bed(CPad, Voicing::Power, 3, 50, 69, .4f, .2f);
    // One tune, everybody in unison: eight bars, repeated, then the turn. It never stops for breath.
    Tune t{.lo = 62, .hi = 86, .centre = l == 'b' ? 76 : 71, .v = .9f, .gate = .9f, .bars = 8, .leap = 3, .under = 0, .second = -1, .grace = .85f, .salt = l == 'b' ? 2 : 1, .land = 0};
    if (jig) t.cells = {"3:X-x-x-X-x-x-", "3:X-x-xxX-x-x-", "3:X---x-X-x-x-", "3:X-xxx-X-x-x-"}; else t.cells = {"X-xxX-xxX-xxxxxx", "X-xxxxxxX-xxX-xx", "xxxxX-xxxxxxX-xx", "X-xxX-xxxxxxX---"};
    if (l == 'i') { if (s.bar >= 4) { t.v = .8f; s.sing(CLead, t); } }
    else {
        const size_t from = s.o.notes.size();
        s.sing(CLead, t);
        const std::vector<NoteOut> tune(s.o.notes.begin() + (long)from, s.o.notes.end());
        if (!bare || s.turn) for (auto& n : tune) {                             // the others, each a little apart
            s.put(CCounter, n.beat, n.dur, n.key, .82f, 9);
            if (second || l == 'b') s.put(CComp2, n.beat, n.dur * .9f, n.key > 76 ? n.key - 12 : n.key, .62f, -5);
            if (l == 'b' && s.is(CArp, "banjo")) s.put(CArp, n.beat, n.dur, n.key - 12, .6f, 4);
        }
    }
}

// ---------------------------------------------------------------- folk
void folkBand(Style& s) {
    tempo(s, 100, 108, 116); feel(s, 0, 0, .34f, 4);
    s.metres = {{4, 4}, {3, 1}};
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RBass, {{"bass_flat", 2}, {"contrabass", 2}}}, {RComp, {{"gtr_steel", 1}}}, {RComp2, {{"gtr_steel", 1}, {"gtr_nylon", 1}}}, {RArp, {{"banjo", 1}, {"guitarra_pt", 1}}}, {RLead, {{"harmonica", 3}, {"violin", 2}, {"flute", 2}, {"clarinet", 1}}}, {RPad, {{"harmonium", 4}, {"cello", 1}}}});
    reply(s, {{"violin", 1}, {"voice_ooh", 1}, {"harmonica", 1}});
    charts(s, {"major I IV I V", "major I V vi IV", "major I I/3 IV I", "major I I V V", "major I IV V I", "major I vi IV V", "minor i bVII bVI bVII", "major I iii IV V", "mixolydian I bVII IV I", "mixolydian I I bVII I", "dorian i IV i bVII", "major b: IV I V vi", "major b: vi IV I V", "major b: IV IV I V", "minor b: bIII bVII iv i"});
    plan(s, {"i8 a16 b8 a16 s8 b8 a8 e4", "i4 a16 a8 b8 a8 s8 a8 b8 e4", "i8 a8 b8 a16 b8 s8 b8 e4"});
    mix(s, .2f, 1.2f, 0, 0, .56f, .6f, .2f, .04f);
    s.tape = .5f;                                  // every one of those records was cut on tape
}
void folk(Stage& s) {
    if (closing(s, Voicing::Guitar, 0)) return;
    const char l = s.l;
    const bool three = s.beats < 3.5f, full = s.peak || l == 's', light = l == 'i';
    // The thumb goes on by itself, bass and fifth, while the fingers fill every gap above it.
    const char* pick = three ? s.any({"3:r-3-2-4-3-2-", "3:r-2-3-4-3-2-"}, 1) : s.any({"r-3-f-2-r-4-f-3-", "r-32f-4-r-23f-4-", "r--4f-3-r-2-f4-3"}, 1);
    s.comp(CComp, pick, Voicing::Guitar, 5, 50, 74, light ? .72f : .8f, 0, 2.2f);
    s.comp(CComp2, three ? "3:X---..d-u-d-" : full ? "D---d-duD-d-d-du" : "D-------d---d-u-", Voicing::Guitar, 5, 45, 72, full ? .62f : light ? .3f : .44f, 10, .98f);
    if (!light) s.low(three ? "3:1-------5---|3:1-------a---" : s.any({"1-------5-------|1-------5---a---", "1-----1-5-------|1-----1-5---w---"}, 2), 30, .8f, .95f);
    if (full) s.line(CArp, three ? "3:1 5 1' 3' 1' 5 1 5 1' 3' 1' 5" : "1 5 1' 5 3 5 1' 5 1 5 1' 3' 1' 5 3 5", 64, {.onChord = true, .v = .5f, .gate = 1.4f});
    s.bed(CPad, Voicing::Open, 3, 48, 69, full ? .5f : .3f, .5f);
    if (full && !three) { s.hand(Tamb, "....5.......5...", .5f); s.kit(Kick, "6.......6.......", .6f); }
    Tune t{.cells = {"x-x-X---x-x-X---", "..x-x-x-X-----x-", "X---x-x-x-X-----", "x-x-x-x-X-------"}, .lo = 58, .hi = 81, .centre = 68, .v = .8f, .gate = .97f, .leap = 2, .five = true, .grace = .8f, .salt = 1};
    if (three) t.cells = {"3:X---x-x-X---", "3:x-x-X-------", "3:X-------x-x-"};
    if (l == 'a') s.sing(CLead, t);
    if (s.peak) { t.salt = 2; t.centre = 71; t.under = -2; t.second = CCounter; t.v = .86f; s.sing(CLead, t); }
    if (l == 's' || (light && s.bar >= 4)) { t.salt = 3; t.v = .84f; t.centre = 72; if (!three) t.cells = {"X-----x-x-x-X---", "x-xxX-----x-x-x-", "X---xxx-X-------"}; s.sing(CLead, t); }
}

// ---------------------------------------------------------------- ragtime
void ragtimeBand(Style& s) {
    tempo(s, 78, 92, 108); feel(s, 0, 0, .22f, 0);
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RBass, {{"piano_bright", 1}}}, {RComp, {{"piano_bright", 1}}}, {RLead, {{"piano_bright", 1}}}, {RArp, {{"piano_bright", 1}}}});
    s.reply.clear();
    charts(s, {"major I V7 V7 I", "major I I/3 V7 V7", "major I VI7 II7,V7 I", "major I V7/2 I,I7 IV,#ivo7", "major V7 I V7 I", "major b: IV I V7 I", "major b: vi III7 vi II7,V7", "major b: I7 IV iv,I VI7,II7", "major c: IV IV I I7", "major c: IV #ivo7 I,VI7 II7,V7"});
    plan(s, {"i4 a16 b16 a16 c16 b16 e4", "i4 a16 a16 b16 c16 c16 e4", "a16 b16 a16 c16 c16 b16 e4"});
    mix(s, .16f, .8f, 0, 0, .7f, .75f, .15f, .06f);
}
void ragtime(Stage& s) {
    if (closing(s, Voicing::Triad, 0)) return;
    const char l = s.l;
    const float v = l == 'c' ? .92f : .84f;
    if (l == 'i') {                                                            // both hands in octaves, then a full stop
        const char* call = s.any({"5 6 5 3 . 5 3 1 2 3 2 1 6, . 5, .|1 . 7, . 6, . 5, . 5 . . . . . . .", "1' . 7 1' 6 . 5 6 3 . 5 3 2 . 1 .|2 . 3 2 1 . 6, . 5, . . . . . . ."}, 1);
        for (int o : {0, -12}) s.line(o ? CBass : CLead, call, o ? 52 : 72, {.v = .92f, .gate = .8f, .own = false}); s.line(CLead, call, 84, {.v = .7f, .gate = .8f, .own = false});
        return;
    }
    // Left hand: octave, chord, octave, chord. It never syncopates.
    const bool stop = l == 'c' && s.in8 == 7;
    if (!stop) {
        s.low(s.in4 == 3 ? "1---3---5---a---" : s.any({"1---....5---....", "1---....v---...."}, 2), 41, .84f, .7f); s.low(s.in4 == 3 ? "1---3---5---a---" : s.any({"1---....5---....", "1---....v---...."}, 2), 53, .6f, .7f);
        if (s.in4 != 3) s.comp(CComp, "....T-......T-..", Voicing::Triad, 3, 53, 67, .72f, 0, .9f);
        s.comp(CComp, s.in4 == 3 ? "..T...T...T....." : "..t.....t.t.....", Voicing::Triad, 3, 55, 69, .5f, 0, .9f);
    }
    // Right hand: the tune in broken chords, tied across the beat, octaves on the accents.
    Tune t{.cells = {"xx-xxx-xxx-xX-x-", ".xxxx-xxx-xxX---", "xx-xx-xxxx-xx-x-", "x-xxx-xxx-xxX-xx"}, .lo = 64, .hi = 88, .centre = 75, .v = v, .gate = .92f, .leap = 3, .salt = 1, .land = 0};
    if (l == 'b') { t.salt = 2; t.centre = 79; t.cells = {".xx-xx-xX---xxx-", "xx-xx-xxX-x-x-x-", "x-xx-xx-X-xxX---"}; }
    if (l == 'c') { t.salt = 3; t.centre = 73; t.cells = {"X-x-xx-xX---x-x-", "xx-xX-----xx-xX-", "x-X---x-xx-xX---"}; }
    const size_t from = s.o.notes.size();
    s.sing(CLead, t);
    const std::vector<NoteOut> tune(s.o.notes.begin() + (long)from, s.o.notes.end());
    for (auto& n : tune) if (n.dur > .3f || l == 'c') s.put(CLead, n.beat, n.dur, n.key - 12, .66f, 2); else if ((int)(n.beat * 4) % 3 == 0) s.put(CArp, n.beat, n.dur, (float)nearestInMask((int)n.key - 5, s.chord(n.beat).mask()), .55f, 2);
}

// ---------------------------------------------------------------- dixieland
void dixielandBand(Style& s) {
    tempo(s, 118, 146, 184); feel(s, .63f, 0, .32f, 0);
    drumkit(s, {{"kit_jazz", 1}});
    cast(s, {{RBass, {{"tuba", 2}, {"bass_upright", 1}}}, {RComp, {{"banjo", 4}, {"gtr_jazz", 1}}}, {RComp2, {{"piano_bright", 3}, {"piano", 1}}}, {RArp, {{"clarinet", 1}}}, {RLead, {{"trumpet", 1}}}, {RPad, {{"trombone", 1}}}, {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"trombone", 1}});
    charts(s, {"major I I7 IV #ivo7", "major I I VI7 VI7 II7 V7 I V7", "major I #io7 II7 V7", "major I IV I V7", "minor i i V7 i", "major I VI7 II7 V7", "major I I V7 V7", "major I III7 VI7 II7,V7", "major V7 V7 I I", "major I7 I7 IV IV", "major b: IV #ivo7 I,VI7 II7,V7", "major b: II7 V7 I VI7", "major b: I V7 I I7", "minor c: i i V7 i"});
    plan(s, {"i4 b16 a16 s16 s16 b16 b16 o4", "i4 b16 a8 b8 s16 s16 b16 o4", "i4 a16 b16 s16 a8 s16 b16 o4"});
    mix(s, .22f, .9f, 0, 0, .52f, .5f, .2f, .2f);
    seats(s, {{CArp, 8}, {CPad, 9}, {CComp, -7}, {CComp2, 2}, {CStab, 3}, {CSnare, -3}});
    s.overheads = 700; s.old = .5f;
}
void dixieland(Stage& s) {
    if (closing(s, Voicing::Triad, Splash)) return;
    const char l = s.l;
    const bool solo = l == 's', all = s.peak || l == 'o' || l == 'a', stops = solo && s.in8 < 2 && s.turn % 2;
    if (l == 'i' && s.bar < 2) { s.kit(Snare, "9..77.7.9.77979.", .9f); s.kit(Kick, "9.......9.......", .9f); s.line(CLead, "5 . . . 5 . 6 . 5 . 3 . 5 . . .|1' . . . 7 . 6 . 5 . 6 . 7 . . .", 69, {.v = .95f, .gate = .85f}); return; }
    // A march that learned to swing: press rolls, a woodblock, the cymbal choked on four.
    if (!stops) { s.kit(Kick, "8.......8.......", .9f); s.kit(Snare, s.any({"4..38..34..38.55", "5.448..45.448.5.", "4.4.8.544.4.8.4.", "8.548.548.548.45"}, 1), .82f); if (solo) { s.kit(Ride, "7...7.5.7...7.5.", .7f); s.hand(WoodH, "6..5..6...6.5...", .6f); } else { s.kit(Hat, "4...7...4...7...", .8f); if (s.in2()) s.kit(Splash, "............8...", .75f); } } else s.kit(Kick, "9...............", 1);
    if (s.last) { clear(s, CSnare, 2); s.kit(Snare, "........77787879", .9f); }
    // Some bands walk in four, some have no piano, and in some the clarinet tells the story before the trumpet does.
    const bool four = s.pick(3, 8) == 0, keys = s.pick(4, 5) > 0, reed = l == 'a' && s.pick(3, 7) == 0;
    if (!stops) { s.low(four ? s.any({"1---3---5---6---|5---3---2---a---", "1---5---3---5---|1---3---5---a---"}, 9) : s.in4 == 3 ? "1---3---5---a---" : "1-----..5-----..", 34, .96f, .85f); s.comp(CComp, s.each({"T-..T-..T-..T-..", "T-..T-t.T-..T-t.", "T-..T-..T-..Tttt", "t-..T-..t-..T-.."}, 6), Voicing::Guitar, 4, 55, 76, .86f, 8, .95f); if (keys) s.comp(CComp2, s.each({"....T.......T...", "....T.......T.t.", "..t.T.....t.T..."}, 3), Voicing::Triad, 4, 55, 74, .62f); } else { s.low("1---............", 34, .98f); s.comp(CComp, "T---............", Voicing::Guitar, 4, 55, 76, .9f, 8); }
    // Everybody at once: the trumpet has the tune, the clarinet dances around it, the trombone slides between.
    Tune t{.cells = {"X---x-x-X---x-..", "x-x-X---x-x-X---", "..x-x-x-X-----x-", "X-----x-x-X-x-..", "x-X-x-X-X-------"}, .lo = 58, .hi = 79, .centre = 67, .v = .92f, .gate = .9f, .leap = 2, .grace = .5f, .salt = l == 'b' ? 2 : 1};
    if (all || l == 'i') {
        if (reed) { t.lo = 64; t.hi = 88; t.centre = 75; t.v = .86f; }
        s.sing(reed ? CArp : CLead, t);
        if (!reed)        s.sing(CArp, {.cells = {"x-xxx-xxx-xxX-x-", "xxxxxxxxX-..x-xx", "..xxxxx-xxxxX---", "X-xxxxxxx-x-x-x-"}, .lo = 70, .hi = 92, .centre = 79, .v = .7f, .gate = .88f, .bars = 2, .leap = 3, .grace = .4f, .salt = 11 + s.bar / 4});
        s.sing(CPad, {.cells = {"X-----..x-x-X---", "..x-X-----x-X---", "X-------....x-X-"}, .lo = 44, .hi = 65, .centre = 55, .v = .74f, .gate = .95f, .bars = 2, .leap = 3, .grace = 1.f, .salt = 21 + s.bar / 8});
    }
    if (solo) {
        const int who = (s.turn + s.bar / 8) % 3; Tune q = t; q.salt = 31 + s.bar / 4 + 4 * s.turn; q.leap = 3; q.v = .92f; q.grace = .8f; q.cells = {"x-xxx-xxX---x-x-", "xxxxx-x-X-..xxx-", "..x-xxx-x-x-X---", "X-----x-xxxxX-x-"};
        if (who == 0) { q.lo = 60; q.hi = 90; q.centre = 76; s.sing(CArp, q); } else if (who == 1) { q.lo = 46; q.hi = 69; q.centre = 58; q.cells = {"X---x-x-X-----..", "..X---x-x-X---x-", "x-x-X-------x-x-"}; s.sing(CPad, q); } else s.sing(CLead, q);
        if (who != 2 && s.in4 == 3) s.comp(CStab, "..........T.T...", Voicing::Triad, 3, 58, 77, .6f);
    }
}

// ---------------------------------------------------------------- cumbia
void cumbiaBand(Style& s) {
    tempo(s, 86, 95, 106); feel(s, 0, 0, .24f, 2);
    drumkit(s, {{"dembow", 2}, {"808", 1}});
    cast(s, {{RBass, {{"bass_finger", 1}, {"bass_moog", 1}}}, {RComp, {{"gtr_clean", 1}, {"piano_bright", 1}}}, {RComp2, {{"organ", 1}, {"piano", 1}}}, {RArp, {{"acordeon", 2}, {"gtr_clean", 1}}}, {RLead, {{"acordeon", 4}, {"clarinets", 1}, {"trumpets", 1}}}, {RPad, {{"strings_synth", 1}, {"organ_soft", 1}}}, {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"trumpets", 1}, {"clarinets", 1}});
    charts(s, {"minor i i V7 V7", "harmonic i V7 V7 i", "minor i bVII bVI V7", "minor i iv V7 i", "minor i bIII bVII i", "major I I V7 V7", "major I IV V7 I", "minor b: bVI bIII bVII i", "minor b: iv i V7 i", "major b: IV I V7 I"});
    plan(s, {"i8 a16 b16 s8 a8 b16 s8 b16 o8", "i8 b8 a16 b16 s16 k8 b16 o8", "i8 a8 b8 a8 b16 s8 k8 b16 o8"});
    mix(s, .2f, 1.1f, .05f, 0, .62f, .75f, .4f, .14f);
}
void cumbia(Stage& s) {
    if (closing(s, Voicing::Triad, 0)) return;
    const char l = s.l;
    const bool bare = l == 'k', full = s.peak || l == 's' || l == 'o', open = l == 'i' && s.bar < 2;
    // The güira never rests: long, short, short. The drum answers it on the second half of every beat.
    s.hand(Cabasa, "9---6.7.9---6.7.9---6.7.9---6.7.", 1.1f);
    if (!open) { s.hand(Conga, s.any({"......9.......9.", "......9.......9.|......9.....6.99", "......9......69."}, 2), 1.f); s.hand(Tumba, s.any({"................", "............7...|..........7.7..."}, 3), .8f); if (full) s.hand(Cowbell, "8...8...8...8...", .5f); s.kit(Kick, s.any({"9...8...9...8...", "9...8...9...8..7"}, 1), 1); s.kit(Rim, "....7.......7...", .6f); }
    if (s.last && !open) { s.kit(High, "..........77.77.", .85f); s.kit(Low, "..............78", .85f); }
    if (s.bar % 8 == 0 && full) s.hit(Crash, 0, .6f);
    if (!open) s.low(s.any({"1-------3---5---|1-------5---a---", "1-------5---8---|1-------5---3---", "1-------5---5---|1-------3---a---"}, 4), 31, .98f, .9f);
    // Chords on every off-beat, like an accordionist's left hand.
    s.comp(CComp, bare ? "..T-..T-..T-..T-" : "..T-..Tt..T-..Tt", Voicing::Triad, 4, 57, 76, .78f, 4, .95f); s.comp(CComp2, "..t-..t-..t-..t-", Voicing::Triad, 3, 60, 77, .52f, 0, .95f);
    s.bed(CPad, Voicing::Open, 3, 55, 76, full ? .5f : .34f, .2f);
    const std::string riff = s.riff({"x.x.x.xxx.x.X---", "x.xxx.x.x.xxX---", "..x.x.x.xxx.X-..", "xxx.x.x.x.x.X---"}, "3 4 5 6 1' 2' 3'", 5);
    if (l == 'i' || l == 's' || l == 'o') s.line(CLead, riff, 65, {.v = .92f, .gate = .85f, .under = -2, .second = CLead});
    if (l == 'a' && s.in4 == 3) s.line(CArp, s.each({". . . . . . . . 5' 4' 3' 2' 1' 7 6 5", ". . 3' . 3' . 2' . 1' . 2' 1' 7 . . .", ". . . . 1' 2' 3' . 1' 2' 3' . 5' . 3' ."}, 6), 65, {.v = .8f, .gate = .82f, .under = -2, .second = CArp});
    Tune t{.cells = {"x-x-X---x-x-X---", "..x-x-x-X---x-..", "X-x-x-x-X-------", "x-X---x-x-X-...."}, .lo = 60, .hi = 82, .centre = 69, .v = .86f, .gate = .93f, .leap = 2, .grace = .5f, .salt = 1};
    if (l == 'a' || bare) s.sing(CLead, t);
    if (s.peak) { t.salt = 2; t.centre = 73; t.under = -2; t.second = CCounter; t.v = .94f; s.sing(CLead, t); if (s.in2()) s.comp(CStab, "..........T.T...", Voicing::Triad, 4, 58, 77, .8f); }
}

#define SCENES_ROOTS {"reggae", reggaeBand, reggae}, {"dub", dubBand, dub}, {"motown", motownBand, motown}, {"soul", soulBand, soul}, {"blues", bluesBand, blues}, \
    {"funk", funkBand, funk}, {"disco", discoBand, disco}, {"gospel", gospelBand, gospel}, {"bluegrass", bluegrassBand, bluegrass}, {"irishfolk", irishBand, irishfolk}, \
    {"folk", folkBand, folk}, {"ragtime", ragtimeBand, ragtime}, {"dixieland", dixielandBand, dixieland}, {"cumbia", cumbiaBand, cumbia},
