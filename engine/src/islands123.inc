void Composer::islands123(BarOut& out, int owner) {
    const auto& id=book()[owner].id;
    const bool hall=id=="dancehall", dembow=id=="reggaeton", dub=id=="dub";
    if (!hall && !dembow && !dub && id!="reggae") return;
    if (metre!=4 || spec.blend || have.families || have.rhythm!=RhythmAuto ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){return lock;})) return;

    const auto& section=form[sec];
    const bool verse=section.letter=='a', chorus=section.peak>=0 || section.letter=='b';
    const bool call=bar%4<2, close=bar+1==section.bars;
    const int phase=bar%8;
    const unsigned cell=unsigned(combine(pieceSeed,0x69736c65)%4);
    auto active=[&](int ch) {
        return std::any_of(out.notes.begin(),out.notes.end(),[ch](const NoteOut& n){ return n.ch/2==ch; });
    };
    auto stroke=[&](int ch,int tick,int key,float strength,float ms) {
        const float at=tick*.25f;
        const float t=warp(at);
        for (const auto& n : out.notes)
            if (n.ch/2==ch && (ch!=CPerc || n.key==key) && std::abs(n.beat-t)<.1f) return;
        note(out,ch,at,key==46 ? .41f : .18f,key,strength,ms);
    };
    const bool rhythm=active(CKick) && active(CBass);
    const bool band=rhythm && !section.openingHook && (chorus || verse || section.letter=='s');
    // Keep the side stick and shaker separate above the sustained bass.
    // The dry channels and their section gain envelopes move together.
    auto trim=[&](int ch) {
        if (hall || dembow) {
            switch (ch) {
            case CKick: return -1.7f;
            case CSnare: return hall ? 3.2f : 2.5f;
            case CHats: return hall ? 4.1f : 5.f;
            case CPerc: return 4.8f;
            case CComp: return 2.7f;
            case CArp: return 2.f;
            case CLead: return 1.5f;
            default: return 0.f;
            }
        }
        switch (ch) {
        case CSnare: return dub ? 3.f : 1.f;
        case CHats: return dub ? 4.6f : 2.6f;
        case CPerc: return dub ? 4.9f : 2.6f;
        case CComp: return dub ? 2.f : .8f;
        default: return 0.f;
        }
    };
    for (auto& c:out.sets) c.gain+=trim(c.ch/2);
    for (auto& a:out.autos) if (a.kind==AutoKind::Gain) a.value+=trim(a.chan);
    out.mix.airDb+=hall ? 2.8f : dembow ? 1.8f : dub ? 2.2f : 1.5f;
    if (have.reverb<0) out.mix.v[MRev]*=dub ? .76f : .83f;
    if (hall || dembow) {
        out.mix.presenceDb+=hall ? 1.8f : 2.3f;
        out.mix.drumColour+=.16f;
        out.mix.v[MDly]*=.62f;
        out.mix.v[MGlue]=std::max(out.mix.v[MGlue],.72f);
        if (!band) return;
        // Two related but different grooves. In dancehall the rim stays on
        // the fourth sixteenth, while the foot and low note trade pickups.
        // In dembow the foot stays in four, and the rim always answers twice.
        if (!close && phase!=7 && slots[CSnare].on && slots[CHats].on) {
            std::erase_if(out.notes,[](const NoteOut& n){
                const int ch=n.ch/2;
                return ch==CKick || ch==CSnare || ch==CHats;
            });
            if (hall) {
                const bool late=((bar/2+cell+section.turn)%3==0);
                const int lift=late && !call ? 7 : 6;
                stroke(CKick,0,36,.94f,0);
                stroke(CKick,lift,36,.78f,-3);
                if (bar%2 || chorus) stroke(CKick,8,36,.84f,1);
                if (chorus || !call) stroke(CKick,bar%2 && late ? 13 : 14,36,.75f,-3);
                stroke(CSnare,3,37,.88f,1);
                stroke(CSnare,11,37,.82f,5);
                if (chorus || !call) stroke(CSnare,14,39,.63f,7);
                if (chorus && phase%4==1) stroke(CSnare,6,39,.68f,6);
                for (int t:{0,4,8,12}) stroke(CHats,t,42,t%8 ? .49f : .65f,-4);
                if (chorus) for (int t:{3,6,10,15}) stroke(CHats,t,42,t==10 ? .63f : .40f,4);
            } else {
                for (int t:{0,8}) {
                    stroke(CKick,t,36,.96f,0);
                    stroke(CKick,t+4,36,chorus ? .88f : .81f,0);
                    stroke(CSnare,t+3,38,chorus ? .90f : .82f,-2);
                    stroke(CSnare,t+6,38,chorus ? .74f : .64f,4);
                    stroke(CHats,t+2,42,.66f,-3);
                    stroke(CHats,t+6,42,.57f,0);
                    if (chorus || !call) {
                        stroke(CHats,t,42,.43f,1);
                        stroke(CHats,t+4,42,.46f,3);
                    }
                }
            }
        }
        // Open and closed strokes alternate across the two bars. The
        // answering high drum stays out of the pickup into the next part.
        if (!close && slots[CPerc].on) {
            for (int t:{2,6,10,14}) stroke(CPerc,t,70,chorus ? .68f : .52f,7);
            if (!call || chorus) {
                stroke(CPerc,hall ? 5 : 7,63,.56f,4);
                stroke(CPerc,hall ? 10 : 13,61,.64f,-5);
            }
        }
        // Keep the harmony in short chops. Retain the written hook and
        // its responses, but give each player their own half of the bar.
        const bool voice=active(CLead);
        std::erase_if(out.notes,[&](const NoteOut& n){
            const int ch=n.ch/2;
            if (ch==CPad || ch==CCounter) return true;
            if (ch==CArp && voice) return call || n.beat<2.f;
            if (ch==CLead && verse && !call) return n.beat>=2.f;
            if (ch==CComp && voice && !call && n.beat>=2.f) return true;
            return false;
        });
        for (auto& n:out.notes) {
            const int ch=n.ch/2;
            if (ch==CComp || ch==CArp) {
                n.dur=std::min(n.dur,hall ? .19f : .29f);
                n.vel=std::min(.89f,n.vel*1.14f);
                n.ms+=ch==CComp ? 5.f : -4.f;
            } else if (ch==CLead) {
                n.dur=std::min(n.dur,hall ? .45f : chorus ? .77f : .52f);
                if (n.key>76 && n.key-12>=patches()[slots[CLead].patch].lo) n.key-=12;
            } else if (ch==CBass) {
                const float end=n.beat+n.dur;
                if (dembow) {
                    // Shorten the sub just before a strong dembow stroke.
                    for (float rim:{.75f,2.75f})
                        if (n.beat+.24f<rim && end>rim) n.dur=std::min(n.dur,rim-n.beat-.045f);
                } else n.dur=std::min(n.dur,bar%2 ? .93f : 1.14f);
            }
        }
        // Answer from the lower octave of the horn or keyboard instead
        // of a permanently running mallet arpeggio.
        if (!close && !call && slots[CArp].on && !active(CArp)) {
            const int a=hall ? 9 : 8;
            for (int t:{a,cell%2 ? 12 : 13}) {
                const float at=.25f*t;
                if (std::any_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& n){
                    return n.ch/2==CLead && n.beat<warp(at)+.29f && n.beat+n.dur>warp(at);
                })) continue;
                auto c=chordAt(chordsAt(bar),at);
                note(out,CArp,at,.23f,nearestInMask(t==a ? 64 : 60,c.mask()),t==a ? .74f : .64f,4.f);
            }
        }
        return;
    }

    // One drop. The high hat foot keeps time while the hand ghosts
    // either side of the skank. The bass and rim on three stay exposed.
    if (!band || close) return;
    for (int t:{2,6,10,14}) {
        stroke(CHats,t,42,t==6 || t==14 ? .70f : .58f,6);
        if (chorus || dub) stroke(CPerc,t,70,t%8==6 ? .66f : .54f,-9);
    }
    if (!call || phase==5) {
        stroke(CHats,1,42,.39f,-3);
        stroke(CHats,7,42,.47f,5);
        if (phase!=7) stroke(CHats,13,42,.43f,-3);
    }
    if (dub) {
        // Throw a single bright chord into a gap, then leave the return
        // to the delay line. Never layer a pad on top of its tail.
        std::erase_if(out.notes,[&](const NoteOut& n){
            const int ch=n.ch/2;
            if (ch==CPad || ch==CCounter) return true;
            if (phase==3 || (phase==7 && !chorus)) return ch>=CComp && ch<=CStab;
            return phase==2 && (ch==CComp || ch==CComp2) && n.beat>1;
        });
        if (phase==2 && slots[CComp].on && !active(CComp)) {
            const auto c=chordAt(chordsAt(bar),.5f);
            int k=nearestInMask(62,c.mask());
            note(out,CComp,.5f,.19f,k,.73f,4.f);
            note(out,CComp,.5f,.18f,stepInMask(k,c.mask(),1),.69f,8.f);
        }
        if (phase==2) out.mix.echoSend[CComp]=.96f;
        if (phase==3) out.mix.echoSend[CSnare]=.91f;
        if (phase==5) stroke(CPerc,13,61,.63f,-7);
    } else {
        // Short lead pickup, then leave the horn or bubble organ space
        // to answer at the end of the phrase.
        if (verse && !call) std::erase_if(out.notes,[&](const NoteOut& n){
            return (n.ch/2==CLead || n.ch/2==CCounter) && n.beat>=2.5f;
        });
        if (!call) stroke(CPerc,11,63,.57f,6);
    }
}
