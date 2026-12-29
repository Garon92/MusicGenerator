// Final Composer::next output. All metrics are descriptive. No audio, no
// model of perceptual salience and no genre labels inferred from the data.
#include "compose.h"
#include <algorithm>
#include <bit>
#include <iomanip>
#include <iostream>
#include <array>
#include <stdexcept>
using namespace mg;

namespace {
constexpr const char* roles[]{"kick","snare","hats","cym","perc","bass","comp","comp2",
                              "pad","arp","lead","counter","stab","texture","riser","impact","timp","voice"};
static_assert(std::size(roles)==ChanCount);

struct Span { double time; int channel, delta; };
struct Occupancy {
    // Seconds of union, not the sum of overlapping notes in a chord.
    // Include human offsets and carry across bar/section lines. Stop at
    // release instruction, without simulating sample tails, delay or reverb.
    static constexpr int verse=ChanCount, peak=verse+1, longPad=peak+1;
    std::vector<Span> changes;
    double verseTime=0, peakTime=0, verseLead=0, peakLead=0, pad=0, held=0,
           lead=0, leadPad=0, comp=0, clear=0;
    void add(double a,double b,int ch) {
        changes.push_back({a,ch,1});
        changes.push_back({b,ch,-1});
    }
    void integrate(double end) {
        std::sort(changes.begin(),changes.end(),[](auto& a,auto& b){return a.time<b.time;});
        double last=0;
        int on[longPad+1]{};
        for (auto e:changes) {
            double t=std::clamp(e.time,0.,end), dt=t-last;
            if (on[verse]) {verseTime+=dt; if (on[CLead]) verseLead+=dt;}
            if (on[peak]) {peakTime+=dt; if (on[CLead]) peakLead+=dt;}
            if (on[CPad]) pad+=dt;
            if (on[longPad]) held+=dt;
            if (on[CLead]) {lead+=dt; if (on[CPad]) leadPad+=dt;}
            if (on[verse] && on[CComp]) {
                comp+=dt;
                if (!on[CLead] && !on[CCounter] && !on[CArp] && !on[CPad]) clear+=dt;
            }
            on[e.channel]+=e.delta;
            last=t;
        }
    }
};

// One attack per lead onset (top note). A run requires a fixed part and
// interval for three consecutive lead attacks in the same bar. Coinciding
// chord tones count as well. This does not infer arranging intent.
struct Doubling {
    int attacks=0, matched=0, run=0, high=0;
    void bar(const BarOut& b) {
        std::map<float,const NoteOut*> line;
        for (const auto& n:b.notes) if (n.ch/2==CLead) {
            auto& m=line[n.beat];
            if (!m || n.key>m->key) m=&n;
        }
        // Every possible partner/interval gets an independent bit.
        unsigned prior=0, twoBack=0;
        int lastRun=-3;
        for (auto [at,n]:line) {
            unsigned mask=0;
            for (const auto& m:b.notes) {
                int ch=m.ch/2;
                if (ch<CComp || ch>CStab || ch==CLead ||
                    std::abs((m.beat-at)*60000./b.bpm+m.ms-n->ms)>60) continue;
                float step=m.key-n->key;
                for (int oct:{-1,0,1}) if (std::abs(step-12*oct)<.25f)
                    mask |= 1u << (3*(ch-CComp)+oct+1);
            }
            ++attacks;
            high+=n->key>=72;
            matched+=mask!=0;
            if (mask & prior & twoBack) {
                run+=std::min(3,attacks-lastRun);
                lastRun=attacks;
            }
            twoBack=prior;
            prior=mask;
        }
    }
};

// Named signatures: occurrence per verse or peak bar. Evaluate written
// rhythmic positions after swing. Sixteenth bins are only used where
// the idiom plays a straight pulse. No universal good/bad direction.
struct Signature {
    std::string name;
    int hits=0, bars=0;
    void bar(const std::string& id,const BarOut& b) {
        ++bars;
        int grid[ChanCount]{}, scrapes=0, highOff=0, nails=0, shortNotes=0;
        bool rim=false, hatRoll=false, shift=false, fifth=false, octave=false,
             bend=false, reply=false, muted=false;
        float leadEnd=0;
        for (const auto& n:b.notes) {
            int ch=n.ch/2, step=std::clamp(int(std::lround(4*n.beat)),0,24);
            grid[ch]|=1<<step;
            if (ch==CSnare && n.key==37 && step==8) rim=true;
            if (ch==CPerc && n.key==73 && step%2) ++scrapes;
            if (ch==CLead) {
                leadEnd=std::max(leadEnd,n.beat+n.dur);
                bend |= std::abs(n.slide)>=3;
            }
            if (ch==CComp) {
                highOff+=step%4==2 && n.key>=67;
                muted |= n.mute>=.5f && n.dur<.4f;
                shortNotes+=n.dur<.5f;
            }
            if ((ch==CComp || ch==CLead || ch==CArp) && n.nail>=.65f) ++nails;
        }
        for (const auto& n:b.notes) {
            int ch=n.ch/2;
            if (ch==(id=="gospel"?CPad:CStab) && leadEnd>0 && n.beat>=leadEnd-.05f)
                reply=true;
            if (ch==CHats && id=="modernhiphop") {
                int count=0;
                for (const auto& m:b.notes) count+=m.ch/2==CHats && m.beat>=n.beat && m.beat<n.beat+.42f;
                hatRoll |= count>=3;
            }
            if (ch!=CComp || (id!="numetal" && id!="metalcore" && id!="alternativerock")) continue;
            for (const auto& m:b.notes) {
                if (m.ch/2!=CComp) continue;
                if (std::abs(m.beat-n.beat)<.04f) {
                    fifth |= m.key==n.key+7 && std::min(n.dur,m.dur)>.75f;
                    octave |= m.key==n.key+12;
                }
                shift |= m.beat<n.beat && std::abs(m.key-n.key)>=1 && std::abs(m.key-n.key)<=5 &&
                         n.key<55 && n.slide!=0;
            }
        }
        int k=grid[CKick], s=grid[CSnare], h=grid[CHats], bass=grid[CBass];
        auto record=[&](const char* label,bool hit){name=label; hits+=hit;};
        if (id=="dancehall") record("broken_kick_offset_snare",(s&0x808)==0x808 && (k&1) && !(k&16));
        else if (id=="reggaeton") record("four_kicks_dembow",(s&0x4848)==0x4848 && (k&0x1111)==0x1111);
        else if (id=="dub") record("snare_echo_gap",s && b.mix.echoSend[CSnare]>.5f && !grid[CComp] && !grid[CLead]);
        else if (id=="reggae") record("one_drop_upbeat_hats",(k&0x101)==0x100 && rim && (h&0x4444)==0x4444);
        else if (id=="modernhiphop") record("hat_triplet_or_faster",hatRoll);
        else if (id=="poprap") record("clipped_backing_backbeat",shortNotes>=2 && (s&0x1010)==0x1010);
        else if (id=="rap" || id=="gangsterrap")
            record("kick_bass_backbeat",std::popcount(unsigned(k&bass))>=2 && (s&0x1010)==0x1010);
        else if (id=="numetal") record("low_fret_shift",shift);
        else if (id=="metalcore") record("held_fifth_and_choke",fifth && muted);
        else if (id=="alternativerock") record("octave_grip",octave);
        else if (id=="rock") record("riff_bar_no_lead_attack",grid[CComp] && bass && !grid[CLead]);
        else if (id=="chiptune") record("pitch_sweep",bend);
        else if (id=="salsa") record("upper_piano_upbeats",highOff>=2);
        else if (id=="cumbia") record("scraper_sixteenth",scrapes>0);
        else if (id=="gospel") record("pad_after_lead",reply);
        else if (id=="soul" || id=="swing") record("stab_after_lead",reply);
        else if (id=="flamenco") record("nail_attacks",nails>=3);
        else throw std::runtime_error("unknown style");
    }
};

void song(const std::string& id,int seed) {
    Settings settings;
    int index=styleIndex(id);
    if (index<0) throw std::runtime_error(id);
    settings.styles.emplace_back(index,1.f);
    Composer player(seed);
    player.set(settings);
    std::vector<BarOut> bars;
    int choruses=0, verses=0;
    for (auto b=player.next(); !b.info.piece; b=player.next()) {
        auto& i=b.info;
        if (i.pieceBar!=(int)bars.size() || i.pieceBar>=i.pieceBars ||
            !std::isfinite(b.bpm) || !(b.bpm>0 && b.beats>0)) throw std::runtime_error("invalid bar");
        choruses+=!i.bar && i.section=='b';
        verses+=!i.bar && i.section=='a';
        bars.push_back(std::move(b));
    }
    if (bars.empty() || (int)bars.size()!=bars.front().info.pieceBars) throw std::runtime_error("missing bars");
    // Match compose.cpp: an opening eight-bar b before the first verse
    // is a teaser when there is a later b. Drops are full peaks too.
    bool opening=true;
    double time=0;
    int verseBars=0, peakBars=0;
    Occupancy occ;
    Doubling doubling;
    Signature signature;
    std::map<std::string,int> instruments;
    std::array<std::string,ChanCount*2> banks;
    for (auto& b:bars) {
        auto& i=b.info;
        double beat=60./b.bpm, end=time+beat*b.beats;
        bool verse=i.section=='a';
        bool teaser=opening && verses && choruses>1 && i.section=='b' && i.bars==8;
        bool peak=!teaser && (i.section=='b' || i.section=='d');
        if (i.section!='i' && i.bar+1==i.bars) opening=false;
        if (verse) {occ.add(time,end,occ.verse); ++verseBars;}
        if (peak) {occ.add(time,end,occ.peak); ++peakBars;}
        for (auto& s:b.sets) banks.at(s.ch)=s.bank;
        for (const auto& n:b.notes) {
            int ch=n.ch/2;
            if (!(n.dur>0 && n.vel>0) || !std::isfinite(n.key+n.beat+n.ms+n.dur+n.vel) ||
                ch<0 || ch>=ChanCount) throw std::runtime_error("invalid note");
            if (ch<CBass) {
                auto kit=banks.at(n.ch);
                if (kit.starts_with("syn:")) kit="syn_"+kit.substr(4,kit.rfind(':')-4);
                if (kit.empty()) throw std::runtime_error("missing drum bank");
                ++instruments[std::string(roles[ch])+":"+kit];
                continue;
            }
            if (ch>CStab) continue;
            const auto& patch=patches().at(i.patch[ch]);
            ++instruments[std::string(roles[ch])+":"+patch.id];
            double t=time+beat*n.beat+n.ms*.001, off=t+beat*n.dur;
            occ.add(t,off,ch);
            if (ch==CPad && n.dur>=2) occ.add(t,off,occ.longPad);
        }
        if (verse || peak) signature.bar(id,b);
        doubling.bar(b);
        time=end;
    }
    occ.integrate(time);
    std::cout<<id<<'\t'<<seed<<'\t'<<bars.size()<<'\t'<<verseBars<<'\t'<<peakBars;
    auto pct=[](double n,double d) {
        std::cout<<'\t';
        if (d>0) std::cout<<100*n/d;
    };
    pct(occ.verseLead,occ.verseTime);
    pct(occ.peakLead,occ.peakTime);
    pct(occ.pad,time);
    pct(occ.held,time);
    pct(occ.leadPad,occ.lead);
    pct(occ.clear,occ.comp);
    pct(doubling.high,doubling.attacks);
    pct(doubling.matched,doubling.attacks);
    pct(doubling.run,doubling.attacks);
    std::cout<<'\t'<<signature.name;
    pct(signature.hits,signature.bars);
    std::cout<<'\t';
    for (auto& [instrument,count]:instruments) std::cout<<instrument<<':'<<count<<' ';
    std::cout<<'\n';
}
}
int main(int argc,char** argv) {
    if (argc<4) return 2;
    int first=std::stoi(argv[1]), count=std::stoi(argv[2]);
    if (first<0 || count<1 || first>270000-count) return 2;
    std::cout<<std::fixed<<std::setprecision(6)
             <<"style\tseed\tbars\tverse_bars\tpeak_bars\tverse_lead\tpeak_lead\tpad\tlong_pad"
               "\tlead_with_pad\tverse_comp_clear\tlead_c5_up\tlead_matches\tlead_runs\tsignature\tsignature_bars\tinstruments\n";
    for (int j=3;j<argc;++j)
        for (int i=first;i<first+count;++i) song(argv[j],975731+7919*i);
    return std::cout.flush() ? 0 : 1;
}
