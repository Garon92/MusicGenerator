// Los Angeles, New York, Bristol, San Juan, and a shopping centre that never closes.

// ---------------------------------------------------------------- rap
void rapBand(Style& s) {
    loop(s);
    tempo(s, 82, 90, 98); feel(s, 0, .55f, .16f, 6);
    drumkit(s, {{"808", 2}, {"lofi", 2}, {"trap", 1}});
    cast(s, {{RBass, {{"bass_808", 3}, {"bass_moog", 1}}}, {RComp, {{"piano", 3}, {"strings_spic", 1}, {"gtr_nylon", 1}}}, {RComp2, {{"strings", 1}, {"organ", 1}}}, {RArp, {{"bell_808", 1}, {"piano", 1}, {"strings_pizz", 1}}},
             {RPad, {{"choir", 1}, {"strings", 2}, {"pad_dark", 1}}}, {RLead, {{"vocal_cut", 3}, {"lead_fm", 1}, {"trumpet", 1}}}, {RStab, {{"brass_stab", 2}, {"strings_spic", 1}}}});
    s.reply.clear();
    charts(s, {"minor i i bVI bVI", "harmonic i i iv V7", "phrygian i bII i bII", "minor i i i bVI", "minor i bVI iv V", "harmonic i bVI i V7", "minor i7 iv7 i7 iv7", "dorian i i IV IV"});
    plan(s, {"i4 b8 a16 b8 a16 k4 b8 o4", "i4 a16 b8 a16 b8 c8 b8 o4", "i8 a16 b8 a8 b8 k4 a8 b8 o4"});
    mix(s, .1f, .9f, .04f, .06f, .5f, .55f, .7f, .4f);
    s.loop = .1f;
}
void rap(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 'o', bare = l == 'k', dust = l == 'i' && s.bar < 2;
    if (!dust) {
        s.kit(Kick, s.any({"9..9....2.9..7..|9..9....2.9.7..7", "9.....9.8..9....|9.....9.8..9..7.", "9..8.9....8.9...|9..8.9....8.....", "9......9..9.....|9......9..9..8.."}, 1), 1.05f); s.kit(Snare, s.in8 == 7 ? "....9.......9.79" : "....9.......9...", 1.05f); s.kit(Clap, "....8.......8...", .8f);
        s.kit(Hat, s.any({"7.5.7.5.7.5.7.55", "7.557.5.7.557.5.", "6565656565656565", "7..57..57..57.5."}, 2), bare ? .55f : .85f); if (s.in4 == 1) s.kit(Open, "..........7.....", .7f);
    }
    if (!dust && !bare) s.low(s.any({"1------1--5-1---|1------1--3-a---", "1-----1-----h---|1-----1---5-a---", "1--1----..1---5-|1--1----..1-h-a-"}, 3), 28, .98f, .9f);
    // One loop of two bars, the same all the way: that is the point of it.
    const char* loop = s.any({"X---x-..x-..X---|X---x-..x-x-x---", "x-x-x-x-X-----x-|x-x-x-x-X---x---", "..x---x-..x---x-|..x---x-..x-x-x-", "X-----X---X-----|X-----X---x-x-x-"}, 4);
    s.comp(CComp, loop, Voicing::Triad, 3, 48, 70, dust ? .9f : .74f, 0, .9f); s.line(CArp, s.any({"1 . 3 . 5 . 3 . 1' . 5 . 3 . 5 .|1 . 3 . 5 . 3 . b6 . 5 . 3 . 2 .", "5 . . 5 . . 4 . 3 . . 3 . . 2 .|5 . . 5 . . 4 . 3 . 2 . 1 . 7, .", "1' . 7 . 5 . . . 1' . 7 . 3' . . .|1' . 7 . 5 . . . 4 . 3 . 1 . . ."}, 5), 65, {.v = hook ? .72f : .56f, .gate = 1.1f, .own = false});
    s.bed(CPad, Voicing::Open, 3, 50, 71, hook ? .62f : .44f, .25f); if (hook) s.bed(CComp2, Voicing::Triad, 3, 57, 76, .5f, .1f);
    if (hook) s.comp(CStab, s.any({"X-......X-......|X-....X-..X-....", "T..T......T.....|T..T......T.T..."}, 6), Voicing::Triad, 4, 52, 74, .86f);
    // Voices cut into the gaps where the words would start.
    s.sing(CLead, {.cells = {"..x.x.xx..x.x...", "x.x...x.x.xx....", "..xx..x...x.x.x.", "x..x..x.....x.xx"}, .lo = 56, .hi = 77, .centre = 65, .v = hook ? .82f : .62f, .gate = .75f, .bars = 2, .leap = 3, .five = true, .grace = .5f, .salt = hook ? 2 : 1});
    if (s.last && l != 'i') s.stop(2 + s.vary(2, 7), {CLead}); else if (s.in8 == 3 && !dust) s.stop(3.5f, {CLead, CPad});
}

// ---------------------------------------------------------------- west coast
void westcoastBand(Style& s) {
    loop(s);
    tempo(s, 88, 94, 101); feel(s, 0, .58f, .2f, 7);
    drumkit(s, {{"808", 2}, {"lofi", 1}, {"909", 1}});
    cast(s, {{RBass, {{"bass_moog", 3}, {"bass_flat", 1}}}, {RComp, {{"clav", 1}, {"gtr_funk", 2}}}, {RComp2, {{"rhodes", 1}, {"piano", 1}, {"organ_soft", 1}}}, {RArp, {{"piano", 2}, {"bell_808", 1}}},
             {RPad, {{"strings_synth", 2}, {"strings", 1}}}, {RLead, {{"lead_whistle", 4}, {"talkbox", 2}, {"flute", 1}}}, {RStab, {{"synth_stab", 1}, {"brass_stab", 1}}}});
    reply(s, {{"talkbox", 1}, {"voice_ooh", 1}});
    charts(s, {"dorian i7 i7 IV7 IV7", "minor i7 i7 bVI7 V7", "dorian i9 i9 i9 i9", "minor i7 iv7 i7 iv7", "minor i7 bVII bVI V7", "dorian i7 bVII i7 IV7", "phrygian i7 bII i7 bII"});
    plan(s, {"i4 b8 a16 b8 a16 s8 b8 o8", "i4 a16 b8 a16 b8 k4 s8 b8 o8", "i8 a16 b8 s8 a16 b8 o8"});
    mix(s, .14f, 1.f, .06f, .05f, .52f, .7f, .6f, .3f);
}
void westcoastrap(Stage& s) {
    if (closing(s, Voicing::Rootless)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 's' || l == 'o', bare = l == 'k';
    s.kit(Kick, s.any({"9..9....2.98....|9..9....2.9..8..", "9.....8.9.9.....|9.....8.9.9....7", "9..8......9.8...|9..8......9.8..8"}, 1), 1.05f); s.kit(Snare, "....9.......9...", 1); s.kit(Clap, "....9.......9...", .9f); if (s.in8 == 7) s.kit(Snare, "..............77", .8f);
    s.kit(Hat, "7.5.7.557.5.7.55", .8f); if (s.in2()) s.kit(Open, "..............7.", .7f); s.hand(Tamb, "....7.......7...", .6f); if (hook) s.hand(Shaker, "4.5.4.554.5.4.55", .6f);
    // The Moog walks under it, fat and lazy, sliding into the low root.
    s.low(s.any({"1--1..1-h-1--3-5|1--1..1-5-6-h-a-", "1-----1-..5-h-1-|1-----1-..8-h-5-", "1-1-..h-1---3-4-|1-1-..h-1---5-a-"}, 2), 28, 1.f, .88f, -1.f);
    s.comp(CComp, s.any({"..T...Tm..T..mT.", "m.Tmm.T.m.Tmm.Tm", "..T.m.T...T.m.TT"}, 3), Voicing::Rootless, 3, 60, 78, .66f, 3, .7f); s.comp(CComp2, s.any({"X-------X-x-----", "X-----x-X-------", "x-x-X-----------"}, 4), Voicing::Rootless, 4, 53, 72, .56f, 0, .97f);
    s.bed(CPad, Voicing::Open, 3, 60, 82, hook ? .62f : .42f, .2f);
    if (!bare) s.line(CArp, s.any({"1' . . 1' . . 7 . 5 . . 5 . . 7 .", ". . 5 . . 5 . . . . 5 . 7 . 5 .", "1' . 1' . 1' . 1' . 7 . 7 . 7 . 7 ."}, 5), 72, {.onChord = true, .v = .46f, .gate = .8f});
    // A whistle high above the street: one long note that slides to the next.
    Tune t{.cells = {"X-----x-X-------", "x-x-X-----x-X---", "X---x-x-x-X-----", "X-------x-x-X---"}, .lo = 72, .hi = 91, .centre = 82, .v = .74f, .gate = 1.05f, .bars = 4, .leap = 2, .five = true, .grace = 1.f, .salt = 1};
    if (!s.is(CLead, "lead_whistle")) { t.lo = 58; t.hi = 76; t.centre = 67; }
    if (hook || l == 'i') s.sing(CLead, t); else if (s.in4 >= 2) { t.v = .52f; t.salt = 2; s.sing(CLead, t); }
    if (l == 'a' || hook) s.sing(CCounter, {.cells = {"..x.x.xxx.x.X---", "x.xx..x.x.x.x...", "..x.xxx.X---..x."}, .lo = 53, .hi = 74, .centre = 63, .v = .6f, .gate = .85f, .bars = 2, .leap = 2, .five = true, .grace = .8f, .salt = 3});
    if (s.last && l != 'i') s.stop(3, {CLead, CPad});
}

// ---------------------------------------------------------------- jazz rap
void jazzrapBand(Style& s) {
    loop(s);
    tempo(s, 84, 92, 99); feel(s, 0, .6f, .26f, 9);
    drumkit(s, {{"lofi", 1}, {"kit_jazz", 2}});
    cast(s, {{RBass, {{"bass_upright", 1}}}, {RComp, {{"rhodes", 3}, {"piano", 1}, {"gtr_jazz", 1}}}, {RComp2, {{"vibes", 1}, {"gtr_jazz", 1}, {"piano", 1}}}, {RArp, {{"piano", 1}, {"vibes", 1}, {"flute", 1}}},
             {RPad, {{"saxes", 2}, {"voice_ooh", 1}}}, {RLead, {{"sax_tenor", 2}, {"trumpet_mute", 2}, {"vocal_cut", 2}, {"flute", 1}}}, {RStab, {{"brass_stab", 1}, {"saxes", 2}}}});
    reply(s, {{"trumpet_mute", 1}, {"sax_alto", 1}});
    charts(s, {"dorian i9 IV13 i9 IV13", "minor i9 iv9 i9 bVI9", "major ii9 V13 Imaj9 VI7alt", "minor i9 bVII9 bVImaj7 V7alt", "dorian i9 i9 bIIImaj7 IV9", "major Imaj9 IVmaj9 Imaj9 IVmaj9", "minor iih7 V7alt i9 i9"});
    plan(s, {"i4 a16 b8 a16 b8 s8 a8 b8 o4", "i8 a16 b8 k4 a16 b8 s8 b8 o4"});
    mix(s, .12f, .8f, .02f, 0, .44f, .5f, .6f, .4f);
    s.vinyl = .6f; s.overheads = 900; s.tape = .35f; s.loop = .7f;
}
void jazzrap(Stage& s) {
    if (closing(s, Voicing::Rootless, Ride)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 'o', solo = l == 's', dust = l == 'i' && s.bar < 2;
    if (!dust) {
        s.kit(Kick, s.any({"9..8....5.9.....|9..8....5.9..7..", "9.7....8..9.....|9.7....8..9...7.", "9......8.89.....|9......8.8.9...."}, 1), 1.05f); s.kit(Snare, s.any({"....9..3.3..9..2", "....9..2....9.3.", "....9.3..3..9..3"}, 2), 1.05f); s.kit(Hat, s.any({"7.5.8.557.5.8.5.", "7.558.5.7.558.5."}, 3), .8f); if (s.in4 == 3) s.kit(Open, "..............6.", .7f);
        if (hook || solo) s.kit(Ride, "6...6.4.6...6.4.", .55f);
    }
    // The bass is a loop cut from a record: two bars, a slide, a hole.
    s.low(s.any({"1---5-6-8---6-5-|1---5-6-8-h-5-a-", "1--1..3-5---h---|1--1..3-5-6-5-a-", "1-----8-h---5---|1-----5-6---h-a-", "1---3---5---6-5-|1---3---5---4-a-"}, 4), 29, .98f, .92f);
    s.comp(CComp, s.any({"X-----x---X-----|X-----x---x-X---", "..X-----..X---x-|..X-----..X-----", "X---..X---..X---|X---..X-..x-X---"}, 5), Voicing::Rootless, 4, 54, 74, .72f, 5, .98f);
    if (!dust) s.comp(CComp2, "..........x-X---|................", Voicing::Rootless, 3, 62, 81, .5f, 6);
    if (hook) s.bed(CPad, Voicing::Rootless, 3, 57, 76, .5f, .3f);
    const char* lick = s.any({". . . . 5 6 1' - 7 - 6 - 5 - . .|. . . . 5 6 1' - 3' - - - . . . .", "5 - 3 - 1 - . . . . 3 5 6 - 5 -|5 - 3 - 1 - . . . . . . . . . .", ". . 1' - 7 - 5 - . . 6 - 5 - 3 -|. . 1' - 7 - 5 - 3 - - - . . . ."}, 6);
    if (hook || l == 'i') s.line(CArp, lick, 67, {.onChord = true, .v = .66f, .gate = .95f, .own = false}); if (hook && s.in2()) s.comp(CStab, "..........T.X---", Voicing::Rootless, 4, 57, 76, .74f);
    Tune t{.cells = {"..x.x-x-X-..x.x.", "x-xxX---..x-x-..", "..xxx-x-X-------", "x.x-x.x-..xxX---"}, .lo = 55, .hi = 78, .centre = 66, .v = .72f, .gate = .88f, .leap = 3, .grace = .8f, .salt = 1};
    if (l == 'a' && s.in4 >= 2) s.sing(CLead, t);
    if (solo) { t.salt = 3 + s.bar / 4; t.v = .84f; t.cells = {"xxx.x-xxX---x-x-", "..xxxxx-X-..xxx-", "X-----xxx.xxX---"}; s.sing(CLead, t); }
    if (s.last && l != 'i') s.stop(3, {CLead, CComp}); else if (s.in8 == 7) s.stop(3.5f, {CLead, CComp, CBass});
}

// ---------------------------------------------------------------- new jack swing
void newjackBand(Style& s) {
    loop(s);
    tempo(s, 98, 106, 114); feel(s, 0, .63f, .08f, 0);
    drumkit(s, {{"909", 2}, {"electro", 2}, {"breaks", 1}});
    cast(s, {{RBass, {{"bass_fm", 2}, {"bass_moog", 1}, {"bass_skip", 1}}}, {RComp, {{"fm_piano", 2}, {"synth_stab", 1}}}, {RComp2, {{"gtr_funk", 1}, {"clav", 1}}}, {RArp, {{"synth_stab", 1}, {"fm_bell", 1}}},
             {RPad, {{"strings_synth", 2}, {"pad_warm", 1}}}, {RLead, {{"talkbox", 1}, {"voice_ooh", 2}, {"vocal_cut", 1}, {"sax_alto", 2}}}, {RStab, {{"brass_stab", 3}, {"organ_stab", 1}}}});
    reply(s, {{"vocal_cut", 2}, {"voice_ooh", 1}});
    charts(s, {"dorian i7 i7 IV9 IV9", "minor i7 bVII bVImaj7 v7", "minor i9 iv9 i9 iv9", "dorian i7 bIIImaj7 IV9 i7", "minor i7 bVImaj7 bVII i7", "minor b: iv9 v7 i9 i9", "minor b: bVImaj7 bVII i7 i7", "dorian b: ii7 v7 i9 IV9"});
    plan(s, {"i4 b8 a16 b16 a8 b16 k8 b16 o4", "i4 a16 b16 a8 b16 s8 k4 b16 o4", "i8 b8 a16 b16 s8 k8 b16 o4"});
    mix(s, .26f, 1.1f, .06f, .04f, .7f, .8f, .65f, .25f);
}
void newjackswing(Stage& s) {
    if (closing(s, Voicing::Rootless)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 'o', bare = l == 'k';
    // Triplet sixteenths on a machine, a snare as big as the room, somebody shouting on the "and".
    s.kit(Kick, s.any({"9..9..8...89....|9..9..8...8..9..", "9....89...9..8..|9....89..89.....", "9.8....8..9....8|9.8....8..9.8..."}, 1), 1.05f); s.kit(Snare, s.in4 == 3 ? "....9.......9.79" : "....9..5....9...", 1.08f); s.kit(Clap, "....9.......9...", .85f);
    s.kit(Hat, "7557655775576557", bare ? .5f : .75f); s.kit(Open, s.any({"......7.........", "..............7.", "..7.......7....."}, 2), .7f); s.hand(Tamb, "4.647.464.647.46", .7f); if (hook) s.hand(Cowbell, "..6..6....6..6..", .4f);
    if (s.last) { s.rest({CSnare}); s.kit(Snare, "....9..99..9.999", 1); }
    s.low(s.any({"1--1..1..h-1-.3-|1--1..1..5-6-.h-", "1-.1.h1-..1.3-4-|1-.1.h1-..8.h-5-", "1..11-.h-.1-.5-6|1..11-.8-.h-.5-a"}, 3), 31, .96f, .8f);
    s.comp(CComp, s.any({"X--x--X---..x-x-", "..X--x--X--x..X-", "X-..x-X-..x-X---"}, 4), Voicing::Rootless, 4, 55, 76, .74f, 0, .9f); s.comp(CComp2, "m.Tm.mTm.mT.mTm.", Voicing::Rootless, 3, 62, 79, .6f, 2, .7f);
    s.bed(CPad, Voicing::Open, 3, 57, 79, hook ? .58f : .4f, .2f);
    s.comp(CStab, hook ? s.any({"T..T......T..T..|T..T..T.........", "T.....T..T......|......T..T.T...."}, 5) : "................|..............T.", Voicing::Triad, 4, 55, 77, .95f);
    if (hook || l == 'i') s.line(CArp, s.any({"5 . 5 5 . 6 . 5 . 3 . 5 . . . .", "1' . . 1' . 7 . 5 . . 7 . 1' . . .", ". . 3 . 5 . 6 5 . 3 . 1 . . . ."}, 6), 69, {.v = .62f, .gate = .7f, .own = false});
    s.sing(CCounter, {.cells = {"x.x.......x.xx..", "......xx......x.", "..x..x......xxxx"}, .lo = 58, .hi = 78, .centre = 67, .v = .66f, .gate = .6f, .bars = 2, .leap = 2, .five = true, .salt = 7});
    Tune t{.cells = {"x-x-X---..x-x-x-", "..x-x.x-X---x-..", "X-x.x-x-x-X-....", "x.x-X-----x.x-x-"}, .lo = 58, .hi = 79, .centre = 68, .v = .84f, .gate = .92f, .leap = 2, .five = true, .grace = .8f, .salt = 1};
    if (l == 'a') s.sing(CLead, t); if (hook || l == 's') { t.salt = 2; t.centre = 71; t.v = .92f; t.under = -2; t.second = CLead; s.sing(CLead, t); }
}

// ---------------------------------------------------------------- trip hop
void triphopBand(Style& s) {
    tempo(s, 72, 82, 91); feel(s, 0, .57f, .3f, 14);
    drumkit(s, {{"lofi", 2}, {"kit_jazz", 1}, {"breaks", 1}});
    cast(s, {{RBass, {{"bass_upright", 1}, {"bass_moog", 1}, {"bass_flat", 1}, {"bass_sub", 1}}}, {RComp, {{"rhodes_dark", 2}, {"gtr_echo", 2}, {"wurli", 1}}}, {RComp2, {{"gtr_twang", 2}, {"organ_soft", 1}}}, {RArp, {{"glock", 1}, {"piano", 2}, {"harp", 1}}},
             {RPad, {{"strings", 3}, {"pad_dark", 1}, {"choir", 1}}}, {RLead, {{"voice_ooh", 3}, {"lead_soft", 1}, {"trumpet_mute", 1}}}, {RStab, {{"strings_spic", 1}}}});
    reply(s, {{"gtr_twang", 1}, {"strings", 1}});
    charts(s, {"minor i i iv iv", "minor i bVI i bVI", "harmonic i7 iv7 i7 V7", "phrygian i i bII bII", "minor i7 i7 bVImaj7 v7", "dorian i7 i7 IV7 IV7", "minor b: iv bVI i i", "minor b: bVImaj7 bVII i7 i7", "harmonic b: iv i V7 i"});
    plan(s, {"i4 a16 b8 a16 b16 k8 b16 o8", "i8 a16 b16 a8 k8 b16 o8", "i4 a8 b8 a16 b16 k4 b16 o8"});
    mix(s, .3f, 2.f, .14f, .04f, .4f, .8f, .55f, .4f);
    s.vinyl = .5f; s.overheads = 900; s.tape = .35f; s.old = .2f; s.loop = .7f;
}
void triphop(Stage& s) {
    if (closing(s, Voicing::Open, Ride)) return;
    const char l = s.l;
    const bool full = s.peak || l == 'o', bare = l == 'k', dust = l == 'i' && s.bar < 2;
    if (!dust) {                                                            // somebody's old break, slowed down until the room is audible
        s.kit(Kick, s.any({"9.8.......9..8..|9.8....8..9.....", "9..8......89....|9..8.....8.9....", "9.......5.98....|9.....8...9....."}, 1), 1.05f); s.kit(Snare, s.any({"....9..3.3..9..2", "....9..2.2.29...", "....9....3..9.3."}, 2), 1.05f); s.kit(Hat, s.any({"7.5.7.5.7.5.7.55", "7.557.5.7.557.5."}, 3), bare ? .5f : .78f); if (full) s.kit(Ride, "7...6...7...6...", .5f); if (s.in4 == 3) s.kit(Open, "..............6.", .7f);
    }
    s.low(s.any({"1-----1---h-1---|1-----1---3-a---", "1---....1-1-5---|1---....1-3-h---", "1-----5-6-----5-|1-----5-h-----a-"}, 4), 27, 1.f, .94f);
    s.comp(CComp, s.any({"X-----------x---", "X---..x-----X---", "..X-------..X---"}, 5), Voicing::Rootless, 4, 50, 70, .66f, 14, 1.f); s.bed(CPad, Voicing::Open, 4, 48, 74, full ? .66f : .46f, .5f);
    const char* spy = s.any({"1 - . 1 b2 - 1 - . . 5, - . . . .|1 - . 1 3 - 2 - 1 - - - . . . .", "5 - 4 - 3 - 1 - . . . . . . . .|5 - 4 - 3 - 4 - 1 - - - - - . .", ". . 1 3 5 - - - . . 4 3 1 - - -|. . 1 3 5 - - - 6 - 5 - - - . ."}, 6);
    if (full || l == 'i' || s.in4 >= 2) s.line(CComp2, spy, 57, {.v = .7f, .gate = 1.05f, .own = false});
    if (!bare) s.line(CArp, s.any({"5' . . . . . 3' . . . . . 1' . . .", "1' . . 5 . . 3' . . . 2' . . . . .", ". . . . 5' . 3' . . . . . 2' . 1' ."}, 7), 74, {.onChord = true, .v = .44f, .gate = 1.6f});
    Tune t{.cells = {"X-----x-x-X-----", "x-x-X-------x-x-", "X-------..x-x-x-", "..x-x-X---------"}, .lo = 58, .hi = 79, .centre = 68, .v = .74f, .gate = 1.f, .leap = 2, .grace = .9f, .salt = 1};
    if (l == 'a' && s.bar >= 4) s.sing(CLead, t); if (full) { t.salt = 2; t.centre = 72; t.v = .84f; s.sing(CLead, t); }
    if (s.in8 == 7 && !dust) s.stop(3.5f, {CPad, CLead, CComp2, CComp}); else if (s.last) s.stop(2, {CPad, CLead});
}

// ---------------------------------------------------------------- vaporwave
void vaporwaveBand(Style& s) {
    loop(s);
    tempo(s, 78, 88, 102); feel(s, 0, 0, .1f, 6);
    drumkit(s, {{"factory", 3}, {"breaks", 1}});          // a gated snare and a kick with dirt on it: a drum machine heard through a worn cassette
    cast(s, {{RBass, {{"bass_fm", 2}, {"bass_moog", 1}, {"bass_finger", 1}}}, {RComp, {{"fm_piano", 3}, {"rhodes", 1}}}, {RComp2, {{"gtr_clean", 1}, {"gtr_echo", 1}}}, {RArp, {{"fm_bell", 1}, {"marimba", 1}, {"pluck_soft", 1}}},
             {RPad, {{"strings_synth", 2}, {"pad_glass", 1}, {"pad_warm", 1}}}, {RLead, {{"sax_alto", 3}, {"voice_ooh", 1}, {"sax_tenor", 1}}}, {RStab, {{"brass_synth", 1}}}});
    reply(s, {{"voice_ooh", 1}, {"fm_bell", 1}});
    charts(s, {"major Imaj9 IVmaj9 iii7 VI7alt", "major IVmaj9 iii7 ii9 V13", "major IVmaj9 V13 iii7 vi9", "minor i9 iv9 bVII9 bIIImaj9", "major Imaj9 vi9 ii9 V13", "lydian Imaj9 II9 Imaj9 II9", "major IVmaj9 iv9 iii7 bIIIo7"});
    plan(s, {"i4 a16 b16 a8 b16 k8 b16 o8", "i8 b16 a16 k8 b16 a8 b16 o8"});
    mix(s, .42f, 2.6f, .16f, .05f, .36f, 1.f, .5f, .3f);
    s.vinyl = .25f; s.tape = 1.2f; s.old = .4f; s.loop = 1;
}
void vaporwave(Stage& s) {
    if (closing(s, Voicing::Rootless)) return;
    const char l = s.l;
    const bool full = s.peak || l == 'o', bare = l == 'k', open = l == 'i' && s.bar < 2;
    // An old hit played at the wrong speed: two bars that come round and round, bass and drums under water.
    if (!open) { s.kit(Kick, s.any({"9.....8.9.......|9.....8.9...7...", "9..7....8.8.....|9..7....8.8..7.."}, 1), 1); s.kit(Snare, s.in4 == 3 ? "....9.......9.77" : "....9.......9...", 1.05f); s.kit(Hat, "6.4.6.4.6.4.6.46", .72f); s.kit(Open, "..............6.|......6.........", .6f); if (full) s.hand(Tamb, "....6.......6...", .5f); if (s.in8 == 7) { s.kit(High, "........8.8.....", .85f); s.kit(Low, "............8.8.", .85f); } if (s.bar % 8 == 0) s.hit(Crash, 0, .6f); }
    s.low(s.any({"1--1--1-..5-h---|1--1--1-5-6-h-a-", "1---..1-8---h-5-|1---..1-5---6-a-", "1-1-..1-1-3-5---|1-1-..1-6-5-3-a-"}, 2), 30, .94f, .9f);
    s.comp(CComp, s.any({"X-----x-X-----x-|X-----x-X---x-x-", "X--x--X-----x---|X--x--X---x-X---", "x-x-x-x-X-----x-|x-x-x-x-X---x---"}, 3), Voicing::Rootless, 4, 57, 78, .72f, 0, 1.f); s.bed(CPad, Voicing::Rootless, 4, 53, 77, full ? .7f : .56f, .3f);
    if (!bare) s.comp(CComp2, s.any({"..1.2.3.4.3.2.1.", "1.2.3.4.1.2.3.4.", "..3.4...3.2.1..."}, 4), Voicing::Rootless, 4, 60, 81, .5f, 0, 1.4f);
    s.line(CArp, s.any({"5 . 3' . 2' . 1' . 7 . 1' . 5 . . .|5 . 3' . 2' . 1' . 6 . 5 . 3 . . .", "3' . 2' 1' . 5 . . 3' . 2' 1' . 6 . .|3' . 2' 1' . 5 . . 1' . 7 6 . 5 . ."}, 5), 76, {.v = full ? .6f : .42f, .gate = 1.2f, .own = false});
    Tune t{.cells = {"X-----x-x-x-X---", "x-x-X-------x-x-", "..x-x-x-X-------", "X---x-x-X-----x-"}, .lo = 57, .hi = 80, .centre = 69, .v = .82f, .gate = 1.f, .bars = 2, .leap = 3, .grace = 1.f, .salt = 1};
    if (l == 'a' && s.in4 < 3) { t.v = .7f; s.sing(CLead, t); } if (full) { t.salt = 2; t.centre = 72; s.sing(CLead, t); } if (full && s.in2()) s.comp(CStab, "............X-x-", Voicing::Triad, 3, 57, 76, .6f);
    if (bare && s.in4 == 3) s.stop(3, {CPad, CLead});
}

// ---------------------------------------------------------------- reggaeton
void reggaetonBand(Style& s) {
    loop(s);
    tempo(s, 88, 94, 100); feel(s, 0, 0, .06f, 0);
    drumkit(s, {{"dembow", 3}, {"trap", 1}});
    cast(s, {{RBass, {{"bass_808", 1}, {"bass_sub", 1}}}, {RComp, {{"pluck_soft", 2}, {"synth_stab", 1}, {"gtr_nylon", 1}}}, {RComp2, {{"gtr_ring", 1}, {"piano", 1}}}, {RArp, {{"fm_bell", 1}, {"lead_whistle", 1}, {"saw_pluck", 1}}},
             {RPad, {{"pad_warm", 2}, {"voice_ooh", 1}}}, {RLead, {{"vocal_cut", 3}, {"lead_square", 1}, {"voice_ooh", 1}}}, {RStab, {{"brass_stab", 1}, {"synth_stab", 1}}}});
    reply(s, {{"vocal_cut", 1}});
    charts(s, {"minor i bVI bIII bVII", "minor i iv bVI V", "minor i bVII bVI bVII", "harmonic i i iv V7", "minor bVI bVII i i", "phrygian i bII i bII", "minor iv i bVI bVII"});
    plan(s, {"i4 a16 u4 b16 a8 u4 b16 k4 b8 o4", "i8 a8 b16 a16 u4 b16 k8 b16 o4", "i4 b8 a16 b16 k8 u4 b16 o4"});
    mix(s, .16f, 1.f, .08f, .08f, .62f, .7f, .65f, .3f);
}
void reggaeton(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 'o', bare = l == 'k', build = l == 'u', open = l == 'i' && s.bar < 2;
    // Dembow: four on the floor and the snare on three, three, two. Nothing decorates it except another snare.
    if (!bare || s.bar >= s.bars / 2) { s.kit(Kick, build ? "9...9...9...9..." : "9...9...9...9...", 1.05f); s.kit(Snare, s.in4 == 3 ? "...9..9....9..99" : "...9..9....9..9.", 1.05f); s.kit(Rim, "...6..6....6..6.", .7f); }
    s.kit(Hat, hook ? "..7...7...7...7." : "..5...5...5...5.", .8f); s.hand(Shaker, "4.544.544.544.54", .5f); if (hook) { s.kit(Open, "..6...6...6...6.", .5f); if (s.in4 == 3) s.kit(High, "..........7.7777", .6f); }
    if (build || s.last) { s.rest({CSnare}); s.kit(Snare, build ? (s.in4 == 3 ? "9999999999999999" : "9.9.9.9.9.9.9.9.") : "...9..9..99.9999", .7f + .08f * (float)s.in4); }
    if (!bare && !open) s.low(s.any({"1------1--1---5-|1------1--1-h---", "1-----..1--1--..|1-----..1--1--a-", "1--1--1-1--1--1-|1--1--1-1--1--a-"}, 1), 28, 1.f, .9f);
    // A plucked figure of two bars runs through the song, the chords breathe behind it.
    s.line(CComp, s.any({"1' . . 5 . . 3 . 5 . . 1' . . 5 .|1' . . 5 . . 3 . 2 . . 3 . . 5 .", "5 . . 5 . 3 . . 5 . . 6 . 5 . .|5 . . 5 . 3 . . 4 . . 3 . 1 . .", "1 . 3 . 5 . . 1' . . 5 . 3 . . .|1 . 3 . 5 . . 1' . . 7 . 5 . . ."}, 2), 69, {.onChord = true, .v = hook ? .82f : .68f, .gate = 1.2f, .own = false});
    s.comp(CComp2, s.any({"X-----X-----X---", "X-------X--x----"}, 3), Voicing::Open, 4, 52, 74, .56f, 14, 1.f); s.bed(CPad, Voicing::Open, 4, 52, 76, hook ? .62f : .44f, .3f);
    if (hook) { s.line(CArp, s.any({"5' . . 5' . . 3' . . . . . 2' . 1' .", "1' . . 3' . . 5' . . . 3' . . . . .", ". . 5' . . 5' . 3' . . 5' . 6' . 5' ."}, 4), 76, {.v = .62f, .gate = .8f, .own = false}); s.comp(CStab, "...T..T.........|...T..T....T..T.", Voicing::Triad, 3, 60, 79, .6f); }
    s.sing(CLead, {.cells = {"x.xx.xx.x.x.x...", "..x.xx.x..x.xx..", "x..x..x.x.x.X---", "..xx.x.xx.x.x..."}, .lo = 57, .hi = 78, .centre = hook ? 71 : 66, .v = hook ? .86f : .68f, .gate = .85f, .leap = 2, .five = true, .grace = .6f, .salt = hook ? 2 : 1});
    if (s.last && (build || l == 'a')) s.stop(3, {CLead, CSnare});
}

// ---------------------------------------------------------------- indie pop
void indiepopBand(Style& s) {
    tempo(s, 112, 124, 146); feel(s, 0, 0, .22f, 0);
    drumkit(s, {{"kit_rock", 3}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"bass_pick", 2}, {"bass_finger", 1}}}, {RComp, {{"gtr_jangle", 3}, {"gtr_steel", 1}, {"gtr_clean", 1}}}, {RComp2, {{"gtr_crunch", 2}, {"organ", 1}, {"piano_bright", 1}}}, {RArp, {{"gtr_jangle", 1}, {"glock", 1}, {"arp_square", 1}}},
             {RPad, {{"organ", 1}, {"strings_synth", 2}, {"strings", 1}}}, {RLead, {{"voice_ooh", 3}, {"gtr_jangle", 2}, {"lead_square", 1}, {"trumpet", 1}}}, {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"gtr_jangle", 2}, {"voice_ooh", 1}, {"glock", 1}});
    charts(s, {"major I IV vi V", "major I V IV IV", "major I iii IV V", "major I I IV IV", "major vi IV I V", "major I ii IV I", "mixolydian I bVII IV I", "major b: IV V vi I", "major b: IV I V vi", "major b: vi V IV V", "major c: ii IV vi V"});
    plan(s, {"i8 a16 b16 i4 a8 b16 c8 b16 o8", "i4 a8 p4 b16 a8 p4 b16 s8 b16 o8", "i8 a16 b8 a8 b16 c8 s8 b16 o8"});
    mix(s, .28f, 1.4f, .06f, 0, .62f, .85f, .5f, .22f);
    s.overheads = 900;
}
void indiepop(Stage& s) {
    if (closing(s, Voicing::Open)) return;
    const char l = s.l;
    const bool full = s.peak || l == 's' || l == 'o' || l == 'i', soft = l == 'c' || (l == 'a' && !s.turn && s.bar < 8), up = s.pick(2, 1);
    // A straight, eager beat with the tambourine shaking through every chorus.
    s.kit(Kick, up ? "9...9...9...9..." : s.any({"9..8....9.8.....", "9.......9.8.....", "9.....8.9......."}, 2)); s.kit(soft ? Rim : Snare, "....9.......9...", .95f); if (s.in8 == 7) tumble(s, 2, {Snare, Snare, High, Low}, .82f);
    s.kit(full && !up ? Open : Hat, "8.6.8.6.8.6.8.6.", full ? .72f : .78f); if (full) s.hand(Tamb, "5.5.8.5.5.5.8.5.", .9f); s.hand(Shaker, "4.4.5.4.4.4.5.4.", .5f); if (full) s.hand(Clap, "....7.......7...", .6f); if (s.bar % 8 == 0 && full) s.hit(Crash, 0, .75f);
    s.low(s.any({"1-1-1-1-1-1-1-1-|1-1-1-1-1-1-3-a-", "1--1--1-1-1-5-6-|1--1--1-1-5-3-a-", "1-1-8-1-1-1-5-1-|1-1-8-1-5-5-6-a-"}, 3), 31, .95f, .9f);
    // Two guitars: one rings in open strings, the other keeps the eighths going.
    s.comp(CComp, s.any({"1.2.3.4.3.2.3.4.", "4.3.2.3.4.3.2.1.", "1.3.2.4.3.4.2.3."}, 4), Voicing::Open, 4, 58, 82, .74f, 0, 2.f); s.comp(CComp2, soft ? "X-------X-------" : s.any({"D-D-D-DuD-D-D-Du", "D-d-D-dud-D-D-du"}, 5), Voicing::Guitar, 4, 50, 72, full ? .74f : .5f, 6, .98f);
    s.bed(CPad, Voicing::Open, 4, 57, 80, full ? .62f : .4f, .2f);
    const char* hook = s.any({"5 - 5 - 6 - 5 - 3 - - - 2 - - -|5 - 5 - 6 - 5 - 1' - - - - - . .", "3' - 2' - 1' - 5 - 6 - - - 5 - - -|3' - 2' - 1' - 5 - 3 - - - - - . .", "1' - - 5 - - 6 - - 5 - - 3 - 5 -|1' - - 5 - - 6 - - 2' - - 1' - - -"}, 6);
    if (l == 'i' || l == 'o' || l == 's') s.line(CLead, hook, 69, {.v = .88f, .gate = .97f, .own = false}); if (full || s.in4 == 3) s.line(CArp, s.any({"1' . 5 . 3' . 5 . 1' . 5 . 3' . 2' .", "5 . 1' . 2' . 3' . 5' . 3' . 2' . 1' ."}, 7), 74, {.onChord = true, .v = .54f, .gate = 1.3f});
    Tune t{.cells = {"x-x-x-x-X---x-x-", "..x-x-x-X-----x-", "X---x-x-x-x-X---", "x-x-X---x-x-X---"}, .lo = 60, .hi = 82, .centre = 69, .v = .82f, .gate = .97f, .leap = 2, .grace = .4f, .salt = 1};
    if (l == 'a' || l == 'p' || l == 'c') s.sing(CLead, t); if (s.peak) { t.salt = 2; t.centre = 73; t.v = .92f; t.under = -2; t.second = CCounter; t.cells = {"X---x-x-X-------", "x-x-X-x-X---x-x-", "X-x-X-x-X-------"}; s.sing(CLead, t); }
    if (l == 'p' && s.last) s.stop(3, {CSnare});
}

#define SCENES_STREET {"rap", rapBand, rap}, {"westcoastrap", westcoastBand, westcoastrap}, {"jazzrap", jazzrapBand, jazzrap}, {"newjackswing", newjackBand, newjackswing}, {"triphop", triphopBand, triphop}, \
    {"vaporwave", vaporwaveBand, vaporwave}, {"reggaeton", reggaetonBand, reggaeton}, {"indiepop", indiepopBand, indiepop},
