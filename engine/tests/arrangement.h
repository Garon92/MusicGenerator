// Sweep both sides of halfway. One shared pulse and the same players
// must survive a tiny move of the slider, even for very distant tempi.
static void testArrangement() {
    float worst = 1;
    int pairs = 0, jumps = 0;
    for (int i = 0; i < (int)styles().size(); ++i) for (int j = 0; j < i; ++j) {
        Settings s;
        s.styles = {{i, 49}, {j, 51}};
        auto a = Composer::preview(s, Mixed), oldA = Composer::preview(s, MixGeneration);
        s.styles = {{i, 51}, {j, 49}};
        auto b = Composer::preview(s, Mixed), oldB = Composer::preview(s, MixGeneration);
        ++pairs;
        if (std::max(oldA.bpm / oldB.bpm, oldB.bpm / oldA.bpm) > 1.5f) ++jumps;
        worst = std::max({worst, a.bpm / b.bpm, b.bpm / a.bpm});
        auto& first = styles()[i].id;
        auto& second = styles()[j].id;
        for (Role r : {RLead, RComp, RHarm, RForm, RKick, RBass}) {
            if (a.pianoPop && (r == RKick || r == RBass)) continue;
            CHECK(a.src[r] == b.src[r], "%s + %s: výměna hráče %d uprostřed posuvníku", first.c_str(), second.c_str(), r);
        }
        for (int p = 5; p < 100; p += 5) {
            s.styles = {{i, (float)p}, {j, (float)(100 - p)}};
            auto plan = Composer::preview(s, Mixed);
            auto represented = [&](int style) {
                return plan.tune == style ||
                       std::find(plan.src, plan.src + RoleCount, style) != plan.src + RoleCount;
            };
            CHECK((p < 30 || represented(i)) && (p > 70 || represented(j)),
                  "%s + %s: ztracený styl při %d/%d", first.c_str(), second.c_str(), p, 100 - p);
            if (p == 5 || p == 95) {
                int minor = p == 5 ? i : j;
                CHECK(plan.src[RLead] != minor && plan.src[RHarm] != minor && plan.src[RKick] != minor,
                      "%s: pětiprocentní příměs přebrala skladbu", styles()[minor].id.c_str());
            }
        }
    }
    printf("  %d dvojic, 49/51 → 51/49, dříve %d skoků > 1,5×, nyní nejvýš %.2f %%\n", pairs, jumps, 100 * (worst - 1));
    CHECK(worst < 1.03f, "skok tempa po malé změně poměru");

    auto song = mixOf({{"piano", 50}, {"pop", 50}});
    Composer player(100, Mixed);
    player.set(song);
    for (int version : {StyleGeneration, MixGeneration, StyleGeneration}) {
        player.replay(player.seedOf(0), 0, FirstPiece, 96, version);
        auto out = player.next();
        int hands = 0;
        for (auto& channel : out.sets) if (channel.bank == "piano") {
            float send = channel.ch / 2 == CComp ? 0.10f : 0.14f;
            if (version >= StyleGeneration) send *= 0.75f;
            CHECK(std::fabs(channel.rev - send) < 0.001f, "klavír převzal dozvuk předchozí skladby");
            ++hands;
        }
        CHECK(hands == 2, "při přepnutí generace se nezměnil prostor klavíru");
    }
    song.bpm = 72;
    song.morphBars = 8;
    player.set(song);
    player.skip();
    double previous = player.next().bpm;
    song.bpm = 168;
    player.set(song);
    for (int bar = 0; bar < 12; ++bar) {
        auto next = player.next().bpm;
        CHECK(next >= previous - 0.01 && next / previous < 1.09, "skok při zrychlení z 72 na 168");
        previous = next;
    }
    CHECK(std::fabs(previous - song.bpm) < 0.01, "chybí cílové tempo");

    for (int pct : {5, 10, 15, 20}) {
        auto s = mixOf({{"piano", (100 - pct) / 2.f}, {"pop", (100 - pct) / 2.f}, {"funk", (float)pct}});
        auto p = Composer::preview(s, Mixed);
        int piano = styleIndex("piano"), pop = styleIndex("pop");
        if (pct >= 10) {
            int funk = styleIndex("funk");
            CHECK(!p.pianoPop && p.src[RLead] == piano && p.tune == pop && p.src[RHarm] == pop,
                  "%d %% funku přebralo klavírní píseň", pct);
            Composer c(15, Mixed);
            c.set(s);
            bool played = false;
            constexpr Role roles[] = {RKick, RSnare, RHats, RKick, RPerc, RBass, RComp, RComp2,
                                      RPad, RArp, RLead, RLead, RStab};
            for (auto bar = c.next(); !bar.info.piece; bar = c.next())
                for (auto& n : bar.notes)
                    if (n.ch / 2 <= CStab && bar.info.assigned[roles[n.ch / 2]] == funk) played = true;
            CHECK(played, "při %d %% chybí funkový part", pct);
            continue;
        }
        CHECK(p.pianoPop && p.src[RLead] == piano && p.src[RComp] == piano && p.tune == pop &&
              p.src[RHarm] == pop && p.colour == styleIndex("funk") && p.src[RKick] < 0 && p.src[RBass] < 0,
              "%d %% funku přebralo klavírní píseň", pct);
        // Keep the notes, let the guest change the pianist's articulation.
        s.bpm = 96;
        s.metre = 4;
        Composer c(15, Mixed), plain(15, Mixed);
        c.set(s);
        s.styles = {{piano, 50}, {pop, 50}};
        plain.set(s);
        int attacks = 0, accented = 0, softened = 0;
        for (int k = 0; k < 32; ++k) {
            auto out = c.next();
            auto straight = plain.next();
            for (auto& n : out.notes) {
                int ch = n.ch / 2;
                CHECK(ch == CLead || ch == CComp, "další hráč při drobné příměsi");
                if (ch != CComp) continue;
                ++attacks;
                for (auto& m : straight.notes) {
                    if (m.ch / 2 != CComp || m.key != n.key || std::fabs(m.beat - n.beat) > 0.05f) continue;
                    accented += n.vel > m.vel * 1.02f;
                    softened += n.vel < m.vel * 0.98f;
                }
            }
        }
        CHECK(attacks > 20, "chybí doprovod pro příměs");
        CHECK(accented && softened, "%d %% funku se neprojevilo ve hře levé ruky", pct);
    }
}
