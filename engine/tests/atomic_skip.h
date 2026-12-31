#pragma once
#include <cstring>

// The split calls are the previous Android command with no audio callback
// between them. Compare warmed playback so disk scheduling cannot change
// the bar at which either command takes effect.
static void testAtomicSkip() {
    struct Trace {
        std::vector<std::string> files;
        std::vector<BarOut> bars;
        std::vector<int64_t> frames;
        std::vector<int> voices;
        std::vector<float> audio;
        size_t bytes = 0;
    };
    constexpr int frames = 48000 * 6;
    // The numbers of the piece that plays and of the one that comes after the choice.
    auto numbers = [](uint64_t root, const Settings& target) {
        Composer c(root);
        c.set(mixOf({{"chiptune", 1}}));
        const uint64_t playing = c.next().info.seed;
        return std::pair{playing, c.seedOf(1, target)};
    };
    auto run = [&](uint64_t root, const Settings& target, bool combined) {
        Trace trace;
        // Only one loader writes files. Read the log after store.idle().
        Engine e([&](const std::string& file) {
            trace.files.push_back(file);
            return readAll(gBank + "/" + file);
        }, 48000, root, 1, 170u << 20);
        e.slack = [] { return 0.5; };
        e.set(mixOf({{"chiptune", 1}}), 1);
        e.store.idle();
        trace.audio.resize(2 * frames);
        e.render(trace.audio.data(), 24000);
        e.store.idle();
        trace.files.clear();
        // A queued radio edit and a late seek must not override this choice.
        e.planRadio(mixOf({{"garage", 1}}), 2, 64);
        uint64_t stale = e.reserveJump();
        if (combined) e.setAndSkip(target, 3);
        else { e.set(target, 3); e.skip(); }
        e.replay(19, 0, FirstPiece, 120, {{0, mixOf({{"techno", 1}})}}, 4,
                 CurrentGeneration, 0, stale);
        e.store.idle();
        trace.bytes = e.store.bytes();
        CHECK(e.prepared() && e.busy() && e.radioLeft() == -1, "nepřipravená změna žánru");
        e.onBar = [&](const BarOut& bar, int64_t frame) {
            trace.frames.push_back(frame);
            trace.bars.push_back(bar);
        };
        for (int i = 0; i < frames; i += kBlock) {
            e.render(trace.audio.data() + 2 * i, kBlock);
            trace.voices.push_back(e.voicesPlaying());
        }
        e.store.idle();
        Mark m;
        CHECK(e.at(e.position()-1, &m, nullptr) && m.info.piece == 1 && m.info.seed == numbers(root, target).second &&
              m.info.startMode == SkippedIntro && m.revision == 3 && m.cue == 0 &&
              m.timeline && m.timeline->size() == 1 && m.timeline->front().settings.styles == target.styles &&
              !e.busy() && !e.store.failures(), "chybné přeskočení na vybraný žánr");
        return trace;
    };
    for (const char* style : {"videogamemusic", "dnb"}) {
        const auto target = mixOf({{style, 1}});
        constexpr uint64_t root = 4238359;  // distinct kits and sampled parts in the outgoing selection
        auto split = run(root, target, false);
        auto single = run(root, target, true);
        CHECK(!single.bars.empty() && split.frames == single.frames &&
              std::equal(single.bars.begin(), single.bars.end(), split.bars.begin(), split.bars.end(), sameMusic),
              "%s: jiné nástroje, noty nebo čas při přepnutí", style);
        CHECK(split.voices == single.voices && *std::max_element(single.voices.begin(), single.voices.end()) > 0,
              "%s: jiný počet hlasů", style);
        CHECK(std::memcmp(split.audio.data(), single.audio.data(), 2 * frames * sizeof(float)) == 0 &&
              std::any_of(single.audio.begin()+frames, single.audio.end(), [](float v) { return std::fabs(v) > .01f; }),
              "%s: rozdílný nebo prázdný zvuk", style);
        // The reads include the transition and the next six
        // seconds. A synthesised kit occupies cache but does not open a file.
        const auto [playing, coming] = numbers(root, target);
        const auto oldPick = Composer::banks(target, playing), newPick = Composer::banks(target, coming);
        for (const auto& file : single.files)
            CHECK(std::count(single.files.begin(), single.files.end(), file) <=
                  std::count(split.files.begin(), split.files.end(), file), "%s: nový požadavek navíc %s", style, file.c_str());
        printf("  %s: %zu / %zu souborů, %zu / %zu B v bance, %zu bloků, %zu taktů\n",
               style, split.files.size(), single.files.size(), split.bytes, single.bytes, single.voices.size(), single.bars.size());
        for (const auto& file : split.files) if (std::find(single.files.begin(), single.files.end(), file) == single.files.end()) {
            auto bank = file.substr(0, file.size()-4);
            CHECK(std::find(oldPick.begin(), oldPick.end(), bank) != oldPick.end() &&
                  std::find(newPick.begin(), newPick.end(), bank) == newPick.end(), "chybí cílový nástroj %s", file.c_str());
            printf("    vynecháno %s\n", file.c_str());
        }
        CHECK(single.bytes < split.bytes, "%s: načtena i banka pro přeskočenou změnu", style);
        if (std::strcmp(style, "videogamemusic") == 0)
            CHECK(single.files.size() < split.files.size(), "žádný vynechaný soubor při změně žánru");
    }
}
