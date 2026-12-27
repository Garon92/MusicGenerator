#pragma once

// Inspect the pad meter before the reverb. The room may ring on after a jump.
static void transitionTests() {
    constexpr int rate = 48000;
    Settings ambient = mixOf({{"ambient", 1}}), punk = mixOf({{"punk", 1}});
    ambient.key = 0; ambient.metre = 4; ambient.bpm = 60;
    punk.key = 1; punk.metre = 4; punk.bpm = 120;
    Engine e(reader(), rate, 1, 2);
    std::vector<float> audio(2 * rate * 4);
    int64_t boundary = 0;
    e.onBar = [&](const BarOut& bar, int64_t frame) {
        if (bar.info.pieceBar == 0) boundary = frame;
    };
    auto pad = [&](int ms) {
        Meter meter;
        int64_t frame = boundary + ms * (rate / 1000);
        CHECK(frame >= 0 && frame < e.position() && e.at(frame, nullptr, &meter), "chybí měření přechodu %d ms", ms);
        return meter.chan[CPad];
    };
    auto checkFade = [&] {
        CHECK(pad(-100) > 0.005f, "předchozí akord umlkl už při plánování skoku");
        CHECK(pad(45) > 0.001f && pad(300) < 0.0001f, "předchozí akord nedozněl plynule");
    };

    // The opening choir chord spans two bars. A skip cuts into its sustain.
    e.set(ambient);
    e.render(audio.data(), rate);
    e.set(punk);
    e.skip();
    e.render(audio.data(), rate * 4);
    CHECK(boundary == 4 * rate, "přeskočení minulo hranici taktu");
    checkFade();

    // The incoming choir starts early. Its second chord is still queued when
    // the next jump is composed, less than 420 ms before the next downbeat.
    ambient.metre = 3; ambient.bpm = 200;
    ambient.band[BandHarmony] = styleIndex("classical");
    e.replay(Composer(14).seedOf(0), 0, FirstPiece, 200, {{0, ambient}});
    e.render(audio.data(), rate * 5 / 4);
    CHECK(boundary == 6 * rate && pad(-25) > 0.001f && pad(200) > 0.005f, "skok utnul předčasný nástup nového akordu");
    e.replay(262, 1, SkippedIntro, 120, {{0, punk}});
    e.render(audio.data(), rate * 2);
    CHECK(boundary == 69 * rate / 10, "návrat k uložené skladbě minul hranici taktu");
    checkFade();

    // A silent voice must not keep an instrument in the cache, either after
    // the last sample plays or when the bank has no zone for the requested key.
    Voice voice;
    const auto& piano = patches()[(size_t)patchIndex("piano")];
    for (int key : {60, 61}) {
        auto bank = std::make_shared<Bank>();
        bank->pcm.resize(128);
        bank->zones.push_back({60, 60, 0, 127, 0, 1, 60, 1, 0, 128, 0, 0});
        std::weak_ptr<Bank> reference = bank;
        Note note;
        note.key = (float)key;
        note.gate = rate;
        voice.start(note, piano, std::move(bank), 0, 0, rate, 1);
        CHECK(voice.active == (key == 60), "nesprávný nástup samplu");
        float left[256]{}, right[256]{};
        voice.render(left, right, 256, 1);
        CHECK(!voice.active && reference.expired(), "neaktivní hlas stále drží banku pro tón %d", key);
    }
}
