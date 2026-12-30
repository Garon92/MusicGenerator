#include <bit>

// Check the finished notes after arranging, collision handling and touch.
static void testPunk122() {
    int bars = 0, pairs = 0, turns = 0, stops = 0, breaks = 0, snare = 0;
    int grips[2]{}, muted[2]{}, sung = 0, high = 0, moving = 0;
    for (int i = 0; i < 8; ++i) {
        Composer player(975731 + 7919 * i);
        player.set(mixOf({{"punk", 1}}));
        instrumental(player, i);
        for (auto bar = player.next(); bar.info.piece == 0; bar = player.next()) {
            const auto& info = bar.info;
            if (info.section != 'a' && info.section != 'b') continue;
            const bool chorus = info.section == 'b';
            const auto& chords = info.harmony->changes;
            ++bars;
            int grid[ChanCount]{}, palm = 0, accented = 0;
            float last = 0;
            std::set<int> bass;
            for (const auto& n : bar.notes) {
                int ch = n.ch/2;
                int tick = std::clamp(int(std::lround(4*n.beat)), 0, 15);
                grid[ch] |= 1 << tick;
                if (ch == CSnare && (n.key == 38 || n.key == 40) && n.vel > .5f) accented |= 1 << tick;
                if (ch == CComp && n.mute > .35f) palm |= 1 << tick;
                if (ch == CComp || ch == CBass) last = std::max(last, n.beat + n.dur);
                if (ch == CBass) bass.insert((int)n.key);
                if (ch == CLead) { ++sung; high += n.key > 77; }
            }
            if (std::popcount((unsigned)chords.front().mask) == 2) ++pairs;
            if (chords.size() == 2 && chords[0].root != chords[1].root &&
                (grid[CComp] & grid[CBass] & 0x100)) ++turns;
            if (chorus && (accented & 0x1010) == 0x1010) {
                ++snare;
                if ((grid[CKick] & 0x1111) != 0x1111 && (grid[CKick] & 0x0101) == 0x0101) ++breaks;
            }
            if (info.bar%8 == 7 && grid[CComp] && grid[CBass] && last <= 2.55f) ++stops;
            if (chords.size() == 1 && bass.size() >= 3) ++moving;
            grips[chorus] += std::popcount((unsigned)grid[CComp]);
            muted[chorus] += std::popcount((unsigned)palm);
        }
    }
    printf("  punk: takty %d, kvinty %d, obraty %d, pauzy %d, doprovod virblu %d/%d, "
           "tlumení %d/%d a %d/%d, výšky %d/%d, odpovědi basy %d\n",
           bars, pairs, turns, stops, breaks, snare, muted[0], grips[0], muted[1], grips[1], high, sung, moving);
    CHECK(bars > 0 && pairs*4 > 3*bars && turns*6 > bars, "punk: scházejí kvinty a změny hmatu s basou");
    CHECK(snare*4 > bars && breaks*4 > snare*3, "punk: virbl na druhou a čtvrtou se ztrácí pod kopákem");
    CHECK(stops*12 > bars && muted[0]*grips[1] > 2*muted[1]*grips[0],
          "punk: schází společná zarážka nebo otevřený refrén");
    CHECK(sung > bars && high*20 < sung, "punk: místo krátkých odpovědí nepřiměřené sólo");
    CHECK(moving*30 > bars, "punk: basová kytara neodpovídá na riff");
}
