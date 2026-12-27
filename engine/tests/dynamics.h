// Check the score as well as the actual balance at the speakers (sound).
static void testDynamics(int generation) {
    struct Part {
        char letter;
        int bars;
        float energy = 0, power = 0, expression = 0;
        bool peak() const { return letter == 'b' || letter == 'd'; }
    };
    int pieces = 0, returns = 0, contrasts = 0, stronger = 0, duets = 0;
    for (int i = 0; i < (int)styles().size(); ++i) for (int seed = 0; seed < 12; ++seed) {
        const char* id = styles()[i].id.c_str();
        Settings s;
        s.styles = {{i, 1}};
        if (seed >= 8) {
            s.traits[Energy] = seed % 2;
            s.metre = std::array{3, 5, 6, 7}[seed - 8];
            s.bpm = seed % 2 ? 200 : 60;
        }
        Composer c(730 + seed);
        c.set(s);
        c.replay(c.seedOf(0), -1, seed % 3, 0, generation);
        std::vector<Part> parts;
        int bars = 1;
        for (int k = 0; k < bars; ++k) {
            auto b = c.next();
            auto& m = b.info;
            bars = m.pieceBars;
            if (!m.bar) parts.push_back({m.section, m.bars});
            auto& p = parts.back();
            p.energy += m.energy / p.bars;
            p.expression += b.mix.expressionDb / p.bars;
            CHECK(m.energy >= 0 && m.energy <= 1 && std::abs(b.mix.expressionDb) < 3,
                  "%s: vybočení dynamiky v taktu %d", id, k);
            for (const auto& n : b.notes) {
                if (n.ch / 2 < CTex) p.power += n.vel * n.vel / p.bars;
                if (n.ch / 2 == CCounter && p.peak() && !m.bar) ++duets;
            }
        }
        const Part *verse = nullptr, *peak = nullptr;
        for (auto& p : parts) {
            if (p.letter == 'a') verse = &p;
            if (!p.peak()) continue;
            if (verse) {
                ++contrasts;
                stronger += p.power > verse->power;
                CHECK(p.energy > verse->energy && p.expression > verse->expression,
                      "%s: sloka překryla refrén nebo drop, zrno %d", id, seed);
            }
            if (peak) {
                ++returns;
                CHECK(p.energy > peak->energy && p.expression > peak->expression,
                      "%s: ztracená gradace %c → %c, zrno %d", id, peak->letter, p.letter, seed);
            }
            peak = &p;
        }
        CHECK(peak && peak->energy > parts.back().energy, "%s: chybí uvolnění v závěru", id);
        ++pieces;
    }
    printf("  Generace %d, %d skladeb, %d návratů, silnější hra než ve sloce %d/%d, %d tónů druhého hlasu na začátku vrcholu\n",
           generation, pieces, returns, stronger, contrasts, duets);
    CHECK(returns > pieces && stronger > 0.85 * contrasts && duets > 0, "chybí kontrast v samotné hře");
}
