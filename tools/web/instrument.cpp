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

// The bank is private to the loader until every sample and onset is ready.
// Positive = finished, zero = yield to audio, negative = corrupt bank.
int decodeSlice(Bank& b) {
    if (!stream) return -1;
    const int frames = std::min(length - cursor, 65536);
    int got = stb_vorbis_get_samples_short_interleaved(stream.get(), b.channels,
        b.pcm.data() + cursor * b.channels, frames * b.channels);
    if (got != frames) return -1;
    cursor += got;
    if (cursor < length) return 0;
    if (b.lead > .012f)
        for (auto& zone : b.zones)
            if (zone.art == Articulation::Attack) zone.onset = onsetFrames(b, zone);
    return 1;
}
}
