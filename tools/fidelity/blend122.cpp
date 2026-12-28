// Final-score audit of unordered 50:50 pairs. Ignore assigned but resting
// instruments, transition effects, and cymbals whose kit may be shared.
#include "compose.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace mg;
namespace {
constexpr Role source[] = {RKick,RSnare,RHats,RKick,RPerc,RBass,RComp,RComp2,
                           RPad,RArp,RLead,RLead,RStab};
static_assert(std::size(source)==CStab+1);

bool mainSection(char part) { return part=='a' || part=='b' || part=='d'; }

struct Played {
    int who,key;
    double from,to;
    bool body;
};
struct Player {
    int total=0,bars=0,gap=0,longest=0,attacks=0;
    unsigned roles=0;
};
struct Pair {
    Player side[2];
    int a,b;
    int body=0,together=0,unknown=0,overlap=0,unison=0,low=0,edge=0;
    int kickBass=0,late=0,soloPiano=0;
    double seconds=0;
    std::vector<Played> pitches;

    Pair(int first,int second):a(first),b(second){}
    void add(const BarOut& bar) {
        const auto& info=bar.info;
        bool core=mainSection(info.section);
        double beat=60./bar.bpm;
        uint64_t hit[2]{};
        bool heard[2]{};
        for (auto& n:bar.notes) {
            int channel=n.ch/2;
            if (channel>CStab || channel==CCym) continue;
            int player=info.assigned[source[channel]];
            if (player!=a && player!=b) { ++unknown; continue; }
            int who=player==b;
            heard[who]=true;
            double from=seconds+n.beat*beat+n.ms*.001;
            if (channel>=CBass)
                pitches.push_back({who,int(std::lround(n.key)),from,from+n.dur*beat,core});
            if (!core) continue;
            side[who].roles|=1u<<channel;
            // Each hand's chord or unison accent only counts once for this
            // owner. This is a share of rhythmic entrances, not loudness.
            int step=std::clamp(int(std::lround(n.beat*8)),0,63);
            hit[who]|=1ULL<<step;
            if (channel==CLead && styles()[player].id=="piano" &&
                info.assigned[RHarm]==styleIndex("pop") &&
                std::string_view(patches().at(info.patch[CLead]).fam)=="piano") ++soloPiano;
            if (channel!=CKick || n.vel<.55 || info.assigned[RBass]!=(who?a:b)) continue;
            // Test only attacks explicitly on the same written pulse.
            // A deliberately syncopated bass should not count as a flam.
            for (auto& m:bar.notes) if (m.ch/2==CBass && m.vel>=.55 &&
                                       std::abs(n.beat-m.beat)<.01f) {
                ++kickBass;
                if (std::abs((n.beat-m.beat)*beat*1000+n.ms-m.ms)>30) ++late;
                break;
            }
        }
        seconds+=bar.beats*beat;
        for (int j=0;j<2;++j) {
            Player& x=side[j];
            x.total+=heard[j];
            if (!core) { x.gap=0; continue; }
            x.bars+=heard[j];
            x.attacks+=std::popcount(hit[j]);
            x.gap=heard[j]?0:x.gap+1;
            x.longest=std::max(x.longest,x.gap);
        }
        if (core) {
            ++body;
            together+=heard[0]&&heard[1];
        }
    }

    void compare() {
        // Count each incoming note once per interval class against a
        // sustained tone from the other owner. Include the previous bar.
        std::sort(pitches.begin(),pitches.end(),[](auto& x,auto& y){
            return x.from<y.from || (x.from==y.from && x.who<y.who);
        });
        auto start=pitches.begin();
        for (auto p=pitches.begin();p!=pitches.end();++p) if (p->body) {
            while (start!=p && start->to<=p->from) ++start;
            bool shared=false,same=false,mud=false,neighbour=false;
            for (auto q=start;q!=p;++q) {
                if (q->who==p->who || std::min(p->to,q->to)-p->from<.125) continue;
                shared=true;
                int gap=std::abs(q->key-p->key);
                same|=gap==0;
                mud|=gap>0 && gap<=4 && std::max(q->key,p->key)<55;
                neighbour|=gap==1;
            }
            overlap+=shared;
            unison+=same;
            edge+=neighbour;
            low+=mud;
        }
    }
    void emit(int seed) {
        compare();
        std::cout << styles()[a].id << '\t' << styles()[b].id << '\t' << seed
                  << '\t' << body << '\t' << together << '\t' << soloPiano << '\t' << unknown;
        for (Player& x:side)
            std::cout << '\t' << x.total << '\t' << x.bars << '\t' << x.attacks
                      << '\t' << x.longest << '\t' << x.roles;
        std::cout << '\t' << overlap << '\t' << unison << '\t' << edge << '\t' << low
                  << '\t' << kickBass << '\t' << late << '\n';
    }
};

int selfTest() {
    int guitar=styleIndex("rock"), beats=styleIndex("techno");
    Pair test(guitar,beats);
    BarOut bar;
    auto& i=bar.info;
    std::fill_n(i.assigned,RoleCount,-1);
    i.assigned[RKick]=beats;
    i.assigned[RBass]=guitar;
    i.assigned[RComp]=beats;
    i.assigned[RPad]=guitar;
    i.section='a';
    bar.notes={{0,1,CKick*2,36,.86f},{0,1,CComp*2,48,.6f},{0,1,CComp*2,55,.6f}};
    test.add(bar);
    if (test.together || test.side[0].bars || test.side[1].attacks!=1) return 1;
    bar.notes.push_back({0,1,CBass*2,49,.7f});
    bar.notes.back().ms=35;
    test.add(bar);
    bar.notes.back().ms=10;
    bar.notes.back().dur=.08f;
    test.add(bar);
    test.compare();
    if (test.kickBass!=2 || test.late!=1 || test.unknown || test.together!=2 ||
        test.overlap!=1 || test.unison || test.edge!=1 || test.low!=1) return 1;
    return 0;
}
}

int main(int argc,char** argv) {
    if (argc>1 && std::string_view(argv[1])=="--self-test") return selfTest();
    std::cout << "a\tb\tseed\tbody\tboth\tpianoLead\tunknown"
                 "\tallA\tbarsA\thitsA\tgapA\trolesA\tallB\tbarsB\thitsB\tgapB\trolesB"
                 "\toverlap\tunison\tedge\tlow\tkickBass\tlate\n";
    auto play=[](int a,int b,int seed) {
        Settings s; s.styles={{a,.5f},{b,.5f}};
        Composer composer(seed);
        composer.set(s);
        Pair pair(a,b);
        for (auto bar=composer.next(); bar.info.piece==0; bar=composer.next()) pair.add(bar);
        pair.emit(seed);
    };
    if (argc>1 && std::string_view(argv[1])=="--repeat") {
        std::string first, second;
        while (std::cin>>first>>second) {
            int a=styleIndex(first), b=styleIndex(second);
            if (a<0 || b<0 || a==b) throw std::invalid_argument("invalid pair");
            for (int i=1;i<=12;++i) play(a,b,80133107+139*i);
        }
        return 0;
    }
    int count=int(styles().size());
    int seed=49007001;
    for (int a=0;a<count;++a) for (int b=a+1;b<count;++b,seed+=97) play(a,b,seed);
}
