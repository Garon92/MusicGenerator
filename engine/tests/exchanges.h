// Look at the final notes, after orchestration and instrumental touch.
// Count actual handoffs, including rests in the other player's part.
static void testExchanges() {
    for (const char* genre : {"chiptune","cumbia","gospel","salsa","soul","swing"}) {
        const auto id=std::string_view(genre);
        int figures=0, replies=0;
        for (int seed=1512; seed<1524; ++seed) {
            Composer player(seed, bandOf(genre));
            player.set(mixOf({{genre,1.f}}));
            for (auto b=player.next(); !b.info.piece; b=player.next()) {
                if (b.info.section!='a' && b.info.section!='b') continue;
                float leadEnd=0;
                for (const auto& n:b.notes)
                    if (n.ch/2==CLead) leadEnd=std::max(leadEnd,n.beat+n.dur);
                int hits=0, responses=0;
                for (const auto& n:b.notes) {
                    const int part=n.ch/2;
                    if (id=="chiptune") {
                        hits+=part==CComp && n.beat<2.6f && n.key>=79 && n.dur<.4f;
                        responses+=part==CLead && n.slide<=-5 && n.slideTime<=.04f;
                    } else if (id=="salsa") {
                        hits+=part==CComp && n.key>=68 && n.dur<.25f &&
                              std::abs(n.beat-(b.info.bar%2 ? 1.5f : .5f))<.04f;
                        responses+=part==CComp && n.key>=68 && n.dur<.25f && std::abs(n.beat-2.5f)<.04f;
                    } else if (id=="cumbia") {
                        hits+=part==CPerc && n.key==73 && std::abs(n.beat-.75f)<.04f;
                        responses+=part==CPerc && n.key==73 && std::abs(n.beat-2.75f)<.04f;
                    } else if (id=="gospel") {
                        if (part==CLead) CHECK(b.info.patch[CLead]!=patchIndex("voice_ooh"),"gospel zdvojuje sbor");
                        if (part==CPad && leadEnd<2.1f) {
                            hits+=n.beat>=1.45f && n.beat<=2.05f;
                            responses+=std::abs(n.beat-3.f)<.04f;
                        }
                    } else if (id=="soul") {
                        hits+=part==CComp && n.beat>.06f && n.dur<=.39f;
                        responses+=part==CStab && n.beat>=2.45f && leadEnd<2.55f;
                    } else if (id=="swing" && part==CStab && leadEnd<=n.beat+.02f) {
                        hits+=b.info.bar%4==2 && n.beat>2.5f && n.dur<.5f;
                        responses+=b.info.bar%4==3 && n.beat>1.5f && n.dur>.7f;
                    }
                }
                figures+=hits>0;
                replies+=responses>0;
            }
        }
        CHECK(figures>=12 && replies>=12,"%s chybí charakteristické figury (%d/%d)",genre,figures,replies);
    }
}
