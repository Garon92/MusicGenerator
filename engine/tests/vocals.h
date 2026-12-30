// People who rap and sing (vocals.cpp): who performs, which words come when, and what the band does meanwhile.
#include "singers.h"

static std::vector<BarOut> songOf(const Settings& s, uint64_t seed, const std::function<void(Composer&, int)>& before = {}, int generation = CurrentGeneration) {
    Composer c(seed);
    c.set(s);
    c.replay(seed, -1, SkippedIntro, 0, generation);
    std::vector<BarOut> bars;
    do {
        if (before) before(c, (int)bars.size());
        bars.push_back(c.next());
    } while (bars.back().info.pieceBar + 1 < bars.back().info.pieceBars);
    return bars;
}
static bool spoken(const BarOut& o) { return std::any_of(o.notes.begin(), o.notes.end(), [&](auto& n) { return n.ch / 2 == CVoice && n.beat < o.beats - 2; }); }

static void people() {
    std::set<std::string_view> ids;
    for (auto& s : singers()) {
        CHECK(ids.insert(s.id).second && s.bpm > 60 && s.bpm < 180 && std::fabs(s.level) < 9, "%s: špatný popis", s.id);
        auto bank = decodeBank(s.bank, readAll(gBank + "/" + s.bank + ".mgi"));
        CHECK(bank && bank->sr > 0, "%s nemá nahrávku", s.id);
        int verses = 0;
        double from = -1;
        for (size_t i = 0; i < s.blocks.size(); ++i) {
            const Block& b = s.blocks[i];
            verses += b.use == 'v';
            const float beats = 4.f * b.bars;
            CHECK(strlen(b.words) == (size_t)b.bars * 16 && b.in > -4 && b.in < 4 && b.out > beats * .7f && b.out < beats + 2, "%s, blok %zu: slova mimo takty", s.id, i);
            CHECK(b.mid == 0 || (b.mid > beats * .35f && b.mid < beats * .65f), "%s, blok %zu: nádech není uprostřed", s.id, i);
            CHECK(std::fabs(std::log2(b.beat * s.bpm / 60 / 32000.f)) < .06f || std::fabs(std::log2(b.beat * s.bpm / 60 / 48000.f)) < .06f || std::fabs(std::log2(b.beat * s.bpm / 60 / (float)(bank ? bank->sr : 32000))) < .06f, "%s, blok %zu: jiné tempo než rapper", s.id, i);
            CHECK((double)b.start > from, "%s, blok %zu: bloky nejdou po sobě", s.id, i);
            from = (double)b.start;
        }
        CHECK(verses > 0, "%s nemá žádnou sloku", s.id);
        std::string_view rest = s.genres;
        while (!rest.empty()) {
            const auto end = std::min(rest.find(' '), rest.size());
            CHECK(rest.substr(0, end) == "-" || styleIndex(std::string(rest.substr(0, end))) >= 0, "%s: neznámý žánr", s.id);
            rest.remove_prefix(std::min(end + 1, rest.size()));
        }
    }
    for (auto& st : styles()) if (st.family == "hiphop" && st.id != "phonk" && st.id != "lofi" && st.id != "triphop" && st.id != "instrumentalhiphop")
        CHECK(std::any_of(singers().begin(), singers().end(), [&](auto& s) { return s.knows(st.id); }), "%s nemá rappera", st.id.c_str());
}

// Everything that must hold in any song with words in it.
static void words(const Settings& s, const std::string& name, uint64_t seed, int& bars, int& rapped) {
    const auto song = songOf(s, seed);
    const auto banks = Composer::banks(s, seed, CurrentGeneration);
    std::map<std::pair<int, int>, int> said;                   // of whom and what: the bar after the last time
    int before = -1, block = -1;                               // what was said in the last bar
    float reached = 0;
    for (size_t i = 0; i < song.size(); ++i) {
        const BarOut& o = song[i];
        for (auto& x : o.sets) if (x.ch / 2 == CVoice) CHECK(std::find(banks.begin(), banks.end(), x.bank) != banks.end(), "%s %d: o hlas %s si nikdo předem neřekl", name.c_str(), (int)seed, x.bank.c_str());
        const NoteOut* now = nullptr;
        for (auto& n : o.notes) if (n.ch / 2 == CVoice) {
            const Singer& who = singers()[(size_t)n.singer];
            const Block* b = who.block((int)n.key);
            CHECK(b, "%s %d: neznámý blok", name.c_str(), (int)seed);
            if (!b) continue;
            const bool pickup = n.beat + .02f >= o.beats + b->in / n.stride - .2f || (b->mid > 0 && n.beat > 1 && n.beat + n.dur > o.beats && n.from > b->mid - .2f && n.from < 2.f * b->bars);
            if (!pickup || n.beat < .01f) {
                CHECK(!now, "%s %d takt %zu: mluví dva naráz", name.c_str(), (int)seed, i);
                now = &n;
            }
            // Nobody plays a tune over the words.
            for (int k = (int)std::ceil(n.from * 4 - .01f); (float)k < (n.from + n.dur * n.stride) * 4 - .5f; ++k) {
                if (syllableAt(*b, k).strength <= 0) continue;
                const float at = n.beat + ((float)k / 4 - n.from) / n.stride, len = .25f / n.stride;
                if (at < 0 || at >= o.beats) continue;
                for (auto& t : o.notes) if ((t.ch / 2 == CLead || t.ch / 2 == CCounter) && !n.guest == !t.guest && t.beat < at + len - .06f && t.beat + t.dur > at + .06f && t.vel > 0)
                    CHECK(false, "%s %d takt %zu doba %.2f: melodie přes slova", name.c_str(), (int)seed, i, at);
            }
        }
        const bool same = now && before == now->singer && block == (int)now->key;
        if (now) {
            const Block& b = *singers()[(size_t)now->singer].block((int)now->key);
            const float half = 2.f * (float)b.bars;
            if (!same || std::fabs(now->from - reached) > .3f) {                     // the beginning of something
                const bool whole = now->from < std::max(b.in, 0.f) + .1f, second = b.mid > 0 && now->from > b.mid - .3f && now->from < half + std::max(0.f, b.mid - half) + .3f;
                CHECK(whole || second, "%s %d takt %zu: začíná uprostřed (doba %.2f z %.2f)", name.c_str(), (int)seed, i, now->from, b.in);
                auto [it, first] = said.try_emplace({now->singer, (int)now->key}, -100);
                if (b.use == 'v') CHECK((int)i - it->second >= 16 || second, "%s %d takt %zu: stejná sloka po %d taktech", name.c_str(), (int)seed, i, (int)i - it->second);
            }
            said[{now->singer, (int)now->key}] = (int)i + 1;
            reached = now->from + (o.beats - now->beat) * now->stride;
            before = now->singer, block = (int)now->key;
            ++rapped;
        } else before = block = -1;
        ++bars;
    }
}

static void theSwitch() {
    // The same song with the voice and without it, and from any bar on.
    std::vector<std::pair<std::string, Settings>> cases = {{"rap", mixOf({{"rap", 1}})}, {"poprap", mixOf({{"poprap", 1}})}, {"jazz+rap", mixOf({{"jazz", .55f}, {"rap", .45f}})}, {"reggae+hiphop", mixOf({{"reggae", .4f}, {"hiphop", .6f}})}};
    for (auto& [name, s] : cases) for (uint64_t seed = 1; seed <= 6; ++seed) {
        const auto with = songOf(s, seed), without = songOf(s, seed, [](Composer& c, int) { c.sings = false; });
        const int middle = (int)with.size() / 2, later = middle + 12;
        const auto turned = songOf(s, seed, [&](Composer& c, int bar) { c.sings = bar < middle || bar >= later; });
        CHECK(with.size() == without.size() && with.size() == turned.size(), "%s %d: s vypnutým hlasem jiná délka", name.c_str(), (int)seed);
        int heard = 0, back = 0;
        for (size_t i = 0; i < std::min({with.size(), without.size(), turned.size()}); ++i) {
            const BarOut &a = with[i], &b = without[i], &c = turned[i];
            CHECK(!spoken(b) && std::none_of(b.notes.begin(), b.notes.end(), [](auto& n) { return n.ch / 2 == CVoice; }), "%s %d takt %zu: vypnutý hlas mluví", name.c_str(), (int)seed, i);
            CHECK(a.info.voiced && b.info.voiced, "%s %d: vypínač by zmizel", name.c_str(), (int)seed);
            CHECK(a.bpm == b.bpm && a.info.chord == b.info.chord && a.info.section == b.info.section && (a.info.way == 'g') == (b.info.way == 'g'), "%s %d takt %zu: bez hlasu jiná skladba", name.c_str(), (int)seed, i);
            // The rest of the band plays the same, only the tune fills the room that the words leave. A guest listens and answers what he hears.
            auto band = [](const BarOut& o) { std::vector<std::tuple<int, float, float>> l; for (auto& n : o.notes) if (n.ch / 2 != CVoice && n.ch / 2 != CLead && n.ch / 2 != CCounter) l.push_back({n.ch / 2, n.beat, n.key}); std::sort(l.begin(), l.end()); return l; };
            if (a.info.guest < 0) CHECK(band(a) == band(b), "%s %d takt %zu: kapela hraje bez hlasu něco jiného", name.c_str(), (int)seed, i);
            const auto voices = std::count_if(c.notes.begin(), c.notes.end(), [](auto& n) { return n.ch / 2 == CVoice; });
            if ((int)i >= middle && (int)i < later) CHECK(!voices, "%s %d takt %zu: po vypnutí mluví dál", name.c_str(), (int)seed, i);
            heard += spoken(a), back += (int)i >= later && spoken(c);
        }
        CHECK(heard > 0, "%s %d: nikdo se neozval", name.c_str(), (int)seed);
        if (name == "rap") CHECK(back > 0, "%s %d: po zapnutí se hlas nevrátil", name.c_str(), (int)seed);
    }
}

static void testVocals() {
    people();
    // Every genre that has somebody of its own, and the ways in which a rapper can visit others.
    std::vector<std::pair<std::string, Settings>> cases;
    for (auto& st : styles()) if (std::any_of(singers().begin(), singers().end(), [&](auto& s) { return s.knows(st.id); })) cases.push_back({st.id, mixOf({{st.id.c_str(), 1}})});
    const size_t alone = cases.size();
    for (auto [a, b] : {std::pair{"jazz", "rap"}, {"soul", "hiphop"}, {"reggae", "hiphop"}, {"rock", "rap"}, {"metal", "rap"}, {"funk", "poprap"}, {"classical", "hiphop"}, {"disco", "poprap"}, {"dnb", "grime"}, {"film", "trap"}})
        cases.push_back({std::string(a) + "+" + b, mixOf({{a, .55f}, {b, .45f}})});
    std::vector<std::pair<int, int>> counts(cases.size());
    spread((int)cases.size(), [&](int i) { for (uint64_t seed = 1; seed <= 12; ++seed) words(cases[(size_t)i].second, cases[(size_t)i].first, seed, counts[(size_t)i].first, counts[(size_t)i].second); });
    for (size_t i = 0; i < cases.size(); ++i) {
        const float part = (float)counts[i].second / (float)std::max(1, counts[i].first);
        printf("  %-16s slova ve %.0f %% taktů\n", cases[i].first.c_str(), 100 * part);
        CHECK(part > (i < alone ? .3f : .1f), "%s: slova jen ve %.0f %% taktů", cases[i].first.c_str(), 100 * part);
    }
    theSwitch();

    // Songs saved before there were any voices stay as they were, and a voice that has not been loaded yet does not leave a hole.
    for (auto id : {"hiphop", "drill"}) for (int generation : {ShareGeneration, GuestGeneration, SceneGeneration, 1})
        for (auto& o : songOf(mixOf({{id, 1}}), 7, {}, generation)) CHECK(!o.info.voiced && std::none_of(o.notes.begin(), o.notes.end(), [](auto& n) { return n.ch / 2 == CVoice; }), "%s: uložená skladba dostala hlas", id);
    {
        const auto late = songOf(mixOf({{"rap", 1}}), 3, [](Composer& c, int) { c.ready = [](const std::string& bank) { return !bank.starts_with("vox_"); }; });
        const auto silent = songOf(mixOf({{"rap", 1}}), 3, [](Composer& c, int) { c.sings = false; });
        CHECK(late.size() == silent.size(), "chybějící hlas změnil skladbu");
        for (size_t i = 0; i < std::min(late.size(), silent.size()); ++i) CHECK(sameBar(late[i], silent[i]) || late[i].notes.size() == silent[i].notes.size(), "takt %zu: místo chybějícího hlasu je díra", i);
    }

    // It is heard in the sound, and the switch takes it away with the next bar.
    auto loudness = [](Engine& e, double seconds) {
        std::vector<float> x((size_t)(seconds * e.rate()) * 2);
        e.render(x.data(), (int)(seconds * e.rate()));
        double sum = 0;
        for (float v : x) sum += v * v;
        return std::sqrt(sum / (double)x.size());
    };
    for (auto id : {"rap", "gangsterrap"}) {
        Engine on(reader(), 44100, 11, 3), off(reader(), 44100, 11, 3);
        for (Engine* e : {&on, &off}) e->set(mixOf({{id, 1}})), e->solo(1u << CVoice);
        off.sing(false);
        const double voice = loudness(on, 45), nobody = loudness(off, 45);
        CHECK(voice > .01 && nobody < 1e-5, "%s: hlas %.4f, vypnutý %.4f", id, voice, nobody);
        on.sing(false);
        loudness(on, 8);
        CHECK(loudness(on, 12) < 1e-3, "%s: hlas po vypnutí neutichl", id);
    }
}
