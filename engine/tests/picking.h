#include "players.h"

// A controlled stroke with a fixed score. The ensemble pass has already
// positioned the first attack and written the rests.
static void testPicking() {
    auto play = [](const char* id, std::vector<NoteOut> notes, int metre = 4, float swing = 0.f,
                   std::string_view style = "", float beatMs = 500.f) {
        Info info;
        info.metre = metre;
        Spec spec;
        spec.s8 = swing;
        Performance music{{}, info, metre == 6 ? 3.f : 4.f, beatMs, false, false, spec};
        const auto& patch = patches()[patchIndex(id)];
        Player& line = music.part[CComp];
        line.patch = &patch;
        line.style = style;
        NoteOut kick{0.f, 0.1f, 0, 36, 0.8f};
        music.part[CKick].notes.push_back(&kick);
        auto score = notes;
        for (auto& n : notes) {
            n.ch = 2*CComp;
            line.notes.push_back(&n);
        }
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
    // Same strings, player, tempo and written duration. A simultaneous
    // pinch with thumb and fingers must not sound like a flatpicked brush.
    auto finger = play("gtr_steel", chord(0, 0.73f, 0.85f), 4, 0, "folk");
    auto brush = play("gtr_steel", chord(0, 0.73f, 0.85f), 4, 0, "country");
    CHECK(finger[2].ms < brush[2].ms * 0.5f && finger[2].legato > brush[2].legato &&
          finger[0].mute > 0 && finger[2].mute == 0 && brush[2].dur > 0.6f,
          "akustická kytara: splývá prstoklad a tah trsátkem");
    auto punk = play("gtr_crunch", chord(0.5f, 0.8f, 0.44f), 4, 0, "punk");
    auto rock = play("gtr_crunch", chord(0.5f, 0.8f, 0.44f), 4, 0, "rock");
    CHECK(punk[0].ms < punk[2].ms && rock[0].ms > rock[2].ms,
          "punk: schází úhoz dolů na lehkou osminu");
    constexpr float fastBeat = 60000.f / 190;
    auto downstrokes = play("gtr_dist", {{0, 0.49f, 0, 42, 0.75f}, {0, 0.49f, 0, 49, 0.7f},
                                        {0.5f, 0.49f, 0, 42, 0.72f}, {0.5f, 0.49f, 0, 49, 0.67f}},
                            4, 0, "punk", fastBeat);
    float clearance = (0.5f-downstrokes[1].dur)*fastBeat + downstrokes[3].ms-downstrokes[1].ms;
    CHECK(clearance > 0 && clearance < 23 && !downstrokes[1].mute && !downstrokes[3].mute,
          "punk: otevřená kvinta se mezi údery zbytečně odmlčí (%.1f ms)", clearance);
    auto pedal = play("bass_pick", {{0, 0.49f, 0, 31, 0.76f}, {0.5f, 0.44f, 0, 31, 0.61f},
                                    {1, 0.44f, 0, 32, 0.8f}}, 4, 0, "metal", fastBeat);
    CHECK(pedal[1].legato > 0 && !pedal[1].mute && !pedal[2].legato,
          "metal: při opakování pedálu se má změkčit jen druhý náběh");
    // At 190 BPM the second attack skips both upper strings. They must
    // still release before the low sixteenth repeats the root.
    auto score = chord(0, 0.9f, 0.49f);
    score.push_back({0.25f, 0.18f, 0, 48, 0.8f});
    score.back().mute = 0.8f;
    auto riff = play("gtr_dist", score, 4, 0, "metal", fastBeat);
    for (int j = 0; j < 3; ++j) {
        float gap = (riff[3].beat - riff[j].dur) * fastBeat + riff[3].ms - riff[j].ms;
        CHECK(gap > 26.f, "metal: struna %d zní do další šestnáctiny (mezera %.1f ms)", j, gap);
    }
    // Measure release in wall time. Simply delaying the start and
    // subtracting the delay from the written gate would still chop
    // all three strings at the same instant.
    auto release = [](const NoteOut& n) { return n.ms + n.dur * 500; };
    for (const auto* stroke : {&brush, &rock, &punk}) {
        const auto& notes = *stroke;
        CHECK(release(notes[0]) + 9 < release(notes[1]) &&
              release(notes[1]) + 9 < release(notes[2]) &&
              release(notes[2]) <= (stroke == &brush ? 425.1f : 220.1f),
              "kytara: struny nezhasínají postupně nebo přesahují pauzu");
    }
    CHECK(brush[0].mute > 0 && brush[2].mute == 0, "country: dlaň zastavila i vrchní strunu");
    auto swells = play("gtr_echo", {{0, 1.6f, 2*CComp, 64, 0.75f}, {2, 0.22f, 2*CComp, 64, 0.75f}},
                       4, 0, "postrock");
    CHECK(swells[0].legato > swells[1].legato && swells[0].legato > 0.5f,
          "post-rock: tremolo a táhlé tóny mají stejný náběh");
    for (auto id : {"contrabass", "cellos_bass", "bass_moog"}) {
        auto n = play(id, {{0, 1, 0, 42, 0.7f}, {0.5f, 1, 0, 42, 0.7f}});
        CHECK(n[0].dur == 1 && n[0].vel == 0.7f, "%s: druhá artikulace basu", id);
    }
}
