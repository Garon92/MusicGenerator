// The worker owns a single player. Fetch is asynchronous in JS. Decoding,
// composition and mixing all run on the worker, never on the audio thread.
#include <emscripten/emscripten.h>
#include <sstream>
#include "engine.h"

namespace {
using namespace mg;
std::unique_ptr<Engine> player;
std::vector<uint8_t> file;
std::shared_ptr<Bank> decoding;
std::map<std::string,std::shared_ptr<Bank>> opened;
std::vector<int16_t> part;
std::vector<float> output;
Settings mix;
uint32_t seed;
std::string report;
std::map<std::string,int> firstUse;

struct Sample {
    std::shared_ptr<Bank> bank;
    uint64_t touched;
};
std::map<std::string,Sample> samples;
uint64_t tick;

void trimCache() {
    size_t bytes = 0;
    for (auto& [name, s] : samples) bytes += s.bank->bytes();
    while (bytes > (110u << 20)) {
        auto oldest = samples.end();
        for (auto i = samples.begin(); i != samples.end(); ++i) {
            if (i->second.bank.use_count() > 1 || firstUse.contains(i->first)) continue;
            if (oldest == samples.end() || i->second.touched < oldest->second.touched) oldest = i;
        }
        if (oldest == samples.end()) return;
        bytes -= oldest->second.bank->bytes();
        samples.erase(oldest);
    }
}
} // namespace

namespace mg {
void stopDecoding();
int decodedLength();
void finishBank(Bank& bank);
int decodeSlice(Bank& bank);
int openPart(const std::vector<uint8_t>& file);
bool decodePart(int from, int frames, std::vector<int16_t>& out);

// No pthreads or synchronous network I/O on the web. Keep decoded instruments
// across songs, but synthesize each piece's seeded drum kits locally.
BankStore::BankStore(ReadFile, int, size_t) {}
BankStore::~BankStore() = default;
void BankStore::need(const std::vector<std::string>&) {}
void BankStore::prioritize(const std::vector<std::string>&) {}
bool BankStore::settled(const std::string& name) { return bool(get(name)); }
std::shared_ptr<Bank> BankStore::wait(const std::string& name) { return get(name); }
std::shared_ptr<Bank> BankStore::get(const std::string& name) {
    auto it = samples.find(name);
    if (it != samples.end()) {
        it->second.touched = ++tick;
        return it->second.bank;
    }
    if (!name.starts_with("syn:")) return nullptr;
    auto kit = renderKit(name);
    if (kit) samples[name] = {kit, ++tick};
    return kit;
}
} // namespace mg

extern "C" {
// Walk the notes once without rendering PCM. Record when instruments actually
// enter so that a late solo never delays the first bar.
EMSCRIPTEN_KEEPALIVE const char* mg_plan(uint32_t piece, const char* weights) {
    if (!piece) return "";
    std::istringstream input(weights);
    mg::Settings settings;
    std::string id;
    int amount, total = 0;
    while (input >> id >> amount) {
        int index = mg::styleIndex(id);
        if (index < 0 || amount < 1 || amount > 100 || settings.styles.size() >= 5) return "";
        settings.styles.emplace_back(index, amount / 100.f);
        total += amount;
    }
    if (total != 100) return "";
    seed = piece;
    mix = settings;
    mg::Composer composer(0);
    composer.set(mix);
    composer.replay(seed, -1, mg::SkippedIntro);
    std::string bank[mg::ChanCount * 2], title;
    std::ostringstream bars;
    bars.precision(11);
    firstUse.clear();
    for (int i = 0; ; ++i) {
        auto b = composer.next();
        if (!i) title = b.info.title;
        for (auto& s : b.sets) bank[s.ch] = s.bank;
        for (auto& note : b.notes) {
            const auto& name = bank[note.ch];
            if (!name.empty() && !name.starts_with("syn:")) firstUse.emplace(name, i);
        }
        float activity = 0;                                     // the same measure as Engine::map
        for (auto& note : b.notes) activity += note.vel * note.vel;
        bars << b.info.section << ' ' << b.bpm << ' ' << b.beats * 60.0 / b.bpm
             << ' ' << b.info.chord << ' ' << b.info.energy << ' ' << activity / b.beats << '\n';
        if (i + 1 >= b.info.pieceBars) break;
    }
    std::string banks;
    for (auto& [name, bar] : firstUse) {
        if (!banks.empty()) banks += ' ';
        banks += name + ":" + std::to_string(bar);
    }
    report = title + "\n" + banks + "\n" + bars.str();
    trimCache();
    return report.c_str();
}
EMSCRIPTEN_KEEPALIVE int mg_cached(const char* name) { return samples.contains(name); }
EMSCRIPTEN_KEEPALIVE uint8_t* mg_buffer(size_t length) {
    file.resize(length);
    return file.data();
}
EMSCRIPTEN_KEEPALIVE void mg_cancel() {
    mg::stopDecoding();
    decoding.reset();
}
// Helper workers decode parts of a file side by side. The owner opens the bank,
// puts the parts in place and hands the finished instrument to the engine.
EMSCRIPTEN_KEEPALIVE int mg_open(const char* name) {
    auto bank = mg::decodeBank(name, file);
    mg::stopDecoding();
    if (!bank) return 0;
    opened[name] = bank;
    return mg::decodedLength();
}
EMSCRIPTEN_KEEPALIVE uint8_t* mg_place(const char* name, int frame) {
    auto bank = opened.find(name);
    return bank == opened.end() ? nullptr
        : reinterpret_cast<uint8_t*>(bank->second->pcm.data() + (size_t)frame * bank->second->channels);
}
EMSCRIPTEN_KEEPALIVE void mg_close(const char* name, int complete) {
    auto bank = opened.find(name);
    if (bank == opened.end()) return;
    if (complete) {
        mg::finishBank(*bank->second);
        samples[name] = {bank->second, ++tick};
    }
    opened.erase(bank);
    if (complete) trimCache();
}
// In a helper: the number of channels, then the samples of one part.
EMSCRIPTEN_KEEPALIVE int mg_part_open() { return mg::openPart(file); }
EMSCRIPTEN_KEEPALIVE int16_t* mg_part(int from, int frames) {
    return mg::decodePart(from, frames, part) ? part.data() : nullptr;
}
EMSCRIPTEN_KEEPALIVE int mg_begin(const char* name) {
    decoding = mg::decodeBank(name, file);
    return bool(decoding);
}
EMSCRIPTEN_KEEPALIVE int mg_step() {
    if (!decoding) return -1;
    int result = mg::decodeSlice(*decoding);
    if (result > 0) samples[decoding->name] = {decoding, ++tick};
    if (result != 0) {
        mg_cancel();
        trimCache();
    }
    return result;
}
EMSCRIPTEN_KEEPALIVE void mg_start(int rate, int bar) {
    player.reset();
    trimCache();
    player = std::make_unique<mg::Engine>(mg::ReadFile{}, rate, seed, 0);
    player->slack = [] { return .5; };
    player->replay(seed, -1, mg::SkippedIntro, 0, {{0, mix}}, 1, mg::CurrentGeneration, bar);
}
EMSCRIPTEN_KEEPALIVE float* mg_audio(int frames) {
    output.resize(2 * frames);
    player->render(output.data(), frames);
    return output.data();
}
}
