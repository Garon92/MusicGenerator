// Isolated held bass tones, bypassing the channel EQ and the limiter.
static void testClubBass() {
    struct Levels {
        double sub = 0, side = 0, high = 0;
        float peak = 0;
        bool finite = true;
    };
    auto measure = [](const Patch& patch, int sr, float cut) {
        Voice v;
        Note n;
        n.vel = 0.77f;
        n.key = 33;
        n.gate = sr;
        v.start(n, patch, {}, 0, 0, (float)sr, 12345);
        Levels result;
        Biquad sub, highs;
        sub.lowpass((float)sr, 100);
        highs.highpass((float)sr, 1200);
        for (int i = 0; i < sr; i += kBlock) {
            float l[kBlock]{}, r[kBlock]{}, high[kBlock];
            v.render(l, r, kBlock, cut);
            for (int j = 0; j < kBlock; ++j) {
                result.finite &= std::isfinite(l[j]) && std::isfinite(r[j]);
                result.peak = std::max({result.peak, std::fabs(l[j]), std::fabs(r[j])});
                high[j] = (l[j] + r[j]) * 0.5f;
                r[j] = (l[j] - r[j]) * 0.5f;
                l[j] = high[j];
            }
            sub.run(l, r, kBlock);
            highs.run(high, kBlock, 0);
            if (i < sr / 10) continue;
            for (int j = 0; j < kBlock; ++j) {
                result.sub += l[j] * l[j];
                result.side += r[j] * r[j];
                result.high += high[j] * high[j];
            }
        }
        return result;
    };
    for (auto id : {"bass_roll", "bass_squelch", "bass_neuro", "bass_reese"}) {
        int index = patchIndex(id);
        CHECK(index >= 0, "%s: chybí nástroj", id);
        if (index < 0) continue;
        for (int sr : {24000, 44100, 48000}) {
            auto& p = patches()[index];
            auto dark = measure(p, sr, 0.33f), bright = measure(p, sr, 1.95f);
            CHECK(dark.finite && bright.finite && std::max(dark.peak, bright.peak) < 0.85f,
                  "%s: nestabilní filtr při %d Hz", id, sr);
            CHECK(dark.sub > sr * 0.001 && bright.sub > dark.sub * 0.60 && bright.sub < dark.sub * 1.65,
                  "%s: filtr mění hlasitost subbasu", id);
            CHECK(bright.side < bright.sub * 0.003 && dark.side < dark.sub * 0.003,
                  "%s: spodní pásmo se rozchází mezi kanály", id);
            CHECK(bright.high > dark.high * 2.0, "%s: chybí pohyb filtru", id);
        }
    }
}
