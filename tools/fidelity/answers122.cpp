// Compare the two solo arrangements after the conductor, the performance
// rules and human timing. Run against each library from the same probe.
#include "compose.h"
#include <cmath>
#include <cstdio>
#include <string_view>

using namespace mg;
int main() {
    std::puts("style\tseed\tbars\tfirst_verse_bars\tband_at_start\tchorus_bars\tbackbeats\that_strokes\tupper_answers\tlead_notes\tarp_notes\tnear_attack\tnear_sustain\tclaps");
    for (const char* genre : {"flamenco", "popballad"}) {
        const int index = styleIndex(genre);
        if (index < 0) return 1;
        for (int i=17520; i<17620; ++i) {
            const int seed = 975731 + 7919 * i;
            Settings selection;
            selection.styles.emplace_back(index,1.f);
            Composer player(seed);
            player.set(selection);
            int bars=0, start=0, full=0, chorus=0, backbeats=0, hats=0, answers=0;
            int melody=0, arp=0, near=0, overlap=0, claps=0;
            bool verse=false;
            for (auto bar=player.next(); !bar.info.piece; bar=player.next()) {
                const auto& info=bar.info;
                if (++bars>2048 || !(bar.bpm>0) || !std::isfinite(bar.bpm)) return 1;
                const bool opening=info.section=='a' && !verse && info.bar<2;
                if (info.section=='a' && info.bar==1) verse=true;
                const bool hook=info.section=='b';
                start+=opening;
                chorus+=hook;
                bool band=false;
                int snare=0;
                for (const auto& n : bar.notes) {
                    const int ch=n.ch/2;
                    if (!(n.dur>0) || !std::isfinite(n.key+n.beat+n.vel+n.dur)) return 1;
                    if (ch<=CCym || ch==CBass || ch==CComp2 || ch==CPad) band=true;
                    if (ch==CSnare && n.key==38) {
                        if (std::abs(n.beat-1)<.1f) snare|=1;
                        if (std::abs(n.beat-3)<.1f) snare|=2;
                    }
                    hats+=hook && ch==CHats;
                    // Upper pianist in the second half of a question/answer
                    // phrase. Count the register, not a particular motif.
                    answers+=ch==CComp && (info.section=='a' || hook) &&
                             info.bar%4>=2 && n.beat>=1.4f && n.key>=67;
                    claps+=ch==CPerc && n.key==39;
                    melody+=ch==CLead;
                    if (ch!=CArp) continue;
                    ++arp;
                    for (const auto& m : bar.notes) {
                        if (m.ch/2!=CLead || std::abs(std::abs(m.key-n.key)-1)>=.25f) continue;
                        near+=std::abs(n.beat-m.beat)<.04f;
                        overlap+=std::min(n.beat+n.dur,m.beat+m.dur)-std::max(n.beat,m.beat)>.1f;
                    }
                }
                full+=opening && band;
                backbeats+=hook && snare==3;
            }
            std::printf("%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                        genre,seed,bars,start,full,chorus,backbeats,hats,answers,melody,arp,near,overlap,claps);
        }
    }
}
