// Keep the middle of the verse open for a rapper. A crate cut, a low
// ostinato, a pitched loop and a sung refrain need different amounts of
// space even when all four tracks share a backbeat.
void Composer::rap123(BarOut& out, int owner) {
    const auto& id=book()[owner].id;
    const bool gang=id=="gangsterrap", rap=id=="rap";
    const bool modern=id=="modernhiphop", pop=id=="poprap";
    if (!(gang || rap || modern || pop) || spec.blend || metre!=4 ||
        have.families || have.rhythm!=RhythmAuto ||
        std::any_of(std::begin(spec.locked),std::end(spec.locked),[](bool x){return x;})) return;

    const auto& s=form[sec];
    const bool verse=s.letter=='a', hook=s.letter=='b', build=s.letter=='p' || s.letter=='c';
    const bool last=bar+1==s.bars, stop=bar%8==7, reply=bar%4>=2;
    const bool late=s.turn || bar>=s.bars/2;
    const auto& harmony=chordsAt(bar);
    auto chord=[&](int t) { return chordAt(harmony,.25f*t); };
    auto reg=[](int pc,int low){return low+mod(pc-low,12);};
    auto play=[&](int ch,int t,float length,int key,float velocity,float ms=0.f){
        note(out,ch,t*.25f,length,key,velocity,ms);
    };
    auto trim=[&](int ch,float db) {
        for (auto& v:out.sets) if (v.ch/2==ch) v.gain+=db;
        for (auto& v:out.autos) if (v.chan==ch && v.kind==AutoKind::Gain) v.value+=db;
    };
    // Put the crack and top of the snare ahead of the warm keyboard.
    // Avoid adding sub to the already heavy long 808 in the pop tracks.
    trim(CKick,rap ? -.4f : -1.2f);
    trim(CSnare,gang ? 1.8f : .7f);
    trim(CHats,modern ? .4f : pop ? 1.65f : rap ? -.45f : .45f);
    trim(CComp,gang ? -.8f : rap ? .6f : 2.25f);
    trim(CLead,gang ? -2.7f : rap ? -1.6f : -.6f);
    trim(CBass,modern || pop ? -3.2f : -.6f);
    out.mix.v[MGlue]=.9f;
    out.mix.v[MSide]*=.78f;
    out.mix.echoSend[CComp]+=rap ? .22f : .16f;
    out.mix.echoSend[CLead]+=.07f;
    out.mix.echoSend[CSnare]+=rap || gang ? .18f : .12f;
    out.mix.drumRoom*=1.24f;
    out.mix.presenceDb+=modern || pop ? 1.95f : rap ? 1.2f : .5f;
    out.mix.airDb+=pop ? 1.25f : modern ? -.45f : .4f;
    if (have.reverb<0) out.mix.v[MRev]*=pop ? .9f : 1.1f;
    if (have.bass<0) out.mix.lowDb+=gang ? .4f : rap ? .5f : -1.5f;

    // Preserve the arranged stops and the exposed pickup. Keep a clock
    // under the returning bass in breakdowns.
    if (!verse && !hook && !build) {
        for (auto& n:out.notes) {
            const int ch=n.ch/2;
            if (ch==CPad || ch==CArp || ch==CCounter) n.vel*=.68f;
            if (ch>=CLead && ch<=CStab && s.letter!='e')
                n.dur=std::min(n.dur,.78f);
        }
        return;
    }
    const bool thin=(s.openingHook && bar<4) || build;
    const bool full=hook && !thin;
    const bool turn=bar%4==3;
    Rng loop(combine(pieceSeed,0x72617031));
    const int pattern=loop.i(3), shift=loop.i(4), contour=loop.i(3);
    const bool reverse=loop.chance(.5f);
    // Keep an actual composed pop refrain, including its transposed
    // reprises. A verse instead has one clipped cue and a short answer.
    std::erase_if(out.notes,[&](const NoteOut& n) {
        const int ch=n.ch/2;
        if (ch==CLead && pop && (hook || build)) return false;
        if (ch==CCym && (n.key==49 || n.key==57) && full && bar==0) return false;
        if (ch==CPerc && pop && full && reply) return false;
        return ch<=CStab || ch==CRiser;
    });
    for (auto& n:out.notes) if (n.ch/2==CLead) {
        n.dur=std::min(n.dur,turn ? .61f : 1.05f);
        if (n.beat>3.64f) n.vel*=.8f;
    }
    // A repeatable two-bar kick conversation. Change the weak stroke on
    // the way back into the hook, not the location of both downbeats.
    const int offset=(bar+int(reverse))%2;
    const int first=gang ? (pattern==0 ? 2 : 6) : rap ? (pattern==0 ? 3 : 6) :
                    modern ? (pattern==0 ? 3 : 7) : 6;
    const int second=offset ? 10 : gang ? 10 : modern ? 9 : 8;
    const bool cut=last && !full;
    const bool spare=verse && !late && (bar%4==1 || turn);
    auto low=[&](int t,float length,float level,int interval=0) {
        if (thin && !late && t && !build) return;
        const int pitch=reg(chord(t).bass+interval,gang ? 28 : 29);
        play(CBass,t,length,pitch,level,gang ? 6 : 1);
    };
    if (!build || !last) {
        play(CKick,0,.39f,36,full ? .97f : .89f);
        if (!spare && !thin) play(CKick,first,.27f,36,offset ? .71f : .79f);
        if (!cut) play(CKick,second,.35f,36,.87f);
        if (!cut && !thin && (full || (offset && !spare)))
            play(CKick,turn ? 15 : pattern==1 ? 13 : 14,.27f,36,full ? .76f : .65f);
        const bool doubled=gang && first==2 && !spare && !thin;
        low(0,doubled ? .35f : rap ? .74f : modern ? 1.78f : 1.45f,full ? .91f : .82f);
        if (!spare && !thin && (gang || rap || (full && first<=6)))
            low(first,doubled ? 1.72f : second==8 && first==6 ? .42f : .78f,.73f,rap && reply ? chord(first).fifth : 0);
        if (!cut) low(second,rap ? .89f : modern ? 1.36f : 1.15f,.85f);
        if (!cut && !thin && (turn || (full && offset)))
            low(14,.36f,.72f,turn && gang ? -1 : chord(14).fifth);
    }

    for (int tick : {4,12}) {
        if (cut && tick==12) continue;
        const bool clap=modern || pop;
        play(CSnare,tick,.27f,clap ? 39 : 38,full ? .93f : .8f,gang ? 12 : 5);
        if (full && (!rap || reply))
            play(CCym,tick,.19f,clap ? 38 : 39,.64f,clap ? -4 : 9);
    }
    if (!thin && (turn || ((rap || gang) && offset))) play(CSnare,7,.10f,38,.36f,3);
    // The closed hat keeps the offbeat late. In contemporary hip-hop
    // one open eighth gives way to a three-stroke pickup.
    for (int t=0;t<16;t+=2) {
        if ((cut && t>=12) || (thin && !late && t%4==2)) continue;
        const bool roll=modern && t==14 && !thin && (turn || (full && offset));
        if (roll) {
            for (int j=0;j<3;++j) note(out,CHats,3.5f+j/6.f,.10f,42,.49f+.09f*j);
        } else {
            const bool open=(full && t==(offset ? 6 : 14)) || (rap && t==6 && reply);
            const float v=open ? .70f : t%4 ? .49f : .65f;
            play(CHats,t,open ? .39f : .15f,open ? 46 : 42,v, t%4 ? 6.f : -3.f);
        }
    }
    if (!thin) {
        const int at=offset ? 5 : 9;
        play(CHats,at,.12f,42,.42f,2);
        if (full || turn || (gang && reply)) play(CHats,at+2,.12f,42,.53f,4);
        if (!cut && (gang || rap || full)) play(CHats,offset ? 11 : 3,.15f,42,.49f,2);
    }

    // One high voice rings under the cut. The lower keys are retriggered
    // around the snare, leaving a gap in the middle of the phrase.
    const int split=gang ? 9 : rap ? 10 : modern ? 9 : 7;
    auto slice=[&](int tick,int end,bool single,float vel) {
        const auto c=chord(tick);
        const int root=reg(c.root,gang ? 52 : rap ? 55 : 54);
        const bool hollow=gang && (!tick || !c.minor());
        const int color=hollow || c.third<0 ? c.fifth : c.third;
        const int top=c.seventh>0 ? c.seventh : hollow ? 12 : c.fifth;
        const bool flip=tick==split && (offset || reply);
        const float span=.25f*(end-tick);
        if (!single) play(CComp,tick,span*.42f,root,vel*.92f);
        play(CComp,tick,span,root+(flip ? top : color),vel,4);
        if (!single && !build) {
            const int lag=rap ? 3 : gang ? 2 : 1;
            play(CComp,tick+lag,span*.49f,root+(flip ? color : top),vel*.89f,9);
        }
    };
    const bool open=verse && (gang || rap) && (bar%4==1 || stop);
    if (!build || !last) {
        const int start=gang ? 0 : rap ? (offset ? 2 : 0) : modern ? 1 : 0;
        slice(start,split,open || build,full ? .79f : .75f);
        if (!cut) {
            slice(split,16,build || (!full && !reply),.75f);
            if ((full || (rap && reply)) && !stop) play(CComp,split+4,.22f,reg(chord(split+4).root,54),.63f);
        }
    }

    if (gang || rap) {
        // A low piano warning lands on the fifth and folds back to the
        // root. The more syncopated rap beat keeps the call at phrase ends.
        const bool call=gang ? (bar%4==0 || (full && bar%4==2)) :
                              (turn || (full && bar%4==0));
        if (call && !build) {
            const int start=gang ? 2 : pattern==1 ? 9 : 6;
            const auto c=chord(start);
            const int root=reg(c.root,(gang ? 51 : 56)+shift);
            play(CLead,start,gang ? .38f : .22f,root+c.fifth,.73f);
            play(CLead,start+(gang ? 4 : 2),gang ? .62f : .24f,root,.73f);
            if (full && late && !stop) play(CLead,start+6,.22f,root+c.fifth,.61f);
        }
        if (!cut && !thin && !call && (full || turn || (rap && reply))) {
            const int pos=gang ? 6 : 3;
            play(CStab,pos,.22f,reg(chord(pos).root,55),full ? .76f : .61f);
            if (full && offset) play(CStab,10,.21f,reg(chord(10).root,55),.71f);
        }
    } else {
        const bool sing=modern ? (!turn && (!reply || full || late)) : (verse && !turn);
        if (sing) {
            // A pitched loop keeps its contour over chord changes.
            // Raise the answer when it returns. Keep the final beat clear.
            const int entry=pop ? (offset ? 6 : 2) : (offset ? 3 : 0);
            const auto c=chord(entry);
            const int center=(full ? 68 : 61)+shift;
            const int top=nearestInMask(center+(contour==1 ? 3 : 0),c.mask());
            const int tail=stepInMask(top,c.mask(),contour==2 ? 1 : -1);
            play(CLead,entry,full ? .62f : .32f,top,full ? .79f : .67f);
            if (modern || reply) play(CLead,entry+3,.31f,tail,.63f);
            if (full && offset) play(CLead,entry+7,.36f,top,.69f);
        }
        if (!cut && !thin && ((full && reply) || (turn && !pop))) {
            const auto c=chord(10);
            const int key=nearestInMask(68+shift,c.mask());
            play(CArp,10,.27f,key,.61f);
            play(CArp,13,.35f,stepInMask(key,c.mask(),-1),.57f);
        }
    }
}
