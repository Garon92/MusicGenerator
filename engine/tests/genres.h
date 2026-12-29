// Inspect complete songs including the alternate soloist and the end.
// A profile must never borrow a random voice at a section boundary.
static void testGenres() {
    CHECK(genres().size() == 150, "neúplný katalog stylů");
    for (const auto& error : styleErrors()) CHECK(false, "%s", error.c_str());
    for (size_t i = 0; i < genres().size(); ++i) {
        const auto& style = genres()[i];
        const char* id = style.id.c_str();
        std::set<int> palette;
        for (const auto& part : style.part) for (const auto& choice : part.patches)
            CHECK(choice.patch >= 0 && choice.patch < (int)patches().size(), "%s: neznámý nástroj", id);
        for (int role=0;role<RoleCount;++role) for (const auto& choice : soloPatches((int)i,(Role)role)) {
            CHECK(choice.patch >= 0 && choice.patch < (int)patches().size(), "%s: neznámý nástroj", id);
            palette.insert(choice.patch);
        }
        // A genre with a written score plays from it now. Its figures checked below belong to the generic band of older pieces.
        const auto& score = scenes()[i];
        for (int generation : {GenreGeneration, CurrentGeneration}) {
        const bool written = generation >= SceneGeneration && score.scene;
        if (generation == GenreGeneration && !score.scene) continue;
        if (written) {
            palette.clear();
            for (const auto& part : score.part) for (const auto& choice : part.patches) palette.insert(choice.patch);
            for (const auto& choice : score.reply) palette.insert(choice.patch);
        }
        // Those who sit in for a piece belong to the present band only.
        if (generation >= SceneGeneration) {
            for (const auto& part : score.guests) for (const auto& choice : part) palette.insert(choice.patch);
            for (const auto& swap : score.swaps) palette.insert(swap.to);
        }
        int bars = 0, rolls = 0;
        for (int seed : {3, 7, 28, 87}) {
            Composer player(seed, generation);
            player.set(mixOf({{id, 1}}));
            std::set<std::vector<int>> bassEndings;
            int shortPickups = 0, bassPhrases = 0, sustained = 0, sparseKicks = 0;
            for (auto b = player.next(); b.info.piece == 0; b = player.next()) {
                const auto& info = b.info;
                auto hit = [&](int part, float at) {
                    for (auto& n : b.notes) if (n.ch / 2 == part && std::abs(n.beat - at) < 0.02f) return true;
                    return false;
                };
                for (auto& n : b.notes) {
                    int ch = n.ch / 2;
                    if (ch >= CBass && ch <= CStab) {
                        auto& p = patches()[info.patch[ch]];
                        CHECK(palette.count(info.patch[ch]), "%s takt %d mimo paletu %s", id, info.pieceBar, p.id);
                        CHECK(n.key >= p.lo && n.key <= p.hi, "%s takt %d mimo rozsah %s %.0f", id, info.pieceBar, p.id, n.key);
                    }
                }
                if (written) continue;
                if (style.id == "downtempo" || style.id == "house" || style.id == "garage" || style.id == "pop") {
                    CHECK((info.source[RKick] >= 0) == (info.patch[CKick] >= 0), "%s nesprávná stopa kopáku", id);
                }
                if (info.section == 'u' && (style.id == "electro" || style.id == "house" ||
                    style.id == "garage" || style.id == "deephouse")) {
                    int snare = 0;
                    for (const auto& n : b.notes) if (n.ch / 2 == CSnare) ++snare;
                    CHECK(snare <= 2, "%s přechází do univerzálního víření", id);
                    if (info.bar + 1 != info.bars && (style.id == "electro" || style.id == "garage"))
                        CHECK(hit(CKick, 2.5f) && !hit(CKick, 2), "%s ztrácí lomený rytmus při gradaci", id);
                }
                if (info.metre == 4 && (info.section == 'k' || info.section == 'a')) {
                    if (style.id == "garage") {
                        CHECK(!hit(CKick, 2) && (hit(CKick, 2.5f) || hit(CKick, 2.33f)),
                              "garage ztrácí druhý kopák mimo dobu");
                        CHECK(hit(CHats, 0.83f) && hit(CHats, 1.83f) && hit(CPerc, 1.83f),
                              "garage ztrácí šestnáctinový swing");
                        bool rim = false, ghost = false;
                        for (const auto& n : b.notes) if (n.ch / 2 == CSnare) {
                            rim |= n.key == 37 && n.beat > 1.3f && n.beat < 1.9f && n.vel > 0.45f;
                            ghost |= n.key == 38 && (n.beat > 3.8f || (n.beat > 2.8f && n.beat < 2.9f));
                        }
                        CHECK(rim && ghost, "garage bez odpovědi ráfku a virblu přes druhý kopák");
                        if (info.section == 'a' || info.bar % 2) {
                            CHECK(hit(CBass, 1.83f), "garage bez synkopované basy před třetí dobou");
                            ++bassPhrases;
                            shortPickups += hit(CBass, 1.33f);
                            for (const auto& n : b.notes) if (n.ch / 2 == CBass && n.dur > 1.f) ++sustained;
                        }
                    } else if (style.id == "electro") {
                        CHECK(hit(CKick, 1.5f) && !hit(CKick, 2) && hit(CBass, 0.75f),
                              "electro bez lomeného rytmu a oktávového přírazu");
                        CHECK(hit(CLead, 0.5f) || hit(CLead, 1.f) || hit(CLead, 1.5f) || hit(CLead, 2.f),
                              "electro bez strojové odpovědi");
                        int claps = 0, open = 0;
                        for (const auto& n : b.notes) {
                            claps += n.ch / 2 == CCym && n.key == 39 && (n.beat == 1 || n.beat == 3);
                            open += n.ch / 2 == CHats && n.key == 46;
                        }
                        CHECK(claps == 2 && open == 1, "electro bez vrstev tlesknutí a otevřené hi-hat");
                    }
                }
                if (style.id == "pop" && info.section == 'b' && info.bar % 4 < 3) {
                    std::set<int> pitches;
                    for (auto& n : b.notes) if (n.ch / 2 == CLead) pitches.insert((int)n.key);
                    CHECK(pitches.size() >= 2, "pop bez melodie refrénu");
                }
                if (info.section != 'a' || info.metre != 4) continue;
                ++bars;
                if (style.id == "trap") {
                    CHECK(hit(CSnare, 2) && !hit(CSnare, 1) && info.patch[CBass] == patchIndex("bass_808"),
                          "trap bez 808 nebo bez half-time");
                    for (auto& n : b.notes) if (n.ch / 2 == CHats && n.dur < 0.17f) ++rolls;
                } else if (style.id == "hiphop") {
                    CHECK(hit(CSnare, 1) && hit(CSnare, 3) && hit(CKick, 0), "boom bap bez backbeatu");
                } else if (style.id == "downtempo") {
                    CHECK(hit(CKick, 0) && hit(CKick, 2.5f) && hit(CPad, 0), "trip hop postrádá break nebo plochu");
                } else if (style.id == "house" || style.id == "deephouse") {
                    for (int j = 0; j < 4; ++j)
                        CHECK(hit(CKick, j) && hit(CHats, j + 0.5f), "%s bez pulsu", id);
                } else if (style.id == "garage") {
                    CHECK(hit(CKick, 0) && !hit(CKick, 2) && hit(CSnare, 1) && hit(CSnare, 3), "garage bez two-step");
                    int kicks = 0, cracks = 0;
                    std::set<int> accents;
                    for (auto& n : b.notes) {
                        if (n.ch / 2 == CKick) ++kicks;
                        if (n.ch / 2 == CSnare && n.key == 38 && (n.beat == 1 || n.beat == 3)) ++cracks;
                        if (n.ch / 2 == CHats && n.vel > 0.75f) accents.insert((int)std::round(12 * std::fmod(n.beat, 1.f)));
                    }
                    sparseKicks += kicks == 2;
                    CHECK(cracks == 2 && accents.size() >= 2, "garage ztrácí backbeat nebo předražené akcenty hi-hat");
                } else if (style.id == "futurebass") {
                    for (auto& a : b.autos) if (a.chan == CComp && a.kind == AutoKind::Wobble && a.beats > 0) ++rolls;
                }
                if (style.id == "garage" || style.id == "electro") {
                    std::vector<int> ending;
                    for (const auto& n : b.notes) {
                        if (n.ch / 2 == CBass && n.beat >= 2.f) ending.push_back((int)std::lround(100 * n.beat));
                    }
                    bassEndings.insert(ending);
                    if (style.id == "electro")
                        CHECK(info.patch[CBass] != patchIndex("bass_squelch") && info.patch[CLead] != patchIndex("lead_square"),
                            "electro s acid basou nebo pískavým sólem");
                }
            }
            if (style.id == "garage")
                CHECK(sparseKicks && sustained && shortPickups && shortPickups < bassPhrases,
                      "garage postrádá střídání krátké a tažené basy nebo dvou kopáků");
            if (!written && (style.id == "garage" || style.id == "electro"))
                CHECK(bassEndings.size() >= 3, "%s neobměňuje rytmus závěru basové fráze", id);
        }
        if (!written && (style.id == "trap" || style.id == "futurebass"))
            CHECK(bars > 0 && rolls >= bars / 2, "%s: chybí pohyb uvnitř taktu", id);
        }
    }
}
