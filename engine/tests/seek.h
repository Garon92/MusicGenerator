// The reference composer plays from the beginning, without using the map or the seek path.
static void seekTests() {
    Settings a = mixOf({{"rock", 1}}), b = mixOf({{"synthwave", 1}});
    Settings c = mixOf({{"chiptune", 1}}), d = mixOf({{"piano", 1}});
    a.metre = 6; a.bpm = 145;
    b.key = 7; b.bpm = 160; b.morphBars = 8;
    c.key = 1; c.bpm = 135; c.morphBars = 2;
    d.key = 8; d.bpm = 125;
    const Timeline score{{0, a}, {4, b}, {12, c}, {16, d}};
    constexpr uint64_t seed = 1701;
    constexpr int key = 3, sr = 48000;
    constexpr double tempo = 137.25;
    for (int generation = ClassicGeneration; generation <= CurrentGeneration; ++generation) {
        Composer composer(13);
        composer.set(a);
        composer.replay(seed, key, FirstPiece, tempo, generation);
        std::vector<BarOut> ref;
        int length = 1;
        for (int k = 0; k < length; ++k) {
            for (const Cue& cue : score) if (k && k == cue.bar) composer.set(cue.settings);
            ref.push_back(composer.next());
            length = ref.back().info.pieceBars;
        }
        auto plan = Engine::map(seed, key, FirstPiece, tempo, score, generation);
        CHECK((int)plan.size() == length && length > 18, "mapa má %zu taktů místo %d", plan.size(), length);
        if ((int)plan.size() != length || length <= 18) continue;
        for (int k = 0; k < length; ++k) {
            const auto& p = plan[k];
            const auto& r = ref[k];
            float activity = 0;
            for (const auto& note : r.notes) activity += note.vel * note.vel;
            CHECK(r.info.generation == generation && std::fabs(p.activity - activity / r.beats) < 1e-5f &&
                  p.section == r.info.section && p.bar == r.info.bar && p.energy == r.info.energy && p.bpm == r.bpm &&
                  std::fabs(p.seconds - r.beats * 60.0 / r.bpm) < 1e-8, "verze %d, chybná mapa v taktu %d", generation, k);
        }

        auto jump = [&](int requested, int until, bool edit = false, bool immediate = false) {
            Engine e(reader(), sr, 29);
            int first = std::clamp(requested, 0, length - 1), next = first;
            Mark start;
            e.onBar = [&](const BarOut& bar, int64_t frame) {
                if (next > until) return;
                int k = next++;
                Mark m;
                CHECK(e.at(frame, &m, nullptr) && m.frame == frame && m.timeline, "chybí značka po skoku na %d", requested);
                if (k == length) {
                    CHECK(bar.info.seed != seed && bar.info.pieceBar == 0 && bar.info.startMode == FullIntro &&
                          bar.info.generation == CurrentGeneration && m.info.generation == CurrentGeneration &&
                          m.cue == 0 && m.timeline && m.timeline->size() == 1 && m.timeline->front().settings.styles == d.styles,
                          "verze %d, po skoku na konec nezačala další skladba", generation);
                    return;
                }
                CHECK(bar.info.pieceBar == k && m.info.pieceBar == k && m.startKey == key && m.info.generation == generation,
                      "skok na %d, chybná pozice, verze nebo výchozí tónina v taktu %d", requested, k);
                if (edit && k > first) {
                    CHECK(m.revision == 42 && m.cue == 3 && m.timeline && m.timeline->size() == 4 &&
                          m.timeline->back().bar == first + 1 && m.timeline->back().settings.styles == b.styles &&
                          (k < 16 || bar.info.home == b.key), "po skoku se vrátila nahrazená změna v taktu %d", k);
                    return;
                }
                CHECK(m.revision == 41 && m.cue == (k < 4 ? 0 : k < 12 ? 1 : k < 16 ? 2 : 3) &&
                      m.timeline && m.timeline->size() == score.size(), "chybná změna po skoku v taktu %d", k);
                if (k != first) {
                    CHECK(sameMusic(ref[k], bar), "verze %d, po skoku jiná hudba v taktu %d", generation, k);
                    return;
                }
                start = m;
                // A held note may need a fresh attack at zero. Keep every original attack, including duplicates.
                BarOut played = bar;
                played.notes.clear();
                auto extra = bar.notes;
                for (const auto& n : ref[k].notes) {
                    auto it = std::find_if(extra.begin(), extra.end(), [&](const NoteOut& x) {
                        return x.ch / 2 == n.ch / 2 && x.key == n.key && x.beat == n.beat && x.dur == n.dur && x.vel == n.vel;
                    });
                    if (it != extra.end()) { played.notes.push_back(*it); extra.erase(it); }
                }
                CHECK(frame == 0 && sameMusic(ref[k], played) &&
                      std::all_of(extra.begin(), extra.end(), [](const NoteOut& n) { return n.beat == 0 && n.dur > 0; }),
                      "verze %d, skok na %d změnil cílový takt %d", generation, requested, k);
                if (edit && !immediate) e.set(b, 42);
            };
            auto stale = e.reserveJump();
            auto ticket = e.reserveJump();
            e.replay(seed, key, FirstPiece, tempo, score, 41, generation, requested, ticket);
            e.replay(seed, key, FirstPiece, tempo, score, 43, generation, 5, stale);
            if (immediate) e.set(b, 42);
            std::vector<float> audio(sr);
            e.render(audio.data(), sr / 2);
            auto sound = listen(audio, sr);
            CHECK(sound.finite && sound.peak > 0.001 && sound.peak <= 0.895, "po skoku na %d je ticho nebo přebuzení", requested);
            for (int i = 0; i < 60 && next <= until; ++i) e.render(audio.data(), sr / 2);
            CHECK(next > until && start.timeline && start.timeline->size() == score.size() && start.timeline->back().bar == 16,
                  "po skoku na %d chybí pokračování nebo se přepsala původní časová osa", requested);
        };
        jump(9, 18);                 // in a morph, with two more changes ahead
        jump(12, 17, true);          // exactly on a cue, then replace the next one
        jump(13, 17, true, true);    // edit while the jump is still waiting for a downbeat
        jump(-5, 0);
        jump(length + 10, length);   // held ending, then a new piece

        Engine e(reader(), sr, 29);
        e.replay(seed, key, FirstPiece, tempo, score, 41, generation, 9);
        auto stale = e.reserveJump();
        e.skip();
        e.replay(seed, key, FirstPiece, tempo, score, 42, generation, 12, stale);
        float frame[2];
        e.render(frame, 1);
        Mark m;
        CHECK(e.at(0, &m, nullptr) && m.info.seed != seed && m.info.pieceBar == 0 && m.info.generation == CurrentGeneration &&
              m.timeline && m.timeline->front().settings.styles == b.styles,
              "po přeskočení se vrátil starý skok nebo nesprávné nastavení");
    }
}
