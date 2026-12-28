// Recorded and rendered instruments in memory, loaded in the background before they are needed.
#pragma once
#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include "common.h"

namespace mg {

enum class Articulation : uint8_t { Attack, Release, Mute, Resonance };

struct Zone {
    uint8_t keyLo, keyHi, velLo, velHi, rr, rrN;
    float root, gain;
    uint32_t start, len, loop, loopLen;
    Articulation art = Articulation::Attack;
    uint32_t onset = 0;  // frames to the first sustained sound, measured after decode
};

struct Bank {
    std::string name;
    int sr = 44100, channels = 1;
    float lead = 0;  // seconds until the sound of a note is really there; slow bows start this much earlier
    std::vector<int16_t> pcm;
    std::vector<Zone> zones;
    size_t bytes() const { return pcm.size() * 2 + zones.size() * sizeof(Zone); }
    const Zone* find(int key, int vel, uint32_t turn, Articulation art = Articulation::Attack) const;
};

using ReadFile = std::function<std::vector<uint8_t>(const std::string&)>;

std::shared_ptr<Bank> decodeBank(const std::string& name, const std::vector<uint8_t>& file);
// Electronic drum kits are synthesised, "syn:909:<seed>", so every piece can have its own.
std::shared_ptr<Bank> renderKit(const std::string& name);

class BankStore {
public:
    explicit BankStore(ReadFile read, int workers = 3, size_t budget = 190u << 20);
    ~BankStore();
    void request(const std::string& name);
    void need(const std::vector<std::string>& names);         // asks for them and keeps them in memory, whatever the budget
    void prioritize(const std::vector<std::string>& names);   // like need, but load this selection before older queued work
    bool settled(const std::string& name);                    // loaded, or known to be unreadable
    std::shared_ptr<Bank> get(const std::string& name);       // null while loading
    std::shared_ptr<Bank> wait(const std::string& name);
    void idle();                                               // until everything asked for is in memory
    size_t bytes();
    int failures() const { return failed; }

private:
    struct Entry {
        std::shared_ptr<Bank> bank;
        bool loading = false, broken = false;
        uint64_t used = 0;
        int waiters = 0;
    };
    void requestLocked(const std::string& name, Entry& entry);
    void work();
    void trim();
    ReadFile read;
    std::map<std::string, Entry> all;
    std::vector<std::string> queue, needed;
    std::vector<std::thread> threads;
    std::mutex m;
    std::condition_variable todo, done;
    uint64_t clock = 0;
    size_t budget;
    int busy = 0, failed = 0;
    bool quit = false;
};

}  // namespace mg
