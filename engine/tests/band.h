#include <bit>

static void testBand() {
    for (const char* genre : {"disco", "funk", "soul", "neosoul", "swing", "jazzballad", "fusion"}) {
        const auto id = std::string_view(genre);
        int rhythm = 0, colour = 0;
        auto settings = mixOf({{genre, 1}});
        for (int seed : {13, 87}) {
            Composer player(seed);
            player.set(settings);
            for (int i = 0; i < 56; ++i) {
                auto b = player.next();
                const auto& info = b.info;
                for (auto& n : b.notes) {
                    int ch = n.ch / 2;
                    if (ch >= CBass && ch <= CStab) {
                        auto& p = patches()[info.patch[ch]];
                        CHECK(n.key >= p.lo && n.key <= p.hi, "%s, %s tón %.1f mimo rozsah", genre, p.id, n.key);
                    }
                }
                if (b.beats != 4) continue;
                auto hit = [&](int ch, float at, int key = -1) -> const NoteOut* {
                    for (auto& n : b.notes)
                        if (n.ch / 2 == ch && (key < 0 || n.key == key) && std::abs(n.beat - at) < 0.065f) return &n;
                    return nullptr;
                };
                if (id == "disco") {
                    rhythm += hit(CKick, 0) && hit(CKick, 1) && hit(CKick, 2) && hit(CKick, 3) &&
                              hit(CHats, 0.5f, 46) && hit(CHats, 1.5f, 46) && hit(CHats, 2.5f, 46);
                    auto root = hit(CBass, 0), up = hit(CBass, 0.5f);
                    colour += root && up && up->key == root->key + 12;
                } else if (id == "funk") {
                    rhythm += hit(CKick, 0) && hit(CBass, 0) && hit(CKick, 1.5f) && hit(CBass, 1.5f);
                    bool scratch = false, stroke = false;
                    for (const auto& n : b.notes) if (n.ch / 2 == CComp) {
                        scratch |= n.mute && n.dur < 0.11f;
                        stroke |= !n.mute && n.dur < 0.2f;
                    }
                    colour += scratch && stroke;
                } else if (id == "soul") {
                    rhythm += hit(CSnare, 1) && hit(CPerc, 1, 54) && hit(CSnare, 3) && hit(CPerc, 3, 54);
                    colour += hit(CSnare, 0) && hit(CSnare, 1) && hit(CSnare, 2) && hit(CSnare, 3);
                } else if (id == "neosoul") {
                    auto snare = hit(CSnare, 1), kick = hit(CKick, 0);
                    rhythm += snare && kick && snare->ms > kick->ms + 8;
                    int p = info.patch[CComp];
                    colour += (p == patchIndex("rhodes") || p == patchIndex("rhodes_dark") || p == patchIndex("wurli")) &&
                              std::popcount(info.harmony->changes.front().mask) >= 5;
                } else if (id == "swing") {
                    rhythm += hit(CHats, 1, 44) && hit(CHats, 3, 44) && hit(CHats, 1.6667f, 51) && hit(CHats, 3.6667f, 51);
                    colour += hit(CBass, 0) && hit(CBass, 1) && hit(CBass, 2) && hit(CBass, 3);
                } else if (id == "jazzballad") {
                    auto bass = hit(CBass, 0);
                    rhythm += bass && bass->dur > 1.3f && hit(CHats, 0, 39) && hit(CHats, 2, 39);
                    colour += info.patch[CLead] < 0 && info.patch[CArp] >= 0;
                } else {
                    rhythm += hit(CKick, 0.75f) && hit(CBass, 0.75f) && hit(CKick, 1.5f) && hit(CBass, 1.5f);
                    colour += hit(CKick, 0.75f) && hit(CBass, 0.75f) && hit(CKick, 1.25f) && hit(CBass, 1.25f);
                }
            }
        }
        CHECK(rhythm >= 12 && colour >= 4, "%s, chybí základ (%d) nebo odpověď (%d)", genre, rhythm, colour);
        for (int metre : {3, 6, 7}) {
            Composer custom(303);
            settings.metre = metre;
            custom.set(settings);
            for (int bar = 0; bar < 12; ++bar) {
                auto b = custom.next();
                CHECK(b.info.metre == metre, "%s změnil uživatelův takt", genre);
                for (const auto& n : b.notes)
                    CHECK(n.beat >= 0 && n.beat < b.beats && n.dur > 0, "%s přesah v taktu %d", genre, metre);
            }
        }
    }
}
