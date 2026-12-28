static void testGuitars() {
    int lock = 0, chugs = 0, lower = 0, pick = 0, tremolo = 0, shuffle = 0, jig = 0, brushes = 0;
    for (auto style : {"rock", "indie", "metal", "punk", "postrock", "blues", "country", "folk", "celtic"}) {
        std::string_view id(style);
        int rhythm = 0;
        for (int metre : {3, 4, 5, 6, 7}) {
            Settings s = mixOf({{style, 1}});
            s.metre = metre;
            for (int seed : {7, 28}) {
                Composer c(seed);
                c.set(s);
                for (int bar = 0; bar < 80; ++bar) {
                    auto o = c.next();
                    std::map<float,int> frets;
                    for (auto& n : o.notes) {
                        auto ch = n.ch/2;
                        if (id == "metal" && ch == CComp2 && n.key <= 51 && n.dur > 0.32f &&
                            patches()[o.info.patch[ch]].amp > 0) ++lower;
                        if (ch != CComp) continue;
                        const Patch& p = patches()[o.info.patch[ch]];
                        CHECK(n.beat >= 0 && n.beat < o.beats && n.key >= p.lo && n.key <= p.hi && n.dur > 0,
                              "%s: doprovod mimo hmatník nebo takt v %d, metrum %d, tón %.1f", style, bar, metre, n.key);
                        CHECK(std::string_view(p.fam) == "guitar", "%s: doprovod má být kytara", style);
                        ++rhythm;
                        ++frets[n.beat];
                        if (metre == 4 && id == "metal") {
                            if (n.mute > 0.6f) ++chugs;
                            if (n.key < 51 && n.mute > 0.6f) for (auto& k : o.notes)
                                if (k.ch/2 == CKick && k.beat == n.beat) ++lock;
                        }
                        if (id == "blues" && n.beat-std::floor(n.beat) > 0.58f) ++shuffle;
                        if (id == "celtic" && metre == 6 && std::fabs(n.beat-1.5f) < 0.04f) ++jig;
                        if (id == "postrock" && o.info.section == 'b' && n.dur < 0.28f) ++tremolo;
                    }
                    for (auto [at, count] : frets) {
                        if (id == "folk" && count == 1) ++pick;
                        if (id == "country" && count >= 2 && at >= 1) ++brushes;
                    }
                }
            }
        }
        CHECK(rhythm > 300, "%s: kytara téměř nehraje", style);
    }
    printf("  kytary: %d souher s kopákem, %d tlumených úhozů, %d prsty, %d tremolo, %d shuffle, %d jig, %d country\n",
           lock, chugs, pick, tremolo, shuffle, jig, brushes);
    CHECK(lower > 60, "metal: chybí držená spodní struna druhé kytary");
    CHECK(lock > 30 && chugs > 60 && pick > 100 && tremolo > 24 && shuffle > 30 && jig > 15 && brushes > 30,
          "kytary: schází charakteristická figura");
}
