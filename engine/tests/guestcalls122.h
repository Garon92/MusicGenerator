// The lo-fi player has no rhythm part over the log drum. Let the groove
// open the verse and the pianist answer it, then reverse at the peak.
static void testGuestCalls122() {
    int calls=0, replies=0, crowded=0;
    for (int seed=82001;seed<=82012;++seed) {
        Composer c(seed, GenreGeneration);
        c.set(mixOf({{"lofi",.5f},{"amapiano",.5f}}));
        int bars=0, active=0;
        for (auto bar=c.next();bar.info.piece==0;bar=c.next()) {
            auto& i=bar.info;
            if (i.section!='a' && i.section!='b' && i.section!='d') continue;
            bool line=std::any_of(bar.notes.begin(),bar.notes.end(),[&](const auto& n) {
                return n.ch/2==CLead && i.assigned[RLead]==styleIndex("lofi");
            });
            ++bars;
            active+=line;
            if (i.section=='a') {
                if (i.bar%4<2) crowded+=line;
                else replies+=line;
            } else if (i.bar%4<2) calls+=line;
        }
        CHECK(bars>0 && active*3>=bars, "Lo-fi v amapianu zaniklo, %d ze %d taktů",active,bars);
    }
    CHECK(calls && replies && !crowded, "Lo-fi bez odpovědi nebo bez místa pro rytmus, %d/%d/%d",calls,replies,crowded);
}
