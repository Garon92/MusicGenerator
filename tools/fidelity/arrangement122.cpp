// Offline comparison at the Composer -> Engine boundary used by mgen.
// One tab-delimited header per piece followed by exactly N binary bytes.
// No audio. Assumes available banks, automatic settings and no live edits.
#include "compose.h"
#include <bit>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <type_traits>
using namespace mg;

namespace {
// Structured bindings fail at compile time if fields are added. Encode values
// in order, never aggregate storage, capacities, pointers or padding.
struct Record {
    std::string bytes;

    template<class T> requires (std::is_arithmetic_v<T> || std::is_enum_v<T>)
    void put(T v) {
        if constexpr (std::is_same_v<T,bool>) bytes.push_back(v ? 1 : 0);
        else {
            if constexpr (std::is_floating_point_v<T>)
                if (!std::isfinite(v)) throw std::runtime_error("nonfinite scalar");
            static_assert(std::endian::native == std::endian::little);
            bytes.append(reinterpret_cast<const char*>(&v),sizeof v);
        }
    }
    void put(const std::string& value) {
        put(uint64_t(value.size()));
        bytes += value;
    }
    template<class T, size_t N> void put(const T (&a)[N]) {
        put(uint64_t(N));
        for (auto& v : a) put(v);
    }
    template<class T> void put(const std::vector<T>& a) {
        put(uint64_t(a.size()));
        for (auto& v : a) put(v);
    }
    template<class... T> void fields(const T&... v) { (put(v), ...); }

    void put(const NoteOut& n) {
        const auto& [beat,dur,ch,key,vel,slide,slideTime,swell,pan,ms,mute,legato,arc,nail,scatter] = n;
        fields(beat,dur,ch,key,vel,slide,slideTime,swell,pan,ms,mute,legato,arc,nail,scatter);
    }
    void put(const ChannelSet& s) {
        const auto& [ch,patch,bank,gain,pan,rev,dly] = s;
        fields(ch,patch,bank,gain,pan,rev,dly);
    }
    void put(const Auto& a) {
        const auto& [beat,chan,kind,value,beats] = a;
        fields(beat,chan,kind,value,beats);
    }
    void put(const MixState& m) {
        const auto& [low,presence,air,attack,release,duck,colour,room,echo,v,delay,expression,breakdown,clarity] = m;
        fields(low,presence,air,attack,release,duck,colour,room,echo,v,delay,expression,breakdown,clarity);
    }
    void put(const ChordChange& c) {
        const auto& [phase,root,bass,mask,sharps,name] = c;
        fields(phase,root,bass,mask,sharps,name);
    }
    void put(const Info& i) {
        const auto& [piece,bar,bars,pieceBar,pieceBars,key,mode,metre,home,section,energy,morph,
                     valence,liveliness,seed,startMode,generation,startBpm,title,chord,harmony,patch,source,assigned] = i;
        fields(piece,bar,bars,pieceBar,pieceBars,key,mode,metre,home,section,energy,morph,
               valence,liveliness,seed,startMode,generation,startBpm,title,chord,patch,source,assigned);
        if (!harmony) throw std::runtime_error("missing harmony");
        const auto& [beats,changes] = *harmony;
        fields(beats,changes);
    }
    void put(const BarOut& b) {
        const auto& [bpm,beats,notes,sets,autos,mix,info] = b;
        fields(bpm,beats,notes,sets,autos,mix,info);
    }
};

void piece(const std::string& id, int index) {
    constexpr int rate = 48000;
    int seed = 975731 + 7919 * index;
    Settings settings;
    settings.styles.emplace_back(styleIndex(id),1.f);
    Composer c(seed);
    c.set(settings);
    Record record;
    record.fields(id,seed,rate,CurrentGeneration,settings.styles[0].first,settings.styles[0].second);
    for (int i : {0,1}) record.put(Composer::banks(settings,c.seedOf(i)));
    std::vector<std::string> requests;
    c.ready = [&](const std::string& bank) { requests.push_back(bank); return true; };
    int bars = 0, expected = 0;
    size_t notes = 0, sets = 0, autos = 0;
    double nextFrame = 0;
    for (;;) {
        requests.clear();
        const BarOut b = c.next();
        record.fields(nextFrame,b,requests);
        for (int k = 0; k < ChanCount; ++k) record.put(c.enabledChannel(k));
        if (!(b.bpm > 0 && b.beats > 0)) throw std::runtime_error("invalid tempo");
        double frames = b.beats * (60.0 / b.bpm * rate);
        // Engine::block can prepare the next piece up to 420 ms early.
        // Include that bar even when audio.py truncates the final fraction.
        if (b.info.piece != 0) {
            if (b.info.piece != 1 || b.info.pieceBar || bars != expected || !bars ||
                frames <= .42 * rate + kBlock) throw std::runtime_error("incomplete coverage");
            break;
        }
        if (!bars) expected = b.info.pieceBars;
        if (b.info.pieceBars != expected || b.info.pieceBar != bars || ++bars > expected)
            throw std::runtime_error("invalid bar sequence");
        nextFrame += frames;
        notes += b.notes.size();
        sets += b.sets.size();
        autos += b.autos.size();
    }
    // Counts and duration exclude the extra bar. The binary payload includes it.
    std::cout << id << '\t' << seed << '\t' << bars << '\t' << std::setprecision(17)
              << nextFrame / rate << '\t' << notes << '\t' << sets << '\t' << autos
              << '\t' << record.bytes.size() << '\n' << record.bytes;
}
} // namespace

int main(int argc, char** argv) {
    const int first = argc > 1 ? std::stoi(argv[1]) : 410;
    const int count = argc > 2 ? std::stoi(argv[2]) : 2;
    if (argc > 3 || first < 0 || count < 1 || first > 270000 - count || styles().size() != 150)
        return 2;
    std::ios::sync_with_stdio(false);
    for (const auto& style : styles())
        for (int i = first; i < first + count; ++i) piece(style.id,i);
    return std::cout.flush() ? 0 : 1;
}
