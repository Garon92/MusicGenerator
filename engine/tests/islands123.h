static void testIslands123() {
    for (const char* genre : {"dancehall", "reggaeton", "dub", "reggae"}) {
        const auto id=std::string_view(genre);
        int bars=0, pulse=0, throws=0, answers=0, gaps=0;
        std::set<int> feet, hooks;
        for (int seed=1500; seed<1512; ++seed) {
            Composer player(seed, bandOf(genre));
            player.set(mixOf({{genre,1.f}}));
            for (auto b=player.next(); !b.info.piece; b=player.next()) {
                if (b.info.section!='a' && b.info.section!='b') continue;
                int grid[ChanCount]{};
                for (const auto& n : b.notes) {
                    const int ch=n.ch/2;
                    grid[ch]|=1<<std::lround(4*n.beat);
                    if (ch>=CBass && ch<=CStab) {
                        const auto& p=patches()[b.info.patch[ch]];
                        CHECK(n.key>=p.lo && n.key<=p.hi,"%s %s tón %.1f mimo rozsah",genre,p.id,n.key);
                    }
                }
                if (!grid[CKick] || !grid[CBass]) continue;
                ++bars;
                if (id=="dancehall" || id=="reggaeton") {
                    if (grid[CLead]) hooks.insert(b.info.patch[CLead]);
                    answers += (grid[CArp]&0xff00) && !(grid[CLead]&0xff00);
                    const int rim=grid[CSnare], kick=grid[CKick];
                    if (id=="dancehall") {
                        if ((rim&0x808)==0x808 && (kick&1) && !(kick&16)) {
                            ++pulse;
                            feet.insert(kick);
                        }
                    } else pulse += (kick&0x1111)==0x1111 && (rim&0x4848)==0x4848;
                } else {
                    pulse += (grid[CKick]&0x101)==0x100 && (grid[CSnare]&0x100) &&
                             (grid[CHats]&0x4444)==0x4444;
                    throws += b.mix.echoSend[CComp]>.9f && grid[CComp];
                    gaps += b.mix.echoSend[CSnare]>.9f && !grid[CComp] && !grid[CLead];
                }
            }
        }
        CHECK(bars>=80 && pulse*2>=bars,"%s ztrácí svůj rytmus (%d/%d)",genre,pulse,bars);
        if (id=="dancehall") CHECK(feet.size()>=3,"dancehall nemění rytmus kopáku");
        if (id=="reggaeton" || id=="dancehall") {
            CHECK(hooks.size()>=2 && !hooks.count(patchIndex("lead_soft")) &&
                  !hooks.count(patchIndex("marimba")),"%s ztrácí barvu sóla",genre);
            CHECK(answers>=8,"%s chybí odpovědi v pauzách sóla (%d)",genre,answers);
        }
        if (id=="dub")
            CHECK(throws>=10 && gaps>=10,"dub bez volného prostoru pro echo (%d/%d)",throws,gaps);
    }
}
