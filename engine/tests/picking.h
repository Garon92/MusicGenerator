#include "players.h"

// A controlled stroke with a fixed score. The ensemble pass has already
// positioned the first attack and written the rests.
static void testPicking() {
    auto play = [](const char* id, std::vector<NoteOut> notes, int metre = 4, float swing = 0.f) {
        Info info;
        info.metre = metre;
        Spec spec;
        spec.s8 = swing;
        Performance music{{}, info, metre == 6 ? 3.f : 4.f, 500, false, false, spec};
        const auto& patch = patches()[patchIndex(id)];
        Player& line = music.part[CComp];
        line.patch = &patch;
        NoteOut kick{0.f, 0.1f, 0, 36, 0.8f};
        music.part[CKick].notes.push_back(&kick);
        auto score = notes;
        for (auto& n : notes) line.notes.push_back(&n);
        playStrings(music);
        for (size_t i = 0; i < notes.size(); ++i) {
            const auto& n = notes[i];
            CHECK(n.key == score[i].key && n.beat == score[i].beat && n.dur <= score[i].dur &&
                  n.dur > 0 && n.vel > 0 && n.vel <= 1, "%s: změna zápisu při úhozu", id);
        }
        return notes;
    };
    auto chord = [](float beat, float vel, float gate) {
        return std::vector<NoteOut>{{beat, gate, 0, 48, vel}, {beat, gate, 0, 55, vel}, {beat, gate, 0, 64, vel}};
    };
    auto down = play("gtr_steel", chord(0, 0.6f, 0.8f));
    auto hard = play("gtr_steel", chord(0, 0.9f, 0.8f));
    auto up = play("gtr_steel", chord(2.f/3, 0.6f, 0.8f), 4, 1);
    auto six = play("gtr_steel", chord(1.5f, 0.6f, 0.8f), 6);
    CHECK(down[0].ms < down[1].ms && down[1].ms < down[2].ms && down[0].vel > down[2].vel &&
          hard[2].ms < down[2].ms && up[0].ms > up[2].ms && up[0].vel < up[2].vel && six[0].ms < six[2].ms,
          "kytara: směr a rychlost úhozu nesledují důraz nebo metrum");
    auto chop = play("gtr_funk", chord(0.25f, 0.7f, 0.2f));
    for (auto& n : chop) CHECK(n.mute > 0 && std::fabs(n.ms + n.dur * 500 - 100) < 0.1f,
                               "kytara: akord neskončil společným zatlumením");
    auto frets = play("gtr_nylon", {{0, 2, 0, 40, 0.6f}, {0.5f, 1, 0, 65, 0.6f}, {1, 1, 0, 77, 0.6f}});
    CHECK(frets[0].dur == 2 && frets[1].dur < 0.45f, "kytara: přesun ruky nebo volná struna");
    auto harp = play("harp", chord(0, 0.65f, 1));
    CHECK(harp[0].ms < harp[1].ms && harp[2].ms - harp[0].ms > 24 && harp[2].vel > harp[1].vel,
          "harfa: rozklad bez důrazu palce");
    auto banjo = play("banjo", {{0, 0.6f, 0, 52, 0.6f}, {0.25f, 0.6f, 0, 64, 0.6f},
                                {0.5f, 0.6f, 0, 55, 0.6f}});
    CHECK(banjo[0].vel > banjo[1].vel && banjo[2].vel > banjo[1].vel, "banjo: chybí důraz palce");
    auto bass = play("bass_pick", {{0, 1, 0, 28, 0.7f}, {0.5f, 0.2f, 0, 28, 0.58f}});
    CHECK(bass[0].ms == 0 && bass[0].dur < 0.5f && bass[1].vel < bass[0].vel && bass[1].mute > 0,
          "basa: opakovaný tón nezastaven nebo nerozlišený úhoz");
    auto bright = play("gtr_steel", chord(0.5f, 0.83f, 0.2f));
    CHECK(bright[0].mute == 0, "kytara: silný krátký přízvuk má zůstat jasný");
    for (auto id : {"contrabass", "cellos_bass", "bass_moog"}) {
        auto n = play(id, {{0, 1, 0, 42, 0.7f}, {0.5f, 1, 0, 42, 0.7f}});
        CHECK(n[0].dur == 1 && n[0].vel == 0.7f, "%s: druhá artikulace basu", id);
    }
}
