// The charts, the clubs that came before them, and the machines in the arcade.

// ---------------------------------------------------------------- pop
void popBand(Style& s) {
    tempo(s, 94, 112, 126); feel(s, 0, 0, .12f, 0);
    drumkit(s, {{"electro", 2}, {"909", 2}, {"kit_studio", 2}});
    cast(s, {{RBass, {{"bass_moog", 2}, {"bass_finger", 2}, {"bass_pluck", 1}}}, {RComp, {{"gtr_funk", 2}, {"gtr_steel", 1}, {"piano_bright", 1}}}, {RComp2, {{"synth_stab", 2}, {"fm_piano", 1}, {"piano", 1}}},
             {RArp, {{"pluck_soft", 2}, {"saw_pluck", 1}, {"gtr_clean", 1}}}, {RPad, {{"strings_synth", 1}, {"pad_saw", 2}}}, {RLead, {{"voice_ooh", 3}, {"vocal_cut", 2}, {"talkbox", 1}, {"lead_soft", 1}}}, {RStab, {{"brass_stab", 1}, {"synth_stab", 1}}}});
    reply(s, {{"voice_ooh", 2}, {"vocal_cut", 1}});
    charts(s, {"major I V vi IV", "minor i bVI bIII bVII", "major vi IV I V", "dorian i7 IV i7 IV", "minor i i bVI bVII", "major I I vi IV", "minor i iv bVI v", "mixolydian I bVII IV I",
               "major b: IV V vi I", "major b: IV I V vi", "minor b: bVI bVII i i", "minor b: bVI bIII bVII i", "dorian b: IV7 i7 bVII IV", "major c: ii iii IV V", "minor c: iv iv v v"});
    plan(s, {"i4 a16 p4 b16 a8 p4 b16 c8 b16 o4", "i8 a16 b16 a16 b16 k8 b16 o4", "i4 a8 p4 b16 a16 p4 b16 c8 k4 b16 o4"});
    mix(s, .2f, 1.3f, .08f, .16f, .66f, .85f, .6f, .2f);
}
void pop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const int kind = s.is(CComp, "gtr_steel") || s.is(CComp, "piano_bright") ? 2 : s.pick(2, 1);   // a dance record, a strut, a song that starts with one instrument
    const bool hook = s.peak || l == 'o', lift = l == 'p', first = l == 'a' && s.turn == 0, bare = l == 'k' || l == 'c' || (kind == 2 && (l == 'i' || (first && s.bar < 8)));
    if (!bare) {
        if (kind == 0) { s.kit(Kick, "9...9...9...9..."); s.kit(Open, hook ? "..8...8...8...8." : "......6.......6.", .8f); s.kit(Hat, "6.5.6.5.6.5.6.5.", .7f); }
        else { s.kit(Kick, s.any({"9.....9...9.....|9.....9...9..7..", "9..8....9.9.....|9..8....9.9...7.", "9......89.......|9......89.....8."}, 2), 1.05f); s.kit(Hat, first ? "6...6...6...6..." : "7.5.7.5.7.5.7.5.", .74f); if (hook) s.kit(Open, "..............7.", .8f); }
        s.kit(Snare, s.in8 == 7 ? "....9.......9.79" : "....9.......9...", 1); if (!first) s.kit(Clap, "....8.......8...", .9f);
        if (hook) s.hand(Tamb, "5.6.5.6.5.6.5.6.", .6f); else if (kind == 1) s.hand(Shaker, "5.3.5.3.5.3.5.3.", .6f);
        if (s.bar % 8 == 0 && hook) s.hit(Crash, 0, .8f);
    } else if (l == 'k') s.kit(Clap, "....7.......7...", .8f);
    if (!bare || s.bar >= 4) s.low(kind == 0 ? s.any({"1.1.8.1.1.1.8.5.|1.1.8.1.1.5.h.a.", "1-.11-.18-.11-5-|1-.11-.18-.1h-a-", "1---..8.1-..5-8-|1---..8.1-..h-a-"}, 3) : s.any({"1-----1---1-----|1-----1---1---a-", "1-1-1-1-1-1-1-1-", "1--1....1-5-....|1--1....1-5---w-"}, 4), 31, .95f, kind == 0 ? .7f : .88f);
    // The verse keeps to one dry figure. Everything wide is saved for the chorus.
    if (kind == 2) s.comp(CComp, hook ? "D---D-DU--U-D-DU" : s.any({"D-----D-..D---d-", "D---d-u-..u-d-u-", "X---x---X---x---"}, 5), Voicing::Guitar, 5, 45, 76, bare ? .8f : .66f, 12, .95f);
    else s.comp(CComp, s.any({"m.Tm.mT.m.Tm.mTm", "..T..mT...T..mT.", "T..T..T.T..T..T."}, 5), Voicing::Triad, 3, 57, 76, hook ? .66f : .58f, 4, .8f);
    if (hook || lift) s.comp(CComp2, s.any({"X--X--X---x-X---", "X-----X---X-----", "..X-..X-..X-..X-"}, 6), Voicing::Triad, 4, 55, 76, .7f, 0, .9f);
    if (hook || lift || bare) s.bed(CPad, Voicing::Open, 4, 55, 79, hook ? .58f : .4f, lift ? .9f : .2f);
    if (!first && !bare) s.line(CArp, s.riff({"x.x.x..x..x.x...", "..x.x.x...x.x.x.", "x..x..x.x..x..x."}, "1 3 5 6 1' 2'", 7), 72, {.v = hook ? .6f : .44f, .gate = .7f});
    if (hook && s.in4 == 3) s.comp(CStab, s.each({"........T..T..T.", "............T.T.", "T..T..T........."}, 8), Voicing::Triad, 4, 55, 76, .84f);
    // Talking in the verse, climbing before the chorus, and there one phrase anybody can shout back.
    Tune t{.cells = {"x.x.x.x-X-......", "..x.x.x.x-X-....", "x.xxx.x-..x.x-..", "..x.xxx.X---...."}, .lo = 57, .hi = 74, .centre = 63, .v = .8f, .gate = .85f, .leap = 2, .five = true, .grace = .3f, .salt = 1};
    if (l == 'a' || l == 'c') s.sing(CLead, t);
    if (lift) { t.cells = {"x-x-x-x-X---....", "x-x-X-----x-x-..", "x.x.x.x.X---x-x-"}; t.salt = 2; t.centre = 66 + s.bar; t.v = .85f; s.sing(CLead, t); }
    if (hook) { t.cells = {"X-x-x-..X-x-X---", "x.x.X-x.x.X---..", "X---x-x-X---..x-", "x.xxX---x.x-X-.."}; t.salt = 3; t.lo = 62; t.hi = 81; t.centre = 71; t.v = .95f; t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (l == 'k') { t.cells = {"x.x.....x.x.....", "..x.x.x.......x."}; t.salt = 4; t.bars = 2; s.sing(CLead, t); }
    if (lift && s.last) { s.rest({CKick, CSnare, CHats}); s.kit(Snare, "8.8.8.8.88889999", .8f); s.stop(3.5f, {CLead}); } else if (s.last && l == 'a') s.stop(3, {CLead, CSnare});
}

// ---------------------------------------------------------------- synthpop
void synthpopBand(Style& s) {
    loop(s);
    tempo(s, 112, 122, 136); feel(s, 0, 0, .04f, 0);
    drumkit(s, {{"electro", 2}, {"wave", 3}, {"808", 1}});
    cast(s, {{RBass, {{"bass_saw", 2}, {"bass_moog", 2}, {"bass_ebm", 1}, {"bass_fm", 1}}}, {RComp, {{"synth_stab", 2}, {"fm_piano", 1}, {"pad_saw", 1}}}, {RComp2, {{"brass_synth", 2}, {"strings_synth", 1}}},
             {RArp, {{"arp_square", 2}, {"arp_saw", 2}, {"saw_pluck", 1}}}, {RPad, {{"strings_synth", 3}, {"choir", 1}}}, {RLead, {{"lead_square", 3}, {"lead_saw", 2}, {"lead_soft", 1}, {"fm_bell", 1}}}, {RStab, {{"synth_stab", 1}, {"brass_synth", 1}}}});
    reply(s, {{"fm_bell", 1}, {"voice_ooh", 1}});
    charts(s, {"minor i bVI bVII i", "minor i i bVI bVII", "minor i bVII bVI v", "dorian i IV i IV", "minor i iv bVI bVII", "major I vi IV V", "minor i bIII bVII iv", "minor i i i i bVI bVI bVII bVII",
               "minor b: bVI bVII i i", "minor b: iv bVII bIII bVI", "major b: vi IV I V", "dorian b: bVII IV i i", "minor c: bVI bVI bVII bVII"});
    plan(s, {"i8 a16 b16 a8 b16 k8 b16 o8", "i16 a16 b8 a16 b16 c8 b16 o8", "i8 b8 a16 b16 k8 a8 b16 o8"});
    mix(s, .22f, 1.5f, .18f, .03f, .62f, .8f, .5f, .2f);
}
void synthpop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 'o', bare = l == 'k' || l == 'c', start = l == 'i' && s.bar < 4;
    if (!bare) {
        s.kit(Kick, s.any({"9...9...9...9...", "9.....9.9.......|9.....9.9.....7.", "9.......9.9.....|9.......9.9...7."}, 1));
        if (!start) { s.kit(Snare, "....9.......9...", 1.05f); if (hook) s.kit(Clap, s.in4 == 3 ? "....8.......8.88" : "....8.......8...", .8f); }
        s.kit(Hat, s.any({"7.5.7.5.7.5.7.5.", "6565656565656565", "..7...7...7...7."}, 2), .72f); if (hook) s.kit(Open, "..7...7...7...7.", .6f);
        if (s.in8 == 7) { s.kit(High, "........99......", .9f); s.kit(Low, "..........99....", .9f); s.kit(Floor, "............9.9.", .95f); }
    } else { s.kit(Kick, "9.......9.......", .8f); if (s.last) s.kit(Snare, "9...9...9.9.9999", .8f); }
    // A sequencer, not a hand: the same notes at the same strength for the whole song.
    s.low(s.any({"1.8.1.8.1.8.1.8.", "1.11.11.1.11.1h.|1.11.11.1.11.5h.", "1.1.1.1.1.1.1.1.|1.1.1.1.1.1.h.a.", "1..1..1.1..1..8.|1..1..1.1..1.5h."}, 3), 31, .95f, .62f);
    if (!start) s.line(CArp, s.any({"1 5 1' 5 3' 5 1' 5 1 5 1' 5 3' 5 1' 5", "1 . 1' 1 . 1' 1 . 5 . 1' 5 . 1' 5 .", "1' 7 5 3 1' 7 5 3 1' 7 5 3 2' 1' 7 5", "1 1 1' 1 1 3' 1 1 1 1 1' 1 1 2' 1 1"}, 4), 62, {.onChord = true, .v = hook ? .56f : .42f, .gate = .5f, .own = false});
    if (l == 'i' || bare) s.cut(CArp, .25f + .6f * s.x(), .3f + .65f * s.x());
    if (l == 'a') s.comp(CComp, s.any({"..T...T...T...T.", "X-....T...X-..T.", "T..T..T...T..T.."}, 5), Voicing::Triad, 3, 55, 74, .6f);
    // The strings hold one cold line above it all; the chorus opens the whole chord.
    if (hook) { s.bed(CPad, Voicing::Open, 4, 55, 81, .56f, .1f); s.comp(CComp2, s.any({"X-----X-----X---", "X---X---X---X---", "X-------X-x-X---"}, 6), Voicing::Triad, 3, 53, 72, .62f); }
    else s.line(CPad, s.any({"5' - - - - - - - - - - - - - - -|5' - - - - - - - 4' - - - 3' - - -", "1' - - - - - - - 2' - - - - - - -|3' - - - - - - - 2' - - - - - - -"}, 7), 74, {.v = .46f, .gate = 1});
    // The tune the song is known by has no words: it opens the record and answers every chorus.
    Tune riff{.cells = {"x-x-X-x-x-x-X---", "X-..x-x-X-..x-x-", "x-x-x-X-..x-X---", "X---x-x-x-x-X-.."}, .lo = 64, .hi = 88, .centre = 75, .v = .8f, .gate = .82f, .leap = 2, .salt = 1};
    if ((l == 'i' && s.bar >= s.bars - 8) || l == 'o' || (s.peak && s.bar >= 8)) s.sing(CLead, riff);
    Tune t{.cells = {"x-x-x-x-X---....", "..x-x-x-x-X-....", "X---x-x-X---....", "x.x.x-x-..x-X---"}, .lo = 55, .hi = 74, .centre = 62, .v = .74f, .gate = .92f, .leap = 1, .salt = 2};
    if (l == 'a') s.sing(CLead, t);
    if (s.peak && s.bar < 8) { t.salt = 3; t.centre = 68; t.hi = 79; t.v = .86f; t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (s.last && l == 'a') s.stop(3, {CArp});
}

// ---------------------------------------------------------------- electropop
void electropopBand(Style& s) {
    loop(s);
    tempo(s, 118, 126, 132); feel(s, 0, 0, .05f, 0);
    drumkit(s, {{"909", 2}, {"electro", 2}, {"wave", 1}});
    cast(s, {{RBass, {{"bass_saw", 3}, {"bass_ebm", 1}, {"bass_dirt", 1}}}, {RComp, {{"synth_stab", 3}, {"organ_stab", 1}}}, {RComp2, {{"pad_saw", 1}, {"brass_synth", 1}}}, {RArp, {{"arp_saw", 1}, {"arp_square", 2}, {"chip_arp", 1}}},
             {RPad, {{"supersaw", 1}, {"strings_synth", 1}}}, {RLead, {{"vocal_cut", 3}, {"voice_ooh", 2}, {"talkbox", 1}, {"lead_square", 1}}}, {RStab, {{"synth_stab", 1}, {"saw_wall", 1}}}});
    reply(s, {{"vocal_cut", 1}, {"voice_ooh", 1}});
    charts(s, {"minor i i bVI bVII", "minor i bVI bIII bVII", "minor i i i bVII", "major vi IV I V", "minor i bIII iv bVI", "dorian i i IV bVII", "major I I IV vi", "minor b: bVI bVII i bIII", "minor b: bVI bIII bVII i", "major b: IV I V vi", "dorian b: bVII IV i i", "major b: IV V vi iii"});
    plan(s, {"i8 a16 p4 b16 a8 p4 b16 k8 u4 b16 o8", "i8 b8 a16 p8 b16 k8 u8 b16 o8", "i16 a16 p4 b16 a16 p4 b16 u4 b16 o8"});
    mix(s, .16f, 1.1f, .14f, .32f, .7f, .85f, .65f, .32f);
}
void electropop(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 'o', bare = l == 'k', build = l == 'u' || l == 'p', start = l == 'i' && s.bar < 4;
    if (!bare && l != 'u') { s.kit(Kick, "9...9...9...9..."); s.kit(Clap, "....9.......9...", .95f); if (hook) s.kit(Snare, "....7.......7...", .8f); if (!start) s.kit(Hat, s.any({"..7...7...7...7.", "5.7.5.7.5.7.5.7.", "565.565.565.565."}, 1), .8f); if (hook) s.kit(Open, "..8...8...8...8.", .7f); }
    if (l == 'u') s.kit(Snare, s.last ? "8888888899999999" : s.bar >= s.bars / 2 ? "7.7.7.7.7.7.7.7." : "7...7...7...7...", .55f + .4f * s.x());
    // One dirty saw that growls the root in sixteenths, or leaves holes for the kick.
    if (!start && l != 'u') s.low(s.any({".111.111.111.111", "1.11.1111.11.118|1.11.1111.11.1h5", "1.1.1.1.1.1.1.1.|1.1.1.1.1.1.8.5.", "..1-..1-..1-..1-|..1-..1-..1-..h-"}, 2), 29, .98f, .7f);
    s.cut(CBass, hook ? .8f : .38f + .3f * s.x(), hook ? .85f : .42f + .32f * s.x());
    s.line(CArp, s.any({"1 . 1' . 5 . 1' 5 . 1' . 5 3' . 1' .", "1' 1' . 1' . 1' . 5 5 . 5 . 7 . 1' .", "3' . 1' . 5 . 3' . 1' . 5 . 2' . 1' ."}, 3), 67, {.onChord = true, .v = hook ? .6f : .5f, .gate = .45f, .own = false});
    if (l == 'a' || start) s.comp(CComp, s.any({"T..T..T.........", "..T..T....T.....", "T.....T...T....."}, 4), Voicing::Triad, 3, 55, 74, .66f);
    if (hook) { s.comp(CStab, s.any({"X-.X-.X-..X-X-..", "..X-..X-..X-..X-", "X-..X-X-..X-X-.."}, 5), Voicing::Triad, 4, 55, 79, .78f, 0, .8f); s.bed(CPad, Voicing::Open, 4, 55, 80, .46f); }
    if (build || bare) s.bed(CPad, Voicing::Open, 3, 55, 77, .44f, build ? .9f : .2f);
    if (bare) s.comp(CComp2, "X-----------X---", Voicing::Wide, 3, 43, 67, .56f);
    Tune t{.cells = {"x.x.x.xxX-......", "..x.x.x.x.x-....", "x.xx..x.X-..x.x.", "x.x.X-..x.x.X-.."}, .lo = 57, .hi = 76, .centre = 65, .v = .8f, .gate = .72f, .leap = 2, .five = true, .salt = 1};
    if (l == 'a' && s.in8 < 7) s.sing(CLead, t);
    if (l == 'p') { t.salt = 2; t.cells = {"x-x-x-x-X-----..", "X---x-x-X---x-.."}; t.centre = 68 + s.bar; t.gate = .92f; s.sing(CLead, t); }
    if (hook) { t.salt = 3; t.lo = 62; t.hi = 82; t.centre = 72; t.v = .93f; t.gate = .84f; t.cells = {"X-x.X-x.X-x.x.x.", "x.x.X---x.x.X---", "X--x--X-..x-x-X-"}; t.under = -2; t.second = CCounter; s.sing(CLead, t); }
    if (bare && s.bar >= 2) { t.salt = 4; t.bars = 2; t.cells = {"x.xx......x.....", "..x.....x.xx...."}; s.sing(CLead, t); }
    if (s.last && l != 'i') s.stop(l == 'u' || l == 'p' ? 2 : 3, {CLead});
}

// ---------------------------------------------------------------- electro
void electroBand(Style& s) {
    loop(s);
    tempo(s, 122, 128, 136); feel(s, 0, 0, 0, 0);
    drumkit(s, {{"808", 4}, {"electro", 1}});
    cast(s, {{RBass, {{"bass_fm", 2}, {"bass_ebm", 1}, {"bass_acid", 1}, {"bass_moog", 1}}}, {RComp, {{"synth_stab", 1}, {"organ_stab", 1}}}, {RArp, {{"arp_square", 3}, {"fm_bell", 1}, {"saw_pluck", 1}}},
             {RPad, {{"strings_synth", 2}, {"pad_dark", 2}, {"choir", 1}}}, {RLead, {{"talkbox", 3}, {"lead_square", 1}, {"lead_fm", 1}, {"vocal_cut", 1}}}, {RStab, {{"brass_stab", 1}, {"synth_stab", 1}}}});
    s.reply.clear();
    charts(s, {"minor i i i i", "phrygian i i bII i", "minor i i i i bVI bVI bVII bVII", "minor i i bvii i", "dorian i i i bVII", "phrygian i bII i bvii", "minor b: i i bVI bVI", "minor b: bVI bVII i i", "phrygian b: i i bII bII"});
    plan(s, {"i16 a16 b16 k8 a8 b16 s8 b16 o8", "i8 a16 b16 a16 k8 b16 o16", "i16 b16 a16 s16 k8 b16 o8"});
    mix(s, .14f, 1.2f, .3f, 0, .6f, .8f, .5f, .3f);
    s.kind = LeadKind::Riff;
}
void electro(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool full = s.peak || l == 'o', bare = l == 'k', start = l == 'i' && s.bar < s.bars / 2;
    // The 808 never plays four on the floor: the kick stumbles forward and the snare holds two and four.
    s.kit(Kick, s.any({"9.....9...9.....|9.....9...9..9..", "9..9......9.....|9..9......9...9.", "9.....9....9.9..|9.....9....9....", "9......9..9.....|9......9..9.9..."}, 1), 1.05f);
    if (!start || s.bar >= 4) s.kit(Snare, s.in8 == 7 ? "....9..7....9.99" : "....9.......9...", 1); if (full) s.kit(Clap, "....8.......8...", .8f);
    s.kit(Hat, s.any({"7575757575757575", "7.777.777.777.77", "75.775.775.775.7"}, 2), bare ? .5f : .72f); if (!start) s.kit(Open, "..7.......7.....", .7f);
    if (!start) s.hand(Cowbell, s.any({"8..8..8...8.8...", "8.8..8.8..8..8..", "..8..8..8..8..8."}, 3), full ? .66f : .46f); if (s.in4 == 3) { s.kit(High, "..........9.....", .8f); s.kit(Low, "............9.9.", .85f); }
    // Sixteenths of a cold machine that answers itself an octave up.
    s.low(s.any({"1.1.8.1.1.8.1.3.|1.1.8.1.1.8.h.1.", "11.1..1.81.1..h.|11.1..1.81.1..5.", "1..1.81..1..8.1.|1..1.81..1..h.8.", "1.118.1.1.118.h5", "1..1..1.8..1..h.|1..1..1.8..5.h.8", "1.8.1.8.1.1.8.h.", "11..11..18..1.h.|11..11..18..81.."}, 4), 29, .95f, .6f);
    const std::string machine = s.pick(4, 9) ? s.riff({"xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x.", "xx.xx.xxx.xx.xx.", "x.xx.x.xx.xx.x.x", "xxxx..xxxxxx..xx"}, "1 b3 4 5 7 1' b3'", 10)
        : s.any({"1 1 1' 1 b3 1 1' 7 1 1 1' 1 4 1 b3 1", "1' . 1' . 7 . 5 . 1' . 1' . b3' . 2' .", "5 5 . 5 . 5 4 . 5 5 . 5 . 7 5 .", "1' 5 b3 1 1' 5 b3 1 7 5 4 1 7 5 4 1"}, 5);
    if (!start) s.line(CArp, machine, 62, {.v = full ? .62f : .48f, .gate = .5f, .own = false});
    s.cut(CArp, .3f + .3f * (1 + std::sin((float)s.passed * .4f)), .3f + .3f * (1 + std::sin((float)(s.passed + 1) * .4f)));
    // Strings from another planet: one interval that slides by a semitone, never a full, friendly chord.
    if (!start) s.line(CPad, s.any({"1' - - - - - - - - - - - - - - -|b2' - - - - - - - 1' - - - - - - -", "5 - - - - - - - - - - - - - - -|b6 - - - - - - - 5 - - - - - - -", "b3' - - - - - - - 2' - - - - - - -|1' - - - - - - - - - - - - - - -"}, 6), 69, {.v = full ? .6f : .46f, .gate = 1.02f, .under = -4, .second = CPad, .own = false});
    if (full) s.comp(CStab, s.any({"T...............|................", "T..T............|................", "............T.T.|T..............."}, 7), Voicing::Power, 3, 48, 72, .95f);
    // The robot says the same two words again and again.
    if (l == 'a' || full || bare) s.sing(CLead, {.cells = {"x.x.xx.x........", "x..x..x.x.......", "xx.xx.x.....x.x."}, .lo = 50, .hi = 72, .centre = 57, .v = .8f, .gate = .66f, .bars = 2, .leap = 1, .five = true, .salt = 1});
    if (l == 's') { s.line(CLead, s.any({"1 . b3 . 4 . 5 . 7 . 5 . 4 . b3 .", "1' . 7 . 1' . 5 . . 5 7 . 1' . . ."}, 8), 64, {.v = .78f, .gate = .7f, .own = false}); }
    if (s.in8 == 7) s.stop(3, {CSnare, CCym, CPerc});
}

// ---------------------------------------------------------------- trap
void trapBand(Style& s) {
    loop(s);
    tempo(s, 126, 140, 152); feel(s, 0, 0, .06f, 0);
    drumkit(s, {{"trap", 4}, {"808", 1}});
    cast(s, {{RBass, {{"bass_808", 4}, {"bass_dirt", 1}}}, {RComp, {{"piano", 2}, {"pad_dark", 1}}}, {RArp, {{"bell_808", 2}, {"flute", 1}, {"piano", 2}, {"strings_pizz", 1}, {"fm_bell", 1}, {"gtr_nylon", 1}}},
             {RPad, {{"choir", 2}, {"pad_dark", 2}, {"strings_low", 1}}}, {RLead, {{"vocal_cut", 3}, {"talkbox", 2}, {"voice_ooh", 1}}}, {RStab, {{"brass", 1}, {"synth_stab", 1}}}});
    s.reply.clear();
    charts(s, {"harmonic i i bVI V", "minor i i i i", "phrygian i i bII i", "minor i i bVI bVI", "harmonic i i i V", "minor i bVI i v", "phrygian i bII i bII", "minor i i iv iv"});
    plan(s, {"i4 b8 a16 b8 a16 k4 b8 o4", "i8 a16 b16 a8 k4 b16 o4", "i4 b16 a16 k8 b16 o4"});
    mix(s, .2f, 1.5f, .1f, 0, .5f, .75f, .65f, .4f);
    s.kind = LeadKind::Riff;
}
void trap(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak, bare = l == 'k' || (l == 'i' && s.bar < s.bars - 1);
    if (!bare) {
        s.kit(Kick, s.any({"9.....9.........|9.....9...9.....", "9..9......9.....|9..9.........9..", "9.........9..9..|9.....9...9.....", "9......9..9.....|9......9....9..."}, 1), 1.05f);
        s.kit(Clap, "........9.......", 1); s.kit(Snare, s.in4 == 3 ? "........8.....7." : "........8.......", .85f); if (hook) s.kit(Rim, "...6..........6.|......6....6....", .7f);
        // The hat is the drummer here: straight eighths, and then it stutters in threes and thirty-seconds.
        const int roll = s.vary(4, 20 + s.in4);
        s.kit(Hat, s.any({"8.6.8.6.8.6.8.6.", "8.668.6.8.668.6.", "86.68.6.86.68.6."}, 2), .85f);
        if (roll == 0) s.steps("678", 0, [&](char k, float at, float) { s.put(CHats, 1.5f + at / 8, .06f, Hat, Stage::force(k)); });
        if (roll == 1 || s.in4 == 3) s.steps("56677889", 0, [&](char k, float at, float) { s.put(CHats, 3 + at / 4, .06f, Hat, Stage::force(k)); });
        if (roll == 2) s.steps("765", 0, [&](char k, float at, float) { s.put(CHats, 2.5f + at / 8, .06f, Hat, Stage::force(k)); });
        if (s.in2()) s.kit(Open, "..............7.", .75f);
        s.low(s.any({"1-----1---------|1-----1---1--h--", "1--1------1-----|1--1------5--h--", "1---------1--1--|1-----1---b---a-", "1------1--1-----|1------1----h---"}, 3), 26, 1.f, .97f, hook ? -5.f : 0);
    }
    // Two bars of a dark figure, detuned and small. It is the whole tune.
    const char* loop = s.any({"5 . . b6 . . 5 . 3 . . 2 . . 1 .|5 . . b6 . . 5 . 1' . . 7 . . 5 .", "1' . . . 5 . . . 3 . . . 2 . 3 .|1' . . . 5 . . . b6 . . . 5 . . .", "1 . 3 . 5 . 3 . 1' . 5 . 3 . 5 .|1 . 3 . b6 . 3 . 7, . 2 . 5 . 2 .",
                              "3' . . 2' . . 1' . . . . . 7 . 1' .|3' . . 2' . . 1' . . . . . 5 . . .", "1' . 1' . . . 7 . . . 1' . 5 . . .|1' . 1' . . . 7 . . . 5 . b6 . . ."}, 4);
    if (!(l == 'a' && s.in8 == 7)) s.line(CArp, loop, 70, {.v = bare ? .84f : .7f, .gate = .95f, .own = false});
    if (hook || bare) s.bed(CPad, Voicing::Wide, 3, 43, 67, .5f, .1f); if (hook) s.comp(CComp, "X---------------", Voicing::Octaves, 2, 36, 55, .7f);
    if (hook) s.comp(CStab, "................|........T..T....", Voicing::Power, 3, 46, 65, .7f);
    // Ad-libs: a word at the end of the line, thrown into the echo.
    s.sing(CLead, {.cells = {"..xxx.xxx.x.....", "x.xxx.x.....x.x.", "..x.x.xxx.xxX-..", "xxx.xxx.X-......"}, .lo = 50, .hi = 70, .centre = 58, .v = hook ? .84f : l == 'a' ? .74f : .5f, .gate = .7f, .bars = 2, .leap = 1, .five = true, .salt = hook ? 2 : 1});
    if (s.in4 == 3) s.echo(CLead, .5f); if (s.in8 == 7) s.stop(s.last ? 2 : 3, {CLead, CHats});
}

// ---------------------------------------------------------------- R&B
void rbBand(Style& s) {
    tempo(s, 62, 74, 96); feel(s, 0, .56f, .16f, 8);
    s.metres = {{4, 4}, {6, 1}};
    drumkit(s, {{"808", 3}, {"lofi", 1}, {"trap", 2}});
    cast(s, {{RBass, {{"bass_808", 1}, {"bass_sub", 2}, {"bass_moog", 2}}}, {RComp, {{"fm_piano", 2}, {"rhodes", 2}, {"piano", 1}}}, {RComp2, {{"gtr_nylon", 1}, {"gtr_clean", 2}, {"strings_pizz", 1}}}, {RArp, {{"harp", 1}, {"fm_bell", 1}, {"gtr_nylon", 1}}},
             {RPad, {{"pad_warm", 2}, {"strings", 1}, {"voice_ooh", 2}}}, {RLead, {{"voice_ooh", 4}, {"talkbox", 1}, {"vocal_cut", 1}}}, {RStab, {{"synth_stab", 1}}}});
    reply(s, {{"voice_ooh", 3}, {"talkbox", 1}});
    charts(s, {"minor i9 iv9 i9 v7", "minor bVImaj7 v7 i9 i9", "major Imaj9 iii7 vi9 ii9", "minor i9 bVII bVImaj7 v7", "major IVmaj7 iii7 ii9 Imaj7", "minor iv9 v7 i9 bVII", "dorian i9 i9 IV9 IV9",
               "minor b: bVImaj7 bVII9 i9 i9", "minor b: iv9 v7 bVImaj7 bVII", "major b: IVmaj9 iii7 vi9 ii9,V13", "major b: ii9 iii7 IVmaj7 V9sus4", "minor c: iv9 iv9 v7 V7#9"});
    plan(s, {"i4 a8 b8 a8 b8 c4 b8 o4", "i4 a8 p4 b8 a8 b8 k4 b8 o4", "i4 b4 a8 b8 a8 b8 c8 b8 o4"});
    mix(s, .28f, 1.7f, .14f, .04f, .6f, .8f, .55f, .2f);
}
void rb(Stage& s) {
    if (closing(s, Voicing::Rootless)) return;
    const char l = s.l;
    const bool six = s.beats < 3.5f, hook = s.peak || l == 'o', bare = l == 'k' || (l == 'i' && s.bar < 2), stutter = s.pick(2, 1) == 1;     // a slow jam, or a beat that trips over itself
    if (six) { if (!bare) { s.kit(Kick, "3:9....7......|3:9....7....7.", 1); s.kit(Clap, "3:......9.....", 1); s.kit(Rim, "3:......7.....", .8f); s.kit(Hat, "3:7.5.5.7.5.55", .7f); } s.low("3:1----11-5-..|3:1----11---a-", 28, .95f, .95f); }
    else {
        if (!bare) {
            s.kit(Kick, stutter ? s.any({"9..9....9.9....9|9..9....9.99....", "99....9...9.9...|99....9...9..99.", "9.99.....99.....|9.99.....99...9."}, 2) : s.any({"9.....8..99.....|9.....8..99....7", "9......9..9.....|9......9..9..8..", "9..9......9.....|9..9......9.9..."}, 3), 1.05f);
            s.kit(Snare, "....8.......8...", .8f); s.kit(Clap, "....9.......9...", 1); if (hook) s.kit(Rim, ".......5..5.....", .7f);
            s.kit(Hat, stutter ? "7.77.7.77.777.77" : "7.5.7.5.7.5.7.55", .72f); if (s.in2()) s.steps("5678", 0, [&](char k, float at, float) { s.put(CHats, 3.5f + at / 8, .06f, Hat, Stage::force(k) * .8f); });
            if (s.in4 == 3) s.kit(Open, "..........7.....", .6f);
        }
        if (!bare || l == 'k') s.low(stutter ? s.any({"1--1----1-1----h|1--1----5-h---a-", "11----1---5-h---|11----1---1---w-"}, 4) : s.any({"1-----1--5h-----|1-----1--5h---a-", "1------1--1-3-5-|1------1--h---a-", "1--1------5-----|1--1------h---a-"}, 5), 28, .97f, .92f, hook ? -2.f : 0);
    }
    // The keys lean back: a chord just before the bar line, another one a little late.
    const char* keys = six ? "3:X----x..x---" : s.any({"X------x..x-----", "X---..x-....x---", "x-X-------x-x---", "X-----..X--x----"}, 6);
    s.comp(CComp, keys, Voicing::Rootless, 4, 53, 75, bare ? .7f : .6f, 10, .95f);
    if (!bare) s.comp(CComp2, six ? "3:..2.3.4.3.2." : s.any({"2.4.3...2.4..3..", "..4..3..2...4.3.", "4..3..2...4..3.."}, 7), Voicing::Open, 4, 59, 81, .48f, 0, 1.3f);
    s.bed(CPad, Voicing::Open, 3, 57, 78, hook ? .54f : .36f, .25f);
    if (s.bar % 8 == 0 && (hook || l == 'i')) { s.hand(Chimes, "5...............", .5f); }
    // A singer who bends every long note and fills every hole.
    Tune t{.cells = {"..x.xxx.X---..x.", "x.xxx-X-..x.xxx.", "..xxx.x-X-----..", "x-..x.xxx.X-----"}, .lo = 57, .hi = 78, .centre = 66, .v = .82f, .gate = .96f, .leap = 2, .five = true, .grace = 1.f, .salt = 1};
    if (six) t.cells = {"3:x-x-xxX---..", "3:..xxx-X-..x-", "3:X---..xxx-x-"};
    if (l == 'a' || l == 'p' || l == 'c') s.sing(CLead, t);
    if (hook) { t.salt = 2; t.centre = 71; t.hi = 81; t.v = .9f; t.under = -2; t.second = CCounter; if (!six) t.cells = {"X---x-x.X---..x-", "x.x.X---x.x.X---", "X-x.x-x-X-----x-"}; s.sing(CLead, t); }
    if (l == 'k') { t.salt = 3; t.bars = 2; t.v = .6f; s.sing(CLead, t); }
    if (l == 'a' && s.in4 == 3) s.line(CArp, s.each({". . . . . . . . 1' 7 5 3 5 . . .", ". . . . . . . . . 5 6 1' 2' 3' 5' .", ". . . . . . . . 5' . 3' . 1' . 5 ."}, 8), 74, {.onChord = true, .v = .5f, .gate = 1.1f});
    if (s.last && !bare) s.stop(3, {CLead, CPad});
}

// ---------------------------------------------------------------- video games
void gameBand(Style& s) {
    tempo(s, 112, 138, 168); feel(s, 0, 0, .06f, 0);
    s.metres = {{4, 4}, {3, 1}};
    drumkit(s, {{"kit_studio", 2}, {"chip", 1}, {"electro", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_pick", 1}, {"bass_fm", 1}, {"cellos_bass", 1}}}, {RComp, {{"strings_spic", 2}, {"piano", 2}, {"harpsi", 1}, {"gtr_steel", 1}}}, {RComp2, {{"horns", 1}, {"strings", 1}, {"organ", 1}}},
             {RArp, {{"harp", 1}, {"fm_bell", 2}, {"arp_square", 1}, {"marimba", 1}}}, {RPad, {{"strings", 2}, {"choir", 1}, {"strings_synth", 1}}}, {RLead, {{"flute", 2}, {"trumpet", 1}, {"violin", 1}, {"lead_square", 2}, {"oboe", 1}, {"gtr_lead", 1}}}, {RStab, {{"brass", 2}, {"brass_synth", 1}}}});
    reply(s, {{"horns", 1}, {"clarinet", 1}, {"fm_bell", 1}});
    charts(s, {"major I bVII bVI bVII", "minor i bVI bVII i", "major I V/7 vi iii/5 IV I/3 ii V", "lydian I II I II", "minor i bVII bVI V7", "dorian i bIII IV i", "major I IV bVII I", "harmonic i i bVI V7", "major I iii IV iv", "minor i v bVI bIII iv i bVI bVII",
               "major b: bVI bVII I I", "minor b: bVI bVII bIII bIII bVI bVII i i", "major b: IV V iii vi ii V I I", "harmonic b: iv bVII bIII V7", "dorian b: bVII IV i i"});
    plan(s, {"i4 a16 b16 a16 c8 b16 o4", "i8 a16 b16 k8 a16 b16 o8", "i4 a8 a8 b16 c16 a16 b16 o4"});
    mix(s, .26f, 1.6f, .06f, 0, .68f, .9f, .4f, .1f);
}
void videogamemusic(Stage& s) {
    if (closing(s, Voicing::Triad)) return;
    const char l = s.l;
    const bool three = s.beats < 3.5f, full = s.peak || l == 'o', calm = l == 'c' || l == 'k';
    const int kind = s.o.bpm > 146 ? 1 : s.pick(3, 1) == 0 ? 2 : 0;        // a march across the map, a fight, a village at night
    const bool fight = kind == 1, night = kind == 2;
    if (!night && !calm) {
        if (three) { s.kit(Kick, "3:9.....6.....", .9f); s.kit(Snare, "3:....7...7.7.", .8f); s.kit(Hat, "3:7.5.7.5.7.5.", .7f); }
        else if (fight) { s.kit(Kick, "9.9...9.9.9...9.|9.9...9.9.9...99"); s.kit(Snare, s.in4 == 3 ? "....9.......9999" : "....9.......9...", 1); s.kit(full ? Ride : Hat, "8.7.8.7.8.7.8.7.", .8f); if (s.in8 == 0) s.hit(Crash, 0, .85f); }
        else { s.kit(Kick, "9.......9.......|9.......9.9.....", .9f); s.kit(Snare, "..5.7.55..5.7.77|..5.7.55..777777", .8f); s.kit(Hat, "6...6...6...6...", .6f); if (s.in8 == 0 && full) s.hit(Crash, 0, .75f); if (full) s.hand(Tamb, "6.4.6.4.6.4.6.4.", .5f); }
    } else if (night && !calm && l != 'i') { s.hand(Shaker, three ? "3:6...4...4..." : "5...3...5...3...", .5f); if (full) s.hand(Triangle, three ? "3:....5......." : "....5.......5...", .4f); }
    s.low(three ? "3:1---5---5---|3:1---5---a---" : fight ? s.any({"1.1.1.1.8.1.1.5.|1.1.1.1.8.7.5.a.", "1.11.11.1.11.18.|1.11.11.1.11.5a."}, 2) : night ? "1-------5-------" : s.any({"1---5---8---5---|1---5---3---a---", "1---..1-5---..5-|1---..1-5---a---"}, 3), 31, night ? .7f : .92f, fight ? .72f : .9f);
    // The engine of the level: it runs from the first bar to the last and starts again.
    const char* motor = three ? "3:135353535353" : fight ? s.any({"1.313.131.313.13", "x.xxx.xxx.xxx.xx", "xxx.xxx.xxx.xxx."}, 4) : night ? "1-3-4-3-2-3-4-3-" : s.any({"x...x.x.x...x.x.", "..X...X...X...X.", "1.3.2.3.1.3.2.3."}, 5);
    s.comp(CComp, motor, Voicing::Triad, night ? 4 : 3, 55, 76, night ? .62f : .56f, 0, night ? 1.4f : .7f);
    if (!fight || full) s.line(CArp, three ? "3:1 . 5 . 1' . 3' . 1' . 5 ." : s.any({"1 3 5 1' 3' 1' 5 3 1 3 5 1' 3' 1' 5 3", "1' . 5' . 3' . 5' . 1' . 5' . 3' . 2' .", "5' 3' 1' 5 5' 3' 1' 5 4' 2' 7 5 4' 2' 7 5"}, 6), 74, {.onChord = true, .v = full ? .5f : .42f, .gate = .8f});
    s.bed(CPad, Voicing::Open, 4, 52, 77, full ? .56f : .38f, .25f);
    if (full || fight) s.comp(CStab, three ? "3:X-----x-x-x-" : fight ? s.any({"X-..X-..X-X-....|X-..X-..X---X---", "X--X--X-........|X--X--X-..X-X-X-"}, 7) : "X-----x-X---....|X---X---X---x-x-", Voicing::Triad, 4, 55, 76, .72f);
    if (full && !night) s.comp(CComp2, three ? "3:X-----------" : "X-------X-------", Voicing::Open, 3, 50, 69, .6f);
    // A tune you still whistle twenty years later: a leap of a fifth, dotted rhythms, a clear answer.
    Tune t{.cells = {"X---x-x-X-----x-", "x--xX---x--xX---", "X-----x-x-x-X---", "x-x-X---x-x-X---"}, .lo = 62, .hi = 86, .centre = 73, .v = .84f, .gate = .9f, .leap = 4, .grace = .2f, .salt = 1};
    if (three) t.cells = {"3:X-----x-x-x-", "3:x---X---x---", "3:X---x-x-X---"};
    if (l == 'a') s.sing(CLead, t);
    if (l == 'i' && s.bar >= s.bars - 2 && !night) s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 76; t.v = .94f; t.under = -2; t.second = CCounter; if (!three) t.cells = {"X---X---x-x-X---", "X--x--X-x--x--X-", "X-------x-x-x-x-"}; s.sing(CLead, t); }
    if (calm) { t.salt = 3; t.v = .66f; t.centre = 70; t.leap = 3; if (!three) t.cells = {"X-----x-X-------", "x-x-X-------x-x-"}; s.sing(CLead, t); }
    if (s.last && !night) s.stop(s.beats - .5f, {CSnare, CLead});
}

// ---------------------------------------------------------------- big beat
void bigbeatBand(Style& s) {
    loop(s);
    tempo(s, 110, 122, 130); feel(s, 0, .53f, .1f, 0);
    // The drummer comes off a dusty record.
    drumkit(s, {{"lofi", 5}, {"breaks", 1}});
    cast(s, {{RBass, {{"bass_break", 3}, {"bass_acid", 2}}}, {RComp, {{"gtr_fuzz", 2}, {"organ", 2}, {"gtr_funk", 2}, {"clav", 1}}}, {RComp2, {{"organ_stab", 2}, {"piano_bright", 1}}}, {RArp, {{"arp_saw", 2}, {"clav", 1}, {"gtr_funk", 1}}},
             {RPad, {{"strings_synth", 1}, {"pad_dark", 1}}}, {RLead, {{"vocal_cut", 4}, {"gtr_twang", 2}}}, {RStab, {{"brass_stab", 2}, {"organ_stab", 1}}}});
    s.reply.clear();
    charts(s, {"dorian i i i i", "minor i i bVII i", "blues I I I I", "minor i i bIII IV", "minor i i i bVII", "mixolydian I I bVII I", "blues b: I I bIII IV", "minor b: i bVII bVI bVII", "dorian b: i i IV IV"});
    plan(s, {"i16 b16 a16 k8 u8 b16 a8 b16 o8", "i8 a16 b16 k8 u8 b16 s8 b16 o8", "i16 a16 u4 b16 a16 k8 u8 b16 o8"});
    mix(s, .16f, 1.f, .14f, .08f, .62f, .8f, .75f, .5f);
    s.kind = LeadKind::Riff; s.overheads = 600;
}
void bigbeat(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool full = s.peak || l == 'o', bare = l == 'k', build = l == 'u', start = l == 'i' && s.bar < s.bars / 2;
    // One break, squashed until it breathes. It is louder than everything else.
    const char* kick = s.any({"9.9...9..99.....|9.9...9..99...9.", "9.....9.9.9.....|9..9..9...9.....", "9.9....9.99.....|9.9....9..9..9..", "9.9....9.99.....|9.9....9.99....."}, 1);
    const char* snare = s.any({"....9..3.3..9..3|....9..3.3..9.39", "....9.......9...|....9..5....9..7", "....9..7.5..9..5"}, 2);
    if (build) { s.kit(Snare, s.last ? "8888888899999999" : s.bar >= s.bars / 2 ? "8.8.8.8.8.8.8.8." : "8...8...8...8...", .5f + .45f * s.x()); s.kit(Kick, "9...9...9...9...", .8f); }
    else if (!bare) { s.kit(Kick, kick, 1.05f); s.kit(Snare, snare, 1.05f); s.kit(full ? Open : Hat, full ? "8...7...8...7..." : "8.6.8.6.8.6.8.6.", full ? .7f : .85f); if (full) { s.kit(Hat, "..7...7...7...7.", .8f); s.hand(Tamb, "8.6.8.6.8.6.8.6.", .7f); } if (s.bar % 8 == 0 && full) s.hit(Crash, 0, .95f); if (s.in8 == 7) tumble(s, 3, {Snare, Snare, Floor, Floor}, .9f); }
    else s.kit(Hat, "7.5.7.5.7.5.7.5.", .6f);
    // The riff belongs to the bass. Guitar or organ doubles it when the roof comes off.
    const std::string riff = s.riff({"x..x..x.x...x.x.", "x.x...x..xx.x...", "x.xx..x.x..x..x.", "x...x.xx..x.x..."}, "1 3 4 5 7 1'", 3, 2);
    if (!start) { s.line(CBass, riff, 38, {.v = 1, .gate = .8f, .own = false}); if (full) s.line(CComp, riff, 50, {.v = .8f, .gate = .75f, .own = false, .stack = s.is(CComp, "gtr_fuzz") ? 1 : 0}); }
    s.cut(CBass, full ? .85f : bare || build ? .2f + .7f * s.x() : .5f, full ? .9f : bare || build ? .25f + .72f * s.x() : .55f);
    if (l == 'a' || start) s.comp(CComp2, s.any({"T..T..T.........", "..T.....T..T....", "T...............|......T..T......"}, 4), Voicing::Triad, 3, 57, 76, .7f);
    if (build || full) s.line(CArp, s.any({"1 1' 1 1 b3 1 1' 1 4 1 1' 1 b3 1 5 1", "1' 1 1' . 1 1' . 1 1' 1 1' . 7 1 5 ."}, 5), 62, {.v = .4f + .24f * s.x(), .gate = .5f, .own = false}); s.cut(CArp, .2f + .75f * s.x(), .25f + .74f * s.x());
    if (full) s.comp(CStab, s.any({"T.......T..T....", "T..T............|..........T.T...", "................|T...T..T..T....."}, 6), Voicing::Triad, 4, 53, 74, .95f);
    if (build || bare) s.bed(CPad, Voicing::Power, 3, 50, 74, bare ? .36f : .5f, bare ? .4f : 1);
    // Somebody's old soul record, one word of it, over and over.
    s.sing(CLead, {.cells = {"x.x.......x.x...", "x.xx.x..........", "..x..x..x.xx....", "x...x...xxx.x..."}, .lo = 55, .hi = 76, .centre = 64, .v = full ? .92f : bare ? .84f : .6f, .gate = .8f, .bars = 2, .leap = 2, .five = true, .salt = bare ? 2 : 1});
    if (s.last && l != 'i') s.stop(build ? 2 : 3, {CLead});
}

#define SCENES_CHARTS \
    {"pop", popBand, pop}, {"synthpop", synthpopBand, synthpop}, {"electropop", electropopBand, electropop}, {"electro", electroBand, electro}, {"trap", trapBand, trap}, {"rb", rbBand, rb}, \
    {"videogamemusic", gameBand, videogamemusic}, {"bigbeat", bigbeatBand, bigbeat},
