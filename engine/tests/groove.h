// Listen to the kit the composer actually plays. Mixer slots, velocities and
// timing jitter in milliseconds must not turn a repeated rhythm into a new one.
static void testGroove() {
    using Attacks = std::set<std::pair<int, int>>; // channel, tick at 96 per quarter note
    auto almostSame = [](const Attacks& a, const Attacks& b) {
        int matches = 0;
        for (const auto& hit : a) matches += b.count(hit) != 0;
        return 2 * matches >= 0.90 * (a.size() + b.size());
    };
    auto accent = [](const BarOut& b, int channel, float beat) {
        return std::any_of(b.notes.begin(), b.notes.end(), [&](const NoteOut& n) {
            return n.ch / 2 == channel && std::fabs(n.beat - beat) < 0.001f && n.vel > 0.4f;
        });
    };

    // Compare the same run of seeds under the two composers. The eighth bar
    // can contain a fill, so the everyday groove has to carry the variation.
    constexpr int songs = 21;
    int oldRepeats = 0, repeats = 0, pairs = 0;
    for (const char* id : {"deephouse", "synthwave", "rock", "lofi", "house", "trance", "reggae", "dubstep"}) {
        std::string_view style(id);
        bool four = style == "house" || style == "deephouse" || style == "trance";
        bool compare = style == "deephouse" || style == "synthwave" || style == "rock" || style == "lofi";
        Settings s = mixOf({{id, 1}});
        s.metre = 4;
        for (int generation : {PhraseGeneration, DrumGeneration}) {
            if (!compare && generation == PhraseGeneration) continue;
            Composer c(1701);
            c.set(s);
            Attacks previous;
            int same = 0;
            for (int song = 0; song < songs; ++song) {
                c.replay(c.seedOf(song), 3, FirstPiece, 0, generation);
                Attacks pattern;
                int bars = 0, hits = 0;
                for (int k = 0; k < 48 && bars < 7; ++k) {
                    BarOut b = c.next();
                    if (b.info.section != 'a') continue;
                    CHECK(b.info.generation == generation, "%s: jiná verze skladatele", id);
                    for (auto& n : b.notes) {
                        int ch = n.ch / 2;
                        if (ch > CHats) continue;
                        pattern.emplace(ch, bars * 4 * 96 + (int)std::lround(96 * n.beat));
                        ++hits;
                    }
                    ++bars;
                    if (generation == PhraseGeneration) continue;
                    if (style == "reggae") {
                        CHECK(accent(b, CKick, 2) && !accent(b, CKick, 0), "reggae: chybí one drop ve skladbě %d, taktu %d", song, k);
                    } else for (int beat = 0; beat < (four ? 4 : 1); ++beat) {
                        CHECK(accent(b, CKick, (float)beat), "%s: chybí kopák na době %d, skladba %d, takt %d", id, beat + 1, song, k);
                    }
                    bool third = style == "dubstep" || style == "reggae";
                    bool backbeat = third ? accent(b, CSnare, 2) : accent(b, CSnare, 1) && accent(b, CSnare, 3);
                    CHECK(backbeat, "%s: posunutý virbl nebo tlesknutí ve skladbě %d, taktu %d", id, song, k);
                }
                CHECK(bars == 7 && hits >= 6 * bars && hits <= 32 * bars,
                      "%s: v první sloce %d úderů za %d taktů, skladba %d", id, hits, bars, song);
                if (compare && song) same += almostSame(previous, pattern);
                previous = std::move(pattern);
            }
            if (!compare) continue;
            if (generation == PhraseGeneration) oldRepeats += same;
            else {
                CHECK(same * 4 <= (songs - 1) * 3, "%s: stejný rytmus v %d z %d dvojic", id, same, songs - 1);
                repeats += same;
                pairs += songs - 1;
            }
        }
    }
    printf("  Bicí, shoda nástupů aspoň 90 %%: dříve %d, nyní %d z %d dvojic\n", oldRepeats, repeats, pairs);
    CHECK(pairs > 0 && repeats * 2 <= oldRepeats, "v dalších skladbách se příliš často vrací stejný rytmus");

    // The default mix used to give nearly every drop the same sixteen
    // hi-hat strikes. Check it independently from the quieter verses.
    auto drops = [&](int generation) {
        Composer c(1701);
        c.set(mixOf({{"synthwave", 0.6f}, {"deephouse", 0.4f}}));
        int same = 0;
        Attacks previous;
        for (int song = 0; song < songs; ++song) {
            c.replay(c.seedOf(song), 3, FirstPiece, 0, generation);
            Attacks current;
            int bars = 0;
            for (int k = 0; k < 64 && bars < 7; ++k) {
                auto b = c.next();
                if (!std::strchr("bd", b.info.section)) continue;
                for (auto& n : b.notes) {
                    int ch = n.ch / 2;
                    if (ch <= CHats) current.emplace(ch, bars * 4 * 96 + (int)std::lround(96 * n.beat));
                }
                ++bars;
            }
            CHECK(bars == 7 && current.size() >= 70, "málo úderů ve vrcholu výchozího mixu %d", song);
            if (song) same += almostSame(previous, current);
            previous = std::move(current);
        }
        return same;
    };
    int oldDrops = drops(PhraseGeneration), newDrops = drops(DrumGeneration);
    CHECK(newDrops * 2 <= oldDrops, "opakuje se vrchol skladby ve výchozím mixu (%d, dříve %d)", newDrops, oldDrops);

    // Compare the force of the strokes per bar (not audio loudness). Count
    // layered hits only once, so doubling an open hat cannot inflate the score.
    auto strength = [](const char* id, int generation) {
        Settings s = mixOf({{id, 1}});
        s.metre = 4;
        Composer c(1701);
        c.set(s);
        double sum[2]{};
        int bars[2]{};
        for (int song = 0; song < 12; ++song) {
            c.replay(c.seedOf(song), 3, FirstPiece, 0, generation);
            for (int k = 0; k < 64; ++k) {
                auto b = c.next();
                if (!std::strchr("abd", b.info.section) || b.info.bar % 8 == 7) continue;
                int chorus = b.info.section != 'a';
                std::map<std::pair<int, float>, float> hits;
                for (auto& n : b.notes) if (n.ch / 2 <= CHats) {
                    float& v = hits[{n.ch / 2, n.beat}];
                    v = std::max(v, n.vel);
                }
                for (auto& hit : hits) sum[chorus] += hit.second * hit.second;
                ++bars[chorus];
            }
        }
        return std::pair{sum[0] / std::max(1, bars[0]), sum[1] / std::max(1, bars[1])};
    };
    for (auto id : {"house", "trance", "rock", "metal", "dnb", "trap"}) {
        auto [verse, chorus] = strength(id, DrumGeneration);
        double old = strength(id, PhraseGeneration).second;
        CHECK(verse > 0 && chorus > verse && chorus >= old * 0.75 && chorus <= old * 1.30,
              "%s: síla bicích, sloka %.2f, refrén %.2f, původní refrén %.2f", id, verse, chorus, old);
    }

    // Two fast drum bars fit into a single slow bar. A malformed tail
    // used to leave only one hat hit in the second half.
    {
        Settings s = mixOf({{"lofi", 1}});
        s.band[BandDrums] = styleIndex("dnb");
        s.traits[Energy] = 0.85f;
        s.metre = 4;
        s.variety = 0;
        for (int generation : {PhraseGeneration, DrumGeneration}) {
            Composer c(1701, AccordGeneration);
            c.set(s);
            c.replay(c.seedOf(0), -1, FirstPiece, 0, generation);
            c.next(); c.next();
            auto b = c.next();
            int halves[2]{};
            for (auto& n : b.notes) if (n.ch / 2 == CHats) ++halves[n.beat >= 2];
            CHECK(halves[0] == 12 && halves[1] == (generation == PhraseGeneration ? 1 : 12),
                  "zrychlená hi-hat verze %d, hráno %d + %d", generation, halves[0], halves[1]);
        }
    }

    // A roll on the last sixteenth must not spill into the next bar. Include
    // full phrases and fills here, and check the pulse in other metres too.
    for (int metre : {3, 4, 5, 6, 7}) for (const char* id : {"trap", "rock", "house"}) {
        Settings s = mixOf({{id, 1}});
        s.metre = metre;
        if (metre != 4) s.swing = metre == 7 ? 1.f : 0.f;
        bool checkPulse = metre != 4 && std::string_view(id) == "rock";
        int checked = 0;
        for (int seed : {1704, 1707, 1708}) {
            Composer c(seed);
            c.set(s);
            for (int k = 0; k < 36; ++k) {
                auto b = c.next();
                std::set<float> hats;
                for (auto& n : b.notes) if (n.ch / 2 <= CPerc) {
                    CHECK(n.beat >= 0 && n.beat < b.beats && n.dur > 0 && n.vel > 0 && n.vel <= 1,
                          "%s: bicí mimo takt %d, metrum %d, zrno %d, doba %.4f", id, k, metre, seed, n.beat);
                    if (n.ch / 2 == CHats && (n.key == 42 || n.key == 46))
                        CHECK(hats.insert(n.beat).second, "%s: zdvojená hi-hat v taktu %d, zrno %d", id, k, seed);
                }
                if (!checkPulse || b.info.section != 'a' || b.info.bar >= 7) continue;
                float back = metre == 3 ? 1.f : metre == 6 ? 1.5f : 2.f;
                float beats = metre == 6 ? 3.f : metre == 7 ? 3.5f : (float)metre;
                CHECK(b.beats == beats && accent(b, CKick, 0) && accent(b, CSnare, back),
                      "rock: chybí základní puls, metrum %d, takt %d, zrno %d", metre, k, seed);
                ++checked;
            }
        }
        if (checkPulse) CHECK(checked > 0, "metrum %d bez sloky", metre);
    }
}
