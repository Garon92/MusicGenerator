// Performance decisions above the note patterns. A player can answer, lay out for
// a phrase or take the foreground, without changing the harmony or the clock.
#include "production.h"
#include <bit>

namespace mg {
namespace direction {
enum Player { Machine, Dance, Pulse, Dub, Hard, Roll, Break, Bell, Crate, Half, Heavy,
              Riff, Pocket, Combo, Island, Latin, String, Keys, Chamber, Orchestra,
              Chorus, Ballad, Drift, Arcade, Raga };
enum Bed { Raw, Lift, Hold };
struct Profile {
    std::string_view id;
    Player player;
    Bed bed;
    float low, mid, air;
};

constexpr Profile profiles[] = {
#include "../data/direction.inc"
};

const Profile& forStyle(int index) {
    // Look up names once, with the same stable index used to resolve the score.
    static const auto list = [] {
        std::vector<const Profile*> result(styles().size());
        for (auto& p : profiles) {
            int i = styleIndex(p.id);
            if (i >= 0) result[i] = &p;
        }
        return result;
    }();
    static constexpr Profile neutral{"", Machine, Hold, 0, 0, 0};
    auto p = list[index];
    return p ? *p : neutral;
}

// The compressor follows the player, not the chosen sample. Attack is in
// milliseconds. Release follows subdivisions of the current quarter note.
struct Room {
    float attack, release, duck, saturation, ambience;
};

static Room room(const Profile& p) {
    switch (p.player) {
    case Machine:
        if (p.id == "dnb") return {17, .24f, .43f, .18f, .60f};
        if (p.id == "techno") return {13, .32f, .78f, .23f, .44f};
        return {10, .33f, .66f, .19f, .68f};
    case Hard:  return {16, .28f, .87f, .22f, .48f};
    case Roll:  return {12, .21f, .34f, .12f, .55f};
    case Dance: return {15, .29f, .65f, .10f, .76f};
    case Pulse: return {12, .26f, .62f, .06f, .84f};
    case Dub:   return {16, .34f, .59f, .10f, .71f};
    case Break: return {18, .22f, .40f, .13f, .80f};
    case Bell:  return {14, .21f, .55f, .15f, .59f};
    case Crate: return {8, .26f, .44f, .19f, .73f};
    case Half:  return {15, .30f, .42f, .13f, .57f};
    case Heavy: return {18, .20f, .37f, .16f, .79f};
    case Riff:  return {22, .28f, .47f, .07f, .94f};
    case Pocket:return {20, .19f, .45f, .04f, .87f};
    case Combo: return {25, .31f, .38f, -.10f, 1.06f};
    case Island:return {21, .22f, .43f, .05f, .83f};
    case Latin: return {23, .18f, .39f, -.05f, .93f};
    case Chorus:return {16, .26f, .56f, .04f, .89f};
    case Ballad:return {22, .27f, .49f, -.08f, .94f};
    case Arcade:return {9, .18f, .48f, -.06f, .52f};
    case Drift: return {24, .38f, .74f, -.10f, 1.13f};
    case Chamber: case Orchestra: return {30, .39f, .42f, -.16f, 1.18f};
    case Keys: case Raga: case String: return {26, .30f, .38f, -.14f, 1.01f};
    }
    return {12, .25f, .72f, 0, 1};
}

struct Trim { std::string_view style; float low, mid, air; };
static const Trim& adjustment(int index) {
    static const std::vector<Trim> values = [] {
        constexpr Trim table[]{
#include "../data/studio.inc"
        };
        std::vector<Trim> result(styles().size());
        for (auto item : table) {
            int k = styleIndex(item.style);
            if (k >= 0) result[k] = item;
        }
        return result;
    }();
    return values[index];
}
} // namespace direction

bool completeDirections() {
    if (std::size(direction::profiles) != styles().size()) return false;
    for (size_t i=0; i<styles().size(); ++i)
        if (direction::forStyle((int)i).id != styles()[i].id) return false;
    return true;
}

void Composer::balance(MixState& mix) const {
    mix.levelled = generation >= SceneGeneration, mix.song = 1u | (uint32_t)(pieceSeed ^ pieceSeed >> 32);
    if (session.seed) {
        mix.lowDb += session.low, mix.presenceDb += session.presence, mix.airDb += session.air, mix.spread += session.spread;
        mix.v[MRev] = std::max(0.f, mix.v[MRev] * (1 + 2 * session.room) + .4f * session.room);
        mix.v[MGlue] = clamp01(mix.v[MGlue] + session.glue);
    }
    // Use the sounding proportions, not the next slider position. Changing the
    // selected drummer must not abruptly flip the colour of the entire ensemble.
    for (size_t i=0; i<now.size(); ++i) if (now[i] > 0) {
        const auto& p = direction::forStyle((int)i);
        const auto& eq = direction::adjustment((int)i);
        const auto r = direction::room(p);
        const auto& style = book()[i];
        // A written score has no other tone than the one of its desk.
        mix.lowDb += now[i]*(style.tone[0] + (style.scene ? 0 : p.low + eq.low));
        mix.presenceDb += now[i]*(style.tone[1] + (style.scene ? 0 : p.mid + eq.mid));
        mix.airDb += now[i]*(style.tone[2] + (style.scene ? 0 : p.air + eq.air));
        mix.spread += now[i]*style.tone[3];
        mix.subDb += now[i]*style.tone[4], mix.topDb += now[i]*style.tone[5];
        mix.tape += now[i]*style.tape;
        mix.old += now[i]*style.old;
        for (int band=0; band<3; ++band) mix.press[band] += now[i]*style.press[band];
        mix.around += now[i]*style.around;
        mix.loop += now[i]*style.loop;
        mix.level += now[i]*style.level;
        mix.loud += now[i]*style.loud;
        mix.ring += now[i]*style.ring;
        for (int k=0; k<2; ++k) mix.sides[k] += now[i]*style.sides[k];
        mix.drumAttack += now[i]*(r.attack - 12);
        mix.drumRelease += now[i]*(r.release - .25f);
        mix.duckBeats += now[i]*(r.duck - .72f);
        mix.drumColour += now[i]*r.saturation;
        mix.drumRoom += now[i]*(r.ambience - 1);
        // Sparse plucked attacks need a little more headroom over the room tail.
        if (p.id == "tango" || p.id == "celtic" || (p.id == "fado" && (spec.blend || have.families)))
            mix.expressionDb += .85f*now[i];
    }
}

void Composer::direct(BarOut& out, int owner) {
    using namespace direction;
    if (have.families) return;
    const auto& p = forStyle(owner);
    auto id = p.id;
    const auto& s = form[sec];
    const char l = s.letter;
    const bool body = l=='a' || l=='b' || l=='c' || l=='d' || l=='s';
    const bool peak = s.peak >= 0, verse = l=='a', last = bar==s.bars-1;
    const bool late = bar>=s.bars/2, solo = l=='s';
    const bool response = bar%4>=2;
    const int phase = bar%8, phrase = bar/4;
    const bool odd = (phrase+s.turn)%2;
    const bool spare = (combine(pieceSeed,0x646972) & 1) != 0;
    const float progress = (float)bar/std::max(1,s.bars-1);
    auto sounding = [&](int ch) {
        return std::any_of(out.notes.begin(),out.notes.end(),[ch](const auto& n){ return n.ch/2==ch; });
    };
    auto remove = [&](int ch) {
        std::erase_if(out.notes,[ch](const auto& n){return n.ch/2==ch;});
    };
    auto pulse = [&](int ch, int tick, float dur, int pitch, float vel, float shift = 0.f) {
        if (slots[ch].on && tick*.25f < beats) note(out,ch,tick*.25f,dur,pitch,vel,shift);
    };
    auto chord = [&](int tick) { return chordAt(chordsAt(bar),tick*.25f); };
    auto gain = [&](int ch, float db) {
        for(auto& c:out.sets) if (c.ch/2==ch) c.gain+=db;
        for(auto& a:out.autos) if (a.chan==ch && a.kind==AutoKind::Gain) a.value+=db;
    };
    // Dropping the kick should not strand a single short chord for
    // sixteen bars. Rebuild the pulse from the outside in, leaving the
    // last beat clear before the next section.
    if (metre==4 && l=='k' && !spec.blend && !sounding(CKick)) {
        auto low = [&](int t, float dur, float vel) {
            if (!slots[CBass].on) return;
            auto& bass = patches()[slots[CBass].patch];
            pulse(CBass,t,dur,production::registerAt(chord(t).bass,bass.lo),vel);
        };
        if (id=="techhouse" || id=="electroswing") {
            if (!sounding(CHats)) for (int t:{2,6,10,14}) {
                if (last && t>10) continue;
                pulse(CHats,t,.23f,late && t==10?46:42,(t==6?.6f:.49f)+progress*.14f);
                if (response && late && t!=14) pulse(CHats,t+1,.12f,42,.35f);
            }
            if (late && !sounding(CBass)) {
                low(2,.31f,.75f);
                if (!last) low(response?7:10,.35f,.83f);
                out.autos.push_back({0,CBass,AutoKind::Cut,.34f+.43f*progress,1.3f});
            }
            if (late && !last) {
                pulse(CKick,0,.49f,36,.81f);
                if (response) pulse(CKick,8,.49f,36,.74f);
            }
        } else if (id=="rap" || id=="jazzrap" || id=="gangsterrap") {
            if (!sounding(CSnare)) {
                pulse(CSnare,4,.34f,late?38:37,.72f,11);
                if (!last) pulse(CSnare,12,.42f,38,.78f,15);
            }
            if (!sounding(CHats) && (late || response))
                for (int t=0;t<(last?12:16);t+=2) pulse(CHats,t,.2f,42,t%4?.4f:.61f);
            if (late || response) {
                pulse(CKick,0,.58f,36,.86f);
                if (!last) pulse(CKick,10,.53f,36,.81f);
                if (!sounding(CBass)) low(0,1.16f,.74f);
            }
        } else if (id=="jungle" || id=="phonk") {
            if (!sounding(CSnare)) {
                const int back = id=="jungle"?4:8;
                pulse(CSnare,back,.45f,38,.76f);
                if (late && !last && id=="jungle") {
                    pulse(CSnare,7,.13f,38,.39f,-3);
                    pulse(CSnare,response?14:12,.34f,38,.74f);
                }
            }
            if ((late || bar%4==0) && !sounding(CBass)) low(0,1.82f,.75f);
            if (late && !last) pulse(CKick,response?10:0,.51f,36,.85f);
        } else if (id=="funkcarioca" || id=="afrobeats" || id=="amapiano" ||
                   id=="dancehall" || id=="ska" || id=="latinpop") {
            // Use this piece's own percussion part, including its
            // alternating bars, as the cue back into the groove.
            const auto& patterns=book()[owner].percs;
            if (!patterns.empty() && !sounding(CPerc)) {
                const auto& pattern=patterns[late?patterns.size()-1:0];
                for (auto& line:pattern.lines) if (line.perc)
                    for (auto& e:events(line.pat,bar,1))
                        if (!last || e.pos<3) note(out,CPerc,e.pos,e.dur,line.key,
                            (e.c=='X'?.77f:e.c=='o'?.35f:.55f)*(late?1.f:.8f));
            }
            if (late && !last && !sounding(CBass)) {
                low(id=="amapiano"?3:0,.62f,.72f);
                if (response) low(id=="dancehall"?10:7,.48f,.78f);
            }
            if (id=="funkcarioca") {
                pulse(CKick,0,.49f,36,.86f);
                if (response && !last) pulse(CKick,10,.45f,36,.82f);
                if (!sounding(CSnare)) for (int t:{3,6,11}) pulse(CSnare,t,.28f,37,.62f);
            }
        } else if (id=="deathmetal" || id=="alternativemetal" || id=="numetal" || id=="metalcore") {
            // A muted riff gives the drummer the cue. Reinforce only
            // its low attacks, then open the snare in half time.
            bool hit[16]{};
            for (const auto& n:out.notes) if (n.ch/2==CComp && n.key<=56)
                hit[std::clamp((int)std::lround(4*n.beat),0,15)]=true;
            for(int t=0;t<(last?12:16);++t) if (hit[t] && (late || t==0))
                pulse(CKick,t,.33f,36,.83f);
            if (late && !sounding(CSnare)) pulse(CSnare,8,.59f,38,.92f);
            if (id=="numetal" && !sounding(CBass)) {
                // Bass carries the riff underneath the muted guitar, then
                // anticipates the band in the breath after the last choke.
                if (late || bar%2==0) low(0,late?.57f:1.26f,.91f);
                if (late) low(last?10:6,last?.65f:.4f,.89f);
                if (response && !last) low(11,.57f,.86f);
            }
        }
    }
    // These are written parts, so retain their timing in a cross-genre setting.
    // The conductor later takes only voices assigned to this player.
    if (metre==4 && body && !s.openingHook) {
        if (p.player==Hard && slots[CKick].bank.starts_with("syn:hardstyle:")) {
            // Fixed head, chromatic distorted tail. The offbeat bass only
            // returns in the mid-intro, never sustained over the long tail.
            if (peak || verse) {
                remove(CKick);
                if (peak && (!spec.blend || spec.src[RBass] == owner)) remove(CBass);
                for (int t=0;t<16;t+=4) {
                    if (last && t==12 && l!='d') break;
                    int root = chord(t).bass;
                    int variant = 84 + mod(root-28,12);
                    pulse(CKick,t,peak?.98f:.54f,peak?variant:36,t==0?1.f:.96f);
                }
                if (peak && phase==7 && late) {
                    for(auto& n:out.notes) if(n.ch/2==CKick && n.beat>2.95f) n.dur=.35f;
                    pulse(CKick,14,.36f,36,.86f);
                }
            }
        }
        if (p.player==Roll && (verse || peak) && slots[CBass].on) {
            remove(CBass);
            for (int t=0;t<16;t+=4) {
                auto c=chord(t);
                int pitch=production::registerAt(c.bass,29);
                // Three short reset attacks after each kick. Leave a breath
                // for the turn; the last sixteenth can anticipate a change.
                for (int j=1;j<=3;++j) {
                    if (t==12 && (last || (j==3 && phase==3))) continue;
                    bool up = t==12 && j==3 && phase==5;
                    pulse(CBass,t+j,j==1?.175f:.197f,up?pitch+12:pitch,j==1?.75f:j==2?.91f:.84f);
                }
            }
        }
        if (p.player==Bell && (peak || (verse && !spare))) {
            // Drift variation on a straight kick. Other verses keep the
            // southern half-time pattern and the cowbell answers it.
            remove(CKick);
            for(int t=0;t<16;t+=4) pulse(CKick,t,.7f,36,t==0?.97f:.89f);
            if (phase==7) pulse(CKick,14,.29f,36,.74f);
            if (slots[CHats].bank.starts_with("syn:")) {
                for (int t:{0,3,6,9,14}) if (peak || t==3 || t==14)
                    pulse(CHats,t,.26f,56,t==0?.68f:.56f);
            }
        }
        if (id=="jungle" && (verse || peak) && !spec.blend && have.rhythm==RhythmAuto &&
            sounding(CBass) && sounding(CSnare)) {
            // Reserve the first half of each four-bar break for the
            // sub and the chopped kit. A single delayed chord can
            // answer the snare before the turn.
            if (phase%4!=2) remove(CComp);
            else {
                std::erase_if(out.notes,[](const auto& n){
                    return n.ch/2==CComp && n.beat>=1.8f;
                });
                for(auto& n:out.notes) if(n.ch/2==CComp) {
                    n.vel*=.85f;
                    n.dur=std::min(n.dur,.21f);
                }
                out.mix.echoSend[CComp]=.29f;
            }
            if (phase!=3) remove(CStab);
            remove(CArp);
            if (!late || phase%4!=3) remove(CPad);
        }
        if (p.player==Break && (verse || peak) && slots[CSnare].on) {
            // Written cuts of individual kit strokes. Keep the two principal
            // accents in liquid, but displace every other jungle response.
            if (id=="jungle" && phase%2==1) {
                remove(CSnare);
                // Re-cut the last half of the bar as a unit. The hat is
                // interrupted with the snare, not a second loop over it.
                int cut = (int(combine(pieceSeed,0x64616e63)%3)+phrase+s.turn+phase/2)%3;
                int lateHit = phase==7 ? 14 : cut==0 ? 10 : cut==1 ? 12 : 11;
                int before = cut==2 ? 8 : 9;
                const float accent = phase==7 ? .98f : cut ? .84f : .91f;
                for(int t:{2,4,cut==0?6:7,before,lateHit,15}) {
                    bool main = t==4 || t==lateHit;
                    pulse(CSnare,t,main?.43f:.15f,38,main?(t==4?.90f:accent):t==before?.47f:.32f,main?0.f:-4.f);
                }
                if (phase==7) pulse(CSnare,13,.16f,38,.68f,-2.f);
                else if (cut==1 && response)
                    pulse(CSnare,11,.12f,38,.54f,-6.f);
                if (phase==3 && slots[CKick].on) {
                    remove(CKick);
                    for(int t:{0,6,11}) pulse(CKick,t,.42f,36,t==0?.94f:.78f);
                }
                if (slots[CHats].on && have.rhythm==RhythmAuto && !spec.blend) {
                    remove(CHats);
                    for (int t:{0,2,3,5,6,8,10,11,12,14}) {
                        if (t==lateHit || (t>11 && phase==7) || (t==5 && cut!=2)) continue;
                        const bool open=t==6 || (t==12 && cut==0);
                        pulse(CHats,t,open?.36f:.12f,open?46:42,open?.65f:t%2?.28f:.48f,t%2?-4:1);
                    }
                }
            } else if (id=="jungle" && response && slots[CKick].on && !spec.blend &&
                       have.rhythm==RhythmAuto && !last) {
                // Pick up the downbeat with a pair of softer bass-drum
                // slices, leaving the following two snare accents exposed.
                remove(CKick);
                for (int t:{0,odd?3:2,odd?9:10,spare?13:14})
                    pulse(CKick,t,t==0?.51f:.32f,36,t==0?.96f:t<4?.61f:t>12?.68f:.82f);
                if (late && phase==6) {
                    remove(CSnare);
                    for (int t:{1,4,6,7,9,11,14,15}) {
                        bool strong=t==4 || t==11;
                        pulse(CSnare,t,strong?.43f:.13f,38,strong?.91f:t%2?.46f:.29f,strong?0.f:-3.f);
                    }
                }
            } else if (id=="liquidfunk") {
                for (auto& n:out.notes) if (n.ch/2==CSnare && n.vel<.6f) n.vel*=.77f;
            } else if (id=="bigbeat" && phase==7) {
                for (auto& n:out.notes) if(n.ch/2==CSnare) n.ms+=8.f;
            }
        }
        if (id=="drill" || id=="amapiano") {
            // Bends are attached to a particular bass pickup instead of
            // smearing every note with a long portamento.
            for(auto& n:out.notes) if(n.ch/2==CBass) {
                if (id=="drill" && response && n.beat>1.3f) {
                    n.slide = n.key>36 ? -7.f : 5.f;
                    n.slideTime=std::min(.15f,.4f*n.dur*60.f/(float)out.bpm);
                    n.dur=std::min(n.dur+.09f,beats-n.beat);
                } else if(id=="amapiano") {
                    n.slide=7.f;
                    n.slideTime=.037f;
                    n.vel=std::min(.98f,n.vel*1.1f);
                    n.dur=std::min(n.dur,response?.49f:.37f);
                }
            }
        }
        if (id=="tropicalhouse" && (verse || peak) && slots[CArp].on && response) {
            // End the mallet line with a plucked answer from a different
            // register, leaving the following downbeat to the kick.
            remove(CArp);
            for (int tick : {2,5,10,13}) {
                if (!peak && tick<10) continue;
                auto c = chord(tick);
                int voice = (tick==5 || tick==10) ? c.fifth : 0;
                pulse(CArp,tick,.27f,production::registerAt(c.root+voice,61),tick==10?.74f:.57f);
            }
        }
        if (id=="numetal" && !spec.blend && (verse || l=='b') && have.rhythm==RhythmAuto &&
            slots[CKick].on && slots[CBass].on && slots[CComp].on && slots[CSnare].on) {
            // Write one syncopated low-string part. A muted string and
            // the bass player's left hand choke together. In the answer
            // release the fretting hand after the snare and let the next
            // open fifth ring. Keep the second guitarist out of the gaps.
            constexpr int cells[][5] = {{0,3,6,10,14}, {0,2,7,10,13},
                                        {0,3,7, 9,14}, {0,6,9,11,15}};
            int call = int(combine(pieceSeed,0x646f776e) % std::size(cells));
            int reply = (call + 1 + (phrase+s.turn)%3) % std::size(cells);
            // The pickup and downbeat stay recognisable when the
            // refrain returns. Answer with a different end to that
            // same riff before borrowing the next cell.
            int cell[5];
            const auto& pattern = cells[bar%2 && phase!=5 ? reply : call];
            std::copy_n(pattern,5,cell);
            if ((phrase+s.turn+int(response))%2) {
                cell[3] = pattern[3] < 11 ? pattern[3]+1 : 10;
                cell[4] = pattern[4]==15 ? 14 : 15;
            }
            remove(CKick); remove(CSnare); remove(CBass); remove(CComp);
            remove(CArp);
            if (!peak || phase!=7) remove(CComp2);
            const int low = std::max(patches()[slots[CComp].patch].lo,
                                     patches()[slots[CBass].patch].lo+12);
            for (int j=0;j<5;++j) {
                int t=cell[j];
                if (j==4 && (last || (peak && !response))) continue;
                bool open = j==0 || (j==3 && (peak || response));
                int pitch = production::registerAt(chord(t).bass,low);
                float span = .25f*((j==4 ? 16 : cell[j+1])-t);
                float len = open ? span*(peak?.95f:.77f) : std::min(.23f,span*.74f);
                float attack = open ? .96f : j==4 ? .71f : .85f;
                pulse(CKick,t,.33f,36,attack);
                pulse(CBass,t,len,pitch-12,attack*.95f,1);
                pulse(CComp,t,len,pitch,attack,-2);
                out.notes.back().mute=open ? .15f : .79f;
                if (open || (peak && j==2) || (response && j==1)) {
                    pulse(CComp,t,len,pitch+7,attack*.91f,1);
                    out.notes.back().mute=open ? .11f : .65f;
                }
            }
            pulse(CSnare,4,.46f,38,.85f,7);
            pulse(CSnare,12,.54f,38,.94f,9);
            if (response && cell[2]!=7) pulse(CSnare,7,.13f,38,.35f);
            if (peak && slots[CHats].on) {
                remove(CHats);
                for (int t=0;t<16;t+=2) {
                    if ((t==0 && phase%4==0 && sounding(CCym)) || (last && t>=12)) continue;
                    bool open = t==6 || t==14 || (response && t==2);
                    pulse(CHats,t,open?.49f:.25f,open?46:42,open?.74f:t%4?.53f:.68f);
                }
            }
        }
        if (!spec.blend && have.rhythm==RhythmAuto && slots[CKick].on && !last) {
            if (id=="kpop" && (verse || (l=='b' && response))) {
                // A broken beat under the verse. Let the straight kick
                // return with the hook and alternate with a cut-up reply.
                remove(CKick);
                for (int t : {0, spare ? 3 : 6, response ? 9 : 10, 14}) {
                    if (t==14 && !peak && !response) continue;
                    pulse(CKick,t,.36f,36,t==0?.93f:t==14?.74f:.84f);
                }
            }
            if (id=="metalcore" && verse && sounding(CComp)) {
                // Let the foot trace the low guitar syncopations in the
                // verse. Save the continuous double pedal for the chorus.
                int strokes=0;
                for (auto& n:out.notes) if (n.ch/2==CComp && n.key<=54)
                    strokes|=1 << std::clamp(int(4*n.beat+.5f),0,15);
                if (std::popcount((unsigned)strokes)>=3) {
                    remove(CKick);
                    for (int t=0;t<16;++t) if (strokes>>t & 1)
                        pulse(CKick,t,.23f,36,t%4?.84f:.95f);
                }
            }
            if ((id=="punk" || id=="poppunk") && slots[CSnare].on && peak && phase<6) {
                // Return to 2 and 4 for the chant.
                // Keep the fast offbeat snare for the turnaround.
                remove(CSnare);
                pulse(CSnare,4,.34f,38,.91f);
                pulse(CSnare,12,.37f,38,.97f);
            }
        }
        if (id=="popballad" && !spec.blend && have.rhythm==RhythmAuto && slots[CSnare].on &&
            (peak || (verse && (s.turn || late)))) {
            // Move from side stick to a full backbeat. A brush pickup
            // leads into the next phrase. Keep the existing drum fill.
            if (!last) {
                remove(CSnare);
                pulse(CSnare,4,.32f,peak?38:37,peak?.66f:.42f,8);
                pulse(CSnare,12,.44f,peak?38:37,peak?.76f:.54f,13);
                if (peak && phase==3) pulse(CSnare,15,.15f,38,.32f,4);
            }
            if (peak && !sounding(CKick)) {
                pulse(CKick,0,.54f,36,.81f);
                if (!last) pulse(CKick,response?10:8,.42f,36,.66f);
            }
        }
        if (id=="metalcore" && l=='c' && slots[CKick].on && slots[CComp].on) {
            // Move the entire breakdown with the muted guitar. Put the
            // backbeat in half time, without an extra snare on the upstroke.
            remove(CKick); remove(CSnare); remove(CComp); remove(CBass);
            for (int t:{0,3,6,8,11,14}) {
                if ((t==8 && response) || (last && t>8)) continue;
                int low=production::registerAt(chord(t).bass,28);
                float len=t==8?.43f:.235f;
                pulse(CKick,t,.43f,36,.97f);
                pulse(CBass,t,len+.04f,low,.86f);
                pulse(CComp,t,len,low+12,.93f);
                pulse(CComp,t,len,low+19,.87f);
            }
            pulse(CSnare,8,.7f,38,.97f);
        }
    }

    // Decide who has the floor in complete phrases. Leave characteristic
    // drum and bass patterns untouched when the melody takes a rest.
    bool rest=false, wait=false, breathe=false, noKit=false, noDrums=false;
    float expression=0, back=1;
    switch (p.player) {
    case Machine: break; // Dedicated player in club.cpp.
    case Hard:
        rest = verse && (!late || response);
        wait = peak && !response;
        break;
    case Roll:
        rest = body && (phase<4 || !response) && !solo;
        wait = !response;
        break;
    case direction::Dance:
        rest = verse && !s.turn && odd && response;
        if (id=="bigroom" && l=='d' && !response) wait=true;
        if (id=="progressivehouse" && verse && !late) rest=true;
        if (peak && response) out.mix.echoSend[CLead]=.16f;
        break;
    case direction::Pulse:
        wait = verse && !late && !s.turn;
        if (id=="newwave") {
            // The guitar chops against the keyboard on alternate phrases.
            breathe=true;
            wait = verse || !response;
            rest = verse && phase==7;
            if (!spec.blend && body && sounding(CComp)) {
                if (!peak || response) remove(CPad);
                if (peak && !response) remove(CArp);
            }
        }
        break;
    case Dub:
        rest = !solo && (l=='k' || (body && (!response || (odd && !peak))));
        if (response && bar%4==3) out.mix.echoSend[CComp]=id=="dub"?.54f:.23f;
        if (id=="dub" && phase==6 && verse) noKit=true;
        if (id=="amapiano" && verse && !s.turn && !late) remove(CBass);
        break;
    case Break:
        rest = id=="jungle" ? !solo && (bar%4!=3 || !late) : (verse && !late && response);
        if (id=="jungle" && phase==7) out.mix.echoSend[CLead]=.33f;
        if (id=="bigbeat" && phase==7) out.mix.echoSend[CComp]=.28f;
        break;
    case Bell:
        rest = body && phase==7;
        break;
    case Crate: case Half:
        // A sample-like call with the end of the bar free for the MC.
        // Leave the opening statement intact even on a short loop.
        rest = !solo && ((verse && (response || (odd && phase!=4))) ||
            ((peak || l=='c') && (phase==3 || phase>=6)) || l=='k');
        if (id=="trap" && l=='k') rest = !late && !response;
        wait = body && !response;
        if (id=="westcoastrap" && peak) rest = phase==7;
        if (id=="grime") rest = verse && (bar%4==2 || bar%4==3);
        if (p.player==Half) gain(CBass,-.95f);
        if (response && !rest) out.mix.echoSend[CLead]=.15f;
        break;
    case Heavy: case Riff:
        // Let the rhythm guitar state its hook on its own. Leave the low
        // string ringing on the call, mute between pick attacks in the reply.
        rest = verse && ((p.player==Heavy && (phase>=6 || (phase==3 && !s.turn))) ||
            (p.player==Riff && !s.turn && phase==7));
        if (id=="punk") rest = verse ? response || phase==5 : peak && bar%4==3;
        if (id=="numetal" && !spec.blend) {
            // The low riff is the hook. A single mid-register reply
            // enters after four bars, then clears the returning pedal.
            if (verse || l=='b') {
                remove(CCounter);
                if (phase!=4 && phase!=5) remove(CLead);
                else for (auto& n : out.notes) if (n.ch/2==CLead) {
                    const auto& guitar = patches()[slots[CLead].patch];
                    while (n.key>66 && n.key-12>=guitar.lo) n.key-=12;
                    n.vel *= .82f;
                    n.slide = 0;
                    n.dur = std::min(n.dur,.78f);
                }
            }
            gain(CComp,3.8f);
            gain(CBass,-.9f);
            gain(CLead,-3.6f);
            gain(CComp2,-2.5f);
            rest=false;
        }
        if (id=="metalcore" && l=='c') rest=true;
        wait = verse && !late && !s.turn;
        if (id=="grunge" || id=="alternativerock") {
            expression=peak?.72f:verse?-1.35f:0;
            if(verse) back=.81f;
        } else if (id=="metal") {
            // The guitar states the pedal motif, then gives the last
            // beat back to the drummer before the open refrain.
            if (verse) {
                rest = response && (!s.turn || phase==7);
                back = late ? .91f : .82f;
            }
            if (peak) expression=.48f;
        } else if (id=="poppunk") {
            // Tighter palm in the verse, open strum over the backbeat.
            for (auto& n:out.notes) if (n.ch/2==CComp) {
                if (verse && n.beat>0) {
                    n.mute=std::max(n.mute,.64f);
                    n.dur=std::min(n.dur,.31f);
                } else if (peak) n.mute*=.25f;
            }
        } else if (verse && !late) back=.90f;
        break;
    case Pocket:
        rest = id=="funk" && body && !solo && (response || phase==5);
        // The horns leave the first turnaround to the bass. Bring the
        // hook back over the last two bars of its sixteen-bar reprise.
        if (id=="funk" && bar>=8 && phase>=6) rest=false;
        wait = !peak && !solo && !response;
        breathe = !solo && id!="funk";
        if (id=="disco" && body && !spec.blend && sounding(CComp)) {
            // Keep the moving high string answer, but release the
            // sustained desk and the doubled backing beneath it.
            if (sounding(CArp) || !peak) remove(CPad);
            if (sounding(CArp) && sounding(CLead)) remove(CComp2);
            if (!response || sounding(CArp)) remove(CStab);
        }
        if (id=="motown") {
            gain(CPerc,1.3f);
            if (verse && !s.turn) back=.79f;
        }
        break;
    case Combo:
        wait = solo || (!response && !peak);
        if (id=="jazz" || id=="bebop" || id=="smoothjazz") {
            if (solo && (phase==3 || phase==7)) back=.75f;
            breathe=!solo;
        }
        if (id=="fusion" && (solo || !response)) wait=true;
        break;
    case Island: case Latin:
        wait = (verse && !late && !s.turn) || solo;
        if (id=="bachata" && body && !solo) {
            // Expose the requinto's answer above the rhythm guitar
            // instead of having both players pick a continuous line.
            rest = verse && phase==7;
            wait = !response;
            if (!spec.blend && !response && sounding(CComp) && sounding(CLead)) remove(CArp);
        }
        if (id=="mariachi" || id=="ranchera" || id=="banda") {
            rest = !solo && bar%8==7 && !last;
            wait = !response || solo;
        }
        if (id=="ska") gain(CComp,1.2f);
        if (id=="afrobeats") {
            // Answer the rim and the short guitar, rather than filling
            // the end of the phrase with a second full line.
            rest = verse && (phase==3 || phase>=6);
            wait = verse && (!response || !late);
            gain(CPerc,1.15f);
            // Mixer gain persists across bars. Keep it constant and
            // phrase the individual strokes with velocity below.
            gain(CArp,-2.f);
            if (verse && !late) back=.8f;
            if (metre==4 && body && !solo && !s.openingHook) {
                // A light guitar upstroke on the last sixteenth of the
                // beat can mask both the rim and the start of the vocal
                // line. Leave those starts open, then answer in the gaps.
                const bool singer = sounding(CLead) && !rest;
                bool onset[16]{};
                auto step = [](float t){ return std::clamp((int)std::lround(4*t),0,15); };
                for (auto& n:out.notes) if (singer && n.ch/2==CLead) onset[step(n.beat)]=true;
                std::erase_if(out.notes,[&](const NoteOut& n){
                    const int ch=n.ch/2;
                    if (ch!=CComp && ch!=CArp && ch!=CComp2) return false;
                    return onset[step(n.beat)] && (ch!=CComp2 || n.dur<.6f);
                });
                for (auto& n:out.notes) {
                    if (n.ch/2==CComp) n.dur=std::min(n.dur,response?.31f:.22f);
                    if (n.ch/2==CArp) n.vel*=verse || !response ? .69f : .84f;
                }
            }
        }
        if (id=="kizomba" || id=="dancehall") rest = verse && phase>=5;
        if (id=="reggaeton" || id=="salsa" || id=="cumbia") gain(CPerc,1.1f);
        break;
    case String:
        if (id=="folk") {
            noDrums = !peak || !s.turn || !late;
            noKit=true;
        }
        if (id=="indiefolk" || id=="countrypop") wait=verse || !response;
        if (id=="folkrock") {
            wait = verse || !response;
            rest = verse && phase==7;
            if (verse) back = late ? .9f : .78f;
            if (peak) expression=.61f;
        }
        if (id=="flamenco") {
            expression = response ? .3f : -.4f;
            wait = solo || (verse && !late);
        }
        if (id=="bluegrass") rest = !solo && body && phase==7;
        break;
    case Keys:
        if (id!="piano") {
            wait = verse && !late;
            breathe = phase>=4;
            if (id=="ragtime") {
                rest=verse && s.turn>0 && phase==7;
                expression = l=='c' ? -1.6f : s.turn?.65f:0;
            }
        }
        break;
    case Chamber: case Orchestra: {
        const bool full = peak && (late || s.turn);
        // Winds and brass hand the phrase back to strings. The chamber
        // parts keep their contrapuntal motion, with alternate registrations.
        if (id=="orchestra" || id=="opera") {
            noDrums=!full || id=="opera";
            wait=!full && !response;
            rest=id=="orchestra" && !peak && !solo && phase==7;
            if (!full) back=.84f;
            if (id=="opera") {
                if (body && !solo && !response) wait=true;
                if (verse || l=='c') back=.75f;
                breathe=true;
            }
        }
        if (id=="classical" || id=="baroque") {
            expression=(peak?.68f:l=='c'?-1.65f:-.5f) + .75f*(progress-.5f);
            back = id=="baroque" ? (l=='c'?.69f:peak?1.f:.89f) : (peak?1.f:response?.82f:.70f);
            wait = id=="classical" ? !peak && !response : l=='c' && !response;
            // Leave room just before the answer. Keep the final note
            // of both cadences audible above the accompaniment.
            if (id=="classical") {
                rest = verse && phase==5 && !s.turn;
                if (!spec.blend && body && !solo && !peak && phase==1 &&
                    sounding(CBass) && sounding(CLead)) remove(CComp);
            } else {
                rest = (l=='c' && !late && bar%4==3) || (verse && phase==5 && odd);
                // In the echo, the keyboard continues the bass without
                // the cello doubling it. The upper parts keep moving.
                if (!spec.blend && verse && (phase==4 || phase==5) &&
                    sounding(CComp) && sounding(CLead) && !rest) remove(CBass);
            }
        }
        if (id=="orchestra") expression=full?1.1f:l=='c'?-2.3f:-.95f;
        break;
    }
    case Ballad:
        noKit = (verse && !s.turn && !late) || (l=='i' && id!="bedroompop");
        wait = !peak || (!late && !s.turn);
        expression = peak?.6f:verse&&!s.turn?-1.25f:0;
        back = verse&&!s.turn?.78f:1;
        if (id=="singersongwriter" || id=="fado") {
            rest = verse && (phase==7 || (id=="fado" && phase==3 && !s.turn));
            if (id=="fado") {
                wait = !response && !solo;
                // Include the acoustic lift before the soft knee so the
                // final sung response still has room to grow.
                if (!spec.blend) expression += .85f;
            }
            if (verse && !s.turn && !spec.blend && sounding(CComp) && sounding(CLead) &&
                !rest && (phase==1 || phase==5)) remove(CBass);
            if (verse && !late) back *= .87f;
        }
        if (id=="popballad" && !spec.blend && have.rhythm==RhythmAuto && metre==4) {
            // Let the pianist carry the eighth notes until the drummer
            // answers on the closed hat. Keep the cross-stick behind
            // the melody, even when the last fill opens up.
            gain(CSnare,-4.5f);
            gain(CKick,-1.7f);
            gain(CComp,1.3f);
            gain(CLead,.8f);
            if (slots[CHats].on && !last && (peak || l=='p' || (verse && late && response))) {
                const int start = peak ? 0 : 8;
                for (int tick = start; tick < 16; tick+=2) {
                    const float t=warp(.25f*tick);
                    if (std::any_of(out.notes.begin(),out.notes.end(),[&](const NoteOut& n) {
                        return (n.ch/2==CHats || n.ch/2==CCym) && std::abs(n.beat-t)<.1f;
                    })) continue;
                    const float strength=(tick%4 ? .33f : .45f) + (peak ? .09f : 0.f);
                    pulse(CHats,tick,.19f,42,strength,tick%4 ? 8.f : -3.f);
                }
            }
        }
        if (id=="popballad" || id=="mandopop") {
            rest = verse && phase==7;
            if (verse && !late) back *= .85f;
            if (peak) expression = .68f + .66f*s.peak;
        }
        breathe=true;
        break;
    case Chorus:
        wait = !peak && (!s.turn || !late);
        if (id=="kpop" && (l=='d' || l=='k')) rest=phase%4>=2;
        if (id=="hyperpop") rest = body && phase==7 && !last;
        if (id=="tropicalhouse") rest = verse ? response : peak && phase==7;
        if (verse && !s.turn) {
            back = late?.88f:.79f;
            expression=-.62f;
        }
        if (id=="pop") {
            gain(CKick,-1.7f);
            gain(CComp,1.4f);
        } else breathe=true;
        if (id=="jpop" || id=="arabpop" || id=="turkishpop") {
            wait = !peak || !response;
            rest = verse && phase==7;
            if (verse && !late) back*=.84f;
        }
        break;
    case Drift:
        if (id=="ambient" || id=="minimal") rest=body && phase<3 && odd;
        if (id=="vaporwave") {
            wait=verse && !response;
            if (peak && !response && !sounding(CLead)) {
                auto c=chord(0);
                pulse(CLead,2,1.62f,production::registerAt(c.root+c.fifth,57),.65f);
                out.mix.echoSend[CLead]=.28f;
            }
        }
        break;
    case Arcade:
        wait = body && (verse || !response);
        // In the adventure cue these voices take over, not double,
        // the tune and ostinato. Thinning them would leave a hole.
        if (id=="videogamemusic" && verse && response && metre==4 && have.rhythm==RhythmAuto &&
            ((!sounding(CLead) && sounding(CCounter)) ||
             (sounding(CArp) && std::none_of(out.notes.begin(), out.notes.end(),
                [](const auto& n){ return n.ch/2==CComp && n.beat>=2; })))) wait=false;
        if (id=="chiptune" && verse && phase==7) rest=true;
        break;
    case Raga:
        expression = l=='i' ? -1.7f : solo ? progress*1.1f : 0;
        break;
    }
    // Both the conductor and the players shape dynamics. A soft knee
    // leaves headroom and keeps two successive peaks distinct.
    float db = out.mix.expressionDb + expression;
    constexpr float knee = 2.8f;
    float excess = std::abs(db) - knee;
    out.mix.expressionDb = excess <= 0 ? db : std::copysign(knee + .2f*excess/(.2f+excess), db);
    if (id=="metalcore" && l=='c')
        for (auto& n : out.notes) if (n.ch/2==CComp) n.mute=.93f;
    if (spec.blend) return; // the conductor makes ensemble-wide space decisions
    const bool phraseEnd = bar%4==3;
    const bool full = peak && (s.turn || late);
    const bool bed = p.bed==Hold || (p.bed==Lift && ((peak && (full || !response)) || l=='c' || (late && s.turn))) ||
                     (p.bed==Raw && full && response && !solo);
    const bool soundingComp = sounding(CComp);
    const bool support = soundingComp || sounding(CArp);
    const bool ground = sounding(CBass) || (!noKit && !noDrums && sounding(CKick));
    // Keep an unaccompanied pickup, the last chord, and the first call of a motif.
    if (!body && l!='k') rest=false;
    if ((!ground && !sounding(CComp)) || (bar==0 && (verse || peak))) rest=false;
    const bool canThin = (support || (sounding(CLead) && !rest)) && ground;
    std::erase_if(out.notes,[&](const NoteOut& n) {
        int ch=n.ch/2;
        if ((noKit || noDrums) && ch<=CCym && support) return true;
        if (noDrums && ch==CPerc && support) return true;
        if (rest && (ch==CLead || ch==CCounter)) return true;
        if (!canThin || !body) return false;
        if (ch==CPad && !bed && support) return true;
        if (ch==CPad && id=="opera" && !full && soundingComp && !response) return true;
        if (wait && (ch==CComp2 || ch==CCounter || ch==CStab)) return true;
        if (ch==CArp && wait && soundingComp && (p.player==Chorus || p.player==Ballad ||
            p.player==Orchestra || p.player==String || p.player==Arcade || id=="afrobeats")) return true;
        return false;
    });
    for (auto& n:out.notes) {
        const int ch=n.ch/2;
        if (ch==CComp || ch==CArp || ch==CComp2 || ch==CPad) {
            n.vel*=back;
            if (ch==CPad && p.bed!=Hold && body) n.vel*=.81f;
            if (ch==CComp && id=="ska" && n.dur>.29f) n.dur=.26f;
        }
        if (ch==CLead && breathe && phraseEnd && body && !last && n.beat<beats-.29f)
            n.dur=std::min(n.dur,beats-.28f-n.beat);
    }
}
} // namespace mg
