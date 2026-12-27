// Verify the sounding parts, including notes removed to make a grip or a
// drum fill playable. The test uses ordinary instruments from each style.
static void testPerformance() {
    int shared = 0, breaks = 0, grips = 0, muted = 0, breaths = 0, bows = 0, sweeps = 0;
    for (const char* id : {"funk", "rock", "country", "swing", "classical", "trance"}) {
        Settings s = mixOf({{id, 1}});
        s.metre = 4;
        for (int seed = 41; seed <= 48; ++seed) {
            Composer c(seed);
            c.set(s);
            c.replay(c.seedOf(0), -1, FirstPiece, 0, StyleGeneration);
            bool acoustic[ChanCount]{};
            for (int j = 0; j < 56; ++j) {
                auto out = c.next();
                const auto& b = out.info;
                for (auto& x : out.sets) acoustic[x.ch / 2] = x.bank.starts_with("kit_");
                std::map<float, int> hands;
                std::map<float, std::vector<int>> guitar;
                bool pocket = std::string_view(id) == "funk" && b.section == 'a' && b.bar % 8 == 3 &&
                              b.harmony->changes.size() == 1;
                breaks += pocket;
                for (auto& n : out.notes) {
                    int ch = n.ch / 2;
                    if (pocket && (ch == CKick || ch == CBass || ch == CComp))
                        CHECK(n.beat + n.dur <= 3.42f, "funk: kapela nedodržela společnou pauzu");
                    if (ch >= CSnare && ch <= CCym && n.key != 44 && acoustic[ch])
                        CHECK(++hands[n.beat] <= 2, "%s: bubeník potřebuje třetí ruku", id);
                    if (ch == CBass && n.vel > 0.5f && n.beat > 0)
                        for (auto& k : out.notes) if (k.ch / 2 == CKick && k.beat == n.beat && k.vel > 0.6f &&
                            std::fabs(k.ms - n.ms) < 6.f) ++shared;
                    auto& p = patches()[b.patch[ch]];
                    std::string_view family = p.fam;
                    if (ch == CComp && family == "guitar") {
                        guitar[n.beat].push_back((int)n.key);
                        muted += n.mute > 0;
                    }
                    if (ch == CLead && (family == "sax" || family == "wind" || family == "brass"))
                        breaths += b.bar % 4 == 3 && n.swell < 0 && n.beat + n.dur < out.beats;
                    bows += family == "strings" && n.swell > 0;
                }
                for (auto& a : out.autos)
                    sweeps += a.kind == AutoKind::Cut && a.value != 1 && b.section == 'a';

                // Try every hand position using unfretted strings as well.
                // All pitches of a strum must fit at the same time.
                for (auto& [at, keys] : guitar) if (keys.size() >= 2) {
                    ++grips;
                    std::sort(keys.begin(), keys.end());
                    bool dropD = patches()[b.patch[CComp]].lo == 38;
                    bool fits = false;
                    for (int pos = 1; pos <= 15 && !fits; ++pos) {
                        size_t i = 0;
                        for (int open : {dropD ? 38 : 40, 45, 50, 55, 59, 64}) {
                            int fret = keys[i] - open;
                            if (!fret || (fret >= pos && fret < pos + 4)) ++i;
                            if (i == keys.size()) { fits = true; break; }
                        }
                    }
                    CHECK(fits, "%s: nehratelný hmat v taktu %d, doba %.2f", id, j, at);
                }
            }
        }
    }
    printf("  %d společných nástupů, %d pauz, %d hmatů, %d tlumených tónů, %d nádechů, %d smyků, %d pohybů filtru\n",
           shared, breaks, grips, muted, breaths, bows, sweeps);
    CHECK(shared > 100 && breaks && grips > 100 && muted && breaths && bows && sweeps, "chybí hráčská artikulace");
}
