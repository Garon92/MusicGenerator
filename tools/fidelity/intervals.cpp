// Explain the sustained semitones counted by blend122.cpp. This prints all
// competing notes per entrance, including a held pitch from the previous bar.
#include "compose.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace mg;
namespace {
constexpr Role source[] = {RKick,RSnare,RHats,RKick,RPerc,RBass,RComp,RComp2,
                           RPad,RArp,RLead,RLead,RStab};
static_assert(std::size(source)==CStab+1);
struct Tone {
    double start,end;
    int style,key,bar,channel;
    const char* patch;
    char section;
    std::string chord;
    unsigned mask;
};
}
int main(int argc,char** argv) {
    if (argc!=4) return 2;
    int a=styleIndex(argv[1]), b=styleIndex(argv[2]);
    if(a<0 || b<0 || a==b) return 2;
    Settings s; s.styles={{a,.5f},{b,.5f}};
    Composer composer(std::stoi(argv[3]));
    composer.set(s);
    std::vector<Tone> notes;
    double seconds=0;
    for(auto bar=composer.next();bar.info.piece==0;bar=composer.next()) {
        auto& info=bar.info;
        const double beat=60./bar.bpm;
        for(auto& n:bar.notes) {
            int channel=n.ch/2;
            if(channel<CBass || channel>CStab) continue;
            const int owner=info.assigned[source[channel]];
            if(owner!=a && owner!=b) continue;
            auto& chord=info.harmony->at(n.beat/bar.beats);
            double from=seconds+n.beat*beat+n.ms*.001;
            notes.push_back({from,from+n.dur*beat,owner,int(std::lround(n.key)),info.pieceBar+1,
                             channel,patches().at(info.patch[channel]).id,info.section,chord.name,chord.mask});
        }
        seconds+=bar.beats*beat;
    }
    std::sort(notes.begin(),notes.end(),[&](const Tone& x,const Tone& y){
        return x.start<y.start || (x.start==y.start && x.style==a && y.style==b);
    });
    std::cout << "attack\tbar\tsection\tseconds\tchord\tboth_in_chord\tstyle1\tsound1\tch1\tkey1\tstyle2\tsound2\tch2\tkey2\toverlap_ms\n";
    auto first=notes.begin();
    for(auto p=first;p!=notes.end();++p) {
        if(p->section!='a' && p->section!='b' && p->section!='d') continue;
        while(first!=p && first->end<=p->start) ++first;
        for(auto q=first;q!=p;++q) {
            double length=std::min(p->end,q->end)-p->start;
            if(q->style==p->style || length<.125 || std::abs(p->key-q->key)!=1) continue;
            auto member=[&](int key){return (p->mask>>(key%12))&1u;};
            std::cout << p-notes.begin() << '\t' << p->bar << '\t' << p->section << '\t' << p->start
                      << '\t' << p->chord << '\t' << (member(q->key)&&member(p->key));
            for(auto n:{q,p})
                std::cout << '\t' << styles()[n->style].id << '\t' << n->patch << '\t' << n->channel << '\t' << n->key;
            std::cout << '\t' << std::lround(1000*length) << '\n';
        }
    }
}
