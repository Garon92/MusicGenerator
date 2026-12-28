#pragma once
#include <future>

// The first mix should reach the output frame shortly after the last
// instrument is ready, even if a slow four-second bar has just begun.
// Use the Android refill cadence, without depending on wall-clock speed.
static void testPromptSwitch() {
    for (int rate : {44100,48000}) for (int when : {300,3650}) {
        Engine e(reader(),rate,42491,2,170u << 20);
        e.slack=[] { return .25; };
        auto old=mixOf({{"ambient",1}});
        old.bpm=60; old.metre=4;
        auto pair=mixOf({{"house",.55f},{"dnb",.45f}});
        auto trio=mixOf({{"house",.4f},{"dnb",.3f},{"piano",.3f}});
        e.set(old,1);
        e.store.idle();
        std::vector<float> audio(2*rate*4);
        e.render(audio.data(),rate*when/1000);
        const auto start=e.position();
        e.setAndSkip(pair,2,true);
        e.setAndSkip(trio,3,true);
        e.store.idle();
        const int step=rate*80/1000;
        int64_t frame=-1;
        Mark m;
        for (int i=0;i<32;++i) {
            e.render(audio.data()+2*i*step,step);
            CHECK(e.at(e.position()-kBlock,&m,nullptr),"při změně chybí časová značka");
            CHECK(m.revision!=2,"zahraná opuštěná volba");
            if (m.revision==3 && frame<0) {
                frame=m.frame;
                Mark prev;
                CHECK(e.at(frame-1,&prev,nullptr) && prev.revision==1,"posunul se konec staré skladby");
                CHECK(m.info.pieceBar==0 && m.info.morph==1 && m.info.startMode==SkippedIntro &&
                      !m.cue && m.timeline->size()==1 && m.timeline->front().settings.styles==trio.styles,
                      "směs nezačala vlastním prvním taktem");
            }
        }
        CHECK(frame>=start && frame-start<rate*7/10 && m.revision==3 && !e.busy(),
              "pomalá odezva mixu: %lld snímků při %d Hz",(long long)(frame-start),rate);
        CHECK(!e.store.failures() && std::all_of(audio.begin(),audio.end(),[](float v) {return std::isfinite(v) && std::fabs(v)<=.895f;}) &&
              std::any_of(audio.begin()+2*rate,audio.begin()+4*rate,[](float v){return std::abs(v)>.01f;}),
              "výpadek nebo neplatný zvuk po přepnutí");
        printf("  %d Hz, volba v %d ms, začátek mixu po %.0f ms\n",rate,when,1000.*(frame-start)/rate);
    }

    // In this post-rock piece the strings enter two bars after the switch.
    // They must not block the first bar, and a late load must still allow
    // the bow its normal lead time when that first string note is scheduled.
    auto postRock=[](bool delay) {
        std::promise<void> blocked, finish;
        auto gate=finish.get_future();
        auto entered=blocked.get_future();
        Engine e([&](const std::string& file) {
            if (delay && file=="strings.mgi") {
                blocked.set_value();
                gate.wait();
            }
            return readAll(gBank + "/" + file);
        },48000,42491,1);
        e.slack=[] { return .25; };
        e.set(mixOf({{"chiptune",1}}),1);
        e.store.idle();
        std::vector<float> audio(2*48000*12);
        e.render(audio.data(),14400);
        e.setAndSkip(mixOf({{"postrock",1}}),2,true);
        if (!delay) e.store.idle();
        const bool waiting=!delay || entered.wait_for(std::chrono::seconds(10))==std::future_status::ready;
        const bool ready=e.prepared();
        e.render(audio.data(),24000);
        Mark m;
        const bool switched=e.at(e.position()-kBlock,&m,nullptr) && m.revision==2 && !e.busy();
        finish.set_value();
        e.store.idle();
        CHECK(waiting && ready && switched && !e.store.failures(),
              "nová skladba neodstartovala před načtením pozdějších smyčců");
        e.render(audio.data()+48000,48000*12-24000);
        return audio;
    };
    const auto warm=postRock(false);
    CHECK(warm==postRock(true),"dočtení smyčců posunulo nástup tónu");
}
