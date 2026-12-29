static void testRecital() {
    int broken = 0, unison = 0, trills = 0, swell = 0, inner = 0, interlock = 0;
    for (auto style : {"classical", "baroque", "film", "piano", "minimal"}) {
        std::string_view id(style);
        for (int metre : {3, 4, 5, 6, 7}) {
            Settings s = mixOf({{style, 1}});
            s.metre = metre;
            s.swing = 0;
            for (int seed : {7, 28}) {
                Composer c(seed, bandOf(style));
                c.set(s);
                float carry = 0;
                for (int bar = 0; bar < 70; ++bar) {
                    auto o = c.next();
                    std::map<float,int> keys, upper;
                    bool lower = false;
                    for (auto& n : o.notes) {
                        auto ch = n.ch/2;
                        carry = std::max(carry, n.beat+n.dur);
                        CHECK(n.beat >= 0 && n.beat < o.beats && n.dur > 0 && n.vel > 0 && n.vel <= 1,
                              "%s: nota mimo takt nebo dynamiku, takt %d, metrum %d", style, bar, metre);
                        if (id == "piano") {
                            CHECK(o.info.patch[ch] == patchIndex("piano"), "jiný nástroj v sólovém klavíru");
                            if (ch == CLead) {
                                CHECK(n.key >= 62, "pravá ruka zasahuje do levé ruky");
                                if (++upper[n.beat] == 2) ++inner;
                            }
                        }
                        if (id == "baroque") {
                            if (ch == CLead && n.dur < 0.20f) ++trills;
                            if (ch == CBass) for (auto& key : o.notes)
                                if (key.ch/2 == CComp && key.beat == n.beat && mod((int)(key.key-n.key),12) == 0) ++unison;
                        }
                        if (id == "classical" && ch == CComp) keys[n.beat] = (int)n.key;
                        if (id == "film" && ch == CComp && n.swell > 0.3f) ++swell;
                        if (id == "minimal" && ch == CComp) lower = true;
                        if (id == "minimal" && ch == CArp && std::fmod(n.beat,0.5f) == 0.25f && lower) ++interlock;
                    }
                    if (keys.count(0) && keys.count(0.5f) && keys.count(1) && keys.count(1.5f) &&
                        keys[0] < keys[1] && keys[1] < keys[0.5f] && keys[0.5f] == keys[1.5f]) ++broken;
                    CHECK(carry > 0.4f*o.beats || (o.info.section == 'e' && o.info.bar == o.info.bars-1),
                          "%s: prázdný takt %d, metrum %d", style, bar, metre);
                    carry -= o.beats;
                }
            }
        }
    }
    printf("  %d rozkladů, %d souher continua, %d ozdobných tónů, %d nástupů žesťů, %d vnitřních hlasů, %d protidob\n",
           broken, unison, trills, swell, inner, interlock);
    CHECK(broken > 50 && unison > 100 && trills > 5 && swell > 50 && inner > 10 && interlock > 100,
          "klasické styly přišly o charakteristickou sazbu");
}
