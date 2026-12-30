// Verify the acoustic changes at their sources, before normalization.
static void testBreaks122() {
    for (int seed = 1; seed <= 8; ++seed) {
        auto kit = renderKit("syn:roller:" + std::to_string(seed));
        auto original = renderKit("syn:breaks:" + std::to_string(seed));
        CHECK(original && !original->find(40, 109, 0), "nový úhoz v původní sadě");
        CHECK(kit, "chybí breakbeatová sada");
        if (!kit) continue;
        for (int take = 0; take < 4; ++take) {
            auto open = kit->find(38, 109, take), shortHit = kit->find(40, 109, take);
            CHECK(open && shortHit, "chybí varianta virblu");
            if (!open || !shortHit) continue;
            auto energy = [&](const Zone* z, int firstMs, int lastMs) {
                double sum = 0;
                for (int i = firstMs*kit->sr/1000; i < std::min((int)z->len,lastMs*kit->sr/1000); ++i) {
                    double y = kit->pcm[z->start+i]*z->gain;
                    sum += y*y;
                }
                return sum;
            };
            CHECK(energy(shortHit,0,20) > .3*energy(open,0,20) &&
                  energy(shortHit,60,130) < .20*energy(open,60,130),
                  "DnB, tlumený virbl přišel o nástup nebo ruší další příraz");
        }
    }

    for (const char* genre : {"grime", "garage", "jungle"}) {
        int uses = 0;
        for (int seed = 1; seed <= 16; ++seed) {
            Composer c(seed);
            c.set(mixOf({{genre,1}}));
            auto first = c.next();
            for (const auto& change : first.sets) if (change.ch / 2 == CKick) {
                bool twoStep = change.bank.starts_with("syn:two_step:");
                CHECK(twoStep == (std::string_view(genre)=="garage") && !change.bank.starts_with("syn:roller:"),
                      "%s, nesprávná sada %s",genre,change.bank.c_str());
                uses += twoStep || change.bank.starts_with("syn:garage:") || change.bank.starts_with("syn:breaks:");
            }
        }
        CHECK(uses > 0, "%s nevyzkoušena sada",genre);
    }
    int replies = 0, spaces = 0, cracks = 0, ghosts = 0;
    for (const char* genre : {"dnb", "garage"}) for (int seed = 1; seed <= 12; ++seed) {
        Composer c(seed);
        c.set(mixOf({{genre,1}}));
        if (std::string_view(genre)=="garage") instrumental(c, seed);        // the cuts take the place of a singer
        for (auto bar=c.next(); bar.info.piece == 0; bar=c.next()) {
            if (bar.info.section != 'd') continue;
            if (std::string_view(genre)=="dnb") {
                for (auto& n : bar.notes) if (n.ch/2==CSnare) {
                    cracks += n.key==40 && (n.beat==1 || n.beat==3);
                    ghosts += n.key==38 && n.vel<.55f;
                }
            } else {
                int cuts = 0;
                for (auto& n : bar.notes) if (n.ch/2==CLead) {
                    CHECK(bar.info.patch[CLead]==patchIndex("vocal_cut") && n.dur<.85f,
                          "UK garage, místo střihu zní souvislé sólo");
                    ++cuts;
                }
                replies += cuts>=2;
                spaces += cuts==0;
            }
        }
    }
    CHECK(cracks>300 && ghosts>50 && replies>30 && spaces>60,
          "chybí odpovědi v breaku %d/%d nebo místo pro basu v garage %d/%d",cracks,ghosts,replies,spaces);

    // Check release and stability of each new patch in a range of registers.
    for (auto id : {"vocal_cut","bass_skip","bass_roller"}) {
        const int idx = patchIndex(id);
        CHECK(idx>=0,"chybí %s",id);
        if (idx<0) continue;
        const Patch& p = patches()[idx];
        for (int rate : {24000,44100,48000}) for (int key=p.lo; key<=p.hi; key+=4) {
            Voice v;
            Note n;
            n.gate = rate/5;
            n.key = (float)key;
            n.vel = .82f;
            v.start(n,p,{},0,0,(float)rate,1234);
            float peak = 0;
            double power = 0;
            for (int i=0; i<rate && v.active; i+=kBlock) {
                float a[kBlock]{}, b[kBlock]{};
                v.render(a,b,kBlock,i<rate/8?.8f:1.75f);
                for (int j=0; j<kBlock; ++j) {
                    power += a[j]*a[j]+b[j]*b[j];
                    peak = std::max(peak,std::max(std::fabs(a[j]),std::fabs(b[j])));
                }
            }
            CHECK(!v.active && std::isfinite(power) && power>rate*.00002 && peak<1.6f,
                  "%s %d při %d Hz, energie %.4f, špička %.4f",id,key,rate,power,peak);
        }
    }
}
