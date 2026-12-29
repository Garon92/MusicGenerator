// Compare the rhythm the player actually hears, including the new soloist.
static void testSongwriting() {
    for (const char* id : {"trap", "hiphop"}) {
        int bridges = 0, withBeat = 0, withBass = 0, withLead = 0;
        for (int seed = 0; seed < 16; ++seed) {
            Composer c(553+seed, bandOf(id));
            c.set(mixOf({{id, 1}}));
            int bars = 1;
            for (int i = 0; i < bars; ++i) {
                auto o = c.next();
                bars = o.info.pieceBars;
                if (o.info.section != 'k' && o.info.section != 'c') continue;
                ++bridges;
                bool snare = false, hats = false, bass = false, lead = false;
                for (auto& n : o.notes) {
                    snare |= n.ch / 2 == CSnare;
                    hats |= n.ch / 2 == CHats;
                    bass |= n.ch / 2 == CBass;
                    lead |= n.ch / 2 == CLead;
                }
                withBeat += snare && hats;
                withBass += bass;
                withLead += lead;
            }
        }
        CHECK(bridges && withBeat >= 0.9*bridges && withBass >= 0.5*bridges,
              "%s, v %d taktech mezihry hrají bicí %d a basa %d", id, bridges, withBeat, withBass);
        CHECK(withLead >= 0.2 * bridges, "%s, odpověď melodie jen v %d / %d taktech mezihry",
              id, withLead, bridges);
    }
    struct Stats { int phrases = 0, echoes = 0, solos = 0, quotes = 0, endings = 0, resolved = 0; };
    auto listen = [](int generation) {
        Stats stats;
        for (auto id : {"pop", "synthwave", "piano", "rock", "swing", "blues"}) for (int seed = 12; seed < 24; ++seed) {
            Settings s = mixOf({{id, 1}});
            s.metre = 4;
            s.traits[Melody] = 0.8f;
            Composer c(seed);
            c.set(s);
            c.replay(c.seedOf(0), -1, FirstPiece, 0, generation);
            std::vector<int> motif, call;
            int bars = 1;
            for (int i = 0; i < bars; ++i) {
                auto o = c.next();
                const auto& b = o.info;
                bars = b.pieceBars;
                if (generation >= StyleGeneration && b.section == 'o' && b.bar == b.bars - 1 &&
                    (std::string_view(id) == "pop" || std::string_view(id) == "rock"))
                    CHECK(b.harmony->at(0).root == b.home, "%s: nedohraný závěr", id);
                std::vector<int> line;
                for (auto& n : o.notes) if (n.ch / 2 == CLead) {
                    int at = (int)std::lround(96 * n.beat);
                    if (line.empty() || line.back() != at) line.push_back(at);
                    if (b.section == 'e' && b.bar == b.bars - 2 && !at) {
                        ++stats.endings;
                        stats.resolved += mod((int)n.key, 12) == b.home;
                    }
                }
                if (!b.bar && b.section == 's' && motif.size() >= 3) {
                    ++stats.solos;
                    stats.quotes += line.size() >= 3 && std::equal(motif.begin(), motif.begin() + 3, line.begin());
                }
                if (!std::strchr("abd", b.section)) continue;
                if (!b.bar && motif.empty()) motif = line;
                if (b.bar % 8 == 0) call = line;
                if (b.bar % 8 == 2 && call.size() >= 2 && line.size() >= 2) {
                    ++stats.phrases;
                    stats.echoes += call[0] == line[0] && call[1] == line[1];
                }
            }
        }
        return stats;
    };
    const auto old = listen(MixGeneration), now = listen(StyleGeneration);
    printf("  Odpovědi s rytmem otázky %d/%d → %d/%d, motiv v sóle %d/%d, návraty na tóniku %d/%d\n",
           old.echoes, old.phrases, now.echoes, now.phrases, now.quotes, now.solos, now.resolved, now.endings);
    CHECK(now.phrases > 250 && now.echoes > now.phrases * 0.65 &&
          now.echoes * old.phrases > old.echoes * now.phrases, "odpovědi ztratily rytmus otázky");
    CHECK(now.solos >= 20 && now.quotes > now.solos * 0.8, "sólo se nehlásí k tématu");
    CHECK(now.endings > 8 && now.resolved > now.endings * 0.85, "závěrečná melodie se nevrací na tóniku");
}
