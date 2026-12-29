static void testGuitars() {
    int lock = 0, chugs = 0, lower = 0, pick = 0, tremolo = 0, shuffle = 0, jig = 0, brushes = 0;
    int train = 0, walk = 0, cuts = 0, ring = 0, returnStroke = 0, pedal = 0, slides = 0;
    int builds = 0, moving = 0, rolls = 0, walls = 0, swells = 0;
    int separated = 0, sustained = 0, palm = 0, rockBrush = 0, breath = 0, longShuffle = 0;
    int gallops = 0, twang = 0;
    for (auto style : {"rock", "indie", "metal", "punk", "postrock", "blues", "country", "folk", "celtic"}) {
        std::string_view id(style);
        int rhythm = 0;
        for (int metre : {3, 4, 5, 6, 7}) {
            Settings s = mixOf({{style, 1}});
            s.metre = metre;
            for (int seed : {7, 28}) {
                Composer c(seed, bandOf(style));
                c.set(s);
                for (int bar = 0; bar < 80; ++bar) {
                    auto o = c.next();
                    std::map<float,int> frets;
                    std::set<int> strings, walking;
                    int accents = 0, taps = 0, bent = 0;
                    for (auto& n : o.notes) {
                        auto ch = n.ch/2;
                        if (ch >= CBass && ch <= CStab) {
                            const auto& patch = patches()[o.info.patch[ch]];
                            CHECK(n.beat >= 0 && n.beat < o.beats && n.dur > 0 &&
                                  n.key >= patch.lo && n.key <= patch.hi && n.vel > 0 && n.vel <= 1,
                                  "%s: hlas %s mimo rozsah v metru %d, takt %d", style, patch.id, metre, bar);
                        }
                        if (id == "country" && metre == 4 && ch == CSnare && n.key == 38) {
                            accents += (n.beat == 1 || n.beat == 3) && n.vel > 0.5f;
                            taps += n.beat != std::floor(n.beat) && n.vel < 0.45f;
                        }
                        if (id == "blues" && metre == 4 && ch == CBass && n.beat == std::floor(n.beat))
                            walking.insert((int)n.key);
                        if (ch == CLead) {
                            if (id == "celtic" && metre == 6 && n.dur < 0.16f) ++cuts;
                            if (id == "celtic" && metre == 6 && o.info.bar%4 == 1 && n.beat >= 1.5f &&
                                n.beat+n.dur <= 2.6f && n.dur > 0.6f) ++breath;
                            if (id == "blues" && n.slide < -0.5f) ++bent;
                        }
                        if (id == "metal" && ch == CComp2 && n.key <= 51 && n.dur > 0.32f &&
                            patches()[o.info.patch[ch]].amp > 0) ++lower;
                        if (id == "country" && ch == CComp2 && n.slide < -0.8f &&
                            o.info.patch[ch] == patchIndex("gtr_twang")) ++twang;
                        if (ch != CComp) continue;
                        const Patch& p = patches()[o.info.patch[ch]];
                        CHECK(n.beat >= 0 && n.beat < o.beats && n.key >= p.lo && n.key <= p.hi && n.dur > 0,
                              "%s: doprovod mimo hmatník nebo takt v %d, metrum %d, tón %.1f", style, bar, metre, n.key);
                        CHECK(std::string_view(p.fam) == "guitar", "%s: doprovod má být kytara", style);
                        ++rhythm;
                        ++frets[n.beat];
                        strings.insert((int)n.key);
                        if (id == "folk" && n.dur > 0.65f && n.legato > 0.3f) ++ring;
                        if (id == "country" && n.dur > 0.48f && n.beat == 1.f && n.key >= 53) ++returnStroke;
                        if (id == "indie" && n.key >= 64 && n.dur > 1.1f) ++pedal;
                        if (metre == 4 && id == "metal") {
                            if (n.mute > 0.6f) ++chugs;
                            if (n.mute > 0.6f) for (auto& b : o.notes) {
                                if (b.ch/2 != CBass) continue;
                                if (b.beat < n.beat && b.beat + b.dur > n.beat + 0.06f) {
                                    CHECK(mod((int)(n.key - b.key), 12) == 0,
                                          "metal: druhý úhoz se rozchází s drženou basou");
                                    ++sustained;
                                    if (n.beat - b.beat >= 0.48f) ++gallops;
                                }
                                if (b.beat != n.beat) continue;
                                CHECK(n.key > b.key, "metal: podladěná kytara a basa hrají unisono");
                                ++separated;
                            }
                            if (n.key < 51 && n.mute > 0.6f) for (auto& k : o.notes)
                                if (k.ch/2 == CKick && k.beat == n.beat) ++lock;
                        }
                        if (id == "punk" && o.info.section == 'b' && n.mute >= 0.36f) ++palm;
                        if (id == "blues" && n.dur > 0.7f && n.slide < -0.5f) ++longShuffle;
                        if (id == "rock" && n.beat > 0 && n.key >= 52 && n.mute == 0) {
                            for (auto& low : o.notes)
                                if (low.ch/2 == CComp && low.beat < n.beat && low.beat+low.dur > n.beat+0.12f &&
                                    low.key == n.key-12) ++rockBrush;
                        }
                        if (id == "blues" && n.beat-std::floor(n.beat) > 0.58f) ++shuffle;
                        if (id == "celtic" && metre == 6 && std::fabs(n.beat-1.5f) < 0.04f) ++jig;
                        if (id == "postrock" && o.info.section == 'b' && n.dur < 0.28f) ++tremolo;
                    }
                    train += accents == 2 && taps >= 1;
                    walk += walking.size() >= 3;
                    slides += bent > 0;
                    if (id == "postrock" && metre == 4 && o.info.section == 'a' && frets.size() >= 3) {
                        // A roll is a repeated fret, not a flurry of arpeggio notes.
                        std::map<int,int> strokes;
                        bool amp = false, swell = false;
                        for (const auto& n : o.notes) {
                            if (n.ch/2 == CComp && n.dur < 0.28f) ++strokes[(int)n.key];
                            if (n.ch/2 == CComp2 && patches()[o.info.patch[CComp2]].amp > 0) {
                                amp = true;
                                swell |= n.swell > 0.5f;
                            }
                        }
                        rolls += std::any_of(strokes.begin(), strokes.end(), [](auto pair){ return pair.second >= 3; });
                        walls += amp;
                        swells += swell;
                        ++builds;
                        moving += strings.size() >= 2;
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
    CHECK(sustained > 20, "metal: chybí dvojice úhozů nad jedním basovým tónem");
    CHECK(gallops > 20, "metal: basa se znovu rozezní při každé osmině riffu");
    CHECK(twang > 20, "country: v pauzách chybí odpověď vytahovanou strunou");
    CHECK(lower > 60, "metal: chybí držená spodní struna druhé kytary");
    CHECK(separated > 50 && palm > 15 && rockBrush > 20,
          "kytary: oddělení od basy %d, tlumení v refrénu %d, návraty přes znějící strunu %d",
          separated, palm, rockBrush);
    CHECK(breath > 5 && longShuffle > 20, "chybí nádech v jigu (%d) nebo delší bluesové sklouznutí (%d)",
          breath, longShuffle);
    CHECK(train > 20 && returnStroke > 50, "country: schází slabé meziúdery nebo doznívající tah přes struny");
    CHECK(walk > 30 && slides > 10, "blues: chybí kráčející basa nebo vytahování tónů");
    CHECK(cuts > 12 && ring > 300, "keltská taneční ozdoba nebo měkký úhoz prstem se ztratily");
    CHECK(builds > 10 && moving > builds*0.8 && pedal > 40,
          "post-rock: chybí pohyb mezi strunami (%d/%d), indie: držená struna %d", moving, builds, pedal);
    CHECK(rolls > builds/2 && walls > builds/3 && walls < builds && swells > 0,
          "post-rock: v klidné části schází tremolo (%d), proměny zkreslené kytary (%d/%d) nebo náběhy (%d)",
          rolls, walls, builds, swells);
    CHECK(lock > 30 && chugs > 60 && pick > 100 && tremolo > 24 && shuffle > 30 && jig > 15 && brushes > 30,
          "kytary: schází charakteristická figura");
}
