#include <bit>

static void testBand() {
    for (const char* genre : {"disco", "funk", "soul", "neosoul", "swing", "jazzballad", "fusion"}) {
        const auto id = std::string_view(genre);
        int rhythm = 0, colour = 0, phrasing = 0, replies = 0;
        std::set<std::vector<int>> bassLines;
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
                std::vector<int> line;
                for (auto& n : b.notes) if (n.ch / 2 == CBass) {
                    if (n.beat == 0) CHECK(mod((int)n.key, 12) == info.harmony->at(0).bass,
                                           "%s, basa na první době nesedí k %s", genre, info.chord.c_str());
                    line.push_back(100 * (int)std::lround(16 * n.beat) + (int)n.key - info.harmony->at(0).bass);
                }
                if (line.size() >= 2) bassLines.insert(line);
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
                    phrasing += root && up && up->key == root->key + 12 && root->dur > up->dur + 0.10f;
                    if (root && info.patch[CArp] == patchIndex("strings")) {
                        auto high = hit(CArp, 2.5f);
                        replies += high && high->key >= 66 && high->dur > 1 && hit(CKick, 2) && hit(CKick, 3);
                    }
                } else if (id == "funk") {
                    rhythm += hit(CKick, 0) && hit(CBass, 0) && hit(CKick, 1.5f) && hit(CBass, 1.5f);
                    bool scratch = false, stroke = false;
                    for (const auto& n : b.notes) if (n.ch / 2 == CComp) {
                        scratch |= n.mute && n.dur < 0.11f;
                        stroke |= !n.mute && n.dur < 0.2f;
                    }
                    colour += scratch && stroke;
                    auto backbeat = hit(CSnare, 1);
                    phrasing += backbeat && hit(CBass, 0) && std::any_of(b.notes.begin(), b.notes.end(), [&](const auto& n) {
                        return n.ch / 2 == CSnare && n.beat > 0 && n.beat < 3 && n.vel < backbeat->vel * 0.65f;
                    });
                } else if (id == "soul") {
                    rhythm += hit(CSnare, 1) && hit(CPerc, 1, 54) && hit(CSnare, 3) && hit(CPerc, 3, 54);
                    colour += hit(CSnare, 0) && hit(CSnare, 1) && hit(CSnare, 2) && hit(CSnare, 3);
                    replies += info.bar % 2 && info.patch[CStab] >= 0 && hit(CSnare, 1) && hit(CPerc, 1, 54);
                    // Hear the fourth resolve inside the chord, without
                    // retriggering the whole piano or organ at the same time.
                    const auto& c = info.harmony->at(0);
                    for (auto& n : b.notes) if (n.ch / 2 == CComp && mod((int)n.key - c.root, 12) == 5) {
                        auto third = hit(CComp, n.beat + n.dur, n.key - 1);
                        if (!third) third = hit(CComp, n.beat + n.dur, n.key - 2);
                        if (third && third->beat < 1.1f && n.dur > 0.2f &&
                            (c.mask & (1u << mod((int)third->key, 12)))) ++phrasing;
                    }
                } else if (id == "neosoul") {
                    auto snare = hit(CSnare, 1), kick = hit(CKick, 0);
                    rhythm += snare && kick && snare->ms > kick->ms + 8;
                    int p = info.patch[CComp];
                    colour += (p == patchIndex("rhodes") || p == patchIndex("rhodes_dark") || p == patchIndex("wurli")) &&
                              std::popcount(info.harmony->changes.front().mask) >= 5;
                    auto hat = hit(CHats, 1), keys = hit(CComp, 0);
                    phrasing += snare && hat && keys && kick && snare->ms > hat->ms + 16 && keys->ms > kick->ms + 9;
                } else if (id == "swing") {
                    rhythm += hit(CHats, 1, 44) && hit(CHats, 3, 44) && hit(CHats, 1.6667f, 51) && hit(CHats, 3.6667f, 51);
                    colour += hit(CBass, 0) && hit(CBass, 1) && hit(CBass, 2) && hit(CBass, 3);
                    for (int beat = 0; beat < 4; ++beat) {
                        auto melody = hit(CLead, beat), ride = hit(CHats, beat, 51);
                        phrasing += melody && ride && melody->ms > ride->ms + 5;
                    }
                } else if (id == "jazzballad") {
                    auto bass = hit(CBass, 0);
                    rhythm += bass && bass->dur > 1.3f && hit(CHats, 0, 39) && hit(CHats, 2, 39);
                    colour += info.patch[CLead] < 0 && info.patch[CArp] >= 0;
                    auto sweep = hit(CHats, 0, 39), follow = hit(CHats, 1, 39);
                    phrasing += sweep && follow && sweep->dur > 0.47f && sweep->vel > follow->vel;
                } else {
                    rhythm += hit(CKick, 0.75f) && hit(CBass, 0.75f) && hit(CKick, 1.5f) && hit(CBass, 1.5f);
                    colour += hit(CKick, 0.75f) && hit(CBass, 0.75f) && hit(CKick, 1.25f) && hit(CBass, 1.25f);
                    int shared = 0;
                    for (const auto& n : b.notes) if (n.ch / 2 == CBass && n.beat < 2) {
                        auto high = hit(CComp2, n.beat);
                        shared += high && high->key > n.key && mod((int)(high->key - n.key), 12) == 0;
                    }
                    phrasing += shared >= 3;
                }
            }
        }
        CHECK(rhythm >= 12 && colour >= 4, "%s, chybí základ (%d) nebo odpověď (%d)", genre, rhythm, colour);
        CHECK(phrasing >= 4 && bassLines.size() >= 4, "%s, chybí frázování (%d) nebo obměny basy (%zu)",
              genre, phrasing, bassLines.size());
        if (id == "disco" || id == "soul")
            CHECK(replies >= 4, "%s, chybí odpovědi nad pulzem kapely (%d)", genre, replies);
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
