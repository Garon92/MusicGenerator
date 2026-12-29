static void testReset() {
    // Reusing an instrument in another production must give it the
    // same balance as starting that score in an empty player.
    auto pass = [](const Settings& a, const Settings& b, int seed, int part, bool live) {
        auto channel = [&](const BarOut& bar) {
            for (auto& s : bar.sets) if (s.ch / 2 == part) return s;
            return ChannelSet{-1, -1};
        };
        Composer player(1, Mixed), fresh(1, Mixed);
        player.set(a);
        player.replay(seed, -1, FullIntro, 0, Mixed);
        auto before = channel(player.next());
        fresh.set(b);
        fresh.replay(seed, -1, FullIntro, 0, Mixed);
        auto expected = channel(fresh.next());
        if (before.patch < 0 || before.patch != expected.patch || before.bank != expected.bank || before.gain == expected.gain) return false;
        player.set(b);
        if (!live) player.replay(seed, -1, FullIntro, 0, Mixed);
        auto actual = channel(player.next());
        CHECK(actual.patch == expected.patch && actual.bank == expected.bank &&
              std::fabs(actual.gain - expected.gain) < 0.01f,
              "přechod %d neobnovil nastavení kanálu %d na %.2f dB", seed, part, expected.gain);
        return true;
    };
    // Takes the first songs that hand the same instrument over at another level.
    auto compare = [&](const Settings& a, const Settings& b, int part, bool live) {
        int found = 0;
        for (int seed = 1; seed <= 60 && found < 3; ++seed) found += pass(a, b, seed, part, live);
        CHECK(found == 3, "test přechodu potřebuje stejný nástroj s rozdílnou hlasitostí (kanál %d)", part);
    };
    auto metal = mixOf({{"metal", 1}});
    auto mixed = mixOf({{"metal", 99}, {"rock", 1}});
    mixed.morphBars = metal.morphBars = 1;
    compare(mixOf({{"minimal", 1}}), mixOf({{"classical", 1}}), CLead, false);
    compare(metal, mixOf({{"alternativemetal", 1}}), CComp, false);
    compare(metal, mixed, CKick, true);
    compare(mixed, metal, CKick, true);

    Composer synth(71);
    synth.set(mixOf({{"futurebass", 1}}));
    bool moving = false, stopped = false;
    for (auto bar = synth.next(); !bar.info.piece; bar = synth.next()) {
        for (auto& cmd : bar.autos) if (cmd.chan == CComp && cmd.kind == AutoKind::Wobble) {
            if (moving && cmd.value == 0) stopped = true;
            moving = cmd.value > 0;
        }
        if (bar.info.section == 'k' || bar.info.section == 'o' || bar.info.section == 'e')
            CHECK(!moving, "modulace akordů zůstala v taktu %d", bar.info.pieceBar);
    }
    CHECK(stopped, "po dropu se nezastavila modulace akordů");

    // The synthesised kit needs no files. The quiet mixer slots must
    // give their references back to the cache once the drums die away.
    Engine engine([](const std::string&){ return std::vector<uint8_t>{}; }, 44100, 1, 1);
    std::weak_ptr<Bank> kit;
    engine.onBar = [&](const BarOut& bar, int64_t) {
        for (auto& s : bar.sets) if (s.ch / 2 == CKick) kit = engine.store.get(s.bank);
    };
    float buffer[2048];
    engine.set(mixOf({{"techno", 1}}));
    engine.render(buffer, 1024);
    CHECK(kit.use_count() > 1, "bicí nebyly připojené");
    engine.set(mixOf({{"piano", 1}}));
    engine.skip();
    for (int i = 0; i < 300; ++i) engine.render(buffer, 1024);
    engine.store.idle();
    CHECK(kit.use_count() <= 1, "neaktivní kanál stále drží staré bicí v paměti");
}
