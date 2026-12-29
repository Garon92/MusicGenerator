// Exercise the complete plan before intro shortening. Judge the sound of the
// opening hook separately, using notes from the real composer below.
static void testForm() {
    int plans = 0;
    for (auto& style : styles()) {
        auto id = style.id.c_str();
        std::set<std::string> orders;
        std::set<int> arrivals;
        for (int seed = 1; seed <= 64; ++seed) {
            for (float variety : {0.f, 0.45f, 1.f}) {
                for (float rate : {50.f / 5, 65.f / 4, 90.f / 3.5f, 120.f / 4, 175.f / 4, 200.f / 3}) {
                    auto form = style.arrange(seed, variety, rate);
                    ++plans;
                    CHECK(!form.empty() && form.back().first == style.form.back().first, "%s: ztracený závěr", id);
                    if (variety == 0)
                        CHECK(form == style.arrange(0, 0, rate), "%s: při nulové proměnlivosti se mění forma", id);
                    std::string order;
                    int bars = 0, chorus = -1, drop = -1;
                    for (auto [letter, count] : form) {
                        if (letter == 'b' && chorus < 0) chorus = bars;
                        if (letter == 'd' && drop < 0) drop = bars;
                        char prev = order.empty() ? '-' : order.back();
                        if (prev == 'u') CHECK(letter == 'd', "%s: gradace bez vrcholu", id);
                        if (prev == 'p') CHECK(letter == 'b' || letter == 'u', "%s: kam vede stupňování?", id);
                        if (style.id == "blues" && (letter == 'b' || letter == 's'))
                            CHECK(count == 12, "blues: chybí celé dvanáctitaktové kolo");
                        CHECK(count >= 4 && count % 4 == 0, "%s: neúplná fráze", id);
                        order += letter;
                        bars += count;
                    }
                    CHECK(bars >= 2 * rate && bars <= 6 * rate && (drop >= 0 || chorus >= 0),
                          "%s: chybí vrchol nebo nesedí délka, %d taktů, %.1f za minutu", id, bars, rate);
                    if (variety == 0.45f && rate == 30.f) {
                        orders.insert(order);
                        arrivals.insert(drop < 0 ? chorus : drop);
                    }
                }
            }
        }
        CHECK(orders.size() >= 4, "%s: málo různých pořadí částí", id);
        // Jazz and blues open with the head itself.
        if (std::any_of(style.form.begin(), style.form.end(), [](auto s) { return s.first == 'a'; }))
            CHECK(arrivals.size() >= 2, "%s: první refrén nebo vrchol je vždy ve stejném taktu", id);
    }
    Settings pop = mixOf({{"pop", 1}});
    pop.metre = 4;
    pop.bpm = 120;
    pop.traits[Melody] = 1;
    int hooks = 0;
    for (int seed = 1701; seed <= 1780; ++seed) {
        Composer c(seed, bandOf("pop"));
        c.set(pop);
        int bars = 1, choruses = 0;
        bool lead = false, bass = false, full = false, hook = false;
        std::vector<float> call, reprise;
        for (int k = 0; k < bars; ++k) {
            auto out = c.next();
            auto& i = out.info;
            bars = i.pieceBars;
            if (i.section == 'i') continue;
            if (i.section == 'b' && i.bar == 0) ++choruses;
            if (choruses == 0) break;
            if (i.section != 'b') continue;
            if (choruses == 1) {
                hook = true;
                CHECK(i.bars == 8, "pop: příliš dlouhé uvedení refrénu");
                for (auto& n : out.notes) {
                    if (n.ch / 2 == CLead) {
                        if (i.bar == 0) call.push_back(n.beat);
                        if (i.bar == 4) reprise.push_back(n.beat);
                        if (i.bar % 4 == 3)
                            CHECK(n.beat + n.dur <= out.beats - 0.49f, "pop: chybí nádech před další frází, zrno %d", seed);
                    }
                    if (i.bar < 4) {
                        lead |= n.ch / 2 == CLead;
                        CHECK(n.ch / 2 != CBass && n.ch / 2 != CHats, "pop: předčasný nástup basy nebo hi-hat");
                    } else bass |= n.ch / 2 == CBass;
                }
            } else full |= i.patch[CBass] >= 0 && i.patch[CHats] >= 0 && i.patch[CLead] >= 0;
        }
        if (hook) {
            ++hooks;
            CHECK(!call.empty() && call == reprise, "pop: po čtyřech taktech se ztratil rytmus motivu, zrno %d", seed);
            CHECK(lead && bass && full, "pop: chybí melodie, přidání basy či návrat kapely, zrno %d", seed);
        }
    }
    printf("  %d plánů, %d zkrácených refrénů na úvod a návratů s kapelou\n", plans, hooks);
    CHECK(hooks >= 8, "pop: příliš málo krátkých úvodních refrénů");
}
