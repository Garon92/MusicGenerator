// Compare the chart with a replay from the beginning and the notes played by
// the pad. Its attacks follow the harmony even when swing delays an offbeat.
static void testCharts() {
    constexpr double tempo = 118.25;
    CHECK(Engine::chordChart(1, 2, SkippedIntro, tempo, {}, CurrentGeneration).empty(), "akordy bez záznamu");
    auto same = [](const ChordChange& a, const ChordChange& b) {
        return a.phase == b.phase && a.root == b.root && a.bass == b.bass && a.mask == b.mask &&
               a.sharps == b.sharps && a.name == b.name;
    };
    for (int gen = ClassicGeneration; gen <= CurrentGeneration; ++gen) for (int metre : {6, 7}) {
        Settings a = mixOf({{"ambient", 1}});
        a.metre = metre; a.key = 2; a.mode = Ionian; a.bpm = 120;
        a.swing = gen == PhraseGeneration ? 0.f : 1.f;
        a.traits[Energy] = a.traits[Density] = a.surprise = 1;
        a.traits[Harmony] = 0;
        a.band[BandHarmony] = styleIndex("chiptune");
        Settings b = a;
        b.key = 5; b.mode = Aeolian; b.bpm = 155; b.morphBars = 4;
        b.traits[Harmony] = 0.8f;
        b.band[BandHarmony] = styleIndex("jazzballad");
        Timeline score{{0, a}, {9, b}};
        // A song whose eighth bar goes from D to A. Since LineUpGeneration its number depends on who plays.
        uint64_t seed = 1;
        auto eighth = [&] {
            const auto chart = Engine::chordChart(seed, a.key, SkippedIntro, tempo, score, gen);
            if (chart.size() <= 12 || chart[7].changes.size() != 2 || chart[7].changes[0].name != "D" || chart[7].changes[1].name != "A") return false;
            Composer c(123);
            c.set(a);
            c.replay(seed, a.key, SkippedIntro, tempo, gen);
            for (int k = 0; k < 7; ++k) c.next();
            unsigned held = 0;
            for (const auto& n : c.next().notes) if (n.ch / 2 == CPad) held |= 1u << mod((int)std::lround(n.key), 12);
            return held == (chart[7].changes[0].mask | chart[7].changes[1].mask);
        };
        while (gen >= LineUpGeneration && seed < 400 && !eighth()) ++seed;
        auto chart = Engine::chordChart(seed, a.key, SkippedIntro, tempo, score, gen);
        auto map = Engine::map(seed, a.key, SkippedIntro, tempo, score, gen);
        CHECK(chart.size() == map.size() && chart.size() > 12, "verze %d, %d/8: délka akordů neodpovídá mapě", gen, metre);
        if (chart.size() != map.size() || chart.size() <= 12) continue;

        Composer composer(123);
        composer.set(a);
        composer.replay(seed, a.key, SkippedIntro, tempo, gen);
        unsigned attack[2]{};
        for (int k = 0; k < (int)chart.size(); ++k) {
            if (k == 9) composer.set(b);
            auto music = composer.next();
            const auto& info = music.info;
            const auto& bar = chart[k];
            CHECK(info.pieceBars == (int)chart.size() && info.pieceBar == k && map[k].bpm == music.bpm &&
                  bar.metre == metre && info.harmony && info.harmony->metre == metre && !bar.changes.empty() &&
                  std::equal(bar.changes.begin(), bar.changes.end(), info.harmony->changes.begin(), info.harmony->changes.end(), same),
                  "verze %d, %d/8: jiný takt nebo akordy při přehrání v taktu %d", gen, metre, k);
            if (bar.changes.empty()) continue;
            CHECK(bar.changes.front().phase == 0 && bar.at(0).name == info.chord && &bar.at(1) == &bar.changes.back(),
                  "chybné okraje taktu %d", k);
            for (size_t j = 0; j < bar.changes.size(); ++j) {
                const auto& c = bar.changes[j];
                CHECK(c.phase < 1 && &bar.at(c.phase) == &c &&
                      (!j || &bar.at(std::nextafter(c.phase, 0.f)) == &bar.changes[j - 1]),
                      "verze %d, %d/8: chybná hranice akordu %zu v taktu %d", gen, metre, j, k);
                CHECK(c.root >= 0 && c.root < 12 && c.bass >= 0 && c.bass < 12 && c.mask < 4096 &&
                      (c.mask & (1u << c.root)) && (c.mask & (1u << c.bass)) &&
                      c.sharps == sharpKey(info.key, (Mode)info.mode) && c.name.starts_with(noteName(c.root, c.sharps)),
                      "chybný zápis akordu %s v taktu %d", c.name.c_str(), k);
            }
            if (k == 12) CHECK(info.key == b.key && info.mode == b.mode && !bar.at(0).sharps, "chybí změna do f moll");
            for (const auto& n : music.notes) {
                if (n.ch / 2 == CBass && n.beat == 0 && info.section != 'e')
                    CHECK(mod((int)std::lround(n.key), 12) == bar.at(0).bass, "jiný bas akordu v taktu %d", k);
                if (n.ch / 2 != CPad) continue;
                float phase = n.beat / music.beats;
                const auto& c = bar.at(phase);
                unsigned pitch = 1u << mod((int)std::lround(n.key), 12);
                CHECK(c.phase == phase && (c.mask & pitch), "verze %d, %d/8: tón %.0f v taktu %d mimo %s", gen, metre, n.key, k, c.name.c_str());
                if (k == 7) attack[phase > 0] |= pitch;
            }
        }

        // D -> A. Classic splits 6/8 at beat 2, later versions at the second
        // dotted quarter; in 7/8 the boundary is four eighths into the bar.
        const auto& changes = chart[7].changes;
        float split = metre == 7 ? 4.f / 7 : gen == ClassicGeneration ? 2.f / 3 : (1.5f + a.swing / 6) / 3;
        CHECK(changes.size() == 2 && std::fabs(changes[1].phase - split) < 1e-6f &&
              changes[0].name == "D" && changes[1].name == "A" &&
              attack[0] == changes[0].mask && attack[1] == changes[1].mask,
              "verze %d, %d/8: nesouhlasí změna D na A s doprovodem", gen, metre);
        if (gen != CurrentGeneration || changes.size() != 2) continue;

        Engine engine(reader(), 24000, 13);
        engine.replay(seed, a.key, SkippedIntro, tempo, score, 1, gen, 7);
        float sample[2];
        engine.render(sample, 1);
        Mark m;
        CHECK(engine.at(0, &m, nullptr) && m.info.pieceBar == 7 && m.info.harmony &&
              same(m.info.harmony->at(0), changes[0]) && same(m.info.harmony->at(changes[1].phase), changes[1]),
              "%d/8: chybí akordy u přehrávacího kurzoru po skoku", metre);
    }
}
