// Look at sounding parts after orchestration, not the available patches.
static void testGuitar123() {
    for (const char* genre : {"numetal","metalcore","alternativerock","rock"}) {
        const std::string_view id=genre;
        int verses=0, choruses=0, bare=0, reply=0, doubled=0, pickup=0, hammer=0;
        for (int seed=2711; seed<2723; ++seed) {
            Composer player(seed, bandOf(genre));
            player.set(mixOf({{genre,1.f}}));
            for (auto bar=player.next(); !bar.info.piece; bar=player.next()) {
                const auto& i=bar.info;
                if (i.metre!=4 || (i.section!='a' && i.section!='b')) continue;
                bool verse=i.section=='a';
                if (verse) ++verses; else ++choruses;
                int root=i.harmony->changes.front().root;
                int rhythm[16]{}, bass[16]{};
                bool kick[16]{}, lead=false, second=false, first=false, arp=false, pad=false;
                for (const auto& n:bar.notes) {
                    const int ch=n.ch/2, step=int(std::lround(4*n.beat)), key=int(std::lround(n.key));
                    lead|=ch==CLead;
                    pad|=ch==CPad;
                    arp|=ch==CArp;
                    first|=ch==CComp;
                    second|=ch==CComp2 && n.dur>=1.f;
                    if (step<0 || step>=16) continue;
                    if (ch==CKick) kick[step]=true;
                    if (ch==CBass) bass[step]=key;
                    if (ch==CComp && (!rhythm[step] || key<rhythm[step])) rhythm[step]=key;
                }
                CHECK(!pad,"%s: smyčcová výplň ve sloce nebo refrénu",genre);
                if (verse && first && !lead && !arp && !second) ++bare;
                if (verse && lead) ++reply;
                if (!verse && first && second) ++doubled;
                for (int t=1;t<16;++t) if (kick[t] && bass[t] && rhythm[t]==bass[t]+12) {
                    const int interval=mod(bass[t]-root,12);
                    if (interval==1 || interval==3 || interval==5) { ++pickup; break; }
                }
                if (verse && rhythm[10] && rhythm[11]==rhythm[10]+2 &&
                    mod(rhythm[10]-root,12)==5) ++hammer;
            }
        }
        CHECK(verses>60 && choruses>60 && bare>verses/8,"%s: prostor pro riff %d/%d",genre,bare,verses);
        if (id=="numetal")
            CHECK(pickup>(verses+choruses)/2,"nu metal: posun riffu s basou a kopákem %d",pickup);
        else if (id=="rock")
            CHECK(hammer>verses/10 && reply>verses/8,"rock: příklep %d a odpověď %d",hammer,reply);
        else
            CHECK(doubled>choruses/4 && reply>verses/8,"%s: druhá kytara v refrénu %d/%d, odpovědi %d",genre,doubled,choruses,reply);
    }
}
