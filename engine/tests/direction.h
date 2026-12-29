// Verify the tail in PCM. A bank with twelve differently numbered copies of
// the same kick can pass all the checks of the score below.
static void testHardKick() {
    auto kit = renderKit("syn:hardstyle:52");
    CHECK(kit && kit->channels == 1, "chybí sada pro hardstyle");
    if (!kit || kit->channels != 1) return;
    for (int key = 84; key < 96; ++key) {
        auto z = kit->find(key, 119, 0);
        int start = kit->sr * 18 / 100, end = kit->sr * 32 / 100;
        bool playable = z && int(z->len) >= end && z->start + end <= kit->pcm.size();
        CHECK(playable, "hardstyle %d bez dozvuku", key);
        if (!playable) continue;
        const auto* x = kit->pcm.data() + z->start;
        auto level = [&](int a, int b) {
            double sum = 0;
            for (int i = a; i < b; i++) {
                double v = x[i] * z->gain / 32768.;
                sum += v*v;
            }
            return std::sqrt(sum/(b-a));
        };
        CHECK(level(0, kit->sr/25) > .15 && level(start, end) > .08,
              "hardstyle %d příliš slabý úder nebo dozvuk", key);
        // A periodic distorted signal repeats its harmonics too. Compare
        // the intended period with the two adjacent semitones.
        auto correlation = [&](int midi) {
            int lag = (int)std::lround(kit->sr / midiToHz(midi));
            double xx = 0, yy = 0, xy = 0;
            for (int i = start; i + lag < end; i++) {
                double a = x[i], b = x[i + lag];
                xx += a*a; yy += b*b; xy += a*b;
            }
            return xy / std::sqrt(xx*yy + 1e-12);
        };
        int midi = 28 + key - 84;
        double corr = correlation(midi);
        CHECK(corr > .9 && corr > std::max(correlation(midi-1), correlation(midi+1)),
              "hardstyle %d neladí s tónem %d, korelace %.2f", key, midi, corr);
    }
}

static void testPulseReturn() {
    // Breakdowns can drop the kick, but a short chord cannot carry an
    // entire middle eight. Listen for a timekeeper and the returning bass.
    for (const char* id : {"techhouse", "rap", "jungle"}) {
        int breaks = 0, clock = 0, bass = 0, exposed = 0;
        for (int seed : {37, 83, 721, 1061, 2374, 9103}) {
            Composer player(seed, bandOf(id));
            player.set(mixOf({{id, 1}}));
            for (auto bar = player.next(); bar.info.piece == 0; bar = player.next()) {
                if (bar.info.section != 'k') continue;
                ++breaks;
                clock += bar.info.patch[CHats] >= 0 || bar.info.patch[CSnare] >= 0;
                bass += bar.info.patch[CBass] >= 0;
                exposed += bar.info.patch[CKick] < 0;
            }
        }
        CHECK(breaks && clock * 4 >= breaks * 3 && bass * 4 >= breaks && exposed,
              "%s: ztracený puls mezihry (%d/%d), návrat basy (%d) nebo pauza kopáku (%d)",
              id, clock, breaks, bass, exposed);
    }
}

static void testDirection() {
    testPulseReturn();
    testHardKick();
    int rolls = 0, breaths = 0, cuts = 0, turns = 0, breakdowns = 0, solos = 0, rests = 0;
    std::set<int> kickTones;
    for (const char* genre : {"hardstyle", "psytrance", "jungle", "metalcore", "techno"}) {
        std::string_view id = genre;
        for (int seed = 1; seed <= 6; ++seed) {
            Composer composer(seed, bandOf(genre));
            auto settings = mixOf({{genre, 1}});
            settings.key = (seed-1)*11/5; // include both edges of the octave
            composer.set(settings);
            for (auto b = composer.next(); b.info.piece == 0; b = composer.next()) {
                const auto& i = b.info;
                int grid[ChanCount]{}, ghosts = 0, muted = 0, pitched = 0, shortBass = 0;
                for (auto& n : b.notes) {
                    int ch = n.ch/2, step = (int)std::lround(4*n.beat);
                    if (step >= 0 && step < 16) grid[ch] |= 1 << step;
                    if (ch >= CBass && ch <= CStab) {
                        CHECK(i.patch[ch] >= 0, "%s chybí nástroj", genre);
                        if (i.patch[ch] < 0) continue;
                        const auto& p = patches()[i.patch[ch]];
                        CHECK(n.key >= p.lo && n.key <= p.hi, "%s %s mimo rozsah, %.0f", genre, p.id, n.key);
                    }
                    if (id == "hardstyle" && ch == CKick && n.key >= 84) {
                        int key = (int)n.key;
                        CHECK(key <= 95 && i.harmony && mod(28 + key - 84, 12) == i.harmony->at(n.beat/b.beats).bass,
                              "hardstyle kopák mimo akord v taktu %d", i.pieceBar);
                        kickTones.insert(key);
                        ++pitched;
                    }
                    ghosts += ch == CSnare && n.vel < .54f;
                    shortBass += ch == CBass && n.dur < .245f;
                    muted += ch == CComp && n.mute > .5f;
                }
                bool verse = i.section == 'a', drop = i.section == 'd';
                if (id == "hardstyle" && (pitched || drop))
                    CHECK(!grid[CBass] && pitched >= 3 && (grid[CKick] & 0x111) == 0x111,
                          "hardstyle chybí laděný kopák nebo přes něj hraje basa v taktu %d", i.pieceBar);
                if (id == "techno" && drop) {
                    if (grid[CLead]) ++solos;
                    else if ((grid[CKick] & 0x1111) == 0x1111 && grid[CBass]) ++rests;
                }
                if (id == "psytrance" && (verse || drop) && grid[CBass]) {
                    // Kick followed by three short bass attacks. The end
                    // of a phrase can drop the last group or its last note.
                    // A fill can replace the second half of the kick part.
                    int kick = i.bar + 1 == i.bars ? 0x11 : 0x111;
                    CHECK((grid[CKick] & kick) == kick && (grid[CBass] & 0xfff) == 0xeee &&
                          !(grid[CBass] & 0x1111) && shortBass >= 9,
                          "psytrance ztrácí místo mezi kopákem a basou, takt %d", i.pieceBar);
                    rolls += grid[CBass] == 0xeeee;
                    breaths += i.bar + 1 == i.bars && grid[CBass] == 0xeee;
                }
                if (id == "jungle" && (verse || drop) && i.bar%4 == 3 && grid[CSnare]) {
                    // The accented snare moves while the ghost notes lead into it.
                    CHECK(ghosts >= 3 && (grid[CSnare] & (1 << 4)), "jungle ztrácí přírazy v taktu %d", i.pieceBar);
                    if (i.bar%8 == 3 && grid[CKick] == ((1 << 11) | (1 << 6) | 1)) ++cuts;
                    if (i.bar%8 == 7 && (grid[CSnare] & 0xe000) == 0xe000) ++turns;
                }
                if (id == "metalcore" && i.section == 'c' && grid[CKick] && grid[CComp]) {
                    CHECK(grid[CKick] == grid[CComp] && grid[CKick] == grid[CBass] && muted >= 3 &&
                          grid[CSnare] == (1 << 8), "metalcore rozpad souhry v taktu %d", i.pieceBar);
                    ++breakdowns;
                }
            }
        }
    }
    CHECK(kickTones.size() >= 4, "hardstyle nemění tón kopáku s harmonií");
    CHECK(rolls && breaths, "psytrance bez průběžné basy nebo pauzy na konci fráze");
    CHECK(cuts && turns, "jungle bez střihu kopáku nebo virblu");
    CHECK(breakdowns, "metalcore bez breakdownu");
    CHECK(solos && rests && rests*3 > solos, "techno bez prostoru pro samotný rytmus");
}
