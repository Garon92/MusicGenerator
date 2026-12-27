#pragma once

static void radioTests() {
    Settings a = mixOf({{"chiptune", 1}}), b = mixOf({{"techno", 1}}), c = mixOf({{"dnb", 1}});
    for (auto s : {&a, &b, &c}) { s->bpm = 200; s->metre = 3; }
    constexpr int rate = 24000;
    constexpr uint64_t root = 123;
    Engine e(reader(), rate, root);
    std::vector<float> audio(rate / 2);
    std::vector<BarOut> bars;
    Mark m;
    e.onBar = [&](const BarOut& bar, int64_t frame) {
        bars.push_back(bar);
        CHECK(e.at(frame, &m, nullptr) && m.timeline && m.frame == frame, "chybí značka rádia");
    };
    auto next = [&] {
        size_t n = bars.size();
        for (int i = 0; i < 80 && bars.size() == n; ++i) e.render(audio.data(), rate / 4);
        CHECK(bars.size() == n + 1, "nepřišel další takt rádia");
    };

    // The next request comes three bars after the revision was composed.
    // The interval must stay at eight bars and old marks must stay immutable.
    e.set(a, 1);
    e.planRadio(c, 99, 32);
    e.planRadio(b, 2, 8);
    Mark first;
    for (int k = 0; k <= 25; ++k) {
        next();
        if (k == 0) first = m;
        if (k == 8) e.planRadio(b, 2, 0); // already in the output buffer
        if (k == 11) e.planRadio(c, 3, 8);
        if (k == 19) e.planRadio(a, 4, 8);
        int left = k < 8 ? 8 - k : k >= 11 && k < 16 ? 16 - k : k >= 19 && k < 24 ? 24 - k : -1;
        CHECK(!e.busy() && e.radioLeft() == left, "v taktu %d zbývá %d místo %d", k, e.radioLeft(), left);
        CHECK(m.revision == 1 + k / 8 && m.cue == k / 8 && m.timeline &&
              (int)m.timeline->size() == m.cue + 1 && m.timeline->back().bar == k / 8 * 8,
              "rádio v taktu %d posunulo nebo předčasně zapsalo změnu", k);
    }
    CHECK(first.timeline && first.timeline->size() == 1, "rádio přepsalo starší značku");
    if (!m.timeline || m.timeline->size() != 4) return;
    auto score = *m.timeline;
    auto seed = m.info.seed;
    CHECK(score[1].settings.styles == b.styles && score[2].settings.styles == c.styles &&
          score[3].settings.styles == a.styles, "rádio uložilo nesprávné styly");
    e.replay(seed, m.startKey, m.info.startMode, m.info.startBpm, score, 5);
    for (int k = 0; k <= 25; ++k) {
        next();
        CHECK(m.revision == 5 && sameMusic(bars[k], bars.back()), "záznam rádia změnil hudbu v taktu %d", k);
    }

    // Start eight bars before the end. Warm the destination kit with the
    // following seed, then enter on bar zero with just one initial cue.
    e.replay(seed, m.startKey, m.info.startMode, m.info.startBpm, score, 6, CurrentGeneration, m.info.pieceBars - 8);
    next();
    e.planRadio(b, 7, 8);
    for (int k = 1; k < 8; ++k) {
        next();
        CHECK(m.revision == 6 && e.radioLeft() == 8 - k, "rádio ztratilo plán v závěru skladby");
        if (k == 5) {
            e.store.idle();
            uint64_t upcoming = Composer(root).seedOf(m.info.piece + 1);
            for (auto& bank : Composer::banks(b, upcoming))
                CHECK(e.store.get(bank), "chybí předem připravená banka %s další skladby", bank.c_str());
        }
    }
    next();
    CHECK(m.info.pieceBar == 0 && m.info.startMode == FullIntro && m.revision == 7 &&
          m.timeline && m.timeline->size() == 1 && m.timeline->front().settings.styles == b.styles,
          "rádio nepřešlo na začátku následující skladby");

    // A skip moves the destination by two bars relative to the phrase grid.
    // The first complete boundary on or after the target is bar eight there.
    e.planRadio(c, 8, 8);
    next();
    e.skip();
    for (int k = 0; k <= 8; ++k) {
        next();
        CHECK(m.info.startMode == SkippedIntro && m.info.pieceBar == k && m.revision == (k == 8 ? 8 : 7) &&
              e.radioLeft() == (k == 8 ? -1 : 8 - k),
              "přeskočení zrušilo nebo posunulo rádio mimo frázi v taktu %d", k);
    }

    e.planRadio(a, 9, 64);
    e.planRadio(b, 10, 0);
    CHECK(e.radioLeft() == 0 && !e.busy(), "okamžitá výměna zůstala za původním plánem");
    next();
    CHECK(m.revision == 10 && m.info.pieceBar == 9, "okamžitá změna čekala na frázi");
    for (int k = 0; k < 3; ++k) next();
    e.planRadio(c, 11, 0);
    CHECK(e.cancelRadio(), "rádio neoznámilo zrušení čekající změny");
    next();
    CHECK(e.radioLeft() == -1 && m.revision == 10, "po vypnutí rádia se ozvala zrušená změna");
    e.planRadio(a, 12, 8);
    CHECK(e.radioLeft() >= 8, "vypnutí rádia nezrušilo předchozí počítadlo");
    e.set(c, 13);
    next();
    CHECK(m.revision == 13 && e.radioLeft() == -1, "ruční změna neměla přednost");
    for (int generation = ClassicGeneration; generation <= CurrentGeneration; ++generation) {
        e.planRadio(a, 14, 0);
        e.replay(seed, 0, FirstPiece, 200, score, 15, generation, 6);
        next();
        CHECK(e.radioLeft() == -1 && m.revision == 15 && m.info.pieceBar == 6, "skok nezrušil rádio");
        e.planRadio(b, 16, 0);
        next();
        CHECK(!e.cancelRadio(), "rádio zrušilo již složenou změnu");
        next();
        CHECK(m.info.generation == generation && m.revision == 16 && m.cue == 1 &&
              m.timeline && m.timeline->size() == 2 && m.timeline->back().bar == 7,
              "rádio změnilo verzi %d nebo vrátilo starý průběh skladby", generation);

        // The last bar still belongs to the recording. The radio change on
        // the next downbeat starts a fresh piece with the current composer.
        e.replay(seed, 0, FirstPiece, 200, score, 17, generation, m.info.pieceBars - 1);
        next();
        CHECK(m.info.generation == generation && m.info.pieceBar == m.info.pieceBars - 1,
              "rádio nezachovalo verzi %d až do posledního taktu", generation);
        e.planRadio(c, 18, 0);
        next();
        CHECK(m.info.generation == CurrentGeneration && m.info.pieceBar == 0 && m.info.startMode == FullIntro &&
              m.revision == 18 && m.cue == 0 && m.timeline && m.timeline->size() == 1 &&
              m.timeline->front().settings.styles == c.styles, "rádio po verzi %d nezačalo novou skladbu", generation);
    }

    // No loader can finish a bank. A live player still has to make progress,
    // stay responsive to cancellation and keep the edit out of the recording.
    Engine waiting(reader(), rate, root, 0);
    waiting.slack = [] { return 0.5; };
    waiting.set(a, 1);
    waiting.planRadio(b, 2, 8);
    for (int i = 0; i < 36; ++i) waiting.render(audio.data(), rate / 4);
    CHECK(waiting.at(waiting.position(), &m, nullptr) && m.info.pieceBar >= 8 && m.revision == 1 &&
          m.timeline && m.timeline->size() == 1 && waiting.radioLeft() == 0 && !waiting.busy() &&
          waiting.cancelRadio(), "načítání rádia zablokovalo přehrávač nebo předčasně změnilo průběh");
}
