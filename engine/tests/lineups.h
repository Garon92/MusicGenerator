// Every song of a genre has another line-up: who plays, in which studio and how fast. Each genre has a round of sixteen
// that were listened to beforehand, and the songs of a listening go round it (Composer::lineUp in blend.cpp).
static void testLineUps() {
    const int count = (int)styles().size();
    auto at = [](int genre, uint64_t seed, int generation = CurrentGeneration) {
        Settings s;
        s.styles = {{genre, 1.f}};
        Composer c(1);
        c.set(s);
        c.replay(seed, -1, SkippedIntro, 0, generation);
        c.next();
        return c;
    };
    std::atomic<int> alike{0}, met{0}, full{0};
    spread(count, [&](int i) {
        const char* id = styles()[(size_t)i].id.c_str();
        // Only the place in the round decides, whatever else the seed says. A genre without a round would draw a new one.
        std::set<uint64_t> round;
        for (uint64_t place = 0; place < 16; ++place) {
            const uint64_t mine = at(i, 7 * 1024 + place).lineUp(i);
            round.insert(mine);
            CHECK(mine == at(i, 90001 * 1024 + 5 * 64 + ((place + 11) & 15)).lineUp(i) && mine == at(i, 7 * 1024 + 16 + place).lineUp(i), "%s: %d. sestava závisí na něčem jiném než na pořadí", id, (int)place);
        }
        CHECK(round.size() >= 8, "%s má jen %zu sestav", id, round.size());
        full += round.size() == 16;
        const int rest = round.size() == 16 ? 12 : 5;                  // where some come twice, they stand on opposite sides, and a place can be left out
        CHECK(at(i, 7 * 1024 + 3, AccordGeneration).lineUp(i) == 7 * 1024 + 3, "%s: starší skladba přišla o svou sestavu", id);

        // Nobody meets the same band again before he has heard nearly all the others, and the next one never sounds like it.
        Settings s;
        s.styles = {{i, 1.f}};
        Composer c(40 + (uint64_t)i);
        c.set(s);
        std::vector<uint64_t> heard;
        using Face = std::tuple<std::set<std::pair<int, int>>, std::set<std::string>, int>;
        Face before;
        for (int k = 0; k < 32; ++k) {
            c.skip();
            std::set<std::pair<int, int>> who;
            std::set<std::string> kit;
            int tempo = 0;
            for (int b = 0, bars = 1; b < bars; ++b) {
                const BarOut bar = c.next();
                bars = bar.info.pieceBars;
                if (!b) tempo = (int)std::lround(bar.bpm);
                for (int ch = 0; ch <= CStab; ++ch) if (bar.info.patch[ch] >= 0) who.insert({ch, bar.info.patch[ch]});
                for (auto& x : bar.sets) if (x.ch / 2 <= CPerc) kit.insert(x.bank);
            }
            heard.push_back(c.lineUp(i));
            for (int back = 1; back <= rest && back <= k; ++back) CHECK(heard[(size_t)(k - back)] != heard.back(), "%s: sestava se vrátila po %d skladbách", id, back);
            Face now{who, kit, tempo};
            if (k) ++met, alike += now == before;
            before = now;
        }
    });
    CHECK(full * 10 >= count * 7, "šestnáct různých sestav má jen %d žánrů", (int)full);
    CHECK(alike * 50 <= met, "%d z %d skladeb má stejné nástroje, bicí i tempo jako ta před ní", (int)alike, (int)met);
    printf("  stejné nástroje, bicí i tempo jako předchozí skladba má %d z %d skladeb\n", (int)alike, (int)met);

    // The seeds of one listening: the place goes up by one, by two where the same words would come again, the round of
    // line-ups goes on, and the pack changes only after the last place.
    for (const char* id : {"techno", "pop", "rap", "opera"}) {
        Settings s;
        s.styles = {{styleIndex(id), 1.f}};
        Composer c(77);
        c.set(s);
        uint64_t last = c.next().info.seed;
        std::set<uint64_t> packs{last >> 10 & 255};
        for (int k = 0; k < 100; ++k) {
            c.skip();
            const uint64_t now = c.next().info.seed, step = (now - last) & 31;
            CHECK(step == 1 || step == 2, "%s: po místě %d přišlo místo %d", id, (int)(last & 31), (int)(now & 31));
            CHECK((now >> 6 & 15) == (last >> 6 & 15), "%s: kolo sestav začalo znovu", id);
            CHECK((now & 31) < (last & 31) || (now >> 10 & 255) == (last >> 10 & 255), "%s: jiný balíček uprostřed rozdávání", id);
            packs.insert(now >> 10 & 255);
            last = now;
        }
        CHECK(packs.size() >= 3 && packs.size() <= 5, "%s: %zu balíčků za 100 skladeb", id, packs.size());
    }

    // The choices of a score are dealt like cards. The next song hardly ever has the beat of the one before, and in a long
    // listening every beat comes as often as the others.
    std::atomic<int> same{0}, next{0};
    static constexpr const char* kDealt[] = {"hiphop", "lofi", "trap", "drill", "phonk", "metal", "rap", "hardrock"};
    spread((int)std::size(kDealt) * 3, [&](int run) {
        Settings s;
        s.styles = {{styleIndex(kDealt[run / 3]), 1.f}};
        Composer c(500 + (uint64_t)run);
        c.set(s);
        std::set<std::pair<int, int>> before;
        for (int k = 0; k < 16; ++k) {
            c.skip();
            std::set<std::pair<int, int>> beat;
            for (int b = 0, bars = 1, seen = 0; b < bars; ++b) {
                const BarOut bar = c.next();
                bars = bar.info.pieceBars;
                if ((bar.info.section != 'a' && bar.info.section != 'b') || seen >= 4) continue;
                for (auto& n : bar.notes) if (n.ch / 2 <= CHats && n.vel > .35f) beat.insert({(int)n.key, seen * 64 + (int)std::lround(4 * n.beat)});
                ++seen;
            }
            if (k && !beat.empty()) {
                int both = 0;
                for (auto& x : beat) both += (int)before.count(x);
                ++next, same += 5 * both > 4 * (int)(beat.size() + before.size() - (size_t)both);
            }
            before = std::move(beat);
        }
    });
    CHECK(same * 7 <= next, "%d z %d skladeb má stejný rytmus bicích jako ta před ní", (int)same, (int)next);
    printf("  stejný rytmus bicích jako předchozí skladba má %d z %d skladeb\n", (int)same, (int)next);
    {
        Settings s;
        s.styles = {{styleIndex("lofi"), 1.f}};
        std::map<std::string, int> chords;
        for (uint64_t root = 1; root <= 12; ++root) {
            Composer c(root);
            c.set(s);
            for (int k = 0; k < 32; ++k) {
                c.skip();
                std::string now;
                for (int b = 0; b < 4; ++b) {
                    const BarOut bar = c.next();
                    for (auto& x : bar.info.harmony->changes) now += std::to_string(mod(x.root - bar.info.home, 12)) + ' ';
                }
                ++chords[now];
            }
        }
        CHECK(chords.size() >= 4, "lo-fi má v 384 skladbách jen %zu sledů akordů", chords.size());
    }

    // Two genres that play together do not meet in the same two line-ups all the time.
    for (auto [a, b] : {std::pair{"metal", "hiphop"}, std::pair{"reggae", "techno"}, std::pair{"folk", "house"}}) {
        Settings s;
        s.styles = {{styleIndex(a), .5f}, {styleIndex(b), .5f}};
        Composer c(3);
        c.set(s);
        std::set<std::tuple<int, uint64_t, uint64_t>> pairs;
        for (int k = 0; k < 12; ++k) {
            c.skip();
            const Info now = c.next().info;
            Composer guest = c;
            guest.joins = true;
            pairs.insert({now.leader, c.lineUp(now.leader), guest.lineUp(now.guest)});
        }
        CHECK(pairs.size() >= 11, "%s a %s se z 12 skladeb sešly jen v %zu sestavách", a, b, pairs.size());
    }
}
