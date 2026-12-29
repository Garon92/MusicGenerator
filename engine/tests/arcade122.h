// Verify the notes after the performers and conductor, not the pattern text.
static void testArcade122() {
    for (const char* genre : {"chiptune", "videogamemusic"}) {
        const bool chip = std::string_view(genre) == "chiptune";
        int calls = 0, replies = 0, flashes = 0, relief = 0, exchanges = 0;
        int verseTunes = 0, verseRuns = 0;
        for (int i = 0; i < 10; ++i) {
            Composer player(975731 + 7919 * i, bandOf(genre));
            auto settings = mixOf({{genre, 1}});
            settings.metre = 4;
            player.set(settings);
            for (auto bar = player.next(); bar.info.piece == 0; bar = player.next()) {
                const auto& info = bar.info;
                if (info.section != 'a' && info.section != 'b') continue;
                float last = -10, end = -10;
                int beats = 0, run = 0, clocks = 0, pickups = 0;
                bool answer = false, tune = false, rapid = false, ground = false;
                for (const auto& n : bar.notes) {
                    const int part = n.ch / 2;
                    if (part == CLead) tune = true;
                    if (part == CBass || part == CKick) ground = true;
                    if (part == CCounter) {
                        answer = true;
                        if (n.beat >= 2.96f) ++pickups;
                    }
                    if (part == CComp) {
                        if (chip) {
                            CHECK(n.beat >= end - .001f, "chiptune, rozklad překrývá předchozí tón");
                            rapid |= n.beat-last < .14f;
                            last = n.beat;
                            end = n.beat+n.dur;
                        } else if (n.beat >= 1.98f) ++beats;
                    }
                    if (part == CArp) ++run;
                    if (part == CHats || part == CSnare) {
                        int tick = std::clamp(int(4*n.beat + .5f),0,15);
                        if (chip) CHECK(!(clocks & (1 << tick)), "chiptune, dvě šumové stopy");
                        clocks |= (1 << tick);
                    }
                }
                if (chip) {
                    CHECK(!run && !answer && info.patch[CPad]<0, "chiptune, přidaná vrstva");
                    flashes += rapid && info.section == 'b';
                    relief += !rapid && info.section == 'a';
                    replies += !tune && info.patch[CComp] >= 0 && info.bar%4 == 3;
                } else {
                    exchanges += run && !beats && info.section == 'b';
                    const bool handoff = answer && !tune && pickups == 2 && info.bar%4 == 3;
                    replies += handoff;
                    if (info.section == 'a' && ground) {
                        verseTunes += handoff;
                        verseRuns += run >= 2 && !beats && info.bar%4 >= 2;
                    }
                }
                calls += tune && info.bar%4 == 0;
            }
        }
        CHECK(calls >= 20 && replies >= 20, "%s hlavní téma %d, odpovědi %d", genre, calls, replies);
        if (chip)
            CHECK(flashes >= 40 && relief >= 40, "chiptune, rozklad %d a oddech %d", flashes, relief);
        else {
            CHECK(exchanges >= 20, "herní hudba, smyčce neuvolnily prostor pro rozklad, výměny %d", exchanges);
            CHECK(verseTunes >= 12 && verseRuns >= 12,
                  "herní hudba, ve sloce s rytmikou chybí druhý hlas %d nebo rozklad %d", verseTunes, verseRuns);
        }
    }
}
