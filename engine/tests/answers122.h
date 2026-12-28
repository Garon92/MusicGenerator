// Protect the exposed first line of the ballad and the space between
// the flamenco melody and its second guitar after the performers play.
static void testAnswers122() {
    int starts=0, protectedStarts=0, upper=0, bars=0, backbeats=0;
    int arp=0, minorSeconds=0, solo=0;
    for (const char* genre : {"popballad", "flamenco"}) {
        const bool piano = std::string_view(genre)=="popballad";
        for (int seed=22707; seed<22739; ++seed) {
            Composer player(seed);
            player.set(mixOf({{genre,1.f}}));
            int firstVerse=0;
            for (auto bar=player.next(); !bar.info.piece; bar=player.next()) {
                const auto& info=bar.info;
                const bool verse=info.section=='a', chorus=info.section=='b';
                bool band=false;
                int back=0;
                for (const auto& n : bar.notes) {
                    const int ch=n.ch/2;
                    if (piano) {
                        if (ch<=CCym || ch==CBass || ch==CComp2 || ch==CPad) band=true;
                        if (ch==CSnare && n.key==38) {
                            if (std::abs(n.beat-1)<.1f) back|=1;
                            if (std::abs(n.beat-3)<.1f) back|=2;
                        }
                        if (ch==CComp && (verse || chorus) && info.bar%4>=2 &&
                            n.beat>=1.4f && n.key>=67) ++upper;
                    } else {
                        if (ch==CLead) ++solo;
                        if (ch!=CArp) continue;
                        ++arp;
                        for (const auto& m : bar.notes) {
                            if (m.ch/2!=CLead || std::abs(std::abs(m.key-n.key)-1)>=.25f) continue;
                            const float end=std::min(n.beat+n.dur,m.beat+m.dur);
                            if (end-std::max(n.beat,m.beat)>.1f) ++minorSeconds;
                        }
                    }
                }
                if (piano && verse && firstVerse++<2) {
                    ++starts;
                    if (!band) ++protectedStarts;
                }
                if (piano && chorus) {
                    ++bars;
                    if (back==3) ++backbeats;
                }
            }
        }
    }
    CHECK(starts==64 && protectedStarts==starts && upper>=960,
          "balada, prostor v první sloce %d/%d, vyšší rejstřík %d", protectedStarts, starts, upper);
    CHECK(bars>=384 && backbeats*4>=bars*3,
          "balada, chybí akcenty ve druhé a čtvrté době %d/%d", backbeats, bars);
    CHECK(arp>1800 && solo>4000 && minorSeconds==0,
          "flamenco, rozklady %d, sólo %d, delší střety %d", arp, solo, minorSeconds);
}
