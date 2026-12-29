static void testRegister122() {
    int colour=0, thumb=0, changes=0, stale=0, accents=0;
    for (int k=0;k<4;++k) {
        Composer arp(210170501+3623*k, GenreGeneration), riff(210170501+3623*k, Mixed);
        arp.set(mixOf({{"futurebass",.5f},{"flamenco",.5f}}));
        riff.set(mixOf({{"deephouse",.5f},{"punk",.5f}}));
        for (auto bar=arp.next(); bar.info.piece==0; bar=arp.next()) {
            for (auto& n:bar.notes) {
                if (n.ch/2!=CArp) continue;
                auto& chord=bar.info.harmony->at(n.beat/bar.beats);
                if (mod((int)n.key,12)!=chord.root) continue;
                for (auto& m:bar.notes) {
                    if (m.ch/2!=CComp || m.dur<.75f || mod((int)m.key-chord.root,12)!=11) continue;
                    if (std::min(n.beat+n.dur,m.beat+m.dur)-std::max(n.beat,m.beat)<.2f) continue;
                    ++colour;
                    if (m.key-n.key==23 && n.key>=45) ++thumb;
                }
            }
        }
        for (auto bar=riff.next(); bar.info.piece==0; bar=riff.next()) {
            auto& harmony=bar.info.harmony->changes;
            if (harmony.size()<2) continue;
            const auto& turn=harmony[1];
            float at=turn.phase*bar.beats;
            for (auto& n:bar.notes) {
                if (n.ch/2==CComp && std::abs(n.beat-at)<.02f) ++accents;
                if (n.ch/2!=CPad || n.beat>=at || ((turn.mask >> mod((int)n.key,12)) & 1)) continue;
                ++changes;
                if (n.beat+n.dur>at+.05f) ++stale;
            }
        }
    }
    printf("    barva %d, palec %d, výměny %d, přesah %d, akcenty %d\n",colour,thumb,changes,stale,accents);
    CHECK(colour>=24 && thumb>=5, "rozklad kytary nad velkou septimou %d/%d",colour,thumb);
    CHECK(changes>=10 && accents>=30 && stale==0, "držený hlas z minulého akordu %d/%d",stale,changes);

    // Check both sides of the shared-chart rule. A compound-metre
    // flamenco guitarist keeps the high open string over the flat II.
    auto colourOnSecond = [](Settings settings, int seed, int expectedMetre, bool keep) {
        Composer band(seed, Mixed);
        band.set(settings);
        int rootChords=0, openTonic=0, otherSevenths=0;
        for (auto bar=band.next();bar.info.piece==0;bar=band.next()) {
            const auto& info=bar.info;
            CHECK(info.metre==expectedMetre && info.assigned[RHarm]==styleIndex("flamenco"),
                  "odlišné obsazení nebo metrum pro zkoušku flamenca %d",seed);
            for (const auto& c:info.harmony->changes) {
                if (c.root==mod(info.key+1,12)) {
                    ++rootChords;
                    if ((c.mask>>info.key)&1) ++openTonic;
                } else if ((c.mask>>mod(c.root+10,12))&1) ++otherSevenths;
            }
        }
        CHECK(rootChords>0 && (keep ? openTonic>0 : openTonic==0),
              "flamenco, průběh kadence %d, akordy %d, otevřená struna %d",seed,rootChords,openTonic);
        return otherSevenths;
    };
    colourOnSecond(mixOf({{"flamenco",1.f}}),66733262,6,true);
    auto six=mixOf({{"house",.5f},{"flamenco",.5f}});
    six.metre=6;
    colourOnSecond(six,412776871,6,true);
    int extensions=colourOnSecond(mixOf({{"edm",.5f},{"flamenco",.5f}}),80134219,4,false);
    CHECK(extensions>0,"chybějí septimy ostatních akordů flamenca nad elektronickým pulsem");
}
