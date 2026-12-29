// Adapt the native MGI reader to cooperative decoding. Keep its file checks,
// zone mapping, levels, drum synthesizer and sample format. Only change the
// two calls through which it reads and releases the validated Vorbis stream.
#include <cstdlib>
#include <memory>
#define STB_VORBIS_HEADER_ONLY
#include "../../engine/third_party/stb_vorbis.c"

namespace {
std::unique_ptr<stb_vorbis, decltype(&stb_vorbis_close)> stream(nullptr, stb_vorbis_close);
int length, cursor;

int deferRead(stb_vorbis* source, int channels, short*, int shorts) {
    stream.reset(source);
    cursor = 0;
    length = shorts / channels;
    return length;
}

void releaseTransient(stb_vorbis* source) {
    if (source != stream.get()) stb_vorbis_close(source);
}
}

#define BankStore ThreadedBankStore
#define stb_vorbis_get_samples_short_interleaved deferRead
#define stb_vorbis_close releaseTransient
#include "../../engine/src/bank.cpp"
#undef stb_vorbis_close
#undef stb_vorbis_get_samples_short_interleaved
#undef BankStore

namespace mg {
void stopDecoding() { stream.reset(); }

int decodedLength() { return length; }

// The bank is private to the loader until every sample and onset is ready.
void finishBank(Bank& b) {
    if (b.lead > .012f)
        for (auto& zone : b.zones)
            if (zone.art == Articulation::Attack) zone.onset = onsetFrames(b, zone);
}

// Positive = finished, zero = yield to audio, negative = corrupt bank.
int decodeSlice(Bank& b) {
    if (!stream) return -1;
    const int frames = std::min(length - cursor, 65536);
    int got = stb_vorbis_get_samples_short_interleaved(stream.get(), b.channels,
        b.pcm.data() + cursor * b.channels, frames * b.channels);
    if (got != frames) return -1;
    cursor += got;
    if (cursor < length) return 0;
    finishBank(b);
    return 1;
}

// A helper worker decodes only its part of a file. It never holds the whole bank.
int openPart(const std::vector<uint8_t>& f) {
    stream.reset();
    if (f.size() < 32) return 0;
    auto u32 = [&](size_t at) { uint32_t v; std::memcpy(&v, &f[at], 4); return v; };
    const size_t at = 28 + (size_t)u32(20) * 32;
    if (at + 4 > f.size() || u32(at) > f.size() - at - 4) return 0;
    stream.reset(stb_vorbis_open_memory(f.data() + at + 4, (int)u32(at), nullptr, nullptr));
    return stream ? stb_vorbis_get_info(stream.get()).channels : 0;
}

bool decodePart(int from, int frames, std::vector<int16_t>& out) {
    if (!stream || !stb_vorbis_seek(stream.get(), (unsigned)from)) return false;
    const int channels = stb_vorbis_get_info(stream.get()).channels;
    out.resize((size_t)frames * channels);
    return stb_vorbis_get_samples_short_interleaved(stream.get(), channels, out.data(), frames * channels) == frames;
}
}
