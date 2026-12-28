#include "players.h"

// Compare generations with identical settings. Phrasing changes the sound
// but never the written rhythm, pitch, instrumentation or section map.
static void testPlayers() {
    size_t notes = 0, articulated = 0, kits = 0;
    for (size_t style = 0; style < styles().size(); ++style) {
        Settings s;
        s.styles = {{(int)style, 1}};
        Composer a(119), b(119);
        a.set(s); b.set(s);
        a.replay(a.seedOf(0), -1, FirstPiece, 0, StyleGeneration);
        b.replay(b.seedOf(0), -1, FirstPiece, 0, PlayerGeneration);
        std::string banks[ChanCount];
        for (int bar = 0; bar < 32; ++bar) {
            auto old = a.next(), now = b.next();
            auto id = styles()[style].id.c_str();
            CHECK(old.notes.size() == now.notes.size() && old.bpm == now.bpm &&
                  old.info.chord == now.info.chord && old.info.section == now.info.section,
                  "%s takt %d, přednes změnil zápis", id, bar);
            for (auto& set : now.sets) banks[set.ch / 2] = set.bank;
            for (size_t j = 0; j < std::min(old.notes.size(), now.notes.size()); ++j) {
                ++notes;
                const auto& p = old.notes[j];
                const auto& n = now.notes[j];
                int c = n.ch / 2;
                CHECK(p.ch == n.ch && p.beat == n.beat && p.key == n.key && old.info.patch[c] == now.info.patch[c],
                      "%s takt %d, hráč změnil notu", id, bar);
                CHECK(n.vel > 0 && n.vel <= 1 && n.dur > 0 && std::isfinite(n.ms) && std::isfinite(n.dur) &&
                      n.legato >= 0 && n.legato <= 1 && n.arc >= 0 && n.arc <= 1 && !p.legato && !p.arc,
                      "%s takt %d, neplatná artikulace", id, bar);
                if (n.legato || n.arc) ++articulated;
                if (banks[c].starts_with("syn:")) {
                    ++kits;
                    CHECK(p.ms == n.ms && p.vel == n.vel && p.dur == n.dur,
                          "%s takt %d, automat ztratil původní puls", id, bar);
                }
            }
        }
    }
    printf("  %zu not ve %zu stylech, %zu vazeb nebo dynamických oblouků, %zu úhozů automatů\n",
           notes, styles().size(), articulated, kits);
    CHECK(articulated > 50 && kits > 100, "chybí hra živých nástrojů či automatů");
}

static void testKeys() {
    Info info;
    Spec spec;
    spec.pianoShare = 1;
    Performance m{{}, info, 4, 500, false, false, spec};
    for (int ch : {CComp, CLead}) m.part[ch].patch = &patches()[patchIndex("piano")];
    NoteOut bass{0, 1, CComp * 2, 43, 0.65f}, inner{0, 1, CComp * 2, 55, 0.65f};
    NoteOut first{0, 1.25f, CLead * 2, 67, 0.65f}, repeated{1, 0.9f, CLead * 2, 67, 0.65f};
    NoteOut high{2, 1.25f, CLead * 2, 74, 0.65f}, end{3.5f, 0.5f, CLead * 2, 71, 0.65f};
    m.part[CComp].notes = {&bass, &inner};
    m.part[CLead].notes = {&first, &repeated, &high, &end};
    info.bar = 3;
    playKeys(m);
    CHECK(bass.ms < inner.ms && bass.vel > inner.vel && first.ms > bass.ms,
          "klavír neodlišil ruce nebo hlasy v akordu");
    CHECK(high.vel > first.vel && high.ms > repeated.ms && end.vel < high.vel && end.dur < 0.45f,
          "klavír neodlišil vrchol fráze a její závěr");
    CHECK(first.dur < 0.95f, "klavírista před dalším úhozem nezvedl prst");
}

// Listen to a real decoded sample. A change to the event data alone
// cannot make the measured attack softer or taper the end of the tone.
static void testExpression() {
    Info info;
    Spec spec;
    spec.produced = true;
    Performance m{{}, info, 4, 500, false, false, spec};
    auto& accordion = m.part[CComp];
    accordion.patch = &patches()[patchIndex("accordion")];
    NoteOut strong{0, 0.4f, CComp * 2, 60, 0.75f}, third{0, 0.4f, CComp * 2, 64, 0.75f};
    NoteOut light{1, 0.4f, CComp * 2, 60, 0.75f};
    accordion.notes = {&strong, &third, &light};
    playBows(m);
    CHECK(strong.swell == third.swell && strong.dur == third.dur && strong.vel > light.vel &&
          strong.dur > light.dur && strong.legato < light.legato && light.swell < 0,
          "akordeon nemá společný měch a lehčí protidobu");
    auto bank = decodeBank("clarinet", reader()("clarinet.mgi"));
    CHECK(bank, "chybí klarinet");
    if (!bank) return;
    const auto& patch = patches()[patchIndex("clarinet")];
    for (int sr : {44100, 48000}) {
        sampleTests::Player player{bank, patch, sr};
        auto linked = player.note(65, 87);
        player.render(linked, 310);
        linked.handoff(0.10f, 0.055f);
        player.render(linked, 40);
        CHECK(!linked.released(), "klarinet %d Hz, mezera před druhým tónem", sr);
        player.render(linked, 20);
        CHECK(linked.released(), "klarinet %d Hz, prodloužení přes druhý tón", sr);
        auto separated = player.note(65, 87, 0, 0, 328);
        player.render(separated, 310);
        separated.handoff(0.10f, 0.055f);
        player.render(separated, 25);
        CHECK(separated.released(), "klarinet %d Hz, přechod prodloužil předepsaný tón", sr);
        auto level = [&](float slur, float arc) {
            Note n;
            n.key = 65; n.gate = sr; n.legato = slur; n.arc = arc;
            Voice v;
            v.start(n, patch, bank, 0, 0, (float)sr, 1);
            double start = sampleTests::rms(player.render(v, 42));
            player.render(v, 350);
            double middle = sampleTests::rms(player.render(v, 100));
            player.render(v, 398);
            double finish = sampleTests::rms(player.render(v, 100));
            return std::array{start, middle, finish};
        };
        auto plain = level(0, 0), joined = level(1, 0), curve = level(0, 1);
        CHECK(plain[0] > 0 && joined[0] < plain[0] * 0.90 && joined[1] == plain[1] &&
              curve[1] > 0.98 * plain[1] && curve[2] < plain[2] * 0.8,
              "klarinet %d Hz, neslyšná změna nasazení nebo dynamiky", sr);
    }
}
