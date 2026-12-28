// Build outside the phone app. One row per section of one complete piece.
#include "compose.h"
#include <iostream>
#include <cmath>
#include <map>
#include <bitset>
#include <iomanip>
using namespace mg;

int main(int argc, char **argv) {
    const int count = argc > 1 ? std::stoi(argv[1]) : 100;
    const int first = argc > 2 ? std::stoi(argv[2]) : 0;
    std::cout << "style\tseed\tsection\tstart\tseconds\tbars\tbpm\tkicks\tsnares\tbass\tlead\tpad\tleadPad\tdense\tleadNotes\tarpNotes\tarpBass\tchords\tleadChanges\tfirstBeat\tfill"
                 "\tfloor\toffkick\tbackbeat\tdrumBars\tvoices\tvoiceChanges\tattacks\tweight\tlongLead\tattacksBass\tbusy\tsyncBass\tleaps\tsteps\tfx\tsoft\tclash\tkit\tanswer\n";
    std::cout << std::setprecision(9);
    for (const auto& style : styles()) for (int i=0; i<count; ++i) {
        Settings s; s.styles.emplace_back(styleIndex(style.id), 1.f);
        int seed = 975731 + 7919 * (first + i);
        Composer c(seed); c.set(s);
        double start = 0;
        auto bar = c.next();
        while (bar.info.piece == 0) {
            char section = bar.info.section;
            int bars=0, kicks=0, snares=0, bass=0, lead=0, pad=0, both=0, dense=0, notes=0,
                arp=0, overlap=0, chords=0, changes=0, first=0, fill=0;
            double seconds=0, bpm=0, weight=0;
            int floor=0, offkick=0, backbeat=0, drums=0, voices=0, changesInVoices=0, attack=0, longLead=0,
                bassN=0, busy=0, syncBass=0, leaps=0, steps=0, fx=0, soft=0, clash=0, kit=0, answer=0;
            std::bitset<ChanCount> previous;
            float previousKey=-1;
            std::string last;
            do {
                ++bars;
                bpm += bar.bpm;
                seconds += 60. * bar.beats / bar.bpm;
                std::bitset<ChanCount> on;
                bool one=false;
                double occupied=0;
                int off=0, strong=0, accent=0, pickups=0;
                std::bitset<4> beats;
                bool overlapping=false;
                for (auto& n : bar.notes) {
                    const int ch=n.ch/2;
                    on[ch]=true;
                    const int beat=(int)std::round(n.beat);
                    bool down=std::abs(n.beat-beat)<0.085;
                    if (ch==CKick && down && beat>=0 && beat<4) beats.set(beat);
                    if (ch==CKick && !down) ++off;
                    if ((ch==CSnare || (ch==CCym && n.key==39)) && down && beat%2 && n.vel>.36f) ++accent;
                    if (ch<=CPerc) {
                        ++kit;
                        if(n.vel<.43f) ++soft;
                    }
                    if (ch==CBass) {++bassN; syncBass+=!down;}
                    if (ch==CLead) {
                        longLead+=n.dur>=1.f;
                        if (previousKey>=0) { leaps+=std::abs(n.key-previousKey)>=7; ++steps; }
                        previousKey=n.key;
                        // Only simultaneous close neighbours in the same register.
                        for(auto& x:bar.notes) if (x.ch/2>=CComp && x.ch/2<=CArp &&
                            std::abs(n.beat-x.beat)<.04 && std::abs(std::abs(x.key-n.key)-1)<.25)
                            overlapping=true;
                    }
                    if (ch<=CStab) {
                        ++attack;
                        weight+=n.vel*n.vel*std::min(n.dur,.6f);
                        if(n.vel>.60) ++strong;
                        if(n.beat>=bar.beats-.65f && ch>=CBass) ++pickups;
                    }
                    if (ch==CKick) ++kicks;
                    if (ch==CSnare) ++snares;
                    if (ch==CLead) ++notes;
                    if (ch==CArp) {
                        ++arp;
                        for(auto& x : bar.notes) if(x.ch/2==CBass && std::abs(n.beat-x.beat)<.035) {
                            ++overlap;
                            break;
                        }
                    }
                    if (ch>=CBass && ch<=CStab) {
                        one |= n.beat<.035;
                        occupied += std::min(n.dur,bar.beats-n.beat);
                    }
                }
                first += one;
                floor+=beats.all() && bar.info.metre==4;
                offkick+=off>0;
                backbeat+=accent>0;
                drums+=on[CKick] || on[CSnare] || on[CHats] || on[CPerc] || on[CCym];
                voices+=(int)on.count();
                if (bars>1) changesInVoices+=on!=previous;
                previous=on;
                busy+=strong>=8;
                clash+=overlapping;
                answer+=pickups>0;
                fx+=on[CRiser] || on[CImpact];
                fill += occupied>=bar.beats*2;
                bass+=on[CBass]; lead+=on[CLead]; pad+=on[CPad]; both+=on[CLead] && on[CPad];
                int layer=0;
                for(int ch=CComp;ch<=CStab;++ch) layer+=on[ch];
                dense+=layer>=4;
                for(auto& chord : bar.info.harmony->changes) if (chord.name!=last) {
                    ++chords;
                    changes+=on[CLead];
                    last=chord.name;
                }
                bar=c.next();
            } while (!bar.info.piece && bar.info.bar!=0);
            std::cout << style.id << '\t' << seed << '\t' << section << '\t' << start << '\t'
                      << seconds << '\t' << bars << '\t' << bpm/bars;
            for(int v:{kicks,snares,bass,lead,pad,both,dense,notes,arp,overlap,chords,changes,first,fill})
                std::cout << '\t' << v;
            for(int v:{floor,offkick,backbeat,drums,voices,changesInVoices,attack})
                std::cout << '\t' << v;
            std::cout << '\t' << weight;
            for(int v:{longLead,bassN,busy,syncBass,leaps,steps,fx,soft,clash,kit,answer})
                std::cout << '\t' << v;
            std::cout << '\n';
            start+=seconds;
        }
    }
}
