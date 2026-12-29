// Small rooms and big halls: people who play together without a machine.

// ---------------------------------------------------------------- jazz ballad
void jazzballadBand(Style& s) {
    tempo(s, 54, 64, 74); feel(s, .60f, 0, .42f, 10);
    drumkit(s, {{"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_upright", 1}}},
             {RComp, {{"piano", 3}, {"piano_soft", 1}, {"organ", 1}, {"gtr_jazz", 1}}},
             {RLead, {{"sax_tenor", 5}, {"trumpet", 2}, {"sax_alto", 1}, {"trombone", 1}, {"clarinet", 1}}},
             {RArp, {{"piano", 2}, {"gtr_jazz", 1}}}});
    s.reply.clear();
    charts(s, {"major Imaj9 VI7b9 ii9 V7b9", "major Imaj7,vi7 ii9,V13 iii7,VI7alt ii9,V7b9", "harmonic i6 iih7,V7b9 i6 V7alt", "major Imaj7 iv7,bVII7 iii7,bIIIo7 ii7,V7", "minor i9 iv9 iih7,V7alt i6",
               "major b: IVmaj7 #ivo7 iii7,VI7b9 ii9,V13", "major b: iv7 bVII7 Imaj7 VI7alt", "minor b: iv9 bVII13 bIIImaj7 V7alt"});
    plan(s, {"i4 a8 a8 b8 a8 s16 b8 a8 e4", "i4 a16 b8 a8 s8 b8 a8 e4", "a16 b8 a8 s16 b8 a8 e4"});
    mix(s, .3f, 1.9f, 0, 0, .5f, .7f, .25f, .06f);
    s.rubato = .18f;
}
void jazzballad(Stage& s) {
    if (closing(s, Voicing::Rootless, Ride)) return;
    const char l = s.l;
    const bool solo = l == 's', bridge = l == 'b', open = l == 'i';
    // Brushes stir the snare; the hi-hat foot is the only clock. The second chorus doubles up a little.
    if (!open || s.bar >= 2) {
        s.steps("7...6...7...6...", 0, [&](char k, float at, float) { s.put(CHats, at, .9f, Clap, Stage::force(k) * .8f); });
        s.kit(Pedal, "....6.......6...", .8f);
        if (solo || bridge) { s.kit(Ride, "5...5.4.5...5.4.", .75f); s.kit(Snare, s.in4 == 3 ? "..........3.4.3." : "......3.........", .7f); }
        s.kit(Kick, "4.......3.......", .55f);
        if (s.last) { s.kit(Snare, "........4.4.5.4.", .7f); s.hit(Ride, 3.5f, .4f); }
    }
    // In two under the tune, walking under the solo.
    if (!open || s.bar >= 2) s.low(solo && s.bar >= 8 ? s.any({"1...3...5...a...|1...2...3...b...", "1...5...6...a...|1.8.7...5...b..."}, 1) : s.any({"1-------5-----a-|1-------3---5-a-", "1-------5-------|1-----5-8---b---", "1-----x.5---..a-|1-------5---w-a-"}, 2), 31, .8f, .97f);
    s.comp(CComp, open ? "X---..x-....x---" : solo ? s.each({"..x---......x-..", "X---....x---....", "......x---..x---"}, 3) : s.each({"X-------..x-----", "X---..x-----x---", "..X-----....x---"}, 4), Voicing::Rootless, 4, 52, 73, open ? .62f : .5f, 16);
    // The horn talks: late, breathing, scooping into the long notes.
    Tune t{.cells = {"..x-x-x-X-------", "x-x-X-----..x-x-", "X-------..x-x-x-", "..X---x-x-x-X---"}, .lo = 55, .hi = 79, .centre = 65, .v = .76f, .gate = 1.f, .leap = 3, .grace = .9f, .salt = 1};
    if (l == 'a' && !(s.turn == 1 && s.in8 >= 6)) s.sing(CLead, t);
    if (bridge) { t.salt = 2; t.centre = 69; t.v = .84f; s.sing(CLead, t); }
    if (solo) { t.salt = 3 + s.bar / 8; t.v = .8f; t.centre = 67; t.leap = 3; t.cells = {"..xxxxx-X---xxx.", "x-xxx.xxX-----x.", "X---..xxxxx-x-..", "xxx.X---..xxxxx."}; s.sing(CLead, t); }
    // Piano fills only where the horn rests.
    if ((l == 'a' && s.in4 == 3) || open) s.line(CArp, s.each({". . . . . . . . . . 5 6 1' 3' 5' .", ". . . . . . 3' . . 2' . 1' 7 . 5 .", ". . . . . . . . 5' 3' 2' 1' 6 . 5 ."}, 5), 69, {.onChord = true, .v = .48f, .gate = .95f});
}

// ---------------------------------------------------------------- classical guitar
void classicalguitarBand(Style& s) {
    tempo(s, 66, 86, 112); feel(s, 0, 0, .3f, 0);
    s.metres = {{4, 2}, {3, 3}};
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RBass, {{"gtr_thumb", 1}}}, {RComp, {{"gtr_concert", 1}}}, {RLead, {{"gtr_concert", 1}}}});
    s.reply.clear();
    charts(s, {"minor i iv V7 i", "harmonic i i iv V7", "major I V7 I IV,V7", "phrygian i bII i bII", "harmonic i bVI iv V7", "major I vi ii V7", "minor i bVII bVI V7", "harmonic iv i V7 i", "major b: IV I V7 I", "minor b: bIII bVII iv V7", "harmonic b: i/b3 iih7 V7 i"});
    plan(s, {"a16 b8 a8 c16 a8 b8 a8 e4", "a8 a8 b16 c8 a16 b8 e4", "i4 a16 b16 c16 a16 e4"});
    mix(s, .72f, 2.4f, 0, 0, .56f, .55f, .1f, 0);
    s.rubato = .3f;
}
void classicalguitar(Stage& s) {
    const char l = s.l;
    const bool three = s.beats < 3.5f;
    if (l == 'e' && s.bar >= s.bars - 2) {
        if (s.bar == s.bars - 2) {
            const Chord h = s.chord(0);
            int i = 0;
            for (int n : s.voices(CComp, h, Voicing::Guitar, 5, 45, 76)) s.put(CComp, 0, s.beats * 1.9f, (float)n, .66f, 34.f * (float)i++);
            s.put(CBass, 0, s.beats * 1.9f, (float)registerAt(h.root, 40), .8f);
        }
        return;
    }
    // One player: thumb, three fingers, and a tune on top. A piece is built on one of five right-hand studies.
    static constexpr int studies[] = {4, 2, 0, 4, 1, 4, 2, 0, 3};
    const int study = studies[s.pick(9, 1)];
    const float v = l == 'b' ? .74f : l == 'c' ? .6f : .66f;
    const char* pattern = "";
    bool tremolo = false, asturias = false;
    switch (study) {
    case 0: pattern = three ? "3:..2-3-4-3-2-" : "..2-3-4-..2-3-4-"; break;                      // p i m a
    case 1: pattern = three ? "3:.23423.23423" : ".2324232.2324232"; break;                      // sixteenths inside the shape
    case 2: tremolo = l != 'c'; pattern = three ? "3:..2-..3-..2-" : "..2-..3-..2-..3-"; break;     // a held melody in repeated notes
    case 3: asturias = l != 'c'; pattern = three ? "3:....x-..x-.." : "....x---....x---"; break;  // a tune in the thumb under a ringing pedal
    default: pattern = three ? "3:....x---x---" : "....x-......x-.."; break;                        // bass and chord, a small dance
    }
    if (asturias) {
        // The tune is under the thumb, the open string answers every note.
        const char* tune = s.each({"1 2 3 1 4 3 2 1", "5 4 3 2 3 4 3 1", "1 7, 1 2 3 2 1 7,", "3 4 5 4 3 2 1 2", "1 1 3 2 1 7, 6, 7,", "5 5 6 5 4 3 2 1", "3 1 2 7, 1 3 2 1"}, 2);
        const char* half = s.each({"1 2 3 4 3 2", "5 4 3 2 1 2", "1 7, 1 3 2 1", "3 2 1 7, 1 2", "1 3 2 1 7, 1"}, 2);
        const bool own = s.pick(3, 12) != 0;
        s.line(CBass, own ? (three ? "3:" : "") + s.riff({three ? "xxxxxx" : "xxxxxxxx"}, "7, 1 2 3 4 5", 2 + s.turn % 2, 1) : three ? std::string("3:") + half : std::string(tune), 45, {.v = .84f, .gate = .9f, .index = 0});
        const int pedal = nearestInMask(64, (uint16_t)(1u << mod(s.home() + 7, 12)));
        for (float at = .25f; at < s.beats; at += .5f) s.put(CComp, at, .9f, (float)pedal, .5f + .1f * s.x());
        if (l == 'b' && s.bar % 2 == 0) s.comp(CComp, "X---............", Voicing::Guitar, 6, 44, 76, .84f, 9);
        return;
    }
    s.low(three ? (study == 4 ? "3:1---........" : s.any({"3:1-----5---..", "3:1-------3---", "3:1-----------"}, 3)) : s.any({"1-------5-------|1-----..3---a---", "1-------1---5---|1-------5---h---", "1-----------5---|1-------b-------"}, 3), 41, .78f, .98f);
    s.comp(CComp, pattern, Voicing::Guitar, 5, 48, 72, v * .8f, 5, 1.f);
    if (tremolo) {
        Tune t{.cells = {"X-------x---x---", "x---x---X-------", "X---x---x-------"}, .lo = 64, .hi = 83, .centre = 73, .v = .7f, .gate = 1.f, .leap = 2, .salt = 1};
        const size_t from = s.o.notes.size();
        s.sing(CLead, t);
        // Every held note becomes four strokes a beat, the first of them left to the thumb.
        std::vector<NoteOut> held(s.o.notes.begin() + (long)from, s.o.notes.end());
        s.o.notes.resize(from);
        for (auto& n : held) for (float at = n.beat; at < n.beat + n.dur - .05f; at += .125f) {
            const int k = (int)std::lround((at - n.beat) / .125f) % 4;
            if (k) s.put(CLead, at, .12f, n.key, .5f + .04f * (float)k);
        }
        return;
    }
    Tune t{.cells = {"X---x---x-x-X---", "x---x-x-X-------", "X-------x---x---", "x-x-x-x-X---x---"}, .lo = 62, .hi = 84, .centre = l == 'b' ? 75 : 71, .v = .82f, .gate = 1.f, .leap = 3, .grace = .25f, .salt = 1};
    if (l == 'c') { t.salt = 2; t.v = .74f; t.centre = 69; t.cells = {"X-------X---x---", "x---X-----x-x---", "X-----------x---"}; }
    if (l == 'b') { t.salt = 3; t.cells = {"x-x-X---x-x-X---", "X---x-x-X---x-x-", "xxx-X---x---X---"}; }
    if (l == 'b') { t.under = -2; t.second = CLead; }          // two fingers sing in thirds and sixths
    if (l != 'i') s.sing(CLead, t);
}

// ---------------------------------------------------------------- film score
void filmBand(Style& s) {
    tempo(s, 72, 92, 128); feel(s, 0, 0, .22f, 0);
    s.metres = {{4, 4}, {3, 2}, {6, 1}};
    drumkit(s, {{"kit_rock", 1}}, false);
    s.percKit = "orch_perc";
    cast(s, {{RBass, {{"cellos_bass", 3}, {"contrabass", 2}}},
             {RComp, {{"horns", 3}, {"brass", 1}}},
             {RComp2, {{"piano", 2}, {"harp", 2}, {"choir", 1}}},
             {RArp, {{"strings_spic", 5}, {"cello", 1}}},
             {RPad, {{"strings", 3}, {"strings_low", 1}}},
             {RLead, {{"horns", 3}, {"violin", 3}, {"cello", 3}, {"trumpet", 2}, {"oboe", 2}, {"flute", 1}, {"piano", 1}}},
             {RStab, {{"brass", 2}, {"brass_stab", 1}}}});
    reply(s, {{"horns", 2}, {"flute", 1}, {"cello", 1}});
    charts(s, {"minor i i bVI bVI iv iv V V", "minor i bVI bIII bVII", "dorian i i IV IV", "phrygian i i bII i", "major I bVI bIII bVII", "harmonic i iih7 V7 i", "minor i v bVI iv", "major I iii bVI IV",
               "minor b: bVI bVII i i", "minor b: i bVII bVI iv", "major b: IV I V vi"});
    plan(s, {"i8 a16 p8 b16 k8 a8 p4 b16 b8 e4", "i8 a16 k8 p8 b16 c8 p8 b16 e4", "i4 a16 b8 a8 k8 c8 p8 b24 e4"});
    mix(s, .5f, 2.9f, .04f, 0, .62f, .9f, .4f, .12f);
    s.timp = 1; s.crash = .4f; s.rise = .3f;
    s.rubato = .1f;
}
void film(Stage& s) {
    const char l = s.l;
    const bool three = s.beats < 3.5f || s.beats > 5;
    const int scene = s.pick(3, 1);             // a chase, a slow reveal, a wide landscape
    const bool chase = scene == 0, full = s.peak, build = l == 'p', quiet = l == 'i' || l == 'k';
    const float x = s.x();
    if (l == 'e' && s.bar >= s.bars - 2) {
        if (s.bar == s.bars - 2) {
            const Chord h = s.chord(0);
            for (int n : s.voices(CPad, h, Voicing::Open, 5, 48, 79)) s.put(CPad, 0, s.beats * 1.9f, (float)n, .74f);
            for (int n : s.voices(CComp, h, Voicing::Open, 4, 45, 70)) s.put(CComp, 0, s.beats * 1.8f, (float)n, .8f);
            s.put(CBass, 0, s.beats * 1.9f, (float)registerAt(h.root, 31), .9f);
            s.hand(BassDrum, "9...............", 1); s.hand(Crash, "8...............", .8f);
            s.put(CTimp, 0, 2, (float)registerAt(h.root, 43), .9f);
        }
        return;
    }
    const auto drum = [&](int key, const char* four, const char* six, float gain) { s.hand(key, three ? six : four, gain); };
    // The drums are few and huge, and in a chase they never rest.
    if (full || (chase && l == 'a' && s.bar >= 8)) {
        if (chase) { drum(BassDrum, "9..7..7.9..7..7.|9..7..7.9.7.7.77", "3:9..7..9.7.7.|3:9..7..9.7777", full ? 1 : .7f); if (full) drum(Snare, "..55.555..55.555", "3:..55.5..55.5", .75f); }
        else drum(BassDrum, "9.......7.......|9.......7...6.7.", "3:9.......7...|3:9.....6.7.7.", 1);
        s.put(CTimp, 0, 1.2f, (float)registerAt(s.chord(0).root, 43), full ? .86f : .6f);
        if (full && s.in2()) s.put(CTimp, s.beats - 1, .9f, (float)registerAt(s.chord(0).root + 7, 41), .74f);
        if (full && s.bar % 8 == 0) s.hand(Crash, "8...............", .85f);
    }
    if (build) {
        if (s.last) { s.hand(CymbalRoll, "8...............", .7f); for (float at = 0; at < s.beats; at += .125f) s.put(CTimp, at, .14f, (float)registerAt(s.chord(at).root, 43), .24f + .5f * at / s.beats); }
        drum(BassDrum, s.bar % 2 ? "6.......6...6.6." : "6...............", s.bar % 2 ? "3:6.......6.6." : "3:6...........", .7f + .3f * x);
    }
    // Low strings: a pedal, an ostinato, or a slow step down. Never a pop bass line.
    if (l == 'i' && s.bar < 2) { s.bed(CPad, Voicing::Octaves, 2, 55, 74, .4f, 1); return; }
    s.low(chase && !quiet ? (three ? "3:1.1.1.1.1.1." : "1.11.11.1.11.1h.") : "1---------------", 31, full ? .92f : .74f, chase ? .62f : 1.f);
    // Spiccato cells in groups that push against the bar.
    if (!quiet || (chase && l == 'k')) {
        const char* cell = three ? s.any({"1 1 5 1 1 5 3' 5 1' 5 3 5", "1 5 1' 5 1 5 1' 5 2' 1' 5 3"}, 2)
                                 : s.any({"1 1 5 1 1 3' 1 1 5 1 1 3' 1 5 3' 5", "1 . 1 1 5 . 1 1 3' . 1 1 5 . 3 1", "1' 5 3 1' 5 3 1' 5 3 1' 5 3 1' 5 1' 3'", "1 3 5 1' 5 3 1 3 5 1' 5 3 1 3 5 1'"}, 2);
        if (chase || full || build) s.line(CArp, three ? std::string("3:") + cell : std::string(cell), full ? 64 : 57, {.onChord = true, .v = full ? .74f : .5f + .2f * x, .gate = .42f});
    }
    // Piano or harp tells the story while the hall is empty.
    if (quiet || (!chase && l == 'a')) s.line(CComp2, three ? "3:1 . 5 . 1' . 3' . 1' . 5 ." : s.any({"1 . . . 5 . . . 1' . . . 3' . . .", "1 . 5 . 1' . 2' . 3' . 2' . 1' . 5 .", "1' . . . . . 7 . 5 . . . . . . ."}, 3), 57, {.onChord = true, .v = .62f, .gate = 1.8f});
    s.bed(CPad, full ? Voicing::Open : Voicing::Open, full ? 5 : 4, full ? 50 : 52, full ? 84 : 72, full ? .74f : .42f + .2f * x, build ? 1.f : .5f);
    if (full || build) s.bed(CComp, Voicing::Open, 4, 43, 67, full ? .8f : .4f + .4f * x, build ? 1.f : .4f);
    if (full && (chase || s.in4 == 3)) s.comp(CStab, three ? "3:X-......X-.." : "X---......X-X-..", Voicing::Power, 3, 41, 65, .84f);
    // A theme in few long notes with one wide leap, so that it can be remembered.
    Tune t{.cells = {"X-----x-X-------", "x---X-------x---", "X-------x---x-x-", "X---x---X-------"}, .lo = 57, .hi = 84, .centre = 67, .v = .7f, .gate = 1.f, .leap = 4, .grace = .1f, .salt = 1};
    if (l == 'a' && (!chase || s.bar >= 4)) s.sing(CLead, t);
    if (l == 'c' || (l == 'k' && s.bar >= 2)) { t.v = .64f; t.centre = 65; t.salt = 1; s.sing(CLead, t); }
    if (full) { t.centre = 74; t.v = .94f; t.second = CCounter; t.under = -4; s.sing(CLead, t); }
    if (build && s.last && scene != 1) s.stop(s.beats - .5f, {CArp});
}

// ---------------------------------------------------------------- minimal music
void minimalBand(Style& s) {
    tempo(s, 112, 132, 152); feel(s, 0, 0, .1f, 0);
    s.metres = {{4, 3}, {3, 3}, {6, 1}};
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RComp, {{"marimba", 3}, {"piano", 3}, {"organ_soft", 1}}},
             {RComp2, {{"piano", 2}, {"vibes", 2}, {"marimba", 2}, {"strings_spic", 1}}},
             {RArp, {{"marimba", 2}, {"flute", 1}, {"clarinet", 2}, {"vibes", 1}, {"piano", 1}}},
             {RBass, {{"cello", 2}, {"clarinet", 1}, {"contrabass", 1}}},
             {RPad, {{"strings", 1}, {"voice_ooh", 1}, {"horns", 1}}},
             {RLead, {{"violin", 1}, {"clarinet", 1}, {"cello", 1}, {"sax_alto", 1}}}});
    s.reply.clear();
    // Two chords are enough for a page; the pulse is what changes.
    charts(s, {"dorian i9 i9 i9 i9 bVII6 bVII6 bVII6 bVII6", "lydian I I I I II/1 II/1 II/1 II/1", "mixolydian Iadd9 Iadd9 Iadd9 Iadd9 bVII6 bVII6 bVII6 bVII6", "minor i i i i bVI6 bVI6 bVI6 bVI6 iv7 iv7 iv7 iv7 bVII6 bVII6 bVII6 bVII6",
               "major vi vi vi vi IV6 IV6 IV6 IV6 I/3 I/3 I/3 I/3 V V V V", "dorian i i i i IV/1 IV/1 IV/1 IV/1"});
    plan(s, {"i16 a24 b24 k8 a16 b24 o8", "i16 a16 b16 a16 k16 b32 o8", "i8 a32 b32 k8 b24 o8"});
    mix(s, .3f, 1.6f, .06f, 0, .66f, .95f, .2f, 0);
    s.kind = LeadKind::Drift;
}
void minimal(Stage& s) {
    const char l = s.l;
    const bool full = s.peak, bare = l == 'k';
    const int pulses = (int)std::lround(s.beats * 2);
    const int page = s.passed / 4;
    // A cell of eighth notes. It fills up note by note, then the second player slips ahead of the first.
    static constexpr int cells[][12] = {{0, 2, 4, 1, 3, 4, 0, 4, 2, 4, 1, 3}, {0, 4, 2, 4, 5, 4, 2, 4, 0, 4, 3, 4}, {0, 2, 3, 5, 4, 0, 5, 2, 3, 0, 5, 4}, {4, 0, 4, 2, 3, 4, 0, 2, 4, 5, 3, 2}, {0, 4, 7, 4, 2, 4, 6, 4, 0, 4, 5, 4}, {4, 5, 4, 0, 2, 4, 5, 7, 4, 2, 0, 2}};
    int cell[12];
    std::copy_n(cells[s.pick(6, 1)], 12, cell);
    // Every piece moves three places of the cell to another note of it.
    for (int k = 0; k < 3; ++k) { const int at = 1 + s.pick(11, 20 + k), to = s.pick(12, 30 + k); if (cell[to] != cell[at - 1] && cell[to] != cell[(at + 1) % 12]) cell[at] = cell[to]; }
    const int fill = l == 'i' ? 3 + s.bar * (pulses - 3) / std::max(1, s.bars - 1) : l == 'o' ? pulses - s.bar : pulses;
    auto play = [&](int ch, int centre, int shift, float v, int notes, bool doubled) {
        if (!s.on(ch)) return;
        for (int i = 0; i < pulses; ++i) {
            // the order in which places are filled is fixed for the piece
            const int place = (i * 5 + s.pick(pulses, 9)) % pulses;
            if (place >= notes) continue;
            const float at = (float)i * .5f;
            const Chord h = s.chord(at);
            const uint16_t m = s.scale(h);
            const int root = registerAt(h.root, centre);
            const int step = cell[(size_t)((i + shift) % pulses) % 12];
            const int key = nearestInMask(stepInMask(root, m, step), step % 2 ? m : h.mask());
            s.put(ch, at, .46f, (float)key, v * (i == 0 ? 1.12f : i % 3 == 0 ? 1.f : .86f));
            if (doubled && i % 2 == 0) s.put(ch, at + .25f, .22f, (float)stepInMask(key, h.mask(), 1), v * .7f);
        }
    };
    const int slip = l == 'a' || full ? page % pulses : 0;
    play(CComp, 58, 0, full ? .72f : .64f, fill, full && s.bar >= 8);
    if (l != 'i' || s.bar >= 8) play(CComp2, 65, slip, .58f, l == 'i' ? fill / 2 : bare ? pulses / 2 : fill, false);
    if (full || (l == 'a' && s.bar >= 8)) play(CArp, 72, slip * 2 + 3, full ? .62f : .5f, full ? pulses : pulses / 2, false);
    // Breaths: one long tone swells and dies while the pulse goes on.
    if (!(l == 'i' && s.bar < 8)) {
        const Chord h = s.chord(0);
        if (s.on(CBass) && s.bar % 2 == 0) if (auto* n = s.put(CBass, 0, s.beats * 1.9f, (float)registerAt(h.bass, std::max(36, s.patch(CBass).lo)), full ? .7f : .5f)) n->swell = .8f;
        if (full || bare) s.bed(CPad, Voicing::Open, 3, 57, 77, .46f, .9f);
    }
    if (full && s.bar >= s.bars / 2) s.sing(CLead, {.cells = {"X---------------", "X-------x-------", "x---X-----------"}, .lo = 60, .hi = 82, .centre = 72, .v = .6f, .gate = 1.f, .leap = 2, .salt = 1});
}

// ---------------------------------------------------------------- orchestra
void orchestraBand(Style& s) {
    tempo(s, 92, 130, 158); feel(s, 0, 0, .24f, 0);
    s.metres = {{4, 3}, {3, 3}};
    drumkit(s, {{"kit_brush", 1}}, false);
    s.percKit = "orch_perc";
    cast(s, {{RBass, {{"cellos_bass", 3}, {"contrabass", 1}}},
             {RComp, {{"strings", 2}, {"strings_spic", 1}}},
             {RComp2, {{"horns", 1}}},
             {RArp, {{"flute", 1}, {"clarinet", 1}, {"oboe", 1}}},
             {RPad, {{"strings_low", 1}, {"strings", 1}}},
             {RLead, {{"violin", 4}, {"oboe", 2}, {"flute", 1}, {"clarinet", 1}, {"horns", 1}, {"cello", 1}}},
             {RStab, {{"brass", 2}, {"trumpet", 1}}}});
    reply(s, {{"flute", 1}, {"clarinet", 1}, {"oboe", 1}, {"bassoon", 1}});
    charts(s, {"major I V7/7 I/3 V7 I IV I/5,V7 I", "major I I V7 V7 V7 V7 I I", "harmonic i i V7 V7 i iv i/5,V7 i", "harmonic i iio/4 V7 i bVI iv V V7", "major I vi ii/4 V7 iii vi ii,V7 I", "minor i v/b7 bVI bIII iv i iio/4 V7",
               "major b: V V I I II7 II7 V V7", "harmonic b: bIII bVII bIII iv i/b3 iio/4 V V7", "major s: vi III7 vi II7 V I/5 V7 V7", "harmonic s: iv V7 i bVI bII/4 V7 i V7"});
    plan(s, {"a16 b16 a8 s16 p4 a16 b16 e4", "i4 a16 b16 s16 a16 p8 b16 e4", "a8 a8 b16 s16 p8 a16 b8 e4"});
    mix(s, .42f, 2.3f, 0, 0, .62f, .95f, .15f, 0);
    s.timp = 1; s.rubato = .12f;
}
void orchestra(Stage& s) {
    const char l = s.l;
    const bool three = s.beats < 3.5f, develop = l == 's', full = s.peak, build = l == 'p';
    const int kind = s.pick(3, 1);         // allegro, andante, a dance
    const float x = s.x();
    if (l == 'e') {
        // The hammer strokes that end a symphony.
        const char* strokes = s.bar == s.bars - 1 ? "................" : s.bar == s.bars - 2 ? "X-------........" : "X-....X-X-..X-..";
        const char* g = three ? (s.bar == s.bars - 1 ? "3:............" : s.bar == s.bars - 2 ? "3:X-------...." : "3:X-..X-..X-..") : strokes;
        for (int ch : {CComp, CComp2, CStab}) s.comp(ch, g, Voicing::Open, 4, ch == CComp ? 55 : 48, ch == CComp ? 81 : 72, .92f);
        s.steps(g, 0, [&](char, float at, float d) { s.put(CBass, at, d, (float)registerAt(s.chord(at).root, 33), .94f); s.put(CTimp, at, 1, (float)registerAt(s.chord(at).root, 43), .9f); });
        if (s.bar == s.bars - 2) s.hand(BassDrum, "8...............", .8f);
        return;
    }
    const bool tutti = full || (l == 'a' && s.turn > 1);
    // The strings carry the motion, in repeated quavers, in pizzicato or as a dance bass.
    const char* motion = kind == 0 ? (three ? "3:x.x.x.x.x.x." : "x.x.x.x.x.x.x.x.") : kind == 1 ? (three ? "3:1-2-3-2-3-2-" : "1-3-2-3-1-3-2-3-") : (three ? "3:....x-..x-.." : "....x-......x-..");
    s.comp(CComp, develop ? (three ? "3:xxxxxxxxxxxx" : "xxxxxxxxxxxxxxxx") : motion, Voicing::Open, 3, tutti ? 57 : 52, tutti ? 76 : 69, develop ? .52f + .2f * x : tutti ? .7f : .5f, 0, kind == 1 ? .95f : .6f);
    s.low(three ? (kind == 2 ? "3:1---........" : "3:1-..5-..1-..") : kind == 0 ? s.any({"1-..1-..5-..5-..", "1.1.1.1.1.1.5.5."}, 2) : "1-------5-------", 31, tutti ? .88f : .66f, .8f);
    // Statement, answer, statement, cadence: who has the tune changes every four bars.
    const int phrase = (s.bar / 4) % 4;
    Tune t{.cells = {"X---x-x-X---x---", "x-x-x-x-X-------", "X-----x-x-x-x-x-", "X-x-X-x-X---x---"}, .lo = 60, .hi = 86, .centre = 74, .v = tutti ? .9f : .72f, .gate = kind == 0 ? .8f : .97f, .leap = 3, .grace = 0, .salt = 1};
    if (kind == 2) t.cells = {"X---x---x-x-....", "x-x-x-x-X---....", "X-----x-x---....", "X---X---x-x-...."};
    if (l == 'a') { if (phrase % 2 == 0 || tutti) s.sing(CLead, t); else { t.v = .66f; t.centre = 72; s.sing(CArp, t); } }
    if (l == 'i') { t.v = .5f; t.centre = 67; s.sing(CArp, t); }
    if (full) { t.salt = 2; t.centre = 77; t.second = CCounter; t.under = -4; s.sing(CLead, t); }
    if (develop) {                                                          // the motif in pieces, passed around and pushed upwards
        t.salt = 1; t.bars = 2; t.v = .7f + .2f * x; t.centre = 67 + (s.bar / 4) * 3;
        s.sing(s.bar / 2 % 3 == 0 ? CLead : s.bar / 2 % 3 == 1 ? CArp : CComp2, t);
    }
    if (tutti || develop) s.bed(CPad, Voicing::Open, 4, 48, 72, tutti ? .6f : .4f + .2f * x, .3f);
    if (tutti && !develop) s.comp(CComp2, three ? "3:X-------X---" : "X-------X---X---", Voicing::Triad, 3, 50, 69, .72f);
    else if (l == 'a' && phrase == 3) s.bed(CComp2, Voicing::Triad, 2, 50, 67, .42f, .6f);
    if (full && (s.in4 == 0 || s.in4 == 3)) s.comp(CStab, three ? "3:X-..X-..X-.." : "X-..X-..X---....", Voicing::Triad, 4, 53, 76, .82f);
    if (tutti && (s.in4 == 0 || s.in4 == 3)) { s.put(CTimp, 0, 1, (float)registerAt(s.chord(0).root, 43), .82f); if (s.in4 == 3) for (float at = s.beats - 1; at < s.beats; at += .25f) s.put(CTimp, at, .24f, (float)registerAt(s.chord(0).fifth + s.chord(0).root, 43), .5f + .2f * (at - s.beats + 1)); }
    if (full && s.bar % 8 == 0) { s.hand(Crash, "7...............", .7f); s.hand(BassDrum, "7...............", .7f); }
    if (build) {                                                            // a pedal on the dominant and a long crescendo
        for (float at = 0; at < s.beats; at += .125f) s.put(CTimp, at, .14f, (float)registerAt(s.home() + 7, 43), .16f + .55f * (x + at / s.beats / (float)s.bars));
        s.bed(CComp2, Voicing::Triad, 3, 50, 69, .4f + .5f * x, 1);
        t.v = .6f + .35f * x; t.bars = 1; t.centre = 70 + 2 * s.bar; s.sing(CLead, t);
    }
    // Before the return everybody holds the breath for a moment.
    if (s.last && (l == 'b' || l == 's')) s.stop(s.beats - 1, {CTimp});
}

// ---------------------------------------------------------------- piano
void pianoBand(Style& s) {
    tempo(s, 60, 80, 126); feel(s, 0, 0, .34f, 0);
    s.metres = {{4, 3}, {3, 3}, {6, 1}};
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RComp, {{"piano", 1}}}, {RComp2, {{"piano", 1}}}, {RLead, {{"piano", 1}}}});
    s.reply.clear();
    charts(s, {"minor i bVI bIII bVII", "minor i v bVI iv", "major I iii vi IV", "harmonic i iv V7 i", "major I V/7 vi iii IV I/3 ii V7", "minor i i/7 bVI bVII", "harmonic i V7/7 i/b3 iih7 i/5 V7 i i", "dorian i9 IV i9 bVII",
               "major b: vi IV I V", "minor b: bVI bVII i v", "harmonic b: iv bVII7 bIII bVI iih7 V7 i i"});
    plan(s, {"i4 a16 b16 a8 c16 b16 a8 e4", "a16 b16 c8 a16 b16 e4", "i8 a16 b8 a8 c8 b16 a8 e4"});
    mix(s, .3f, 2.1f, 0, 0, .55f, .8f, .1f, 0);
    s.rubato = .35f;
}
void piano(Stage& s) {
    const char l = s.l;
    const bool three = s.beats < 3.5f || s.beats > 5;
    const Chord h = s.chord(0);
    if (l == 'e' && s.bar >= s.bars - 2) {
        if (s.bar == s.bars - 2) {
            int i = 0;
            for (int n : s.voices(CComp, h, Voicing::Open, 4, 50, 76)) s.put(CComp, 0, s.beats * 1.95f, (float)n, .52f, 26.f * (float)i++);
            s.put(CComp2, 0, s.beats * 1.95f, (float)registerAt(h.root, 33), .66f);
        }
        return;
    }
    const int hand = s.pick(5, 1);         // nocturne, still page, ostinato, waltz of chords, two voices
    const bool full = s.peak, mid = l == 'c';
    const float v = full ? .78f : mid ? .52f : .6f;
    // Left hand. The pedal holds, so every note is given its full length.
    const int low = registerAt(h.bass, 34);
    if (hand == 0) {
        s.put(CComp2, 0, s.beats, (float)low, v);
        s.line(CComp, three ? "3:. . 5, . 1 . 3 . 5 . 3 ." : full ? ". 5, 1 3 5 1' 5 3 . 5, 1 3 5 3 1 5," : ". . 5, . 1 . 3 . 5 . 3 . 1 . 5, .", 55, {.onChord = true, .v = v * .66f, .gate = 1.5f});
    } else if (hand == 1) {
        s.put(CComp2, 0, s.beats, (float)low, v * .9f);
        s.comp(CComp, three ? "3:....x-------" : "....x-------....|....x-------x---", Voicing::Open, 3, 52, 69, v * .7f, 0, 1.2f);
        if (full && !three) s.put(CComp2, 2, 2, (float)(low + h.fifth), v * .8f);
    } else if (hand == 2) {
        s.put(CComp2, 0, s.beats, (float)low, v); if (full) s.put(CComp2, 0, s.beats, (float)(low + 12), v * .7f);
        s.line(CComp, three ? "3:1 5 1' 5 3' 5 1' 5 1 5 1' 5" : s.any({"1 5 1' 5 3' 5 1' 5 1 5 1' 5 2' 5 1' 5", "1 3 5 1' 5 3 1 3 5 1' 5 3 1 3 5 3", "1' . 5 1' . 5 1' . 1' . 5 1' . 5 1' 2'"}, 2), 57, {.onChord = true, .v = v * .64f, .gate = 1.3f});
    } else if (hand == 3) {
        s.put(CComp2, 0, 1.4f, (float)low, v);
        s.comp(CComp, three ? "3:....x---x---" : "....x---....x---", Voicing::Open, 3, 50, 67, v * .66f, 0, .9f);
        if (!three) s.put(CComp2, 2, 1.4f, (float)(low + h.fifth), v * .8f);
    } else {
        // Two voices that answer each other, nothing else.
        s.sing(CComp2, {.cells = {"X---x---x---x---", "x---x-x-X-------", "X-------x---x-x-"}, .lo = 36, .hi = 57, .centre = 46, .v = v * .84f, .gate = 1.f, .leap = 2, .salt = 5});
        if (full) s.comp(CComp, "x---------------", Voicing::Open, 3, 52, 68, v * .6f, 0, 1);
    }
    if (l == 'i') return;
    // Right hand: space, then a line in octaves when it matters.
    Tune t{.cells = {"X-------x---x---", "..x-x-x-X-------", "x---X-----x-x---", "X---x-x-X-------"}, .lo = 62, .hi = 88, .centre = 73, .v = v * 1.12f, .gate = 1.1f, .leap = 3, .salt = 1};
    if (hand == 4) t.cells = {"x-x-x-x-X---x---", "X---x-x-x-x-X---", "..x-x-x-x-x-X---"};
    if (mid) { t.salt = 2; t.centre = 67; t.cells = {"X-----------x---", "x---X-----------", "X---------------"}; }
    if (full) { t.salt = 3; t.centre = 78; t.cells = {"X---x-x-X---x-x-", "x-x-X---x-x-X---", "X-----x-x-x-X---"}; }
    s.sing(CLead, t);
    if (full && s.turn) { const size_t n = s.o.notes.size(); for (size_t i = 0; i < n; ++i) if (s.o.notes[i].ch / 2 == CLead && s.o.notes[i].dur > .4f) { NoteOut q = s.o.notes[i]; q.key -= 12; q.vel *= .8f; s.o.notes.push_back(q); } }
    if (l == 'a' && s.in8 == 7) s.line(CLead, ". . . . . . . . 5' 3' 1' 5 3' 1' 5 3", 69, {.onChord = true, .v = v * .62f, .gate = 1.6f});
}

// ---------------------------------------------------------------- acoustic pop
void acousticpopBand(Style& s) {
    tempo(s, 88, 112, 128); feel(s, 0, .06f, .28f, 2);
    drumkit(s, {{"kit_rock", 2}, {"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_finger", 1}, {"bass_flat", 1}, {"bass_upright", 1}}},
             {RComp, {{"gtr_steel", 1}}},
             {RComp2, {{"piano", 2}, {"gtr_nylon", 1}, {"banjo", 1}}},
             {RArp, {{"gtr_steel", 2}, {"glock", 1}, {"banjo", 1}}},
             {RPad, {{"organ_soft", 1}, {"strings", 1}}},
             {RLead, {{"gtr_clean", 1}, {"voice_ooh", 2}, {"piano", 1}, {"harmonica", 1}, {"violin", 1}}}});
    reply(s, {{"voice_ooh", 1}});
    charts(s, {"major I V vi IV", "major I IV vi V", "major vi IV I V", "minor i bVI bIII bVII", "major I I/3 IV IV", "mixolydian I bVII IV I", "major b: IV I V vi", "major c: ii vi IV V"});
    plan(s, {"i4 a16 p4 b16 a8 p4 b16 c8 b16 o4", "i8 a8 b8 a8 b16 k8 b16 o4", "i4 a8 p4 b8 a8 p4 b8 c8 k4 b16 o4"});
    mix(s, .16f, 1.1f, .06f, 0, .66f, .8f, .4f, .08f);
}
void acousticpop(Stage& s) {
    if (closing(s, Voicing::Guitar)) return;
    const char l = s.l;
    const bool full = s.peak, lone = l == 'i' || (l == 'a' && s.turn == 0 && s.bar < 8), bare = l == 'k' || l == 'c';
    // Hands and feet before drums: a stomp, a clap, a shaker. The kit arrives with the refrain.
    if (full) {
        s.kit(Kick, s.any({"9...8...9...8...|9...8...9..68...", "9.....7.9.......|9.....7.9..7...."}, 1)); s.kit(Snare, "....8.......8...|....8.......8.4."); s.kit(Clap, "....7.......7...", .8f);
        s.hand(Tamb, "5.7.5.7.5.7.5.7.", .8f); s.kit(Hat, "6.4.6.4.6.4.6.4.", .6f);
        if (s.bar == 0) s.hit(Crash, 0, .6f);
        if (s.last) { clear(s, CSnare, 2); tumble(s, 2, {Floor, Floor, Low, Low, Snare, Snare}, .74f); }
    } else if (!lone) {
        s.hand(CajonB, "9.....7.8.......|9.....7.8..7....", .95f); s.hand(CajonS, "....8..4....8...|....8..4....8..5", .95f); s.hand(Shaker, "6354635463546354", .8f);
    } else if (l == 'a' && s.bar >= 4) s.hand(CajonB, "8.......7.......", .8f);
    if (!lone && l != 'c') s.low(full ? s.any({"1--1..1-1--1..a-", "1.1.1.1.1.1.1.a."}, 2) : "1-----1-1-----a-", 30, .84f, .88f);
    // One guitar strums the whole song. It chokes, opens up and drops to two strings.
    const char* strum = lone || bare ? s.any({"r-2-4-3-r-2-4-3-", "r-3-2-4-f-3-2-4-", "r---x-u-..u-x-u-"}, 3) : full ? s.any({"D.dUmudUmUdUmudU", "D-d-m-dU-Ud-m-dU", "D.D.m.dU.UD.m.dU"}, 4) : s.any({"D...m.u..uD.m.u.", "D..um..u.uD.m.u.", "D.d.m.u.D.d.m.uu"}, 4);
    s.comp(CComp, strum, Voicing::Guitar, 6, 40, 74, full ? .72f : .8f, 9);
    if (full || l == 'p') s.comp(CComp2, full ? "X---X---X---X---" : "X-------X-------", Voicing::Triad, 3, 55, 76, .54f, 3);
    if (l == 'p' || bare) s.bed(CPad, Voicing::Open, 3, 55, 76, .4f, .5f);
    if (l == 'i' || (l == 'a' && s.in4 == 3 && !lone)) s.line(CArp, s.pick(2, 6) ? s.riff({"x.x.x.x.x.x.x.x.", "x.xx.x.x..x.x...", "x...x.x.x.x....."}, "3 5 6 1' 2' 3'", 5) : s.any({"1' . 5 . 3 . 5 . 1' . 2' . 3' . 2' .", "5 . 1' 2' . 1' . 5 . . 3 . 5 . . ."}, 5), 67, {.onChord = true, .v = .66f, .gate = .95f});
    Tune t{.cells = {"x.x.x-X-....x.x.", "..x.x.x.X---..x.", "x.x.xxX-..x.x-..", "..x.x-x-x.X-...."}, .lo = 57, .hi = 78, .centre = 65, .v = .78f, .gate = .85f, .five = true, .grace = .35f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (l == 'p') { t.salt = 4; t.centre = 68; s.sing(CLead, t); }
    if (full) { t.salt = 2; t.centre = 72; t.v = .88f; t.under = -2; t.second = CCounter; t.cells = {"X---x.x.X---x.x.", "x.x.X---x.x.X---", "X-x-x.x-X-..x.x."}; s.sing(CLead, t); }
    if (l == 'c') { t.salt = 3; t.gate = 1; t.cells = {"X-------x---x---", "x---X-------x-x-"}; s.sing(CLead, t); }
    if (l == 'p' && s.last) s.stop(3, {CLead});
}

// ---------------------------------------------------------------- bedroom pop
void bedroompopBand(Style& s) {
    tempo(s, 82, 100, 122); feel(s, 0, .12f, .3f, 6);
    drumkit(s, {{"lofi", 2}, {"808", 2}, {"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_flat", 2}, {"bass_moog", 1}}},
             {RComp, {{"gtr_echo", 2}, {"gtr_clean", 2}}},
             {RComp2, {{"rhodes_dark", 1}, {"organ_soft", 1}, {"wurli", 1}}},
             {RArp, {{"gtr_clean", 2}, {"arp_square", 1}}},
             {RPad, {{"pad_warm", 1}, {"strings_synth", 1}}},
             {RLead, {{"lead_soft", 2}, {"gtr_echo", 1}, {"lead_square", 1}, {"voice_ooh", 1}}}});
    reply(s, {{"voice_ooh", 1}});
    charts(s, {"major Imaj7 IVmaj7 Imaj7 IVmaj7", "major I iii7 IV iv", "major ii7 V7 I vi", "mixolydian I bVII IV I", "major vi7 iii7 IV I", "dorian i7 IV i7 IV", "major I II7 IV I", "major b: IV iv I I"});
    plan(s, {"i8 a16 b16 a8 b16 s8 b8 o8", "i4 a8 b8 a16 b16 k8 b16 o8", "i8 a16 b8 k4 a8 b16 s16 o4"});
    mix(s, .22f, 1.3f, .2f, .1f, .38f, .7f, .45f, .25f);
    s.vinyl = .3f; s.tape = .4f; s.old = .2f;
}
void bedroompop(Stage& s) {
    if (closing(s, Voicing::Guitar, 0)) return;
    const char l = s.l;
    const bool full = s.peak || l == 's', bare = l == 'k' || (l == 'i' && s.bar < s.bars / 2);
    // A preset beat left running, a little too quiet in the hats and too loud in the snare.
    if (!bare) {
        s.kit(Kick, s.any({"9.....7.9.......|9.....7.9..6....", "9...6...9.6.....|9...6...9.6...5.", "9..6......9.....|9..6......9..6.."}, 1)); s.kit(Snare, "....9.......9...", .95f);
        s.kit(Hat, full ? "6.5.6.5.6.5.6.5." : "6...6...6...6...", .75f); if (full) s.hand(Shaker, "..5...5...5...5.", .8f);
        if (s.in8 == 7) { clear(s, CSnare, 3); s.kit(Snare, "............7.77"); }
    }
    if (!bare) s.low(s.any({"1--1..1-5---h-a-|1--1..1-3---5-a-", "1-1-1-1-1-1-3-5-|1-1-1-1-5-5-a-a-", "1-----1-8--5..a-|1-----1-5--3..a-"}, 2), 31, .92f, .8f);
    // Chorused guitar in two layers, picked and strummed, each of them slightly late.
    s.comp(CComp, bare ? "r-2-3-4-3-2-3-4-" : s.any({"D-..d-u-D-..d-u-", "D--u-ud-D--u-u..", "..D-..u-..D-..u-"}, 3), Voicing::Guitar, 5, 48, 76, bare ? .8f : .68f, 14);
    if (s.peak) s.comp(CComp2, "X-------x---x---", Voicing::Open, 4, 52, 72, .46f, 5);
    if (l == 'i' || full || (l == 'a' && s.in4 >= 2)) s.line(CArp, s.each({"5 . . 3 . . 2 . 1 . . 2 . 3 . .|5 . . 3 . . 6 . 5 . . 3 . . . .", "1' . 7 . 5 . . . 3 . 5 . . . . .|1' . 7 . 5 . . . 6 . 5 . 3 . . .", ". . 1' 2' 3' . 2' . 1' . . 5 . . . .|. . 1' 2' 3' . 5' . 3' . 2' . 1' . . ."}, 4), 65, {.v = .7f, .gate = .95f, .ms = 10});
    if (full || l == 'k') s.bed(CPad, Voicing::Open, 3, 53, 74, .42f, .3f);
    Tune t{.cells = {"x.x.x.x-X-......", "..x.x.x-x.X-....", "x-X-....x.x.x-..", "....x.x.x-X---.."}, .lo = 55, .hi = 76, .centre = 64, .v = .72f, .gate = .9f, .five = true, .grace = .6f, .salt = 1};
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (s.peak) { t.salt = 2; t.centre = 69; t.v = .8f; t.second = CCounter; t.under = -2; s.sing(CLead, t); }
    if (l == 's') { t.salt = 3; t.five = false; t.leap = 3; t.centre = 71; t.cells = {"X-----x-x-x-X---", "x-x-X-------x-x-", "..x-x-X---x-x-.."}; s.sing(CLead, t); }
}

// ---------------------------------------------------------------- polka
void polkaBand(Style& s) {
    tempo(s, 108, 120, 132); feel(s, 0, 0, .2f, 0);
    drumkit(s, {{"kit_rock", 1}, {"kit_jazz", 1}});
    cast(s, {{RBass, {{"tuba", 4}, {"bass_upright", 1}}},
             {RComp, {{"accordion", 2}, {"banjo", 1}, {"gtr_steel", 1}}},
             {RComp2, {{"charchetas", 1}, {"banjo", 1}}},
             {RArp, {{"clarinet", 2}, {"flute", 1}}},
             {RLead, {{"accordion", 3}, {"clarinet", 3}, {"trumpet", 2}}},
             {RStab, {{"trombone", 1}, {"brass_stab", 1}}}});
    reply(s, {{"clarinet", 1}, {"trumpet", 1}});
    charts(s, {"major I I V7 V7 V7 V7 I I", "major I IV V7 I", "major I I IV I V7 V7 I I", "major I V7 V7 I", "harmonic i V7 V7 i", "major b: IV I V7 I", "major b: V7 I V7 I", "major s: IV IV I I V7 V7 I I"});
    plan(s, {"i4 a16 b16 a8 s16 b16 a8 e2", "i4 a8 b8 a8 b8 s16 b8 a8 b8 e2", "i4 a16 b8 s16 a8 b16 e2"});
    mix(s, .16f, .9f, 0, 0, .72f, .8f, .35f, .06f);
}
void polka(Stage& s) {
    if (closing(s, Voicing::Triad)) return;
    const char l = s.l;
    const bool trio = l == 's', full = s.peak;
    // Oom-pah twice a bar, snare on every pah, a press roll into the next strain.
    s.kit(Kick, "9...8...9...8...", .95f);
    s.kit(Snare, full ? "..7...7...7...76|..7...7...7.7.76" : "..7...7...7...7.", .85f);
    s.kit(Hat, trio ? "5...5...5...5..." : "4.7.4.7.4.7.4.7.", .75f);
    if (full && s.bar % 8 == 0) s.hit(Crash, 0, .7f);
    if (s.last || s.in8 == 7) { clear(s, CSnare, 2); s.kit(Snare, "........7.557.8."); }
    s.low(s.in4 == 3 ? "1...5...1.2.3.a." : s.any({"1...5...1...5...", "1...v...1...v..."}, 1), 36, .95f, .55f);
    s.comp(CComp, "..T...T...T...T.|..T...T...T..tT.", Voicing::Triad, 3, 57, 74, .74f);
    if (!trio) s.comp(CComp2, "..T...T...T...T.", Voicing::Triad, 3, 53, 70, .6f);
    // The tune runs in sixteenths, the trio sings in long notes with a run in the gaps.
    Tune t{.cells = {"xxx.x.x.xxx.x.x.", "x.xxx.x.X.x.x...", "xxxxx.x.xxx.X...", "x.x.xxx.x.xxX..."}, .lo = 62, .hi = 86, .centre = 74, .v = .86f, .gate = .68f, .leap = 3, .grace = .15f, .salt = 1};
    if (l == 'i') { s.line(CLead, s.pick(4, 6) == 0 ? s.riff({"x.x.xxx.x.xxx...", "xxx.x.x.xxx.x...", "x.xxx.x.xxxxx..."}, "5, 1 2 3 5 6 1' 2' 3'", 6) : s.any({"5 . 5 . 6 5 #4 5 1' . 7 . 1' . . .|2' . 2' . 3' 2' #1' 2' 5' . . . 5 . . .", "1' . 5 . 3 . 5 . 1' 2' 3' 2' 1' . 5 .|2' . 7 . 5 . 7 . 1' . 3' . 1' . . .", "3' 3' 3' . 2' . 1' . 5 . 6 7 1' . . .|4' 4' 4' . 3' . 2' . 5 . 6 7 1' . . ."}, 5), 67, {.v = .88f, .gate = .7f}); return; }
    if (l == 'a') { s.sing(CLead, t); if (s.turn) s.line(CArp, ". . . . 5' . 3' . . . . . 5' 4' 3' 2'", 67, {.onChord = true, .v = .6f, .gate = .6f}); }
    if (full) { t.salt = 2; t.centre = 76; t.v = .92f; t.under = -2; t.second = CCounter; s.sing(CLead, t); if (s.in4 == 3) s.comp(CStab, "T...T...T.T.T...", Voicing::Triad, 3, 48, 67, .8f); }
    if (trio) { t.salt = 3; t.gate = .92f; t.centre = 71; t.v = .8f; t.cells = {"X---x---X---x-x-", "x-x-X---x---X---", "X-----x-X-------"}; t.under = -2; t.second = CCounter; s.sing(CLead, t); if (s.in2()) s.line(CArp, ". . . . . . . . 5 6 5 #4 5 1' 3' 5'", 72, {.onChord = true, .v = .66f, .gate = .7f}); }
}

// ---------------------------------------------------------------- fado
void fadoBand(Style& s) {
    tempo(s, 68, 84, 112); feel(s, 0, 0, .36f, 0);
    drumkit(s, {{"kit_brush", 1}}, false);
    cast(s, {{RBass, {{"gtr_low7", 2}, {"bass_flat", 1}}},
             {RComp, {{"gtr_nylon", 1}}},
             {RArp, {{"guitarra_pt", 1}}},
             {RLead, {{"guitarra_pt", 3}, {"cello", 1}, {"violin", 1}, {"clarinet", 1}}}});
    s.reply.clear();
    charts(s, {"harmonic i i V7 V7 V7 V7 i i", "harmonic i V7 i V7", "harmonic i iv V7 i", "minor i bVII bVI V7", "major I V7 V7 I", "harmonic b: iv i V7 i", "major b: I I7 IV iv I V7 I I", "harmonic b: bIII bVII V7 i"});
    plan(s, {"i8 a16 b8 s8 a16 b16 s8 b8 e4", "i4 a16 b16 s8 a8 b16 e4", "i8 a8 b8 s8 a16 b16 e4"});
    mix(s, .3f, 1.6f, 0, 0, .62f, .7f, .15f, 0);
    s.rubato = .32f;
}
void fado(Stage& s) {
    if (closing(s, Voicing::Guitar, 0)) return;
    const char l = s.l;
    const bool full = s.peak, solo = l == 's' || l == 'i';
    const int kind = s.pick(3, 1);          // corrido, menor, a slow march
    // The viola: bass with the thumb, dry chords after it, a run where the phrase ends.
    s.low(kind == 1 ? "1-------5-------" : s.any({"1---5---1---5---|1---5---1-2-3-a-", "1---..1-5---..a-"}, 2), 36, .76f, .9f);
    s.comp(CComp, kind == 0 ? "..T...T...T...T." : kind == 1 ? s.any({"..2-3-4-..2-3-4-", "....x-u-....x-u-"}, 3) : "....T.t.....T.t.", Voicing::Guitar, 5, 50, 72, full ? .7f : .6f, 7);
    // The Portuguese guitar: a tremolo, a sigh, then a cascade down the scale.
    const char* cascade = s.each({"5' 4' 3' 2' 1' 7 6 5 #4 5 6 5 4 3 2 1", ". . 5 6 7 1' 2' 3' 5' . 4' 3' 2' 1' 7 1'", "3' . 2' 1' 2' . 1' 7 1' . 7 6 5 4 3 2", ". 1' 3' 5' 4' . 3' 2' . 7 2' 4' 3' . 1' ."}, 4);
    Tune t{.cells = {"X-----x-x-x-X---", "x-x-X-------x-x-", "X---x-x-X-------", "..x-x-x-X---x---"}, .lo = 62, .hi = 86, .centre = 72, .v = .84f, .gate = .98f, .leap = 3, .grace = .7f, .salt = 1};
    if (solo) {
        if (s.in4 == 3) s.line(CLead, cascade, 69, {.v = .8f, .gate = .9f});
        else { t.salt = 3; t.centre = 75; t.cells = {"X---xxx-X---x-x-", "xxx.X---x-xxX---", "X-----xxxxx-X---"}; s.sing(CLead, t); }
        return;
    }
    if (l == 'a' && s.in4 < 3) s.sing(CLead, t);
    if (full) { t.salt = 2; t.centre = 75; t.v = .92f; s.sing(CLead, t); }
    // It never plays along with the singer: it answers.
    if (l == 'a' && s.in4 == 3) s.line(CArp, cascade, 69, {.v = .74f, .gate = .9f});
    else if (full && s.in2()) s.line(CArp, ". . . . . . . . . . 5 1' 3' 5' 3' 1'", 69, {.onChord = true, .v = .6f, .gate = .9f});
    else if (kind == 1) s.line(CArp, ". . . . . . 3' . . . 1' . . . 5 .", 67, {.onChord = true, .v = .5f, .gate = .95f});
    if (s.last && full) s.stop(3, {CLead});
}

#define SCENES_ROOM \
    {"jazzballad", jazzballadBand, jazzballad}, {"classicalguitar", classicalguitarBand, classicalguitar}, {"film", filmBand, film}, {"minimal", minimalBand, minimal}, \
    {"orchestra", orchestraBand, orchestra}, {"piano", pianoBand, piano}, {"acousticpop", acousticpopBand, acousticpop}, {"bedroompop", bedroompopBand, bedroompop}, \
    {"polka", polkaBand, polka}, {"fado", fadoBand, fado},
