#pragma once
// A clean sound at full volume on good speakers: nothing over the ceiling, no overtones that belong to no note, no sharp s,
// no bass that wanders between the boxes, no sudden jump of the loudness.

// The highest point of the curve that a converter draws through the samples, found at eight times as many points.
static float trueTop(const std::vector<float>& x, int channels = 1) {
    constexpr int half = 24, steps = 8;
    static const auto taps = [] {
        std::array<std::array<float, 2 * half>, steps> t{};
        for (int s = 0; s < steps; ++s) {
            double sum = 0;
            for (int k = 0; k < 2 * half; ++k) {
                const double d = k - (half - 1) - (double)s / steps, w = std::cos(kPi * d / (2 * half + 1));
                sum += t[(size_t)s][(size_t)k] = (float)((std::fabs(d) < 1e-9 ? 1 : std::sin(kPi * d) / (kPi * d)) * w * w);
            }
            for (float& v : t[(size_t)s]) v = (float)(v / sum);
        }
        return t;
    }();
    float top = 0;
    const size_t n = x.size() / (size_t)channels;
    for (int c = 0; c < channels; ++c) for (size_t i = half; i + half < n; ++i) {
        const auto at = [&](size_t k) { return x[k * (size_t)channels + (size_t)c]; };
        if (std::max(std::fabs(at(i)), std::fabs(at(i + 1))) < .7f * std::max(top, .3f)) continue;
        for (auto& t : taps) {
            float y = 0;
            for (int k = 0; k < 2 * half; ++k) y += t[(size_t)k] * at(i + (size_t)k - (half - 1));
            top = std::max(top, std::fabs(y));
        }
    }
    return top;
}
// How strong one frequency is, dB below full scale.
static double toneAt(const std::vector<float>& x, double hz, double rate, size_t from = 0) {
    double a = 0, b = 0, all = 0;
    const size_t n = x.size() - from;
    for (size_t i = 0; i < n; ++i) {
        const double w = .5 - .5 * std::cos(2 * kPi * (double)i / (double)n), p = 2 * kPi * std::fmod(hz * (double)i / rate, 1.);
        a += w * x[from + i] * std::cos(p), b += w * x[from + i] * std::sin(p), all += w;
    }
    return 20 * std::log10(2 * std::hypot(a, b) / all + 1e-12);
}

static void testLimiter() {
    constexpr int rate = 48000, n = rate;
    Rng r(7);
    struct Case { const char* name; std::function<float(int)> wave; };
    const Case cases[] = {
        {"kopák", [](int i) { const float t = (float)(i % 24000) / rate; return 3.f * std::sin(2 * kPi * (48 * t + 9 * (1 - std::exp(-30 * t)))) * std::exp(-6 * t); }},
        {"tón mezi vzorky", [](int i) { return 2.f * std::sin(2 * kPi * (.25f * (float)i + .125f)); }},
        {"obdélník", [](int i) { return i / 109 % 2 ? 2.f : -2.f; }},
        {"lupnutí", [](int i) { return i % 4800 == 100 ? 4.f : i % 4800 == 101 ? -4.f : 0.f; }},
    };
    for (auto& c : cases) {
        Limiter l;
        l.init(rate, -1);
        std::vector<float> left((size_t)n), right;
        for (int i = 0; i < n; ++i) left[(size_t)i] = c.wave(i);
        right = left;
        for (int i = 0; i + kBlock <= n; i += kBlock) l.run(&left[(size_t)i], &right[(size_t)i], kBlock);
        CHECK(trueTop(left) < .95f, "limiter pustil u zvuku %s špičku %.3f", c.name, trueTop(left));
    }
    // What fits under the ceiling only comes later, not a bit different.
    Limiter l;
    l.init(rate, -1);
    std::vector<float> x((size_t)(64 * kBlock)), y, z;
    for (float& v : x) v = r.range(-.4f, .4f);
    y = z = x;
    for (size_t i = 0; i < x.size(); i += kBlock) l.run(&y[i], &z[i], kBlock);
    bool same = true;
    for (size_t i = Limiter::Delay; i < x.size(); ++i) same &= y[i] == x[i - Limiter::Delay];
    CHECK(same, "limiter mění i zvuk, který se pod strop vejde");
}

static void testWarmth() {
    constexpr int rate = 48000, n = rate / 2;
    std::vector<float> x((size_t)n), plain, right;
    for (int i = 0; i < n; ++i) x[(size_t)i] = .5f * std::sin(2 * kPi * std::fmod(7000.f / rate * (float)i, 1.f));
    plain = x;
    for (float& v : plain) v = fastTanh(3 * v);
    right = x;
    Warmth w;
    for (int i = 0; i + kBlock <= n; i += kBlock) w.run(&x[(size_t)i], &right[(size_t)i], kBlock, 3, 1);
    // The fifth overtone lies at 35 kHz. A plain circuit folds it down to 13 kHz, where it belongs to no note.
    const double folded = toneAt(plain, 13000, rate, 2400), left = toneAt(x, 13000, rate, 2400);
    CHECK(left < folded - 12, "přebuzený nástroj má falešný tón jen o %.1f dB slabší než bez zpřesnění", folded - left);
    CHECK(std::fabs(toneAt(x, 7000, rate, 2400) - toneAt(plain, 7000, rate, 2400)) < .5, "zpřesnění mění samotný tón");
}

static void testSilk() {
    constexpr int rate = 48000, n = 4 * rate;
    Rng r(3);
    std::vector<float> x((size_t)n), hiss((size_t)n);
    float z = 0;
    for (int i = 0; i < n; ++i) {
        const bool s = i % 24000 >= 18000 && i % 24000 < 24000 - 1200;                  // a vowel, then an s as loud as the vowel
        for (int k = 1; k < 12; ++k) if (!s) x[(size_t)i] += .12f / (float)k * std::sin(2 * kPi * std::fmod(180.f * (float)(k * i) / rate, 1.f));
        const float white = r.range(-1, 1);
        if (s) x[(size_t)i] = hiss[(size_t)i] = .25f * (white - z);
        z = white;
    }
    auto y = x, right = x;
    Silk silk;
    silk.init(rate);
    for (int i = 0; i + kBlock <= n; i += kBlock) silk.run(&y[(size_t)i], &right[(size_t)i], kBlock, -12);
    double before = 0, after = 0, vowel = 0, kept = 0;
    for (int i = 2 * rate; i < n; ++i) {
        const int at = i % 24000;
        if (at >= 18600 && at < 22200) before += x[(size_t)i] * x[(size_t)i], after += y[(size_t)i] * y[(size_t)i];
        if (at >= 4000 && at < 17000) vowel += x[(size_t)i] * x[(size_t)i], kept += y[(size_t)i] * y[(size_t)i];
    }
    CHECK(after < before * .4, "sykavka zeslábla jen o %.1f dB", 10 * std::log10(before / after));
    CHECK(std::fabs(10 * std::log10(kept / vowel)) < .1, "s sykavkami se mění i samohlásky");
}

// A note may start anywhere between two steps of the envelope. It must not tick because of that: whoever comes in softly
// comes in softly from every place in a block.
static void testSoftStarts() {
    constexpr int rate = 48000, n = 6 * kBlock;
    BankStore store(reader(), 1, (size_t)1500 << 20);
    std::vector<std::pair<const Patch*, std::shared_ptr<Bank>>> all;
    for (auto& p : patches()) if (p.kind != Kind::Words && p.a > .0015f) all.push_back({&p, p.bank ? store.wait(p.bank) : nullptr});
    CHECK(all.size() > 60, "málo nástrojů s náběhem: %zu", all.size());
    spread((int)all.size(), [&](int k) {
        const Patch& p = *all[(size_t)k].first;
        if (p.bank && !all[(size_t)k].second) return;                                    // the data test complains about a missing bank
        auto steepest = [&](int delay) {
            std::vector<float> l((size_t)n, 0.f), r((size_t)n, 0.f);
            Voice v;
            Note x;
            x.key = (float)std::clamp(std::string_view(p.fam) == "bass" ? 38 : (p.lo + p.hi) / 2, p.lo, p.hi), x.vel = .8f, x.gate = rate;
            v.start(x, p, all[(size_t)k].second, 1, delay, (float)rate, 77);
            for (int q = 0; q < n; q += kBlock) v.render(&l[(size_t)q], &r[(size_t)q], kBlock, 1);
            float top = 1e-6f, jump = 0;
            for (int i = delay; i < delay + 200; ++i) top = std::max(top, std::fabs(l[(size_t)i]));
            for (int i = delay + 1; i < delay + 80; ++i) jump = std::max(jump, std::fabs(l[(size_t)i] - l[(size_t)i - 1]));
            return jump / top;
        };
        const float usual = steepest(0);
        for (int delay : {15, 31, 47, 63}) CHECK(steepest(delay) < 1.5f * usual + .03f, "%s lupne, když začne o %d vzorků později (skok %.2f místo %.2f)", p.id, delay, steepest(delay), usual);
    });
}

// How much sharper the wave bends at one place than anywhere around it, dB below the top of the wave.
static double bend(const std::vector<float>& x, int at) {
    const auto third = [&](int i) { return std::fabs(x[(size_t)i] - 3 * x[(size_t)i - 1] + 3 * x[(size_t)i - 2] - x[(size_t)i - 3]); };
    float here = 0, around = 0, top = 1e-6f;
    for (int i = at; i < at + 4; ++i) here = std::max(here, third(i));
    for (int i = at - 600; i < at + 600; ++i) {
        top = std::max(top, std::fabs(x[(size_t)i]));
        if (i < at - 8 || i > at + 60) around = std::max(around, third(i));
    }
    return 20 * std::log10(std::max(here - around, 1e-9f) / top);
}
// The band may turn darker while a tone still sounds, and its strip may get another setting. Neither may tick.
static void testSoundingTones() {
    constexpr int rate = 48000, at = 60 * kBlock, n = at + 20 * kBlock;
    BankStore store(reader(), 1, (size_t)1500 << 20);
    std::vector<std::pair<const Patch*, std::shared_ptr<Bank>>> all;
    for (auto& p : patches()) if (p.kind != Kind::Words && p.a < .06f && p.s > .2f) all.push_back({&p, p.bank ? store.wait(p.bank) : nullptr});
    CHECK(all.size() > 60, "málo držených nástrojů: %zu", all.size());
    spread((int)all.size(), [&](int k) {
        const Patch& p = *all[(size_t)k].first;
        if (p.bank && !all[(size_t)k].second) return;
        std::vector<float> l((size_t)n, 0.f), r((size_t)n, 0.f);
        Voice v;
        Note x;
        x.key = (float)std::clamp(std::string_view(p.fam) == "bass" ? 38 : (p.lo + p.hi) / 2, p.lo, p.hi), x.vel = .8f, x.gate = rate;
        v.start(x, p, all[(size_t)k].second, 1, 0, (float)rate, 77);
        for (int q = 0; q < n; q += kBlock) v.render(&l[(size_t)q], &r[(size_t)q], kBlock, q < at ? 1.f : .9f);
        CHECK(bend(l, at) < -45, "%s lupne, když kapela uprostřed tónu ztmavne (%.0f dB pod tónem)", p.id, bend(l, at));
    });
    const auto setting = [](int which) {
        Biquad f;
        if (which < 2) f.shelf(rate, 110, which ? -4.f : 5.f, false);
        else if (which < 4) f.shelf(rate, which == 2 ? 5200.f : 3100.f, which == 2 ? -6.f : 3.f, true);
        else if (which < 6) f.highpass(rate, which == 4 ? 90.f : 10.f, .65f);
        else f.peak(rate, 700, which == 6 ? 4.f : 0.f, .8f);
        return f;
    };
    for (int from = 0; from < 8; ++from) for (int to = from & ~1; to < (from & ~1) + 2; ++to) {
        std::vector<float> l((size_t)n), r, still;
        for (int i = 0; i < n; ++i) l[(size_t)i] = .5f * std::sin(2 * kPi * std::fmod(131.f / rate * (float)i, 1.f));
        r = still = l;
        auto right = r;
        Biquad f = setting(from), whole = f;
        for (int q = 0; q < n; q += kBlock) {
            if (q == at) { const Biquad was = f; f = setting(to); f.takeOver(was); }
            f.run(&l[(size_t)q], &r[(size_t)q], kBlock);
            whole.run(&still[(size_t)q], &right[(size_t)q], kBlock);
        }
        CHECK(bend(l, at) < -38, "mixpult lupne, když se pod tónem přenastaví z %d na %d (%.0f dB pod tónem)", from, to, bend(l, at));
        if (from == to) CHECK(l == still, "stejné nastavení mixpultu mění zvuk (%d)", from);
    }
}

// Finished songs, among them the ones with the strongest bass and the largest drops.
static void testCleanSongs() {
    const std::pair<const char*, uint64_t> songs[] = {{"garage", 911}, {"hardstyle", 911}, {"piano", 911}, {"pop", 24}, {"techno", 5}, {"deathmetal", 7}, {"reggae", 3}, {"ambient", 2}};
    spread((int)std::size(songs), [&](int k) {
        constexpr int rate = 48000, seconds = 75;
        Engine e(reader(), rate, songs[k].second, 1);
        e.set(mixOf({{songs[k].first, 1}}));
        std::vector<float> x((size_t)(rate * 2 * seconds));
        e.render(x.data(), rate * seconds);
        const float top = trueTop(x, 2);
        CHECK(top < .93f, "%s: špička mezi vzorky %.3f", songs[k].first, top);
        // Deep bass comes from the middle, and nothing below hearing leaves the desk. A piano has hardly any, that is no matter.
        std::vector<float> middle(x.size() / 2), side(x.size() / 2);
        for (size_t i = 0; i < middle.size(); ++i) middle[i] = .5f * (x[2 * i] + x[2 * i + 1]), side[i] = .5f * (x[2 * i] - x[2 * i + 1]);
        double deep[2]{}, below = 0, all = 0;
        for (int c = 0; c < 2; ++c) {
            auto& y = c ? side : middle;
            Biquad a, b, low;
            a.lowpass(rate, 55, .54f), b.lowpass(rate, 55, 1.31f), low.lowpass(rate, 10, .7f);
            auto z = y;
            a.run(z.data(), (int)z.size(), 0), b.run(z.data(), (int)z.size(), 0);
            for (float v : z) deep[c] += v * v;
            z = y;
            low.run(z.data(), (int)z.size(), 0);
            for (float v : z) below += v * v;
            for (float v : y) all += v * v;
        }
        CHECK(deep[1] < std::max(deep[0] * .02, all * 1.5e-4), "%s: hluboké basy nejsou uprostřed (%.1f dB)", songs[k].first, 10 * std::log10(deep[1] / (deep[0] + 1e-12)));
        CHECK(below < all * 2e-3, "%s: pod hranicí slyšitelnosti zní %.1f dB", songs[k].first, 10 * std::log10(below / all));
        // Three seconds are never much louder than the whole song.
        const double whole = listen(x, rate).lufs;
        double most = -99;
        for (int s = 0; s + 3 <= seconds; ++s) most = std::max(most, listen(std::vector<float>(x.begin() + 2 * rate * s, x.begin() + 2 * rate * (s + 3)), rate).lufs);
        CHECK(most < whole + 5.5, "%s: nejhlasitější místo je o %.1f dB nad celkem", songs[k].first, most - whole);
        std::lock_guard l(gPrint);
        printf("  %-10s špička %.3f, hlasitost %.1f, nejhlasitější místo %.1f\n", songs[k].first, top, whole, most);
    });
}

// A bass that plays high gets a clean octave under it. What is deep already stays as it is.
static void testFoundation() {
    constexpr int rate = 48000, n = 2 * rate;
    for (const char* id : {"bass_log", "bass_moog", "bass_808"}) {
        const Patch& p = patches()[(size_t)patchIndex(id)];
        auto play = [&](float key, float under) {
            std::vector<float> l((size_t)n, 0.f), r((size_t)n, 0.f);
            Voice v;
            Note x;
            x.channel = 2 * CBass, x.key = key, x.vel = .8f, x.gate = rate, x.under = under;
            v.start(x, p, nullptr, 1, 0, (float)rate, 5);
            for (int q = 0; q < n; q += kBlock) v.render(&l[(size_t)q], &r[(size_t)q], kBlock, 1);
            return l;
        };
        const double hz = 440 * std::exp2((41 - 69) / 12.);
        const auto plain = play(41, 0), deep = play(41, .8f);
        CHECK(toneAt(plain, hz / 2, rate) < toneAt(plain, hz, rate) - 30, "%s má oktávu pod sebou i sama", id);
        CHECK(std::fabs(toneAt(deep, hz / 2, rate) - toneAt(deep, hz, rate)) < 7, "%s: oktáva pod basou je o %.1f dB vedle", id, toneAt(deep, hz / 2, rate) - toneAt(deep, hz, rate));
        CHECK(std::fabs(toneAt(deep, hz, rate) - toneAt(plain, hz, rate)) < .3, "%s: s oktávou pod sebou zní jinak", id);
        for (const double off : {.75, 1.25, 1.5}) CHECK(toneAt(deep, hz * off, rate) < toneAt(deep, hz, rate) - 36, "%s: pod basou bručí %.0f Hz", id, hz * off);
        CHECK(play(28, .8f) == play(28, 0), "%s: hluboký tón dostal ještě hlubší", id);
    }
    for (auto& s : styles()) CHECK(s.drop >= -6 && s.drop <= 3 && s.under >= 0 && s.under <= 1, "%s: kopák %.1f, oktáva pod basou %.2f", s.id.c_str(), s.drop, s.under);
}

// In a mix the desk has one tone for all. Whoever plays gets the difference, and is heard with the tone of his own genre.
static void testOwnTone() {
    constexpr float rate = 48000;
    auto heard = [](const std::vector<Biquad>& filters, double hz) {
        double db = 0;
        for (auto& f : filters) {
            const std::complex<double> z = std::polar(1., -2 * kPi * hz / rate);
            db += 20 * std::log10(std::abs(((double)f.b0 + (double)f.b1 * z + (double)f.b2 * z * z) / (1. + (double)f.a1 * z + (double)f.a2 * z * z)));
        }
        return db;
    };
    Rng r(11);
    double worst = 0;
    for (int i = 0; i < 200; ++i) {
        std::vector<Biquad> home, mixed;
        for (int k = 0; k < 5; ++k) {
            const float own = r.range(-6, 6), desk = r.range(-6, 6);
            Biquad a, b, c;
            shadeWith(a, k, rate, own), shadeWith(b, k, rate, desk), shadeWith(c, k, rate, own - desk);
            home.push_back(a), mixed.push_back(b), mixed.push_back(c);
        }
        for (const double hz : {30., 60., 120., 250., 700., 1600., 3000., 6000., 12000.}) worst = std::max(worst, std::fabs(heard(home, hz) - heard(mixed, hz)));
    }
    CHECK(worst < 2.5, "hráč má v mixu jinou barvu zvuku než doma, až o %.1f dB", worst);
    Composer alone(3), both(3);
    alone.set(mixOf({{"reggae", 1}})), both.set(mixOf({{"reggae", .5f}, {"tropicalhouse", .5f}}));
    const BarOut one = alone.next(), two = both.next();
    CHECK(one.mix.bands == 0 && two.mix.bands == 2, "sám hraje %d žánrů a v mixu %d", one.mix.bands, two.mix.bands);
    CHECK(two.mix.own[0].db[0] - two.mix.own[1].db[0] != 0, "oba žánry v mixu mají stejnou barvu zvuku");
}

static void testClean() {
    testLimiter();
    testOwnTone();
    testFoundation();
    testWarmth();
    testSilk();
    testSoftStarts();
    testSoundingTones();
    testCleanSongs();
}
