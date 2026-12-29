// Loud rooms: amplifiers, cymbals that never stop, and riffs on the lowest string.

// A riff for the low string: m the root under the palm, x the same string open, X a note of its own with the fifth on top.
// Every piece picks other notes; the answer keeps the first half of the call.
std::string chug(const Stage& s, std::initializer_list<const char*> cells, std::string_view notes, int salt, int bars = 2) {
    Rng r(combine(s.seed, 6500 + (uint64_t)salt));
    const std::string_view cell = cells.begin()[r.i((int)cells.size())];
    std::vector<std::string_view> set;
    for (size_t i = 0; i < notes.size();) {
        const size_t e = std::min(notes.find(' ', i), notes.size());
        if (e > i) set.push_back(notes.substr(i, e - i));
        i = e + 1;
    }
    const int n = (int)set.size(), own = (int)std::count(cell.begin(), cell.end(), 'X');
    std::vector<int> call;
    std::string text;
    for (int b = 0; b < bars; ++b) {
        int at = r.i(n), k = 0;
        if (b) text += '|';
        for (size_t i = 0; i < cell.size(); ++i) {
            if (i) text += ' ';
            const char c = cell[i];
            if (c == '.' || c == '-') text += c;
            else if (c == 'm') text += "1m";
            else if (c == 'x') text += "1";
            else {
                at = b % 2 && k < (own + 1) / 2 ? call[(size_t)k] : n > 1 ? (at + 1 + r.i(n - 1)) % n : 0;
                if (b % 2 == 0) { if (k < (int)call.size()) call[(size_t)k] = at; else call.push_back(at); }
                text += set[(size_t)at];
                text += '!';
                ++k;
            }
        }
    }
    return text;
}
// Both hands on the kit: x hits kick and cymbal, o the snare between them.
void blast(Stage& s, bool cymbal, float v = .9f) {
    s.kit(Kick, "8.8.8.8.8.8.8.8.", v); s.kit(Snare, ".7.7.7.7.7.7.7.7", v);
    s.kit(cymbal ? Crash : Hat, "8.6.7.6.8.6.7.6.", v);
}
// A solo in runs of sixteenths that ends its phrases on long bent notes.
Tune shred(int salt, int centre, float v = .92f) {
    return {.cells = {"xxxxxxxxX---xxxx", "X---xxxxxxxxX---", "xx.xxx.xxx.xX---", "xxxxxx-xxxxxX-x-", "X-----xxxxxxxxxx"}, .lo = 60, .hi = 88, .centre = centre, .v = v, .gate = .96f, .leap = 2, .grace = .7f, .salt = salt};
}

// ---------------------------------------------------------------- metalcore
void metalcoreBand(Style& s) {
    tempo(s, 146, 162, 180); feel(s, 0, 0, .07f, 0);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_grit", 1}}}, {RComp, {{"gtr_wall", 1}}}, {RComp2, {{"gtr_wall", 1}}}, {RArp, {{"gtr_echo", 1}}},
             {RPad, {{"strings_synth", 2}, {"choir", 1}}}, {RLead, {{"gtr_lead", 1}}}});
    reply(s, {{"gtr_lead", 1}});
    charts(s, {"minor i i bVI bVII", "phrygian i i bII i", "harmonic i i bVI V", "minor i bIII bVI v", "minor b: bVI bVII i bIII", "minor b: i bVI bIII bVII", "minor b: iv bVI i bVII", "phrygian k: i i i bII", "minor i: i bVI iv bVII"});
    plan(s, {"u4 a8 p4 b16 k8 a8 p4 b16 c8 k16 b16 o4", "k4 a8 b16 k8 a8 b16 c8 k16 b16 o4", "u8 p4 b16 a16 b8 s8 c8 k16 b16 o4"});
    mix(s, .16f, 1.1f, .04f, .06f, .7f, 1.f, .95f, .85f);
    s.crash = .9f;
}
void metalcore(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool hook = s.peak, brk = l == 'k', verse = l == 'a' || l == 'u' || l == 'o', soft = l == 'c' || l == 'i';
    if (soft) {                                                             // one clean guitar in a wet room before the wall comes back
        s.line(CArp, s.any({"1 5 1' 5 3' 5 1' 5 2' 5 1' 5 3 5 1' 5", "1 . 5 3' . 5 1' . 2' . 5 1' . 5 3 .", "1' 5 3 5 1' 5 4 5 1' 5 5' 5 3' 5 1' 5"}, 1), 57, {.onChord = true, .v = .7f, .gate = 1.4f});
        s.bed(CPad, Voicing::Open, 4, 50, 76, .62f, .5f);
        s.kit(Hat, "6...6...6...6...", .7f); s.low("1---------------", 28, .72f);
        if (s.bar >= s.bars / 2) { s.kit(Floor, "8.6.8.6.8.6.8.68", .5f + .4f * s.x()); s.sing(CLead, {.cells = {"X-----x-X-------", "x---X-------x---"}, .lo = 62, .hi = 84, .centre = 71, .v = .7f, .gate = 1.f, .leap = 2, .grace = .6f, .salt = 3}); }
        if (s.last) { clear(s, CSnare, 2); s.kit(Snare, "7.7.7.7.88889999"); s.stop(3.75f); }
        return;
    }
    const std::string riff = chug(s, {"mm.mmXmm.mmXm.X-", "XmmXmmXmmXmmX-X-", "mmmmX-mmmmX-XmXm", "m.mmX-X-m.mmX-mm", "XmmmXmmmXmmXmmX-"}, "b2 3 5, 7, 6, b2 4", l == 'a' ? 1 + s.turn % 2 : 1, 4);
    if (verse) {
        const bool fast = s.bar >= s.bars / 2 || l == 'u';
        s.kit(Kick, fast ? "7777777777777777" : s.any({"9.99..99.99.99..", "9..99.9..9.99.9.", "99.9..99.9.9..99"}, 2)); s.kit(Snare, fast ? "....9.......9..." : "........9.......");
        s.kit(fast ? Ride : Hat, fast ? "8.6.8.6.8.6.8.6." : "9...8...9...8...", .95f); if (s.in4 == 0) s.hit(Crash, 0, .9f);
        s.line(CComp, riff, 35, {.v = .95f, .gate = .96f, .stack = 1}); s.line(CBass, riff, 30, {.v = .9f, .gate = .9f});
        if (s.bar >= 8) s.line(CLead, chug(s, {"XXXXXXXXXXXXXXXX", "X.XXX.XXX.XXX.XX"}, "1' 5 3' 1' 2' 5 7", 7, 2), 59, {.v = .72f, .gate = .8f});
    }
    if (hook) {                                                             // the chords ring, both feet run, the guitars sing in thirds
        s.kit(Kick, s.turn % 2 ? "8888888888888888" : "9.8.9.8.9.8.9.88", .9f); s.kit(Snare, s.bar % 8 < 4 ? "........9......." : "....9.......9..."); s.kit(Crash, "9...8...9...8...", .95f);
        s.comp(CComp, s.each({"X-------X-------", "X-----X---X-----", "X-------X---X---"}, 4), Voicing::Power, 3, 33, 57, .95f, 2); s.comp(CComp2, "X-------X-----X-", Voicing::Power, 3, 45, 66, .8f, 2);
        s.low("1.1.1.1.1.1.1.1.", 28, .94f, .95f); s.bed(CPad, Voicing::Open, 4, 55, 79, .6f, .2f);
        s.sing(CLead, {.cells = {"X---x---X-----x-", "x-X---x-X-------", "X-----x-X---x---", "X-x-X---x---X---"}, .lo = 64, .hi = 86, .centre = 74, .v = .95f, .gate = 1.f, .leap = 3, .under = -2, .second = CCounter, .grace = .6f, .salt = 1});
    }
    if (brk) {                                                              // half time: kick and guitar are one instrument, and the holes are part of it
        const char* hits = s.any({"9.9..9..9.....99", "9..9..9...9.9...", "99.9....9..99...", "9.....99.9....9."}, 5);
        std::string low;
        for (const char* k = hits; *k; ++k) { if (k != hits) low += ' '; low += *k != '.' ? (s.in4 == 3 && k - hits > 9 ? "b2" : "1") : (k > hits && k[-1] != '.' ? "-" : "."); }
        s.kit(Kick, hits); s.kit(Snare, "........9......."); s.kit(Splash, "9...9...9...9...", .95f);
        s.line(CComp, low, 33, {.v = 1.f, .gate = .5f, .own = false, .stack = 1}); s.line(CBass, low, 28, {.v = 1.f, .gate = .6f, .own = false});
        if (s.bar >= s.bars / 2) s.line(CComp2, s.any({"b5 - - - . . . . 1' - - - . . . .", "1' - . . b2' - . . 1' - . . 7 - . .", ". . . . b2' - - - . . . . 1' - - -"}, 6), 57, {.v = .8f, .gate = .9f});
        if (s.last) s.stop(2, {CSnare});
    }
    if (l == 'p') { s.kit(Kick, "8.8.8.8.8.8.8.8."); s.kit(Snare, s.last ? "8.8.8.8.99999999" : "8...8...8...8.8.", .7f + .3f * s.x()); s.kit(Crash, "8.......8......."); s.comp(CComp, "xxxxxxxxxxxxxxxx", Voicing::Power, 2, 38, 60, .82f, 0, 1.f); s.low("1.1.1.1.1.1.1.1.", 28); s.bed(CPad, Voicing::Open, 3, 55, 79, .6f, .9f); }
    if (l == 's') { s.kit(Kick, "8888888888888888", .9f); s.kit(Snare, "....9.......9..."); s.kit(Ride, "8.6.8.6.8.6.8.6."); s.line(CComp, riff, 35, {.v = .9f, .stack = 1}); s.line(CBass, riff, 30, {.v = .9f}); s.sing(CLead, shred(4, 74)); }
    if (s.last && (verse || hook)) { clear(s, CSnare, 2); clear(s, CKick, 2); tumble(s, 2, {Snare, High, Low, Floor}, .95f); }
}

// ---------------------------------------------------------------- nu metal
void numetalBand(Style& s) {
    tempo(s, 92, 100, 112); feel(s, 0, .04f, .14f, 3);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_grit", 1}}}, {RComp, {{"gtr_wall", 1}, {"gtr_sludge", 1}}}, {RComp2, {{"gtr_echo", 2}, {"gtr_clean", 1}}}, {RArp, {{"gtr_echo", 1}}},
             {RPad, {{"pad_dark", 1}, {"strings_synth", 1}}}, {RLead, {{"gtr_lead", 2}, {"gtr_valve", 1}}}, {RStab, {{"synth_stab", 1}}}});
    reply(s, {{"gtr_echo", 1}});
    charts(s, {"phrygian i i i bII", "minor i i bVI v", "harmonic i i bVI bVII", "phrygian i i bIII bII", "minor b: bVI bVII i i", "minor b: i bVI bIII bVII", "phrygian b: i bVI bII bIII"});
    plan(s, {"i4 a8 b16 d4 a16 b16 k8 c8 b16 o4", "d8 a8 p4 b16 a16 p4 b16 k16 b8 o4", "d4 a8 b16 d4 a8 b16 c8 k8 b16 o4"});
    mix(s, .14f, 1.f, .10f, .08f, .66f, .95f, .92f, .75f);
    s.crash = .8f;
}
void numetal(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool loud = s.peak || l == 'i' || l == 'o', verse = l == 'a', brk = l == 'k';
    // The riff leans on hip-hop: it stops, drags and jumps an octave on the low string.
    const std::string riff = chug(s, {"x--x..x-X-..x.X-", "x-.xx-.X-.x-X-..", "x-x...x-x.X-..X-", "x..x..X---x.x.X-", "xx..x-X-..xxX-.."}, "b2 3 b2' 7, 4 b2", 1, 4);
    const char* kick = s.any({"9..9..8...9.8...", "9..99......9..8.", "9.9...9..9....9.", "9..9..9...8.9..."}, 2);
    if (loud) {
        s.kit(Kick, kick); s.kit(Snare, "....9.......9..."); s.kit(l == 'b' ? Crash : Open, "9...8...9...8...", .9f);
        if (l == 'b') {
            s.comp(CComp, s.any({"X-----X---X-X---", "X-------X-X-X---", "X--X--X---X-----"}, 3), Voicing::Power, 3, 33, 56, 1.f, 3); s.low("1.1.1.1.1.1.1.1.", 28, .95f, .95f); s.bed(CPad, Voicing::Open, 3, 52, 74, .5f, .2f);
            s.sing(CLead, {.cells = {"X---x-x-X-------", "X-----x---X-----", "x-x-X---x-X-----"}, .lo = 60, .hi = 82, .centre = 70, .v = .92f, .gate = 1.f, .leap = 2, .grace = .8f, .salt = 1});
        } else { s.line(CComp, riff, 33, {.v = 1.f, .gate = .8f, .stack = 1}); s.line(CBass, riff, 29, {.v = .95f, .gate = .8f}); if (s.in4 == 3) s.line(CComp2, ". . . . . . . . 1' - b2' - 5 - - -", 69, {.v = .7f, .gate = 1.f}); }
    }
    if (verse) {                                                            // bass and drums alone, two high notes that do not belong
        s.kit(Kick, s.each({"9.....9..9......", "9..9....9.9.....", "9.....99..9....."}, 4)); s.kit(Snare, "....9..3.3..9..."); s.kit(Hat, s.bar % 8 < 4 ? "8.6.8.6.8.6.8.6." : "8.668.668.668.66", .85f);
        s.low(s.any({"1..1..8.x.1...h.", "1.x1..1.x.8.1.x.", "1.8.x.1..1.x8.b."}, 5), 29, .95f, .7f);
        s.line(CComp2, s.any({"b6 - . . 5 - . . b6 - . . 5 - . .", "1' . b2' . 1' . . . 7 . 1' . . . . .", "5 - - - b6 - - - 5 - - - 3 - - -", ". . 1' b2' . . 1' . . . b5 - - - . ."}, 6), 69, {.v = .72f, .gate = 1.5f});
        if (s.bar >= s.bars / 2) s.line(CArp, s.any({". . 1' . . . . . . . 1' . 7 . . .", "1' . . . . . 3' . . . . . 2' . . ."}, 7), 62, {.onChord = true, .v = .6f, .gate = .6f});
        if (s.in4 == 3) s.kit(Snare, "............9.77", .8f);
    }
    if (l == 'p' || l == 'c') { s.kit(Kick, "9.......9......."); s.kit(Rim, "........8......."); s.kit(Hat, "7...7...7...7..."); s.line(CComp2, "1 5 1' 5 b6 5 1' 5 1 5 1' 5 b2' 5 1' 5", 57, {.v = .7f, .gate = 1.6f}); s.bed(CPad, Voicing::Open, 3, 48, 65, .7f, .8f); s.low("1-------1-------", 28, .8f);
        s.sing(CLead, {.cells = {"..x-x-x-X-------", "x-X-----..x-x---"}, .lo = 57, .hi = 78, .centre = 65, .v = .66f, .gate = 1.f, .leap = 2, .grace = .5f, .salt = 2}); if (s.last) { s.kit(Snare, "........8.8.9999"); s.comp(CComp, "............xxxx", Voicing::Power, 2, 36, 57, .9f); } }
    if (brk) {                                                              // everybody jumps
        const bool full = s.bar >= s.bars / 2;
        s.kit(Kick, full ? "9..9..9...9.9..." : "9.......9......."); s.kit(Snare, full ? "....9.......9..." : "................"); s.kit(Crash, full ? "9...9...9...9..." : "9...............");
        s.line(CComp, full ? riff : "1 - - - - - - - . . . . 1m 1m b2 -", 33, {.v = 1.f, .gate = .9f, .stack = 1}); s.line(CBass, full ? riff : "1 - - - - - - - . . . . 1 1 b2 -", 29, {.v = 1.f});
        if (!full) s.hand(Floor, "................"); if (s.bar + 1 == s.bars / 2) { s.kit(Snare, "9.9.9.9.99999999"); s.stop(3.5f); }
    }
    if (s.last && loud) { clear(s, CSnare, 3); tumble(s, 3, {Snare, Low, Floor}, .95f); }
}

// ---------------------------------------------------------------- alternative metal
void altmetalBand(Style& s) {
    tempo(s, 78, 96, 134); feel(s, 0, 0, .12f, 2);
    s.metres = {{4, 3}, {3, 2}, {6, 1}};
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_grit", 2}, {"bass_pick", 1}}}, {RComp, {{"gtr_wall", 1}}}, {RComp2, {{"gtr_echo", 2}, {"gtr_clean", 1}}}, {RArp, {{"gtr_echo", 1}}},
             {RPad, {{"pad_dark", 1}, {"strings_synth", 1}}}, {RLead, {{"gtr_valve", 1}, {"gtr_lead", 2}}}});
    reply(s, {{"gtr_echo", 1}});
    charts(s, {"dorian i i bVII IV", "phrygian i i bII i", "minor i bIII iv bVI", "minor i i v bVI", "minor b: bVI bVII i v", "minor b: i bIII bVI iv", "dorian b: i IV bVII i"});
    plan(s, {"k4 a8 b16 a8 b16 c16 k8 b16 o8", "i4 a8 b8 a16 b16 k16 c8 b24 o4", "k8 a8 p4 b16 a8 p4 b16 s16 b16 o4"});
    mix(s, .22f, 1.6f, .14f, .05f, .6f, .9f, .85f, .7f);
    s.crash = .8f;
}
void altmetal(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool three = s.beats < 3.5f || s.beats > 5, loud = s.peak || l == 'k' || l == 's' || l == 'i' || l == 'e', soft = l == 'a' || l == 'c' || l == 'o';
    const auto kit = [&](int key, const char* four, const char* six, float gain = 1) { s.kit(key, three ? six : four, gain); };
    const std::string riff = three ? chug(s, {"3:x-Xmx-Xmx-X-", "3:xmmXmmxmX-X-", "3:X-mmX-mmXmm."}, "3 4 b2 7, 5", 1, 4) : chug(s, {"x-mXmmx-mXmmX-X-", "xmmXmmxmmXmmX-m-", "x-X-mmX-x-X-mmmm", "X--mX--mX-mmX-X-"}, "3 4 b2 7, 5 b5", 1, 4);
    // The groove is in the toms and in the third stroke, not in the cymbals.
    if (loud) {
        kit(Kick, "9..9..9...99..9.|9..9..9.9..9..9.", "3:9..9..9.99..|3:9..9..99.9.9"); kit(Snare, "........9.......", s.beats > 5 ? "3:............|3:9..........." : "3:....9......."); kit(l == 'k' ? Splash : Crash, "9...8...9...8...", "3:9...8...8...", .92f);
        if (l == 'b') { s.comp(CComp, three ? "3:X-----X-X---" : s.any({"X-----X-----X---", "X---------X-X---", "X-------X-----X-"}, 2), Voicing::Power, 3, 34, 57, .98f, 4); s.low(three ? "3:1---1---1---" : "1-----1-----1-a-", 28, .95f); s.comp(CComp2, three ? "3:X-----------" : "X-------X-------", Voicing::Open, 4, 52, 74, .6f, 9); s.bed(CPad, Voicing::Open, 3, 55, 76, .45f, .3f); }
        else { s.line(CComp, riff, 34, {.v = .98f, .gate = .92f, .stack = 1}); s.line(CBass, riff, 29, {.v = .95f, .gate = .9f}); }
        if (s.in4 == 3) { clear(s, CSnare, s.beats - 1); tumble(s, s.beats - 1, {High, Low, Floor}, .95f); }
    }
    if (soft) {
        kit(Kick, "9.....8...9.....", "3:9.....8....."); kit(Rim, "........8.......", "3:....8......."); kit(s.bar % 8 < 4 ? Hat : Ride, "7.5.7.5.7.5.7.5.", "3:7.5.7.5.7.5.", .85f); if (s.in2()) kit(Floor, "..........7..6..", "3:......7..6..", .8f);
        s.low(three ? "3:1-..1-5-h-.." : s.any({"1-..1-..5-h-..a-", "1-.8..1-..h-5-..", "1---5-..1-..3-b-"}, 3), 29, .95f, .9f);
        s.line(CComp2, three ? "3:1 5 b2' 5 1' 5 1 5 3' 5 2' 5" : s.any({"1 . 5 2' . 5 1' . 1 . 5 3' . 2' . 5", "1' 5 2' 5 3' 5 2' 5 1' 5 2' 5 b6 5 5 5", "1 5 . 1' . 5 2' . 3' . 5 . 2' 1' . 5"}, 4), 57, {.onChord = true, .v = .74f, .gate = 1.7f});
        s.sing(CLead, {.cells = {"..X-----x---x-..", "X-------..x-x-x-", "..x-x-X---------"}, .lo = 55, .hi = 77, .centre = 64, .v = .74f, .gate = 1.f, .leap = 2, .grace = .6f, .salt = 2});
    }
    if (l == 'b') s.sing(CLead, {.cells = {"X-----x-X-------", "X---x---X-----x-", "x-X-------x-X---"}, .lo = 62, .hi = 84, .centre = 72, .v = .95f, .gate = 1.f, .leap = 3, .grace = .7f, .salt = 1});
    if (l == 's') { Tune t = shred(5, 72); t.cells = {"X-----xxX---x-x-", "xxx.xxx.X-------", "X---xxxxX-----x-"}; s.sing(CLead, t); }
    if (l == 'p') { kit(Floor, "9.7.9.7.9.7.9.77", "3:9.7.9.7.9.77", .6f + .4f * s.x()); kit(Kick, "9...9...9...9...", "3:9...9...9..."); s.comp(CComp, three ? "3:mmmmmmmmmmmm" : "mmmmmmmmmmmmmmmm", Voicing::Power, 3, 34, 57, .8f + .2f * s.x()); s.low(three ? "3:1.1.1.1.1.1." : "1.1.1.1.1.1.1.1.", 28); }
    if (s.last && soft) s.stop(s.beats - .5f);
}

// ---------------------------------------------------------------- death metal
void deathmetalBand(Style& s) {
    tempo(s, 164, 184, 206); feel(s, 0, 0, .05f, 0);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_grit", 1}}}, {RComp, {{"gtr_wall", 1}}}, {RComp2, {{"gtr_wall", 1}}}, {RLead, {{"gtr_lead", 1}}}});
    reply(s, {{"gtr_lead", 1}});
    charts(s, {"phrygian i i bII i", "phrygian i bII i bVII", "phrygian i i bII bV", "minor i i bVI v", "phrygian b: i bII bIII bII", "phrygian b: i bV bII i"});
    plan(s, {"a16 b16 a16 k16 s16 b16 k8 a16 o4", "k8 a16 b16 s16 a16 k16 b24 o4", "a8 b16 a8 k16 b16 s16 k16 b16 o4"});
    mix(s, .10f, .8f, 0, .03f, .6f, 1.f, 1.f, .95f);
    s.crash = .8f;
}
void deathmetal(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool slow = l == 'k', fast = s.peak, solo = l == 's';
    // Chromatic riffs without a tune: every section has its own, and none of them asks for a chord.
    const std::string riff = chug(s, {"XXXXmmmmXXXXmmmm", "mmXmmXmmXmmXmXmX", "XmXmXXmmXmXmXXXX", "XXXXXXXXXXXXXXXX", "mmmmXXmmmmXXXXXX"}, "1 b2 2 b3 b5 4 b2 7,", (fast ? 1 : 2) + 2 * (s.turn % 2), 4);
    if (slow) {                                                             // the floor drops: half speed, one string, one bell
        s.kit(Kick, s.bar % 2 ? "9.9.9.9.99999999" : "9...9.9.9...9.9."); s.kit(Snare, "........9......."); s.kit(s.bar % 8 < 4 ? Crash : Bell, "9...9...9...9...", .95f);
        const std::string low = chug(s, {"x---x-X-x---X---", "x-----x-X---X---", "x-m-x-m-X---X---"}, "b2 b5 b3 b2", 6, 4);
        s.line(CComp, low, 32, {.v = 1.f, .gate = 1.f, .stack = 1}); s.line(CComp2, low, 32, {.v = .9f, .gate = 1.f, .stack = 1}); s.line(CBass, low, 28, {.v = 1.f, .gate = 1.f});
    } else {
        const int kind = fast ? s.bar / 8 % 2 : 2 + s.bar / 8 % 2;
        if (kind == 0) blast(s, true, .95f);
        else if (kind == 1) { s.kit(Kick, "8888888888888888", .95f); s.kit(Snare, "..9...9...9...9."); s.kit(Ride, "9...8...9...8..."); }
        else if (kind == 2) { s.kit(Kick, "8888888888888888", .95f); s.kit(Snare, "....9.......9..."); s.kit(Hat, "9.7.9.7.9.7.9.7."); }
        else { s.kit(Kick, "9.8.9.8.9.8.9.8."); s.kit(Snare, ".8.8.8.8.8.8.8.8", .9f); s.kit(Bell, "9...9...9...9..."); }
        if (s.in4 == 0) s.hit(Crash, 0, .95f);
        s.line(CComp, riff, 33, {.v = .98f, .gate = 1.f}); s.line(CComp2, riff, fast ? 38 : 33, {.v = .9f, .gate = 1.f}); s.line(CBass, riff, 29, {.v = .95f, .gate = .9f});
        if (solo) { Tune t = shred(3 + s.bar / 8, 77, .95f); t.leap = 4; t.cells = {"xxxxxxxxxxxxxxxx", "xxxxxxX---xxxxxx", "X-xxX-xxxxxxxxxx", "xx-xx-xx-xx-X---"}; s.sing(CLead, t); }
        else if (fast && s.bar >= s.bars / 2) s.line(CLead, chug(s, {"XXXXXXXXXXXXXXXX"}, "1' b2' b5 4 b3' 1'", 9, 2), 62, {.v = .8f, .gate = 1.f});
    }
    if (s.in8 == 7) { clear(s, CSnare, 2); clear(s, CHats, 2); tumble(s, 2, {Snare, High, High, Low, Low, Floor}, 1.f); }
    if (s.last && (slow || s.pick(2, 11))) s.stop(3.5f);
}

// ---------------------------------------------------------------- black metal
void blackmetalBand(Style& s) {
    tempo(s, 150, 172, 196); feel(s, 0, 0, .08f, 0);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_pick", 1}}}, {RComp, {{"gtr_frost", 1}}}, {RComp2, {{"gtr_frost", 1}}}, {RArp, {{"gtr_echo", 1}}}, {RPad, {{"choir", 1}, {"strings_synth", 2}}}, {RLead, {{"gtr_frost", 1}}}});
    reply(s, {{"gtr_frost", 1}});
    charts(s, {"minor i i bVI bVI iv iv i i", "phrygian i i bII bII i i bIII bII", "minor i i bIII bIII bVI bVI v v", "harmonic i i bVI bVI V V i i", "minor i bIII bVI bII", "minor i i v v bVI bVI iv iv", "harmonic i bVI iv V", "phrygian i bIII bII i",
               "minor b: i i iv iv bVI bVI bVII bVII", "minor b: i i bVI bVI bIII bIII bII bII", "minor b: i bVI bIII bVII", "harmonic b: iv iv i i bVI bVI V V", "minor c: bVI bVI i i", "minor c: iv i bVI v"});
    plan(s, {"i4 b16 a16 b16 k16 b32 c16 b16 o8", "b16 a16 b16 k16 c8 a16 b32 o8", "a16 b32 c8 k16 b32 a16 o8", "i8 k16 b32 a16 c8 b32 k8 o8"});
    mix(s, .5f, 2.6f, .04f, 0, .8f, 1.f, .8f, .95f);
    s.crash = .6f;
}
// A line of the piece's own, every note picked for a whole beat or two of them.
std::string tremolo(const Stage& s, int salt) {
    const std::string slow = s.riff({"xxxx", "x-xx", "xx-x", "xxx-", "x-x-"}, "1 2 3 5 6 1' 2'", 40 + salt, 4);
    std::string out, note = "1";
    for (size_t i = 0; i < slow.size();) {
        if (slow[i] == ' ') { ++i; continue; }
        if (slow[i] == '|') { out += '|'; ++i; continue; }
        size_t e = i;
        while (e < slow.size() && slow[e] != ' ' && slow[e] != '|') ++e;
        if (slow[i] != '-') note = slow.substr(i, e - i);
        for (int k = 0; k < 4; ++k) { if (!out.empty() && out.back() != '|') out += ' '; out += note; }
        i = e;
    }
    return out;
}
void blackmetal(Stage& s) {
    if (closing(s, Voicing::Triad)) return;
    const char l = s.l;
    const bool storm = s.peak || (l == 'a' && s.bar >= 8), march = l == 'k', far = l == 'c' || l == 'i';
    // Whole chords picked as fast as the wrist goes. The tune hides inside the noise.
    const std::string wave = s.vary(2, 2) ? tremolo(s, 1 + s.turn % 2) : s.any({"1 1 1 1 3 3 3 3 5 5 5 5 3 3 3 3|1 1 1 1 3 3 3 3 6 6 6 6 5 5 5 5", "5 5 5 5 6 6 6 6 5 5 5 5 3 3 3 3|5 5 5 5 6 6 6 6 1' 1' 1' 1' 7 7 7 7", "3 3 3 3 2 2 2 2 1 1 1 1 2 2 2 2|3 3 3 3 5 5 5 5 2 2 2 2 1 1 1 1", "1' 1' 1' 1' 7 7 7 7 6 6 6 6 5 5 5 5|1' 1' 1' 1' 2' 2' 2' 2' 3' 3' 3' 3' 2' 2' 2' 2'"}, 1 + s.turn % 2);
    if (far) {
        // A clean guitar picks through the chord, a lonely line rings out, or the wind blows alone.
        const int cold = s.vary(4, 3);
        if (cold < 2) s.comp(CArp, s.each({"1-3-2-4-3-4-2-3-", "1-2-3-4-1-2-3-4-", "4-3-2-1-2-3-4-3-", "1---3---4---3-2-", "1-4-3-2-1-4-3-2-", "2-1-3-2-4-3-5-4-", "1-----3-----4---", "1-3-5-3-4-3-2-3-"}, 4), Voicing::Open, 4, 50, 74, .7f, 0, 1.8f);
        else if (cold == 2) s.line(CArp, s.riff({"X-------x---x---", "X---x---x-------", "X-----x-X-------", "x---x---x---x---"}, "1 2 b3 5 b6 1'", 5), 60, {.onChord = true, .v = .74f, .gate = 1.6f});
        s.bed(CPad, Voicing::Open, 4, 50, 76, .66f, .4f);
        if (l == 'c' || s.bar >= s.bars / 2) { s.kit(Kick, "9.......9......."); s.kit(Snare, "............8..."); s.kit(Ride, "7...6...7...6...", .9f); s.low("1---------------", 28, .8f); s.comp(CComp, "xxxxxxxxxxxxxxxx", Voicing::Triad, 3, 48, 67, .55f + .3f * s.x(), 0, 1.f); }
        return;
    }
    if (storm) blast(s, s.bar % 16 >= 8, .8f);
    else if (march) { s.kit(Kick, "9.8.9.8.9.8.9.88"); s.kit(Snare, "........9......."); s.kit(Crash, "9.......9......."); s.kit(Ride, "8...8...8...8..."); }
    else { s.kit(Kick, "8888888888888888", .8f); s.kit(Snare, "....8.......8..."); s.kit(Ride, "8.7.8.7.8.7.8.7."); }
    if (s.in8 == 0) s.hit(Crash, 0, .9f);
    s.comp(CComp, march ? "X-------X-------" : "xxxxxxxxxxxxxxxx", Voicing::Triad, 3, 43, 64, march ? .95f : .9f, march ? 6 : 0, 1.f);
    s.line(CComp2, wave, 60, {.onChord = true, .v = .86f, .gate = 1.f});
    s.low(march ? s.each({"1-------1---5---", "1-------1-------", "1-----1-1---a---", "1---1---5---1---"}, 6) : s.each({"1.1.1.1.1.1.1.1.", "1.1.1.1.1.1.5.5.", "1111111111111111", "1---1---1---1---"}, 7), 28, .8f, .95f);
    if (s.peak || march) s.bed(CPad, Voicing::Open, 4, 53, 79, .6f, .2f);
    if (s.peak && s.bar >= s.bars / 2) s.sing(CLead, {.cells = {"X-------X-------", "X-----------x---", "X---X---X-------"}, .lo = 64, .hi = 86, .centre = 74, .v = .85f, .gate = 1.f, .leap = 2, .salt = 1});
    if (s.in8 == 7) { clear(s, CSnare, 3); tumble(s, 3, {Snare, Low, Floor}, .85f); }
}

// ---------------------------------------------------------------- heavy metal
void metalBand(Style& s) {
    tempo(s, 138, 158, 178); feel(s, 0, 0, .1f, 0);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_pick", 3}, {"bass_grit", 1}}}, {RComp, {{"gtr_wall", 1}}}, {RComp2, {{"gtr_drive", 1}}}, {RArp, {{"gtr_echo", 1}, {"gtr_clean", 1}}}, {RLead, {{"gtr_lead", 1}}}});
    reply(s, {{"gtr_lead", 1}});
    charts(s, {"minor i i bVI bVII", "minor i bVII bVI bVII", "phrygian i i bII i", "minor i i iv v", "dorian i i bVII IV", "minor b: bVI bVII i i", "minor b: i bVII bVI V", "minor b: iv bVII bIII bVI", "minor s: i bVII bVI bVII", "harmonic s: i iv V i"});
    plan(s, {"i8 a16 p4 b16 a16 b16 s24 c8 b16 o4", "i8 d8 a16 b16 a8 b16 c8 s16 s16 b16 e4", "a8 a16 b16 a16 b16 s32 b16 e4"});
    mix(s, .2f, 1.4f, .08f, .02f, .62f, .85f, .75f, .65f);
    s.crash = .9f;
}
void metal(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool hook = l == 'b', twin = l == 'd' || l == 'i' || l == 'o', solo = l == 's', soft = l == 'c';
    const int beat = s.pick(3, 1);                                            // a gallop, straight eighths, or a stomp
    const std::string riff = chug(s, beat == 0 ? std::initializer_list<const char*>{"mmmXmmmXmmmXX-X-", "XmmXmmXmmmXmX-X-"} : beat == 1 ? std::initializer_list<const char*>{"m.m.X-m.m.X-X-X-", "X-m.m.X-m.m.X-X-", "m.m.m.X-X-m.X-X-"} : std::initializer_list<const char*>{"X---m.X-m.m.X-X-", "X-..X-m.m.X-X---", "x-X-m.m.X---X-X-"}, "3 4 5 7, b2 6,", l == 'a' ? 1 + s.turn % 2 : 1, 4);
    if (soft) {
        s.line(CArp, s.any({"1 5 1' 5 2' 5 1' 5 3' 5 1' 5 2' 5 1' 5", "1 3 5 1' 3' 1' 5 3 1 3 5 1' 2' 1' 5 3"}, 2), 57, {.onChord = true, .v = .78f, .gate = 1.6f}); s.low("1-------5---1---", 28, .8f); s.kit(Ride, "7...6...7...6..."); s.kit(Rim, "........7......."); s.kit(Kick, "8.......6.......");
        s.sing(CLead, {.cells = {"X-----x-X-------", "x---X-----x-x---"}, .lo = 60, .hi = 82, .centre = 70, .v = .8f, .gate = 1.f, .leap = 3, .grace = .7f, .salt = 3}); if (s.last) tumble(s, 2, {Snare, High, Low, Floor}, .95f);
        return;
    }
    const bool fast = solo || (hook && beat != 2);
    s.kit(Kick, beat == 0 ? "9.999.999.999.99" : beat == 1 ? (fast ? "8888888888888888" : "9.8.9.8.9.8.9.8.") : "9.....9.9.9.....", .92f); s.kit(Snare, "....9.......9..."); s.kit(hook || solo ? (s.bar % 8 < 4 ? Ride : Crash) : Hat, hook ? "9...8...9...8..." : "9.7.8.7.9.7.8.7.", .9f);
    if (s.in4 == 0) s.hit(Crash, 0, .92f);
    if (hook) { s.comp(CComp, beat == 0 ? "X-xxX-xxX-xxX-xx" : s.any({"X-----X-----X---", "X-------X---X---"}, 3), Voicing::Power, 3, 40, 62, .95f, 2); s.comp(CComp2, "X-------X-------", Voicing::Power, 3, 45, 66, .78f, 3); s.low(beat == 0 ? "1.111.111.111.11" : "1.1.1.1.1.1.1.1.", 28, .92f, .85f); }
    else { s.line(CComp, riff, 40, {.v = .95f, .gate = .92f, .stack = 1}); s.line(CBass, beat == 0 && (twin || solo) ? "1 . 1 1 1 . 1 1 1 . 1 1 1 . 1 1" : riff, 33, {.onChord = twin || solo, .v = .92f, .gate = .85f, .own = false}); if (twin || solo) s.comp(CComp, "................", Voicing::Power, 3, 40, 62); }
    if (twin) s.sing(CLead, {.cells = {"X-x-x-x-X---x-x-", "x-x-X---x-x-X---", "xxxxX---xxxxX---", "X---x-x-X-x-x---"}, .lo = 62, .hi = 86, .centre = 73, .v = .92f, .gate = .98f, .leap = 2, .under = -2, .second = CCounter, .grace = .5f, .salt = 1});
    if (hook) s.sing(CLead, {.cells = {"X---x---X---x-x-", "X-----x-X-------", "x-x-X---x---X---"}, .lo = 60, .hi = 84, .centre = 71, .v = .95f, .gate = 1.f, .leap = 3, .grace = .6f, .salt = 2});
    if (l == 'a' && s.in4 >= 2) s.sing(CLead, {.cells = {"..x-x-x-X-------", "x-x-x-X---x-x-..", "..X---x-x-x-X---"}, .lo = 57, .hi = 79, .centre = 67, .v = .84f, .gate = .98f, .leap = 2, .grace = .7f, .salt = 4});
    if (solo) { Tune t = shred(5 + s.bar / 8, s.bar >= 8 ? 77 : 72); if (s.bar >= s.bars - 8) { t.under = -2; t.second = CCounter; } s.sing(CLead, t); }
    if (l == 'p') s.kit(Snare, s.last ? "8.8.8.8.99999999" : "................", .9f);
    if (s.last) { clear(s, CSnare, 2); tumble(s, 2, {Snare, High, Low, Floor}, .95f); }
}

// ---------------------------------------------------------------- hard rock
void hardrockBand(Style& s) {
    tempo(s, 92, 116, 138); feel(s, 0, 0, .22f, 4);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_pick", 1}, {"bass_finger", 1}}}, {RComp, {{"gtr_stack", 1}}}, {RComp2, {{"organ", 1}, {"gtr_stack", 2}}}, {RLead, {{"gtr_lead", 2}, {"gtr_fuzz", 1}}}, {RPad, {{"organ", 1}}}});
    reply(s, {{"gtr_lead", 1}});
    charts(s, {"mixolydian I I bVII IV", "minor i i bIII IV", "dorian i i IV bVII", "mixolydian I bVII IV I", "minor i bVII bVI bVII", "mixolydian b: IV bVII I I", "mixolydian b: I V bVII IV", "minor b: bVI bVII i i", "mixolydian s: I I bVII IV", "minor s: i i i bVII"});
    plan(s, {"i4 a16 b16 a8 b16 s16 b16 e4", "i4 i4 a8 p4 b8 a16 b16 s16 k8 b16 e4", "a16 b8 a16 b16 s24 b16 e4"});
    mix(s, .2f, 1.3f, .06f, 0, .58f, .85f, .6f, .6f);
    s.crash = .8f;
}
void hardrock(Stage& s) {
    if (closing(s, Voicing::Guitar)) return;
    const char l = s.l;
    const bool hook = s.peak, solo = l == 's', brk = l == 'k', alone = l == 'i' && s.bar < s.bars / 2;
    // The riff first, alone, then the whole band leans on it. It lives on five notes and one blue one.
    const std::string riff = s.riff({"X.x.xx.xX.x.x-..", "X-.xx.x-X.xx.x..", "x.xX-.x.xX-.x.x.", "X.xx.xX-..x.xx..", "X-x.X-x.x.x-X-.."}, s.minor() ? "1 b3 4 b5 5 b7 1'" : "1 b3 3 4 5 b7 1'", l == 'a' ? 1 + s.turn % 2 : 1, 4);
    if (!alone) {
        s.kit(Kick, brk ? "9.......9......." : s.any({"9.....9.9.......|9.....9.9..9....", "9...x...9.9.....|9...x..99.......", "9..9....9.9....."}, 2)); s.kit(Snare, "....9.......9..."); s.kit(hook || solo ? Ride : Hat, hook ? "9...8...9...8..." : "9.6.8.6.9.6.8.6.", .9f);
        if (hook) s.kit(Crash, s.in2() ? "................" : "9...............", .9f); if (l == 'a' && s.pick(3, 3) == 0) s.hand(Cowbell, "8...8...8...8...", .7f);
    } else if (s.bar == s.bars / 2 - 1) s.kit(Hat, "8...8...8...8...", .9f);
    if (hook) {                                                             // open chords that ring, struck with the whole arm
        s.comp(CComp, s.any({"X--x..X-X-....x-", "X---..x-X---x-x-", "X-..X-..X-x-X---"}, 4), Voicing::Guitar, 5, 40, 69, .95f, 7); s.comp(CComp2, "X-------X-------", Voicing::Triad, 4, 52, 74, .7f, 5); s.low(s.any({"1.1.1.1.1.1.1.a.", "1..1..1.1.1.5.a.", "1.1.1.8.1.1.5.b."}, 5), 28, .92f, .85f);
    } else if (!brk) {
        s.line(CComp, riff, 45, {.v = .95f, .gate = .9f, .stack = solo ? 0 : 1}); if (!alone) s.line(CBass, riff, 33, {.v = .92f, .gate = .85f});
        if (l == 'a' || solo) s.comp(CComp2, solo ? "X-----x-X-------" : "X---------------", Voicing::Triad, 3, 52, 74, .5f, 4);
    }
    if (brk) { s.low("1.1.1.1.1.1.1.1.", 28, .8f + .15f * s.x(), .7f); s.comp(CComp, "m.m.m.m.m.m.m.m.", Voicing::Power, 3, 40, 62, .7f + .25f * s.x()); s.hand(Tamb, "6...8...6...8..."); }
    if (l == 'a' && s.in4 >= 1) s.sing(CLead, {.cells = {"..x-xx-xX-----..", "x-x-X---..x-x-x-", "..X---x-xx-xX-..", "..xx-xX-..x-X---"}, .lo = 57, .hi = 80, .centre = 67, .v = .84f, .gate = .95f, .leap = 3, .five = true, .grace = .9f, .salt = 1});
    if (hook) s.sing(CLead, {.cells = {"X---x-x-X-------", "X-----x-X-x-X---", "x-x-X---X-------"}, .lo = 60, .hi = 84, .centre = 72, .v = .95f, .gate = 1.f, .leap = 3, .five = true, .under = -2, .second = CCounter, .grace = .7f, .salt = 2});
    if (solo) { Tune t = shred(3 + s.bar / 8, s.bar >= 8 ? 76 : 70); t.five = true; t.grace = 1.f; t.cells = {"X-----xxX---x-xx", "xx-xx-xxX-----xx", "x-xxX---xxxxX---", "xxxxxxxxX-------", "X---xx.xxx.xX---"}; s.sing(CLead, t); }
    if (s.last && !alone) { clear(s, CSnare, 2); tumble(s, 2, {Snare, Snare, High, Low, Floor}, .92f); }
    if (l == 'a' && s.in8 == 7 && s.pick(2, 6)) s.stop(3, {CSnare, CKick});
}

// ---------------------------------------------------------------- grunge
void grungeBand(Style& s) {
    tempo(s, 82, 108, 132); feel(s, 0, 0, .3f, 6);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_grit", 1}, {"bass_pick", 1}}}, {RComp, {{"gtr_sludge", 1}}}, {RComp2, {{"gtr_clean", 1}}}, {RLead, {{"gtr_fuzz", 1}}}});
    reply(s, {{"gtr_fuzz", 1}});
    // Power chords that belong to no key: the hand just moves up the neck.
    charts(s, {"minor i5 iv5 bIII5 bVI5", "minor i5 bIII5 iv5 bII5", "mixolydian I5 bIII5 IV5 bVI5", "phrygian i5 i5 bII5 bIII5", "minor i5 bVI5 iv5 bVII5", "minor b: i5 iv5 bIII5 bVI5", "mixolydian b: I5 IV5 bVI5 bIII5", "minor b: bVI5 bVII5 i5 i5", "minor c: iv5 i5 iv5 bII5"});
    plan(s, {"d4 a8 p4 b16 a16 p4 b16 s16 b16 e4", "i8 a8 b16 a16 b16 c8 s8 b24 e4", "d8 a8 b8 a16 b16 c8 k8 b24 e4"});
    mix(s, .18f, 1.2f, .03f, 0, .5f, .8f, .7f, .8f);
    s.crash = .7f;
}
void grunge(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool loud = s.peak || l == 's' || (l == 'i' && s.bar >= s.bars / 2) || l == 'c' || l == 'e' || l == 'o', quiet = l == 'a' || (l == 'i' && !loud), build = l == 'p' || l == 'k';
    const char* strum = s.any({"X--xm.X-m.xxX-m.", "X-m.xxX-X-m.xxm.", "X--X--X-m.X-X-xx", "X-xxm.xxX-xxm.X-"}, 1);
    if (loud) {
        s.kit(Kick, s.any({"9..9..9...9.....|9..9..9.9.9.....", "9.9...9.9.9.....", "9..9....9.99...."}, 2)); s.kit(Snare, "....9.......9...", 1.f); s.kit(Crash, "9...9...9...9...", .95f); s.kit(Open, "..7...7...7...7.", .8f);
        s.comp(CComp, strum, Voicing::Power, 3, 36, 60, 1.f, 5); s.low(s.any({"1-1-..1-1-1-..a-", "1.1.1.1.1.1.1.1.", "1--1--1-1-..5-a-"}, 3), 28, .96f, .95f);
        if (l != 's' && l != 'i') s.sing(CLead, {.cells = {"X---X---x-X-----", "X-------X---x---", "x-X---x-X-------"}, .lo = 57, .hi = 79, .centre = 68, .v = .9f, .gate = 1.f, .leap = 2, .five = true, .grace = .9f, .salt = 1});
        if (l == 's') s.sing(CLead, {.cells = {"X-----x-X-----x-", "xx-xX---xx-xX---", "X-------xxxxxxxx", "x-x-x-x-X-------"}, .lo = 60, .hi = 86, .centre = 73, .v = .95f, .gate = 1.f, .leap = 3, .five = true, .grace = 1.f, .salt = 2});
    }
    if (quiet) {                                                            // two clean notes, a bass that carries everything
        s.kit(Kick, s.each({"9.....9.8.......", "9..8....8.9.....", "9.......8.8....."}, 4)); s.kit(Snare, "....8.......8..."); s.kit(Hat, "8...7...8...7...", .85f); if (s.in4 == 3) s.kit(Low, "..........7.6...", .8f);
        s.low(s.any({"1-1-1-1-1-1-1-1-", "1-..1-5-..1-3-a-", "1---..1-5-..h-a-"}, 5), 28, .95f, .95f);
        s.line(CComp2, s.any({"1' . . . 5 . . . 1' . . . b7 . . .", "5 . 1' . . . 5 . b6 . 1' . . . 5 .", "1' - - - - - - - b2' - - - - - - -", "1 . 5 . 1' . 5 . 1 . b5 . 1' . b5 ."}, 6), 57, {.onChord = true, .v = .72f, .gate = 1.8f});
        s.sing(CLead, {.cells = {"..x-x-X---x-....", "X---x---x-......", "..X-----x-x-X---"}, .lo = 52, .hi = 74, .centre = 60, .v = .7f, .gate = 1.f, .leap = 2, .five = true, .grace = .9f, .salt = 3});
    }
    if (build) { s.kit(Kick, "9...9...9...9..."); s.kit(Floor, "7.7.7.7.7.7.7.7.", .6f + .4f * s.x()); s.kit(Snare, s.last ? "9.9.9.9.99999999" : "....8.......8..."); s.comp(CComp, "m.m.m.m.m.m.m.m.", Voicing::Power, 3, 36, 60, .7f + .3f * s.x()); s.low("1.1.1.1.1.1.1.1.", 28, .9f); }
    if (s.last && loud) { clear(s, CSnare, 2); tumble(s, 2, {Snare, Low, Floor}, 1.f); }
    if (s.last && quiet) { clear(s, CSnare, 3); s.kit(Snare, "............9999"); }
}

// ---------------------------------------------------------------- pop punk
void poppunkBand(Style& s) {
    tempo(s, 152, 172, 192); feel(s, 0, 0, .1f, -2);
    drumkit(s, {{"kit_loud", 1}});
    cast(s, {{RBass, {{"bass_pick", 1}}}, {RComp, {{"gtr_drive", 1}}}, {RComp2, {{"gtr_drive", 1}}}, {RArp, {{"gtr_clean", 1}}}, {RLead, {{"gtr_lead", 1}}}});
    reply(s, {{"gtr_lead", 1}});
    charts(s, {"major I V vi IV", "major I I IV V", "major I IV V IV", "major vi IV I V", "major I V IV IV", "major I vi IV V", "major I iii IV V", "major IV I V vi", "major I V IV V", "major I iii vi IV", "major vi V IV V",
               "major b: IV V I vi", "major b: I V vi IV", "major b: vi IV I V", "major b: IV I V V", "major b: I iii IV V", "major c: IV IV vi V", "major c: vi vi IV V", "major c: ii IV V V"});
    plan(s, {"i8 a16 p8 b16 a8 p8 b16 c8 k8 b16 b8 e4", "i4 i4 a16 b16 i4 a16 b16 k16 b24 e4", "a16 p4 b16 i8 a16 b16 c16 b16 b8 e4"});
    mix(s, .14f, 1.f, .02f, 0, .7f, .95f, .8f, .65f);
    s.crash = .9f;
}
void poppunk(Stage& s) {
    if (closing(s, Voicing::Power)) return;
    const char l = s.l;
    const bool hook = s.peak, verse = l == 'a', half = l == 'k' || l == 'c', intro = l == 'i';
    // Who starts: everybody, one guitar on its own, the rhythm section, or the drummer with a riff on top.
    const int start = s.pick(4, 6);
    const bool early = intro && s.passed < 4 && start;
    if (early && start == 1) { s.comp(CComp, s.any({"X-x.x.X-x.x.X-x.", "X---x.x.X---x.x.", "x.x.x.x.x.x.x.x.", "X-------X---X-x."}, 7), Voicing::Power, 3, 40, 62, .9f, 1, .98f); if (s.passed == 3) s.kit(Snare, "........9.9.9999", .9f); else s.kit(Pedal, "7...7...7...7...", .7f); return; }
    if (half) { s.kit(Kick, "9.......9.9....."); s.kit(Snare, "........9......."); s.kit(l == 'c' ? Crash : Hat, "8...8...8...8..."); }
    else { s.kit(Kick, s.any({"9.....9.9.......", "9..9....9..9....", "9.....99..9....."}, 1)); s.kit(Snare, s.last ? "....9.......9.9." : "....9.......9..."); s.kit(hook || intro ? Crash : Hat, hook || intro ? "9...8...9...8..." : "9.8.9.8.9.8.9.8.", .92f); }
    // Eighth notes with the palm down in the verse, the same chords wide open in the chorus.
    if (verse) { s.comp(CComp, s.each({"m.m.m.m.m.m.X-m.", "X-m.m.m.X-m.m.m.", "m.m.m.m.m.m.m.m."}, 2), Voicing::Power, 3, 40, 62, .95f); s.low("1.1.1.1.1.1.1.1.", 28, .92f, .9f); }
    else if (l == 'k') { s.comp(CArp, "1-2-3-4-3-2-3-4-", Voicing::Guitar, 4, 50, 74, .8f, 0, 1.4f); s.low("1---------------", 28, .85f); if (s.bar >= s.bars / 2) s.comp(CComp, "m.m.m.m.m.m.m.m.", Voicing::Power, 3, 40, 62, .6f + .4f * s.x()); }
    else {
        const char* strum = s.each({"x.x.x.x.x.x.x.x.", "X-x.x.X-x.x.X-x.", "x.x.xxx.x.x.xxx.", "X---x.x.X-x.x.x.", "X.x.x.X.x.x.X.x.", "X-X-x.x.X-x.x.x."}, 4);
        if (!early || start != 2) s.comp(CComp, strum, Voicing::Power, 3, 40, 62, .97f, 1, .98f);
        if (!early) s.comp(CComp2, s.each({"X-------X-------", "X-----X---------", "X---------X-----"}, 5), Voicing::Power, 3, 45, 67, .85f, 2, 1.f);
        if (!early || start != 3) s.low(s.in4 == 3 ? "1.1.1.1.1.1.a.a." : s.each({"1.1.1.1.1.1.1.1.", "1.1.1.1.1.1.5.5.", "1-1.1.1-1.1.1-1.", "1.1.1.1.8.8.1.1."}, 8), 28, .95f, .92f);
    }
    if ((intro && !(early && start == 2)) || (hook && s.bar >= s.bars / 2)) s.line(CCounter, s.riff({"x.x.x.x-x.x.x.x-", "x-x.x-x.x-x.x-x.", "x.x-x.x.x.x-x.x.", "X---x.x.x-x.X---", "x.x.x-x.x.x.X---", "X-x.X-x.X-x.x.x."}, "3 5 6 1' 2' 3'", 3), 62, {.v = .82f, .gate = .9f});
    if (hook) s.sing(CLead, {.cells = {"x-x-x-x-X---x-x-", "X---x-x-x-x-X---", "x-x-X---x-x-X---", "X-x-x-X---x-X---"}, .lo = 62, .hi = 84, .centre = 72, .v = .95f, .gate = .95f, .leap = 2, .under = -2, .second = CCounter, .salt = 1});
    if (verse) s.sing(CLead, {.cells = {"..x-x-x-x-x-X---", "x-x-x-X---x-x-..", "..x-x-X-x-x-X---"}, .lo = 57, .hi = 78, .centre = 66, .v = .84f, .gate = .92f, .leap = 2, .salt = 2});
    if (l == 'p' || l == 'c') s.sing(CLead, {.cells = {"X-------x---X---", "X---X-------x---"}, .lo = 60, .hi = 81, .centre = 69, .v = .88f, .gate = 1.f, .leap = 2, .salt = 3});
    if (s.last) { clear(s, CSnare, 2); tumble(s, 2, {Snare, Snare, Low, Floor}, .97f); }
    if (s.last && (verse || l == 'p') && s.pick(2, 5)) s.stop(3, {CSnare});
}

// ---------------------------------------------------------------- psychedelic rock
void psychrockBand(Style& s) {
    tempo(s, 88, 106, 130); feel(s, 0, .05f, .3f, 5);
    drumkit(s, {{"kit_jazz", 4}, {"kit_rock", 1}});
    cast(s, {{RBass, {{"bass_flat", 1}, {"bass_pick", 1}}}, {RComp, {{"gtr_crunch", 5}, {"gtr_echo", 1}}}, {RComp2, {{"organ", 3}, {"harpsi", 1}}}, {RArp, {{"sitar", 1}, {"gtr_echo", 2}}}, {RPad, {{"organ", 2}, {"tanpura", 1}}}, {RLead, {{"gtr_fuzz", 3}, {"organ", 1}}}});
    reply(s, {{"organ", 1}, {"gtr_echo", 1}});
    charts(s, {"dorian i7 IV7 i7 IV7", "mixolydian I7 I7 bVII bVII", "minor i bIII IV bVI", "dorian i7 i7 bVII IV", "mixolydian I bVII IV I", "mixolydian b: IV bVII I I", "minor b: bVI bVII i i", "dorian s: i7 IV7 i7 IV7", "mixolydian s: I7 I7 I7 I7"});
    plan(s, {"i4 a16 b8 a16 b16 s32 a8 b16 o8", "i4 a8 b16 k8 s24 b16 a8 o8", "a8 b16 s16 c8 k8 s16 b16 o8"});
    mix(s, .38f, 2.1f, .28f, 0, .5f, 1.f, .5f, .6f);
    s.overheads = 700;
}
void psychrock(Stage& s) {
    if (closing(s, Voicing::Triad)) return;
    const char l = s.l;
    const bool hook = s.peak, trip = l == 's', drift = l == 'k' || l == 'c', open = l == 'i' && s.bar < s.bars / 2;
    const float round = (float)(s.passed % 8) / 8;                           // a filter that turns slowly through the whole piece
    s.cut(CComp2, .45f + .4f * std::fabs(round * 2 - 1), .45f + .4f * std::fabs(round * 2 - .75f)); s.echo(CLead, .3f); s.echo(CSnare, drift ? .35f : .06f);
    if (!open) {
        if (drift) { s.kit(Kick, "9.......7..7...."); s.kit(Low, "..6..6....6..6..", .8f); s.kit(Floor, "6.......6.......", .8f); s.kit(Ride, "7...6...7...6..."); }
        else { s.kit(Kick, s.any({"9..7....8.7.....|9..7..7.8.......", "9.....7.8.7.....", "9...6...8..76..."}, 1)); s.kit(Snare, s.in4 == 3 ? "....9..4.4..8.6." : "....9..3.3..9..3"); s.kit(hook || trip ? Ride : Hat, "8.6.7.6.8.6.7.6.", .85f); s.hand(Tamb, hook ? "5.3.8.3.5.3.8.3." : "....6.......6...", .8f); if (hook && s.in4 == 0) s.hit(Crash, 0, .8f); }
        if (s.in8 == 7) tumble(s, 2, {Snare, High, Low, Floor, Low, Floor}, .8f);
    }
    // One figure in the bass goes round and round and everybody else floats over it.
    s.line(CBass, s.riff({"X-.xx-.xx-x-..x-", "X--x..x-X--x..x-", "X-x-..x-x-..x-x-"}, "1 5 b7 1' 4 3", 2), 35, {.onChord = true, .v = .92f, .gate = .9f});
    s.line(CArp, s.any({"1 1' 5 1' 1 1' 5 7 1 1' 5 1' 4 3 2 1", "5 . 1' . 2' 1' 7 . 5 . . . 4 5 . .", "1' - . 5 6 . 5 . 3 . 5 - . . . .", "1 . 1 5 . 1 4 . 1 5 . 4 3 . 2 ."}, 3), 60, {.v = open || drift ? .74f : .5f, .gate = 1.5f});
    s.bed(CPad, Voicing::Open, 3, 50, 74, drift || open ? .62f : .42f, .6f);
    if (!open && !drift) { s.comp(CComp, hook ? "X--x..x-X--x.xx-" : s.any({"..x-..x...x-..x.", "X-..x-....x-x-..", "....x-......x-x-"}, 4), Voicing::Guitar, 4, 45, 71, hook ? .9f : .7f, 9); s.comp(CComp2, hook ? "X-------X---x---" : "X-..x...X-..x.x.", Voicing::Triad, 3, 55, 76, .7f); }
    if (l == 'a') s.sing(CLead, {.cells = {"X---x-x-x-X-----", "..x-x-x-X---x-..", "x-X-----..x-x-x-"}, .lo = 55, .hi = 78, .centre = 65, .v = .78f, .gate = 1.f, .leap = 2, .grace = .9f, .salt = 1});
    if (hook) s.sing(CLead, {.cells = {"X-----x-X-------", "x-x-X---x---X---"}, .lo = 60, .hi = 82, .centre = 70, .v = .92f, .gate = 1.f, .leap = 3, .under = -2, .second = CCounter, .grace = .6f, .salt = 2});
    if (trip) { const bool keys = s.bar / 8 % 3 == 1; Tune t{.cells = {"X---xx-xx-X-----", "xxxxX---..xxxxx-", "x-xx-xX---------", "xx-xx-xx-xx-X---"}, .lo = 57, .hi = 84, .centre = keys ? 72 : 69 + s.bar / 8, .v = .9f, .gate = 1.f, .leap = 3, .five = !keys, .grace = 1.f, .salt = 4 + s.bar / 8}; s.sing(keys ? CComp2 : CLead, t); }
    if (drift && s.in4 == 3) s.line(CLead, "5 - - - - - - - \\4 - - - - - - -", 69, {.v = .66f, .gate = 1.f});
}

// ---------------------------------------------------------------- folk rock
void folkrockBand(Style& s) {
    tempo(s, 104, 132, 148); feel(s, 0, 0, .3f, 3);
    drumkit(s, {{"kit_jazz", 1}, {"kit_brush", 1}});
    cast(s, {{RBass, {{"bass_flat", 2}, {"bass_upright", 1}}}, {RComp, {{"gtr_steel", 3}, {"gtr_nylon", 1}}}, {RComp2, {{"organ_soft", 2}, {"piano", 1}, {"gtr_twang", 1}}}, {RArp, {{"gtr_jangle", 3}, {"banjo", 1}}}, {RPad, {{"organ_soft", 1}}}, {RLead, {{"harmonica", 3}, {"gtr_twang", 2}, {"violin", 1}, {"flute", 1}}}});
    reply(s, {{"gtr_twang", 1}, {"violin", 1}});
    charts(s, {"major I IV I V", "mixolydian I bVII IV I", "major I iii IV V", "major I V/7 vi IV", "major vi IV I V", "dorian i IV i bVII", "major b: IV V I vi", "major b: IV I ii V", "mixolydian b: IV I bVII I", "major c: vi iii IV V"});
    plan(s, {"i4 a16 b8 a16 b8 s8 a8 b16 e4", "i8 a16 b16 s8 a16 b8 c8 b16 e4", "a16 b8 a16 b16 c8 s8 b16 e4"});
    mix(s, .22f, 1.2f, .03f, 0, .58f, .8f, .35f, .2f);
    s.overheads = 600; s.tape = .3f; s.old = .35f;
}
void folkrock(Stage& s) {
    if (closing(s, Voicing::Guitar)) return;
    const char l = s.l;
    const bool hook = s.peak, solo = l == 's' || l == 'i', soft = l == 'c' || (l == 'a' && s.turn == 0 && s.bar < 8);
    if (!soft) { s.kit(Kick, s.any({"9.....7.8.......", "9...x...8.7.....", "9.......8.7....."}, 1)); s.kit(Snare, s.in4 == 3 ? "....8.......8.5." : "....8.......8..."); s.kit(hook ? Ride : Hat, "7.5.7.5.7.5.7.5.", .8f); }
    else s.kit(Kick, "7.......6.......", .8f);
    s.hand(Tamb, hook ? "5.3.8.3.5.3.8.3." : "....7.......7...", .85f); if (s.last) tumble(s, 3, {Snare, High, Low}, .75f);
    // Twelve strings: every note has its octave, and the figure never stops.
    s.comp(CComp, s.any({"D-..d.u-..u.d.u.", "D-d.d-u-.ud-d.u.", "D---d-u-d-u-d-u-"}, 2), Voicing::Guitar, 5, 43, 71, .78f, 11);
    const std::string bell = s.pick(2, 9) ? s.riff({"x.x.x.x.x.x.x.x.", "x.x.x...x.x.x.x.", "x.x.x.x.x.x...x."}, "1' 5 2' 3' 5 1' 6", 3) : s.any({"1 5 1' 2' 3' 2' 1' 5|1 5 1' 3' 5' 3' 2' 1'", "3' 1' 5 1' 3' 1' 5 1'|2' 1' 5 1' 2' 1' 6 5", "1' 5 3' 5 2' 5 1' 5|1' 5 3' 5 4' 3' 2' 5", "5 1' 3' 5 . 1' 3' 5|5 1' 4' 5 . 1' 3' 2'"}, 3);
    if (!soft || l == 'c') { s.line(CArp, bell, 62, {.onChord = true, .v = hook || solo ? .8f : .62f, .gate = 1.5f}); if (hook || l == 'i') s.line(CArp, bell, 74, {.onChord = true, .v = .45f, .gate = 1.2f}); }
    s.low(s.any({"1---..5-1---a-..", "1-----5-1---5-a-", "1-..1-5-6-5-3-a-"}, 4), 31, .86f, .92f);
    if (hook || l == 'c') s.bed(CComp2, Voicing::Triad, 3, 55, 76, .55f, .2f); else if (s.turn > 0) s.comp(CComp2, "....x-......x-..", Voicing::Triad, 3, 57, 76, .5f);
    if (l == 'a') s.sing(CLead, {.cells = {"..x-x-x-X---x-..", "x-x-X---x-x-....", "..X---x-x-x-X---"}, .lo = 57, .hi = 79, .centre = 67, .v = .78f, .gate = .98f, .leap = 3, .grace = .4f, .salt = 1});
    if (hook) s.sing(CLead, {.cells = {"X---x---x-x-X---", "X-----x-X-------", "x-x-X---X---x---"}, .lo = 60, .hi = 83, .centre = 71, .v = .88f, .gate = 1.f, .leap = 3, .under = -2, .second = CCounter, .salt = 2});
    if (solo && !(l == 'i' && s.bar < s.bars / 2)) s.sing(CLead, {.cells = {"X---x-x-X---x-x-", "x-x-x-x-X-------", "X-x-x---x-x-X---"}, .lo = 60, .hi = 84, .centre = 72, .v = .85f, .gate = .98f, .leap = 3, .grace = .7f, .salt = 3});
}

#define SCENES_LOUD {"metalcore", metalcoreBand, metalcore}, {"numetal", numetalBand, numetal}, {"alternativemetal", altmetalBand, altmetal}, {"deathmetal", deathmetalBand, deathmetal}, {"blackmetal", blackmetalBand, blackmetal}, {"metal", metalBand, metal}, \
    {"hardrock", hardrockBand, hardrock}, {"grunge", grungeBand, grunge}, {"poppunk", poppunkBand, poppunk}, {"psychedelicrock", psychrockBand, psychrock}, {"folkrock", folkrockBand, folkrock},
