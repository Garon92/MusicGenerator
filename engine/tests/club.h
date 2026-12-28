static void testClub() {
    for (const char* genre : {"techno", "dnb", "dubstep", "industrial"}) {
        const auto id = std::string_view(genre);
        bool floor = id == "techno", breaks = id == "dnb", plant = id == "industrial";
        int main = 0, drops = 0, ghosts = 0, calls = 0, pauses = 0;
        for (int seed = 1; seed <= 20; ++seed) {
            Composer composer(seed);
            composer.set(mixOf({{genre, 1}}));
            int muted = 0, unanswered = 0, held = 0;
            std::set<int> bassShapes;
            auto b = composer.next();
            auto kit = floor ? "syn:warehouse:" : breaks ? "syn:breaks:" : plant ? "syn:factory:" : "syn:dub:";
            for (const auto& change : b.sets)
                if (change.ch / 2 <= CHats) CHECK(change.bank.starts_with(kit), "%s sada %s", genre, change.bank.c_str());
            for (; b.info.piece == 0; b = composer.next()) {
                const auto& info = b.info;
                auto hit = [&](int ch, float at, float gate = 0) {
                    for (auto& n : b.notes) if (n.ch / 2 == ch && std::abs(n.beat - at) < 0.01f &&
                        n.vel > 0.6f && n.dur >= gate) return true;
                    return false;
                };
                std::set<std::tuple<int, int, float>> hits;
                for (auto& n : b.notes) {
                    if (n.ch / 2 <= CPerc)
                        CHECK(hits.emplace(n.ch, (int)n.key, n.beat).second, "%s dvojitý úder", genre);
                    int ch = n.ch / 2;
                    if (ch >= CBass && ch <= CStab) {
                        auto& p = patches()[info.patch[ch]];
                        CHECK((p.acoustic <= 0.1f || (plant && ch == CComp)) && std::string_view(p.id) != "lead_soft" &&
                            ch != CCounter && n.key >= p.lo && n.key <= p.hi,
                            "%s %d, cizí nástroj nebo mimo rozsah %s %.0f", genre, seed, p.id, n.key);
                    }
                    if (ch == CSnare && breaks && n.vel < 0.55f) ++ghosts;
                }
                if (info.section == 'k' && !hit(CKick,0)) ++pauses;
                if (breaks && info.section == 'k') {
                    int hats = 0;
                    for (auto& n : b.notes) hats += n.ch / 2 == CHats;
                    CHECK(hats >= 8 && hit(CSnare, 1) && hit(CSnare, 3) && hit(CKick, 2.5f),
                          "DnB v mezihře zpomalil do half-time");
                }
                if (floor && (info.section == 'k' || info.section == 'u')) {
                    bool tom = false;
                    for (auto& n : b.notes) if (n.ch / 2 == CCym && (n.key == 41 || n.key == 45)) tom = true;
                    CHECK(tom, "techno ztrácí perkusní motiv v přechodu %c", info.section);
                    CHECK(hit(CPad, 0) && b.mix.echoSend[CLead] >= 0.30f,
                          "techno, suchý přechod bez plochy a dozvuku v %c", info.section);
                    if (info.section == 'u' && info.bar + 1 == info.bars) {
                        bool opened = false;
                        for (const auto& a : b.autos)
                            opened |= a.chan == CLead && a.kind == AutoKind::Cut && a.value > 1.3f;
                        CHECK(opened, "techno, filtr sóla se před návratem kopáku neotevřel");
                    }
                }
                if (info.section != 'a' && info.section != 'd') continue;
                if (info.section == 'd') ++drops;
                ++main;
                if (info.patch[CLead] >= 0) ++calls;
                CHECK(hit(CKick, 0) && info.patch[CBass] >= 0, "%s chybí základ v %c", genre, info.section);
                if (plant || floor) {
                    int pattern = 0;
                    for (const auto& n : b.notes) if (n.ch / 2 == CBass) {
                        pattern |= 1 << (int)std::lround(4 * n.beat);
                        held += n.dur > 0.31f;
                    }
                    bassShapes.insert(pattern);
                }
                if (floor) {
                    int open = 0, pedal = 0, attacks = 0;
                    for (const auto& n : b.notes) {
                        open += n.ch / 2 == CHats && n.key == 46;
                        pedal += n.ch / 2 == CHats && n.key == 44;
                        attacks += n.ch / 2 == CBass;
                    }
                    CHECK(open >= 2 && pedal && attacks >= 4 && attacks <= 8,
                          "techno postrádá práci pedálu nebo prostor pro basovou ozvěnu");
                    for (int beat = 0; beat < 4; ++beat)
                        CHECK(hit(CKick, beat, 0.93f), "techno, krátký nebo vynechaný kopák na %d", beat);
                } else if (breaks) {
                    CHECK(hit(CKick, 2.5f) && hit(CSnare, 1) && hit(CSnare, 3),
                        "DnB %d takt %d postrádá základní break", seed, info.bar);
                    CHECK(info.patch[CBass] != patchIndex("bass_neuro") && info.patch[CBass] != patchIndex("bass_wobble"),
                          "DnB přebírá basový zvuk dubstepu");
                    for (const auto& a : b.autos) if (a.chan == CBass && a.kind == AutoKind::Wobble)
                        CHECK(a.beats == 0, "DnB přebírá modulaci basy dubstepu");
                } else if (plant) {
                    CHECK(hit(CCym, 0.75f) && hit(CSnare, 1) && hit(CSnare, 3), "industrial bez kovového akcentu");
                    for (int t = 0; t < 4; ++t) CHECK(hit(CKick, t), "industrial bez pulzu na %d", t);
                    CHECK(info.patch[CComp] >= 0 && !patches()[info.patch[CComp]].mono &&
                          std::string_view(patches()[info.patch[CComp]].fam) == "guitar",
                          "industrial vyžaduje kytarový dvojhmat");
                    CHECK(hit(CComp, 1.25f) || hit(CComp, 1.5f) || hit(CComp, 1.75f),
                          "industrial bez kytarové odpovědi");
                    unanswered += !hit(CComp, 0);
                    for (const auto& n : b.notes) if (n.ch / 2 == CComp && n.mute > 0) ++muted;
                    CHECK(hit(CCym, 1) && hit(CCym, 3), "industrial bez ocelového dozvuku na druhé a čtvrté době");
                    int attacks = 0;
                    for (auto& n : b.notes) if (n.ch / 2 == CBass) ++attacks;
                    CHECK(attacks >= 8, "industrial ztratil sekvenci v basu, %d úhozů", attacks);
                } else CHECK(hit(CSnare, 2), "dubstep ztratil half-time");
            }
            if (plant || floor)
                CHECK(held && bassShapes.size() >= 2, "%s neobměňuje délku a rytmus basy", genre);
            if (plant)
                CHECK(muted && unanswered, "industrial neodděluje tlumenou kytaru od nástupu basy");
        }
        CHECK(drops > 100 && main > drops && calls > 30 && pauses > 50 && (!breaks || ghosts > 100),
              "%s postrádá gradaci nebo rytmickou odpověď", genre);
    }
}
