#include "production.h"

namespace mg {

static constexpr Role roleOf(int channel) {
    constexpr Role owner[ChanCount] = {RKick, RSnare, RHats, RKick, RPerc, RBass, RComp, RComp2,
        RPad, RArp, RLead, RLead, RStab, RTex, RForm, RForm, RPerc, RForm};
    return owner[channel];
}

int Composer::producerOf(int channel) const {
    if (channel > CStab) return -1; // shared transitions stay with the conductor
    if (channel == CCym && spec.src[RPerc] == styleIndex("industrial")) return spec.src[RPerc];
    return spec.src[roleOf(channel)];
}

// Final handoffs between players. Preserve the characteristic rhythm and
// original note starts. For a blend the separate conductor below decides
// which guest owns a response, so never thin the guest's entire score here.
void Composer::foreground(BarOut& out, int owner) {
    if (spec.blend || have.families || have.rhythm!=RhythmAuto ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool x){return x;})) return;
    const auto& section = form[sec];
    const char l = section.letter;
    const bool verse = l=='a', peak = section.peak>=0 || l=='d';
    if (section.openingHook || (!verse && !peak && l!='b' && l!='s' && l!='c' && l!='k')) return;
    const auto& id=book()[owner].id;
    const int phase=bar%8;
    const bool response=bar%4>=2;
    const bool last=bar+1==section.bars;
    const bool reprise=section.turn || bar>=section.bars/2;
    auto playing=[&](int ch) {
        return std::any_of(out.notes.begin(),out.notes.end(),[ch](const auto& n){ return n.ch/2==ch; });
    };
    auto rest=[&](int ch) { std::erase_if(out.notes,[ch](const auto& n){return n.ch/2==ch;}); };
    if (metre==4 && !last && (verse || peak) && slots[CSnare].on) {
        if (id=="metalcore" && slots[CKick].on && playing(CComp)) {
            // Reserve the continuous double pedal for the long chord.
            // In the answering line, the feet follow the short chugs
            // and stop a sixteenth before the crash.
            if (response || (verse && !reprise)) {
                bool strikes[16]{};
                int count=0;
                for (auto& n:out.notes) if(n.ch/2==CComp) {
                    int t=std::clamp(int(4*n.beat+.5f),0,15);
                    if (t<15 && !strikes[t]) { strikes[t]=true; ++count; }
                }
                if (count>=2) {
                    rest(CKick);
                    for (int t=0;t<15;++t) if (strikes[t]) {
                        note(out,CKick,.25f*t,.23f,36,t%4?.87f:.96f);
                        if (t%4==0 && !strikes[t+1] && !strikes[t+2] && phase!=7)
                            note(out,CKick,.25f*(t+1),.18f,36,.73f);
                    }
                }
            }
        }
        if (id=="symphonicmetal" || id=="folkrock" || id=="soul") {
            // Leave fills alone. Anchor the guitars at 2 and 4, with a
            // softer rim response behind the voice in the acoustic verse.
            if (peak || phase<6) {
                bool metal=id=="symphonicmetal";
                rest(CSnare);
                for (int t : {1,3}) {
                    float v=metal?.91f:id=="soul"?.74f:peak?.81f:.65f;
                    note(out,CSnare,(float)t,metal?.45f:.32f,
                         !metal && verse && !reprise && t==1?37:38,
                         v+(t==3?.04f:-.03f),metal?-1.f:id=="soul"?13.f:6.f);
                }
                if (id=="soul" && response) note(out,CSnare,2.75f,.15f,38,.29f,7.f);
            }
        }
    }

    if (id=="ragtime" || id=="classicalguitar" || id=="flamenco" ||
        id=="ranchera" || id=="banda" || id=="singersongwriter" || id=="celtic") {
        // Shape a complete strain. A lighter return of the left hand
        // leaves room for the right hand's syncopations or ornament.
        bool rag=id=="ragtime", pick=id=="classicalguitar" || id=="flamenco";
        bool soft=l=='c' || (verse && !section.turn && phase<4);
        for (auto& n:out.notes) {
            int ch=n.ch/2;
            if (ch<CBass || ch>CStab) continue;
            bool tune=ch==CLead || ch==CCounter;
            if (soft) n.vel*=tune?.93f:rag?.76f:pick?.81f:.85f;
            else if (peak && reprise) n.vel=std::min(.99f,n.vel*(tune?1.06f:1.04f));
            if (rag && ch==CComp && (phase==3 || l=='c'))
                n.dur=std::min(n.dur,.29f);
            if (pick && !tune && phase==3 && !last && n.beat<beats-.35f)
                n.dur=std::min(n.dur,beats-.30f-n.beat);
        }
    }

    if (id=="garage" || id=="dancehall" || id=="trap") {
        // A vocal chop answers the beat. No continuous solo over the
        // verse or the first half of the breakdown.
        if (playing(CBass) && (playing(CComp) || playing(CHats)) &&
            ((verse && response) || (l=='k' && !reprise) || (peak && phase==6))) {
            rest(CLead);
            rest(CCounter);
        }
        if (verse && !section.turn && id=="garage")
            for(auto& n:out.notes) if(n.ch/2>=CBass && n.ch/2<=CStab) n.vel*=.85f;
    }

    if (!playing(CLead) || !playing(CComp)) return;
    if (id=="reggaeton") {
        // Expose the syncopated snare. A pad is for the gap after the
        // call, not a held chord underneath the whole dembow.
        rest(CPad);
        if (!response) rest(CArp);
        if (verse || !response) rest(CComp2);
    } else if (id=="soul" || id=="nudisco" || id=="electropop" ||
               id=="poprap" || id=="mandopop" || id=="filmi") {
        if (verse || !response) {
            if (id=="soul") rest(CPad);
            else rest(CStab);
            rest(CComp2);
            if (id=="mandopop" || id=="soul") rest(CArp);
            else rest(CPad);
        } else {
            if (playing(CArp)) rest(CComp2);
            if (id!="mandopop" && id!="filmi") rest(CPad);
            if (id=="nudisco") rest(CStab);
            if (id=="soul") rest(CArp);
        }
    } else if (id=="film" || id=="postrock" || id=="progressiverock") {
        // Reserve the full string desk or second guitar for the final
        // statement. Trade tremolo and held voicings on earlier passes.
        if (!peak || !reprise) {
            if (!response || playing(CArp)) rest(CComp2);
            if (response || verse) rest(CPad);
            if (playing(CArp)) rest(CStab);
        }
    }
    if (id=="bachata" || id=="norteno" || id=="pagode" || id=="bluegrass" ||
        id=="ranchera" || id=="mariachi" || id=="banda") {
        // Let the requinto, accordion or fiddle keep its approach note.
        // On simultaneous picked semitones, place the accompaniment in
        // the adjacent octave, respecting the register and hand position.
        for (auto& n:out.notes) {
            const int ch=n.ch/2;
            if (ch<CComp || ch>CArp || slots[ch].patch<0) continue;
            auto edge=[&](float pitch) {
                return std::any_of(out.notes.begin(),out.notes.end(),[&](const auto& m){
                    return m.ch/2==CLead && std::abs(n.beat-m.beat)<.05f &&
                           std::abs(std::abs(m.key-pitch)-1.f)<.25f;
                });
            };
            if (!edge(n.key)) continue;
            // Keep the bellows melody intact. The guitarist can leave
            // one string out of a strum instead of jumping an octave.
            if (id=="norteno") {
                if (std::any_of(out.notes.begin(),out.notes.end(),[&](const auto& m){
                    return &m!=&n && m.ch==n.ch && std::abs(n.beat-m.beat)<.075f && !edge(m.key);
                })) {
                    n.vel=0;
                    continue;
                }
                n.dur=std::min(n.dur,.13f);
                n.vel*=.62f;
                continue;
            }
            const auto& p=patches()[slots[ch].patch];
            bool shifted=false;
            for (float key : {n.key-12,n.key+12}) {
                if (key<p.lo || key>p.hi || edge(key)) continue;
                bool blocked=std::any_of(out.notes.begin(),out.notes.end(),[&](const auto& m){
                    return &n!=&m && m.ch==n.ch && std::abs(m.beat-n.beat)<.055f &&
                           (std::abs(m.key-key)<.5f || std::abs(m.key-key)>14.f);
                });
                if (!blocked) { n.key=key; shifted=true; break; }
            }
            if (!shifted) { n.vel*=.58f; n.dur=std::min(n.dur,.105f); }
        }
        if (id=="norteno")
            std::erase_if(out.notes,[](const NoteOut& n){ return n.vel==0; });
    }
}

#include "islands123.inc"
#include "rap123.inc"
#include "guitar123.inc"
#include "exchanges.inc"

void Composer::productionFor(BarOut& o, int owner) {
  if (!(generation >= SceneGeneration && scene(o, owner))) {
    electronic(o, owner);
    song(o, owner);
    band(o, owner);
    recital(o, owner);
    roots(o, owner);
    guitars(o, owner);
    direct(o, owner);
    // The full solo ensemble can trade phrases and leave entire
    // instruments out. Never silence an assigned guest in a blend.
    if (!spec.blend && !have.families && have.rhythm==RhythmAuto &&
        std::none_of(std::begin(spec.locked), std::end(spec.locked), [](bool x){return x;})) {
        const auto& id=book()[owner].id;
        if (id=="dancehall" || id=="reggaeton" || id=="reggae" || id=="dub")
            islands123(o,owner);
        else if (id=="poprap" || id=="modernhiphop" || id=="gangsterrap" || id=="rap")
            rap123(o,owner);
        else if (id=="numetal" || id=="alternativerock" || id=="metalcore" || id=="rock")
            guitar123(o,owner);
        else if (id=="salsa" || id=="cumbia" || id=="soul" || id=="gospel" ||
                 id=="swing" || id=="chiptune")
            exchanges(o,owner);
    }
    foreground(o, owner);
  }
    // Rewritten breaks can add or silence the kick after stageLayers.
    // Drive the sidechain and source indicators from the performed bar.
    // combineParts already does this after assembling all the guests.
    if (!spec.blend) {
        std::fill_n(layer, RStab + 1, 0.f);
        for (const auto& n : o.notes) {
            int ch = n.ch / 2;
            if (ch <= CStab && ch != CCym) layer[roleOf(ch)] = 1;
        }
    }
}

// Each player reads the same bar (including the other players' rests,
// pickups and chord changes). Only the assigned parts, with their own
// performance and automation, make it back into the ensemble.
void Composer::combineParts(BarOut& o) {
    if (have.families || spec.pianoPop || (generation < SceneGeneration && spec.pinned())) return;
    const auto& st = book();
    int owners[ChanCount];
    int distinct[RoleCount], count = 0;
    for (int c = 0; c < ChanCount; ++c) {
        const int who = owners[c] = producerOf(c);
        if (who < 0 || !slots[c].on) continue;
        if (std::find(distinct, distinct + count, who) == distinct + count)
            distinct[count++] = who;
    }
    const BarOut score = o;
    float original[RoleCount];
    std::copy_n(layer, RoleCount, original);
    for (int i = 0; i < count; ++i) {
        const int who = distinct[i];
        if (st[who].id == "piano") continue; // both hands already follow the guest's tune
        auto owns = [&](int c) { return c >= 0 && c < ChanCount && owners[c] == who; };
        BarOut part = score;
        std::copy_n(original, RoleCount, layer);
        auto previous = lastVoicing[CComp];
        if (!club(part, who)) productionFor(part, who);
        if (!owns(CComp)) lastVoicing[CComp] = std::move(previous);
        // Keep the relative order of reconfigurations on a channel.
        auto take = [&](auto& dest, const auto& from, auto channel) {
            auto mine = [&](const auto& event) { return owns(channel(event)); };
            std::erase_if(dest, mine);
            for (const auto& event : from) if (mine(event)) dest.push_back(event);
        };
        auto channel = [](const auto& event) { return event.ch / 2; };
        take(o.notes, part.notes, channel);
        take(o.sets, part.sets, channel);
        take(o.autos, part.autos, [](const Auto& a) { return a.chan; });
        for (int c = 0; c < ChanCount; ++c)
            if (owns(c)) o.mix.echoSend[c] = part.mix.echoSend[c];
        if (spec.src[RForm] == who) o.mix.expressionDb = part.mix.expressionDb;
    }
    const auto& section = form[sec];
    // Alternate the orchestra's pulse with the rhythm section. In a
    // breakbeat or fast guitar passage, timpani and spiccato in every
    // subdivision mask both the kit and the initial pick of the riff.
    const int rhythm = owners[CKick];
    if (rhythm >= 0 && (st[rhythm].family == "electronic" || st[rhythm].id == "metal" ||
                        st[rhythm].id == "punk")) {
        bool busy = std::count_if(o.notes.begin(), o.notes.end(), [](const auto& n) {
            return n.ch / 2 <= CHats;
        }) >= 9;
        if (busy) std::erase_if(o.notes, [&](const NoteOut& n) {
            int ch = n.ch / 2;
            if (owners[ch] < 0 || st[owners[ch]].id != "film") return false;
            if (ch == CPerc) return bar%4 != 3 && (n.beat >= 0.25f || bar%4 != 0);
            if (ch == CArp && bar%4 != 3)
                return static_cast<int>(std::lround(4*n.beat)) % (bar%2 ? 2 : 4) != 0;
            return false;
        });
    }
    // Long guest leads leave the fourth bar to the rhythm player.
    // Preserve the attack of the line and answer with the bass at its end.
    if (owners[CLead] >= 0 && rhythm >= 0 && owners[CLead] != rhythm &&
        st[owners[CLead]].id == "trance" && bar%4 == 3 && slots[CBass].on) {
        std::erase_if(o.notes, [&](const auto& n) {
            return n.ch/2 == CLead && n.beat >= beats*0.52f;
        });
    }
    if (spec.src[RComp] >= 0 && spec.src[RComp] != spec.src[RKick] &&
        st[spec.src[RComp]].id == "metal" && spec.share[RComp] < 0.32f) {
        // At low proportions let the riff answer once per phrase; the
        // main groove is exposed again before the next downbeat.
        const int length = spec.share[RComp] < 0.2f ? 1 : 2;
        if (bar % 4 < 4 - length - (section.peak >= 0 ? 1 : 0))
            std::erase_if(o.notes, [&](const NoteOut& n) {
                int ch = n.ch / 2;
                return ch == CComp || (ch == CComp2 && owners[CComp2] == owners[CComp]);
            });
    }
    // A secondary part can have no written entrance in the conductor's
    // form (e.g. dub chords over garage). Give the guest a short answer
    // in its own rhythm, staggered across the four-bar phrase. Never
    // double a sounding part or fill a breakdown.
    if (count >= 3 && (section.letter == 'a' || section.letter == 'b' || section.letter == 'd')) {
        int turn = 0;
        for (int i = 0; i < count; ++i) {
            int guest = distinct[i];
            if (owners[CLead] == guest || owners[CComp] == guest || owners[CBass] == guest ||
                owners[CKick] == guest || owners[CSnare] == guest || owners[CHats] == guest) continue;
            if (bar % 4 != (turn++ + 1) % 4) continue;
            if (std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                return owners[n.ch / 2] == guest;
            })) continue;
            const auto& player = st[guest];
            for (int ch : {CComp2, CArp, CStab, CPad, CPerc}) {
                if (owners[ch] != guest || !slots[ch].on) continue;
                if (ch == CPerc) {
                    if (player.percs.empty()) continue;
                    auto& part = player.percs[pieceSeed % player.percs.size()];
                    for (auto& line : part.lines) if (line.perc)
                        for (auto& e : events(line.pat, bar, 1))
                            if (e.pos >= beats / 2) note(o, ch, e.pos, 0.36f, line.key, 0.73f);
                    break;
                }
                const auto& patch = patches()[slots[ch].patch];
                const auto& cells = player.part[roleOf(ch)].pats;
                if (cells.empty()) continue;
                auto phrase = events(cells[pieceSeed % cells.size()], bar, 1);
                int hits = 0;
                for (auto& e : phrase) {
                    if (hits == 2 || e.pos >= beats) break;
                    auto c = chordAt(chordsAt(bar), e.pos);
                    auto keys = voiceChord(c, patch.voicing, 3, patch.lo,
                        std::min(patch.hi, std::max(75, patch.lo + 12)), lastVoicing[ch]);
                    if (keys.empty()) continue;
                    float gate = std::min(e.dur, ch == CPad ? 1.94f : 0.53f);
                    if (ch == CArp) note(o, ch, e.pos, gate, keys[(hits + bar/4) % keys.size()], 0.73f);
                    else for (int key : keys) note(o, ch, e.pos, gate, key, 0.66f);
                    ++hits;
                }
                if (hits) break;
            }
        }
    }

    // When two players both bring a full arrangement, keep their main
    // parts and trade the extra lines over four bars. Never take away the
    // only voice of a guest or shorten a soloist's written line.
    if (count > 1 && (section.letter == 'a' || section.letter == 'b' ||
                      section.letter == 's' || section.letter == 'd')) {
        int hits[ChanCount]{};
        for (const auto& n : o.notes) ++hits[n.ch / 2];
        auto doubled = [&](int ch) {
            if (owners[ch] < 0) return false;
            for (int primary : {CKick, CSnare, CBass, CComp, CLead})
                if (hits[primary] && owners[ch] == owners[primary]) return true;
            return false;
        };
        const bool front = hits[CLead] && (hits[CComp] || hits[CArp]);
        const bool call = bar % 4 < 2;
        const bool lastPeak = section.peak >= 0 && (section.turn || bar >= section.bars / 2);
        const bool rhythmBusy = hits[CKick] + hits[CHats] + hits[CSnare] >= 10;
        if (front) {
            // A sustained pad is much more masking than a short answer.
            // Its attack can wait for the return of the theme.
            bool thin[ChanCount]{};
            thin[CPad] = doubled(CPad) && !lastPeak && (call || rhythmBusy);
            thin[CComp2] = doubled(CComp2) && hits[CComp] && (call || hits[CArp]) && !lastPeak;
            thin[CCounter] = doubled(CCounter) && call && !lastPeak;
            thin[CStab] = doubled(CStab) && rhythmBusy && !call && hits[CComp];
            std::erase_if(o.notes, [&](const NoteOut& n) { return thin[n.ch / 2]; });
            for (auto& n : o.notes) {
                int ch = n.ch / 2;
                if (ch == CPad || ch == CComp2 || ch == CCounter)
                    n.vel *= lastPeak ? .91f : .8f;
                // Leave the opening for the theme, then bring out the
                // guest's picking as it answers the second half.
                if (ch == CArp && hits[CComp] && rhythmBusy && call && !lastPeak)
                    n.vel *= .76f;
            }
        }
    }

    // Keep the riff, bass and soloist in their written registers. A
    // different player holding strings or a pad can use an open inversion
    // above the low guitar, and lift non-common tones at the change.
    auto frets = [&](int ch) {
        if (!slots[ch].on || owners[ch] < 0) return false;
        const auto& p = patches()[slots[ch].patch];
        return p.strum && std::string_view(p.fam) == "guitar";
    };
    auto shift = [&](NoteOut& n, float key) {
        n.key = key;
        n.pan = clampf((key-64.f)/26.f, -1, 1)*.55f*spec.mix[MWide];
    };
    const bool bassGuitar = frets(CBass), rhythmGuitar = frets(CComp);
    if (count > 1 && slots[CPad].on && ((bassGuitar && owners[CPad]!=owners[CBass]) ||
        (rhythmGuitar && owners[CPad]!=owners[CComp])) &&
        std::any_of(o.notes.begin(),o.notes.end(),[](const auto& n){ return n.ch/2==CPad; }) &&
        std::any_of(o.notes.begin(),o.notes.end(),[&](const auto& n){
            int ch = n.ch/2;
            return ((ch==CBass && bassGuitar) || (ch==CComp && rhythmGuitar)) &&
                   owners[ch]!=owners[CPad] && n.key<55;
        })) {
        const auto& pad = patches()[slots[CPad].patch];
        const auto& changes = chordsAt(bar);
        const auto following = chordsAfter();
        for (auto& n : o.notes) {
            if (n.ch/2 != CPad || n.dur < .75f) continue;
            auto release = [&](float at, const Chord& chord) {
                if (at > n.beat+.08f && at < n.beat+n.dur && !chord.has((int)n.key))
                    n.dur = std::max(.08f, at-n.beat-.12f);
            };
            for (auto& [at,c] : changes) release(warp(at),c);
            if (n.beat+n.dur > beats) release(beats,following.front().second);
            if (n.key >= 55 || n.key+12 > pad.hi) continue;
            bool close = false, room = true;
            for (const auto& m : o.notes) {
                const int ch = m.ch/2;
                if (&m == &n || ch<CBass || ch>CStab ||
                    std::min(n.beat+n.dur,m.beat+m.dur)-std::max(n.beat,m.beat) < .20f) continue;
                const float distance = std::abs(m.key-(n.key+12));
                if (distance==1 || (distance==0 && (ch==CPad || ch==CLead || m.dur>=.65f)) ||
                    (ch==CLead && distance==13)) room = false;
                if (!((ch==CBass && bassGuitar) || (ch==CComp && rhythmGuitar)) ||
                    owners[ch]==owners[CPad] || m.key>=55) continue;
                const float gap = std::abs(n.key-m.key);
                close |= gap>0 && gap<5;
            }
            if (room && close) shift(n,n.key+12);
        }
    }

    // A player can add extensions after reading the score. Keep the
    // held colour (e.g. a major seventh), letting the guitar thumb play
    // the upper neighbour in a lower octave. Check that the surrounding
    // notes of the arpeggio still fit a four-fret hand position.
    if (count > 1 && frets(CArp) && !patches()[slots[CArp].patch].amp &&
        ((owners[CComp]>=0 && owners[CArp]!=owners[CComp]) ||
         (owners[CPad]>=0 && owners[CArp]!=owners[CPad]))) {
        const auto& changes = chordsAt(bar);
        auto positions = [](int key) {
            unsigned mask = 0;
            for (int open : {40,45,50,55,59,64}) {
                int fret = key-open;
                if (!fret) return ~0u;
                if (fret>0 && fret<=18) mask |= 15u << fret;
            }
            return mask;
        };
        for (auto& n : o.notes) {
            if (n.ch/2!=CArp || n.key<64 || n.dur<.45f || n.mute) continue;
            const Chord* harmony=&changes.front().second;
            for (auto& [at,c] : changes) if (warp(at)<=n.beat+.01f) harmony=&c;
            if (!harmony->has((int)n.key)) continue;
            bool neighbour = false;
            unsigned hand = ~0u;
            for (const auto& m : o.notes) {
                int ch=m.ch/2;
                if (ch==CArp && &m!=&n && std::abs(n.beat-m.beat)<.32f)
                    hand &= positions((int)m.key);
                if ((ch==CComp || ch==CPad) && owners[ch]!=owners[CArp] &&
                    m.key==n.key-1 && m.dur>=.75f &&
                    std::min(n.beat+n.dur,m.beat+m.dur)-std::max(n.beat,m.beat)>.33f)
                    neighbour=true;
            }
            if (!neighbour || !hand) continue;
            float doubled = 0;
            for (float lower : {n.key-12,n.key-24}) {
                if (lower<std::max(45,patches()[slots[CArp].patch].lo) ||
                    !(positions((int)lower) & hand)) continue;
                bool room=true, unison=false;
                for (const auto& m : o.notes) {
                    const int ch=m.ch/2;
                    if (&m==&n || ch<CBass || ch>CStab) continue;
                    if (ch==CArp && std::abs(n.beat-m.beat)<.36f &&
                        (m.key==lower || std::abs(m.key-lower)>21)) room=false;
                    if (std::min(n.beat+n.dur,m.beat+m.dur)-std::max(n.beat,m.beat)<.20f) continue;
                    const float gap = std::abs(m.key-lower);
                    if (gap==0 && (ch==CComp || ch==CPad)) unison=true;
                    if (gap==1 || (gap==0 && ch!=CArp && ch!=CComp && ch!=CPad) ||
                        (lower<55 && m.key<55 && gap>0 && gap<5) ||
                        (ch==CLead && gap==13)) room=false;
                }
                if (!room) continue;
                if (!unison) { shift(n,lower); doubled=0; break; }
                if (!doubled) doubled=lower;
            }
            if (doubled) shift(n,doubled);
        }
    }

    // Two rhythm sections can both have a left hand. Keep each written
    // attack, but clear sustained close intervals in the bass register.
    // A crossing above middle C, an octave, a passing note or a doubled
    // metal riff is intentional. The tune and bass keep their phrasing.
    if (count > 1 && owners[CBass] >= 0) {
        for (auto& n : o.notes) {
            const int ch = n.ch/2;
            if (ch < CComp || ch > CStab || ch == CLead || n.key >= 54 ||
                n.dur < .36f || owners[ch] == owners[CBass]) continue;
            for (const auto& bass : o.notes) {
                if (bass.ch/2 != CBass || bass.key >= 51) continue;
                const float gap = std::abs(n.key-bass.key);
                if (gap < .5f || gap > 4.1f) continue;
                const float overlap = std::min(n.beat+n.dur,bass.beat+bass.dur)
                                    - std::max(n.beat,bass.beat);
                if (overlap < .32f) continue;
                if (bass.beat-n.beat > .24f) {
                    n.dur = bass.beat-n.beat-.035f;
                } else {
                    // Retain the pick or hammer noise and lift the hand
                    // before the low partials build up under the bass.
                    n.dur = .21f;
                    n.vel *= .79f;
                }
                break;
            }
        }
    }

    // A break can leave only the guest's answer. Fall back to the score
    // if everybody expected someone else to play this bar.
    auto played = [](const NoteOut& n) { return n.ch / 2 <= CStab; };
    if (std::none_of(o.notes.begin(), o.notes.end(), played)) {
        o.notes = score.notes;
        o.autos = score.autos;
        if (o.notes.empty() && slots[CBass].on && spec.src[RBass] >= 0) {
            // A held chord can straddle the whole bar. Let the bass
            // anticipate the next entry instead of losing the pulse.
            int low = patches()[slots[CBass].patch].lo;
            auto root = chordsAt(bar).front().second.bass;
            note(o, CBass, 0, beats * 0.7f, low + mod(root-low, 12), 0.65f);
        }
    }
    // Both guests may cut off a muted pickup early to make room for the
    // other. A bass pickup cues the downbeat after that shared rest.
    if (section.letter == 'k' && bar + 1 == section.bars &&
        slots[CBass].on && owners[CBass] >= 0 && sounding < .5f * beats &&
        std::none_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& n) {
            return played(n) && n.beat + n.dur > .5f * beats;
        })) {
        int low = patches()[slots[CBass].patch].lo;
        auto root = chordsAt(bar).back().second.bass;
        note(o, CBass, .625f * beats, .19f * beats, low + mod(root-low, 12), .74f);
    }
    std::copy_n(original, RoleCount, layer);
    std::fill_n(layer, RStab + 1, 0.f);
    for (auto& n : o.notes) if (played(n)) {
        int channel = n.ch / 2;
        if (channel != CCym) layer[roleOf(channel)] = 1;
        if (channel < CBass) continue;
        // A borrowed chord inversion can extend below the guest's lowest
        // key. Transpose that voice by octaves, preserving its harmony.
        const auto& p = patches()[slots[channel].patch];
        while (n.key < p.lo) n.key += 12;
        while (n.key > p.hi) n.key -= 12;
    }
}

} // namespace mg
