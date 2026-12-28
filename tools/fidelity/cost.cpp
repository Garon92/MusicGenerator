// One fresh process per style and seed. Time the render thread after the bank is warm.
// The driver compiles this same probe against both releases.
#include "engine.h"
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <sys/resource.h>

namespace {
double seconds(clockid_t clock) {
    timespec t{};
    if (clock_gettime(clock, &t)) throw std::runtime_error("CPU clock unavailable");
    return double(t.tv_sec) + double(t.tv_nsec) * 1e-9;
}

long long peakRssBytes() {
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage)) throw std::runtime_error("process memory unavailable");
#ifdef __APPLE__
    return usage.ru_maxrss;
#elif defined(__linux__)
    return 1024LL * usage.ru_maxrss;
#else
#error Check the units of ru_maxrss on this system.
#endif
}
}

int main(int argc, char** argv) try {
    if (argc != 6) throw std::runtime_error("expected BANK STYLE SEED WARMUP_SECONDS SECONDS");
    const std::string bank = argv[1];
    const int style = mg::styleIndex(argv[2]);
    const auto seed = std::stoull(argv[3]);
    const int warmup = std::stoi(argv[4]), length = std::stoi(argv[5]);
    if (style < 0 || warmup < 1 || length < 1) throw std::runtime_error("bad arguments");
    if (!mg::styleErrors().empty()) throw std::runtime_error("failed to read the style definitions");
    constexpr int rate = 48000, frames = rate / 2;  // background requests in Speaker.kt
    std::vector<float> output(2 * frames);
    auto read = [&](const std::string& file) {
        std::ifstream f(bank + "/" + file, std::ios::binary | std::ios::ate);
        std::vector<uint8_t> bytes;
        if (f && f.tellg() > 0) {
            bytes.resize(static_cast<size_t>(f.tellg()));
            f.seekg(0);
            if (!f.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) bytes.clear();
        }
        return bytes;
    };
    const double startup = seconds(CLOCK_PROCESS_CPUTIME_ID);
    mg::Engine engine(read, rate, seed, 3, 170u << 20);
    engine.slack = [] { return 0.5; }; // Live configuration after loading.
    mg::Settings selection;
    selection.styles = {{style, 1.f}};
    engine.set(selection);
    engine.prepare();
    engine.store.idle();
    if (!engine.prepared() || engine.store.failures()) throw std::runtime_error("bank incomplete");
    const double setupCpu = seconds(CLOCK_PROCESS_CPUTIME_ID) - startup;
#if defined(__aarch64__)
    // Match the near-zero handling of the render call in jni.cpp.
    uint64_t fpcr;
    asm volatile("mrs %0, fpcr" : "=r"(fpcr));
    asm volatile("msr fpcr, %0" : : "r"(fpcr | (1u << 24)));
#endif
    for (int n = 0; n < 2 * warmup; ++n) engine.render(output.data(), frames);
    engine.store.idle();
    double cpu = 0, power = 0;
    size_t size = engine.store.bytes();
    for (int n = 0; n < 2 * length; ++n) {
        const double start = seconds(CLOCK_THREAD_CPUTIME_ID);
        engine.render(output.data(), frames);
        cpu += seconds(CLOCK_THREAD_CPUTIME_ID) - start;
        // Outside the timed path. Detect empty or invalid renders and monitor decoded memory.
        for (double x : output) power += x * x;
        size = std::max(size, engine.store.bytes());
    }
    engine.store.idle();
    size = std::max(size, engine.store.bytes());
    if (engine.store.failures() || !std::isfinite(power) || power <= 0 || cpu <= 0)
        throw std::runtime_error("render failed");
    std::printf("%.9f\t%.9f\t%zu\t%lld\n", cpu, setupCpu, size, peakRssBytes());
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
