#pragma once
// A mix as full as a record: no holes in its middle, a bass that a laptop can play too, words that nobody cut up to fit
// them into the tempo, and as loud as the records next to it.

// The power between two frequencies, dB.
static double powerIn(const std::vector<float>& x, float rate, float from, float to) {
    Biquad f[4];
    for (int k = 0; k < 2; ++k) f[k].highpass(rate, from, k ? 1.31f : .54f), f[k + 2].lowpass(rate, to, k ? 1.31f : .54f);
    double sum = 0;
    std::vector<float> y = x;
    for (auto& q : f) q.run(y.data(), (int)y.size(), 0);
    for (size_t i = y.size() / 3; i < y.size(); ++i) sum += y[i] * y[i];
    return 10 * std::log10(sum / (double)(y.size() - y.size() / 3) + 1e-15);
}

// How evenly a record is filled may change the balance of its bands, but whatever little it does, it must not swallow
// anything where the bands meet. In a mix it used to: half of the split sound over half of the whole one.
static void testPressHoles() {
    constexpr int rate = 48000, n = 1500 * kBlock;
    Rng r(5);
    std::vector<float> dry((size_t)n);
    float a = 0, b = 0, c = 0;
    for (float& x : dry) {                                                             // as much in every octave
        const float white = r.range(-.1f, .1f);
        a += .0021f * (white - a), b += .021f * (white - b), c += .21f * (white - c);
        x = 9 * a + 3 * b + c + .2f * white;
    }
    for (const float little : {.02f, .06f, .12f, .4f}) {
        auto left = dry, right = dry;
        Press press;
        press.init(rate);
        const float want[3] = {little, little, little};
        for (int i = 0; i < n; i += kBlock) press.run(&left[(size_t)i], &right[(size_t)i], kBlock, want);
        for (const float hz : {110.f, 160.f, 230.f, 700.f, 1400.f, 2000.f, 2800.f}) {
            const double off = powerIn(left, rate, hz * .84f, hz * 1.19f) - powerIn(dry, rate, hz * .84f, hz * 1.19f);
            CHECK(std::fabs(off) < 2, "vyrovnání pásem o %.2f mění okolí %.0f Hz o %.1f dB", little, hz, off);
        }
    }
}

// A tone that only big speakers can play gets overtones for the small ones. A bass that has its own stays as it is.
static void testSmallSpeakers() {
    constexpr int rate = 48000, n = 1500 * kBlock;
    for (const float hz : {38.9f, 46.2f, 55.f}) for (const bool rich : {false, true}) {
        std::vector<float> x((size_t)n);
        for (int i = 0; i < n; ++i) for (int h = 1; h < (rich ? 9 : 2); ++h)
            x[(size_t)i] += .3f / (float)h * std::sin(2 * kPi * std::fmod(hz * (float)h / rate * (float)i, 1.f));
        auto left = x, right = x;
        Chest chest;
        chest.init(rate);
        for (int i = 0; i < n; i += kBlock) chest.run(&left[(size_t)i], &right[(size_t)i], kBlock);
        const double tone = toneAt(left, hz, rate, rate), more = toneAt(left, 2 * hz, rate, rate) - tone;
        if (rich) CHECK(std::fabs(toneAt(left, 2 * hz, rate, rate) - toneAt(x, 2 * hz, rate, rate)) < 1, "basa s vlastními alikvotami zní na %.0f Hz jinak", hz);
        else CHECK(more > -15 && more < -4, "hluboký tón %.0f Hz má na malém reproduktoru jen %.1f dB", hz, more);
        CHECK(std::fabs(tone - toneAt(x, hz, rate, rate)) < 1, "samotný tón %.0f Hz se změnil o %.1f dB", hz, tone - toneAt(x, hz, rate, rate));
    }
}

// Nothing deep pushes the whole band down: a kick would make it pump.
static void testDeafToKicks() {
    constexpr int rate = 48000, n = 750 * kBlock;
    for (const float hz : {45.f, 700.f}) {
        std::vector<float> l((size_t)n), r;
        for (int i = 0; i < n; ++i) l[(size_t)i] = .8f * std::sin(2 * kPi * std::fmod(hz / rate * (float)i, 1.f));
        r = l;
        Compressor glue;
        glue.sieve = 1 - std::exp(-2 * kPi * 110.f / rate);
        glue.set(rate, -14, 2.4f, 22, 190, 0);
        for (int i = 0; i < n; i += kBlock) glue.run(&l[(size_t)i], &r[(size_t)i], kBlock);
        const double taken = 20 * std::log10((double)glue.reduction);
        CHECK(hz < 100 ? taken > -2.5 : taken < -4, "tón %.0f Hz ztiší celou kapelu o %.1f dB", hz, -taken);
    }
}

// Whoever raps over a band with another tempo runs a little faster or slower as a whole. His words are never cut and put
// together again, or they would rattle.
static void testWholeWords() {
    auto bank = std::make_shared<Bank>();
    bank->channels = 1, bank->sr = 32000;
    Rng r(4);
    float hum = 0;
    for (int i = 0; i < 32000 * 12; ++i) {                                             // never the same twice, so that every jump shows
        hum += .12f * (r.range(-1, 1) - hum);
        bank->pcm.push_back((int16_t)(9000 * hum * (.6f + .4f * std::sin(2 * kPi * (float)i / 7000))));
    }
    const std::string words(32, 'e');
    const Block verse{16000, 16000, 0, 0, 8, 2, 'v', words.c_str(), "", ""};
    for (const double tempo : {.92, .97, 1., 1.05, 1.09}) {
        Voice v;
        Note n;
        n.vel = .95f, n.block = &verse, n.spoken = true, n.tape = 16000, n.pace = 32000 / 48000. * tempo, n.gate = 48000 * 6;
        v.start(n, patches()[(size_t)patchIndex("words")], bank, 0, 0, 48000, 1);
        std::vector<float> l((size_t)(1800 * kBlock)), right(l.size());
        for (size_t at = 0; at < l.size(); at += kBlock) v.render(l.data() + at, right.data() + at, kBlock, 1);
        double least = 1;
        for (size_t from = 9600; from + 9600 < l.size(); from += 9600) {
            double both = 0, one = 1e-9, two = 1e-9;
            for (size_t i = from; i < from + 9600; ++i) {
                const double at = 16000 + n.pace * (double)i;
                const size_t k = (size_t)at;
                const double x = lerp((float)bank->pcm[k], (float)bank->pcm[k + 1], (float)(at - (double)k));
                both += x * l[i], one += x * x, two += l[i] * l[i];
            }
            least = std::min(least, both / std::sqrt(one * two));
        }
        CHECK(least > .95, "slova v tempu %.2f nejsou vcelku (shoda s nahrávkou %.2f)", tempo, least);
    }
}

// Mixes the way people put them together leave about as loud as a released record, all of them alike, and still clean.
static void testLoudMixes() {
    const char* genres[] = {"rap", "jazz", "metal", "house", "country", "disco", "reggae", "lofi", "techno", "classical", "funk", "trap",
                            "salsa", "folk", "dubstep", "soul", "synthwave", "blues", "pop", "ambient", "drill", "swing", "rock", "bossa"};
    constexpr int many = 12;
    double loud[many]{};
    spread(many, [&](int k) {
        Rng r((uint64_t)k + 40);
        Settings s;
        const int first = r.i(24), next = (first + 1 + r.i(23)) % 24;
        for (int g : {first, next}) s.styles.push_back({styleIndex(genres[g]), k % 2 ? .5f : g == first ? .7f : .3f});
        Engine e(reader(), 48000, (uint64_t)k + 500, 1);
        e.set(s);
        std::vector<float> x(48000 * 2 * 50);
        e.render(x.data(), 48000 * 50);
        const Sound q = listen(x, 48000, 48000 * 12);
        loud[k] = q.lufs;
        CHECK(q.lufs > -17 && q.lufs < -8.5, "%s: hlasitost %.1f", names(s).c_str(), q.lufs);
        CHECK(q.finite && q.peak <= .895, "%s: špička %.3f", names(s).c_str(), q.peak);
    });
    std::sort(std::begin(loud), std::end(loud));
    CHECK(loud[many / 2] > -14, "mixy jsou tiché: %.1f", loud[many / 2]);
}

// A song is as loud as it is, whatever was played before it. The matcher used to leave the damper of a loud one on the next
// one, so whoever took a genre out of a mix heard half a minute of quiet music.
static void testLoudAtOnce() {
    constexpr int rate = 44100;
    const std::pair<Settings, Settings> changes[] = {{mixOf({{"trance", .3f}, {"pop", .45f}, {"bigband", .25f}}), mixOf({{"pop", .5f}, {"bigband", .5f}})},
                                                     {mixOf({{"metal", .5f}, {"edm", .5f}}), mixOf({{"metal", .3f}, {"jazz", .7f}})},
                                                     {mixOf({{"disco", .5f}, {"rock", .5f}}), mixOf({{"folk", .5f}, {"rock", .5f}})}};
    spread(6, [&](int k) {
        const auto& [before, after] = changes[k / 2];
        Engine e(reader(), rate, (uint64_t)k + 21, 1);
        Info info;
        int64_t from = -1;
        std::vector<float> x(2 * 45 * rate);
        e.set(before);
        e.render(x.data(), 45 * rate);
        Mark mark;
        const int64_t now = e.position();
        e.at(now, &mark, nullptr);
        const int was = mark.info.piece;
        e.onBar = [&](const BarOut& b, int64_t frame) { if (from < 0 && b.info.piece > was) info = b.info, from = frame - now; };
        e.setAndSkip(after, 2);
        x.assign(2 * 30 * rate, 0);
        e.render(x.data(), 30 * rate);
        CHECK(from >= 0 && from < 8 * rate, "%s: nová skladba nezačala", names(after).c_str());
        if (from < 0 || from >= 8 * rate) return;
        Engine alone(reader(), rate, 1, 1);
        alone.replay(info.seed, info.home, info.startMode, info.startBpm, {{0, after}}, 1);
        std::vector<float> y(2 * 20 * rate);
        alone.render(y.data(), 20 * rate);
        const std::vector<float> part(x.begin() + 2 * (from + 2 * rate), x.begin() + 2 * (from + 16 * rate)), own(y.begin() + 2 * 2 * rate, y.begin() + 2 * 16 * rate);
        const double off = listen(part, rate).lufs - listen(own, rate).lufs;
        CHECK(std::fabs(off) < 1.2, "%s po %s: skladba začala o %+.1f dB jinak než sama", names(after).c_str(), names(before).c_str(), off);
    });
}

static void testDense() {
    testPressHoles();
    testSmallSpeakers();
    testDeafToKicks();
    testWholeWords();
    testLoudMixes();
    testLoudAtOnce();
}
