#pragma once

static void testMixer() {
    constexpr int rate = 48000, tick = 12 * kBlock; // one meter reading every 16 ms
    // Independent routing for the test-only solo bus, including the less
    // common instruments that don't have their own row in the player.
    auto mask = [](std::initializer_list<int> channels) {
        unsigned bits = 0;
        for (int c : channels) bits |= 1u << c;
        return bits;
    };
    const unsigned groups[] = {
        mask({CKick, CSnare, CHats, CCym, CPerc, CTimp}), mask({CBass}),
        mask({CComp, CComp2, CPad, CArp, CStab, CTex, CRiser, CImpact}), mask({CLead, CCounter})
    };
    struct Passage { const char* style; uint64_t seed; int bar; };
    const Passage passages[] = {{"film", 12, 23}, {"electro", 11, 7}, {"dubstep", 5, 12}};
    auto settings = [](Passage p) {
        Settings s = mixOf({{p.style, 1}});
        s.metre = 4;
        s.bpm = 200;
        s.traits[Energy] = s.traits[Melody] = s.traits[Density] = 1;
        return s;
    };
    auto jump = [&](Engine& e, Passage p) {
        e.replay(p.seed, 0, SkippedIntro, 200, {{0, settings(p)}}, 1, FormGeneration, p.bar);
    };

    // Measure the actual channel levels before the first automatic gain
    // adjustment at 400 ms. Together the three passages cover every channel.
    unsigned heard = 0;
    for (auto p : passages) {
        // The map describes written attacks, independent of the listener's mix.
        auto s = settings(p);
        Composer score(1);
        score.set(s);
        score.replay(p.seed, 0, SkippedIntro, 200, FormGeneration);
        auto map = Engine::map(p.seed, 0, SkippedIntro, 200, {{0, s}}, FormGeneration);
        CHECK(!map.empty(), "%s: chybí mapa skladby", p.style);
        for (size_t k = 0; k < map.size(); ++k) {
            unsigned channels = 0, parts = 0;
            for (const auto& n : score.next().notes) if (n.vel > 0) channels |= 1u << (n.ch / 2);
            for (int g = 0; g < 4; ++g) if (channels & groups[g]) parts |= 1u << g;
            CHECK(map[k].parts == parts, "%s: v taktu %zu ukazuje mapa skupiny %x místo %x", p.style, k, map[k].parts, parts);
        }

        constexpr int unity[] = {100, 100, 100, 100}, volume[] = {25, 55, 80, 150};
        auto play = [&](const int* levels, std::vector<float>& audio) {
            Engine e(reader(), rate, 1);
            if (levels) e.setLevels(levels[0], levels[1], levels[2], levels[3]);
            jump(e, p);
            std::array<float, ChanCount> peak{};
            for (int k = 0; k < 24; ++k) {
                e.render(audio.data() + k * 2 * tick, tick);
                Meter m;
                CHECK(e.at(e.position(), nullptr, &m), "chybí měřič mixu");
                for (int c = 0; c < ChanCount; ++c) peak[c] = std::max(peak[c], m.chan[c]);
            }
            return peak;
        };
        std::vector<float> original(24 * 2 * tick), audio(original.size());
        auto reference = play(nullptr, original);
        play(unity, audio);
        CHECK(original == audio, "%s: výchozí mix změnil vzorky zvuku", p.style);
        auto scaled = play(volume, audio);
        CHECK(original != audio, "%s: změna hlasitosti nemá vliv na zvuk", p.style);
        for (int c = 0; c < ChanCount; ++c) {
            if (reference[c] < 1e-6f) continue;
            heard |= 1u << c;
            for (int g = 0; g < 4; ++g) if (groups[g] & (1u << c)) {
                float pct = 100 * scaled[c] / reference[c];
                CHECK(std::fabs(pct - volume[g]) < 0.1f, "%s: kanál %d hraje na %.2f místo %d %%", p.style, c, pct, volume[g]);
            }
        }
    }
    CHECK(heard == (1u << ChanCount) - 1, "test mixu neobsáhl všechny kanály, zazněly %x", heard);

    // Isolate each group by channel number, then mute just its fader.
    // Repeat each jump to swap instrument slots. No dry signal or send
    // should escape, even at the first sample or after skipping a piece.
    for (int g = 0; g < 4; ++g) {
        Engine e(reader(), rate, 1);
        e.solo(groups[g]);
        e.setLevels(g == 0 ? 0 : 100, g == 1 ? 0 : 100, g == 2 ? 0 : 100, g == 3 ? 0 : 100);
        unsigned slots[2]{};
        e.onBar = [&](const BarOut& bar, int64_t) {
            for (const auto& n : bar.notes) slots[n.ch % 2] |= 1u << (n.ch / 2);
        };
        std::vector<float> audio(2 * rate * 6 / 5);
        auto silence = [&] {
            int frames = e.position() ? rate * 6 / 5 : rate / 2; // half a second into each bar
            e.render(audio.data(), frames);
            CHECK(std::all_of(audio.begin(), audio.begin() + 2 * frames, [](float v) { return v == 0; }),
                  "po ztlumení skupiny %d zní nástroj nebo jeho efekt", g);
            Meter m;
            Mark mark;
            CHECK(e.at(e.position(), &mark, &m) && *std::max_element(std::begin(m.chan), std::end(m.chan)) == 0,
                  "po ztlumení skupiny %d zůstal aktivní měřič", g);
            return mark.info;
        };
        for (auto p : passages) for (int repeat = 0; repeat < 2; ++repeat) {
            jump(e, p);
            auto info = silence();
            CHECK(info.seed == p.seed && info.pieceBar == p.bar, "%s: mix minul cílový takt", p.style);
        }
        CHECK((slots[0] & slots[1] & groups[g]) == groups[g], "skupina %d nehrála v obou slotech", g);
        e.skip();
        auto next = silence();
        CHECK(next.generation == CurrentGeneration && next.pieceBar == 0 && next.startMode == SkippedIntro,
              "mix nepřešel na novou skladbu");
        e.solo(0);
        jump(e, passages[1]);
        e.render(audio.data(), (int)audio.size() / 2);
        CHECK(listen(audio, rate).peak > 0.01, "po ztlumení skupiny %d zmlkly i ostatní nástroje", g);
    }

    // Raise and lower a sustained pad. Measure before the shared effects,
    // since reverb may outlast the direct sound.
    Engine e(reader(), rate, 1);
    Settings ambient = mixOf({{"ambient", 1}});
    ambient.key = 0; ambient.metre = 4; ambient.bpm = 60;
    e.replay(Composer(1).seedOf(0), 0, FirstPiece, 60, {{0, ambient}}, 1, FormGeneration);
    e.solo(1u << CPad);
    e.setLevels(0, 0, 0, 0);
    std::vector<float> audio(64 * 2 * tick);
    auto renderTicks = [&](int from, int to) { e.render(audio.data() + 2 * from * tick, (to - from) * tick); };
    renderTicks(0, 40);
    CHECK(std::all_of(audio.begin(), audio.begin() + 2 * 40 * tick, [](float v) { return v == 0; }),
          "mix neztichl od prvního vzorku");
    e.setLevels(100, 100, 100, 100);
    renderTicks(40, 51);
    e.setLevels(0, 0, 0, 0);
    renderTicks(51, 64);
    auto pad = [&](int k) { Meter m; e.at(k * tick, nullptr, &m); return m.chan[CPad]; };
    Sound fade = listen(audio, rate);
    CHECK(fade.finite && fade.peak > 0.01 && fade.jump < 0.25 * fade.peak &&
          pad(41) > 0 && pad(41) < pad(42) && pad(41) < 0.6f * pad(44) &&
          pad(52) > pad(54) && pad(54) > pad(60) && pad(60) < 0.0001f,
          "mix se nevrátil nebo neplynule přepnul hlasitost");

    // Change direction before a ramp ends and between render blocks.
    Engine fast(reader(), rate, 1);
    jump(fast, passages[1]);
    constexpr int chunk = 257, changes = 200;
    audio.resize(2 * (changes * chunk + rate * 4));
    for (int i = 0; i < changes; ++i) {
        fast.setLevels(i % 2 ? 0 : 150, i % 3 ? 75 : 0, i % 4 ? 150 : 50, i % 5 ? 150 : 0);
        fast.render(audio.data() + 2 * i * chunk, chunk);
    }
    fast.setLevels(150, 150, 150, 150);
    fast.render(audio.data() + 2 * changes * chunk, 4 * rate);
    Sound loud = listen(audio, rate);
    CHECK(loud.finite && loud.peak > 0.1 && loud.peak <= 0.895, "po rychlých změnách mixu špička %.3f", loud.peak);
}
