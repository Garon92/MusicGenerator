// Verify the sounding parts, not just the tag on a section. In particular
// the two electronic ratios must not be the same beat at different tempi.
static void testFusion() {
    const int techno = styleIndex("techno"), dnb = styleIndex("dnb");
    const int film = styleIndex("film"), metal = styleIndex("metal");
    const int industrial = styleIndex("industrial");
    auto trio = mixOf({{"techno",60}, {"film",25}, {"metal",15}});
    auto score = Composer::preview(trio, Mixed);
    CHECK(score.src[RForm] == techno && score.src[RKick] == techno && score.src[RBass] == techno &&
          score.src[RComp] == metal && score.src[RLead] == film, "ztratila se role v trojici");
    auto orchestral = mixOf({{"dnb",60}, {"film",40}});
    auto steel = mixOf({{"techno",55}, {"industrial",45}});
    auto metalBand = mixOf({{"metal",60}, {"classical",40}});
    auto swing = Composer::preview(mixOf({{"swing",45}, {"hiphop",55}}), Mixed);
    auto folk = Composer::preview(mixOf({{"folk",55}, {"house",45}}), Mixed);
    CHECK(swing.src[RKick] == styleIndex("hiphop") && swing.src[RHarm] == styleIndex("swing") &&
          swing.bpm > 84 && swing.bpm < 100 && swing.s16 > 0.4f, "jazzový hip-hop ztratil synkopy");
    CHECK(folk.src[RComp] == styleIndex("folk") && folk.src[RKick] == styleIndex("house"),
          "nezůstala akustická kytara nad elektronickým pulzem");
    auto slow = mixOf({{"techno",80}, {"dnb",20}});
    auto fast = mixOf({{"techno",20}, {"dnb",80}});
    const auto floor = Composer::preview(slow, Mixed), breaks = Composer::preview(fast, Mixed);
    CHECK(breaks.bpm >= floor.bpm + 28 && floor.src[RSnare] == dnb && breaks.src[RHats] == techno,
          "výměna poměrů nezměnila rytmiku");
    // A pop tune on two hands, then the same song with a rhythm section.
    auto keys = Composer::preview(mixOf({{"piano", 43}, {"pop", 35}}), Mixed);
    auto guest = Composer::preview(mixOf({{"piano", 43}, {"pop", 35}, {"dnb", 22}}), Mixed);
    CHECK(keys.pianoPop && keys.src[RKick] < 0 && !guest.pianoPop && guest.src[RKick] == dnb &&
          guest.src[RBass] == dnb && guest.bpm > 164 && guest.src[RLead] == styleIndex("piano") &&
          guest.tune == styleIndex("pop") && guest.src[RHarm] == guest.tune,
          "při přidání breaku se ztratil klavír, pop nebo rychlý puls");
    auto quartet = Composer::preview(mixOf({{"piano", 43}, {"pop", 35}, {"film", 11}, {"metal", 11}}), Mixed);
    CHECK(quartet.src[RComp] == metal && quartet.src[RPad] == film &&
          quartet.src[RLead] == styleIndex("piano") && quartet.tune == styleIndex("pop"),
          "malá příměs metalu ztratila kytaru");
    for (auto s : {orchestral, steel, slow, fast, trio, metalBand}) {
        auto plan = Composer::preview(s, Mixed);
        int rhythm = plan.src[RKick];
        for (int seed : {3, 7, 13, 21}) {
            Composer player(seed, Mixed);
            player.set(s);
            int hooks = 0, metalBars = 0, strings = 0, bars = 0;
            bool iron = false;
            for (auto b = player.next(); !b.info.piece; b = player.next()) {
                auto& info = b.info;
                auto hit = [&](int part, float at) {
                    for (auto& n : b.notes)
                        if (n.ch / 2 == part && std::abs(n.beat - at) < 0.03f) return true;
                    return false;
                };
                for (auto& n : b.notes) {
                    int ch = n.ch / 2;
                    if (ch == CCym && n.key == 37) iron = true;
                    if (ch < CBass || ch > CStab) continue;
                    auto& p = patches()[info.patch[ch]];
                    CHECK(n.key >= p.lo && n.key <= p.hi, "mimo rozsah %s v mixu %d", p.id, seed);
                    if (ch == CComp && n.mute > 0) ++hooks;
                }
                if (info.section != 'a' && info.section != 'd') continue;
                ++bars;
                if (rhythm == dnb) {
                    CHECK(b.bpm > 163 && hit(CKick, 0) && hit(CKick, 2.5f) &&
                          hit(CSnare, 1) && hit(CSnare, 3), "ztracený break při %.0f BPM", b.bpm);
                } else if (rhythm == techno) {
                    for (int j = 0; j < 4; ++j) CHECK(hit(CKick, j), "chybí puls techna při míchání");
                }
                metalBars += info.patch[CComp] >= 0;
                strings += info.patch[CPad] >= 0 || info.patch[CLead] >= 0 || info.patch[CArp] >= 0;
            }
            CHECK(bars > 0, "prázdná skladba v mixu");
            if (plan.src[RLead] == film) CHECK(strings >= bars / 3, "orchestr ve směsi umlkl");
            if (plan.src[RPerc] == industrial) CHECK(iron, "v industriálním technu chybí kov");
            if (plan.src[RComp] == metal) {
                CHECK(hooks > 0 && metalBars > 0, "ztratila se tlumená kytara");
                if (rhythm == techno) CHECK(metalBars < bars * 0.7f, "malá příměs přehlušila techno");
            }
        }
    }

    // A guest assigned only to fills may otherwise stay silent for the
    // entire song. Include both level and uneven three- and five-way mixes.
    Rng rng(42097);
    int melodyNotes = 0, collisions = 0;
    constexpr Role roles[] = {RKick, RSnare, RHats, RKick, RPerc, RBass, RComp, RComp2,
                              RPad, RArp, RLead, RLead, RStab};
    for (int i = 0; i < 300; ++i) {
        Settings s;
        std::set<int> selected, heard;
        while ((int)selected.size() < 2 + i % 4) selected.insert(rng.i((int)genres().size()));
        for (int id : selected) s.styles.emplace_back(id, i % 2 ? rng.range(0.5f, 1.25f) : 1.f);
        Composer player(872 + i, Mixed);
        player.set(s);
        auto plan = Composer::preview(s, Mixed);
        for (auto b = player.next(); !b.info.piece; b = player.next()) {
            for (auto& n : b.notes) {
                int ch = n.ch / 2;
                if (ch > CStab) continue;
                Role role = ch == CCym && plan.src[RPerc] == industrial ? RPerc : roles[ch];
                heard.insert(b.info.assigned[role]);
                if (ch == CLead) {
                    heard.insert(plan.tune);
                    // Measure the finished arrangement. Short passing tones and
                    // quiet backing are free to rub against the melody.
                    if (n.dur > 0.17f) ++melodyNotes;
                    for (const auto& v : b.notes) {
                        int part = v.ch / 2;
                        if (part < CComp || part == CLead || part > CStab || v.vel <= 0.4f) continue;
                        int gap = std::abs(n.key - v.key);
                        if (gap != 1 && gap != 13) continue;
                        float end = std::min(n.beat + n.dur, v.beat + v.dur);
                        if (end - std::max(n.beat, v.beat) > 0.35f) ++collisions;
                    }
                }
                if (ch < CBass) continue;
                int patch = b.info.patch[ch];
                CHECK(patch >= 0, "chybí nástroj v mixu %d", i);
                if (patch < 0) continue;
                const auto& p = patches()[patch];
                CHECK(n.key >= p.lo && n.key <= p.hi, "mimo rozsah %s v mixu %d", p.id, i);
            }
        }
        for (int id : selected)
            CHECK(heard.count(id), "celou skladbu mlčí %s v mixu %d", genres()[id].id.c_str(), i);
    }
    CHECK(melodyNotes > 10000 && 100 * collisions < melodyNotes,
          "dlouhé půltónové střety doprovodu s melodií v mixech %d / %d", collisions, melodyNotes);
}
