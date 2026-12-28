#include "players.h"

// Use identical written strokes to isolate sticking and touch from the
// existing accents, swing and humanisation of each style.
static void testDrummer() {
    Info info;
    info.bar = 7;
    Spec spec;
    Performance m{{}, info, 4, 500, true, true, spec};
    for (int c : {CKick, CSnare, CHats, CCym}) m.part[c].bank = "kit_rock";
    m.part[CPerc].bank = "perc";
    std::deque<NoteOut> notes;
    auto hit = [&](int part, float at, int key, float vel = 0.7f) -> NoteOut& {
        auto& n = notes.emplace_back(NoteOut{at, 0.4f, part * 2, (float)key, vel});
        n.ms = 3; // shared pulse
        m.part[part].notes.push_back(&n);
        return n;
    };
    auto& kick = hit(CKick, 0, 36);
    auto& crash = hit(CCym, 0, 49);
    auto& pickup = hit(CSnare, 0.75f, 38, 0.4f);
    auto& backbeat = hit(CSnare, 1, 38, 0.84f);
    auto& echo = hit(CSnare, 1.25f, 38, 0.4f);
    auto& down = hit(CHats, 1, 42);
    auto& up = hit(CHats, 1.5f, 42);
    for (int i = 0; i < 8; i++) hit(CCym, 2 + i * 0.25f, i < 4 ? 50 : 41);
    auto& shake = hit(CPerc, 0, 70);
    auto& clave = hit(CPerc, 0.25f, 75);
    auto& returnStroke = hit(CPerc, 0.25f, 70);

    auto score = notes;
    playDrums(m);
    for (size_t i = 0; i < notes.size(); i++) {
        const auto& n = notes[i];
        CHECK(n.beat == score[i].beat && n.key == score[i].key && n.ch == score[i].ch &&
              n.vel > 0 && n.vel <= 1 && n.dur > 0 && std::fabs(n.ms - score[i].ms) <= 5,
              "bubeník změnil zápis nebo opustil puls na době %.2f", n.beat);
    }
    CHECK(crash.ms > kick.ms && crash.ms - kick.ms < 5, "činel nesedí s kopákem");
    CHECK(pickup.vel < 0.4f && echo.vel < 0.4f && backbeat.vel > 0.84f &&
          pickup.ms > 3 && echo.ms < 3, "chybí příraz nebo odraz virblu");
    CHECK(down.vel > up.vel && down.ms < up.ms, "chybí návrat zápěstí na hi-hat");
    CHECK(shake.vel > returnStroke.vel && shake.dur > returnStroke.dur && clave.ms == 3 && clave.vel == 0.7f,
          "chybný zpětný pohyb shakeru nebo posunutá clave");
    auto& toms = m.part[CCym].notes;
    CHECK(toms[1]->vel > toms[2]->vel && toms[3]->vel > toms[4]->vel &&
          toms[5]->vel > toms[1]->vel && toms[8]->vel > toms[2]->vel,
          "v přechodu chybí střídání rukou nebo gradace");

    for (auto& p : m.part) p = {};
    m.part[CHats].bank = "kit_brush";
    auto& sweep = hit(CHats, 0, 39);
    auto& shortSweep = hit(CHats, 1, 39);
    hit(CHats, 1.3f, 39);
    playDrums(m);
    CHECK(sweep.dur >= 0.5f && shortSweep.dur < 0.2f, "tahy štětkou nesledují odstup úhozů");

    for (auto& p : m.part) p = {};
    m.part[CHats].bank = "kit_jazz";
    info.metre = 6;
    m.beats = 3;
    spec.s8 = 0.6f;
    hit(CHats, 0, 42);
    auto& weak = hit(CHats, 1, 42);
    auto& dotted = hit(CHats, 1.6f, 42);
    playDrums(m);
    CHECK(dotted.vel > weak.vel, "v 6/8 chybí důraz na druhé tečkované čtvrti");

    for (auto& p : m.part) p = {};
    notes.clear();
    for (int c : {CKick, CSnare, CHats, CCym}) {
        m.part[c].bank = "syn:909:123";
        for (int i = 0; i < 8; i++) hit(c, i * 0.125f, c == CKick ? 36 : c == CSnare ? 38 : c == CHats ? 42 : 49);
    }
    m.part[CPerc].bank = "perc";
    hit(CPerc, 0, 70);
    hit(CPerc, 0.25f, 70);
    playDrums(m);
    for (auto& n : notes) CHECK(n.ms == 3 && n.vel == 0.7f && n.dur == 0.4f, "posunuté programované bicí");
}
