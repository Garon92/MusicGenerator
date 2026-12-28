#include "players.h"

static void testBowing() {
    Info info;
    Spec spec;
    info.bar = 3;
    auto play = [&](const char* id, std::vector<NoteOut> notes, const NoteOut* previous = nullptr) {
        Performance music{{}, info, 4, 500, false, false, spec};
        auto& p = music.part[CLead];
        p.patch = &patches().at((size_t)patchIndex(id));
        p.previous = previous;
        for (auto& n : notes) p.notes.push_back(&n);
        auto written = notes;
        playBows(music);
        for (size_t i = 0; i < notes.size(); ++i) {
            const auto& n = notes[i];
            CHECK(n.key == written[i].key && n.beat == written[i].beat && n.vel > 0 && n.vel <= 1 &&
                  n.dur > 0 && n.arc >= 0 && n.arc <= 1 && n.legato >= 0 && n.legato <= 1,
                  "%s: poškozený zápis nebo výraz", id);
        }
        return notes;
    };
    constexpr int ch = CLead * 2;
    std::vector<NoteOut> line{{0, 0.48f, ch, 67, 0.7f}, {0.5f, 0.5f, ch, 69, 0.7f},
                              {1, 0.5f, ch, 69, 0.7f}, {1.5f, 1, ch, 72, 0.7f}, {3, 1, ch, 71, 0.7f}};
    auto flute = play("flute", line);
    CHECK(flute[1].legato && !flute[2].legato && flute[0].dur == 0.5f && flute[1].dur < 0.46f,
          "flétna: chybí vazba nebo opakované nasazení");
    CHECK(!flute[4].legato && flute[4].dur < 0.8f && flute[4].swell < 0, "flétna: chybí nádech");
    auto violin = play("violin", line);
    CHECK(violin[3].slide < 0 && violin[3].arc > 0 && !violin[4].slide && violin[4].dur == 1,
          "housle: chybné smyky a změna polohy");
    auto harp = play("harmonica", line);
    CHECK(!harp[1].legato && harp[0].dur < flute[0].dur, "harmonika: chybí změna směru dechu");
    info.mode = Blues;
    auto cross = play("harmonica", {{0, 0.5f, ch, 65, 0.7f}, {0.5f, 1, ch, 69, 0.7f}});
    CHECK(cross[1].legato > 0, "blues: chybí vazba dvou tónů hraných na výdech");
    info.mode = Ionian;
    auto pizz = play("strings_pizz", line), spic = play("strings_spic", line);
    CHECK(!pizz[3].arc && pizz[3].dur == 1 && spic[0].vel > spic[1].vel && spic[0].dur > spic[1].dur,
          "smyčce: stejný úhoz a odskok smyčce");
    auto chord = play("accordion", {{0, 2, ch, 60, 0.6f, 0, 0, 0, 0, -6}, {0, 2, ch, 67, 0.7f, 0, 0, 0, 0, 6}});
    CHECK(chord[0].arc > 0 && chord[0].arc == chord[1].arc && chord[0].swell == chord[1].swell &&
          std::fabs(chord[0].ms - chord[1].ms) < 2, "akordeon: nesourodý tah měchu");
    NoteOut prev{-0.25f, 0.25f, ch, 65, 0.7f};
    CHECK(play("clarinet", line, &prev)[0].legato > 0, "klarinet: přerušená vazba přes taktovou čáru");
    auto tie = play("oboe", {{3, 1.5f, ch, 71, 0.7f}});
    CHECK(tie[0].dur == 1.5f, "hoboj: nádech přerušil drženou notu");
}
