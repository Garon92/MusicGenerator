// Cairo, Istanbul, Mumbai, Jakarta, Taipei, Tokyo and Seoul.

// ---------------------------------------------------------------- Arabic pop
void arabpopBand(Style& s) {
    tempo(s, 94, 112, 126); feel(s, 0, 0, .14f, 0);
    drumkit(s, {{"909", 2}, {"electro", 1}, {"deep", 1}});
    cast(s, {{RBass, {{"bass_moog", 2}, {"bass_finger", 1}}},
             {RComp, {{"oud", 2}, {"gtr_nylon", 1}, {"saz", 1}}},
             {RComp2, {{"synth_stab", 1}, {"accordion", 1}}},
             {RArp, {{"strings_pizz", 1}, {"oud", 1}}},
             {RPad, {{"strings_synth", 1}}},
             {RLead, {{"violin", 2}, {"flute", 2}, {"accordion", 1}, {"lead_square", 1}}},
             {RStab, {{"strings", 1}}}});
    reply(s, {{"violin", 1}, {"oud", 1}});
    charts(s, {"phrygian i bII i bvii", "minor i bVII bVI V7", "harmonic i iv V7 i", "phrygdom I bII I bvii", "minor i iv bVII bIII", "phrygian b: bII bIII bII i", "harmonic b: iv i V7 i"});
    plan(s, {"i8 a16 p4 b16 s8 a8 b16 k8 b8 o4", "i8 b8 a16 b16 s8 k8 b16 o8", "i4 a8 b8 a8 p4 b8 s16 b16 o4"});
    mix(s, .26f, 1.2f, .16f, .12f, .7f, .9f, .5f, .2f);
}
void arabpop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, bare = l == 'k', open = l == 'i' && s.bar < s.bars / 2;
    const bool saidi = s.pick(2, 1);
    // Darbuka: maqsum or saidi, dum and tek with rolls between. The kick only doubles the dum.
    s.hand(Doum, saidi ? "9.....9.9......." : "9.......9.......", bare || open ? 1.1f : .95f);
    s.hand(Tek, saidi ? "..8.......5.8.55|..8.....5.558.55" : "..8...8..55.8..5|..8...8.55558.55", bare || open ? 1.1f : .95f);
    if (!open) s.hand(Jingle, "7.547.547.547.54", .75f);
    if (!open && !bare) {
        s.kit(Kick, full ? "9...8...9...8..." : "9.....5.9...7...");
        s.kit(Clap, full ? "....8..6....8.6." : "....7.......7...", .9f, 2);
        s.kit(Hat, "..6...6...6...6.", .85f);
        if (full) s.hand(Tamb, "..7...7...7...7.", .6f);
    }
    if (s.last && l != 'o') { s.hand(Tek, "........7.777777", 1); if (full) clear(s, CKick, 3); }
    if (!open && !bare) s.low(full ? s.any({"1..1..1-1..1..5-|1..1..1-1.3.5.a.", "1--1--5-1---h-w-"}, 2) : "1-----5-1---5---|1-----5-1---a---", 31, .9f, .75f);
    // The oud keeps one low riff; the string section answers in unison, never in chords.
    s.line(CComp, s.each({"1 . 1 2 3 . 2 1 . 1 7, . 1 . . .|1 . 1 2 3 . 4 3 2 . 1 7, 1 . . .", "5 . 4 3 . 4 5 . 3 . 2 1 2 . . .|5 . 4 3 . 4 5 . 3 2 1 7, 1 . . .", "1 1 . 1 . 2 3 . 2 2 . 2 . 1 7, ."}, 3), 53, {.v = full ? .62f : .76f, .gate = .8f});
    if (full) s.comp(CComp2, "..T...T...T...T.", Voicing::Triad, 3, 57, 74, .52f);
    const char* lazma = s.each({"5 5 6 5 4 3 4 5 4 . 3 . 2 . 1 .|5 5 6 5 4 3 2 3 1 . . . . . . .", "1' . 7 6 5 . 6 7 1' . 7 6 5 4 3 .|1' . 7 6 5 . 4 3 2 . 3 2 1 . . .", ". 1 2 3 4 . 3 . 5 4 3 4 3 2 1 .|. 1 2 3 4 . 5 . 4 3 2 3 1 . . ."}, 4);
    const bool strings = l == 'i' || l == 's' || (l == 'a' && s.in4 == 3) || (full && s.in4 >= 2);
    if (strings) { s.line(CStab, lazma, 67, {.v = .86f, .gate = .8f}); s.line(CPad, lazma, 79, {.v = .6f, .gate = .85f}); }
    Tune t{.cells = {"..x.x-x-X---x.x.", "x-x.X-----x.x.x-", "..X-x.x.x-x-X---"}, .lo = 60, .hi = 81, .centre = 67, .v = .8f, .gate = .95f, .grace = .75f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (full && s.in4 < 2) { t.salt = 2; t.centre = 72; t.v = .88f; t.cells = {"X---x-x-X-x-x-..", "x.x-X---x.x-X-..", "X-x-x-X---x-x---"}; s.sing(CLead, t); }
    if (l == 's' || bare) { t.salt = 3; t.leap = 3; t.cells = {"X-xxx-x.xxxxX---", "xxx.x-xxX-..x.xx", "X-----xxxxx.X---"}; s.sing(CLead, t); }
    if (full && s.turn) s.line(CArp, "1' . 5 . 1' . 3' . 1' . 5 . 3 . 5 .", 67, {.onChord = true, .v = .55f, .gate = .5f});
    if (l == 'p') { s.bed(CPad, Voicing::Octaves, 2, 58, 79, .6f, .8f); if (s.last) s.stop(2, {CPerc}); }
}

// ---------------------------------------------------------------- Turkish pop
void turkishpopBand(Style& s) {
    tempo(s, 98, 112, 126); feel(s, 0, 0, .12f, 0);
    drumkit(s, {{"trance", 2}, {"909", 1}, {"wave", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_pluck", 1}}},
             {RComp, {{"saz", 2}, {"gtr_clean", 1}}},
             {RComp2, {{"synth_stab", 2}, {"gtr_funk", 1}}},
             {RArp, {{"arp_saw", 1}, {"saz", 1}}},
             {RPad, {{"strings_synth", 1}, {"pad_warm", 1}}},
             {RLead, {{"clarinet", 2}, {"trumpet", 2}, {"violin", 2}, {"flute", 1}}},
             {RStab, {{"strings", 1}}}});
    reply(s, {{"violin", 1}, {"saz", 1}});
    charts(s, {"minor i bVII bVI bVII", "minor i iv bVII bIII", "phrygdom I bII I bvii", "harmonic i bVI iv V7", "minor i bVI bVII i", "minor iv i bVII i", "harmonic i V7 iv i", "minor b: bVI bVII i i", "phrygian i bII bIII bII"});
    plan(s, {"i8 a16 p8 b16 s8 a8 p4 b16 o8", "i8 b8 a16 b16 k8 u4 d16 o4", "i4 a16 p4 b8 s8 a8 k8 b16 o4"});
    mix(s, .22f, 1.1f, .18f, .24f, .7f, .9f, .55f, .28f);
}
void turkishpop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, bare = l == 'k', build = l == 'u' || l == 'p', open = l == 'i' && s.bar < 2;
    if (!open && !bare) {
        s.kit(Kick, build ? "8...8...8...8..." : "9...9...9...9...|9...9...9...9.5.");
        s.kit(Clap, "....8.......8...|....8.......8..5", 1, 2);
        s.kit(full ? Open : Hat, "..7...7...7...7.", .85f);
        s.kit(Hat, "5.555.555.555.55", .6f);
    }
    // Darbuka and davul: düm on one, tek-a around it.
    s.hand(Doum, s.any({"9.....7.9.......", "9..7....9...7..."}, 1), bare || open ? 1.1f : .8f);
    s.hand(Tek, s.any({"..5.8.55..5.8.55|..5.8.55.5558.55", "...58..5..558..5"}, 1), bare || open ? 1.1f : .9f);
    if (full || bare) s.hand(Jingle, "7.557.557.557.55", .75f);
    if (s.last && !open) s.hand(Tek, "........66668888", 1);
    if (!open && !bare) s.low(full ? "..1...1...1...1.|..1...1...3...a." : s.any({"1..1..1.1..1..h.", "1-..1-..1-..5-a-"}, 2), 30, .92f, .7f);
    // The saz strums its drone string between the notes of the riff.
    const std::string riff = s.pick(2, 6) ? s.riff({"xxxxxxxxxxxxxxx.", "x.xxx.xxx.xxx.x.", "xx.xxx.xxx.xx.x."}, "7, 1 2 3 4 5", 3) : s.each({"1 5 1 5 3 5 2 5 1 5 7, 5 1 5 5 .|1 5 1 5 3 5 4 5 3 5 2 5 1 5 5 .", "5 5 4 5 3 5 4 5 2 5 3 5 1 5 . .|5 5 4 5 3 5 4 5 6 5 4 3 2 1 . .", "1 . 1 2 3 . 3 4 5 . 4 3 2 . 1 .|1 . 1 2 3 . 3 2 1 . 7, . 1 . . ."}, 3);
    s.line(CComp, riff, 57, {.v = full ? .7f : .8f, .gate = .7f});
    if (full) s.comp(CComp2, "..T...T...T...T.|..T...T...T..TT.", Voicing::Triad, 4, 58, 76, .62f);
    // Bowed strings: long slides into the beat, always one line in octaves.
    const char* answer = s.each({". . 5 . 6 5 4 5 /3' . 2' 1' 7 . 6 5|. . 5 . 6 5 4 3 2 . 3 2 1 . . .", "\\1' - - 7 6 . 5 . 6 7 6 5 4 . 3 .|\\1' - - 7 6 . 5 . 4 . 2 . 1 . . .", "5 6 5 4 5 . . . 4 5 4 3 4 . . .|3 4 3 2 3 . . . 2 3 2 7, 1 . . ."}, 4);
    if (l == 'i' || l == 's' || (l == 'a' && s.in4 == 3) || (full && s.in4 >= 2)) { s.line(CStab, answer, 67, {.v = .9f, .gate = .9f}); if (full || l == 's') s.line(CPad, answer, 79, {.v = .55f, .gate = .9f}); }
    Tune t{.cells = {"x-x.x-X---x.x-..", "..x-x.x-X-----x.", "X---x.x.x-x-X-.."}, .lo = 59, .hi = 81, .centre = 67, .v = .82f, .gate = .94f, .grace = .8f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (full && s.in4 < 2) { t.salt = 2; t.centre = 72; t.v = .9f; s.sing(CLead, t); }
    if (l == 's' || bare) { t.salt = 3; t.leap = 3; t.cells = {"X---xxxxx.x.X---", "xx.xxx.xX-xxx.x.", "X-----x.xxx-X---"}; if (l != 's' || s.in8 >= 4) s.sing(CLead, t); }
    if (full && s.bar >= 8) { s.line(CArp, "1 1 1' 1 5 1 1' 1 1 1 1' 1 7 1 5 1", 57, {.onChord = true, .v = .5f, .gate = .5f}); }
    if (build) { s.bed(CPad, Voicing::Open, 3, 55, 76, .6f, .8f); s.kit(Snare, s.last ? "6.6.6.6.66667788" : "5...5...5...5...", .8f); if (s.last) s.stop(2.5f, {CPerc}); }
}

// ---------------------------------------------------------------- filmi
void filmiBand(Style& s) {
    tempo(s, 92, 106, 128); feel(s, 0, .06f, .2f, 0);
    drumkit(s, {{"electro", 2}, {"909", 1}, {"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_finger", 1}, {"bass_moog", 2}}},
             {RComp, {{"gtr_steel", 1}, {"harmonium", 2}}},
             {RComp2, {{"gtr_nylon", 1}, {"synth_stab", 1}}},
             {RArp, {{"sitar", 2}, {"strings_pizz", 1}}},
             {RPad, {{"strings", 2}}},
             {RLead, {{"violin", 4}, {"flute", 2}, {"sitar", 1}, {"voice_ooh", 1}}},
             {RStab, {{"strings", 1}}}});
    reply(s, {{"violin", 1}, {"sitar", 1}});
    charts(s, {"minor i bVII bVI bVII", "minor i iv bVII bIII", "phrygian i bII bvii i", "dorian i7 IV i7 IV", "harmonic i iv V7 i", "major I ii V I", "minor b: bVI bVII i i", "mixolydian I bVII IV I"});
    plan(s, {"i8 b8 a16 b16 s16 a8 b16 o4", "i8 a8 b16 s8 a8 p4 b16 k8 b8 o4", "i4 b8 s8 a16 b16 s8 k4 b16 o4"});
    mix(s, .3f, 1.5f, .16f, .06f, .64f, .9f, .5f, .18f);
}
void filmi(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, inter = l == 's', bare = l == 'k', open = l == 'i' && s.bar < 2;
    const bool bhangra = s.pick(3, 1) == 0;
    // Keherwa on tabla and dholak: dha ge na ti, na ke dhin na. A dhol swings it for bhangra.
    if (!open) {
        if (bhangra) {
            s.hand(Ghe, "9..6..9...6.9..6", 1); s.hand(Na, "8...7.8...7.8...", .95f);
            s.hand(Tek, "..66..66..66..66", .6f);
        } else {
            s.hand(Ghe, "9.6.....5...9...|9.6.....5...9.7.", 1); s.hand(Na, "8...9...8.....9.", .95f);
            s.hand(Tun, "............8...", .8f); s.hand(Te, "..5.6.55..5.5.55", .85f); s.hand(Ke, "..........6..5..", .85f);
        }
        if (s.last || s.in8 == 7) { s.hand(Bend, "........9..9..9.", 1); s.hand(Na, "........8.88.888", .8f); }
        s.hand(Jingle, "6.546.546.546.54", full ? .8f : .6f);
    }
    if (full || inter || l == 'p') {
        s.kit(Kick, bhangra ? "9..5..8...5.8..." : "9...7...9...7...", .9f);
        s.kit(full ? Clap : Rim, "....8.......8...|....8.......8.5.", .9f, 2);
        s.kit(Hat, "..6...6...6...6.", .7f);
    }
    if (!open && !bare) s.low(s.any({"1-----5-1---5---|1-----5-1---h-a-", "1--1..1-..1-5---|1--1..1-..5-3-a-", "1---..1-3---5---|1---..1-5---a---"}, 2), 31, .86f, .86f);
    s.comp(CComp, s.pick(2, 3) ? "x...x...x...x..." : "..x...x...x...x.", Voicing::Triad, 3, 55, 72, full ? .5f : .58f, 5, .8f);
    if (l == 'a') s.comp(CComp2, "r...d.u.r...d.u.", Voicing::Open, 4, 48, 69, .5f, 6);
    // The orchestra: one furious unison run between the lines, chords only under the refrain.
    const char* run = s.each({"5 6 5 4 3 4 5 6 1' 7 6 5 4 3 2 1|5 6 5 4 3 4 5 6 1' . 1' . 1' . . .", "1' 7 6 5 6 5 4 3 4 3 2 1 2 3 4 5|1' 7 6 5 6 5 4 3 1 . 5 . 1' . . .", ". . 1 2 3 4 5 6 7 1' 2' 3' 2' 1' 7 6|5 . 6 5 4 . 5 4 3 . 2 . 1 . . ."}, 4);
    if ((l == 'a' && s.in4 == 3) || (l == 'i' && !open) || (inter && s.in8 < 4) || (full && s.in8 == 7)) { s.line(CStab, run, 67, {.v = .88f, .gate = .8f}); }
    if (full) s.bed(CPad, Voicing::Open, 4, 55, 81, .5f, .3f);
    else if (l == 'p' || bare) s.bed(CPad, Voicing::Octaves, 2, 55, 79, .56f, .7f);
    Tune t{.cells = {"..x-x.x-X---x.x.", "x-x.x-X-----x-..", "X---x.x-x-x-X---"}, .lo = 62, .hi = 84, .centre = 69, .v = .82f, .gate = .97f, .grace = .85f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 74; t.v = .9f; t.under = -2; t.second = CCounter; t.cells = {"X-x-x---X-x-x-..", "x-x-X---x-x-X---", "X---x-x-X---x-x-"}; if (s.in8 != 7) s.sing(CLead, t); }
    if (inter && s.in8 >= 4) s.sing(CArp, {.cells = {"x.xxx.x.xxx.X-..", "xx.xxx.xX---xxx.", "X-xxxxx.x.xxX---"}, .lo = 58, .hi = 81, .centre = 67, .v = .86f, .gate = .9f, .leap = 3, .grace = .8f, .salt = 3});
    if (bare) { t.salt = 4; t.cells = {"X-------x-x-X---", "x---X-------x-x-"}; s.sing(CLead, t); }
    if (full && s.vary(2, 5)) s.line(CArp, "1' . 1' 5 . 1' . 5 1' . 1' 5 3' . 1' .", 64, {.onChord = true, .v = .5f, .gate = .6f});
    if (s.last && l != 'i' && !bare) s.stop(3, {CPerc, CStab});
}

// ---------------------------------------------------------------- dangdut
void dangdutBand(Style& s) {
    tempo(s, 118, 135, 148); feel(s, 0, 0, .22f, 0);
    drumkit(s, {{"kit_rock", 2}, {"electro", 1}});
    cast(s, {{RBass, {{"bass_finger", 3}, {"bass_pick", 1}}},
             {RComp, {{"gtr_funk", 2}, {"gtr_clean", 1}}},
             {RComp2, {{"organ", 2}, {"strings_synth", 1}}},
             {RArp, {{"cavaquinho", 1}, {"gtr_clean", 1}}},
             {RPad, {{"strings_synth", 1}}},
             {RLead, {{"flute", 4}, {"gtr_lead", 1}, {"violin", 1}}},
             {RStab, {{"brass_synth", 1}, {"strings_synth", 1}}}});
    reply(s, {{"flute", 1}, {"violin", 1}});
    charts(s, {"harmonic i iv V7 i", "minor i bVII bVI V7", "minor i iv bVII bIII", "harmonic i i V7 i", "phrygian i bII bvii i", "harmonic b: iv i V7 i", "minor s: i bVII i bVII"});
    plan(s, {"i8 a16 b16 s8 a8 b16 s8 b8 o4", "i8 b8 a16 s16 b16 k8 b8 o4", "i4 a8 b8 s8 a16 b8 s8 b16 o4"});
    mix(s, .22f, 1.f, .12f, 0, .68f, .85f, .5f, .15f);
}
void dangdut(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak, solo = l == 's', bare = l == 'k', open = l == 'i' && s.bar < 1;
    // Kendang: "dang" on four, "dut" bends into the next one.
    if (!open) {
        s.hand(Bend, s.any({"9.....7.8.......", "9.....7.....7..."}, 1), 1.08f);
        s.hand(Tun, s.any({"............9.9.", "........7.....9."}, 1), 1);
        s.hand(Na, "..6.8.6...6.8...|..6.8.6..66.8.66", .85f);
        s.hand(Te, solo || full ? "...5..55...5..55" : "...4...4...4...4", .8f);
        if (s.in4 == 3) { s.hand(Ghe, "..........8..8.8", .95f); s.hand(Na, "........8.88.88.", .9f); }
        s.hand(Jingle, "6.456.456.456.45", .7f);
        if (!bare) { s.kit(Kick, "9.......9.......|9.......9.....6.", .8f); s.kit(Snare, full || solo ? "....7.......7..." : "................", .8f); s.kit(Hat, "6.4.6.4.6.4.6.4.", .6f); }
        if (s.bar == 0 && (full || solo)) s.hit(Crash, 0, .7f);
    }
    if (!open) s.low(s.any({"1---..5-1---..5-|1---..5-3-2-1-a-", "1---5---1---5-6-|1---5---1-2-3-a-", "1-----5-8---5-3-|1-----5-1---5-a-"}, 2), 31, .92f, .86f);
    if (!open && !bare) {
        s.comp(CComp, s.any({"..T...T...T...T.", "..T.u.T...T.u.T."}, 3), Voicing::Triad, 3, 57, 76, .66f, 4);
        s.comp(CComp2, full ? "..t...t...t...t." : "X---------------", Voicing::Triad, 3, 57, 74, full ? .5f : .42f);
    }
    // Suling with turns on every long note; mandolin tremolo; a guitar that wants to be a rock star.
    Tune t{.cells = {"x.x-x.x-X---x.x.", "..x-x.x.X-x-X---", "X-x.x-x-X---..x."}, .lo = 64, .hi = 88, .centre = 72, .v = .84f, .gate = .95f, .grace = .85f, .salt = 1};
    if (l == 'i' || (l == 'a' && s.in4 == 3)) { t.salt = 5; t.centre = 77; t.cells = {"xxxxx.x.xxx-X---", "x.xxx-xxX-xxX---"}; s.sing(CLead, t); }
    else if (l == 'a') s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 75; t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (solo) { t.salt = 3; t.leap = 3; t.gate = .8f; t.cells = {"xxx.xxx.X-xxxxx.", "x.xxxxx.xxx.X---", "X-xxx.xxxxxxX-.."}; s.sing(CLead, t); }
    if (l == 'a' && s.in4 % 2) s.line(CArp, "5 5 5 5 1' 1' 1' 1' 3' 3' 3' 3' 1' 1' 1' 1'", 67, {.onChord = true, .v = .6f, .gate = .7f});
    if (full || solo) s.comp(CStab, s.in4 == 3 ? "T..T..T.....T.T." : "................", Voicing::Triad, 4, 58, 76, .78f);
    if (bare || l == 'o') s.bed(CPad, Voicing::Open, 3, 55, 76, .5f);
    if (s.last && l != 'o') s.stop(3, {CPerc});
}

// ---------------------------------------------------------------- Hindustani classical
void hindustaniBand(Style& s) {
    tempo(s, 72, 84, 98); feel(s, 0, 0, .3f, 0);
    s.metres = {{4, 1}};
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RComp, {{"tanpura_live", 1}}},
             {RArp, {{"sitar_live", 1}}},
             {RLead, {{"sitar_live", 4}, {"flute", 2}, {"harmonium", 1}, {"violin", 1}}},
             {RPad, {{"harmonium", 1}}}});
    s.reply.clear();
    charts(s, {"lydian I I I I", "phrygian i i i i", "dorian i i i i", "mixolydian I I I I", "phrygdom I I I I", "harmonic i i i i"});
    plan(s, {"i12 a16 b8 s16 b8 s8 d24 e4", "i8 a16 s16 b8 s16 d24 e4", "i8 a8 b16 s16 b8 d24 e4"});
    mix(s, .3f, 2.1f, .04f, 0, .62f, .7f, .25f, .02f);
    s.kind = LeadKind::Drift;
    s.rubato = .2f;
}
void hindustani(Stage& s) {
    const char l = s.l;
    const bool alap = l == 'i', jhala = l == 'd', drut = l == 'b' || l == 's' || jhala, strings = s.is(CLead, "sitar_live");
    // Tanpura: pa, sa, sa, low sa, at its own pace. Never stops, not even for the cadence.
    if (s.on(CComp)) {
        const int sa = registerAt(s.home(), 47);
        const float v = alap ? .62f : .48f;
        Rng free(combine(s.seed, 60 + (uint64_t)s.passed));
        for (int i = 0; i < 4; ++i) s.put(CComp, (float)i, 2.4f, (float)(i == 0 ? sa - 5 : i == 3 ? sa - 12 : sa), v * (i == 3 ? 1.1f : 1.f), i ? 90.f * free.f() : 0);
    }
    if (l == 'e' && s.bar >= s.bars - 2) {
        if (s.bar == s.bars - 2) { s.hand(Ghe, "9...............", 1.1f); s.hand(Na, "9...............", 1); s.put(CLead, 0, 6, (float)nearestInMask(67, 1u << mod(s.home(), 12)), .9f); }
        return;
    }
    // Between its phrases the sitar strikes the high open strings.
    auto chikari = [&](std::string_view grid, float v) {
        if (!strings) return;
        const int sa = registerAt(s.home(), 72);
        s.steps(grid, s.bar, [&](char k, float at, float) {
            const float t = s.time(at);
            for (auto& n : s.o.notes) if (n.ch / 2 == CLead && std::abs(n.beat - t) < .2f) return;
            s.put(CArp, at, .24f, (float)sa, v * s.force(k));
        });
    };
    if (l == 'e' || drut) {
        // Teental at double speed, sixteen beats in two bars. The bass drum leaves the third quarter empty.
        s.hand(Na, "9.7.7.8.9.7.7.8.|8.6.6.8.8.7.7.9.", .95f);
        s.hand(Ghe, "9...8.8.8...8.8.|..........8.8.9.", 1);
        s.hand(Bend, "..8.......8.....|..............7.", .9f);
        s.hand(Tun, "..5.5.....5.5...|..6.6.....5.5...", .8f);
        s.hand(Te, jhala ? ".6.6.6.6.6.6.6.6" : s.any({"...4...5...4.5.5", ".4...4...4...5.5"}, 7), .85f);
        s.hand(Ke, "...5.......5.5..|...........5.5..", .8f);
        if (s.in8 == 7 || s.last) {   // tihai: the same phrase three times, landing on the next one
            s.rest({CPerc}); s.hand(Na, "8.88..8.88..8.88", 1); s.hand(Ghe, "9....9....9....9", 1); s.hand(Te, "..6.6..6.6..6.6.", .8f);
        }
    } else if (!alap) {
        // Theka: dha dhin dhin dha, dha dhin dhin dha, dha tin tin ta, ta dhin dhin dha, with a run of small strokes in between.
        const bool khali = s.in4 == 2;
        s.hand(Na, khali ? "8...6...6...8..." : "9...7...7...8...", .95f);
        s.hand(Ghe, khali ? "................" : s.in4 == 3 ? "....8...8...9..." : "9...8...8...8...", 1);
        s.hand(Tun, khali ? "....7...7......." : "....6...6.......", .8f);
        if (s.in4 == 3) s.hand(Bend, "......7.......8.", .95f);
        s.hand(Te, s.any({"..5.5...5.5...55|..5.5.5...5.5.5.", "...55..5..55..5.|..5..55..55.5.55"}, 7), .75f);
        if (!khali) s.hand(Ke, "......4.......4.|..4.......4.4...", .75f);
        if (s.in8 == 7 || s.last) { s.rest({CPerc}); s.hand(Na, "8.88..8.88..8.88", 1); s.hand(Ghe, "9....9....9....9", 1); s.hand(Te, "..6.6..6.6..6.6.", .8f); }
    }
    const int c = alap ? 60 : 64;
    if (alap) {
        // Unmeasured: long notes approached by a glide, more of the register in every breath.
        const int climb = s.bar * 4 / std::max(1, s.bars);
        s.sing(CLead, {.cells = {"X-------..x---X-", "..x-X---------..", "X-----x---X-----", "x---X-------...."}, .lo = 50 + climb, .hi = 72 + climb * 3, .centre = c - 6 + climb * 3, .v = .8f, .gate = 1.f, .leap = 2, .grace = 1.f, .salt = 1 + climb});
        if (s.in2()) chikari("..........6...55", .8f);
        return;
    }
    if (l == 'a' || l == 'b' || l == 'e') {
        // The gat, its first phrase leaning into the downbeat of the cycle.
        const std::vector<const char*> gat = l == 'b' ? std::vector<const char*>{"x.x.xxx.x.x.X-x.", "X-x.x.xxx.x.X---", "xxx.x.x.X-x.x.x."} : std::vector<const char*>{"x-x.x-x-X---x-x-", "X---x.xxx-x-X---", "x-xxx-x-X-----x."};
        s.sing(CLead, {.cells = gat, .lo = 55, .hi = 81, .centre = l == 'b' ? 71 : c, .v = .86f, .gate = .97f, .leap = 2, .grace = .9f, .salt = 2});
        if (s.on(CPad) && l == 'b' && !strings) s.sing(CPad, {.cells = gat, .lo = 55, .hi = 81, .centre = 71, .v = .5f, .gate = .97f, .leap = 2, .salt = 2});
        chikari(l == 'b' ? ".6.6.6.6.6.6.6.6" : "..6..6.5..6..6.5", .74f);
    }
    if (l == 's' || jhala) {
        const bool call = s.in4 < 2;
        if (!jhala || call) s.sing(CLead, {.cells = {"xxxxxxxxxxxxX---", "x.xxxxxxx.xxxxX-", "xxxx..xxxxxxxxX-", "X-xxxxxxxxxxxxxx"}, .lo = 55, .hi = 84, .centre = 68 + (s.bar / 4) % 3 * 2, .v = .88f, .gate = .9f, .leap = 1, .grace = .4f, .salt = 3 + s.bar / 4});
        // Jhala: the melody string against the ringing high tonic.
        if (jhala && !call) s.line(CArp, s.any({"1 1' 1' 1' 2 1' 1' 1' 3 1' 1' 1' 2 1' 1' 1'|3 1' 1' 1' 4 1' 1' 1' 5 1' 1' 1' 3 2 1 .", "5 1' 1' 1' 4 1' 1' 1' 3 1' 1' 1' 2 1' 1' 1'|3 1' 1' 3 1' 1' 3 1' 2 1' 1' 2 1' 1' 1 ."}, 4), 64, {.v = .86f, .gate = .85f});
        chikari("..5.5...5.5...55", .7f);
    }
}

// ---------------------------------------------------------------- city pop
void citypopBand(Style& s) {
    tempo(s, 98, 108, 120); feel(s, 0, .10f, .2f, 2);
    drumkit(s, {{"wave", 2}, {"kit_rock", 2}});
    cast(s, {{RBass, {{"bass_pick", 2}, {"bass_finger", 1}}},
             {RComp, {{"rhodes", 2}, {"piano_bright", 1}, {"clav", 1}, {"fm_piano", 1}}},
             {RComp2, {{"gtr_funk", 1}}},
             {RArp, {{"fm_bell", 1}, {"gtr_clean", 1}}},
             {RPad, {{"strings", 2}, {"strings_synth", 1}}},
             {RLead, {{"sax_alto", 2}, {"gtr_valve", 1}, {"trumpet", 1}, {"flute", 1}, {"lead_square", 1}}},
             {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"flute", 1}, {"trumpet", 1}});
    charts(s, {"major IVmaj7 III7 vi7 I7", "major IVmaj7 V iii7 vi7", "major ii9 V13 Imaj7 VI7", "major Imaj7 iv6 iii7 VI7", "minor i7 iv7 bVII7 bIIImaj7", "major b: IVmaj7 III7 vi7 v7,I7", "major p: ii7 iii7 IVmaj7 V7sus4", "major c: bVImaj7 bVII Imaj7 Imaj7"});
    plan(s, {"i8 a16 p4 b16 s8 a8 p4 b16 c8 b16 o4", "i8 b8 a16 p4 b16 s16 k4 b16 o4", "i4 a16 b16 a8 p4 b8 c8 s8 b16 o4"});
    mix(s, .22f, 1.2f, .1f, .04f, .7f, .9f, .5f, .18f);
}
void citypop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak || l == 's', soft = l == 'c' || l == 'k', open = l == 'i' && s.bar < 2;
    // Dry studio drums, straight hats with an open one at the end of every other bar.
    if (!open && !(l == 'k')) {
        s.kit(Kick, s.any({"9.....6.7.6.....|9.....6.7..6..5.", "9..5..7...7.....|9..5..7...7..5..", "9...7...9...7...|9...7...9.6.7..5"}, 1));
        s.kit(Snare, "....9..2.2..9...|....9..2.2..9..4");
        s.kit(Hat, soft ? "6...5...6...5..." : full ? "7.547.5.7.547.5.|7.5.7.547.5.7..." : "7.5.7.5.7.5.7.5.|7.5.7.547.5.7.5.", .85f);
        if (s.in2() && !soft) s.kit(Open, "..............6.", .8f);
        if (full) { s.hand(Conga, "..5..5.7..5..6.7", .6f); s.hand(Tamb, "....6.......6...", .7f); }
        if (s.last) { clear(s, CSnare, 3); tumble(s, 3, {High, High, Low, Floor}, .86f); }
        if (s.bar == 0 && full) s.hit(Crash, 0, .8f);
    }
    // The bass line is the second melody: octaves, ghosts and chromatic pick-ups.
    if (!open) s.low(s.any({"1.x8..1.1.x8..5a|1.x8..1.1.8x7.5a", "1-1.x85.1-.1x.35|1-1.x85.6-.5x.3a", "1..18.51..x18.5a|1..18.53..x54.3a", "1-.1..5.1-81..56|1-.1..5.4-41..3a"}, 2), 29, .92f, .7f);
    s.comp(CComp, s.each({"X-----x-..T-..x-", "..X-..T...x---T.", "X--x--..X--x--T."}, 3), Voicing::Rootless, 4, 53, 74, full ? .62f : .7f, 3);
    // Muted sixteenths on the guitar, opened on two accents.
    if (!soft && !open) s.comp(CComp2, s.any({"..mT..m...mT..mT", "..T..mT...T..mT.", "m..T..T.m..T..T."}, 4), Voicing::Rootless, 3, 62, 81, full ? .66f : .54f, 3);
    if (l == 'p' || soft || s.peak) s.bed(CPad, Voicing::Open, 4, 57, 81, l == 'p' ? .58f : .46f, l == 'p' ? .6f : .2f);
    if (s.peak && s.in4 == 3) s.line(CPad, "5 6 7 1' 2' 3' 4' 5' 6' . 5' . 3' . . .", 67, {.v = .74f, .gate = .8f});
    if (l == 'i' || (l == 'a' && s.in8 >= 4)) s.line(CArp, s.any({"5' . . 3' . . 2' . . 1' . . 5 . . .", ". . 3' . 5' . . 2' . . 3' . 7 . . ."}, 5), 67, {.onChord = true, .v = .52f, .gate = .8f});
    if (s.peak || l == 'i') s.comp(CStab, s.any({"................|..........T.T.T.", "T..T............|............T.T.", "......T.T.......|......T.T...T..."}, 6), Voicing::Triad, 4, 60, 79, .82f);
    Tune t{.cells = {"..x.x-x.X---x-x.", "x-x.X-..x.x-X---", "..X---x.x-x-X-.."}, .lo = 60, .hi = 81, .centre = 67, .v = .8f, .gate = .9f, .grace = .3f, .salt = 1};
    if ((l == 'a' && s.in4 < 3) || l == 'p' || l == 'c') s.sing(CLead, t);
    if (s.peak) { t.salt = 2; t.centre = 72; t.v = .88f; t.cells = {"X--x--x-X---x-x-", "x-x-X---x.x-X---", "X---x.x-x-X-x---"}; s.sing(CLead, t); }
    if (l == 's' || (l == 'i' && !open)) { t.salt = 3; t.leap = 3; t.grace = .5f; t.cells = {"x.xxx-X---x.xxx.", "..xxx.x-X-----x.", "xxx.x-xxX-..x.x."}; s.sing(CLead, t); }
    if (l == 'p' && s.last) s.stop(3);
}

// ---------------------------------------------------------------- K-pop
void kpopBand(Style& s) {
    tempo(s, 100, 122, 136); feel(s, 0, 0, .08f, 0);
    drumkit(s, {{"trap", 2}, {"electro", 2}, {"909", 1}});
    cast(s, {{RBass, {{"bass_saw", 2}, {"bass_moog", 1}, {"bass_dirt", 1}}},
             {RComp, {{"synth_stab", 2}, {"gtr_funk", 1}, {"brass_synth", 1}}},
             {RComp2, {{"saw_wall", 1}}},
             {RArp, {{"pluck_soft", 1}, {"arp_square", 1}, {"saw_pluck", 1}}},
             {RPad, {{"pad_saw", 1}, {"strings_synth", 1}}},
             {RLead, {{"vocal_cut", 3}, {"lead_square", 1}, {"lead_fm", 1}}},
             {RStab, {{"brass_stab", 1}, {"synth_stab", 1}}}});
    reply(s, {{"voice_ooh", 1}, {"lead_square", 1}});
    charts(s, {"minor i i bVI bVII", "phrygian i bII i i", "dorian i7 i7 IV7 IV7", "minor i iv bVI V", "minor b: bVI bVII i v", "major b: IV V iii vi", "minor p: bVI bVII iv V", "minor d: i i bVI V", "phrygian d: i i bII i"});
    plan(s, {"i4 a8 p8 b8 d8 a8 p8 b8 c8 u4 b8 d16 o4", "i4 b8 a8 p4 b8 d8 s8 c8 u4 d16 b8 o4", "i4 a16 p4 b8 d8 a8 p4 b8 k4 d16 o4"});
    mix(s, .16f, .9f, .16f, .28f, .74f, .95f, .6f, .35f);
}
void kpop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool verse = l == 'a', chorus = l == 'b', outro = l == 'o', dance = l == 'd' || l == 's' || outro, pre = l == 'p' || l == 'u', bridge = l == 'c' || l == 'k', open = l == 'i';
    const bool trap = s.pick(2, 1);
    // Every section has its own drums. The verse is almost naked, the pre-chorus loses its kick, the break hits.
    if (verse) {
        s.kit(Kick, trap ? "9.....7...8.....|9.....7...8..7.." : "9...7..5..8.....|9...7..5..8...6.");
        s.kit(Snare, trap ? "........9......." : "....8.......8...");
        s.kit(Hat, s.bar < 4 ? "..5...5...5...5." : "7.5.7.557.5.7.77", .8f);
        s.hand(WoodH, s.bar >= 4 ? "...6..6....6..6." : "................", .6f);
    } else if (chorus) {
        s.kit(Kick, "9...9...9...9...|9...9...9...9..7");
        s.kit(Clap, "....9.......9...|....9.......9..5"); s.kit(Snare, "....7.......7...", .8f);
        s.kit(Open, "..7...7...7...7.", .85f); s.kit(Hat, "5.555.555.555.55", .7f);
    } else if (dance) {
        s.kit(Kick, s.any({"9..7..9...7.7...|9..7..9...7.7..8", "9.....9.7..9....|9.....9.7..9..77"}, 2));
        s.kit(Snare, "....9.......9...|....9.......9.79"); s.kit(Clap, "....8.......8...", .8f);
        s.kit(Hat, "7.7.7.7777.7.7.7", .85f); s.hand(Cowbell, "..6..6...6..6...", .6f);
    } else if (pre) {
        s.kit(Snare, s.last ? "7.7.7.7.7777...." : s.x() > .5f ? "6...6...6...6..." : "....6.......6...", .85f);
        s.kit(Hat, "5.5.5.5.5.5.5.5.", .7f);
    } else if (l == 'k' || l == 'c') s.kit(Rim, "....6.......6...", .7f);
    if (open) { s.kit(Kick, "9.......7......."); s.kit(Clap, "....7.......7..."); }
    if ((chorus || dance) && s.bar == 0) s.hit(Crash, 0, .85f);
    if (verse) s.low(s.any({"1..1..h.1.......|1..1..h.1...3.w.", "1-....1-..1-....|1-....1-..h-w-..", "1.1...8.1..5....|1.1...8.1..5..a."}, 3), 29, .94f, .6f);
    else if (chorus) s.low("..1...1...1...1.|..1...1...1.1.a.", 29, .92f, .8f);
    else if (dance) s.low(s.any({"1..1..1.b.1.....|1..1..1.b.1...h.", "1.1..81..h1..8..|1.1..81..h1..3b."}, 4), 28, .98f, .66f);
    else if (bridge) s.low("1---------------", 29, .8f, .95f);
    if (verse && s.bar >= 4) s.comp(CComp, "...T..T.........|...T..T...T.....", Voicing::Triad, 3, 57, 74, .66f);
    if (pre || bridge) { s.bed(CPad, Voicing::Open, 4, 53, 79, .56f, .6f); s.line(CArp, "1 . 5 . 1' . 5 . 3' . 1' . 5 . 1' .", 64, {.onChord = true, .v = .56f, .gate = .6f}); }
    if (chorus) { s.comp(CComp2, s.each({"X-.x-.X-.x-.X-x-", "X--X--X--X--X-X-", "..X-..X-..X-..X-"}, 5), Voicing::Triad, 4, 57, 79, .72f, 0, .7f); s.comp(CComp, "..T...T...T...T.", Voicing::Triad, 3, 60, 77, .5f); }
    // The break has a riff instead of chords: brass or a hard synth in one voice.
    if (dance || open) {
        const char* riff = s.any({"1 . 1 . . 3 . 1 . . b5 . 4 . 3 .|1 . 1 . . 3 . 1 . . . . 1 1 . 1", "5 . 4 . 3 . 1 . 5 . 4 . 3 1 . .|5 . 4 . 3 . 1 . 7, . 1 . . . . .", "1' . . 1' . . 7 . 5 . . 4 . 5 . .|1' . . 1' . . 7 . 5 . 4 . 3 . 1 ."}, 6);
        s.line(CStab, riff, 60, {.v = .92f, .gate = .6f}); s.line(CComp, riff, 60, {.v = .6f, .gate = .5f});
    }
    Tune t{.cells = {"x.x.xxx.x.X-....", "..x.x.x.xxX-..x.", "xxx.x.x-..x.X-.."}, .lo = 59, .hi = 79, .centre = 65, .v = .8f, .gate = .66f, .leap = 2, .five = true, .salt = 1};
    if (verse && s.in4 < 3) s.sing(CLead, t);
    if (pre) { t.salt = 4; t.gate = .95f; t.centre = 68 + s.bar / 4 * 2; t.cells = {"X---x---X---x-x-", "x-x-X-----x-X---"}; s.sing(CLead, t); }
    if (chorus) { t.salt = 2; t.centre = 71; t.v = .92f; t.gate = .8f; t.five = false; t.under = -2; t.second = CCounter; t.cells = {"x.x.X-x.x.x.X-..", "X-x-x.x.X---x.x.", "X.X.x-x-X.X.x-.."}; s.sing(CLead, t); }
    if (l == 's' ? s.in4 != 1 : dance && s.in4 == 3) { t.salt = l == 's' ? 6 : 3; t.cells = {"x.xx..x.xx..X-..", "..x.xxx.X-..x.x."}; s.sing(CLead, t); }
    if (bridge) { t.salt = 5; t.gate = 1; t.v = .74f; t.cells = {"X-------x-x-X---", "..x-X-------x-x-"}; s.sing(CLead, t); }
    if (pre && s.last) s.stop(3);
    if (dance && s.in8 == 3) s.stop(3, {CLead});
    if (outro && s.last) s.stop(2);
    if (l == 'c') s.cut(CPad, .4f + .4f * s.x(), .45f + .45f * s.x());
}

// ---------------------------------------------------------------- Mandopop
void mandopopBand(Style& s) {
    tempo(s, 66, 76, 92); feel(s, 0, .05f, .3f, 4);
    drumkit(s, {{"kit_rock", 3}, {"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_flat", 1}}},
             {RComp, {{"piano", 3}, {"piano_soft", 1}}},
             {RComp2, {{"gtr_steel", 1}}},
             {RArp, {{"gtr_clean", 1}, {"guitarra_pt", 1}}},
             {RPad, {{"strings", 1}}},
             {RLead, {{"violin", 1}, {"flute", 1}, {"gtr_lead", 1}, {"piano", 2}, {"sax_alto", 1}}},
             {RStab, {{"gtr_crunch", 1}}}});
    reply(s, {{"violin", 1}, {"cello", 1}});
    charts(s, {"major I V/7 vi iii IV I/3 ii V", "major IV V iii vi ii V I I", "major vi IV V I vi IV ii V", "minor i bVII bVI V7 i bVII bVI V7", "major I I/7 vi vi/5 IV I/3 ii V7", "major b: IV V iii vi ii V I I7", "major p: ii iii IV V"});
    plan(s, {"i4 a16 p4 b16 s4 a8 p4 b16 c8 b8 e4", "i8 a8 b8 a8 p4 b16 s8 b16 e4", "i4 a8 p4 b16 a8 b16 s8 b8 e4"});
    mix(s, .32f, 1.8f, .12f, 0, .6f, .9f, .45f, .12f);
    s.rubato = .1f;
}
void mandopop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak || l == 's', second = l == 'a' && (s.turn > 0 || s.bar >= 8), open = l == 'i' || l == 'c';
    // Piano alone first, a rim and bass in the second half of the verse, the whole band from the refrain on.
    if (full) {
        s.kit(Kick, s.any({"9.....6.7.......|9.....6.7.6...5.", "9......57.6.....|9......57.6..5.."}, 1));
        s.kit(Snare, "....9.......9...|....9.......9..4"); s.kit(s.turn ? Ride : Hat, "7.5.7.5.7.5.7.5.", .8f);
        if (s.bar % 8 == 0) s.hit(Crash, 0, .8f);
        if (s.last || s.in8 == 7) { clear(s, CSnare, 2.5f); tumble(s, 2.5f, {Snare, Snare, High, Low, Floor}, .82f); }
    } else if (second || l == 'p') {
        s.kit(Kick, "8.......7......."); s.kit(Rim, "....7.......7...", .8f); s.kit(Hat, "5.4.5.4.5.4.5.4.", .7f);
        if (l == 'p' && s.last) tumble(s, 2, {Snare, Snare, High, High, Low, Floor}, .8f);
    }
    if (full || second || l == 'p') s.low(full ? s.any({"1-----5-1---5-a-", "1-----1-5---3-a-"}, 2) : "1-------5-----a-", 29, .84f, .94f);
    s.comp(CComp, full ? "X---x---X---x-x-" : s.any({"r-4-3-4-2-4-3-4-", "r-2-3-4-5-4-3-2-", "r---x---2---x---"}, 3), Voicing::Open, 4, 48, 77, full ? .74f : .64f, 3);
    if (full || second) s.comp(CComp2, full ? "D...D.uD.uD.D.u." : "D-------d---u---", Voicing::Guitar, 6, 42, 74, full ? .52f : .44f, 8);
    if (l == 'p' || full || l == 'c') s.bed(CPad, Voicing::Open, 4, 53, 81, full ? .54f : .5f, l == 'p' ? .8f : .3f);
    if (full && s.in4 == 3) s.line(CPad, ". . . . 5 . 6 . 1' . 7 . 1' . 2' .", 72, {.v = .7f, .gate = .95f});
    if (s.peak && s.turn) s.comp(CStab, "X-------X-------", Voicing::Power, 3, 40, 62, .5f, 5);
    Tune t{.cells = {"..x-x-x-X---x-x-", "x-x-X-----x-x-..", "..x-x-X-x---X---", "X---x-x-x-X-----"}, .lo = 58, .hi = 81, .centre = 66, .v = .76f, .gate = .98f, .grace = .35f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (l == 'p') { t.salt = 4; t.centre = 68 + s.bar; s.sing(CLead, t); }
    if (s.peak) { t.salt = 2; t.centre = 73; t.v = .92f; t.leap = 3; t.cells = {"X---x-x-X---x-x-", "x-x-X---x-x-X---", "X-----x-x-x-X---"}; t.under = -2; t.second = s.turn ? CCounter : -1; s.sing(CLead, t); }
    if (l == 's' || open) { t.salt = 3; t.centre = open ? 69 : 75; t.leap = 3; t.v = open ? .74f : .9f; t.cells = {"X---x-xxX-----x-", "x-xxX---x-x-X---", "X-----x-xxx-X---"}; s.sing(CLead, t); }
    if (l == 'a' && s.in4 == 3) s.line(CArp, ". . 5 . 1' . 2' . 3' . . 5' . . 3' .", 64, {.onChord = true, .v = .56f, .gate = .9f});
    if (s.last && l == 'p') s.stop(3.5f, {CKick, CSnare, CCym});
}

#define SCENES_EAST \
    {"arabpop", arabpopBand, arabpop}, {"turkishpop", turkishpopBand, turkishpop}, {"filmi", filmiBand, filmi}, {"dangdut", dangdutBand, dangdut}, \
    {"hindustaniclassical", hindustaniBand, hindustani}, {"citypop", citypopBand, citypop}, {"kpop", kpopBand, kpop}, {"mandopop", mandopopBand, mandopop},
