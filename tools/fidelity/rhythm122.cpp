// Supplemental measurement only. Does not alter the historic score.
#include "compose.h"
#include <iostream>
#include <cmath>
#include <set>
#include <string_view>

using namespace mg;

int main(int argc, char** argv) {
    std::cout << "style\tseed\tmetre\tbars\tlegacy\tdouble\thalf\tcompound\tunique\tswitches\ttransitions\tghosts\n";
    for (int a=1; a<argc; a++) {
        const int id=styleIndex(argv[a]);
        if (id<0) return 1;
        Settings s; s.styles.emplace_back(id,1.f);
        for (int i=0; i<100; ++i) {
            const int seed=975731+7919*i;
            Composer composer(seed); composer.set(s);
            int metre=0,bars=0,legacy=0,both=0,half=0,compound=0,switches=0,eligible=0,ghosts=0;
            unsigned previous=0;
            std::set<unsigned> shapes;
            for (auto bar=composer.next(); bar.info.piece==0; bar=composer.next()) {
                const auto& info=bar.info;
                if (std::string_view("abds").find(info.section)==std::string_view::npos) continue;
                if (metre && metre!=info.metre) return 2;
                metre=info.metre;
                bool left=false,right=false,third=false,secondPulse=false,old=false;
                unsigned grid=0;
                for (auto& n:bar.notes) {
                    const int channel=n.ch/2;
                    const bool snare=channel==CSnare || (channel==CCym && n.key==39);
                    if (snare && n.vel<=.36f) ++ghosts;
                    if (n.vel<=.36f) continue;
                    if ((channel==CKick || snare) && metre==4) {
                        int tick=std::clamp(int(std::round(n.beat*4)),0,15);
                        grid|=1u<<(tick+(snare?16:0));
                    }
                    if (!snare) continue;
                    auto hit=[&](float t){return std::abs(n.beat-t)<.085f;};
                    left|=hit(1);right|=hit(3);third|=hit(2);
                    secondPulse|=hit(1.5f);
                    int beat=int(std::round(n.beat));
                    old|=hit(float(beat)) && beat%2;
                }
                legacy+=old;
                both+=metre==4 && left && right;
                half+=metre==4 && third && !left && !right;
                compound+=metre==6 && secondPulse;
                if (grid) {
                    shapes.insert(grid);
                    if (info.bar && previous) {
                        ++eligible;
                        switches+=previous!=grid;
                    }
                }
                previous=grid;
                ++bars;
            }
            if (!bars) return 3;
            std::cout<<argv[a]<<'\t'<<seed<<'\t'<<metre<<'\t'<<bars<<'\t'<<legacy<<'\t'<<both<<'\t'
                     <<half<<'\t'<<compound<<'\t'<<shapes.size()<<'\t'<<switches<<'\t'<<eligible<<'\t'<<ghosts<<'\n';
        }
    }
}
