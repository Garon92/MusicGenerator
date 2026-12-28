// Performance decisions above the note patterns. A player can answer, lay out for
// a phrase or take the foreground, without changing the harmony or the clock.
#include "production.h"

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
} // namespace direction

bool completeDirections() {
    if (std::size(direction::profiles) != styles().size()) return false;
    for (size_t i=0; i<styles().size(); ++i)
        if (direction::forStyle((int)i).id != styles()[i].id) return false;
    return true;
}

void Composer::balance(MixState& mix) const {
    // Use the sounding proportions, not the next slider position. Changing the
    // selected drummer must not abruptly flip the colour of the entire ensemble.
    for (size_t i=0; i<now.size(); ++i) if (now[i] > 0) {
        const auto& p = direction::forStyle((int)i);
        mix.lowDb += now[i]*p.low;
        mix.presenceDb += now[i]*p.mid;
        mix.airDb += now[i]*p.air;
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
        if (p.player==Break && (verse || peak) && slots[CSnare].on) {
            // Written cuts of individual kit strokes. Keep the two principal
            // accents in liquid, but displace every other jungle response.
            if (id=="jungle" && phase%2==1) {
                remove(CSnare);
                int lateHit = phase==7 ? 14 : odd ? 10 : 12;
                for(int t:{2,4,7,9,lateHit,15}) {
                    bool main = t==4 || t==lateHit;
                    pulse(CSnare,t,main?.43f:.15f,38,main?.92f:.38f,main?0.f:-4.f);
                }
                if (phase==7) pulse(CSnare,13,.16f,38,.68f,-2.f);
                if (phase==3 && slots[CKick].on) {
                    remove(CKick);
                    for(int t:{0,6,11}) pulse(CKick,t,.42f,36,t==0?.94f:.78f);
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
        if (id=="newwave") breathe=true;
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
        if (id=="punk" || id=="numetal") rest = verse ? response || phase==5 : peak && bar%4==3;
        if (id=="metalcore" && l=='c') rest=true;
        wait = verse && !late && !s.turn;
        if (id=="grunge" || id=="alternativerock") {
            expression=peak?.72f:verse?-1.35f:0;
            if(verse) back=.81f;
        } else if (verse && !late) back=.90f;
        break;
    case Pocket:
        rest = id=="funk" && body && !solo && (response || phase==5);
        // The horns leave the first turnaround to the bass. Bring the
        // hook back over the last two bars of its sixteen-bar reprise.
        if (id=="funk" && bar>=8 && phase>=6) rest=false;
        wait = !peak && !solo && !response;
        breathe = !solo && id!="funk";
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
            // A chamber cadence yields to the accompaniment. The baroque
            // bass continues throughout the echo, with the upper part resting.
            if (id=="classical") rest = verse && (phase==7 || (phase==3 && !s.turn));
            else if (l=='c' && !late) rest = bar%4==3;
        }
        if (id=="orchestra") expression=full?1.1f:l=='c'?-2.3f:-.95f;
        break;
    }
    case Ballad:
        noKit = (verse && !s.turn && !late) || (l=='i' && id!="bedroompop");
        wait = !peak || (!late && !s.turn);
        expression = peak?.6f:verse&&!s.turn?-1.25f:0;
        back = verse&&!s.turn?.78f:1;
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
