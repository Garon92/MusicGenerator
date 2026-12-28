// Inspect complete songs including the alternate soloist and the end.
// A profile must never borrow a random voice at a section boundary.
static void testGenres() {
    CHECK(genres().size() == 50, "neúplný katalog stylů");
    for (const auto& error : styleErrors()) CHECK(false, "%s", error.c_str());
    for (size_t i = 0; i < genres().size(); ++i) {
        const auto& style = genres()[i];
        const char* id = style.id.c_str();
        std::set<int> palette;
        for (auto& part : style.part) for (auto& choice : part.patches) {
            CHECK(choice.patch >= 0 && choice.patch < (int)patches().size(), "%s: neznámý nástroj", id);
            palette.insert(choice.patch);
        }
        int bars = 0, rolls = 0;
        for (int seed : {3, 7, 28, 87}) {
            Composer player(seed);
            player.set(mixOf({{id, 1}}));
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
                if (info.section != 'a' || info.metre != 4) continue;
                ++bars;
                if (style.id == "trap") {
                    CHECK(hit(CSnare, 2) && !hit(CSnare, 1) && info.patch[CBass] == patchIndex("bass_808"),
                          "trap bez 808 nebo bez half-time");
                    for (auto& n : b.notes) if (n.ch / 2 == CHats && n.dur < 0.17f) ++rolls;
                } else if (style.id == "hiphop") {
                    CHECK(hit(CSnare, 1) && hit(CSnare, 3) && hit(CKick, 0), "boom bap bez backbeatu");
                } else if (style.id == "house" || style.id == "deephouse") {
                    for (int j = 0; j < 4; ++j)
                        CHECK(hit(CKick, j) && hit(CHats, j + 0.5f), "%s bez pulsu", id);
                } else if (style.id == "garage") {
                    CHECK(hit(CKick, 0) && !hit(CKick, 2) && hit(CSnare, 1) && hit(CSnare, 3), "garage bez two-step");
                } else if (style.id == "futurebass") {
                    for (auto& a : b.autos) if (a.chan == CComp && a.kind == AutoKind::Wobble && a.beats > 0) ++rolls;
                }
            }
        }
        if (style.id == "trap" || style.id == "futurebass")
            CHECK(bars > 0 && rolls >= bars / 2, "%s: chybí pohyb uvnitř taktu", id);
    }
}
