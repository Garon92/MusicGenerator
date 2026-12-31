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
    std::map<std::string_view, int> until;                     // whoever has learnt something new has several entries, one after another
    for (auto& s : singers()) {
        CHECK(s.since > until[s.id] && s.until >= s.since && s.since <= CurrentGeneration && s.key < 12, "%s: vystupuje dvakrát najednou", s.id);
        until[s.id] = s.until;
        CHECK(s.bpm > 60 && s.bpm < 200 && std::fabs(s.level) < 9, "%s: špatný popis", s.id);
        auto bank = decodeBank(s.bank, readAll(gBank + "/" + s.bank + ".mgi"));
        CHECK(bank && bank->sr > 0, "%s nemá nahrávku", s.id);
        int verses = 0;
        double from = -1;
        for (size_t i = 0; i < s.blocks.size(); ++i) {
            const Block& b = s.blocks[i];
            verses += b.use == 'v';
            const float beats = 4.f * b.bars;
            CHECK(strlen(b.words) == (size_t)b.bars * 16 && b.in > -4 && b.in < 4 && b.out > beats * .52f && b.out < beats + 2.6f, "%s, blok %zu: slova mimo takty", s.id, i);
            CHECK(!s.sings() == !*b.chords && (!*b.chords || (strlen(b.chords) == (size_t)b.bars * 4 && strlen(b.tune) == strlen(b.words))), "%s, blok %zu: chybí akordy nebo melodie", s.id, i);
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
        CHECK(std::any_of(singers().begin(), singers().end(), [&](auto& s) { return s.performs(st.id, CurrentGeneration); }), "%s nemá rappera", st.id.c_str());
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
                for (auto& t : o.notes) if ((t.ch / 2 == CLead || t.ch / 2 == CCounter) && t.beat < at + len - .06f && t.beat + t.dur > at + .06f && t.vel > 0)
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

// How many songs a genre has at the tempo it plays, how many rappers, and how many of its pieces should be sung.
struct Repertoire { int songs = 0, rappers = 0; float sung = 1; };
static Repertoire repertoireOf(const std::string& genre) {
    Repertoire r;
    const Style& band = scenes()[(size_t)styleIndex(genre)];
    for (auto& s : singers()) if (s.performs(genre, CurrentGeneration)) (s.sings() ? r.songs : r.rappers) += !s.sings() || (s.bpm > band.bpmLo * .96f && s.bpm < band.bpmHi * 1.04f);
    if (!r.rappers) r.sung = (float)r.songs / (float)(r.songs + std::max(1, 4 - r.songs));
    return r;
}

// A song brings its key, its chords and its tempo with it, and the band follows, its own band as well as one that a singer
// visits. Whoever has just chosen the genre hears a singer, and between the songs the band sometimes plays on its own: the
// fewer songs a genre has, the more.
static void songs() {
    std::vector<std::pair<std::string, Settings>> bands;
    for (auto& st : styles()) if (std::any_of(singers().begin(), singers().end(), [&](auto& s) { return s.sings() && s.performs(st.id, CurrentGeneration); })) bands.push_back({st.id, mixOf({{st.id.c_str(), 1}})});
    CHECK(!bands.empty(), "nikdo nezpívá");
    const size_t alone = bands.size();
    for (const char* guest : {"jazz", "opera", "swing", "rock", "grime"}) bands.push_back({std::string("pop+") + guest, mixOf({{"pop", .65f}, {guest, .35f}})});
    for (const char* host : {"house", "techno", "disco", "synthwave", "jazz", "trap"}) bands.push_back({std::string(host) + "+pop", mixOf({{host, .6f}, {"pop", .4f}})});
    std::atomic<int> visits = 0;
    spread((int)bands.size(), [&](int g) {
        const auto& [name, s_] = bands[(size_t)g];
        const bool mixed = (size_t)g >= alone;
        int sung = 0, all = 0, again = 0;
        const auto [songs, rappers, right] = repertoireOf(mixed ? "pop" : name);
        CHECK(songs, "%s: písnička v tempu, které tenhle žánr nehraje", name.c_str());
        for (uint64_t root = 1; root <= 6; ++root) {
            Composer c(root);
            c.set(s_);
            int before = -1;
            for (int piece = 0; piece < 7; ++piece) {
                int who = -1, leader = -1, tunes = 0, bars = 0;
                bool voiced = false;
                for (bool more = true; more;) {
                    const BarOut o = c.next();
                    more = o.info.pieceBar + 1 < o.info.pieceBars, ++bars, leader = o.info.leader, voiced |= o.info.voiced;
                    tunes += std::any_of(o.notes.begin(), o.notes.end(), [](auto& n) { return n.ch / 2 == CLead; });
                    for (auto& n : o.notes) if (n.ch / 2 == CVoice && n.from >= 0) {      // a pickup still belongs to the bar before
                        const Singer& s = singers()[(size_t)n.singer];
                        const Block& b = *s.block((int)n.key);
                        if (!s.sings() && (mixed || rappers)) continue;     // a rapper has tests of his own
                        CHECK(who < 0 || who == n.singer, "%s %d: dva zpěváci v jedné skladbě", name.c_str(), (int)root);
                        who = n.singer;
                        if (!s.sings()) continue;
                        const int home = mod(s.key + (int)n.shift, 12);
                        const float bar = std::floor((n.from + .01f) / 4 / n.stride) * 4 * n.stride;      // of the song, in its own beats
                        const int off = mod(o.info.home - home, 12);          // major and its relative minor are the same notes
                        CHECK(o.info.metre == 4 && (!off || (mixed && off == (s.minor ? 3 : 9))) && std::fabs(n.shift) <= 2, "%s %d takt %d: kapela hraje v jiné tónině", name.c_str(), (int)root, o.info.pieceBar);
                        CHECK(o.info.section == 'e' || std::fabs(std::log2(o.bpm * n.stride / s.bpm)) < (n.guest ? .17 : .09) + .1 * scenes()[(size_t)leader].rubato, "%s %d takt %d: tempo %.0f místo %.0f", name.c_str(), (int)root, o.info.pieceBar, o.bpm * n.stride, s.bpm);
                        const auto want = chordsUnder(b, bar, n.stride, home);
                        const auto& have = o.info.harmony->changes;
                        for (auto& [beat, chord] : want) {
                            const ChordChange* now = &have.front();
                            for (auto& x : have) if (x.phase <= beat / 4 + .01f) now = &x;
                            CHECK(now->root == chord.root, "%s %d takt %d doba %.0f: kapela hraje jiný akord, než na jaký se zpívá", name.c_str(), (int)root, o.info.pieceBar, beat);
                        }
                        CHECK(b.use != 'h' || n.guest || std::strchr("bdopi", o.info.section), "%s %d takt %d: refrén v části %c", name.c_str(), (int)root, o.info.pieceBar, o.info.section);
                    }
                }
                if (mixed && styles()[(size_t)leader].id != "pop") { visits += who >= 0; continue; }
                CHECK(piece || who >= 0 || (mixed && voiced) || (!mixed && !rappers && !Composer(1).opensWithSong(styleIndex(name))), "%s %d: po výběru žánru nikdo nezpívá", name.c_str(), (int)root);
                CHECK(who >= 0 || mixed || tunes * 5 > bars || name == "techhouse", "%s %d: skladba bez zpěvu nemá melodii", name.c_str(), (int)root);
                sung += who >= 0, ++all, again += who >= 0 && who == before;
                before = who;
            }
        }
        printf("  %-14s zpívá se v %d skladbách ze %d, stejná písnička dvakrát po sobě %d\n", name.c_str(), sung, all, again);
        // In a mix the tempo of every piece is another one, and with it the songs that fit.
        if (!rappers) CHECK((float)sung > (mixed ? .6f : .7f) * right * (float)all && again <= (mixed ? 2 : 0), "%s: zpěv %d z %d, dvakrát po sobě %d", name.c_str(), sung, all, again);
    });
    printf("  zpěvák hostoval u jiné kapely %dkrát\n", (int)visits);
    CHECK(visits > 8, "zpěvák nikam nechodí na návštěvu: %d", (int)visits);
}

// Somebody raps over a band that knows nothing about it, and the band goes on playing. When it has a singer, too, he takes
// the choruses.
static void rapOver() {
    std::vector<std::array<std::string, 2>> cases;
    for (auto band : {"metal", "deathmetal", "techno", "jazz", "reggae", "rock", "classical", "folk", "house", "salsa", "bossa", "dnb"}) for (auto rap : {"rap", "hiphop", "trap"}) cases.push_back({band, rap});
    std::atomic<int> rapped{0}, bars{0}, played{0}, songs{0}, hushed{0};
    spread((int)cases.size(), [&](int i) {
        const auto& [band, rap] = cases[(size_t)i];
        for (const float share : {.65f, .5f, .35f}) for (uint64_t seed = 1; seed <= 3; ++seed) {
            const Settings s = mixOf({{band.c_str(), share}, {rap.c_str(), 1 - share}});
            const int theirs = styleIndex(band);
            int words = 0, with = 0, first = -1, any = 0;
            const auto song = songOf(s, seed);
            for (size_t k = 0; k < song.size(); ++k) {
                const BarOut& o = song[k];
                const int number = o.info.leader == theirs ? 0 : 1;
                const bool speaks = std::any_of(o.notes.begin(), o.notes.end(), [](auto& x) { return x.ch / 2 == CVoice && x.singer >= 0 && !singers()[(size_t)x.singer].sings(); });
                any += spoken(o) || speaks;
                if (!speaks) continue;
                if (first < 0) first = (int)k;
                ++words, with += std::any_of(o.notes.begin(), o.notes.end(), [&](auto& x) { return x.ch / 2 != CVoice && x.guest == number; });
            }
            const std::string name = band + " + " + rap;
            CHECK(words * 7 >= (int)song.size() && any * 8 >= (int)song.size() * 3 && first <= 16, "%s %d: rapuje se v %d taktech z %zu, se zpěvem v %d, poprvé v taktu %d", name.c_str(), (int)seed, words, song.size(), any, first);
            ++songs, hushed += words * 5 < (int)song.size() || first > 8;
            CHECK(with * 4 >= words * 3, "%s %d: když se rapuje, hraje %s jen v %d taktech z %d", name.c_str(), (int)seed, band.c_str(), with, words);
            rapped += words, bars += (int)song.size(), played += with;
        }
    });
    printf("  do cizí kapely se rapuje v %d %% taktů, a v %d %% z nich hraje\n", 100 * rapped / bars, 100 * played / rapped);
    CHECK(played * 50 >= rapped * 49, "kapela při rapu přestává hrát: %d taktů z %d", (int)played, (int)rapped);
    CHECK(hushed * 25 <= songs, "rapper se k slovu nedostane v %d skladbách z %d", (int)hushed, (int)songs);
}

static void theSwitch() {
    // The same song with the voice and without it, and from any bar on.
    std::vector<std::pair<std::string, Settings>> cases = {{"rap", mixOf({{"rap", 1}})}, {"poprap", mixOf({{"poprap", 1}})}, {"pop", mixOf({{"pop", 1}})}, {"jazz+rap", mixOf({{"jazz", .55f}, {"rap", .45f}})}, {"reggae+hiphop", mixOf({{"reggae", .4f}, {"hiphop", .6f}})}};
    for (auto& [name, s] : cases) for (uint64_t seed = 1; seed <= 6; ++seed) {
        const auto with = songOf(s, seed), without = songOf(s, seed, [](Composer& c, int) { c.sings = false; });
        if (name == "pop" && !with.front().info.voiced) continue;       // the band has this one for itself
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

// Whoever picks a genre while something else plays gets a piece of its own (Playback.kt, app.js) and hears its performer
// at once, not in the middle of the piece. A rapper who only comes to visit may let the band begin.
static void pickedNow() {
    std::vector<std::array<std::string, 2>> cases;
    for (auto from : {"jazz", "classical", "metal", "dnb", "ambient", "salsa", "techno", "bossa"}) for (auto to : {"rap", "hiphop", "drill"}) cases.push_back({from, to});
    spread((int)cases.size(), [&](int i) {
        const auto& [from, to] = cases[(size_t)i];
        const Settings alone = mixOf({{to.c_str(), 1}}), both = mixOf({{from.c_str(), 1}, {to.c_str(), 1}});
        for (uint64_t seed = 1; seed <= 4; ++seed) for (auto* wish : {&alone, &both}) {
            Composer c(seed);
            c.set(mixOf({{from.c_str(), 1}}));
            for (int k = 0; k < 20; ++k) c.next();
            c.set(*wish);
            c.skip();
            double wait = 0;
            for (bool heard = false; !heard && wait < 60;) {
                const BarOut o = c.next();
                heard = spoken(o);
                for (auto& n : o.notes) if (n.ch / 2 == CVoice) {
                    const float speed = (float)o.bpm * n.stride / singers()[(size_t)n.singer].bpm;
                    CHECK(speed > .82f && speed < 1.22f, "%s>%s %d: mluví %.2fkrát rychleji než v nahrávce", from.c_str(), to.c_str(), (int)seed, speed);
                }
                if (!heard) wait += o.beats * 60 / o.bpm;
            }
            CHECK(wait < (wish == &alone ? 3 : 45), "%s>%s %d: rapper se ozval až po %.0f s", from.c_str(), wish == &alone ? to.c_str() : (to + "+").c_str(), (int)seed, wait);
        }
    });
}

// Whoever goes back to a genre within a few pieces hears something else than what he has just heard there, and after a
// while the song again.
static void chosenAgain() {
    std::vector<int> genres;
    for (int i = 0; i < (int)styles().size(); ++i) if (Composer(1).opensWithSong(i)) genres.push_back(i);
    CHECK(genres.size() > 60, "písničky má jen %zu žánrů", genres.size());
    const Settings other = mixOf({{"techno", 1}});
    spread((int)genres.size(), [&](int g) {
        const std::string& name = styles()[(size_t)genres[(size_t)g]].id;
        const Settings one = mixOf({{name.c_str(), 1}});
        for (uint64_t root = 1; root <= 8; ++root) {
            Composer c(root);
            auto play = [&](const Settings& s) {
                c.set(s);
                c.skip();
                const BarOut o = c.next();
                int who = -1;
                for (auto& bank : Composer::banks(s, o.info.seed, CurrentGeneration)) if (const int i = singerOf(bank); i >= 0 && singers()[(size_t)i].sings()) who = i;
                CHECK((who >= 0) == o.info.voiced, "%s %d: zpěvák se nenačte", name.c_str(), (int)root);
                return who;
            };
            const int first = play(one);
            CHECK(first >= 0, "%s %d: po výběru žánru nikdo nezpívá", name.c_str(), (int)root);
            play(other);
            CHECK(play(one) != first, "%s %d: hned se vrátila stejná písnička", name.c_str(), (int)root);
            for (int k = 0; k < 4; ++k) play(other);
            CHECK(play(one) >= 0, "%s %d: písnička se nevrátila", name.c_str(), (int)root);
        }
    });
}

// Whoever opens the app and picks a genre hears another song of it than the last time, and it is the piece whose
// instruments have been loaded.
static void everyListening() {
    spread((int)styles().size(), [&](int g) {
        const std::string& name = styles()[(size_t)g].id;
        const auto songs = std::count_if(singers().begin(), singers().end(), [&](auto& s) { return s.sings() && s.performs(name, CurrentGeneration); });
        const std::string other = name == "metal" ? "rap" : "metal";
        std::set<int> heard;
        for (uint64_t root = 1; root <= 24; ++root) for (const Settings& s : {mixOf({{name.c_str(), 1}}), mixOf({{name.c_str(), .6f}, {other.c_str(), .4f}})}) {
            Composer c(root);
            c.set(s);
            const uint64_t coming = c.seedOf(0);
            const uint64_t played = c.next().info.seed;
            CHECK(coming == played, "%s %d: začala jiná skladba, než na jakou se chystaly nástroje", name.c_str(), (int)root);
            if (s.styles.size() == 1) for (auto& bank : Composer::banks(s, played, CurrentGeneration)) if (const int i = singerOf(bank); i >= 0) heard.insert(i);
        }
        CHECK(songs < 2 || heard.size() > 1, "%s: každý poslech začíná stejnou písničkou", name.c_str());
    });
}

// Between the lines of a song somebody of the band replies. He keeps to its chords, and a chorus that returns brings the
// same reply again. That nobody plays over the words is checked with everything else (words).
static void replies() {
    std::vector<int> genres;
    for (int i = 0; i < (int)styles().size(); ++i) if (std::any_of(singers().begin(), singers().end(), [&](auto& s) { return s.sings() && s.performs(styles()[(size_t)i].id, CurrentGeneration); })) genres.push_back(i);
    std::atomic<int> talking{0}, firm{0}, fits{0}, returns{0}, same{0}, sung{0}, replied{0};
    spread((int)genres.size(), [&](int g) {
        int songs = 0, with = 0;
        for (uint64_t root = 1; root <= 8; ++root) {
            Composer c(root);
            c.set(mixOf({{styles()[(size_t)genres[(size_t)g]].id.c_str(), 1}}));
            std::map<std::pair<int, int>, std::vector<std::pair<int, int>>> refrain;
            int notes = 0;
            bool song = false;
            for (bool more = true; more;) {
                const BarOut o = c.next();
                more = o.info.pieceBar + 1 < o.info.pieceBars;
                const NoteOut* now = nullptr;
                for (auto& n : o.notes) if (n.ch / 2 == CVoice && n.from >= 0 && n.beat < 2.5f && (!now || n.beat < now->beat)) now = &n;
                if (!now || !singers()[(size_t)now->singer].sings()) continue;
                const Block& b = *singers()[(size_t)now->singer].block((int)now->key);
                song = true, ++sung;
                std::vector<std::pair<int, int>> said;
                for (auto& t : o.notes) if (t.ch / 2 == CLead || t.ch / 2 == CCounter) {
                    ++notes, said.push_back({(int)std::lround(t.beat * 24), (int)std::lround(t.key)});
                    if (std::fabs(t.beat - std::round(t.beat)) > .05f) continue;
                    uint16_t mask = 0;
                    for (auto& change : o.info.harmony->changes) if (t.beat / o.beats >= change.phase - .01f) mask = change.mask;
                    ++firm, fits += mask >> mod(said.back().second, 12) & 1;
                }
                replied += !said.empty();
                const float at = now->from - now->beat * now->stride;
                if (b.use != 'h' || at + 4 * now->stride > 4.f * (float)b.bars - 1) continue;      // the last bar leads to whatever comes next
                const auto [it, first] = refrain.try_emplace({(int)now->key, (int)std::lround(at)}, said);
                if (!first && !(said.empty() && it->second.empty())) ++returns, same += said == it->second;
            }
            songs += song, with += song && notes > 2;
        }
        talking += songs && 2 * with >= songs;
        if (2 * with < songs) printf("  %s: odpovědi jen v %d z %d písniček\n", styles()[(size_t)genres[(size_t)g]].id.c_str(), with, songs);
    });
    printf("  odpovědi kapely: %d ze %d žánrů, v %d %% zpívaných taktů, %d %% na akordu, refrén se vrátí se stejnou %d z %d\n", (int)talking, (int)genres.size(), 100 * replied / std::max(1, (int)sung), 100 * fits / std::max(1, (int)firm), (int)same, (int)returns);
    CHECK(talking * 10 > (int)genres.size() * 7, "kapela odpovídá zpěvákovi jen v %d žánrech", (int)talking);
    CHECK(fits * 100 > firm * 93, "odpovědi na dobách nesedí na akordy: %d z %d", (int)fits, (int)firm);
    CHECK(same * 10 > returns * 7, "refrén se vrací pokaždé s jinou odpovědí: %d z %d", (int)same, (int)returns);
}

// Whoever sings along with the singer keeps at least a third away from the tune, holds tones of the chord and is in tune.
static void alongside() {
    int held = 0, fits = 0, choruses = 0, joined = 0;
    for (auto& s : singers()) if (s.sings() && s.until >= CurrentGeneration) for (auto& b : s.blocks) {
        const std::string_view tune = b.tune;
        for (int k = 0; k < (int)tune.size(); ++k) for (bool above : {true, false}) {
            const int far = harmonyAt(b, k, s.minor, above);
            CHECK(above ? far >= 3 && far <= 7 : far <= -3 && far >= -7, "%s: druhý hlas je %d půltónů od melodie", s.id, far);
            if (tune[(size_t)k] == '.' || tune[(size_t)k] == '-' || tune.substr((size_t)k + 1, 3) != "---") continue;
            const int pitch = tune[(size_t)k] <= 'Z' ? tune[(size_t)k] - 'A' : tune[(size_t)k] - 'a' + 26;
            uint16_t mask = 0;
            for (auto& [from, chord] : chordsUnder(b, k / 16, 0)) if (from * 4 <= (float)(k % 16) + .1f) mask = chord.mask();
            ++held, fits += mask >> mod(pitch + far, 12) & 1;
        }
    }
    CHECK(fits * 100 > held * 95, "druhé hlasy drží tóny mimo akord: v pořádku %d z %d", fits, held);

    // A vowel of 200 Hz, the key note over its major chord: a third above and a fourth below.
    auto bank = std::make_shared<Bank>();
    bank->channels = 1, bank->sr = 32000;
    for (int i = 0; i < 32000 * 8; ++i) {
        float x = 0;
        for (int h = 1; h < 12; ++h) x += std::sin(2 * kPi * 200.f * (float)h * (float)i / 32000) / (float)h;
        bank->pcm.push_back((int16_t)(6000 * x));
    }
    const std::string words(32, 'e'), tune = "Y" + std::string(31, '-'), chords = "0M0M0M0M";
    const Block vowel{16000, 16000, 0, 0, 8, 2, 'h', words.c_str(), chords.c_str(), tune.c_str()};
    std::vector<float> take[3];
    for (int parts = 0; parts < 3; ++parts) {
        Voice v;
        Note n;
        n.vel = .95f, n.block = &vowel, n.parts = parts, n.choir = 1, n.tape = 16000, n.pace = 32000 / 48000., n.gate = 48000 * 3;
        v.start(n, patches()[(size_t)patchIndex("words")], bank, 0, 0, 48000, 1);
        std::vector<float> l(48000 * 2), r(48000 * 2);
        for (size_t at = 0; at < l.size(); at += 128) v.render(l.data() + at, r.data() + at, (int)std::min<size_t>(128, l.size() - at), 1);
        take[parts] = parts == 2 ? r : l;
        if (!parts) take[2] = r;
        else for (size_t i = 0; i < l.size(); ++i) take[parts][i] -= take[0][i];
    }
    for (int parts = 1; parts < 3; ++parts) {
        const std::vector<float>& x = take[parts];
        double best = -1;
        int period = 0;
        for (int lag = 100; lag < 480; ++lag) {
            double both = 0, one = 1e-9, two = 1e-9;
            for (size_t i = 48000; i < 48000 + 9600; ++i) both += x[i] * x[i + (size_t)lag], one += x[i] * x[i], two += x[i + (size_t)lag] * x[i + (size_t)lag];
            if (both / std::sqrt(one * two) > best + .02) best = both / std::sqrt(one * two), period = lag;
        }
        const float want = 200 * std::exp2((parts == 1 ? 4 : -5) / 12.f), heard = 48000.f / (float)period;
        CHECK(std::fabs(std::log2(heard / want)) < .012f && best > .8, "druhý hlas zpívá %.1f Hz místo %.1f (%.2f)", heard, want, best);
    }

    // They come in the choruses. A saved song stays without them.
    for (auto genre : {"gospel", "pop", "country", "sertanejo", "techno"}) for (uint64_t seed : {928, 933}) for (int generation : {RepertoireGeneration, CurrentGeneration})
        for (auto& o : songOf(mixOf({{genre, 1}}), seed, {}, generation)) for (auto& n : o.notes) if (n.ch / 2 == CVoice) {
            const Block& b = *singers()[(size_t)n.singer].block((int)n.key);
            CHECK(!n.parts || generation >= ReplyGeneration, "%s: uložená písnička má druhý hlas", genre);
            CHECK(!n.parts || b.use == 'h' || std::string_view(genre) == "sertanejo", "%s: sbor zpívá i sloku", genre);
            if (generation >= ReplyGeneration && b.use == 'h') ++choruses, joined += n.parts > 0 && n.choir > .2f;
        }
    CHECK(choruses > 40 && joined == choruses, "k refrénu se někdo přidal jen v %d z %d taktů", joined, choruses);
}

static void testVocals() {
    people();
    songs();
    replies();
    alongside();
    rapOver();
    chosenAgain();
    everyListening();
    pickedNow();
    // Every genre that has somebody of its own, and the ways in which a rapper can visit others.
    std::vector<std::pair<std::string, Settings>> cases;
    for (auto& st : styles()) if (std::any_of(singers().begin(), singers().end(), [&](auto& s) { return s.performs(st.id, CurrentGeneration); })) cases.push_back({st.id, mixOf({{st.id.c_str(), 1}})});
    const size_t alone = cases.size();
    for (auto [a, b] : {std::pair{"jazz", "rap"}, {"soul", "hiphop"}, {"reggae", "hiphop"}, {"rock", "rap"}, {"metal", "rap"}, {"funk", "poprap"}, {"classical", "hiphop"}, {"disco", "poprap"}, {"dnb", "grime"}, {"film", "trap"}})
        cases.push_back({std::string(a) + "+" + b, mixOf({{a, .55f}, {b, .45f}})});
    std::vector<std::pair<int, int>> counts(cases.size());
    spread((int)cases.size(), [&](int i) { for (uint64_t seed = 1; seed <= 12; ++seed) words(cases[(size_t)i].second, cases[(size_t)i].first, seed, counts[(size_t)i].first, counts[(size_t)i].second); });
    for (size_t i = 0; i < cases.size(); ++i) {
        const float part = (float)counts[i].second / (float)std::max(1, counts[i].first);
        printf("  %-16s slova ve %.0f %% taktů\n", cases[i].first.c_str(), 100 * part);
        CHECK(part > (i < alone ? .15f * repertoireOf(cases[i].first).sung : .1f), "%s: slova jen ve %.0f %% taktů", cases[i].first.c_str(), 100 * part);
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
