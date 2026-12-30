// Look at the performed part, after the player and foreground passes. The band on its own, a rapper has tests of his own.
static void testRap123() {
    for (const char* genre : {"rap","gangsterrap","modernhiphop","poprap"}) {
        const std::string id=genre;
        const bool modern=id=="modernhiphop", pop=id=="poprap";
        int verses=0, hooks=0, spoken=0, backbeats=0, rolls=0, sustained=0;
        int bridges=0, bridgeHits=0, hookHits=0;
        int verseNotes=0, hookNotes=0, pads=0, replies=0, ringing=0;
        double versePitch=0, hookPitch=0;
        std::set<int> kicks;
        for (int seed : {3,7,28,87}) {
            Composer player(seed, bandOf(genre));
            player.set(mixOf({{genre,1.f}}));
            player.sings=false;
            for (auto b=player.next(); !b.info.piece; b=player.next()) {
                const bool verse=b.info.section=='a';
                if (b.info.section=='c') {
                    ++bridges;
                    for (const auto& n : b.notes) if (n.ch/2<=CStab) ++bridgeHits;
                }
                if (!verse && b.info.section!='b') continue;
                if (verse) ++verses; else ++hooks;
                bool two=false, four=false;
                int kick=0, lateHats=0, lead=0;
                bool held=false;
                for (const auto& n : b.notes) {
                    const int part=n.ch/2;
                    if (!verse && part<=CStab) ++hookHits;
                    if (part==CKick) kick |= 1<<std::clamp(int(4*n.beat+.5f),0,15);
                    if (part==CSnare && n.key==(modern || pop ? 39 : 38)) {
                        two |= std::abs(n.beat-1)<.07f;
                        four |= std::abs(n.beat-3)<.07f;
                    }
                    if (part==CHats && n.beat>=3.45f) ++lateHats;
                    if (part==CBass && n.dur>1.f) ++sustained;
                    if (part==CPad || part==CCounter) ++pads;
                    if (part==CStab) ++replies;
                    if (part==CComp && n.dur>=1.f) held=true;
                    if (part==CLead) {
                        ++lead;
                        if (verse) { ++verseNotes; versePitch+=n.key; }
                        else { ++hookNotes; hookPitch+=n.key; }
                    }
                }
                if (kick) kicks.insert(kick);
                ringing+=held;
                rolls+=lateHats>=3;
                backbeats+=two && four;
                spoken+=verse && !lead;
            }
        }
        CHECK(verses && hooks && !pads, "%s chybí sloka či refrén nebo do nich zasahuje plocha", genre);
        if (bridges) CHECK(hookHits*bridges>bridgeHits*hooks, "%s přechod přebíjí refrén", genre);
        CHECK(2*ringing>verses+hooks, "%s utíná doprovod mezi údery", genre);
        CHECK(10*backbeats>8*(verses+hooks) && kicks.size()>=3, "%s nedrží rytmus nebo nemění kopák", genre);
        if (modern) {
            CHECK(rolls>0 && sustained>verses, "Hip-hop ztratil trioly nebo dlouhé basy");
            CHECK(verseNotes && hookNotes && hookPitch/hookNotes>versePitch/verseNotes+3,
                  "Hip-hop nezvedl motiv v refrénu");
        } else if (pop) {
            CHECK(verseNotes && hookNotes*verses>2*verseNotes*hooks, "Pop rap utopil zpěvný refrén");
        } else {
            CHECK(2*spoken>verses && replies, "%s nedává prostor rapu a odpovědím", genre);
            if (id=="rap") CHECK(sustained<verses/4, "Rap ztratil přerušovanou basu");
            else CHECK(sustained>verses/2, "Gangsta rap ztratil prodlevy basy");
        }
    }
}
