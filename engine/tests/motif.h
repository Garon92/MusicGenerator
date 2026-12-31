// Listen to the score after harmony, swing and orchestration. Matching
// directions rather than absolute keys allows the chorus to change key.
static void testMotif(int generation) {
    using Pair = std::array<LeadLine, 2>;
    using Parts = std::map<char, std::vector<Pair>>;
    auto shape = [](const LeadLine& line) {
        std::vector<std::pair<int, int>> result;
        for (auto [at, key] : line) {
            int i = (int)result.size();
            int delta = i ? key - line[i - 1].second : 0;
            result.emplace_back((int)std::lround(96 * at), (delta > 0) - (delta < 0));
        }
        return result;
    };
    auto same = [&](const LeadLine& a, const LeadLine& b) {
        auto x = shape(a), y = shape(b);
        size_t count = std::min({(size_t)5, x.size(), y.size()});
        return count >= 3 && std::equal(x.begin(), x.begin() + count, y.begin());
    };
    auto play = [&](int seed, const Settings& s, int gen, char* firstPeak = nullptr) {
        Composer c((uint64_t)seed, AccordGeneration);          // old songs keep the numbers that they had
        c.set(s);
        c.replay(c.seedOf(0), -1, FirstPiece, 0, gen);
        Parts parts;
        int bars = 1;
        for (int i = 0; i < bars; ++i) {
            auto out = c.next();
            auto& b = out.info;
            bars = b.pieceBars;
            if (!std::strchr("abd", b.section) || b.bar > 1) continue;
            if (firstPeak && !*firstPeak && b.section != 'a') *firstPeak = b.section;
            auto& entries = parts[b.section];
            if (b.bar == 0) entries.emplace_back();
            auto& line = entries.back()[b.bar];
            line = leadLine(out);
            if (gen >= MotifGeneration && !b.bar) {
                bool moves = std::any_of(line.begin(), line.end(), [&](auto& n) { return n.second != line.front().second; });
                CHECK(line.size() >= 3 && moves, "chybí motiv %s %d %c", styles()[s.styles.front().first].id.c_str(), seed, b.section);
            }
        }
        CHECK(!parts.empty(), "skladba bez tématu");
        return parts;
    };

    int songs = 0, links = 0, related = 0, returns = 0, developed = 0;
    int compared = 0, copied = 0, wasCopied = 0;
    for (int i = 0; i < (int)styles().size(); ++i) {
        Settings s;
        s.styles = {{i, 1}};
        std::set<LeadLine> distinct;
        for (int seed = 1701; seed <= 1724; ++seed) {
            char peak = 0;
            auto parts = play(seed, s, generation, &peak);
            auto old = play(seed, s, EnsembleGeneration);
            ++songs;
            if (parts.empty()) continue;
            auto signature = parts.begin()->second.front()[0];
            // Merely changing key does not count as writing a different hook.
            if (!signature.empty()) {
                int base = signature.front().second;
                for (auto& n : signature) n.second -= base;
                distinct.insert(signature);
            }
            if (parts.count('a') && peak) {
                const auto& verse = parts.at('a').front()[0];
                ++links;
                related += same(verse, parts.at(peak).front()[0]);
            }
            for (auto& [letter, entries] : parts) for (size_t j = 1; j < entries.size(); ++j) {
                const Pair& a = entries[j - 1], &b = entries[j];
                ++returns;
                developed += same(a[0], b[0]) && !a[1].empty() && !b[1].empty() && shape(a[1]) != shape(b[1]);
                auto& prior = old.at(letter);
                auto eligible = [](const Pair& p) { return p[0].size() >= 3 && !p[1].empty(); };
                if (eligible(prior[j - 1]) && eligible(prior[j]) && eligible(a) && eligible(b)) {
                    ++compared;
                    wasCopied += prior[j - 1] == prior[j];
                    copied += a == b;
                }
            }
        }
        CHECK(distinct.size() >= 17, "%s: stejný začátek v příliš mnoha skladbách", styles()[i].id.c_str());
        // Quiet leads, guest musicians and unusual metres still get a motif.
        for (int metre : {3, 5, 6, 7}) {
            s.metre = metre;
            s.traits[Melody] = 0;
            s.band[BandLead] = (i + metre) % (int)styles().size();
            play(1830 + metre, s, generation);
        }
    }
    printf("  %d skladeb, společný motiv ve sloce a vrcholu %d/%d, obměněné návraty %d/%d, stejné dvoutaktí %d → %d z %d\n",
           songs, related, links, developed, returns, wasCopied, copied, compared);
    CHECK(links > 900 && related > links * 0.9, "sloka a refrén ztratily společný motiv");
    CHECK(returns > 3000 && developed > returns * 0.85, "málo obměn motivu");
    CHECK(compared > 2000 && copied * 4 < wasCopied, "příliš mnoho stejných dvoutaktí");
}
