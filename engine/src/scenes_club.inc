// Clubs, bedrooms and the street: machines in front, harmony as a sample.

// ---------------------------------------------------------------- big room
void bigroomBand(Style& s) {
    loop(s);
    tempo(s, 126, 129, 138); feel(s, 0, 0, .04f, 0);
    drumkit(s, {{"warehouse", 2}, {"trance", 1}, {"909", 1}});
    cast(s, {{RBass, {{"bass_dirt", 2}, {"bass_saw", 1}}},
             {RComp, {{"piano_bright", 1}, {"saw_wall", 2}}},
             {RComp2, {{"saw_wall", 1}}},
             {RArp, {{"saw_pluck", 1}, {"arp_saw", 1}}},
             {RPad, {{"pad_saw", 1}, {"strings_synth", 1}}},
             {RLead, {{"lead_room", 1}}},
             {RStab, {{"synth_stab", 1}, {"brass_synth", 1}}}});
    reply(s, {{"lead_super", 1}});
    charts(s, {"minor k: i bVI bIII bVII", "minor k: bVI bVII i v", "harmonic k: i bVI iv V", "phrygian i i i i", "minor i i i i", "minor i i bVI bVII"});
    plan(s, {"i16 k16 u8 d16 k8 a8 u8 d16 o8", "i8 k8 u4 d16 a8 k16 u8 d16 o8", "i8 a8 k8 u8 d16 k8 u4 d24 o8"});
    mix(s, .28f, 1.7f, .18f, .5f, .74f, 1.f, .7f, .5f);
    s.rise = .9f; s.crash = .8f; s.kind = LeadKind::Riff;
}
void bigroom(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, brk = l == 'k', build = l == 'u', groove = l == 'a' || l == 'i' || l == 'o';
    if (drop || groove) {
        s.kit(Kick, s.in8 == 7 ? "9...9...9..9.99." : "9...9...9...9...");
        if (l != 'i' || s.bar >= 4) s.kit(Clap, "....9.......9...", .95f);
        if (l != 'i' || s.bar >= 8 || drop) s.kit(Open, "..8...8...8...8.", drop ? .75f : .9f);
        if (groove || s.bar >= 8) { s.kit(Hat, "5.565.565.565.56", .7f); s.hand(Tumba, "......6..6......|......6..6....66", .7f); }
        if (s.bar == 0) s.hit(Crash, 0, .9f);
        if (s.in8 == 7) { s.hit(Snare, 3.25f, .8f); s.hit(Snare, 3.5f, .85f); s.hit(Snare, 3.75f, .95f); }
    }
    // The drop is a kick with a pitched tail and one hollow lead. No chords at all.
    const char* hook = s.any({"1 . . 1 . . 1 . . 1 . 1 . 3 . .|1 . . 1 . . 1 . . 1 . 1 . 2 . .|1 . . 1 . . 1 . . 1 . 1 . 3 . 5|1 . . 1 . . b2 . . b2 . b2 . 1 . .",
                              "5 . 5 . . 5 . . 4 . 3 . . 1 . .|5 . 5 . . 5 . . 6 . 5 . . 3 . .|5 . 5 . . 5 . . 4 . 3 . . 1 . .|1 . 1 . . 1 . . 2 . 2 . 3 . 2 .",
                              ". . 1 1 . 1 . 1 . . 1 1 . 1 3 .|. . 1 1 . 1 . 1 . . 7, 7, . 7, 1 .|. . 1 1 . 1 . 1 . . 1 1 . 1 5 .|. . 3 3 . 3 . 2 . . 2 2 . 1 . .",
                              "1 . 1 1' . . 1 . 1 1' . . 1 . 7 .|1 . 1 1' . . 1 . 1 5 . . 3 . 2 .|1 . 1 1' . . 1 . 1 1' . . 1 . 7 .|b2 . b2 b2' . . 1 . 1 5 . . . . . ."}, 1);
    if (drop) {
        s.line(CLead, hook, 62, {.v = .96f, .gate = .7f});
        if (s.bar >= 8) s.line(CCounter, hook, 74, {.v = .8f, .gate = .7f});
        s.low(s.in8 == 7 ? "1.1.1.1.1.1....." : "1.1.1.1.1.1.1.1.|1.1.1.1.1.1.1.b.", 28, .82f, .5f);
        if (s.bar >= 8) s.comp(CStab, "..T...T...T...T.", Voicing::Octaves, 2, 55, 72, .55f);
        if (s.in8 == 7) s.stop(3, {CKick, CSnare});
    } else if (groove) {
        s.low("..1...1...1...1.|..1...1...1.1.1.", 28, .84f, .7f);
        if (l == 'a') { s.line(CLead, hook, 62, {.v = .6f, .gate = .5f}); s.cut(CLead, .2f + .5f * s.x(), .25f + .55f * s.x()); }
        if (l == 'i' && s.bar >= s.bars / 2) s.comp(CStab, "...T..T...T.....", Voicing::Octaves, 1, 57, 70, .6f);
    }
    // The break is an anthem: piano or strings first, then the wall of saws with the tune.
    if (brk) {
        const bool wall = s.bar >= s.bars / 2;
        s.comp(CComp, wall ? "X-----x---x-X---" : "X-------x-------", Voicing::Open, 4, 52, 77, .7f, 3);
        s.bed(CPad, Voicing::Open, 4, 52, 79, .5f, .4f);
        if (wall) s.low("1---------------", 28, .8f, .98f);
        s.sing(CLead, {.cells = {"X---x---x-X-----", "x-X---x-x---X---", "X-----x-X---x-x-"}, .lo = 62, .hi = 86, .centre = wall ? 74 : 67, .v = .86f, .gate = .9f, .leap = 3, .salt = 1});
        if (wall) s.line(CArp, "1 5 1' 5 3' 5 1' 5 1 5 1' 5 5' 5 3' 5", 64, {.onChord = true, .v = .5f, .gate = .5f});
        s.kit(Clap, wall ? "....6.......6..." : "................", .7f);
    }
    if (build) {
        const float x = s.x();
        s.kit(Snare, s.last ? "8.8.8.8.99999999" : x > .7f ? "8.8.8.8.8.8.8.8." : x > .35f ? "8...8...8...8..." : "8.......8.......", .7f + .3f * x);
        s.kit(Kick, s.last ? "................" : x > .7f ? "8.8.8.8.8.8.8.8." : "8...8...8...8...", .7f);
        s.line(CLead, x > .7f ? "1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1" : "1 . 1 . 1 . 1 . 1 . 1 . 1 . 1 .", 62 + (int)(12 * x), {.v = .8f, .gate = .5f});
        s.cut(CLead, .25f + .7f * x, .3f + .7f * x); s.bed(CPad, Voicing::Open, 3, 55, 79, .55f, .9f);
        if (s.last) s.stop(3);
    }
}

// ---------------------------------------------------------------- electro swing
void electroswingBand(Style& s) {
    loop(s);
    tempo(s, 118, 124, 128); feel(s, .62f, 0, .14f, 0);
    drumkit(s, {{"909", 2}, {"deep", 1}, {"garage", 1}});
    cast(s, {{RBass, {{"bass_upright", 3}, {"bass_moog", 2}}},
             {RComp, {{"piano_bright", 2}, {"banjo", 1}, {"gtr_nylon", 1}}},
             {RComp2, {{"gtr_nylon", 1}, {"banjo", 1}}},
             {RArp, {{"clarinet", 2}, {"piano_bright", 1}}},
             {RLead, {{"trumpet_mute", 2}, {"clarinet", 2}, {"sax_alto", 1}, {"violin", 1}}},
             {RStab, {{"brass_stab", 2}, {"brass", 1}}}});
    reply(s, {{"clarinet", 1}, {"sax_tenor", 1}});
    charts(s, {"minor i i iv V7", "harmonic i iv i V7", "minor i bVI7 V7 i", "harmonic i V7 V7 i", "minor i7 i7 iv7 V7", "major I6 VI7 ii7 V7"});
    plan(s, {"i8 a8 u4 d16 a8 s8 k8 u4 d16 o8", "i4 d8 a16 u4 d16 k8 s8 u4 d16 o4", "i8 a16 u4 d8 s16 k4 u4 d16 o8"});
    mix(s, .16f, .8f, .1f, .38f, .7f, .85f, .6f, .35f);
    s.vinyl = .5f; s.rise = .5f; s.kind = LeadKind::Riff; s.loop = 1;
}
void electroswing(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, old = l == 'k', build = l == 'u', open = l == 'i' && s.bar < s.bars / 2;
    // Two bands: the old record on its own, then the same record cut up over a club kit.
    if (!old && !build) {
        if (!open) s.kit(Kick, "9...9...9...9...");
        s.kit(Clap, "....8.......8...|....8.......8.5.", .95f); s.kit(Snare, drop ? "....6.......6.4." : "................", .7f);
        s.kit(drop ? Open : Hat, "..7...7...7...7.", .85f); s.kit(Hat, "5...5.6.5...5.6.", .6f);
        if (drop && s.bar == 0) s.hit(Crash, 0, .8f);
    } else if (old) { s.kit(Hat, "7...7.5.7...7.5.", .7f); s.kit(Rim, "....6.......6...", .8f); s.hand(WoodH, "......5.......5.", .5f); }
    if (s.last && !build) s.kit(Snare, "........6.6.7.8.", .9f);
    if (!open && !build) s.low(old ? "1...5...1...5...|1...5...3...a..." : drop ? "1.x.1.8.1.x.5.a.|1.x.1.8.3.5.a..." : "1...5...8...5...|1...3...5...a...", 29, .92f, .6f);
    // Stride: the left hand is in the bass, the right hand and the guitar clip the off-beats.
    s.comp(CComp, old ? "....T.......T...|....T.......T.t." : s.any({"..T...T...T...T.", "....T.t.....T.t.", "T.....T.....T..."}, 1), Voicing::Triad, 4, 57, 77, .72f);
    if (drop || l == 'a') s.comp(CComp2, "T...T.t.T...T.t.", Voicing::Triad, 4, 53, 72, .58f, 5);
    // One horn riff, sampled: it stutters, stops and starts over.
    const char* riff = s.any({"1' . 1' . 7 . 1' . 5 . . . 3 . 5 .|1' . 1' . 7 . 6 . 5 . . . . . . .", "5 . 6 . 5 . 3 . . . 5 . 6 . 1' .|5 . 6 . 5 . 3 . 1 . . . . . . .",
                              "3 . . . 3 . 4 . 5 . . . 5 . 6 .|5 . . . 4 . 3 . 1 . . . . . . .", ". . 5 . 1' . 3' . . . 2' . 1' . . .|. . 5 . 1' . 3' . 2' . 1' . 7 . 5 ."}, 2);
    if (drop && s.in8 < 6) { s.line(CLead, s.in8 == 5 ? "1' . . . 1' . . . 1' . 1' . 1' 1' 1' 1'" : riff, 67, {.v = .92f, .gate = .7f, .under = -2, .second = CCounter}); }
    if (l == 'i') { s.line(CLead, riff, 67, {.v = .8f, .gate = .7f}); s.cut(CLead, .4f, .5f); }
    if (drop) s.comp(CStab, s.any({"................|................|................|T.....T...T.....", "T...............|..........T.....|T...............|....T...T...T..."}, 3), Voicing::Triad, 4, 60, 79, .88f);
    Tune t{.cells = {"x.x.x-X...x.x-..", "..x.x-x.X---x...", "X-..x.x.x-..X-.."}, .lo = 60, .hi = 81, .centre = 69, .v = .84f, .gate = .8f, .leap = 3, .grace = .5f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (old || (drop && s.in8 >= 6)) { t.salt = 2; s.sing(CArp, t); }
    if (l == 's') { t.salt = 3; t.cells = {"xxx.xxx.X-..xxx.", "x.xxx.xxx.x.X-..", "X-..xxx.xxx.X---"}; s.sing(CLead, t); }
    if (build) { s.kit(Snare, s.last ? "7.7.7.7.7.7.8.9." : "6...6...6...6.6.", .85f); s.line(CLead, "1' . 1' . 7 . 1' . 1' . 1' . 7 . 1' .", 67, {.v = .8f, .gate = .6f}); s.cut(CLead, .3f + .5f * s.x(), .4f + .6f * s.x()); if (s.last) s.stop(3); }
    if (s.last && l == 'a') s.stop(2, {CSnare, CLead});
}

// ---------------------------------------------------------------- future bass
void futurebassBand(Style& s) {
    loop(s);
    tempo(s, 138, 148, 158); feel(s, 0, 0, .06f, 0);
    drumkit(s, {{"trap", 3}, {"dub", 1}});
    cast(s, {{RBass, {{"bass_808", 1}, {"bass_dirt", 1}, {"bass_reese", 1}}},
             {RComp, {{"saw_wall", 3}, {"supersaw", 1}}},
             {RComp2, {{"piano_soft", 1}, {"fm_piano", 1}}},
             {RArp, {{"saw_pluck", 1}, {"fm_bell", 1}, {"pluck_soft", 1}}},
             {RPad, {{"pad_glass", 1}, {"pad_saw", 1}}},
             {RLead, {{"vocal_cut", 3}, {"lead_super", 1}, {"lead_whistle", 1}}},
             {RStab, {{"synth_stab", 1}}}});
    reply(s, {{"voice_ooh", 1}});
    charts(s, {"major IVmaj9 V iii7 vi7", "minor bVImaj7 bVII i7 v7", "major IVmaj9 iii7 vi9 I", "minor bVImaj9 i9 bVII v7", "dorian i9 IV9 bVImaj7 bVII", "major d: IVmaj9 V vi7 iii7"});
    plan(s, {"i8 a16 u8 d16 a8 k8 u8 d16 o8", "i8 k8 u8 d16 a16 u8 d16 o8", "i4 a16 p8 d16 k8 a8 u8 d24 o4"});
    mix(s, .34f, 1.8f, .2f, .5f, .7f, 1.f, .65f, .35f);
    s.rise = .8f; s.crash = .7f;
}
void futurebass(Stage& s) {
    if (!s.peak) s.wobble(0, CComp, 0, 0);
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, build = l == 'u' || l == 'p', soft = l == 'k' || l == 'i', verse = l == 'a';
    if (drop) {
        s.kit(Kick, s.any({"9.....9....9....|9.....9...9.....", "9..9......9.....|9..9......9..9..", "9.........9..9..|9.....9...9..9.."}, 1));
        s.kit(Snare, "........9.......|........9......6"); s.kit(Clap, "........8.......", .85f);
        s.kit(Hat, s.any({"..7...7...7.7777|..7...7...7.7.7.", "7.557.5.7.557.77|7.557.5.7.5.7777"}, 2), .8f);
        if (s.in4 == 3) s.steps("6789", 0, [&](char k, float at, float) { s.put(CHats, 3 + at / 4 * .5f, .1f, Hat, Stage::force(k)); });
        if (s.bar == 0 || s.bar == 8) s.hit(Crash, 0, .85f);
        if (s.in8 == 7) { clear(s, CKick, 2.5f); tumble(s, 3, {Snare, High, Low, Floor}, .9f); }
    } else if (verse) {
        s.kit(Kick, "9.........7.....|9......7..7....."); s.kit(Rim, "........8.......", .9f); s.kit(Hat, s.bar >= 8 ? "7.5.7.557.5.7.5." : "..5...5...5...5.", .7f);
    } else if (build) {
        s.kit(Snare, s.last ? "8.8.8.8.99999999" : s.x() > .5f ? "7...7...7...7..." : "7.......7.......", .6f + .4f * s.x());
        s.kit(Hat, "5.5.5.5.5.5.5.5.", .6f);
    }
    // The chord stack is the drop: struck off the beat, breathing with a filter that wobbles in changing note values.
    if (drop) {
        s.comp(CComp, s.each({"X--X--X-..X-X---|X--X--X-..X-X-X-", "X-----X--X--X---|X-----X--X..X-X-", "..X--X--X---X-X-|X--X--X-X-------"}, 3), Voicing::Open, 5, 50, 81, .86f, 0, .92f);
        const float rate[] = {.5f, .333f, .25f, .667f};
        s.wobble(0, CComp, rate[(s.bar + s.pick(4, 4)) % 4], .62f); s.wobble(2, CComp, rate[(s.bar + 1 + s.pick(4, 4)) % 4], .7f);
        s.low(s.any({"1-----1-..1-1---|1-----1-..5-a---", "1--1----1---h---|1--1----1-5-a---"}, 5), 26, .94f, .94f, s.in4 == 3 ? 7 : 0);
    }
    if (verse && s.bar >= 8) s.low("1---------------", 28, .84f, .95f);
    if (verse || soft) s.comp(CComp2, s.any({"X-----x---x-----", "X---..x-..x-x---"}, 6), Voicing::Open, 4, 52, 76, .66f, 6);
    if (soft || build) s.bed(CPad, Voicing::Open, 4, 55, 81, .5f, build ? .9f : .2f);
    if (build) { s.comp(CComp, "X-------X-------", Voicing::Open, 4, 52, 79, .6f); s.cut(CComp, .15f + .6f * s.x(), .2f + .7f * s.x()); }
    s.line(CArp, s.pick(2, 9) ? s.riff({"x.x.x.x.x.x.x.x.", "xxx.xxx.xxxx.xx.", "x..x..x.x..x.x.."}, "5 1' 2' 3' 5'", 7) : s.any({"1' . 5 . 3' . 5 . 1' . 5' . 3' . 5 .", "5 1' 3' . 5 1' 3' . 5 1' 3' 5' . 3' 1' ."}, 7), 69, {.onChord = true, .v = drop ? .5f : .56f, .gate = .5f});
    // A voice in shreds: tiny notes, repeated and pitched.
    Tune t{.cells = {"x.xx..x.X-..x.x.", "..x.xx.xX---..x.", "xx..x.x.xx..X---", "X-.x.x..x.xxX-.."}, .lo = 60, .hi = 81, .centre = 71, .v = .88f, .gate = .7f, .leap = 3, .five = true, .grace = .4f, .salt = 1};
    if (drop) { s.sing(CLead, t); if (s.bar >= 8) { t.second = CCounter; } }
    else if (verse && s.in4 < 3) { t.salt = 2; t.v = .76f; t.gate = .9f; t.centre = 67; t.cells = {"..x-x-x-X-----x-", "x-x-X-----..x-x-"}; s.sing(CLead, t); }
    else if (build) s.line(CLead, s.last ? "1' 1' 1' 1' 1' 1' 1' 1' . . . . . . . ." : "1' . 1' . . . 1' . 1' . 1' . . . 1' .", 67, {.v = .74f, .gate = .5f});
    if (build && s.last) s.stop(3);
    if (drop && s.in8 == 3) s.stop(3, {CLead, CHats});
}

// ---------------------------------------------------------------- liquid funk
void liquidfunkBand(Style& s) {
    loop(s);
    tempo(s, 169, 174, 177); feel(s, 0, 0, .1f, 0);
    drumkit(s, {{"roller", 2}, {"breaks", 2}});
    cast(s, {{RBass, {{"bass_reese", 2}, {"bass_sub", 1}, {"bass_roller", 1}}},
             {RComp, {{"rhodes", 1}, {"piano", 2}, {"fm_piano", 1}}},
             {RComp2, {{"gtr_echo", 1}, {"pluck_soft", 1}}},
             {RArp, {{"pluck_soft", 1}, {"fm_bell", 1}}},
             {RPad, {{"pad_warm", 1}, {"strings_synth", 2}}},
             {RLead, {{"sax_tenor", 1}, {"vocal_cut", 2}, {"flute", 1}, {"lead_soft", 1}}},
             {RStab, {{"synth_stab", 1}, {"strings", 1}}}});
    reply(s, {{"voice_ooh", 1}});
    charts(s, {"minor i9 bVImaj7 bIIImaj7 bVII", "minor i7 v7 bVImaj7 iv7", "dorian i9 i9 IV9 IV9", "minor bVImaj7 bVII i9 i9", "major IVmaj7 iii7 vi7 V", "minor iv9 v7 i9 i9", "minor i9 bIIImaj7 bVImaj7 v7", "dorian i9 bVII IV9 i9"});
    plan(s, {"i16 k8 u8 d32 k16 u8 d32 o16", "i16 a16 u8 d32 k16 s16 d32 o8", "i8 k8 u8 d32 a16 k16 u4 d32 o16"});
    mix(s, .3f, 1.7f, .22f, .2f, .62f, .9f, .6f, .25f);
    s.rise = .4f; s.crash = .6f;
}
void liquidfunk(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, bare = l == 'k', build = l == 'u', open = l == 'i' && s.bar < s.bars / 2, solo = l == 's';
    // The break changes every eight bars: two-step, rolling ghosts, then ride on top.
    const int turn = (s.bar / 8) % 4;
    if (drop || solo || (l == 'a') || (l == 'i' && !open) || l == 'o') {
        s.kit(Kick, turn == 1 ? "9.....9...9.....|9.........9..7.." : "9.........9.....|9.......7.9.....");
        s.kit(Snare, drop && turn != 0 ? "....9..3.3..9..3|....9..3.4..9.43" : "....9.......9...|....9.......9..3");
        s.kit(Hat, turn == 2 ? "7.7.7.7.7.7.7.7." : "7.547.547.547.54", .8f);
        if (drop && turn >= 2) s.kit(Ride, "7...7...7...7...", .75f);
        if (drop) s.hand(Shaker, "5354535453545354", .7f);
        if (s.in8 == 7) { clear(s, CSnare, 2); s.kit(Snare, "........6.79.7.9"); s.kit(Kick, "...........8..8."); }
        if (s.bar % 16 == 0) s.hit(Crash, 0, .8f);
    } else if (open || bare) { s.kit(Hat, "..5...5...5...5.", .7f); if (bare && s.bar >= s.bars / 2) s.kit(Rim, "....6.......6...", .8f); }
    // The low end moves in long notes, then in quick turns at the end of the phrase.
    if (drop || solo) s.low(s.any({"1-------..1-h---|1-------..5---a-", "1--1------3-5---|1--1------1-h-w-", "1-----8-7---5---|1-----h-1-----a-"}, 1), 28, .92f, .92f, s.in4 == 3 ? -5 : 0);
    else if (l == 'a') s.low("1---------------", 28, .82f, .96f);
    s.comp(CComp, s.each({"X-----..x---....|..x-----x---....", "..X--x----x-....|X--x------..x---", "X---------..x---|......X---..x---", "X--x--x-..x-....|..X-----..x-x---", "....X---x-..x---|..x---X-....x-.."}, 2), Voicing::Rootless, 4, 53, 77, drop ? .6f : .7f, 5);
    if (bare || build || l == 'i' || (drop && turn >= 2)) s.bed(CPad, Voicing::Open, 4, 53, 79, drop ? .4f : .56f, .3f);
    if (drop && turn % 2) s.comp(CComp2, "..T.....T.......|......T.....T...", Voicing::Triad, 3, 62, 81, .55f);
    if (bare || l == 'i' || (drop && turn == 3)) s.line(CArp, s.pick(2, 4) ? s.riff({"x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.", "..x.x..x..x.x..x"}, "5, 1 3 5 7 1' 3'", 4) : "5 . 1' . 3' . 5' . 3' . 1' . 7 . 5 .|1' . 5 . 7 . 1' . 3' . 5 . 1' . 7 .", 69, {.onChord = true, .v = .5f, .gate = .7f});
    Tune t{.cells = {"X-----x-x-X-----", "..x-x-X-------x-", "x-X-------x-x-..", "X---------......"}, .lo = 57, .hi = 80, .centre = 68, .v = .8f, .gate = .95f, .leap = 3, .five = true, .grace = .6f, .salt = 1};
    if (bare || (drop && turn % 2 == 0 && s.in8 < 6)) s.sing(CLead, t);
    if (solo) { t.salt = 3; t.cells = {"x-xxx-X-----x-x-", "X---x-xxx-x-X---", "..x-xxx-X-------"}; s.sing(CLead, t); }
    if (build) { s.kit(Snare, s.last ? "7.7.7.7.77778888" : s.x() > .5f ? "6...6...6...6..." : "6.......6.......", .8f); s.cut(CComp, .3f + .5f * s.x(), .35f + .6f * s.x()); if (s.last) s.stop(2); }
}

// ---------------------------------------------------------------- lo-fi hip hop
void lofiBand(Style& s) {
    loop(s);
    tempo(s, 72, 80, 90); feel(s, 0, .52f, .36f, 12);
    drumkit(s, {{"lofi", 3}, {"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_upright", 2}, {"bass_flat", 1}, {"bass_moog", 1}}},
             {RComp, {{"rhodes_dark", 3}, {"piano_soft", 2}, {"gtr_jazz", 2}}},
             {RComp2, {{"gtr_jazz", 1}}},
             {RArp, {{"vibes", 1}, {"kalimba", 1}, {"piano_soft", 1}}},
             {RLead, {{"gtr_jazz", 2}, {"piano_soft", 1}, {"trumpet_mute", 1}, {"flute", 1}, {"vibes", 1}}}});
    s.reply.clear();
    charts(s, {"major ii9 V13 Imaj9 vi9", "minor i9 iv9 bVII13 bIIImaj7", "major Imaj7 vi7 ii7 V7b9", "dorian i9 IV13 i9 IV13", "minor bVImaj7 V7#9 i9 i9", "major IVmaj7 iv6 iii7 VI7alt", "minor iv9 bVII9 bIIImaj7 bVImaj7"});
    plan(s, {"i4 a8 b8 a8 b8 k4 a8 b8 o4", "i4 a8 b8 s8 a8 k4 b8 o4"});
    mix(s, .2f, 1.1f, .06f, .3f, .3f, .55f, .55f, .3f);
    s.vinyl = .85f; s.kind = LeadKind::Drift; s.tape = .8f; s.old = .3f; s.loop = .5f;
}
void lofi(Stage& s) {
    if (closing(s, Voicing::Rootless, 0)) return;
    const char l = s.l;
    const bool bare = l == 'k', open = l == 'i' && s.bar < 2, hook = s.peak;
    // An old sampler: kick early, snare late, one hat that keeps getting lost.
    if (!bare && !open) {
        s.kit(Kick, s.any({"9......4..6.....|9......4..6..4..", "9..5......7.....|9..5....4.7.....", "9.....5...6....4|9.....5...6....."}, 1), 1, -5);
        s.kit(Snare, "....9.......9...|....9..2....9...", 1, 9);
        s.kit(Hat, s.any({"6.4.6.4.6.4.6.4.|6.4.6.4.6.446.4.", "6.4.6..46.4.6...", "..6...6...6...64"}, 2), .8f, 3);
        if (s.in8 == 7) { s.hit(Kick, 3.5f, .6f); s.hit(Kick, 3.75f, .7f); }
        if (hook) s.hand(Shaker, "....5.......5...", .6f);
    }
    if (!open && !bare) s.low(s.any({"1-----..1-..5-..|1-----..1-..a-..", "1--..1----..h-w-|1--..1----5-..a-", "1---....5-1---..|1---....3-5---a-"}, 3), 29, .82f, .9f);
    // The loop of the record: two chords, a hole, and a late one.
    s.comp(CComp, s.each({"X-----..x-------", "X-------..x---x-", "..X-----x-....x-", "X--x----..x-----"}, 4), Voicing::Rootless, 4, 50, 72, bare ? .7f : .62f, 14);
    if (hook) s.comp(CComp2, "......x-......x-|..x-......x-....", Voicing::Rootless, 3, 60, 76, .42f, 8);
    Tune t{.cells = {"..x-x-..X-----..", "x-..X---....x-..", "......x-x-x-X---", "X---......x-x-.."}, .lo = 58, .hi = 80, .centre = 68, .v = .66f, .gate = .9f, .leap = 2, .five = true, .grace = .5f, .salt = 1};
    if (hook && s.in4 != 3) s.sing(CLead, t);
    if (l == 'a' && s.in8 >= 6) { t.salt = 2; s.sing(CLead, t); }
    if (l == 's' || bare) { t.salt = 3; t.five = false; t.leap = 3; t.cells = {"..x-xxx-X---x-..", "x-xxx-..X-----x-", "X---..x-xxx-x-.."}; s.sing(CLead, t); }
    if (l == 'i' || (l == 'a' && s.in4 == 3)) s.line(CArp, ". . 5 . . 1' . . 3' . . 5' . . . .", 67, {.onChord = true, .v = .44f, .gate = .9f});
}

// ---------------------------------------------------------------- phonk
void phonkBand(Style& s) {
    loop(s);
    tempo(s, 138, 153, 166); feel(s, 0, 0, .14f, 4);
    drumkit(s, {{"808", 2}, {"trap", 2}, {"lofi", 1}});
    cast(s, {{RBass, {{"bass_808", 3}, {"bass_dirt", 1}}},
             {RComp, {{"organ", 3}, {"piano", 1}, {"rhodes_dark", 1}}},
             {RArp, {{"bell_808", 1}}},
             {RPad, {{"choir", 2}, {"strings", 2}, {"pad_dark", 1}}},
             {RLead, {{"bell_808", 1}}},
             {RStab, {{"vocal_cut", 2}, {"talkbox", 1}}}});
    s.reply.clear();
    charts(s, {"minor i i i i", "phrygian i i bII i", "minor i i bVI bVII", "phrygian i bII i bvii", "harmonic i i bVI V", "minor i7 i7 iv7 i7", "minor i bVI i v"});
    plan(s, {"i8 d16 a8 u4 d16 k8 u4 d16 o8", "i4 a8 u4 d16 k8 a8 u4 d16 o4", "i8 a8 d16 k8 d16 a8 d8 o4"});
    mix(s, .16f, 1.2f, .06f, .3f, .5f, .6f, .75f, .8f);
    s.vinyl = .7f; s.kind = LeadKind::Riff; s.tape = .4f; s.old = .2f; s.loop = .8f;
}
void phonk(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, bare = l == 'k', build = l == 'u', open = l == 'i';
    // Two schools: a worn cassette from Memphis at half speed, or the drift kind with four on the floor.
    const bool drift = s.pick(3, 1) == 0;
    if (drop || l == 'a' || l == 'o') {
        if (drift) {
            s.kit(Kick, "9...9...9...9...|9...9...9..69..."); s.kit(Clap, "....9.......9..."); s.kit(Snare, "....7.......7...|....7.......7..7", .85f);
            s.kit(Hat, drop ? "7.677.677.677.67" : "7.5.7.5.7.5.7.5.", .85f);
            if (drop) { s.kit(Open, "..7...7...7...7.", .8f); s.hand(Cabasa, "5555555555555555", .4f); }
        } else {
            s.kit(Kick, s.any({"9.....9...9.....|9.9.......9...9.", "9..9......9.....|9..9....9.9.....", "9.....7.7.......|9.....7.7..7...."}, 8)); s.kit(Clap, "........9......."); s.kit(Snare, "........8.......|........8......5", .85f);
            s.kit(Hat, s.any({"7.7.7.7.7.7.7777|7.7.7.7.777.7.7.", "7.777.7.7.777.77", "7.5.7.5.7.5.7.5."}, 9), .85f); if (s.in4 == 3) s.kit(Open, "..............7.", .7f);
        }
        if (s.in8 == 7) { clear(s, CSnare, 2.5f); s.kit(Snare, "..........7.7.77"); s.kit(Clap, "..........8.8.88"); }
    } else if (open && s.bar >= s.bars / 2) s.kit(Hat, "7.5.7.5.7.5.7.5.", .6f);
    // The bass is already distorted when it leaves the machine, and it slides.
    if (drop) s.low(drift ? s.any({"1-1.1-1.1-1.h-w-|1-1.1-1.1-1.b-1-", "1--1--1-1--1--b-|1--1--1-1--1--h-", "1...1..11...1..h|1...1..11...b.1."}, 2) : s.any({"1-----1---------|1-----1---h-w---", "1---------1---5-|1-------h---1---"}, 2), 28, 1.f, .9f, -7);
    else if (l == 'a') s.low("1-------1-----h-", 28, .9f, .85f);
    // Under everything a record from the seventies, cut in two bars and played too slowly.
    const char* cut = s.any({"X-------x---X---|X-----x-X-------", "X-----X---------|X---X---....x---", "X---x---X-------|x---X-------x---", "X-------........|X---X-----x-X---"}, 7);
    if (!build) { s.comp(CComp, cut, Voicing::Rootless, 3, 48, 67, open ? .72f : drop ? .48f : .6f, 0, .95f); s.comp(CPad, cut, Voicing::Open, 3, 50, 72, .54f, 0, .95f); }
    // Cowbell melody. It is the hook, the harmony and the whole identity of the style.
    const std::string bell = s.pick(3, 5) == 0 ? s.riff({"x.xx.x.x.x.x.xx.", "xx.x.xx.x.x.x.x.", "x..x..x.x..x.x.x", "x.x.xx.xx.x.xx.x"}, "1 2 3 4 5 7 1'", 3) : s.any({"1 . 1 1 . 1 . 3 . 1 . 5 . 4 3 .|1 . 1 1 . 1 . 3 . 2 . 1 . 7, . .", "5 . 5 3 . 5 . 6 . 5 . 3 . 2 . 1|5 . 5 3 . 5 . 6 . 7 . 6 . 5 . 3",
                              "1' . 1' . 7 1' . 5 . 5 . 6 5 . 3 .|1' . 1' . 7 1' . 5 . 4 . 3 1 . . .", "3 3 . 3 . 2 . 1 . 1 3 . 2 . 1 .|3 3 . 3 . 2 . 1 . 1 7, . 1 . . .",
                              "1 1' . 1 1' . 7 . 1 6 . 1 5 . 4 .|1 1' . 1 1' . 7 . 1 5 . 1 3 . 2 ."}, 3);
    if (drop || (open && s.bar >= s.bars / 2 && s.bar < s.bars - 1) || (l == 'a' && drift) || bare || l == 'o') s.line(CLead, bell, 65, {.v = drop ? .96f : .8f, .gate = .7f});
    if (open) s.cut(CLead, .3f + .4f * s.x(), .35f + .5f * s.x());
    if (drop && s.bar >= 8) s.line(CArp, bell, 77, {.v = .6f, .gate = .6f});
    if ((l == 'a' && s.in4 >= 2) || (drop && s.in8 == 6) || (!drift && l == 'a')) s.line(CStab, s.any({"1 . . 1 . 1 . . 3 . 1 . . . . .", ". . 1 1 . 1 . . . . 1 . 7, . . .", "1 . 1 . 1 . . . 1 . 1 . 3 . 1 ."}, 4), 55, {.v = .7f, .gate = .7f});
    if (build) { s.kit(Snare, s.last ? "8888888899999999" : "7...7...7.7.7.7.", .85f); s.line(CLead, "1 . 1 . 1 . 1 . 1 . 1 . 1 . 1 .", 65 + s.bar * 2, {.v = .8f, .gate = .5f}); if (s.last) s.stop(3); }
}

// ---------------------------------------------------------------- tropical house
void tropicalhouseBand(Style& s) {
    loop(s);
    tempo(s, 104, 116, 123); feel(s, 0, .08f, .12f, 0);
    drumkit(s, {{"deep", 2}, {"909", 1}, {"808", 1}});
    cast(s, {{RBass, {{"bass_pluck", 1}, {"bass_moog", 1}, {"bass_sub", 1}}},
             {RComp, {{"piano", 2}, {"piano_bright", 1}, {"gtr_clean", 1}}},
             {RComp2, {{"synth_stab", 1}, {"organ_stab", 1}}},
             {RArp, {{"marimba", 2}, {"gtr_nylon", 1}, {"kalimba", 1}}},
             {RPad, {{"pad_warm", 1}}},
             {RLead, {{"flute", 2}, {"vocal_cut", 2}, {"lead_whistle", 1}, {"sax_alto", 1}, {"marimba", 1}}},
             {RStab, {{"voice_ooh", 1}}}});
    reply(s, {{"marimba", 1}, {"voice_ooh", 1}});
    charts(s, {"minor i bVI bIII bVII", "major vi IV I V", "major I V vi IV", "minor iv bVI i bVII", "major IV V vi vi", "dorian i7 IV i7 bVII"});
    plan(s, {"i8 a16 u4 d16 a8 k8 u4 d16 o8", "i8 k8 u4 d16 s8 a8 u4 d16 o8", "i4 a16 p4 d16 k8 a8 u4 d16 o8"});
    mix(s, .28f, 1.4f, .22f, .36f, .58f, .85f, .5f, .12f);
    s.rise = .4f;
}
void tropicalhouse(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, build = l == 'u' || l == 'p', bare = l == 'k', open = l == 'i';
    if (drop || (l == 'a' && s.bar >= 8) || l == 's' || l == 'o' || (open && s.bar >= 4)) {
        s.kit(Kick, "9...9...9...9..."); s.kit(Clap, "....8.......8...|....8.......8.4.", .9f);
        s.kit(drop ? Open : Hat, "..7...7...7...7.", .75f);
        if (drop) { s.hand(Conga, "...5..6...5.6..5|...5..6..55.6.65", .75f); s.hand(Tumba, "......6.......6.", .7f); s.hand(WoodH, "..5..5....5..5..", .5f); }
    } else if (l == 'a') { s.kit(Rim, "....6.......6...", .8f); s.hand(Conga, "..5..5.6..5..5.6", .7f); }
    s.hand(Shaker, "6354635463546354", .75f);
    if (drop) s.low(s.any({"..1..1....1.1...|..1..1....5.a...", "1..1..1...1..h..|1..1..1...1..5..", "1.....1..1....5.|1.....1..1....a."}, 1), 30, .92f, .62f);
    else if ((l == 'a' && s.bar >= 8) || l == 's') s.low("1-----1---1-----", 30, .82f, .85f);
    s.comp(CComp, drop ? "...x..x....x....|...x..x...x.x..." : s.any({"X-----x---x-....", "X--x--X---x-x---"}, 2), Voicing::Open, 4, 53, 77, drop ? .52f : .68f, 4);
    // The drop belongs to a dry wooden or breathy hook, with real gaps in it.
    const std::string hook = s.pick(3, 6) == 0 ? s.riff({"x..x.x..x..x.x..", "..x.x.x...x.x.x.", "x.x..x..x..x....", "x.x.x..x..x.x..."}, "1 2 3 5 6 1'", 3) : s.any({"5 . . 5 . 3 . . 5 . . 6 . 5 . .|5 . . 5 . 3 . . 2 . . 1 . . . .", ". . 1' . 7 . 5 . . . 6 . 5 . 3 .|. . 1' . 7 . 5 . 3 . . 2 . 1 . .",
                              "3 . 5 . . 1' . . 7 . . 5 . . . .|3 . 5 . . 1' . . 6 . 5 . 3 . . .", "1 . 1 . 3 . . 2 . . 1 . . 7, . .|1 . 1 . 3 . . 5 . . 3 . . 2 . ."}, 3);
    if (drop) { s.line(CLead, hook, 70, {.v = .88f, .gate = .72f}); if (s.bar >= 8) s.line(CCounter, hook, 58, {.v = .7f, .gate = .6f}); }
    if (!build) s.line(CArp, s.pick(3, 7) == 0 ? s.riff({"x.xx.xx.xx.xx.x.", "x..x..x.x..x..x.", ".x.x.x.x.x.x.x.x"}, "1 5 1' 3' 5'", 4) : s.any({"1 . 5 1' . 5 3' . 5 1' . 5 3' . 1' .", "5 . 1' . 3' . . 1' . 5 . 1' . 3' . .", ". 1' . 5 . 3' . 1' . 5' . 3' . 1' . 5"}, 4), 62, {.onChord = true, .v = drop ? .54f : .62f, .gate = .6f});
    Tune t{.cells = {"..x-x-x.X-----x.", "x-x.X-----x.x-..", "X---..x-x-X-...."}, .lo = 60, .hi = 82, .centre = 69, .v = .76f, .gate = .92f, .five = true, .grace = .4f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (l == 's' || bare) { t.salt = 3; t.leap = 3; s.sing(CLead, t); }
    if (drop && s.in4 >= 2) s.comp(CComp2, "..T...T...T...T.", Voicing::Triad, 3, 60, 77, .5f);
    if (bare || build) s.bed(CPad, Voicing::Open, 4, 53, 77, .5f, build ? .8f : .2f);
    if (build) { s.kit(Clap, s.last ? "7.7.7.7.7777...." : "7...7...7...7...", .7f); s.cut(CComp, .4f + .4f * s.x(), .5f + .5f * s.x()); if (s.last) s.stop(3); }
}

// ---------------------------------------------------------------- nu disco
void nudiscoBand(Style& s) {
    tempo(s, 112, 118, 124); feel(s, 0, .10f, .12f, 0);
    drumkit(s, {{"909", 2}, {"kit_rock", 2}, {"deep", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_moog", 2}, {"bass_pick", 1}}},
             {RComp, {{"gtr_funk", 1}}},
             {RComp2, {{"rhodes", 1}, {"piano_bright", 1}, {"clav", 1}}},
             {RArp, {{"arp_saw", 1}, {"arp_square", 1}}},
             {RPad, {{"strings", 1}, {"strings_synth", 1}}},
             {RLead, {{"talkbox", 1}, {"lead_saw", 1}, {"vocal_cut", 2}, {"sax_alto", 1}}},
             {RStab, {{"strings", 1}, {"brass_stab", 1}}}});
    reply(s, {{"voice_ooh", 1}});
    charts(s, {"minor i7 iv7 bVII7 bIIImaj7", "dorian i7 IV7 i7 IV7", "minor bVImaj7 bVII i7 i7", "minor i7 i7 bVImaj7 v7", "major ii7 V7 iii7 vi7", "minor iv7 bVII bIIImaj7 V7#9", "minor i7 bVII7 iv7 v7", "minor iv7 v7 i7 i7", "major Imaj7 vi7 ii7 V7", "dorian i7 bVII IV7 i7"});
    plan(s, {"i16 a16 b16 k8 u4 d16 o8", "i8 a16 b8 a8 b16 k8 u4 d16 o8", "i8 b16 a16 s8 k8 u4 d16 o8"});
    mix(s, .16f, .9f, .12f, .36f, .64f, .85f, .6f, .28f);
    s.rise = .3f; s.kind = LeadKind::Riff;
}
void nudisco(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, bare = l == 'k', build = l == 'u', open = l == 'i' && s.bar < s.bars / 2;
    if (!bare && !build) {
        s.kit(Kick, "9...9...9...9..."); s.kit(Clap, "....8.......8...", .9f); s.kit(Snare, full ? "....7.......7..3" : "................", .8f);
        s.kit(Open, "..8...8...8...8.", .85f); s.kit(Hat, "6..56..56..56..5", .7f);
        if (full) { s.hand(Tamb, "6.546.546.546.54", .7f); s.hand(Conga, "..5..5.7..5..6.7", .7f); s.hand(Cowbell, s.vary(2, 1) ? "7..7..7...7.7..." : "................", .5f); }
        if (s.last || s.in8 == 7) { clear(s, CKick, 3); tumble(s, 3, {Snare, High, Low, Floor}, .78f); }
        if (s.bar == 0 && full) s.hit(Crash, 0, .75f);
    }
    // Octaves with ghosts and a chromatic turn: a bass player, not a sequencer.
    if (!open && !build) s.low(s.any({"1.8.x.8.1.8.h.w8|1.8.x.8.3.5.7.8a", "1..81..8x.8.1.58|1..81..8x.5.3.1a", "1-x8..1x8.1.x3.5|1-x8..1x8.7.5.3a", "1.1.8.x.5.7.8.x.|1.1.8.x.5.4.3.2a", "1..x8.x.1..x8.5.|1..x8.x.7..x5.3a"}, 2), 29, .95f, .6f);
    s.comp(CComp, s.any({"m.mTm.mTm.mTm.TT", "T.mmT.mTm.T.m.mT", "mmTmmmTmT.mTmmTm", "T.mTmmT.m.mTm.T.", "..TmT.mm..TmT.mT"}, 3), Voicing::Rootless, 3, 60, 81, bare ? .8f : .68f, 3);
    if (full || l == 'a') s.comp(CComp2, s.each({"...X--....x-....", "X-....T..T..x---", "..T..T..X-----.."}, 4), Voicing::Rootless, 4, 55, 76, .58f, 2);
    if (open || bare) { s.cut(CComp, .25f + .6f * s.x(), .3f + .65f * s.x()); s.cut(CBass, .3f + .6f * s.x(), .35f + .6f * s.x()); }
    // String line in octaves, falling at the end of the phrase.
    const char* strings = s.each({"5 - - - - - 4 5 7 - - - 5 - 4 3|1' - - - - - 7 5 4 - 3 - 1 . . .", ". . 1' . 7 . 1' . . . 5 . 7 . 1' .|3' - - - 2' . 1' . 7 . 5 . 4 . 3 .", "1' 7 5 4 3 . . . . . . . 5 . 7 .|1' 7 5 4 3 . 1 . . . . . . . . ."}, 5);
    if (full) { s.line(CPad, strings, 74, {.v = .74f, .gate = .9f}); }
    if (full && s.in4 == 3) s.line(CStab, strings, 62, {.v = .8f, .gate = .7f});
    else if (l == 'a') s.comp(CStab, "................|............T.T.", Voicing::Triad, 4, 60, 79, .8f);
    if ((full && s.bar >= 8) || bare) s.line(CArp, "1 . 1' 1 5 . 1 1' 1 . 7 1 5 . 1' .", 60, {.onChord = true, .v = .5f, .gate = .5f});
    Tune t{.cells = {"x.x.x-X-....x.x.", "..x.x.x.X---....", "x-..x.x-X-x.x-.."}, .lo = 57, .hi = 78, .centre = 66, .v = .82f, .gate = .8f, .five = true, .grace = .4f, .salt = 1};
    if ((full && s.in4 < 2) || (l == 'a' && s.in8 >= 4 && s.in4 < 3)) s.sing(CLead, t);
    if (l == 's') { t.salt = 3; t.leap = 3; t.cells = {"xxx.x.xxX-..x.x.", "x.xxx-X---xxx.x.", "..xxx.xxx.x-X---"}; s.sing(CLead, t); }
    if (build) { s.kit(Clap, s.last ? "7.7.7.7.77778888" : "7...7...7...7.7.", .75f); s.bed(CPad, Voicing::Open, 3, 57, 79, .6f, .9f); if (s.last) s.stop(3); }
}

// ---------------------------------------------------------------- drill
void drillBand(Style& s) {
    loop(s);
    tempo(s, 138, 142, 146); feel(s, 0, 0, .06f, 0);
    drumkit(s, {{"trap", 3}, {"808", 1}});
    cast(s, {{RBass, {{"bass_808", 1}, {"bass_dirt", 2}}},
             {RComp, {{"piano", 2}, {"strings_pizz", 1}, {"harpsi", 1}}},
             {RArp, {{"piano", 1}, {"fm_bell", 1}, {"strings_spic", 1}}},
             {RPad, {{"strings", 1}, {"choir", 2}, {"pad_dark", 1}}},
             {RLead, {{"strings", 1}, {"voice_ooh", 1}, {"flute", 1}, {"piano", 2}}},
             {RStab, {{"brass", 1}, {"strings_spic", 1}}}});
    s.reply.clear();
    charts(s, {"minor i i bVI bVI", "phrygian i i bII bII", "harmonic i i iv V", "minor i bVI iv V", "phrygian i bII i bvii", "minor i i v bVI"});
    plan(s, {"i8 b16 a16 b16 k8 a8 b16 o8", "i8 a16 b16 k8 a16 b16 o8", "i4 b8 a16 b16 k8 b16 o4"});
    mix(s, .18f, 1.4f, .1f, 0, .44f, .75f, .6f, .4f);
    s.kind = LeadKind::Riff;
}
void drill(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, bare = l == 'k' || (l == 'i' && s.bar < s.bars - 2);
    // Two-bar cycle: snare on three, then late on four. Hats in broken threes.
    if (!bare) {
        s.kit(Kick, s.any({"9......6..7.....|9.....7......7..", "9.....7...8.....|..7...8....7....", "9..7.......7....|9....7....8..7.."}, 1));
        s.kit(Snare, "........9.......|............9..."); s.kit(Clap, "........7.......|............7...", .8f);
        s.kit(Rim, full ? ".......5......5.|...5......5....." : "..............5.|......5.........", .8f);
        s.kit(Hat, s.any({"7..7..7.7..7..7.|7..7..7.7..7.777", "7..7..7..7..7.7.|7..7..7..7.77.77", "7..77.7.7..7..77|7..7..777..7..7."}, 2), .95f);
        if (full && s.in4 % 2) s.steps("567", 0, [&](char k, float at, float) { s.put(CHats, 1.5f + at / 4 * .5f, .08f, Hat, Stage::force(k)); });
        if (s.in4 == 3) s.kit(Open, "..............6.", .8f);
    }
    // The 808 never sits still: it slides up an octave and falls back into the root.
    if (!bare) {
        s.low(s.any({"1------1--8---b-|1-----8----h----", "1-----1---h---1-|..1---8-----5-b-", "1--1-------1-5--|1----8----1--h--"}, 3), 27, 1.f, .97f);
        int k = 0;
        for (auto& n : s.o.notes) if (n.ch / 2 == CBass) { const float leap[] = {0, -12, 7, -5, 12, 0}; n.slide = leap[(size_t)(k++ + s.bar) % 6]; n.slideTime = .16f; }
    }
    // A bare minor figure. Small intervals, the same three notes, nothing to comfort you.
    const char* loop = s.any({"1 . . 3 . . 2 . 1 . . 5 . . 6 .|5 . . 3 . . 2 . 1 . . 7, . . . .", "5 . . 6 . . 5 . 3 . . 2 . . 1 .|5 . . 6 . . 5 . 1' . . 7 . . 5 .",
                              "1' . 5 . 1' . 2' . 3' . 2' . 1' . 5 .|1' . 5 . 1' . 2' . 1' . 7 . 5 . 4 .", "3 . . . 2 . . . 1 . . 2 . . 3 .|5 . . . 3 . . . 2 . . 1 . . 7, ."}, 4);
    s.line(CArp, loop, 64, {.v = bare ? .78f : .66f, .gate = .95f});
    if (full || l == 'i') s.line(CLead, loop, 76, {.v = .5f, .gate = .9f});
    s.comp(CComp, "X---------------", Voicing::Wide, 3, 40, 64, bare ? .66f : .52f, 6);
    if (full || bare) s.bed(CPad, Voicing::Open, 3, 48, 70, .5f, .2f);
    if (full && s.bar % 2) s.comp(CStab, "............T...", Voicing::Octaves, 2, 50, 66, .74f);
    if (l == 'a' && s.in4 >= 2) s.sing(CLead, {.cells = {"..x.x.x.X-......", "X-..x.x.x.X-....", "....x.x.X---..x."}, .lo = 60, .hi = 80, .centre = 67, .v = .62f, .gate = .8f, .leap = 2, .grace = .4f, .salt = 2});
    if (s.in8 == 7) s.stop(s.last ? 2 : 3, {CArp, CLead});
}

// ---------------------------------------------------------------- boom bap
void hiphopBand(Style& s) {
    loop(s);
    tempo(s, 84, 91, 97); feel(s, 0, .44f, .28f, 8);
    drumkit(s, {{"breaks", 3}, {"lofi", 1}});
    cast(s, {{RBass, {{"bass_upright", 3}, {"bass_flat", 1}, {"bass_moog", 1}}},
             {RComp, {{"piano", 1}, {"organ", 3}, {"rhodes_dark", 1}}},
             {RComp2, {{"gtr_jazz", 2}, {"clav", 1}}},
             {RPad, {{"strings", 2}, {"horns", 1}, {"organ_soft", 1}}},
             {RArp, {{"piano", 2}, {"flute", 1}, {"vibes", 1}}},
             {RLead, {{"trumpet_mute", 2}, {"sax_tenor", 2}, {"vocal_cut", 2}}},
             {RStab, {{"brass_stab", 2}, {"strings_spic", 1}}}});
    s.reply.clear();
    seats(s, {{CPad, 5}, {CComp2, 2}});
    charts(s, {"minor i7 i7 i7 i7", "minor i i bVI V7", "dorian i7 IV7 i7 IV7", "minor i7 i7 iv7 i7", "blues i7 i7 bIII7 iv7", "phrygian i bII i bII", "dorian i9 i9 i9 i9", "minor i7 bVI7 i7 V7"});
    plan(s, {"i4 a16 b8 a16 b8 k4 a8 b8 o4", "i4 b8 a16 b8 k8 a16 b8 o4", "i8 a16 b8 a8 k4 b16 o4"});
    mix(s, .08f, .6f, .03f, 0, .5f, .35f, .7f, .5f);
    s.vinyl = .7f; s.kind = LeadKind::Riff; s.tape = .35f; s.old = .2f; s.loop = .9f;
}
void hiphop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak, dust = l == 'i' && s.bar < 2, breaks = l == 'k';
    // Dusty and loud. The drums drop out for a beat instead of playing a fill.
    if (!dust) {
        s.kit(Kick, s.any({"9..5...49.7....4|9..5...4..8....5", "9......5..8..5..|9......59.8.....", "9..5....4.8....5|9..5......8.5...", "9.5....45.7.....|9.5....4..8..4.5"}, 1), 1.05f);
        s.kit(Snare, breaks ? "2.2.9.32.3.39..3" : "....9..2.2..9...|....9..2.2..9..3", 1.05f);
        s.kit(Hat, s.any({"7.5.8.5.7.5.8.5.", "7.5.8.557.5.8.5.", "7..58.5.7..58.5."}, 2), .85f);
        if (s.in4 == 3 || breaks) s.kit(Open, "..............6.", .8f);
    }
    // In the break the bass waits for the second half.
    if (!dust && (!breaks || s.bar >= s.bars / 2)) s.low(s.any({"1--1....1-..h-1-|1--1....5---3-a-", "1-----1-..5-1---|1-----1-..h-w-..", "1-..1-3-..5-..h-|1-..1-3-5-..3-a-"}, 3), 29, .94f, .8f);
    // The sample: two bars of somebody's record on the pads, a finger on each eighth. The whole band of that record is on it,
    // so a cut starts and stops all of them. The last one stutters.
    const char* cut = s.any({"X-..x-X-..x-X...|X-..x-X-..X-xxx.", "X---..x-X-x-....|X---..x-..X-x-x.", "..X-..X-x-..X-..|..X-..X-....xxx.", "X-x-X-....X-x-..|X-x-X-..x-..X-.."}, 4);
    if (!breaks) {
        s.comp(CComp, cut, Voicing::Rootless, 3, 50, 69, dust ? .82f : .68f, 0, .78f);
        s.comp(CPad, cut, Voicing::Open, 3, 52, 72, .6f, 0, .8f);
        if (hook || s.pick(2, 7)) s.comp(CComp2, cut, Voicing::Shell, 2, 58, 74, .5f, .01f, .7f);
    }
    const std::string own = s.riff({"x.x..x....x.x.x.", "x..x..x.....x.x.", "..x.x.xx....x...", "x.xx..x...x....."}, "1 3 4 5 7 1'", 5);
    const char* chop = s.any({"5 . 5 . . 3 . . . . 5 . 7 . 5 .|5 . 5 . . 3 . . 1 . . . . . . .", "1' . . 7 . . 5 . . . . . 5 . 7 .|1' . . 7 . . 5 . 4 . 3 . 1 . . .", ". . 3 . 5 . 6 5 . . . . . . . .|. . 3 . 5 . 6 5 . 3 . 1 . . . ."}, 5);
    if (hook || l == 'i') s.line(CArp, s.pick(3, 6) ? own : std::string(chop), 65, {.v = .7f, .gate = .8f});
    if (hook) s.comp(CStab, s.any({"T...............|T.....T.........", "..........T.....|..........T...T."}, 6), Voicing::Triad, 4, 57, 76, .84f);
    // A phrase scratched in where the words would be, only between the lines.
    if ((hook && s.in4 >= 2) || l == 's' || (breaks && s.in2()) || (l == 'a' && s.in8 == 7)) s.sing(CLead, {.cells = {"..x.x.xxX-....x.", "x.xx..x.X---....", "....x.x.x.xxX-.."}, .lo = 55, .hi = 76, .centre = 65, .v = .76f, .gate = .8f, .leap = 3, .five = true, .grace = .5f, .salt = 1});
    if (s.last && l != 'i') s.stop(2 + s.vary(2, 7), {CLead});
    else if (s.in8 == 3 && !dust && !breaks) s.stop(3.5f, {CArp, CLead});
}

// ---------------------------------------------------------------- hyperpop
void hyperpopBand(Style& s) {
    loop(s);
    tempo(s, 128, 146, 168); feel(s, 0, 0, .03f, 0);
    drumkit(s, {{"trap", 2}, {"chip", 1}, {"909", 1}, {"hardstyle", 1}});
    cast(s, {{RBass, {{"bass_dirt", 3}, {"bass_wobble", 1}}},
             {RComp, {{"saw_wall", 2}, {"synth_stab", 1}}},
             {RComp2, {{"gtr_dist", 1}, {"gtr_crunch", 1}}},
             {RArp, {{"chip_arp", 1}, {"arp_square", 1}, {"saw_pluck", 1}}},
             {RPad, {{"pad_glass", 1}}},
             {RLead, {{"lead_chip", 1}, {"lead_square", 1}, {"vocal_cut", 2}, {"lead_super", 1}}},
             {RStab, {{"lead_room", 1}, {"bell_808", 1}}}});
    reply(s, {{"lead_chip", 1}, {"vocal_cut", 1}});
    charts(s, {"major IV V vi iii", "major I V vi IV", "minor i bVI bIII bVII", "minor bVI bVII i i", "major vi IV I V", "phrygian i bII i bII"});
    plan(s, {"i4 a8 p4 b16 a8 p4 d16 k4 b16 o2", "i4 b8 a16 p4 b8 d8 k8 b16 d8 o2", "i2 a8 b16 a8 p4 d16 k8 b16 o4"});
    mix(s, .1f, .7f, .1f, .34f, .82f, 1.f, .85f, .85f);
    s.rise = .5f;
}
void hyperpop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool chorus = l == 'b', smash = l == 'd', verse = l == 'a', pre = l == 'p' || l == 'u', bare = l == 'k' || l == 'i';
    if (chorus) {
        s.kit(Kick, "9...9...9...9...|9...9...9..99.9."); s.kit(Snare, "....9.......9..."); s.kit(Clap, "....9.......9..9", .8f);
        s.kit(Open, "..8...8...8...8.", .85f); s.kit(Hat, "6666666666666666", .6f);
    } else if (smash) {
        s.kit(Kick, s.any({"9..9..9.9..9..99|9..9..9.99999999", "9.....9.9.9.....|9..9..9.9.9.9.99"}, 1)); s.kit(Snare, "........9.......|........9...9.99"); s.kit(Clap, "........9.......", .9f);
        s.kit(Hat, "7.777.777.777777", .9f); s.hand(Cowbell, "..7..7...7..7...", .7f);
    } else if (verse) { s.kit(Kick, "9.......5.9.....|9......5..9..5.."); s.kit(Snare, "........9......."); s.kit(Hat, "7.557.777.5.7.77", .85f); }
    else if (pre) s.kit(Snare, s.last ? "9999999999999999" : "8...8...8.8.8.8.", .8f);
    if ((chorus || smash) && s.bar % 8 == 0) s.hit(Crash, 0, .95f);
    if (chorus) s.low("1.1.1.1.1.1.1.1.|1.1.1.1.1.1.5.a.", 28, .98f, .8f);
    else if (smash) s.low(s.any({"1--1--1-b---1-8-|1--1--1-........", "1-.1.1-.1-.8.b1-|1-.1.1-.1111b1h1"}, 2), 27, 1.f, .9f, 12);
    else if (verse) s.low("1-------..1-..h-", 28, .92f, .9f);
    if (chorus) { s.comp(CComp, s.any({"X-X-X-X-X-X-X-X-", "X--X--X-X--X--X-", "X.X-.X-.X.X-.X-X"}, 3), Voicing::Triad, 4, 55, 79, .86f, 0, .8f); s.comp(CComp2, "X-X-X-X-X-X-X-X-", Voicing::Power, 3, 38, 60, .56f, 0, .7f); }
    if (smash) s.line(CStab, s.any({"1 . 1 . b2 . 1 . 1' . . 1 . 5 . 1|1 . 1 . b2 . 1 . . . . . . . . .", "1' 1' . 1 . 1' . 7 . 1 . 5 . b5 4 .|1' 1' . 1 . 1' . 7 . . . . 1 1 1 1"}, 4), 62, {.v = .95f, .gate = .7f});
    if (!smash) s.line(CArp, s.any({"1 3 5 1' 3 5 1' 3' 5 1' 3' 5' 3' 1' 5 3", "1' 5 3' 5 1' 5 5' 5 1' 5 3' 5 1' 5 5' 3'"}, 5), 72, {.onChord = true, .v = chorus ? .5f : .62f, .gate = .4f});
    if (bare || pre) s.bed(CPad, Voicing::Open, 4, 58, 81, .5f, pre ? .9f : 0);
    Tune t{.cells = {"x.xxx.x.xxx.X-..", "xx.x.xx.x.x.X-x.", "x.x.xxxxX-..x.x."}, .lo = 64, .hi = 88, .centre = 72, .v = .84f, .gate = .62f, .leap = 3, .five = true, .grace = .6f, .salt = 1};
    if (verse && s.in4 < 3) s.sing(CLead, t);
    if (chorus) { t.salt = 2; t.centre = 77; t.v = .96f; t.under = -2; t.second = CCounter; t.cells = {"x-x-X-x-x.x-X-x-", "X-x-x-X-..x-x-X-", "x-X-x-x-X---x-x-"}; s.sing(CLead, t); }
    if (bare && l == 'k') { t.salt = 3; t.gate = .95f; t.cells = {"X---x-x-X-------", "..x-x-x-X---x-x-"}; s.sing(CLead, t); }
    // Something always breaks: a stuttered bar, a hole, a retrigger.
    if (s.in8 == 7 && (chorus || smash)) { s.stop(2.5f, {CLead}); s.kit(Snare, "..........999999"); }
    if (s.in8 == 3 && smash) s.stop(3);
    if (pre && s.last) s.stop(3.5f);
}

#define SCENES_CLUB \
    {"bigroom", bigroomBand, bigroom}, {"electroswing", electroswingBand, electroswing}, {"futurebass", futurebassBand, futurebass}, \
    {"liquidfunk", liquidfunkBand, liquidfunk}, {"lofi", lofiBand, lofi}, {"phonk", phonkBand, phonk}, {"tropicalhouse", tropicalhouseBand, tropicalhouse}, \
    {"nudisco", nudiscoBand, nudisco}, {"drill", drillBand, drill}, {"hiphop", hiphopBand, hiphop}, {"hyperpop", hyperpopBand, hyperpop},
