// Final rehearsal of four electric bands. Keep the written harmony, form
// and solo breaks. A rhythm section can leave space for the actual riff
// instead of putting a bright lead over every repeat.
void Composer::guitar123(BarOut& out, int owner) {
    if (metre!=4 || spec.blend || have.families || have.rhythm!=RhythmAuto ||
        have.traits[Melody]>=0 || !slots[CComp].on ||
        std::any_of(std::begin(spec.locked),std::end(spec.locked),[](bool x){return x;})) return;
    const auto& id=book()[owner].id;
    const bool nu=id=="numetal", core=id=="metalcore", alt=id=="alternativerock", rock=id=="rock";
    if (!nu && !core && !alt && !rock) return;

    const auto& s=form[sec];
    const bool verse=s.letter=='a', peak=s.letter=='b', bridge=s.letter=='c', solo=s.letter=='s';
    const bool response=bar%4>=2, last=bar+1==s.bars;
    const int pick=int(combine(pieceSeed,0x61786c65)%6);
    auto trim=[&](int ch) {
        if (ch==CLead) return rock ? -1.6f : alt ? -2.4f : core ? -3.4f : -.6f;
        if (ch==CComp) return rock ? -2.2f : alt ? 1.f : core ? 5.2f : 2.4f;
        if (ch==CComp2) return alt ? 6.2f : core ? 4.7f : nu ? 3.2f : -1.3f;
        if (ch==CKick) return core || nu ? -2.5f : -1.2f;
        if (ch==CBass) return core || nu ? -1.7f : 0.f;
        if (ch==CSnare) return core ? 2.8f : nu ? 2.4f : alt ? 1.6f : .8f;
        if (ch==CHats || ch==CCym) return nu ? 1.8f : core ? .9f : alt ? 1.3f : 0.f;
        return 0.f;
    };
    for (auto& x:out.sets) {
        int ch=x.ch/2;
        x.gain+=trim(ch);
        if (ch==CComp || ch==CComp2) x.pan=ch==CComp ? -.31f : .43f;
        if (ch==CLead || ch==CComp) x.dly*=nu || core ? .18f : .50f;
    }
    for (auto& a:out.autos) if (a.kind==AutoKind::Gain) a.value+=trim(a.chan);
    out.mix.airDb+=nu ? 2.4f : core ? 1.3f : alt ? 1.f : -.6f;
    out.mix.lowDb-=nu || core ? 1.1f : .2f;
    if (rock) out.mix.presenceDb-=.75f;

    const bool song=verse || peak;
    const bool guitar=std::any_of(out.notes.begin(),out.notes.end(),[](const auto& n){return n.ch/2==CComp;});
    std::erase_if(out.notes,[&](const NoteOut& n){
        const int ch=n.ch/2;
        if (ch==CPad || ch==CCounter) return true;
        if (ch==CComp2) return rock ? song && (!response || n.beat>=2.f) : song;
        if (ch==CArp && (core || alt)) return (song || (core && bridge));
        if (ch!=CLead || !guitar || s.openingHook) return false;
        if (nu) return s.letter=='k' || (bridge && !response);
        if (core) return bridge || (verse && bar%4==0) || (s.letter=='k' && bar%2==0);
        if (alt) return verse && (bar%4==0 || (bar%4==3 && n.beat>=2));
        return verse && (bar%2==0 || n.beat<1.f);
    });
    if (!guitar || solo || !song) return;
    const auto& chords=chordsAt(bar);
    auto reg=[](int pc,int floor){return floor+mod(pc-floor,12);};
    auto play=[&](int ch,int tick,float dur,int pitch,float vel,float mute=0.f) {
        if (!slots[ch].on) return;
        const auto& patch=patches()[slots[ch].patch];
        if (pitch<patch.lo || pitch>patch.hi) return;
        const float at=tick*.25f;
        for (auto& c:chords) if (c.first>at) dur=std::min(dur,c.first-at);
        if (pitch>=52) for (auto& n:out.notes) {
            if (n.ch/2==CLead && std::abs(n.key-pitch)<1.5f &&
                n.beat<warp(at+dur) && n.beat+n.dur>warp(at)) return;
        }
        note(out,ch,at,dur,pitch,vel,ch==CComp2 ? 9.f : -3.f);
        out.notes.back().mute=mute;
    };

    for (auto& n:out.notes) if (n.ch/2==CLead) {
        // Keep the contour and refrain, play the verse nearer the nut.
        const auto& p=patches()[slots[CLead].patch];
        if (n.key>(peak ? 76 : 68) && n.key-12>=p.lo) n.key-=12;
        if (verse && !nu) {
            n.dur=std::min(n.dur,response ? .90f : .55f);
            n.vel*=.88f;
        }
    }

    if (nu) {
        // Turn a repeated muted pitch into a two-bar low-string hook.
        // Slide the whole grip with the bass on the displaced pickup,
        // always returning to the written root on the following one.
        constexpr int fret[6][2]={{1,3},{3,1},{5,3},{1,5},{3,5},{5,1}};
        int hits[16]{},count=0;
        for (const auto& n:out.notes) if (n.ch/2==CKick) {
            const int tick=std::clamp(int(4*n.beat+.5f),0,15);
            hits[tick]=1;
        }
        for (int& hit:hits) if (hit) hit=++count;
        const int shift=fret[pick][(bar+s.turn)%2];
        const bool turn=bar%4==3 && !last;
        for (auto& n:out.notes) {
            const int ch=n.ch/2;
            if (ch!=CComp && ch!=CBass) continue;
            const int stroke=hits[std::clamp(int(4*n.beat+.5f),0,15)];
            if (stroke!=(bar%2 ? 2 : 3) && !(turn && stroke==count)) continue;
            const int step=turn && stroke==count ? 1 : shift;
            if (n.key+step>patches()[slots[ch].patch].hi) continue;
            n.key+=step;
            if (ch==CComp) {
                n.mute*=.70f;
                n.slide=-.55f;
                n.slideTime=.042f;
            }
        }
        if (peak && slots[CComp2].on && response) {
            // Answer with a scraped octave, never a second sustained bed.
            const int pitch=reg(chords.front().second.root,45);
            play(CComp2,0,1.05f,pitch,.89f,.08f);
            play(CComp2,0,.98f,pitch+12,.77f,.08f);
        }
        return;
    }
    if (core) {
        // Keep the existing half-time breakdown. In the refrain let the
        // fifth ring through the double pedal, then choke both guitars.
        if (peak && !response && !last) {
            std::erase_if(out.notes,[](const auto& n){return n.ch/2==CComp || n.ch/2==CBass;});
            const int low=std::max(patches()[slots[CComp].patch].lo,
                                   slots[CBass].on ? patches()[slots[CBass].patch].lo+12 : 38);
            const int split=(pick+bar)%2 ? 6 : 8;
            for (int tick:{0,split,12,14}) {
                const auto c=chordAt(chords,.25f*tick);
                const int root=reg(c.bass,low);
                const float length=tick==0 ? split*.25f-.04f : tick==split ? (12-split)*.25f-.05f : .28f;
                play(CBass,tick,length,root-12,.9f);
                play(CComp,tick,length,root,.96f,tick>=12 ? .82f : 0.f);
                if (tick>=12) continue;
                play(CComp,tick,length,root+c.fifth,.87f);
                play(CComp2,tick,length,root+12,.82f);
                play(CComp2,tick,length,root+c.fifth,.78f);
            }
        } else if (verse && !last) {
            // Palm against the pedal, open the second string for the reply.
            for (auto& n:out.notes) if (n.ch/2==CComp && n.dur<.4f) {
                n.mute=std::max(n.mute,.64f);
                n.dur=std::min(n.dur,.21f);
            }
            if (bar%4==3) {
                int root=reg(chordAt(chords,2.f).root,49);
                play(CComp2,8,.35f,root+2,.73f);
                play(CComp2,10,.87f,root,.84f);
            }
        }
        return;
    }
    if (alt) {
        // A dry, displaced single-string question. In the open refrain
        // the second guitarist takes the low fifth on a driven amp.
        std::erase_if(out.notes,[](const auto& n){return n.ch/2==CComp;});
        const int floor=patches()[slots[CComp].patch].lo;
        const int push=(bar+pick)%2 ? 6 : 7;
        if (verse) {
            for (int tick:{0,push,10,14}) {
                if (tick==14 && (!response || last)) continue;
                const auto c=chordAt(chords,tick*.25f);
                const int root=reg(c.root,floor);
                int pitch=tick==0 ? root : tick==push ? root+7 :
                          tick==10 ? root+12 : root+((pick+s.turn)%2 ? 5 : 7);
                play(CComp,tick,tick==0 ? 1.15f : .39f,pitch,tick==0 ? .83f : .69f,
                     tick==0 || tick==10 ? .16f : .54f);
            }
        } else {
            for (int tick:{0,push,10,12,14}) {
                if (tick==14 && (!response || last)) continue;
                const auto c=chordAt(chords,tick*.25f);
                const float len=tick==0 ? push*.25f-.08f : tick==push ? (10-push)*.25f-.05f : .43f;
                const int root=reg(c.root,floor);
                play(CComp,tick,len,root,.9f);
                play(CComp,tick,len,root+12,.81f);
                if (tick==10) continue;
                if (slots[CComp2].on) {
                    const int low=reg(c.root,patches()[slots[CComp2].patch].lo);
                    play(CComp2,tick,len,low,.96f);
                    play(CComp2,tick,len,low+c.fifth,.87f);
                } else play(CComp,tick,len,root+c.fifth,.86f);
            }
        }
        return;
    }
    // Rock: let the existing opening riff stand. On its return the
    // fretting hand hammers from the fourth to the fifth over the bass.
    if (verse && bar%4==2 && !last && chords.size()==1) {
        const int root=reg(chords.front().second.root,patches()[slots[CComp].patch].lo);
        std::erase_if(out.notes,[&](const auto& n){return n.ch/2==CComp && n.beat>=warp(2.5f);});
        for (auto& n:out.notes) if (n.ch/2==CComp)
            n.dur=std::min(n.dur,std::max(.04f,warp(2.5f)-n.beat));
        play(CComp,10,.24f,root+5,.82f);
        play(CComp,11,.42f,root+7,.89f);
        play(CComp,14,.36f,root,.76f,.58f);
    }
}
