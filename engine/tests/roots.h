static void testRoots() {
    auto kit = renderKit("syn:dembow:87");
    CHECK(kit && kit->find(36, 110, 0) && kit->find(38, 110, 0)
          && kit->find(38, 110, 0) != kit->find(38, 110, 1), "chybí kopák nebo obměna ráfku pro dembow");
    auto perc = decodeBank("perc", readAll(gBank + "/perc.mgi"));
    CHECK(perc, "nenahrály se perkuse");

    for (const char* genre : {"salsa", "samba", "reggaeton", "tango", "cumbia", "polka", "bossa", "reggae", "dub", "afrobeat"}) {
        const auto id = std::string_view(genre);
        int rhythm = 0, colour = 0;
        std::set<int> replies;
        std::set<int> congaRhythms;
        int bellWithBass = 0, guitarPickups = 0;
        int tresillo = 0, offbeats = 0;
        std::set<int> bellRhythms;
        int detail = 0, shakerReturns = 0;
        int handoffs = 0, rings = 0, split = 0;
        auto settings = mixOf({{genre, 1}});
        for (int seed : {13, 87}) {
            Composer player(seed, bandOf(genre));
            player.set(settings);
            // In a song the soloist answers the singer, and the horns may land on the last note with him.
            if (id == "salsa") instrumental(player, seed);
            for (int i = 0; i < 52; ++i) {
                auto b = player.next();
                const auto& info = b.info;
                CHECK(info.metre == 4, "%s rozbil dvoudobou nebo čtyřdobou frázi", genre);
                for (auto& n : b.notes) {
                    int ch = n.ch / 2;
                    CHECK(n.beat >= 0 && n.beat < b.beats && n.dur > 0 && n.vel > 0 && n.vel <= 1,
                          "%s neplatný úhoz v taktu %d", genre, info.pieceBar);
                    if (ch == CPerc) {
                        CHECK(perc && perc->find((int)n.key, (int)std::lround(127 * n.vel), 0),
                              "%s hraje nezaznamenanou perkusi %.0f", genre, n.key);
                        if (id == "bossa") CHECK(n.key != 81 && n.key != 80, "triangl překryl kytaru v bosse");
                        if (id == "samba" && (n.key == 67 || n.key == 68))
                            CHECK(n.vel < 0.60f, "příliš ostré agogô %.2f", n.vel);
                        if (id == "cumbia" && (n.key == 73 || n.key == 74))
                            CHECK(n.vel < 0.51f, "škrabka přehluší bubny %.2f", n.vel);
                    }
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
                if (id == "salsa" || id == "afrobeat") {
                    for (const auto& n : b.notes) if (n.ch/2 == CStab) {
                        for (const auto& m : b.notes) if (m.ch/2 == CLead) {
                            CHECK(n.beat != m.beat, "%s: žestě nastoupily současně se sólem", genre);
                            if (m.beat < n.beat && m.beat + m.dur > n.beat)
                                CHECK(n.key <= m.key - 5, "%s: žestě se tlačí do rejstříku sólisty", genre);
                        }
                    }
                    handoffs += at(CLead, 0) && at(CStab, 3) && !at(CLead, 3);
                }
                if (id == "salsa") {
                    if (info.patch[CBass] >= 0)
                        CHECK(info.patch[CBass] == patchIndex("bass_flat") || info.patch[CBass] == patchIndex("bass_upright"),
                              "salsa ztratila měkký nástup basy");
                    bool tie = std::any_of(b.notes.begin(), b.notes.end(), [](const auto& n) {
                        return n.ch / 2 == CBass && n.beat == 3 && n.dur > 1;
                    });
                    rhythm += at(CPerc, 1, 75) && at(CPerc, 2, 75) && at(CBass, 1.5f) && tie;
                    colour += at(CPerc, 0, 75) && at(CPerc, 1.5f, 75) && at(CPerc, 3, 75);
                    if (at(CPerc, 0, 75) || at(CPerc, 1, 75))
                        CHECK(at(CPerc, 0, 75) == bool(info.bar % 2), "převrácená clave v taktu %d", info.bar);
                    detail += at(CPerc, 3, 64) && at(CPerc, 3.5f, 64);
                } else if (id == "samba") {
                    rhythm += at(CCym, 0, 45) && at(CKick, 1) && at(CCym, 2, 45) && at(CKick, 3);
                    colour += at(CPerc, 0, 68) && at(CPerc, 0.5f, 67);
                    for (auto& n : b.notes) if (n.ch / 2 == CPerc && n.key == 71 &&
                            std::fmod(n.beat, 1.f) > 0.68f && n.ms < -4) ++detail;
                } else if (id == "reggaeton") {
                    rhythm += at(CSnare, 0.75f) && at(CSnare, 1.5f) && at(CSnare, 2.75f) && at(CSnare, 3.5f);
                    colour += at(CKick, 0) && at(CKick, 1) && at(CKick, 2) && at(CKick, 3);
                    for (const auto& change : b.sets) if (change.ch / 2 == CSnare)
                        CHECK(change.bank.starts_with("syn:dembow:"), "reggaeton bez sady dembow");
                    float first = 0, second = 0;
                    for (auto& n : b.notes) if (n.ch / 2 == CSnare) {
                        if (n.beat == 0.75f) first = n.vel;
                        if (n.beat == 1.5f) second = n.vel;
                    }
                    detail += second > 0 && first > second;
                } else if (id == "tango") {
                    for (auto& n : b.notes) if (n.ch/2 == CComp && n.dur > 0.66f)
                        split += std::any_of(b.notes.begin(), b.notes.end(), [&](const auto& m){
                            return m.ch == n.ch && m.beat == n.beat && m.key > n.key && m.dur < n.dur * 0.8f;
                        });
                    tresillo += at(CBass, 0) && at(CBass, 1.5f) && at(CBass, 3) &&
                                at(CComp, 0) && at(CComp, 1.5f) && at(CComp, 3);
                    rhythm += at(CBass, 0) && at(CBass, 1) && at(CBass, 2) && at(CBass, 3);
                    colour += info.patch[CComp] == patchIndex("accordion") && info.patch[CComp2] == patchIndex("piano");
                    for (auto& n : b.notes) if (n.ch / 2 == CComp && n.dur > 0.65f) ++detail;
                } else if (id == "cumbia") {
                    std::map<float,int> bellows;
                    for (const auto& n : b.notes) if (n.ch/2 == CLead &&
                        info.patch[CLead] == patchIndex("accordion") && n.dur > 0.4f)
                        CHECK(++bellows[n.beat] == 1, "cumbia: dlouhé tóny měchů se zdvojují");
                    if (info.patch[CLead] == patchIndex("clarinet") && info.patch[CComp2] >= 0 &&
                        info.bar % 2 && std::strchr("absdc", info.section))
                        for (const auto& n : b.notes) if (n.ch / 2 == CLead)
                            CHECK(n.beat < 3, "klarinet nenechal místo akordeonu");
                    offbeats += at(CComp, 0.5f) && at(CComp, 1.5f) && at(CComp, 2.5f) &&
                                at(CComp, 3.5f) && at(CPerc, 1.5f, 62) && at(CPerc, 3.5f, 62);
                    rhythm += at(CPerc, 0, 74) && at(CPerc, 1, 73) && at(CPerc, 1.5f, 73);
                    colour += at(CPerc, 0, 64) && at(CPerc, 0.5f, 62);
                    if (std::strchr("absdc", info.section) && info.patch[CPerc] >= 0)
                        for (float beat : {0.f, 2.f})
                            CHECK((at(CPerc, beat, 74) || at(CPerc, beat, 69)) &&
                                  at(CPerc, beat + 1, 73) && at(CPerc, beat + 1.5f, 73),
                                  "v cumbii se ztratil dlouhý tah nebo dvě odpovědi");
                    detail += at(CPerc, 0.5f, 62) && at(CPerc, 1.5f, 62) && at(CPerc, 2.5f, 62) &&
                              at(CPerc, 3.5f, 62) && at(CPerc, 0, 74) != at(CPerc, 2, 74);
                } else if (id == "polka") {
                    handoffs += at(CComp2, 3) && at(CComp2, 3.5f) && !at(CLead, 3);
                    rhythm += at(CBass, 0) && at(CComp, 0.5f) && at(CBass, 1) && at(CComp, 1.5f);
                    colour += at(CBass, 2) && at(CComp, 2.5f) && at(CBass, 3) && at(CComp, 3.5f);
                    for (auto& n : b.notes) if (n.ch / 2 == CComp && n.beat == 1.5f && n.dur < 0.18f) ++detail;
                } else if (id == "bossa") {
                    shakerReturns += at(CComp, 0) && at(CComp, 2) && at(CPerc, 1.5f, 71) &&
                                     at(CPerc, 1.75f, 70) && at(CPerc, 3.75f, 70);
                    rhythm += at(CComp, 0) && at(CComp, 2);
                    for (const auto& n : b.notes) if (n.ch / 2 == CComp && n.key < 52 && n.dur > 1)
                        colour += info.patch[CComp] == patchIndex("gtr_nylon");
                    std::map<float,int> grip;
                    for (const auto& n : b.notes) if (n.ch / 2 == CComp && n.key >= 52) {
                        CHECK(++grip[n.beat] <= 3, "v bosse hraje víc než trojice prstů nad palcem");
                        detail += n.beat == 1.5f && n.dur < 1;
                    }
                } else if (id == "reggae" || id == "dub") {
                    for (const auto& n : b.notes) if (n.ch/2 == CComp && n.dur > 0.26f && n.swell < 0) ++rings;
                    rhythm += at(CKick, 2) && !at(CKick, 0) && at(CSnare, 2, 37);
                    if (id == "dub")
                        colour += b.mix.echoSend[CSnare] > 0.7f && at(CSnare, 2) && info.patch[CLead] < 0;
                    else
                        colour += at(CComp, 0.5f) && at(CComp2, 0.75f) && info.patch[CComp2] == patchIndex("organ");
                    if (id == "dub") detail += b.mix.echoSend[CCym] > 0.6f && at(CCym, 3.25f);
                    else detail += at(CComp2, 0.25f) && at(CComp, 0.5f) && at(CComp2, 0.75f);
                } else {
                    if (info.bar % 4 == 3 && std::strchr("absdc", info.section))
                        for (const auto& n : b.notes) if (n.ch / 2 == CLead)
                            CHECK(n.beat < 3, "dechy překryly závěr kytarového riffu");
                    if (info.patch[CBass] >= 0)
                        CHECK(info.patch[CBass] == patchIndex("bass_flat"), "afrobeat ztratil měkký zvuk basy");
                    rhythm += at(CKick, 0) && at(CKick, 1.5f) && !at(CKick, 1);
                    colour += info.patch[CComp] >= 0 && info.patch[CComp2] >= 0 && info.patch[CStab] >= 0;
                    detail += at(CComp, 0.5f) && at(CComp, 1.25f) && at(CComp, 2) && at(CComp, 2.5f)
                              && at(CComp, 3.25f) && at(CComp2, 1.75f) && !at(CComp2, 2);
                    int conga = 0, bell = 0;
                    bool held = false;
                    for (const auto& n : b.notes) {
                        if (n.ch / 2 == CPerc && n.key == 63)
                            conga |= 1 << (int)std::lround(n.beat * 4);
                        if (n.ch / 2 == CPerc && n.key == 67)
                            bell |= 1 << (int)std::lround(n.beat * 4);
                        if (n.ch / 2 == CBass && n.dur > 0.85f && n.legato > 0.3f) held = true;
                    }
                    if (conga) congaRhythms.insert(conga);
                    if (bell) bellRhythms.insert(bell);
                    bellWithBass += held && at(CPerc, 0, 68) && at(CPerc, 0.75f, 67)
                                    && at(CPerc, 1.5f, 67) && at(CPerc, 2.25f, 68);
                    guitarPickups += info.bar % 4 == 3 && at(CComp, 3.75f) && !at(CComp2, 3.75f);
                }
                // Distinct written attacks, independent of sample choice,
                // velocity, and the player's offset in milliseconds.
                int mask = 0;
                for (auto& n : b.notes) if (n.ch / 2 == CLead)
                    mask |= 1 << (int)std::lround(n.beat * 4);
                if (mask) replies.insert(mask);
            }
        }
        CHECK(rhythm >= 12 && colour >= 4, "%s, chybí základ (%d) nebo odpověď (%d)", genre, rhythm, colour);
        CHECK(detail >= 3, "%s postrádá typickou artikulaci nebo souhru (%d)", genre, detail);
        CHECK(replies.size() >= 4, "%s má jen %zu rytmů melodie", genre, replies.size());
        if (id == "bossa") CHECK(shakerReturns >= 8, "v bosse chybí návrat chřestidla před úhozem palce");
        if (id == "tango") CHECK(tresillo >= 8, "basa a měchy nepřejdou z marcata k souhře 3+3+2");
        if (id == "tango") CHECK(split >= 3, "v tangu nepustí akordeon horní hlas pod melodií");
        if (id == "salsa" || id == "afrobeat" || id == "polka")
            CHECK(handoffs >= 2, "%s: chybí odpověď na konci fráze (%d)", genre, handoffs);
        if (id == "reggae" || id == "dub")
            CHECK(rings >= 3, "%s: nedoznívá závěrečný úhoz kytary (%d)", genre, rings);
        if (id == "cumbia") CHECK(offbeats >= 8, "cumbia: chybí protidoby doprovodu s bubnem llamador");
        if (id == "afrobeat") {
            CHECK(bellRhythms.size() >= 3, "v afrobeatu se nemění závěry zvonce");
            CHECK(congaRhythms.size() >= 3, "v afrobeatu se nemění odpovědi vyššího bubnu");
            CHECK(bellWithBass >= 12, "v afrobeatu chybí dvouzvuký zvonec nad drženou basou");
            CHECK(guitarPickups >= 4, "v afrobeatu se ztrácí předtaktí první kytary");
        }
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
