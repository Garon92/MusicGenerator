// Compare the same pieces, counting a bar only once even if multiple
// accompanists play a semitone away from the lead. A brief grace note or
// the attack of a new note just as the old one ends is not a collision.
static void testEnsemble() {
    struct Stats { int tune = 0, backing = 0, rub = 0, stale = 0, endings = 0; };
    auto measure = [](int generation) {
        Stats stats;
        for (int i = 0; i < (int)styles().size(); ++i) {
            for (int seed = 1; seed <= 8; ++seed) {
                Settings s;
                s.styles = {{i, 1}};
                if (seed > 4) {
                    s.styles.push_back({(i + seed * 3) % (int)styles().size(), 0.7f});
                    s.metre = seed == 5 ? 7 : seed == 6 ? 6 : 4;
                    s.swing = 0.75f;
                }
                Composer c(1);
                c.set(s);
                c.replay(seed, -1, FirstPiece, 0, generation);
                auto b = c.next();
                while (b.info.pieceBar + 1 < b.info.pieceBars) {
                    auto next = c.next();
                    auto& start = next.info.harmony->at(0);
                    bool tune = false, backing = false, rub = false, stale = false;
                    for (auto& n : b.notes) {
                        int ch = n.ch / 2;
                        if (ch == CLead) { tune = true; continue; }
                        if (ch < CComp || ch > CStab) continue;
                        backing = true;
                        int pc = mod((int)n.key, 12);
                        auto clashes = [&](const ChordChange& change, float at) {
                            return n.beat < at - 0.001f && n.beat + n.dur > at + 0.15f && !(change.mask >> pc & 1);
                        };
                        for (const auto& change : b.info.harmony->changes) stale |= clashes(change, change.phase * b.beats);
                        stale |= clashes(start, b.beats);
                        for (auto& l : b.notes) if (l.ch / 2 == CLead && std::abs(n.key - l.key) == 1) {
                            float overlap = std::min(n.beat + n.dur, l.beat + l.dur) - std::max(n.beat, l.beat);
                            rub |= overlap >= 0.18f;
                        }
                    }
                    stats.tune += tune;
                    stats.backing += backing;
                    stats.rub += rub;
                    stats.stale += stale;
                    if (generation >= EnsembleGeneration && b.info.section == 'e' && b.info.bar == b.info.bars - 2) {
                        ++stats.endings;
                        CHECK(b.info.harmony->changes.size() == 1 && next.info.harmony->changes.size() == 1 &&
                              b.info.chord == start.name && start.root == b.info.home,
                              "%s: nedohraný závěrečný akord %s → %s", styles()[i].id.c_str(), b.info.chord.c_str(), start.name.c_str());
                    }
                    b = std::move(next);
                }
            }
        }
        return stats;
    };
    auto old = measure(FormGeneration), now = measure(EnsembleGeneration);
    printf("  Půltón s doprovodem v %d/%d → %d/%d taktech melodie, přeznívání %d → %d, %d závěrů\n",
           old.rub, old.tune, now.rub, now.tune, old.stale, now.stale, now.endings);
    CHECK(now.tune >= old.tune * 0.95 && now.backing >= old.backing * 0.95, "mizí melodie nebo doprovod");
    CHECK(now.rub * 3 < old.rub && now.stale == 0 && now.endings > 100, "nesoulad melodie a doprovodu");
    for (int generation : {MotifGeneration, DynamicsGeneration}) {
        auto motif = measure(generation);
        CHECK(motif.tune >= now.tune * 0.95 && motif.rub * 10 < motif.tune &&
              motif.stale == 0 && motif.endings == now.endings, "verze %d narušila souhru nebo závěr", generation);
    }

    // A recorded edit can replace the cached harmony on the first beat of
    // the ending. The new mode applies, and the tonic stays home.
    Settings s = mixOf({{"rock", 1}});
    s.metre = 4;
    s.bpm = 120;
    s.mode = Ionian;
    Composer live(1);
    live.set(s);
    auto b = live.next();
    const int ending = b.info.pieceBars - 4;
    Settings change = s;
    change.mode = Aeolian;
    change.band[BandHarmony] = styleIndex("soul");
    change.morphBars = 1;
    auto chart = Engine::chordChart(b.info.seed, b.info.home, FirstPiece, s.bpm,
                                    {{0, s}, {ending, change}}, CurrentGeneration);
    while (b.info.pieceBar + 1 < ending) b = live.next();
    live.set(change);
    for (int k = ending; k < ending + 4; ++k) {
        b = live.next();
        CHECK(b.info.section == 'e' && b.info.key == b.info.home && b.info.mode == Aeolian &&
              k < (int)chart.size() && chart[k].at(0).name == b.info.chord,
              "po změně harmonie nesouhlasí tónina nebo mapa v taktu %d", k);
        if (k >= ending + 2)
            CHECK(b.info.harmony->at(0).mask == transpose(parseRoman("i"), b.info.home).mask(),
                  "po změně chybí závěrečný mollový akord");
    }
}
