// Final phrase handoffs for the automatic solo ensemble. The form and
// the harmonic rhythm are still those of the piece. Don't add a section
// player unless the part actually exists in this performance.
void Composer::exchanges(BarOut& out, int owner) {
    const auto& id=book()[owner].id;
    const auto& s=form[sec];
    const char l=s.letter;
    const bool peak=s.peak>=0, late=bar>=s.bars/2;
    const bool body=l=='a' || l=='b' || l=='s' || l=='c' || l=='d';
    const bool turn=bar%4==3, last=bar+1==s.bars;
    const bool alternate=(pieceSeed+bar/4+s.turn)%2;
    auto trim=[&](int ch,float db) {
        for (auto& x:out.sets) if (x.ch/2==ch) x.gain+=db;
        for (auto& x:out.autos) if (x.chan==ch && x.kind==AutoKind::Gain) x.value+=db;
    };
    auto rest=[&](int ch,float from,float to) {
        std::erase_if(out.notes,[&](const NoteOut& n) {
            return n.ch/2==ch && n.beat>=from && n.beat<to;
        });
        for (auto& n:out.notes) if (n.ch/2==ch && n.beat<from && n.beat+n.dur>from)
            n.dur=std::max(.03f,from-n.beat-.035f);
    };
    auto active=[&](int ch) {
        return std::any_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& n){ return n.ch/2==ch; });
    };
    if (metre!=4 && !(id=="swing" && metre==3) && !(id=="soul" && metre==6)) return;
    if (id=="chiptune") {
        // The second pulse is an arpeggiator. Let it cut off at
        // tracker steps instead of sustaining a soft chord behind
        // the whole line. Change inversion on the answering burst.
        trim(CComp,1.65f);
        trim(CLead,1.2f);
        trim(CKick,-1.45f);
        out.mix.presenceDb+=1.1f;
        out.mix.airDb+=1.65f;
        if (!body) return;
        int pulse=0;
        for (auto& n:out.notes) {
            const int ch=n.ch/2;
            if (ch==CComp) {
                const bool up=n.beat<2.6f && (pulse++%3==1) &&
                              ((bar%2==0)==(n.beat<2.f)) && (peak || alternate);
                if (up && n.key<=76 && std::none_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& x) {
                        return x.ch/2==CLead && std::abs(n.key+12-x.key)<2 &&
                               x.beat<n.beat+n.dur && x.beat+x.dur>n.beat;
                    })) n.key+=12;
                if (n.beat<2.6f) n.dur=std::min(n.dur,peak ? .23f : .32f);
            } else if (ch==CLead && n.dur>.44f && !last) {
                // A short pitch ramp into accented notes. Never leave
                // the LFO warbling through the entire sustained line.
                if (n.beat<.1f && bar%2==0) {
                    n.slide=alternate ? -5.f : -12.f;
                    n.slideTime=.032f;
                }
                n.dur=std::min(n.dur,peak ? .85f : .62f);
                n.swell=-.18f;
            }
        }
        return;
    }
    if (id=="salsa" || id=="cumbia") {
        const bool son=id=="salsa";
        trim(CPerc,son ? 3.f : 3.75f);
        trim(CStab,2.1f);
        trim(CLead,1.4f);
        trim(CComp,son ? -.6f : .6f);
        out.mix.presenceDb+=son ? 1.65f : 2.f;
        out.mix.airDb+=son ? 2.45f : 1.2f;
        if (!body) return;
        for (auto& n:out.notes) {
            if (n.ch/2==CPerc) {
                // In the bell section the open rim answers the heel,
                // or the short scraper leads into the llamador.
                if (son && (n.key==75 || n.key==56)) n.vel*=peak ? 1.18f : 1.07f;
                if (!son && n.key==70) n.vel*=1.13f;
            }
            if (!son && n.ch/2==CLead && n.dur>.55f) {
                n.swell=bar%2 ? -.38f : .32f;
                n.dur=std::min(n.dur,turn ? .6f : .95f);
            }
        }
        const auto& chords=chordsAt(bar);
        if (son && slots[CComp].on && active(CComp) && (peak || late)) {
            // The right hand keeps an octave figure around the
            // guajeo. Alternate the third and fifth over a two-side
            // and three-side clave. Keep the written anticipation.
            for (float at : { .5f, 1.5f, 2.5f }) {
                if ((bar%2 && at==.5f) || (!(bar%2) && at==1.5f)) continue;
                auto c=chordAt(chords,at);
                const int step=at==2.5f ? c.fifth : std::max(c.third,0);
                const int key=production::registerAt(c.root+step,68);
                if (std::any_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& n){
                    return (n.ch/2==CLead || n.ch/2==CComp) && std::abs(n.key-key)<2 &&
                           n.beat<warp(at+.2f) && n.beat+n.dur>warp(at)-.04f;
                })) continue;
                note(out,CComp,at,.21f,key,peak ? .78f : .66f,-5.f);
            }
        } else if (!son && active(CPerc) && active(CBass) && !last) {
            // A short, quieter return scrape between the long downstrokes.
            for (float at : { .75f, 2.75f }) {
                if (!peak && (at<2)==alternate) continue;
                if (std::none_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& n){
                    return n.ch/2==CPerc && (n.key==73 || n.key==74) && std::abs(n.beat-warp(at))<.2f;
                })) note(out,CPerc,at,.14f,73,peak ? .28f : .22f,-6.f);
            }
        }
        return;
    }
    if (id=="swing") {
        // A two-bar horn answer follows the soloist, first short
        // then held over the swung upbeat. The rhythm section keeps
        // walking through the handoff.
        trim(CLead,1.8f);
        trim(CStab,1.8f);
        trim(CHats,1.25f);
        out.mix.presenceDb+=1.f;
        if (!body || !active(CBass) || !slots[CStab].on || last ||
            (!peak && !late) || bar%4<2) return;
        const float at=beats-(turn ? 2.5f : 1.5f);
        const auto c=chordAt(chordsAt(bar),at);
        rest(CLead,warp(at)-.04f,beats);
        rest(CStab,0,beats);
        const int hi=nearestInMask(turn ? 66 : 70,c.mask());
        const int lo=stepInMask(hi,c.mask(),-1);
        for (int k : {hi,lo}) note(out,CStab,at,turn ? 1.16f : .32f,k,turn ? .7f : .62f,4.f);
        return;
    }
    if (id!="gospel" && id!="soul") return;
    const bool gospel=id=="gospel";
    trim(CLead,gospel ? 2.2f : 1.9f);
    trim(CBass,-1.2f);
    trim(CKick,-1.7f);
    trim(CStab,1.75f);
    trim(CComp2,1.15f);
    out.mix.presenceDb+=gospel ? 2.6f : 2.15f;
    if (!gospel) out.mix.airDb-=.85f;
    if (!body) return;
    const bool answer=turn || (peak && bar%4==1);
    // Keep the organ and choir out of the first call. The low
    // midrange opens up for the solo and the snare in the verse.
    if (!peak && !answer && active(CComp)) {
        rest(CPad,0,beats);
        if (!late && !s.turn && bar%2==0 && active(CLead)) rest(CComp2,0,beats);
    }
    if (gospel && slots[CPad].on && answer && !last && active(CComp)) {
        // Two short, voiced choir replies. Keep a common tone across
        // the second chord rather than doubling every piano attack.
        const float at=alternate ? 1.5f : 2.f;
        rest(CLead,warp(at)-.04f,beats);
        rest(CPad,0,beats);
        const int centre=nearestInMask(63,chordAt(chordsAt(bar),at).mask());
        for (float t : {at,3.f}) {
            const auto c=chordAt(chordsAt(bar),t);
            int k=nearestInMask(centre,c.mask());
            for (int step : {-1,0,1}) {
                int pitch=step ? stepInMask(k,c.mask(),step) : k;
                note(out,CPad,t,t==3 ? .85f : .52f,pitch,peak ? .75f : .60f,step*6.f);
            }
        }
    }
    if (!gospel && answer && active(CStab) && active(CComp) && !last)
        rest(CLead,warp(metre==6 ? 2.f : 2.5f),beats);
    for (auto& n:out.notes) {
        if (n.ch/2==CComp) {
            if (n.beat<.06f || n.beat>=warp(beats-.5f)) n.vel*=1.08f;
            else n.dur=std::min(n.dur,gospel ? .47f : .38f);
        }
        if (n.ch/2==CLead && n.dur>.42f && n.beat>=warp(.5f)) {
            n.slide=-.6f;
            n.slideTime=.086f;
        }
    }
}
