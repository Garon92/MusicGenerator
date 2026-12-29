#include <bit>

// Check the score after the performers and arrangement have had their say.
// The sixteenth-note bins are used only to compare attacks with one another.
static void testPhrasing122() {
    for (const char* genre : {"classical", "baroque", "numetal", "popballad", "fado", "bachata"}) {
        const std::string_view id = genre;
        int bars = 0, arrivals = 0, pedals = 0, open = 0, locked = 0, muted = 0, exposed = 0;
        for (int seed = 1209; seed < 1217; ++seed) {
            Composer player(seed, bandOf(id));
            auto settings = mixOf({{genre, 1}});
            settings.metre = 4;
            player.set(settings);
            for (auto bar = player.next(); bar.info.piece == 0; bar = player.next()) {
                const auto& i = bar.info;
                if (i.section != 'a' && i.section != 'b') continue;
                ++bars;
                int phase = i.bar%8, grid[ChanCount]{}, damp = 0, backbeat = 0;
                for (const auto& n : bar.notes) {
                    int ch = n.ch/2, step = int(std::lround(4*n.beat));
                    if (step < 0 || step >= 16) continue;
                    grid[ch] |= 1 << step;
                    if (ch == CSnare && n.key == 38) backbeat |= 1 << step;
                    if (ch == CComp && n.mute > .5f) ++damp;
                }
                const auto& changes = i.harmony->changes;
                if (id == "classical" || id == "baroque") {
                    int dominant = mod(i.key+7,12);
                    if (phase == 6) {
                        if (changes.back().root == dominant && changes.back().bass == dominant &&
                            (id == "baroque" || (changes.size() == 2 && changes[0].root == i.key &&
                             changes[0].bass == dominant && changes[1].phase == .5f))) ++pedals;
                    } else if (phase == 7 && changes[0].root == i.key && changes[0].bass == i.key) ++arrivals;
                } else if (id == "numetal") {
                    if (std::popcount((unsigned)changes[0].mask) == 2) ++open;
                    if (grid[CKick] == grid[CComp] && grid[CKick] == grid[CBass] &&
                        std::popcount((unsigned)grid[CKick]) >= 4) ++locked;
                    if (damp >= 2) ++muted;
                    if (i.section == 'b' && phase < 4 && !grid[CLead] && grid[CComp]) ++exposed;
                } else if (id == "popballad") {
                    if (i.section == 'b' && (backbeat & 0x1010) == 0x1010) ++arrivals;
                } else if (i.section == 'a' && phase == 7 && !grid[CLead] &&
                           std::popcount((unsigned)grid[CArp]) >= (id == "fado" ? 6 : 8)) ++arrivals;
            }
        }
        if (id == "classical" || id == "baroque")
            CHECK(bars && pedals*8 == bars && arrivals == pedals,
                  "%s ztracená kadence, dominanta %d, tónika %d na %d taktů", genre, pedals, arrivals, bars);
        else if (id == "numetal")
            CHECK(bars && open*2 >= bars && locked*4 >= bars*3 && muted*2 >= bars && exposed >= 24,
                  "nu metal, kvinty %d, souhra %d, tlumení %d, riff %d na %d taktů", open, locked, muted, exposed, bars);
        else
            CHECK(arrivals >= (id == "popballad" ? 40 : 8),
                  "%s chybí odpověď kytary či malý buben v refrénu, nalezeno %d", genre, arrivals);
    }
}
