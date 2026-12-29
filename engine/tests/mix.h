// Judge the actual attacks as well as the plan. A form, a resting
// instrument and a loaded sample bank make no sound by themselves.
static void testMix() {
    const int piano = styleIndex("piano"), pop = styleIndex("pop");
    float last = 0;
    for (int percent = 100; percent >= 0; --percent) {
        Settings s = mixOf({{"piano", (float)percent}, {"pop", (float)(100 - percent)}});
        auto p = Composer::preview(s, MixGeneration);
        CHECK(!last || (p.bpm >= last && p.bpm - last < 1), "skok tempa při %d %% klavíru", percent);
        last = p.bpm;
        if (percent && percent < 100) {
            CHECK(p.src[RLead] == piano && p.src[RComp] == piano && p.src[RHarm] == pop && p.src[RForm] == pop,
                  "nevhodné obsazení při %d %% klavíru", percent);
            CHECK(p.stretch[RComp] == 1 && p.stretch[RKick] == 1, "poloviční nebo dvojitá rychlost");
        }
        auto now = Composer::preview(s, Mixed);
        if (percent >= 5 && percent < 25)
            CHECK(now.src[RComp] == piano && now.src[RLead] == pop, "malý podíl převzal melodii při %d %%", percent);
        if (percent >= 25 && percent <= 85)
            CHECK(now.src[RComp] == piano && now.src[RLead] == piano && now.tune == pop &&
                  now.src[RHarm] == pop && now.src[RForm] == pop, "chybí pop pro dvě ruce při %d %%", percent);
        if (percent > 85)
            CHECK(now.src[RComp] == piano && now.src[RLead] == piano && now.src[RKick] < 0 && now.src[RBass] < 0 &&
                  now.src[RHarm] == piano, "malý podíl rozbil sólový klavír při %d %%", percent);
    }

    int backbeats = 0, pushes = 0;
    for (float weight : {0.25f, 0.49f, 0.5f, 0.51f, 0.75f, 1.f}) for (int seed = 1; seed <= 16; ++seed) {
        Settings s = mixOf({{"pop", 1 - weight}, {"piano", weight}});
        Composer c(seed, weight == 1 ? bandOf("piano") : Mixed);
        c.set(s);
        auto banks = Composer::banks(s, c.seedOf(0), Mixed);
        CHECK(std::count(banks.begin(), banks.end(), "piano") && (weight < 0.5f || banks.size() == 1),
              "chybné načtení nástrojů pro klavír");
        bool drum = false, bass = false, verse = false, chorus = false;
        int bars = 1;
        for (int i = 0; i < bars; ++i) {
            auto out = c.next();
            auto& b = out.info;
            bars = b.pieceBars;
            CHECK(weight == 1 || b.metre == 4, "ztracený popový takt");
            bool left = false, right = false;
            for (auto& n : out.notes) {
                int ch = n.ch / 2;
                if (ch == CComp || ch == CLead) {
                    CHECK(b.patch[ch] == patchIndex("piano"), "jiný nástroj v klavírním partu");
                    if (ch == CLead) {
                        right = true;
                        CHECK(n.key >= 62, "pravá ruka klesla do doprovodu");
                    } else {
                        left = true;
                        if (weight == 0.5f && b.section == 'b') {
                            if (n.beat == 1 || n.beat == 3) ++backbeats;
                            if (n.beat == 1.5f && n.dur > 0.75f) ++pushes;
                        }
                        const auto& chord = b.harmony->at(n.beat / out.beats);
                        CHECK(n.key <= 60 && (chord.mask >> mod((int)n.key, 12) & 1), "levá ruka mimo akord či rejstřík");
                    }
                } else {
                    CHECK(weight < 0.5f && ch <= CBass && b.section != 'i', "nežádoucí vrstva %d v taktu %d", ch, i);
                    drum |= ch == CKick;
                    bass |= ch == CBass;
                }
            }
            if (b.section == 'a' || b.section == 'b') {
                CHECK(left && right, "chybí ruka v taktu %d, zrno %d", i, seed);
                verse |= b.section == 'a';
                chorus |= b.section == 'b';
            }
        }
        CHECK(verse && chorus && drum == (weight < 0.5f) && bass == drum, "chybí sloka, refrén či rytmus");
    }

    CHECK(backbeats > 200 && pushes > 30, "v klavírním refrénu chybí popový rytmus levé ruky");
    auto solo = mixOf({{"piano", 1}, {"pop", 1}});
    solo.band[BandBacking] = piano;
    CHECK(Composer::preview(solo, Mixed).src[RPad] < 0, "zamčený klavír přidal třetí ruku");
    solo.metre = 6;
    solo.bpm = 113;
    solo.band[BandLead] = styleIndex("chiptune");
    solo.band[BandDrums] = styleIndex("reggae");
    Composer band(77, Mixed);
    band.set(solo);
    auto bar = band.next();
    CHECK(bar.info.metre == 6 && std::abs(bar.bpm - 113) < 0.01 &&
          bar.info.assigned[RLead] == solo.band[BandLead] && bar.info.assigned[RKick] == solo.band[BandDrums],
          "automatika přepsala ruční volbu");

    Settings next = mixOf({{"punk", 1}, {"reggaeton", 1}, {"neosoul", 1}, {"garage", 1}, {"hiphop", 1}});
    next.morphBars = 8;
    auto target = Composer::preview(next, Mixed);
    for (auto [i, weight] : next.styles)
        CHECK(std::count(target.src, target.src + RoleCount, i), "%s bez role v pětici", styles()[i].id.c_str());
    band.set(next);
    for (int k = 0; k < next.morphBars; ++k) {
        bar = band.next();
        auto& a = bar.info.assigned;
        CHECK(a[RKick] == a[RSnare] && a[RKick] == a[RHats], "rozpad soupravy při přechodu");
    }
    CHECK(std::equal(target.src, target.src + RoleCount, bar.info.assigned), "po přechodu chybí cílové obsazení");
}
