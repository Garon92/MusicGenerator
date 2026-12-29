// Lagos, Accra, Johannesburg, Luanda and Port of Spain. The pulse sits in the
// hand percussion; harmony and tune are short and leave the drums room.

// ---------------------------------------------------------------- afrobeats
void afrobeatsBand(Style& s) {
    tempo(s, 97, 105, 114); feel(s, 0, .17f, .22f, 5);
    drumkit(s, {{"808", 3}, {"deep", 2}, {"electro", 1}});
    cast(s, {{RBass, {{"bass_sub", 3}, {"bass_log", 2}, {"bass_moog", 1}}},
             {RComp, {{"gtr_clean", 4}, {"gtr_nylon", 1}, {"marimba", 1}}},
             {RComp2, {{"rhodes_dark", 2}, {"organ_stab", 1}, {"synth_stab", 1}}},
             {RPad, {{"pad_warm", 1}, {"strings_synth", 1}}},
             {RArp, {{"kalimba", 1}, {"pluck_soft", 2}}},
             {RLead, {{"vocal_cut", 3}, {"sax_alto", 2}, {"lead_square", 1}}},
             {RStab, {{"brass_stab", 1}}}});
    reply(s, {{"voice_ooh", 2}, {"flute", 1}});
    charts(s, {"minor i bVII bVI bVII", "minor i bVI bIII bVII", "dorian i7 IV i7 IV", "major vi IV I V", "minor i iv bVII i", "minor b: bVI bVII i i"});
    plan(s, {"i4 a8 b8 a8 p4 b8 k8 b16 o8", "i8 a16 b8 a8 s8 k4 b16 o8", "i4 b8 a16 b8 k8 s8 b8 o8"});
    mix(s, .24f, 1.1f, .24f, .10f, .62f, .85f, .5f, .2f);
}
void afrobeats(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool hook = s.peak || l == 's', bare = l == 'k', entry = l == 'i' && s.bar < s.bars / 2;
    // The kick walks on the beat while the rim and shaker group the bar 3-3-2,
    // twice. Nobody plays a plain backbeat.
    if (!bare && !entry) {
        s.kit(Kick, s.any({"9...7...8...7...|9...7.5.8...7..5", "9...7.4.8...7...", "9..5..6.8...7...|9..5..6.8...7.6."}, 1));
        s.kit(Rim, s.any({"...8..7....7..7.", "...8..7...7...7.|...8..7....7..75", "...8..7....7..7.|...8..7...7.7..."}, 2), 1.05f, 2);
        if (hook) s.kit(Clap, "....4.......5...", .8f, 4);
    }
    s.kit(Hat, entry ? "..4...4...4...4." : hook ? "6.363.6.5.356.6.|6.363.6.5.356.66" : "5..5..5.4..5..5.");
    if (hook && s.in4 == 3) s.kit(Open, "..............5.");
    s.hand(Shaker, "7348437463574374", entry ? .75f : 1.f, 3);
    if (l != 'i' || !entry) {
        s.hand(Conga, s.any({"..........5..6..|......4...5..6.5", "......5......56."}, 3), bare ? 1.1f : .8f);
        s.hand(Tumba, "...............6|........5.......", .85f);
        if (hook || bare) s.hand(AgogoH, s.any({"5..4..5...4.5...", "..5..5....5..5.."}, 4), .7f);
    }
    if (bare) { s.hand(Doum, "8.....6...7.....", 1); s.hand(Tek, "...6..6....6..65", .9f); }

    // The bass speaks between the kicks and rests for most of the second half.
    if (!entry && !(bare && s.bar < s.bars - 4))
        s.low(s.any({"1-----5-..1-..h-|1-----5-....8-a.", "1--1....5-..1-..|1--1....8---5-a.", "..1-..1-5---....|..1-..1-8-5-3-a."}, 5), 33, .92f, .82f);

    // Two-bar guitar figure high up the neck, the answer an octave of the same shape.
    if (l != 'p') {
        Stage::Line g{.onChord = true, .v = hook ? .74f : .68f, .gate = .55f};
        s.line(CComp, s.each({". . 5 . 3' . 5 . . 1' . 5 . 3 . .|. . 5 . 3' . 5 . 6 . 5 . 3 . 1 .",
                              "1' . 5 1' . 3' . . 1' . 5 . . . . .|1' . 5 1' . 3' . 2' . 1' . 5 6 . 5 .",
                              ". 3' . 1' . . 5 . . 3' . 1' . 5 . .|. 3' . 1' . . 5 . 6 . 5 . 3 . . ."}, 6), 64, g);
    }
    if (l != 'i' && !bare) s.comp(CComp2, s.each({"..t...t...t...t.", "...x--....x-....", "..T.......T..T.."}, 7), Voicing::Rootless, 3, 55, 76, hook ? .62f : .5f);
    if (l == 'p' || bare) s.bed(CPad, Voicing::Open, 4, 52, 76, .55f, l == 'p' ? .5f : 0);
    if (l == 'p' || (hook && s.in8 >= 4)) s.line(CArp, "5 . 1' . 3' . 1' . 5 . 1' . 3' . 5' .", 64, {.onChord = true, .v = .55f, .gate = .5f});

    // The voice: a short call, then the band alone.
    Tune t{.cells = {"..x.x.X--.......", "x.x.X-..x.x-....", "..X.x.x-..x.X---"}, .lo = 60, .hi = 79, .centre = 67, .v = .8f, .gate = .8f, .five = true, .under = -2, .second = CCounter, .grace = .4f, .salt = 1};
    if (l == 'a') { if (s.in4 < 2) { t.second = -1; s.sing(CLead, t); } }
    else if (s.peak) { t.cells = {"X.x.x-X-..x.x-..", "x.X.x-x.X---....", "..x.X.x.X-x-...."}; t.salt = 2; t.centre = 70; s.sing(CLead, t); }
    else if (l == 's') { t.cells = {"..x.x.xxX---x.x.", "X-..x.x.xxx.X---", "....x.xxX.x.X---"}; t.salt = 3; t.leap = 3; t.second = -1; t.hi = 80; s.sing(CLead, t); }
    if (hook && s.bar % 2) s.comp(CStab, s.any({"..........T..T..", "............T.T.", "......T...T....."}, 8), Voicing::Triad, 3, 58, 77, .74f);
    if (s.last && !bare && l != 'o') { clear(s, CKick, 3); s.kit(Rim, "............7.77"); }
    if (l == 'p' && s.last) s.stop(3, {CPerc});
}

// ---------------------------------------------------------------- amapiano
void amapianoBand(Style& s) {
    loop(s);
    tempo(s, 110, 112, 115); feel(s, 0, .34f, .14f, 3);
    drumkit(s, {{"deep", 3}, {"808", 1}});
    cast(s, {{RBass, {{"bass_log", 1}}},
             {RComp, {{"rhodes", 2}, {"rhodes_dark", 2}, {"piano", 1}}},
             {RComp2, {{"organ_stab", 1}, {"synth_stab", 1}}},
             {RPad, {{"pad_dark", 1}, {"strings_synth", 1}, {"pad_warm", 1}}},
             {RArp, {{"pluck_soft", 2}, {"kalimba", 1}, {"marimba", 1}}},
             {RLead, {{"vocal_cut", 3}, {"sax_tenor", 1}, {"flute", 1}, {"lead_whistle", 1}}},
             {RStab, {{"voice_ooh", 1}}}});
    reply(s, {{"voice_ooh", 1}});
    charts(s, {"minor i9 iv9 bVII9 bIIImaj7", "minor i9 i9 iv9 v7", "minor bVImaj7 v7 i9 i9", "dorian i9 IV9 i9 IV9", "minor iv9 v7 i9 bIIImaj7"});
    plan(s, {"i8 k8 u4 d16 a8 k8 u4 d16 o8", "i16 u4 d16 k8 s8 u4 d16 o8", "i8 a8 u4 d16 s8 k8 d16 o8"});
    mix(s, .34f, 1.7f, .26f, .18f, .7f, .85f, .45f, .15f);
    s.kind = LeadKind::Drift;
}
void amapiano(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, build = l == 'u', open = l == 'i' && s.bar < s.bars / 2, bare = l == 'k';
    // The shaker drives. The kick is soft and is the first thing to go.
    if (!bare && !build && !open) s.kit(Kick, "7...7...7...7...", drop ? 1 : .85f);
    s.hand(Shaker, "7484758474847585", bare ? .7f : 1.f, 2);
    if (!open) s.hand(Cabasa, "..5...5...5...5.|..5...5...5..45.", .8f);
    if (!open && !bare) {
        s.kit(Rim, s.any({"...5..5....5..4.", "....4..5..4..5..", "...5...4..5...5."}, 1), .9f);
        s.kit(Clap, "....5.......5...", .7f, 3);
    }
    if (drop || l == 'a') {
        s.kit(Open, "..5...5...5...5.", .8f);
        s.hand(Conga, "......5..5....6.|...5..5..5...65.", .7f); s.hand(Tumba, "..........5.....", .8f);
        if (s.in4 == 3) s.hand(WoodH, "..........5.55.5", .8f);
    }
    // The log drum avoids the downbeat, answers itself and falls into each note.
    if (drop) {
        const bool answer = s.in4 >= 2;
        const char* call = s.vary(3, 2) == 0 ? "..1--1..1-..h-1-|..1-..5-..3-1---" : s.vary(3, 2) == 1 ? "...1-1-...8-..5-|...1-1-..h-1----" : "..1-1-..3-1-..h-|....1-1-..8-5-3-";
        const char* reply = s.vary(2, 3) ? "..8-..5-3-1-...1|1111..1---..5-b-" : "..1-111-..8---5-|..1-..h-..1-1111";
        s.low(answer ? reply : call, 33, .95f, .78f);
        if (s.in8 == 7) { clear(s, CBass, 2); s.low("........1111h-1-", 33, .96f, .7f); }
        for (auto& n : s.o.notes) if (n.ch / 2 == CBass) { n.slide = 6; n.slideTime = .055f; }
    } else if (l == 'a' || l == 's') s.low("1---------..h---|1-------....5-a-", 33, .72f, .9f);
    // Late, wide keyboard chords; the second one is the hook.
    s.comp(CComp, s.each({"..X---..x-------", "...X--....x---..|...X--.x--......", "X--...x---..x-..|...x--..X-------"}, 4), Voicing::Rootless, 4, 53, 77, drop ? .66f : .74f, 7);
    if (bare || build || l == 'i') s.bed(CPad, Voicing::Open, 4, 48, 74, .56f);
    if (drop && s.bar >= 8) s.comp(CComp2, "...t..t....t..t.", Voicing::Triad, 3, 62, 81, .5f);
    if (l == 'i' || bare || s.in8 >= 4) s.line(CArp, s.pick(2, 8) ? s.riff({"x..x..x..x..x...", "..x.x..x..x..x..", "x...x..x...x.x.."}, "3 5 7 1' 3'", 5) : s.any({"5 . . 1' . . 7 . . 5 . . 3 . . .", ". . 1' . 7 . . 5 . . 3' . . 1' . ."}, 5), 67, {.onChord = true, .v = .52f, .gate = .6f});
    Tune t{.cells = {"..x.x-..X---....", "....x.x.X-..x---", "x.X-....x.x-...."}, .lo = 58, .hi = 78, .centre = 66, .v = .74f, .gate = .85f, .five = true, .grace = .5f, .salt = 1};
    if ((drop && s.in4 >= 2 && s.bar >= 4) || ((l == 'a' || bare) && s.in4 < 2)) s.sing(CLead, t);
    if (l == 's') { t.cells = {"X---x.x.x-X-....", "..x.xxx.X-----..", "....X-x.x.x-X---"}; t.leap = 3; t.salt = 2; t.hi = 81; s.sing(CLead, t); }
    if (build) {
        s.kit(Snare, s.x() < .5f ? "5.......5......." : s.last ? "5.5.5.5.55556677" : "5...5...5.5.5.5.", .8f);
        s.cut(CComp, .3f + .5f * s.x(), .4f + .6f * s.x());
        if (s.last) s.stop(3.25f);
    }
    if (drop && s.in8 == 7) clear(s, CKick, 3);
}

// ---------------------------------------------------------------- afro house
void afrohouseBand(Style& s) {
    loop(s);
    tempo(s, 118, 121, 125); feel(s, 0, .12f, .14f, 0);
    drumkit(s, {{"deep", 2}, {"warehouse", 1}, {"909", 1}});
    cast(s, {{RBass, {{"bass_moog", 2}, {"bass_sub", 1}, {"bass_pluck", 1}}},
             {RComp, {{"marimba", 2}, {"kalimba", 1}, {"pluck_soft", 1}}},
             {RComp2, {{"rhodes_dark", 1}, {"synth_stab", 2}}},
             {RPad, {{"pad_dark", 2}, {"choir", 1}}},
             {RArp, {{"arp_saw", 1}, {"pluck_soft", 1}}},
             {RLead, {{"vocal_cut", 2}, {"flute", 1}, {"lead_square", 1}}},
             {RStab, {{"choir", 1}, {"voice_ooh", 1}}}});
    charts(s, {"minor i i bVI bVII", "phrygian i i bII i", "dorian i7 i7 IV IV", "minor i v bVI v", "minor i i i bVII", "minor i iv i v", "minor bVI bVI i i", "dorian i7 bVII IV i7"});
    plan(s, {"i8 a16 k8 u4 d16 a8 k8 u4 d16 o8", "i16 a8 u4 d16 k16 u4 d16 o8"});
    mix(s, .28f, 1.6f, .3f, .34f, .52f, .85f, .5f, .2f);
    s.kind = LeadKind::Drift;
}
void afrohouse(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool drop = s.peak, bare = l == 'k', build = l == 'u', open = l == 'i' && s.bar < s.bars / 2;
    if (!bare && !build) s.kit(Kick, "9...9...9...9...|9...9...9...9...|9...9...9...9...|9...9...9...9..5");
    if (!open) s.kit(Clap, bare ? "............5..." : "....6.......6...", .85f, 2);
    s.hand(Shaker, "6354735463547354", .95f, 2);
    if (!bare && !open) s.kit(Open, "..6...6...6...6.", .85f);
    // Three hand drummers. In the break they are the whole arrangement.
    const float hands = bare ? 1.15f : .85f;
    s.hand(Tumba, s.any({"6..6..6....6....|6..6..6....6..5.", "7.....5.7..5....|7.....5.7..5..55"}, 1), hands);
    if (!open) {
        s.hand(Conga, s.any({"..5..5.7..5.7...|..5..5.7..5.75.5", "...5.7....5..75."}, 2), hands);
        s.hand(BongoH, "....5..4....5.4.|....5..4..5.5.45", .75f * hands);
        s.hand(AgogoL, s.any({"5..5..5...5.5...", "..5.5..5..5.5..."}, 3), .6f);
    }
    if (bare || s.in8 == 7) s.hand(Doum, "7..6..7.....7.66", .9f);
    if (s.in8 == 7) { s.hit(Floor, 3, .7f); s.hit(Low, 3.5f, .74f); s.hit(High, 3.75f, .8f); }
    if (!bare && !build && !open)
        s.low(s.any({"..1-..1...1-h-..|..1-..1...5-h-w-", "...1..1-...1..h-|...1..1-..3-1-..", "..1.1-..1...h-1-"}, 4), 33, .9f, .7f);
    // One wooden ostinato all the way through; only its filter and answer change.
    s.line(CComp, s.pick(4, 7) ? s.riff({"x.x..x.x..x.x...", "x..x..x.x..x..x.", "x.x.x..x.x..x.x.", "..x.x..x..x.x.x."}, "1 3 5 7 1' 3'", 5) : s.any({"1 . 5 . . 1' . 5 . . 7 . 5 . . .|1 . 5 . . 1' . 5 . . 3' . 1' . 7 .", "5 . . 1' . . 5 . 7 . . 5 . . 3 .",
                         "1' . 7 . 5 . . 1' . . 7 . 5 . 3 .|1' . 7 . 5 . . 1' . . 7 . 5 . 6 ."}, 5), 60, {.onChord = true, .v = drop ? .78f : .68f, .gate = .55f});
    if (drop || l == 'a') s.comp(CComp2, s.each({"...T..T.........", "......T..T..T...", "...T..T....T...."}, 6), Voicing::Triad, 3, 57, 74, .64f);
    if (bare || build || l == 'i') s.bed(CPad, Voicing::Wide, 3, 43, 70, .6f);
    if (drop && s.bar >= 8) { s.line(CArp, "1 1' 1 5 1 1' 7 5 1 1' 1 5 7 5 3 5", 57, {.onChord = true, .v = .5f, .gate = .5f}); s.cut(CArp, .35f + .1f * s.in4, .45f + .1f * s.in4); }
    Tune t{.cells = {"X---..x.x-......", "..x.x.x-X---....", "x.x.X-......x.x."}, .lo = 57, .hi = 76, .centre = 64, .v = .76f, .gate = .8f, .bars = 4, .five = true, .grace = .5f, .salt = 1};
    if ((bare && s.bar >= s.bars / 2) || (drop && s.in4 < 2) || (l == 'a' && s.in8 >= 6)) s.sing(CLead, t);
    if (drop && s.in4 >= 2) s.comp(CStab, "X-----..........|....x-..x-......", Voicing::Triad, 3, 55, 72, .7f);
    if (build) { s.kit(Snare, s.last ? "4.4.5.5.66667788" : "4...4...4...4.4.", .75f); s.cut(CComp, .3f + .5f * s.x(), .4f + .6f * s.x()); if (s.last) s.stop(3.5f); }
}

// ---------------------------------------------------------------- highlife
void highlifeBand(Style& s) {
    tempo(s, 114, 123, 130); feel(s, 0, .08f, .34f, 0);
    drumkit(s, {{"kit_rock", 2}, {"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_pick", 2}, {"bass_finger", 2}}},
             {RComp, {{"gtr_clean", 3}, {"gtr_twang", 1}}},
             {RComp2, {{"gtr_funk", 2}, {"gtr_clean", 1}}},
             {RPad, {{"organ", 2}}},
             {RLead, {{"trumpet", 3}, {"sax_tenor", 2}, {"sax_alto", 1}}},
             {RArp, {{"gtr_twang", 2}, {"gtr_clean", 1}}},
             {RStab, {{"brass", 2}, {"brass_stab", 1}}}});
    reply(s, {{"sax_tenor", 2}, {"trumpet", 1}});
    charts(s, {"major I IV V I", "major I I IV V", "major I IV I V", "major I ii V I", "mixolydian I bVII IV I", "major I V IV I"});
    plan(s, {"i4 b8 a16 b8 s16 a8 b8 k8 b8 o4", "i8 b8 a8 s16 b8 k8 s8 b8 o4", "i4 b8 a8 b8 s16 k8 s16 b8 o4"});
    mix(s, .2f, .9f, .08f, .0f, .62f, .85f, .4f, .12f);
}
void highlife(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool horns = s.peak, solo = l == 's', drums = l == 'k', open = l == 'i';
    // The bell is the clock. A light foot on every beat, the hats lean on the "and" and the "a".
    s.hand(AgogoH, s.any({"7..7..7...7.7...", "7.7..7.7.7..7.7."}, 1), drums ? .9f : .4f);
    if (!open || s.bar >= 2) {
        s.kit(Kick, s.any({"9...5..36...6...|9..3..5.6...6.3.", "9...5...6..36...|9..4....6...6..5"}, 2), .95f);
        s.kit(Rim, s.any({"...7..8....7..7.", "...7..8...57..7.|...7..8...5.7..."}, 3), .95f);
        s.kit(Hat, s.any({"4.68..75..75..54", "4.67..86..75..64|4.67..85..86...."}, 7), .85f);
    }
    s.hand(Conga, "..4...7.....77..|..4...7...4.77.4", drums ? 1.15f : .8f); s.hand(Tumba, drums ? "7..5....7.5....." : "................|........6.......", .9f);
    if (drums) { s.hand(Doum, "8..6..8.6..8..6.", 1); s.hand(Slap, "....8...8...8.88", .9f); }
    if (s.last && !open) { clear(s, CSnare, 3); s.hit(Snare, 3, .7f); s.hit(Snare, 3.25f, .5f); s.hit(High, 3.5f, .75f); s.hit(Floor, 3.75f, .8f); }
    // The bass never sits down: broken chords through every change, always ahead of the beat.
    if (!drums || s.bar >= s.bars - 4) s.low(s.any({"1--1.35-1--35-6-|1--1.35-6--53-a-", "1--3-5-1..5-3-1-|1--3-5-6..5-3-a-", "1-1--5-3-1--5-6-|1-1--5-8-6--5-a-"}, 4), 31, .88f, .86f);
    // Two guitars lock: broken sixths above, clipped chords below.
    if (!drums) {
        s.line(CComp, s.each({"3' 5 1' 5 3' 5 1' . 4' 6 1' 6 3' 5 1' .|3' 5 1' 5 6 1' 5 . 3 5 4 3 2 . 1 .",
                              "1' . 5 3' . 5 1' . 3' . 5 1' . 6 5 .|1' . 5 3' . 5 4' . 3' . 2' 1' . 6 5 .",
                              "5 3 5 1' . 3' 1' 5 . 5 6 1' . 5 3 .|5 3 5 1' . 3' 2' 1' 6 . 5 . 3 . 1 ."}, 5), 65, {.onChord = true, .v = horns ? .66f : .74f, .gate = .8f});
        s.comp(CComp2, s.any({"..t.t.T...t.t.T.", "t..t..t...t.t..."}, 6), Voicing::Triad, 3, 57, 74, .5f, 5);
    }
    if (l == 'b' || l == 'a') s.comp(CPad, "..t...t...t...t.", Voicing::Triad, 3, 57, 74, .4f);
    // A written horn theme, then solos over the vamp with riffs behind them.
    Tune t{.cells = {"..x.X-x.X---....", "x.x.x-X-..x.X---", "X-x.x.x-X-......", "..x.x.x.X-x.x---"}, .lo = 58, .hi = 80, .centre = 69, .v = .86f, .gate = .82f, .leap = 2, .under = -2, .second = CCounter, .salt = 1};
    if (horns || (open && s.bar >= s.bars - 4)) s.sing(CLead, t);
    else if (l == 'a' && s.in4 >= 2 && s.bar >= 4) { t.salt = 4; t.v = .7f; t.second = -1; s.sing(CLead, t); }
    if (solo) {
        if (s.turn % 2 == 0) s.sing(CArp, {.cells = {"x.xxx.X-x.x.x.x.", "..x.x.xxX-..x.x.", "xxx.x.x.xxx.X---", "X-..xxx.x.X-...."}, .lo = 60, .hi = 80, .centre = 71, .v = .82f, .gate = .7f, .leap = 3, .grace = .4f, .salt = 2});
        else s.sing(CLead, {.cells = {"..x.xxx.X-x.x-..", "X---..x.x.xxX---", "xx..xx.x.X--...."}, .lo = 57, .hi = 80, .centre = 68, .v = .86f, .gate = .8f, .leap = 3, .grace = .5f, .salt = 3});
        if (s.bar >= 8) s.comp(CStab, "............T.T.|..T.T.x-........", Voicing::Triad, 3, 57, 74, .62f);
    }
}

// ---------------------------------------------------------------- kizomba
void kizombaBand(Style& s) {
    tempo(s, 84, 92, 100); feel(s, 0, .10f, .2f, 5);
    drumkit(s, {{"808", 2}, {"electro", 1}, {"deep", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_sub", 2}, {"bass_fm", 1}}},
             {RComp, {{"gtr_nylon", 3}, {"gtr_clean", 2}}},
             {RComp2, {{"fm_piano", 2}, {"rhodes_dark", 1}}},
             {RPad, {{"strings_synth", 2}, {"pad_warm", 1}}},
             {RArp, {{"gtr_clean", 2}, {"pluck_soft", 1}}},
             {RLead, {{"sax_alto", 2}, {"vocal_cut", 2}, {"accordion", 1}, {"gtr_echo", 1}}},
             {RStab, {{"synth_stab", 1}}}});
    reply(s, {{"voice_ooh", 1}, {"gtr_echo", 1}});
    charts(s, {"minor i bVI bVII v7", "minor i iv bVII bIII", "harmonic i iv V7 i", "minor i bVII bVI V7", "minor iv bVII i i", "minor bVI bVII i i", "harmonic bVI iv V7 i", "minor b: bVI bVII i v7"});
    plan(s, {"i4 a8 b8 a8 b8 s8 k4 b8 o4", "i4 a16 b8 k8 b8 s8 b8 o4"});
    mix(s, .32f, 1.5f, .24f, .06f, .55f, .8f, .5f, .15f);
}
void kizomba(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool bare = l == 'k', open = l == 'i' && s.bar < 2, hook = s.peak || l == 's';
    // Zouk: the kick walks 3-3-2 and the rim marks the last of each group.
    if (!bare && !open) {
        s.kit(Kick, s.any({"9...8.5.9...8.5.", "9...8...9...8.6.|9...8.5.9..58.6."}, 1));
        s.kit(Rim, "...8..8....7..8.", 1, 2);
        if (hook) s.kit(Snare, "............6...|............6.44", .8f);
    }
    s.kit(Hat, open ? "7..7..7.6..7..7." : "7..84.8.6..74.74|7..84.8.6..74.75", .9f);
    s.hand(Shaker, "5344534453445344", .75f);
    if (!open) { s.hand(Conga, ".......5......66|...5..5.......66", .75f); s.hand(Cabasa, "..5...5...5...5.", .6f); }
    if (s.last && !bare) { s.hit(High, 3.25f, .7f); s.hit(Low, 3.5f, .75f); s.hit(Floor, 3.75f, .8f); }
    if (!open) s.low(s.any({"1-----5-1--5--8-|1-----5-1--5--a-", "1--1--5-..1---h-|1--1--5-..3-5-a-", "1-------5---1-h-|1-----1-5---3-a-"}, 2), 31, .92f, .9f);
    // Nylon arpeggio on the same groups of three, thumb on the changes.
    s.line(CComp, s.pick(2, 7) ? s.riff({"x.xx.x.xx.xx.x.x", "xx.x.xx.x.xx.x..", "x..x.xx.x..x.xx.", "x.x.xx.xx.x.xx.."}, "1 3 5 1' 3' 5'", 3) : s.any({"1 . 5 1' . 3' . 5 1 . 5 1' . 3' . 2'|1 . 5 1' . 3' . 5 1 . 5 3' . 1' . 5", "1 5 1' . . 3' 1' . 5 . 1' . . 3' 5' .|1 5 1' . . 3' 1' . 5 . 1' 3' . 2' 1' ."}, 3), 52, {.onChord = true, .v = .7f, .gate = .95f});
    if (hook || l == 'a') s.comp(CComp2, s.each({"X-----..x-......", "...x--....x-----"}, 4), Voicing::Open, 4, 55, 77, .5f, 6);
    if (hook || bare) s.bed(CPad, Voicing::Open, 4, 55, 79, .5f, .3f);
    if (hook && s.in4 >= 2) s.line(CArp, ". . 3' . 5' . 3' . . . 1' . 3' . . .", 67, {.onChord = true, .v = .55f, .gate = .7f});
    Tune t{.cells = {"..x.x-x-X-----..", "x-x.X---..x-x-..", "..X---x.x-X-----"}, .lo = 58, .hi = 78, .centre = 67, .v = .8f, .gate = .94f, .under = -2, .second = CCounter, .grace = .6f, .salt = 1};
    if (l == 'a' && s.in4 != 3) { t.second = -1; s.sing(CLead, t); }
    if (s.peak) { t.salt = 2; t.centre = 71; t.cells = {"X--x--x-X---x-..", "x.x.X-x-x---....", "..x-X--x--X-...."}; s.sing(CLead, t); }
    if (l == 's') { t.salt = 3; t.leap = 3; t.second = -1; t.cells = {"..x.xxx-X---x.x.", "X-----x.xxx-X---", "x.x-X-x.x.x.X---"}; s.sing(CLead, t); }
    if (s.last && l != 'i' && l != 'o' && s.vary(2, 5)) s.stop(3, {CPerc, CHats, CCym});
}

// ---------------------------------------------------------------- soca
void socaBand(Style& s) {
    tempo(s, 108, 115, 124); feel(s, 0, 0, .14f, 0);
    drumkit(s, {{"two_step", 2}, {"dembow", 2}, {"garage", 1}});
    cast(s, {{RBass, {{"bass_finger", 2}, {"bass_fm", 1}, {"bass_log", 1}}},
             {RComp, {{"synth_stab", 3}, {"piano_bright", 1}}},
             {RComp2, {{"gtr_funk", 1}, {"organ_stab", 1}}},
             {RArp, {{"steelpan", 1}}},
             {RLead, {{"lead_saw", 2}, {"trumpet", 2}, {"lead_room", 1}}},
             {RPad, {{"strings_synth", 1}}},
             {RStab, {{"brass_stab", 3}, {"brass_synth", 1}}}});
    reply(s, {{"trumpet", 1}, {"brass_synth", 1}});
    charts(s, {"major I IV V IV", "major I V vi IV", "major I IV I V", "minor i bVII bVI bVII", "mixolydian I bVII IV I", "major I I IV V", "major IV V I vi", "minor i bVI bIII bVII"});
    plan(s, {"i4 b8 a16 p4 b16 k8 s8 u4 d16 o4", "i4 a16 p4 b16 s8 k4 u4 d16 o4", "i8 b8 a8 p4 b8 k8 u4 d16 b8 o4"});
    mix(s, .18f, .8f, .1f, .16f, .7f, .85f, .55f, .3f);
}
void soca(Stage& s) {
    if (closing(s)) return;
    const char l = s.l;
    const bool jump = s.peak, bare = l == 'k', build = l == 'u' || l == 'p', open = l == 'i' && s.bar < 2;
    // Four on the floor under a marching snare: long, long, short, twice a bar.
    if (!open && !(bare && s.bar < s.bars / 2)) s.kit(Kick, build ? "8...8...8...8..." : "9...9...9...9...");
    if (!open) s.kit(Snare, build && s.last ? "6.6.6.6.66667788" : s.any({"4..8..8.4..8..8.|4..8..8.4..8..88", "...8..8....8..8.|...8..8...58..85"}, 1), bare ? .8f : 1);
    s.kit(Hat, "..7...7...7...7.", .9f);
    if (jump) s.kit(Clap, "....7.......7...", .8f);
    // The iron section never stops.
    s.hand(Cowbell, s.any({"7.557.557.557.55", "7.5.7.557.5.7555"}, 2), bare ? 1.05f : .72f);
    s.hand(Tamb, "5.5.5.5.5.5.5.5.", .6f);
    s.hand(Conga, bare ? "7..7..7.77..7.77" : "...5..5....5..55", bare ? 1.1f : .7f);
    if (bare) { s.hand(Tumba, "..8...8...8..8..", 1); s.hand(Tek, "8..8..8.8..8..8.", .9f); }
    if (s.last && !build && !open) tumble(s, 3, {Snare, High, Low, Floor});
    if (!bare && !open) s.low(s.any({"1..1..8.1..5..8.|1..1..8.5..5..a.", "1-..1.8...1.5.8.|1-..1.8...5.3.a.", "..1...8...1..58."}, 3), 33, .95f, .62f);
    if (!bare) s.comp(CComp, s.each({"T..T..T...T.T...", "..T..T..T..T..T.", "T..T..T.T..T..T.", "..T.T..T..T.T...", "T.T..T..T.T..T.."}, 4), Voicing::Triad, 4, 58, 77, jump ? .78f : .66f);
    s.comp(CComp2, "..t...t...t...t.", Voicing::Triad, 3, 60, 77, .5f, 4);
    if (jump || l == 's') s.line(CArp, s.any({"5 . 1' . 3' . 1' . 5' . 3' . 1' . 5 .", "1' 3' . 5' . 3' 1' . 5 1' . 3' . 1' 5 ."}, 5), 70, {.onChord = true, .v = .74f, .gate = .8f});
    Tune t{.cells = {"x.x.x.X-..x.x.X-", "X..x..x.X-......", "x.xxx.x.X..x..X."}, .lo = 62, .hi = 82, .centre = 71, .v = .86f, .gate = .66f, .under = -2, .second = CCounter, .salt = 1};
    if (l == 'a' && s.in4 < 2) { t.second = -1; t.v = .78f; s.sing(CLead, t); }
    if (jump && s.in4 != 3) { t.salt = 2; s.sing(CLead, t); }
    if (l == 's') { t.salt = 3; t.leap = 3; s.sing(CLead, t); }
    // Brass hits fill the hole at the end of the call.
    if (jump) s.comp(CStab, "............T.T.|T..T..T.........|............T.T.|T..T..T.T.T.T...", Voicing::Triad, 4, 60, 79, .86f);
    if (l == 'a' && s.in4 == 3) s.comp(CStab, "T..T..T...x---..", Voicing::Triad, 4, 60, 79, .8f);
    if (build) { s.bed(CPad, Voicing::Open, 4, 55, 79, .55f, .8f); if (s.last) s.stop(3); }
}

#define SCENES_AFRICA \
    {"afrobeats", afrobeatsBand, afrobeats}, {"amapiano", amapianoBand, amapiano}, {"afrohouse", afrohouseBand, afrohouse}, \
    {"highlife", highlifeBand, highlife}, {"kizomba", kizombaBand, kizomba}, {"soca", socaBand, soca},
