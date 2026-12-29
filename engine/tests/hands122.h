// Look at sounding notes, including their performed attack offsets.
static void testHands122() {
    for (const char* genre : {"ragtime", "flamenco"}) {
        const bool piano = std::string_view(genre) == "ragtime";
        int bars = 0, wrong = 0, pulse = 0, grips = 0, crossed = 0, ties = 0;
        int attacks = 0, cupped = 0, answers = 0, tremolos = 0, stops = 0;
        int bare = 0, down = 0, up = 0, fans = 0, resolution = 0;
        for (int seed = 0; seed < 8; ++seed) {
            Composer player(975731 + 7919 * seed, bandOf(genre));
            player.set(mixOf({{genre, 1}}));
            for (auto bar = player.next(); bar.info.piece == 0; bar = player.next()) {
                const auto& i = bar.info;
                if (i.section != 'a' && i.section != 'b' && i.section != 'c' && i.section != 's') continue;
                ++bars;
                int bass = 0, hands = 0, brush = 0, repeats = 0, pitch = -1;
                bool melody = false, drum = false;
                const NoteOut *low[4]{}, *high[4]{};
                for (const auto& n : bar.notes) {
                    const int part = n.ch/2;
                    const int p = i.patch[part];
                    melody |= part == CLead;
                    if (piano) {
                        if (p != patchIndex("piano") && p != patchIndex("piano_bright")) ++wrong;
                        if (part == CBass && (n.beat == 0 || n.beat == 2)) ++bass;
                        if ((part == CComp && n.key >= 63) || (part == CLead && n.key < 63)) ++crossed;
                        if (part == CLead && n.beat != std::floor(n.beat) && n.beat+n.dur > std::ceil(n.beat)+.04f) ++ties;
                    } else {
                        if (p != patchIndex("gtr_nylon") && p != patchIndex("perc")) ++wrong;
                        if (part == CPerc && n.key == 39) hands |= 1 << (int)std::lround(2*n.beat);
                        if (part == CPerc && n.key == 33) drum = true;
                        if (part == CPerc && n.key == 39 && n.mute > 0) ++cupped;
                        if (part == CPerc && n.key == 39 && n.pan < 0 && std::fmod(n.beat,.5f) == .25f) ++answers;
                        if (part == CComp && n.nail > .65f) ++attacks;
                        if (part == CComp && n.mute > .8f) ++stops;
                        if (part == CLead) {
                            for (int j=1; j<=4; ++j) {
                                if (std::abs(n.beat-.19f*j) >= .001f) continue;
                                if (pitch < 0) pitch = (int)n.key;
                                if (pitch == n.key) repeats |= 1 << (j-1);
                            }
                        }
                    }
                    if (part != CComp) continue;
                    if (std::abs(n.beat-1.64f) < .02f || std::abs(n.beat-1.82f) < .02f) ++brush;
                    const int slot = piano ? (n.beat == 1 ? 0 : n.beat == 3 ? 1 : -1) :
                                              (n.beat == 2 ? 2 : n.beat == 2.5f ? 3 : -1);
                    if (slot < 0) continue;
                    if (!low[slot] || n.key < low[slot]->key) low[slot] = &n;
                    if (!high[slot] || n.key > high[slot]->key) high[slot] = &n;
                }
                if (piano) {
                    if (i.metre == 4 && bass == 2) ++pulse;
                    for (int pos : {0, 1})
                        if (low[pos] && high[pos]->key > low[pos]->key && high[pos]->key-low[pos]->key <= 12) ++grips;
                } else {
                    const int accents = i.bar%2 ? 0x15 : 0x09;
                    if (i.metre == 6 && (hands & accents) == accents) ++pulse;
                    if (melody && !drum) ++bare;
                    if (repeats == 15 && !drum) ++tremolos;
                    if (brush >= 6 && low[2]) ++fans;
                    if (low[2] && low[2]->ms < high[2]->ms) ++down;
                    if (low[3] && low[3]->ms > high[3]->ms) ++up;
                    const auto& h = i.harmony->changes;
                    if (i.bar%2 && h.size() == 2 && h.front().root == mod(i.key+1,12) &&
                        h.back().root == i.key && std::abs(h.back().phase - 2.f/3) < .01f) ++resolution;
                }
            }
        }
        CHECK(bars && wrong == 0 && pulse == bars, "%s jiné barvy %d, puls %d/%d",genre,wrong,pulse,bars);
        if (piano) {
            CHECK(grips == 2*bars && crossed == 0 && ties > bars/4,
                  "ragtime, akordy %d, křížení %d, synkopy %d na %d taktů",grips,crossed,ties,bars);
        } else {
            CHECK(attacks > 12 && cupped > 12 && answers > 12 && tremolos > 0 && stops > 12,
                  "flamenco, nehet %d, tlumené tlesky %d, odpovědi %d, tremolo %d, zastavení %d",
                  attacks, cupped, answers, tremolos, stops);
            CHECK(bare > 12 && fans > 12 && down > 12 && up > 12 && resolution > 12,
                  "flamenco, sólo %d, vějíř %d, dolů %d, vzhůru %d, kadence %d",bare,fans,down,up,resolution);
        }
    }
}
