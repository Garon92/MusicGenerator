// Check the recorded PCM of a single generated hit, before the master
// limiter can conceal an overload or a missing decay.
static void testClubKits() {
    for (const char* name : {"syn:909:52", "syn:trap:353"}) {
        auto b = renderKit(name);
        CHECK(b, "chybí sada %s", name);
        if (!b) continue;
        for (int key : {38, 39}) {
            std::set<std::vector<int16_t>> starts;
            for (int i = 0; i < 4; ++i) {
                auto z = b->find(key, 90, i);
                CHECK(z && z->len > 1024 && z == b->find(key, 90, i+4), "%s úhoz %d, cyklus", name, key);
                if (z && z->len > 1024) starts.emplace(b->pcm.begin()+z->start, b->pcm.begin()+z->start+1024);
            }
            CHECK(starts.size() == 4, "%s úhoz %d zní stereotypně", name, key);
        }
    }
    for (const char* id : {"warehouse", "breaks"}) {
        std::string prefix = std::string("syn:") + id + ":";
        auto b = renderKit(prefix + "52");
        auto again = renderKit(prefix + "52");
        auto other = renderKit(prefix + "513");
        CHECK(b && again && other, "%s nelze sestavit", id);
        if (!b || !again || !other) continue;
        CHECK(b->pcm == again->pcm && b->pcm != other->pcm, "%s nereaguje správně na zrno", id);
        CHECK(b->channels == 1 && b->sr > 0, "chybný formát sady %s", id);
        for (auto& z : b->zones) {
            CHECK(z.len && z.start + z.len <= b->pcm.size(), "%s chybný rozsah úhozu %d", id, z.keyLo);
            if (!z.len || z.start + z.len > b->pcm.size()) continue;
            float peak = 0;
            for (size_t i = z.start; i < z.start + z.len; ++i)
                peak = std::max(peak, std::fabs(b->pcm[i] * z.gain / 32768.f));
            CHECK(peak > 0.05f && peak < 1.f, "%s tón %d, špička %.2f", id, z.keyLo, peak);
            CHECK(b->find(z.keyLo, z.velHi, z.rr + z.rrN) == &z, "%s chybné střídání úhozů %d", id, z.keyLo);
        }
        auto rms = [&](int key, int fromMs, int toMs) {
            auto z = b->find(key, 115, 0);
            if (!z) return 0.;
            int start = b->sr * fromMs / 1000, end = b->sr * toMs / 1000;
            double sum = 0;
            for (int i = start; i < end && i < (int)z->len; i++) {
                double x = b->pcm[z->start + i] * z->gain / 32768.;
                sum += x * x;
            }
            return std::sqrt(sum / (end - start));
        };
        CHECK(rms(36, 0, 40) > 0.23 && rms(38, 0, 40) > 0.2 && rms(39, 0, 40) > 0.1,
              "%s slabý nástup kopáku, virblu nebo tlesknutí", id);
        CHECK(rms(42, 0, 15) > 0.05 && rms(46, 60, 100) > 2 * rms(42, 60, 100),
              "%s otevřený a zavřený hi-hat", id);
        if (std::string_view(id) == "warehouse") {
            double tail = rms(36, 220, 310);
            CHECK(tail > 1.3 * rms(36, 150, 185) && rms(36, 395, 430) < 0.25 * tail,
                  "techno bez návratu basové ozvěny nebo bez místa pro další kopák");
        } else {
            auto ghost = b->find(38, 45, 0), hit = b->find(38, 115, 0);
            CHECK(ghost && hit && ghost->start != hit->start, "DnB příraz nemá vlastní úhoz");
            CHECK(rms(36, 160, 200) < 0.03, "DnB kopák nenechává místo base");
        }
    }
}
