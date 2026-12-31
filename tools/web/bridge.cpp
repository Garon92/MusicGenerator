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
Timeline score;
uint32_t seed;
int generation;
bool voices;                                                   // the listener wants to hear rap and singing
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

static std::vector<std::pair<int, float>> sharesIn(const char* text) {     // "reggae 60 bossa 40"
    std::istringstream input(text);
    std::vector<std::pair<int, float>> styles;
    std::string id;
    for (int amount; input >> id >> amount;) styles.emplace_back(mg::styleIndex(id), amount / 100.f);
    return styles;
}

extern "C" {
// The genres that play the piece of this seed, "first second third", - for nobody, and the one whose rhythm it moves in.
EMSCRIPTEN_KEEPALIVE const char* mg_cast(uint32_t piece, const char* weights) {
    const auto cast = mg::castOf(sharesIn(weights), piece);
    auto name = [](int i) { return i < 0 ? std::string("-") : std::string(mg::styles()[(size_t)i].id); };
    report = name(cast.leader) + " " + name(cast.guest) + " " + name(cast.third) + " " + name(cast.beat);
    return report.c_str();
}
// How much the drums of a genre carry the others. The strongest ones have the beat first.
EMSCRIPTEN_KEEPALIVE float mg_drive(const char* id) { return mg::driveOf(mg::styleIndex(id)); }
// Several seeds that deal the parts the same way, and the words of the last songs as "singer block songs-ago …". Finds
// the seed whose words were heard the longest ago.
EMSCRIPTEN_KEEPALIVE uint32_t mg_pick(const char* weights, const char* seeds, const char* lately) {
    mg::Settings s;
    s.styles = sharesIn(weights);
    std::vector<mg::Composer::Said> heard;
    std::istringstream words(lately), input(seeds);
    for (int singer, block, ago; words >> singer >> block >> ago;) heard.push_back({singer, block, 0, -ago});
    mg::Composer::Pick pick;
    const bool speaks = !heard.empty() && mg::Composer::speaks(s);
    for (uint32_t piece; !pick.done && input >> piece;) {
        if (!speaks) return piece;
        mg::Composer::weigh(pick, piece, s, heard, 0);
    }
    return (uint32_t)pick.best;
}
// Which song a genre brings in each of the 32 pieces that a listening counts, -1 for one without words. Nothing for a
// genre that need not begin with a song.
EMSCRIPTEN_KEEPALIVE const char* mg_songs(const char* id) {
    const mg::Composer c(1);
    const int genre = mg::styleIndex(id);
    report.clear();
    if (c.opensWithSong(genre)) for (int k = 0; k < 32; ++k) report += (k ? " " : "") + std::to_string(c.songAt(genre, {}, k));
    return report.c_str();
}
// Walk the notes once without rendering PCM. Record when instruments actually
// enter so that a late solo never delays the first bar. The mix can change on
// the way: "0 reggae 60 bossa 40;24 reggae 70 bossa 30". The second line says who
// leads, who visits, and whether anybody raps or sings when voices are wanted.
// The fourth has the words, "singer block singer block …".
EMSCRIPTEN_KEEPALIVE const char* mg_plan(uint32_t piece, int version, const char* mixes, int sing) {
    if (!piece || version < 1 || version > mg::CurrentGeneration) return "";
    mg::Timeline changes;
    std::istringstream parts(mixes);
    for (std::string text; std::getline(parts, text, ';');) {
        std::istringstream input(text);
        mg::Cue cue{};
        if (!(input >> cue.bar) || cue.bar != 0 == changes.empty() || (!changes.empty() && cue.bar <= changes.back().bar)) return "";
        std::string id;
        int amount, total = 0;
        while (input >> id >> amount) {
            int index = mg::styleIndex(id);
            if (index < 0 || amount < 1 || amount > 100 || cue.settings.styles.size() >= 5) return "";
            cue.settings.styles.emplace_back(index, amount / 100.f);
            total += amount;
        }
        if (total != 100) return "";
        changes.push_back(std::move(cue));
    }
    if (changes.empty()) return "";
    seed = piece;
    generation = version;
    voices = sing;
    score = std::move(changes);
    mg::Composer composer(0);
    composer.sings = voices;
    composer.set(score[0].settings);
    composer.replay(seed, -1, mg::SkippedIntro, 0, generation);
    std::string bank[mg::ChanCount * 2], title, cast, words;
    std::ostringstream bars;
    bars.precision(11);
    firstUse.clear();
    size_t cue = 1;
    bool voiced = false;
    // A stroke is five characters: two for its place in the bar, then what it was and who played it, its key and strength.
    auto digit = [](int x) { return "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_"[std::clamp(x, 0, 63)]; };
    for (int i = 0; ; ++i) {
        if (cue < score.size() && score[cue].bar == i) composer.set(score[cue++].settings);
        auto b = composer.next();
        if (!i) {
            title = b.info.title;
            for (int who : {b.info.leader, b.info.guest, b.info.third}) cast += (cast.empty() ? "" : " ") + (who < 0 ? "-" : std::string(mg::styles()[(size_t)who].id));
            for (auto& w : composer.said()) words += (words.empty() ? "" : " ") + std::to_string(w.singer) + " " + std::to_string(w.block);
        }
        voiced |= b.info.voiced;
        for (auto& s : b.sets) bank[s.ch] = s.bank;
        for (auto& note : b.notes) {
            const auto& name = bank[note.ch];
            if (!name.empty() && !name.starts_with("syn:")) firstUse.emplace(name, i);
        }
        float activity = 0;                                     // the same measure as Engine::map
        for (auto& note : b.notes) activity += note.vel * note.vel;
        bars << b.info.section << ' ' << b.bpm << ' ' << b.beats * 60.0 / b.bpm
             << ' ' << b.info.chord << ' ' << b.info.energy << ' ' << activity / b.beats << ' ';
        for (int who : {b.info.leader, b.info.guest, b.info.third}) bars << (who < 0 ? "-" : mg::styles()[(size_t)who].id) << ' ';
        bars << (b.info.way ? b.info.way : '-') << ' ';          // b when they are one band, or what the guest does
        for (auto& s : mg::strikesOf(b)) {
            const int at = std::clamp((int)std::lround((s.beat + s.ms * b.bpm / 60000) / b.beats * 4095), 0, 4095);
            bars << digit(at / 64) << digit(at % 64) << digit(s.kind + 8 * s.guest) << digit((s.key - 24)) << digit((int)std::lround(s.strength * 63));
        }
        bars << '\n';
        if (i + 1 >= b.info.pieceBars) break;
    }
    std::string banks;
    for (auto& [name, bar] : firstUse) {
        if (!banks.empty()) banks += ' ';
        banks += name + ":" + std::to_string(bar);
    }
    report = title + "\n" + cast + (voiced ? " voice" : " -") + "\n" + banks + "\n" + words + "\n" + bars.str();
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
    player->sing(voices);
    player->replay(seed, -1, mg::SkippedIntro, 0, score, 1, generation, bar);
}
// Shares under a finger, "reggae 70 bossa 30". What is rendered from now on follows at once.
EMSCRIPTEN_KEEPALIVE void mg_lean(const char* mix) {
    if (!player) return;
    std::vector<std::pair<int, float>> shares;
    std::istringstream input(mix);
    std::string id;
    for (float amount; input >> id >> amount;) shares.emplace_back(mg::styleIndex(id), amount / 100);
    player->lean(shares);
}
EMSCRIPTEN_KEEPALIVE float* mg_audio(int frames) {
    output.resize(2 * frames);
    player->render(output.data(), frames);
    return output.data();
}
}
