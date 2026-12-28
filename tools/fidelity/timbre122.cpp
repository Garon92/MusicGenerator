// Auxiliary score probe, compiled separately against each frozen engine.
// Count actual pitched note events. Never consult style attributes or Patch::acoustic.
#include "compose.h"
#include <iostream>
#include <set>
#include <stdexcept>
#include <string_view>

using namespace mg;

namespace {
bool acousticSource(const Patch& patch) {
    // Sound source, not a judgment of sound quality. Electric pickups, software
    // synthesis and electric keyboards are outside the acoustic-source group.
    static const std::set<std::string_view> acoustic = {
        "accordion","banjo","bass_upright","bassoon","brass","brass_stab","cavaquinho",
        "cello","clarinet","contrabass","flute","glock","gtr_nylon","gtr_steel","guitarra_pt",
        "harmonica","harp","harpsi","horns","kalimba","marimba","oboe","oud","piano",
        "pipeorgan","sax_alto","sax_tenor","sitar","steelpan","strings","strings_pizz",
        "strings_spic","tanpura","trumpet","trumpet_mute","tubular","vibes","violin"
    };
    static const std::set<std::string_view> electric = {
        "bass_finger","bass_flat","gtr_di","gtr_jazz","rhodes","wurli"
    };
    if (patch.kind != Kind::Sample) return false;
    if (patch.bank && acoustic.contains(patch.bank)) return true;
    if (patch.bank && electric.contains(patch.bank)) return false;
    throw std::runtime_error(std::string("Unclassified pitched source: ")+patch.id);
}

struct Counts {
    int bars=0, triple=0, pitched=0, acoustic=0;
    void add(const BarOut& bar, std::vector<int>& sources) {
        ++bars;
        triple += bar.info.metre==3;
        for (auto& note:bar.notes) {
            const int channel=note.ch/2;
            if (channel<CBass || channel>CStab) continue;
            const int id=bar.info.patch[channel];
            if (sources.at(id)<0) sources[id]=acousticSource(patches().at(id));
            ++pitched;
            acoustic += sources[id];
        }
    }
};
}

int main() {
    // Only classify patches actually used on a pitched channel. Percussion
    // banks and effects are deliberately outside the denominator.
    std::vector<int> sources(patches().size(),-1);
    std::cout << "style\tseed\tbars\ttriple\tpitched\tacoustic\n";
    for (const auto& style:styles()) for (int i=410;i<450;++i) {
        const int seed=975731+7919*i;
        Settings s;
        s.styles.emplace_back(styleIndex(style.id),1.f);
        Composer composer(seed);
        composer.set(s);
        Counts result;
        for (auto bar=composer.next(); bar.info.piece==0; bar=composer.next())
            result.add(bar,sources);
        std::cout << style.id << '\t' << seed << '\t' << result.bars << '\t' << result.triple
                  << '\t' << result.pitched << '\t' << result.acoustic << '\n';
    }
}
