static void testFactory() {
    auto b = renderKit("syn:factory:7"), repeat = renderKit("syn:factory:7"), other = renderKit("syn:factory:13");
    CHECK(b && repeat && other, "nelze sestavit tovární sadu");
    if (!b || !repeat || !other) return;
    CHECK(b->pcm == repeat->pcm && b->pcm != other->pcm, "tovární sada nereaguje na zrno");
    CHECK(b->channels == 1 && b->sr > 0, "chybný formát tovární sady");
    for (const auto& z : b->zones) {
        CHECK(z.len && z.start + z.len <= b->pcm.size() && z.rrN, "vadná zóna úderu %d", z.keyLo);
        if (!z.len || z.start + z.len > b->pcm.size() || !z.rrN) return;
        CHECK(b->find(z.keyLo, 100, z.rr + z.rrN) == &z, "střídání zvuků %d", z.keyLo);
        float peak = 0;
        for (size_t i = z.start; i < z.start + z.len; ++i)
            peak = std::max(peak, std::fabs(z.gain * b->pcm[i] / 32768.f));
        CHECK(peak > 0.05f && peak < 0.9f && !b->pcm[z.start + z.len - 1],
              "přebuzena nebo uříznuta tovární perkuse %d, špička %.2f", z.keyLo, peak);
    }
    // Measure dry energy in the body and tail. The first difference
    // separates the high metallic ringing from a low barrel resonance.
    auto rms = [&](int key, int from, int to, bool difference = false) {
        auto z = b->find(key, 100, 0);
        if (!z) return 0.;
        int begin = b->sr * from / 1000, end = b->sr * to / 1000;
        double sum = 0;
        for (int i = begin; i < end && i < (int)z->len; ++i) {
            double x = b->pcm[z->start + i];
            if (difference && i) x -= b->pcm[z->start + i - 1];
            sum += x * x;
        }
        return std::sqrt(sum / (end - begin)) * z->gain / 32768;
    };
    CHECK(rms(36, 0, 40) > 0.26 && rms(36, 65, 110) > 0.2 && rms(36, 160, 220) < 0.03,
          "kopák ztratil tlak nebo překrývá následující úder");
    CHECK(rms(38, 0, 40) > 0.26 && rms(38, 80, 120) > 0.09, "chybí tělo virblu");
    CHECK(rms(44, 0, 20) > 0.04 && rms(42, 0, 20) > 0.05 && rms(46, 80, 120) > 3 * rms(42, 80, 120),
          "otevřený, zavřený a sešlápnutý hi-hat");
    for (int key : {37, 38, 39, 41, 45, 50}) {
        auto a = b->find(key, 100, 0), c = b->find(key, 100, 1);
        CHECK(a && c && a->len == c->len &&
              !std::equal(b->pcm.begin() + a->start, b->pcm.begin() + a->start + a->len, b->pcm.begin() + c->start),
              "chybějí odlišné údery nástroje %d", key);
        CHECK(rms(key, 0, 40) > 0.1 && rms(key, 65, 120) > 0.02, "slabý náběh nebo dozvuk nástroje %d", key);
    }
    CHECK(rms(39, 140, 180) > 2 * rms(37, 140, 180), "plech nedoznívá déle než kovadlina");
    auto edge = [&](int key) { return rms(key, 80, 160, true) / std::max(1e-6, rms(key, 80, 160)); };
    CHECK(edge(50) > 1.5 * edge(41) && edge(37) > edge(45), "nerozeznatelná barva kovových úderů");
}
