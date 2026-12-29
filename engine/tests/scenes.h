// The written scores: what a genre brings with it must exist, and nothing of it may reach older pieces.
static double levelAt(const Contour& shape, bool steady, float hz, float from, float to) {
    // A steady tone through the shaper, compared with the same tone untouched.
    constexpr float sr = 48000;
    Mould m;
    m.start(&shape, steady, sr);
    double in = 0, out = 0;
    for (int at = 0; at < (int)(to * sr); at += 16) {
        float x[16], y[16];
        for (int i = 0; i < 16; ++i) x[i] = y[i] = std::sin(2 * kPi * hz * (float)(at + i) / sr);
        m.run(y, nullptr, 16, (float)(at + 16) / sr);
        if ((float)at / sr >= from) for (int i = 0; i < 16; ++i) in += x[i] * x[i], out += y[i] * y[i];
    }
    return 10 * std::log10(out / in);
}
static void testShaper() {
    const Contour flat{};
    for (float hz : {45.f, 80.f, 110.f, 170.f, 250.f, 420.f, 700.f, 1200.f, 2000.f, 3300.f, 5000.f, 9000.f, 14000.f}) {
        const double db = levelAt(flat, false, hz, .15f, .3f);
        CHECK(std::fabs(db) < 3, "prázdný tvar mění %.0f Hz o %.1f dB", hz, db);  // the bands overlap a little at the edges
    }
    // One band leaves its neighbours alone, and only at its own moment of the stroke.
    const float middle[] = {60, 165, 420, 1180, 3150, 9000};
    for (int band = 0; band < 6; ++band) {
        Contour cut{};
        for (int row = 2; row < 5; ++row) cut[row][band] = -15;
        for (int b = 0; b < 6; ++b) {
            const double late = levelAt(cut, false, middle[b], .2f, .35f);
            if (b == band) CHECK(late < -9.5, "pásmo %d ztichlo jen o %.1f dB", band, late);
            else CHECK(late > -4 && late < 2, "pásmo %d mění sousední %d o %.1f dB", band, b, late);
        }
    }
    Contour open{};
    for (int row = 2; row < 5; ++row) for (auto& v : open[row]) v = -20;
    CHECK(std::fabs(levelAt(open, true, 9000, .2f, .4f)) < 1, "otevřený činel nedozní");
}
static void testMaster() {
    // Density and warmth: untouched at zero, and at full strength a mix keeps its level and stays finite.
    constexpr float sr = 48000;
    constexpr int blocks = 3 * 48000 / kBlock;
    auto song = [&](int block, float* left, float* right) {
        for (int i = 0; i < kBlock; ++i) {
            const float t = (float)(block * kBlock + i) / sr, beat = t * 2 - std::floor(t * 2);
            const float hit = std::exp(-14 * beat), bed = .12f * (std::sin(2 * kPi * 220 * t) + std::sin(2 * kPi * 331 * t) + .5f * std::sin(2 * kPi * 5200 * t));
            left[i] = .5f * hit * std::sin(2 * kPi * 62 * t) + bed;
            right[i] = .5f * hit * std::sin(2 * kPi * 62 * t) + .8f * bed;
        }
    };
    auto run = [&](const std::array<float, 3>& want, float warm) {
        Press press;
        Warmth warmth;
        press.init(sr);
        warmth.init(sr);
        double in = 0, out = 0, apart = 0;
        for (int block = 0; block < blocks; ++block) {
            float a[2][kBlock], b[2][kBlock];
            song(block, a[0], a[1]);
            std::memcpy(b, a, sizeof a);
            press.run(b[0], b[1], kBlock, want.data());
            warmth.run(b[0], b[1], kBlock, warm);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i) {
                CHECK(std::isfinite(b[c][i]) && std::fabs(b[c][i]) < 3, "zahuštění %.1f a teplo %.1f vyrobily %f", want[1], warm, b[c][i]);
                apart = std::max(apart, (double)std::fabs(b[c][i] - a[c][i]));
                if (block * kBlock > sr) in += a[c][i] * a[c][i], out += b[c][i] * b[c][i];
            }
        }
        return std::pair{apart, 10 * std::log10(out / in)};
    };
    CHECK(run({0, 0, 0}, 0).first == 0, "vypnuté zahuštění a teplo mění zvuk");
    for (float press : {-.3f, .3f, .6f, .9f}) {
        const double db = run({press, press, press}, 0).second;
        CHECK(std::fabs(db) < 4, "zahuštění %.1f mění hlasitost o %.1f dB", press, db);
    }
    for (float warm : {.8f, 1.6f, 2.8f}) {
        const double db = run({0, 0, 0}, warm).second;
        CHECK(std::fabs(db) < 4, "teplo %.1f mění hlasitost o %.1f dB", warm, db);
    }
}
static void testSampler() {
    // A loop from an old record keeps its loudness, loses its sides and its air, and never runs away.
    for (float amount : {.3f, .7f, 1.f}) for (float gain : {.02f, 1.f}) {
        Sampler sampler;
        sampler.init(48000);
        double in = 0, out = 0, side = 0, before = 0;
        for (int block = 0; block < 3 * 48000 / kBlock; ++block) {
            float a[2][kBlock];
            for (int i = 0; i < kBlock; ++i) {
                const float t = (float)(block * kBlock + i) / 48000.f;
                const float m = .2f * (std::sin(2 * kPi * 310 * t) + .6f * std::sin(2 * kPi * 930 * t)), s = .1f * std::sin(2 * kPi * 517 * t);
                a[0][i] = gain * (m + s), a[1][i] = gain * (m - s);
            }
            const bool settled = block * kBlock > 48000;
            for (int i = 0; settled && i < kBlock; ++i) in += a[0][i] * a[0][i] + a[1][i] * a[1][i], before += std::pow(a[0][i] - a[1][i], 2);
            sampler.run(a[0], a[1], kBlock, amount);
            for (int i = 0; i < kBlock; ++i) {
                CHECK(std::isfinite(a[0][i]) && std::fabs(a[0][i]) < 2 * gain, "vzorkovač %.1f vyrobil %f", amount, a[0][i]);
                if (settled) out += a[0][i] * a[0][i] + a[1][i] * a[1][i], side += std::pow(a[0][i] - a[1][i], 2);
            }
        }
        const double db = 10 * std::log10(out / in);
        CHECK(std::fabs(db) < 3.5, "vzorkovač %.1f mění hlasitost o %.1f dB", amount, db);
        CHECK(side / out < before / in, "vzorkovač %.1f nezúžil smyčku", amount);
    }
}
static void testSessions() {
    // Every piece has its own day in the studio. It is small, belongs to the seed and is the same when the piece returns.
    double low = 0, square = 0;
    constexpr int days = 4000;
    for (int i = 0; i < days; ++i) {
        const auto s = Session::of(1000 + 7919ull * i);
        const auto again = Session::of(1000 + 7919ull * i);
        CHECK(std::memcmp(&s.low, &again.low, 7 * sizeof(float)) == 0 && std::memcmp(s.fader, again.fader, sizeof s.fader) == 0, "zrno %d: podruhé jiný den", i);
        CHECK(std::fabs(s.low) <= 3.2f && std::fabs(s.presence) <= 2.6f && std::fabs(s.air) <= 4.2f, "zrno %d: tón %.1f %.1f %.1f", i, s.low, s.presence, s.air);
        for (int c = 0; c < ChanCount; ++c) CHECK(std::fabs(s.fader[c]) <= 5 && std::fabs(s.tune[c]) <= 3.6f && (c <= CPerc || s.tune[c] == 0), "zrno %d, stopa %d: %.1f dB, ladění %.1f", i, c, s.fader[c], s.tune[c]);
        low += s.low, square += s.low * s.low;
    }
    CHECK(std::fabs(low / days) < .1 && std::fabs(std::sqrt(square / days) - 1.3) < .15, "dny táhnou na jednu stranu: %.2f, rozptyl %.2f", low / days, std::sqrt(square / days));
    // Two pieces of one genre differ in the studio, one piece keeps it to the end.
    Composer player(77);
    player.set(mixOf({{"rock", 1}}));
    std::map<int, std::set<std::pair<float, float>>> tones;
    for (auto b = player.next(); b.info.piece < 4; b = player.next()) tones[b.info.piece].insert({b.mix.presenceDb, b.mix.spread});
    std::set<std::pair<float, float>> all;
    for (auto& [piece, t] : tones) {
        CHECK(t.size() == 1, "skladba %d mění zvuk studia %zu×", piece, t.size());
        all.insert(t.begin(), t.end());
    }
    CHECK(all.size() == tones.size(), "dvě skladby ze stejného dne");
}
static void testScenes() {
    testSessions();
    testShaper();
    testSampler();
    testMaster();
    auto files = reader();
    std::map<std::string, bool> kits;
    auto exists = [&](const std::string& id) {
        auto [it, first] = kits.try_emplace(id);
        if (first) it->second = id.starts_with("kit_") ? !files(id + ".mgi").empty() : renderKit("syn:" + id + ":7") != nullptr;
        return it->second;
    };
    int scored = 0;
    for (size_t i = 0; i < scenes().size(); ++i) {
        const auto& s = scenes()[i];
        const char* id = s.id.c_str();
        for (auto& k : s.kits) CHECK(exists(k.id), "%s: neznámá souprava %s", id, k.id.c_str());
        CHECK(s.tape >= 0 && s.tape <= 1.2f && s.old >= 0 && s.old <= 1, "%s: páska %.2f, stáří %.2f", id, s.tape, s.old);
        for (float press : s.press) CHECK(std::fabs(press) <= 1, "%s: zahuštění %.2f", id, press);
        CHECK(s.warm >= 0 && s.warm <= 3.2f && s.around >= 0 && s.around <= 1.2f, "%s: teplo %.2f, místnost %.2f", id, s.warm, s.around);
        CHECK(s.loop >= 0 && s.loop <= 1, "%s: smyčka %.2f", id, s.loop);
        CHECK(std::fabs(s.level) <= 18, "%s: výchozí hlasitost %.1f dB", id, s.level);
        // Visitors: known players on seats this genre has, together never more than the regulars.
        for (int r = 0; r < RoleCount; ++r) {
            float regulars = 0, visitors = 0;
            for (auto& x : s.part[r].patches) regulars += x.w;
            for (auto& x : s.guests[r]) {
                visitors += x.w;
                CHECK(x.patch >= 0, "%s: neznámý host", id);
                CHECK(std::none_of(s.part[r].patches.begin(), s.part[r].patches.end(), [&](auto& y) { return y.patch == x.patch; }), "%s: host %s už v kapele je", id, x.patch < 0 ? "?" : patches()[(size_t)x.patch].id);
            }
            CHECK(visitors <= .76f * regulars, "%s: hosté přehlasují kapelu (%.1f proti %.1f)", id, visitors, regulars);
        }
        for (auto& k : s.spareKits) CHECK(exists(k.id), "%s: neznámá souprava hosta %s", id, k.id.c_str());
        for (auto& x : s.levels) {
            const bool drums = x.chan <= CCym;
            CHECK(drums ? exists(x.who) : patchIndex(x.who) >= 0, "%s: hlasitost neznámého hráče %s", id, x.who.c_str());
            CHECK(std::fabs(x.db) >= .5f && std::fabs(x.db) <= 14, "%s: %s o %.1f dB jinde", id, x.who.c_str(), x.db);
        }
        for (auto& x : s.worth) {
            CHECK(patchIndex(x.who) >= 0 || modeFromName(x.who) >= 0 || exists(x.who), "%s: rada pro neznámého hráče %s", id, x.who.c_str());
            CHECK(x.factor >= .1f && x.factor <= 3, "%s: %s hraje %.2fkrát častěji", id, x.who.c_str(), x.factor);
        }
        for (auto& x : s.swaps) CHECK(x.from >= 0 && x.to >= 0 && x.from != x.to, "%s: vadná výměna nástroje", id);
        for (float seat : s.seat) CHECK(std::fabs(seat) <= 14, "%s: hlasitost o %.0f dB jinde", id, seat);
        if (!s.scene) continue;
        ++scored;
        CHECK(!s.progs.empty() && !s.form.empty(), "%s: chybí akordy nebo stavba", id);
        for (auto& p : s.progs) {
            CHECK(p.mode >= 0 && p.mode < ModeCount && p.bars.size() >= 2, "%s: vadná harmonie", id);
            for (auto& bar : p.bars) CHECK(bar.size() == 1 || bar.size() == 2, "%s: %zu akordů v taktu", id, bar.size());
        }
        for (auto& x : s.reply) CHECK(x.patch >= 0, "%s: neznámý nástroj odpovědi", id);
    }
    CHECK(scored >= 90, "jen %d napsaných partitur", scored);
    // Whole songs, every section of every form: somebody plays in each bar, nobody doubles a hat, and the bass of a
    // chord that arrives in the middle of a bar arrives with it.
    spread((int)scenes().size(), [&](int i) {
        const auto& s = scenes()[(size_t)i];
        if (!s.scene) return;
        const char* id = s.id.c_str();
        for (int seed = 1; seed <= 14; ++seed) {
            Composer player(9000 + 37 * seed);
            player.set(mixOf({{id, 1}}));
            float ring = 0;
            for (auto b = player.next(); !b.info.piece; b = player.next()) {
                std::set<int> hats;
                for (auto& n : b.notes) {
                    if (n.ch / 2 != CTex && n.ch / 2 != CRiser) ring = std::max(ring, n.beat + n.dur);
                    if (n.ch / 2 == CHats && (n.key == 42 || n.key == 46))
                        CHECK(hats.insert((int)std::lround(48 * n.beat)).second, "%s, zrno %d, takt %d: zdvojená hi-hat na %.2f", id, seed, b.info.pieceBar, n.beat);
                    if (n.ch / 2 == CBass && n.beat > .1f && n.vel > .5f && n.mute < .3f) for (auto& chord : b.info.harmony->changes)
                        if (std::fabs(chord.phase * b.beats - n.beat) < .005f)
                            CHECK(chord.mask >> mod((int)n.key, 12) & 1, "%s, zrno %d, takt %d: basa %.0f při nástupu %s", id, seed, b.info.pieceBar, n.key, chord.name.c_str());
                }
                CHECK(ring > .4f * b.beats || (b.info.section == 'e' && b.info.bar == b.info.bars - 1), "%s, zrno %d: prázdný takt %d (část %c, %d z %d)", id, seed, b.info.pieceBar, b.info.section, b.info.bar + 1, b.info.bars);
                ring = std::max(0.f, ring - b.beats);
            }
        }
    });
    // The table of strokes: a genre, one of its kits, and gains that a drummer could still have played.
    for (size_t i = 0; i < scenes().size(); ++i) for (auto& k : scenes()[i].kits) {
        const int row = strokesFor(scenes()[i].id, k.id.starts_with("kit_") ? k.id : "syn:" + k.id + ":12");
        if (row < 0) continue;
        const auto& s = strokesAt(row);
        CHECK(scenes()[i].id == s.style && k.id == s.kit, "řádek tvarů patří jinam");
        for (auto* shape : {&s.kick, &s.snare, &s.hats}) for (auto& moment : *shape) for (int db : moment)
            CHECK(db >= -40 && db <= 24, "%s %s: tvar úderu %d dB", s.style, s.kit, db);
    }
    CHECK(strokesFor("reggaeton", "syn:nothing:3") < 0 && strokesFor("nothing", "kit_rock") < 0, "cizí souprava dostala tvar");
    // An older piece keeps its sound: no shapes, no shorter lows, no softer basses, no tape, no new master.
    spread((int)scenes().size(), [&](int i) {
        const char* id = scenes()[(size_t)i].id.c_str();
        for (int generation : {1, EnsembleGeneration, StyleGeneration, GenreGeneration}) {
            Composer old(31 + i, generation);
            old.set(mixOf({{id, 1}}));
            for (int bar = 0; bar < 6; ++bar) {
                auto b = old.next();
                for (auto& s : b.sets) CHECK(s.strokes < 0 && s.corner == 5000 && s.tune == 0, "%s: generace %d má nový zvuk", id, generation);
                for (auto& n : b.notes) CHECK(n.thin == 0 && n.rise == 0, "%s: generace %d hraje jinak", id, generation);
                CHECK(b.mix.tape == 0 && b.mix.old == 0, "%s: generace %d je na pásku", id, generation);
                CHECK(b.mix.loop == 0 && b.mix.level == 0 && !b.mix.levelled, "%s: generace %d má jiné vyrovnání", id, generation);
                CHECK(b.mix.warm == 0 && b.mix.around == 0 && b.mix.press[0] == 0 && b.mix.press[1] == 0 && b.mix.press[2] == 0,
                      "%s: generace %d má nový zvuk mixu", id, generation);
            }
        }
    });
}
