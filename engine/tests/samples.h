// Exercise the decoded recordings through the same Voice as the mixer.
// Keep both channels, including any silent frames after the voice ends.
namespace sampleTests {
using Audio = std::vector<float>;

static void checkMapping(const Bank& bank) {
    const char* name = bank.name.c_str();
    int coverage[128][128]{};
    for (const Zone& z : bank.zones) {
        CHECK(z.keyLo <= z.keyHi && z.keyHi <= 127 && z.velLo <= z.velHi && z.velHi <= 127,
              "%s neplatný rozsah tónu nebo dynamiky", name);
        if (z.keyHi > 127 || z.velHi > 127) continue;
        // A missing layer can go unnoticed because find() falls back to
        // the nearest velocity. Check the actual map before that fallback.
        if (z.art == Articulation::Attack && z.rr == 0) {
            for (int k = z.keyLo; k <= z.keyHi; ++k)
                for (int v = z.velLo; v <= z.velHi; ++v) ++coverage[k][v];
        }
        for (int i = 0; i < z.rrN; ++i) {
            auto alt = bank.find(z.keyLo, z.velLo, i, z.art);
            CHECK(alt && alt->rr == i && alt->rrN == z.rrN && alt->velLo == z.velLo && alt->velHi == z.velHi,
                  "%s tón %d, síla %d, chybí úhoz %d", name, z.keyLo, z.velLo, i);
        }
        if (!z.loopLen) continue;
        // Check the decoded waveform on both sides of the wrap, including
        // the samples read by the cubic interpolator just before it loops.
        if (z.loop < 2) { CHECK(false, "%s chybí začátek smyčky", name); continue; }
        int c = bank.channels;
        const auto* start = bank.pcm.data() + (z.start + z.loop) * c;
        const auto* end = start + z.loopLen * c;
        double error = 0, power = 0;
        for (int i = -2 * c; i < 2 * c; ++i) {
            double diff = start[i] - end[i];
            error += diff * diff;
        }
        for (auto s = start; s < end; ++s) power += (double)*s * *s;
        CHECK(error / (4 * c) < 0.05 * 0.05 * power / (end - start),
              "%s tón %.1f, nápadný skok při opakování smyčky", name, z.root);
    }
    for (int k = 0; k < 128; ++k) {
        auto& row = coverage[k];
        if (std::all_of(std::begin(row), std::end(row), [](int n) { return n == 0; })) continue;
        CHECK(std::all_of(std::begin(row), std::end(row), [](int n) { return n == 1; }),
              "%s tón %d, mezera nebo překryv v dynamice", name, k);
    }
}

static double rms(const Audio& x, const Audio& reference = {}) {
    double sum = 0;
    for (size_t i = 0; i < x.size(); i++) {
        double d = x[i] - (reference.empty() ? 0 : reference[i]);
        sum += d * d;
    }
    return std::sqrt(sum / x.size());
}

struct Player {
    std::shared_ptr<Bank> bank;
    const Patch& patch;
    int sr;

    Voice note(int key, int velocity, int turn = 0, float mute = 0, int gateMs = 1000) const {
        Note n;
        n.gate = sr * gateMs / 1000;
        n.key = (float)key;
        n.vel = velocity / 127.f;
        n.mute = mute;
        Voice v;
        v.start(n, patch, bank, turn, 0, (float)sr, 123);
        CHECK(v.active, "%s %d Hz, tón %d bez zvuku", bank->name.c_str(), sr, key);
        return v;
    }

    Audio render(Voice& v, int ms) const {
        int n = sr * ms / 1000;
        Audio out(2 * n);
        v.render(out.data(), out.data() + n, n, 1);
        CHECK(std::all_of(out.begin(), out.end(), [](float x) { return std::isfinite(x) && std::fabs(x) < 1; }),
              "%s %d Hz, tón %d mimo rozsah", bank->name.c_str(), sr, v.key);
        return out;
    }

    void drums() const {
        // Check the order and wraparound in every velocity layer, then
        // listen for genuinely different hits at a fixed velocity.
        for (const Zone& z : bank->zones) {
            int vel = (z.velLo + z.velHi) / 2;
            CHECK(bank->find(z.keyLo, vel, z.rr + z.rrN) == &z,
                  "%s tón %d, síla %d, chybné pořadí úhozu %d", bank->name.c_str(), z.keyLo, vel, z.rr);
        }
        for (int key : {36, 38, 42}) {
            auto first = bank->find(key, 84, 0);
            CHECK(first && first->rrN >= 3, "%s tón %d, málo úhozů", bank->name.c_str(), key);
            if (!first) continue;
            std::vector<Audio> takes;
            for (int turn = 0; turn < first->rrN; turn++) {
                Voice v = note(key, 84, turn);
                auto hit = render(v, 90);
                CHECK(rms(hit) > 0.001, "%s tón %d, tichý úhoz %d", bank->name.c_str(), key, turn);
                for (auto& prev : takes) CHECK(rms(hit, prev) > 0.001, "%s tón %d, stejný úhoz %d", bank->name.c_str(), key, turn);
                takes.push_back(std::move(hit));
            }
            // Each group contains every take exactly once, but starts
            // on a different one. This breaks a one-bar machine loop.
            int count = first->rrN;
            for (int turn = count; turn <= count * count; ++turn) {
                Voice v = note(key, 84, turn);
                CHECK(render(v, 90) == takes[(turn + turn/count) % count],
                      "%s tón %d, nesprávná obměna úhozu %d", bank->name.c_str(), key, turn);
            }
        }

        // A 40 ms stick hit must still ring a second later. A choke
        // applied after the hit must stop the same recording promptly.
        Voice crash = note(49, 96, 0, 0, 40);
        render(crash, 100);
        Voice choke = crash;
        choke.release(0.03f);
        render(choke, 150);
        CHECK(!choke.active && rms(render(choke, 100)) == 0, "%s nezatlumený činel", bank->name.c_str());
        render(crash, 900);
        CHECK(rms(render(crash, 200)) > 0.0001, "%s useknutý činel", bank->name.c_str());
        if (bank->name == "kit_brush") {
            Voice sweep = note(39, 84, 0, 0, 200);
            render(sweep, 300);
            CHECK(sweep.active && !sweep.released(), "předčasné přerušení tahu štětkou");
            auto end = render(sweep, 150);
            CHECK(rms(end) > 0.0001 && sweep.released(), "chybné zakončení tahu štětkou");
        }
    }

    void piano() const {
        std::set<uint32_t> takes;
        const Zone* prev = nullptr;
        for (int vel = 1; vel <= 127; ++vel) {
            auto z = bank->find(60, vel, 0);
            CHECK(z && vel >= z->velLo && vel <= z->velHi, "klavír bez dynamiky %d", vel);
            if (!z || z == prev) continue;
            takes.insert(z->start);
            if (prev) {
                Voice a = note(60, vel - 1), b = note(60, vel);
                auto x = render(a, 200), y = render(b, 200);
                // One MIDI step at a layer boundary must not replace the
                // entire waveform, even if both takes have similar RMS.
                CHECK(rms(x) > 0.0001 && rms(x, y) < 0.25 * rms(x),
                      "klavír %d Hz, skok dynamiky %d → %d", sr, vel - 1, vel);
            }
            prev = z;
        }
        CHECK(takes.size() == 6, "klavír má %zu dynamik", takes.size());

        // Compare both attacks before either key lifts. The extra sound
        // of the undamped strings should be stronger on the long note.
        auto resonance = [&](int gateMs) {
            Voice v = note(60, 84, 0, 0, gateMs);
            return render(v, 150);
        };
        auto held = resonance(1000), detached = resonance(180);
        auto zones = bank->zones;
        for (auto& z : bank->zones) if (z.art == Articulation::Resonance) z.gain = 0;
        double strong = rms(held, resonance(1000)), weak = rms(detached, resonance(180));
        bank->zones.swap(zones);
        CHECK(strong > 1e-5 && strong > 2 * weak, "klavír %d Hz, chybí rezonance držené struny", sr);
    }

    void articulation(Articulation art) const {
        auto z = bank->find(60, 84, 0, art);
        auto attack = bank->find(60, 84, 0);
        CHECK(z && attack && z->art == art && z->start != attack->start, "%s chybí artikulace %d", patch.id, (int)art);
        // Compare with only this articulation silenced. A filter or a
        // longer envelope on the attack alone cannot pass this check.
        auto play = [&](float mute, bool forced) {
            Voice v = note(60, 84, 0, mute);
            auto held = render(v, 180);
            if (forced) v.release(0.03f);
            else v.release();
            return std::pair{std::move(held), render(v, 350)};
        };
        bool release = art == Articulation::Release;
        auto normal = play(release ? 0 : 1, false);
        auto other = play(0, release);
        auto zones = bank->zones;
        for (auto& zone : bank->zones) if (zone.art == art) zone.gain = 0;
        auto silent = play(release ? 0 : 1, false);
        auto control = play(0, release);
        bank->zones.swap(zones);
        CHECK(other == control, "%s artikulace %d zazněla i bez požadavku", patch.id, (int)art);
        if (release) {
            CHECK(normal.first == silent.first && rms(normal.second, silent.second) > 1e-5,
                  "%s %d Hz, chybné odeznění při puštění", patch.id, sr);
        } else {
            CHECK(rms(normal.first, silent.first) > 1e-5, "%s %d Hz, chybí tlumený úhoz", patch.id, sr);
        }
    }
};
}  // namespace sampleTests

#include "world_bank.h"

static void testSamples() {
    testWorldBank();
    // Both sides of the stereo kernel must follow their own input and
    // ring out before the silent-channel shortcut is allowed to run.
    for (int sr : {44100, 48000}) {
        Biquad pair;
        pair.lowpass(sr, 3700);
        auto reference = pair;
        CHECK(pair.atRest(), "nový filtr má nenulový stav");
        for (int b = 0; b < 20; ++b) {
            float left[kBlock]{}, right[kBlock]{}, a[kBlock]{}, c[kBlock]{};
            if (b == 0) left[kBlock-2] = a[kBlock-2] = 0.62f;
            if (b == 1) right[7] = c[7] = -0.73f;
            pair.run(left, right, kBlock);
            reference.run(a, kBlock, 0);
            reference.run(c, kBlock, 1);
            if (b < 2) CHECK(!pair.atRest(), "filtr ukončil dozvuk předčasně");
            for (int i = 0; i < kBlock; ++i)
                CHECK(std::abs(a[i] - left[i]) < 0.000002f && std::abs(c[i] - right[i]) < 0.000002f,
                      "kanály filtru se liší při %d Hz", sr);
        }
        CHECK(pair.atRest(), "filtr po dozvuku zůstal aktivní");
    }
    // The opposite wall should return a short, filtered copy of a
    // left-only impulse. Check timing independently at both output rates.
    for (int sr : {44100, 48000}) {
        EarlyReflections room;
        room.init((float)sr);
        float l[2048]{1.f}, r[2048]{}, a[2048]{}, b[2048]{};
        for (int i = 0; i < 2048; i += 64) room.run(l+i, r+i, a+i, b+i, 64);
        auto first = [](float* ch) {
            int i = 0;
            while (i < 2048 && std::fabs(ch[i]) < 0.00001f) ++i;
            return i;
        };
        CHECK(std::abs(first(a) - 0.0043f*sr) < 1.f && std::abs(first(b) - 0.0137f*sr) < 1.f,
              "chybí první odrazy nebo se mění vzdálenost stěn při %d Hz", sr);
    }
    // Same pitch, pressure and expression seed. Only the player's turn
    // changes. At a register boundary the original take is allowed.
    for (const char* name : {"sax_tenor", "clarinet", "trumpet", "violin"}) {
        auto bank = decodeBank(name, reader()(std::string(name) + ".mgi"));
        int id = patchIndex(name);
        CHECK(bank && id >= 0, "chybí nástroj %s", name);
        if (!bank || id < 0) continue;
        for (int sr : {44100, 48000}) {
            sampleTests::Player player{bank, patches()[id], sr};
            int different = 0;
            for (int key = 60; key < 76; ++key) {
                auto play = [&](int turn) {
                    Voice v = player.note(key, 84, turn);
                    return player.render(v, 180);
                };
                auto a = play(0), b = play(1), c = play(2);
                CHECK(a == play(3), "%s %d Hz, tón %d neopakuje svůj cyklus", name, sr, key);
                CHECK(std::min({sampleTests::rms(a), sampleTests::rms(b), sampleTests::rms(c)}) > 1e-5,
                      "%s %d Hz, neslyšitelný tón %d", name, sr, key);
                different += std::max(sampleTests::rms(a,b), sampleTests::rms(a,c)) > 1e-4;
            }
            CHECK(different >= 5, "%s %d Hz, jen %d tónů střídá nahrávky", name, sr, different);
        }
    }
    for (const char* name : {"kit_rock", "kit_jazz", "kit_brush", "kit_loud", "kit_studio", "piano", "accordion", "gtr_steel"}) {
        auto bank = decodeBank(name, reader()(std::string(name) + ".mgi"));
        CHECK(bank, "chybí nahrávky pro test %s", name);
        if (!bank) continue;
        bool drums = bank->name.starts_with("kit_");
        int id = patchIndex(drums ? "drums" : name);
        CHECK(id >= 0, "chybí nástroj %s", name);
        if (id < 0) continue;
        for (int sr : {44100, 48000}) {
            sampleTests::Player player{bank, patches()[(size_t)id], sr};
            if (drums) player.drums();
            else {
                if (bank->name == "piano") player.piano();
                player.articulation(Articulation::Release);
                if (bank->name == "gtr_steel") player.articulation(Articulation::Mute);
            }
        }
    }
}
