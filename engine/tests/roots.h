static void testRoots() {
    auto kit = renderKit("syn:dembow:87");
    CHECK(kit && kit->find(36, 110, 0) && kit->find(38, 110, 0)
          && kit->find(38, 110, 0) != kit->find(38, 110, 1), "chybí kopák nebo obměna ráfku pro dembow");

    for (const char* genre : {"salsa", "samba", "reggaeton", "tango", "cumbia", "polka", "bossa", "reggae", "dub", "afrobeat"}) {
        const auto id = std::string_view(genre);
        int rhythm = 0, colour = 0;
        auto settings = mixOf({{genre, 1}});
        for (int seed : {13, 87}) {
            Composer player(seed);
            player.set(settings);
            for (int i = 0; i < 52; ++i) {
                auto b = player.next();
                const auto& info = b.info;
                CHECK(info.metre == 4, "%s rozbil dvoudobou nebo čtyřdobou frázi", genre);
                for (auto& n : b.notes) {
                    int ch = n.ch / 2;
                    if (ch >= CBass && ch <= CStab) {
                        const auto& p = patches()[info.patch[ch]];
                        CHECK(n.key >= p.lo && n.key <= p.hi, "%s, %s tón %.1f mimo rozsah", genre, p.id, n.key);
                    }
                }
                auto at = [&](int ch, float beat, int key = -1) {
                    return std::any_of(b.notes.begin(), b.notes.end(), [&](const auto& n) {
                        return n.ch / 2 == ch && (key < 0 || n.key == key) && std::abs(n.beat - beat) < 0.1f;
                    });
                };
                if (id == "salsa") {
                    bool tie = std::any_of(b.notes.begin(), b.notes.end(), [](const auto& n) {
                        return n.ch / 2 == CBass && n.beat == 3 && n.dur > 1;
                    });
                    rhythm += at(CPerc, 1, 75) && at(CPerc, 2, 75) && at(CBass, 1.5f) && tie;
                    colour += at(CPerc, 0, 75) && at(CPerc, 1.5f, 75) && at(CPerc, 3, 75);
                } else if (id == "samba") {
                    rhythm += at(CCym, 0, 45) && at(CKick, 1) && at(CCym, 2, 45) && at(CKick, 3);
                    colour += at(CPerc, 0, 68) && at(CPerc, 0.5f, 67);
                } else if (id == "reggaeton") {
                    rhythm += at(CSnare, 0.75f) && at(CSnare, 1.5f) && at(CSnare, 2.75f) && at(CSnare, 3.5f);
                    colour += at(CKick, 0) && at(CKick, 1) && at(CKick, 2) && at(CKick, 3);
                    for (const auto& change : b.sets) if (change.ch / 2 == CSnare)
                        CHECK(change.bank.starts_with("syn:dembow:"), "reggaeton bez sady dembow");
                } else if (id == "tango") {
                    rhythm += at(CBass, 0) && at(CBass, 1) && at(CBass, 2) && at(CBass, 3);
                    colour += info.patch[CComp] == patchIndex("accordion") && info.patch[CComp2] == patchIndex("piano");
                } else if (id == "cumbia") {
                    rhythm += at(CPerc, 0, 74) && at(CPerc, 1, 73) && at(CPerc, 1.5f, 73);
                    colour += at(CPerc, 0, 64) && at(CPerc, 0.5f, 62);
                } else if (id == "polka") {
                    rhythm += at(CBass, 0) && at(CComp, 0.5f) && at(CBass, 1) && at(CComp, 1.5f);
                    colour += at(CBass, 2) && at(CComp, 2.5f) && at(CBass, 3) && at(CComp, 3.5f);
                } else if (id == "bossa") {
                    rhythm += at(CComp, 0) && at(CComp, 2);
                    for (const auto& n : b.notes) if (n.ch / 2 == CComp && n.key < 52 && n.dur > 1)
                        colour += info.patch[CComp] == patchIndex("gtr_nylon");
                } else if (id == "reggae" || id == "dub") {
                    rhythm += at(CKick, 2) && !at(CKick, 0) && at(CSnare, 2, 37);
                    if (id == "dub")
                        colour += b.mix.echoSend[CSnare] > 0.7f && at(CSnare, 2) && info.patch[CLead] < 0;
                    else
                        colour += at(CComp, 0.5f) && at(CComp2, 0.75f) && info.patch[CComp2] == patchIndex("organ");
                } else {
                    rhythm += at(CKick, 0) && at(CKick, 1.5f) && !at(CKick, 1);
                    colour += info.patch[CComp] >= 0 && info.patch[CComp2] >= 0 && info.patch[CStab] >= 0;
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
