// Bass anchors and register, including the narrow synth basses that used
// to clip requested octaves to their highest playable pitch.
static void testBass() {
    int octave = 0, walking = 0, anticipated = 0, splits = 0;
    for (auto style : {"dnb", "trap", "disco", "synthpop", "swing", "salsa", "techno", "soul"}) {
        Settings s = mixOf({{style, 1}});
        s.metre = 4;
        s.swing = 0;
        for (int seed = 1; seed <= 12; ++seed) {
            Composer c(seed, bandOf(style));
            s.key = seed - 1;
            c.set(s);
            auto b = c.next();
            int previous = -1;
            for (int i = 0; i < 32; ++i) {
                auto next = c.next();
                for (const auto& n : b.notes) if (n.ch / 2 == CBass) {
                    const auto& p = patches()[(size_t)b.info.patch[CBass]];
                    int k = (int)n.key, pc = mod(k, 12);
                    CHECK(k >= p.lo && k <= p.hi, "%s: bas %d mimo rozsah %s", style, k, p.id);
                    if (previous >= 0 && std::abs(previous - k) == 12) ++octave;
                    previous = k;
                    const auto& chord = b.info.harmony->at(n.beat / b.beats);
                    if (chord.phase == n.beat / b.beats) {
                        splits += n.beat > 0;
                        CHECK(pc == chord.bass, "%s: bas %d na začátku %s", style, k, chord.name.c_str());
                    }
                    if ((chord.mask >> pc) & 1) continue;
                    if (std::string_view(style) == "swing") ++walking;
                    else if (std::string_view(style) == "salsa" && n.beat >= 3) {
                        ++anticipated;
                        CHECK(next.info.harmony->at(0).mask >> pc & 1, "salsa: bas %d nepředjímá další akord", k);
                    } else {
                        CHECK(n.dur <= 0.5f && std::fmod(n.beat, 1.f) > 0,
                              "%s: silný nebo dlouhý bas %d mimo %s", style, k, chord.name.c_str());
                    }
                }
                b = std::move(next);
            }
        }
    }
    CHECK(octave && walking && anticipated && splits, "chybí oktávy, průchody, předjímky nebo změny akordu v taktu");
}
