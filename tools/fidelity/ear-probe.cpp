// Offline audit of completed solo scores. Build separately against each engine.
// No recordings, external classifiers, or page-level loudness estimates.
#include "compose.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

using namespace mg;
namespace {
struct Phrase {
    int start;
    char part;
    std::map<int,int> top;
    uint64_t shape = 0, detail = 0;
    bool fingerprint() {
        // Four attacks must include a pitch change. Ignore octave/register
        // of the entry. Simultaneous notes contribute only their top voice.
        if (top.size()<4) return false;
        int previous=top.begin()->second;
        bool moves=false;
        int i=0;
        detail=1;
        shape=1;
        for (auto [tick,key]:top) {
            int interval=key-previous;
            detail=combine(detail,(uint64_t)(tick*256+128+interval));
            if (i<4) {
                moves |= interval!=0;
                shape=combine(shape,(uint64_t)(3*tick+1+(interval>0)-(interval<0)));
            }
            previous=key;
            ++i;
        }
        return moves;
    }
};

struct Section {
    int bars=0, entries=0;
    double weight=0;
};
struct Pitch { double from,to; int key; };
struct Figure {
    char part;
    int start;
    uint64_t pattern;
};
struct Song {
    std::vector<Phrase> phrases;
    std::set<std::string_view> families, instruments;
    std::map<std::string_view,int> leadPatches;
    std::string form;
    Section a,peak;
    int body=0,lead=0,bass=0,kits=0,straight=0,back=0,half=0,broken=0,breaks=0,locked=0;
    int leadNotes=0,strong=0,nonChord=0,doubled=0,rub=0;
    int breaksFour=0,dem=0,percs=0,offbeat=0;
    std::vector<Pitch> backing, melody;
    std::vector<Figure> figures;
    double clock=0;

    void add(const BarOut& bar) {
        const auto& i=bar.info;
        if (i.bar==0) form+=i.section+std::to_string(i.bars);
        const bool core=i.section=='a' || i.section=='b' || i.section=='d';
        const double seconds=60./bar.bpm;
        if (core && !(i.bar%2)) phrases.push_back({i.pieceBar,i.section,{}});
        uint32_t roles=0, kicks=0, snares=0, lowGuitar=0, lowBass=0;
        double weight=0;
        // Only use the name of a patch if it supplied a note. Include intros
        // and breaks when looking for foreign instruments in a style.
        for (auto& n:bar.notes) {
            auto ch=n.ch/2;
            if (ch<CKick || ch>CStab) continue;
            if (i.patch[ch]<0) throw std::runtime_error("missing patch");
            const auto& patch=patches().at(i.patch[ch]);
            std::string_view family=patch.fam;
            families.insert(family);
            instruments.insert(patch.id);
            if (ch==CLead) ++leadPatches[patch.id];
            int midi=int(std::lround(n.key));
            double from=clock+n.beat*seconds+n.ms/1000.;
            if (ch>=CBass && ch!=CLead) backing.push_back({from,from+n.dur*seconds,midi});
            if (!core) continue;
            roles|=1u<<ch;
            weight+=double(n.vel)*n.vel*std::min(n.dur,.6f);
            int tick=int(std::lround(4*n.beat));
            if (ch==CLead) {
                int& high=phrases.back().top[tick+int(i.bar%2*4*bar.beats)];
                high=std::max(high,midi);
            }
            if (i.metre!=4 || tick<0 || tick>15 || n.vel<.45f) continue;
            uint32_t beat=1u<<tick;
            if (ch==CKick) kicks|=beat;
            if (ch==CSnare) snares|=beat;
            if (ch==CComp && family=="guitar" && midi<=54) lowGuitar|=beat;
            if (ch==CBass) lowBass|=beat;
        }
        if (core) {
            ++body;
            Section& section=i.section=='a' ? a : peak;
            ++section.bars;
            section.entries+=std::popcount(roles);
            section.weight+=weight/bar.beats;
            lead+=(roles>>CLead)&1;
            bass+=(roles>>CBass)&1;
            kits+=!!(roles&((1u<<CPerc)-1));
            percs+=(roles>>CPerc)&1;
            if (i.metre==4) {
                ++straight;
                const bool floor=(kicks&0x1111)==0x1111;
                const bool twoFour=(snares&0x1010)==0x1010;
                const bool shifted=kicks&0xeeee;
                breaksFour+=floor;
                back+=twoFour;
                half+=(snares&0x1111)==0x100;
                broken+=shifted && !floor && snares;
                breaks+=twoFour && (kicks&1) && (kicks&0x400) && !floor;
                dem+=floor && (snares&0x4848)==0x4848;
                locked+=std::popcount(lowGuitar&kicks&lowBass&0xeeee)>=2;
                offbeat+=!!(lowBass&0xeeee);
                if (std::popcount(kicks)>=2 && std::popcount(lowGuitar|lowBass)>=3)
                    figures.push_back({i.section,i.pieceBar,uint64_t(kicks) |
                                       (uint64_t(lowBass)<<16) | (uint64_t(lowGuitar)<<32)});
            }
            for (auto& n:bar.notes) if (n.ch/2==CLead) {
                ++leadNotes;
                int midi=int(std::lround(n.key));
                const auto& chord=i.harmony->at(n.beat/bar.beats);
                if (n.dur>=.375 && n.vel>=.55f && std::abs(n.beat-std::round(n.beat))<=.08) {
                    ++strong;
                    nonChord+=!(chord.mask>>mod(midi,12)&1);
                }
                double from=clock+n.beat*seconds+n.ms/1000.;
                melody.push_back({from,from+n.dur*seconds,midi});
            }
        }
        clock+=bar.beats*seconds;
    }
    void conflicts() {
        // Check both sides of each bar line, including attacks advanced
        // by a player. Keep one count per melody note and interval.
        auto byTime=[](const Pitch& a,const Pitch& b){return a.from < b.from;};
        std::sort(backing.begin(),backing.end(),byTime);
        std::sort(melody.begin(),melody.end(),byTime);
        auto start=backing.begin();
        doubled=rub=0;
        for (auto& m:melody) {
            bool unison=false, semitone=false;
            while (start!=backing.end() && start->to<m.from) ++start;
            for (auto p=start; p!=backing.end() && p->from<m.to; ++p) {
                if (std::min(m.to,p->to)-std::max(m.from,p->from)<.125) continue;
                unison |= m.key==p->key;
                semitone |= std::abs(m.key-p->key)==1;
            }
            doubled+=unison;
            rub+=semitone;
        }
    }
    void emit(const Style& style, int seed) {
        conflicts();
        int motifs=0,eligible=0,echoes=0,changed=0;
        uint64_t first=0;
        std::vector<Phrase*> prior;
        for (auto& p:phrases) if (p.fingerprint()) {
            if (!first) first=p.detail;
            ++motifs;
            bool available=false,echo=false,variation=false;
            for (auto old:prior) if (old->part==p.part && p.start-old->start>=4) {
                available=true;
                if (old->shape==p.shape) {
                    echo=true;
                    variation |= old->detail!=p.detail;
                }
            }
            eligible+=available;
            echoes+=echo;
            changed+=variation;
            prior.push_back(&p);
        }
        int figureN=0,figureEcho=0,figureChange=0;
        for (auto& f:figures) {
            bool available=false,echo=false,variation=false;
            constexpr uint64_t firstHalf=0x00ff00ff00ffULL;
            for (auto& old:figures) {
                if (f.start-old.start<4) break;
                if (old.part!=f.part) continue;
                available=true;
                if (!((old.pattern^f.pattern)&firstHalf) && (f.pattern&firstHalf)) {
                    echo=true;
                    variation |= old.pattern!=f.pattern;
                }
            }
            figureN+=available;
            figureEcho+=echo;
            figureChange+=variation;
        }
        std::string_view solo="-";
        int most=0;
        for (auto [name,count]:leadPatches) if (count>most) { most=count; solo=name; }
        std::cout << style.id << '\t' << seed << '\t' << form;
        for (int count:{body,lead,bass,kits,percs,straight,breaksFour,back,half,broken,breaks,dem,locked,offbeat,
                        leadNotes,strong,nonChord,doubled,rub,motifs,eligible,echoes,changed,a.bars,a.entries,
                        peak.bars,peak.entries,figureN,figureEcho,figureChange}) std::cout << '\t' << count;
        std::cout << '\t' << a.weight << '\t' << peak.weight << '\t' << first << '\t' << solo;
        for (auto& names:{&families,&instruments}) {
            std::cout << '\t';
            for (auto it=names->begin();it!=names->end();++it) {
                if (it!=names->begin()) std::cout << ',';
                std::cout << *it;
            }
        }
        std::cout << '\n';
    }
};

int selfTest() {
    // Measure events, not selected patches. Duplicate a held note, then
    // add one short neighbour and one sustained across the bar line.
    Song song;
    BarOut bar;
    auto chart=std::make_shared<ChordBar>();
    chart->changes.push_back({0.f,0,0,0x91,false,"C"});
    bar.info.harmony=chart;
    bar.info.section='a';
    bar.info.patch[CLead]=patchIndex("piano");
    bar.info.patch[CComp]=patchIndex("gtr_clean");
    bar.info.patch[CArp]=patchIndex("flute");
    bar.notes={{0,1,CLead*2,60,.75f},{.5f,.5f,CComp*2,60,.75f},
               {0,.1f,CComp*2,61,.75f},{3,2,CComp*2,63,.75f}};
    song.add(bar);
    song.conflicts();
    if (song.doubled!=1 || song.rub || song.nonChord || song.instruments.contains("flute")) return 1;
    bar.info.bar=1;
    bar.notes={{0,1,CLead*2,62,.75f}};
    song.add(bar);
    song.conflicts();
    if (song.doubled!=1 || song.rub!=1 || song.nonChord!=1) return 1;
    Phrase a{0,'b',{{0,64},{3,66},{4,66},{7,60}}}, b=a;
    for (auto& [tick,pitch]:b.top) pitch+=5;
    if (!a.fingerprint() || !b.fingerprint() || a.shape!=b.shape || a.detail!=b.detail) return 1;
    ++b.top[7];
    if (!b.fingerprint() || a.shape!=b.shape || a.detail==b.detail) return 1;
    return 0;
}
}

int main(int argc,char** argv) {
    if (argc>1 && std::string_view(argv[1])=="--self-test") return selfTest();
    const int count=argc>1 ? std::stoi(argv[1]) : 100;
    std::cout << "style\tseed\tform\tbody\tlead\tbass\tkits\tpercs\tfour\tfloor\tback\thalf\tbroken\tdnb\tdembow\tlock\toffbass"
                 "\tnotes\tstrong\tout\tunison\tsemitone\tmotifs\teligible\techo\tchange\ta\taParts\tpeak\tpeakParts"
                 "\tfigureN\tfigureEcho\tfigureChange\taWeight\tpeakWeight\tfirstPhrase\tsolo\tfamilies\tpatches\n";
    for (const auto& style:styles()) for (int i=0;i<count;++i) {
        // Different from the development set in sections.cpp.
        const int seed=73070011+10007*i;
        Settings s; s.styles.emplace_back(styleIndex(style.id),1.f);
        Composer c(seed); c.set(s);
        Song song;
        for (auto bar=c.next(); bar.info.piece==0; bar=c.next()) song.add(bar);
        song.emit(style,seed);
    }
}
