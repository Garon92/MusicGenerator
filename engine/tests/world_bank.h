// Verify the audio as well as the score. Different MIDI keys for two tabla
// strokes are useful only if the decoded notes actually sound in tune.
static void testWorldBank() {
    using sampleTests::rms;
    for (const char* name : {"sitar", "tanpura", "oud", "guitarra_pt", "cavaquinho", "perc"}) {
        int id = patchIndex(name);
        auto bank = decodeBank(name, reader()(std::string(name) + ".mgi"));
        CHECK(bank && id >= 0, "chybí nástroj %s", name);
        if (!bank || id < 0) continue;
        const auto& p = patches()[id];
        bool drums = bank->name == "perc";
        for (int sr : {44100, 48000}) {
            sampleTests::Player player{bank, p, sr};
            for (int key = drums ? 90 : p.lo; key <= (drums ? 117 : p.hi); ++key) {
                auto strike = [&](int velocity, int turn) {
                    Voice v = player.note(key, velocity, turn);
                    return player.render(v, 210);
                };
                auto x = strike(91, 0), y = strike(91, 1);
                CHECK(rms(x) > .001 && rms(y) > .001 && rms(x, y) > .001,
                      "%s %d Hz, tón %d bez druhého úhozu", name, sr, key);
                if (!drums) {
                    auto z = bank->find(key, 60, 0), loud = bank->find(key, 97, 0);
                    CHECK(z && loud && z->start != loud->start && rms(strike(60, 0)) > .0005,
                          "%s %d Hz, tón %d nemá dvě dynamiky", name, sr, key);
                } else if (key >= 94) {
                    // Ignore the unpitched finger contact. Compare the
                    // intended ringing partial with both adjacent semitones.
                    auto energy = [&](int midi) {
                        double phase = 2*kPi*midiToHz((float)midi)/sr, c = 0, s = 0;
                        for (int i = sr*5/100; i < (int)x.size()/2; i++) {
                            c += x[i]*std::cos(i*phase);
                            s += x[i]*std::sin(i*phase);
                        }
                        return c*c + s*s;
                    };
                    int midi = 57 + key - 94;
                    CHECK(energy(midi) > std::max(energy(midi-1), energy(midi+1)),
                          "tabla %d Hz, tón %d rezonuje mimo ladění", sr, key);
                }
            }
        }
    }
    for (const char* style : {"hindustaniclassical", "filmi", "arabpop", "turkishpop", "pagode", "flamenco", "fado"}) {
        std::string_view id = style;
        bool indian = id == "hindustaniclassical";
        std::set<int> keys;
        std::set<std::string_view> heard;
        int slides = 0;
        for (int seed = 0; seed < 12; ++seed) {
            Composer player(975731 + seed*7919);
            auto settings = mixOf({{style, 1}});
            settings.key = seed;
            player.set(settings);
            for (auto bar = player.next(); bar.info.piece == 0; bar = player.next()) {
                for (const auto& note : bar.notes) {
                    int ch = note.ch/2, key = (int)note.key;
                    int patch = bar.info.patch[ch];
                    if (patch < 0) continue;
                    std::string_view instrument = patches()[patch].id;
                    heard.insert(instrument);
                    if (instrument.starts_with("sitar") && note.slide < 0 && note.legato > .8f) ++slides;
                    if (indian && instrument.starts_with("tanpura")) {
                        int offset = mod(key - bar.info.home, 12);
                        CHECK(offset == 0 || offset == 7, "tanpúra změnila ladění v taktu %d", bar.info.pieceBar);
                    }
                    if (ch != CPerc) continue;
                    keys.insert(key);
                    if (key >= 94 && key <= 117)
                        CHECK(mod(key-94+9, 12) == bar.info.home, "%s neladí s tablou", style);
                    if (indian) {
                        CHECK(bar.info.section != 'i', "tabla nastoupila už v úvodu");
                        // Sixteen beats fill four bars of the first composition, two bars of the fast ones. The three times
                        // repeated phrase in front of a new cycle may cross the empty quarter.
                        const auto& at = bar.info;
                        const bool closing = at.bar%8 == 7 || at.bar + 1 >= at.bars || at.section == 'e';
                        const bool khali = at.section == 'a' ? at.bar%4 == 2 : at.bar%2 == 1 && note.beat < 1.9f;
                        CHECK(!khali || closing || key > 92, "basový buben tabla hraje přes khálí");
                    }
                }
            }
        }
        if (indian || id == "filmi") {
            CHECK((heard.count("sitar") || heard.count("sitar_live")) && slides && keys.count(90) && keys.count(91) && keys.count(93),
                  "%s chybí vytažení struny nebo změna úderu tabla", style);
            if (indian) CHECK(heard.count("tanpura_live"), "chybí držená tónika tanpúry");
        } else if (id == "arabpop" || id == "turkishpop") {
            CHECK((heard.count("oud") || heard.count("saz")) && keys.count(65) && keys.count(66), "%s chybí loutna a darbuka", style);
        } else if (id == "pagode") CHECK(heard.count("cavaquinho"), "pagode bez cavaquinha");
        else if (id == "fado") CHECK(heard.count("guitarra_pt") && keys.empty(), "fado bez portugalské kytary nebo s bicími");
        else CHECK(keys.count(33) && keys.count(34), "chybí obě polohy úhozu cajónu");
    }
}
