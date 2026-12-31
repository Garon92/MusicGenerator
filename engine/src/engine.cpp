#include "engine.h"
#include <limits>
#include <utility>

namespace mg {

float patchTrim(int patch) {
    static const std::vector<float> t = [] {
        struct T { const char* id; float db; };
        static const T list[] = {
#include "trims.inc"
        };
        std::vector<float> v(patches().size(), 0.f);
        for (auto& x : list) { int i = patchIndex(x.id); if (i >= 0) v[(size_t)i] = x.db; }
        return v;
    }();
    return patch >= 0 ? t[(size_t)patch] : 0.f;
}

Engine::Engine(ReadFile read, int sampleRate, uint64_t seed, int loaders, size_t budget) : store(std::move(read), loaders, budget), sr(sampleRate), composer(seed) {
    meters.resize(4096);
    setUp();
    composer.ready = [this](const std::string& name) {
        if (store.get(name)) return true;
        // A live player must never sleep under the command lock. A missing bank
        // is retried at the next attack in Engine::start.
        return !slack && store.wait(name) != nullptr;
    };
}

// Every voice, filter, echo and room at rest.
void Engine::setUp() {
    voices.assign(88, {});
    float s = (float)sr;
    hall.init(s, 1.35f, 2.2f, 5200, 22);
    room.init(s, 0.42f, 0.7f, 6800, 6);
    ring.init(s, 0.40f, 1.15f, 15000, 4);
    walls.init(s);
    spread.init(s);
    chest.init(s);
    tape.init(s);
    press.init(s);
    sampler.init(s);
    echo.init(s);
    limiter.init(s, -1.0f);
    glue.set(s, -16, 2.0f, 18, 180, 0);
    drumGlue.set(s, -12, 2.5f, 12, 110, 0);
    rumble.highpass(s, 21, 0.707f);
    centre.highpass(s, 105, 0.6f);
    kLow.highpass(s, 60, 0.6f);
    kHigh.shelf(s, 1500, 4, true);
    hallCut.highpass(s, 148);
    ringCut.highpass(s, 5000, 0.707f);
    roomCut.highpass(s, 95);
    echoCut.highpass(s, 165);
    backingEq.peak(s, 1850, -2.2f, 0.69f);
    pocketBand.peak(s, 1500, -10, .42f);
    pocketKit.peak(s, 2300, -6, .45f);
    earLow.highpass(s, 450, .6f);
    earHigh.lowpass(s, 4800, .6f);
    for (auto& c : ch) { c.chorus.init(s); c.gain.jump(0); c.cut.jump(1); }
}

// The old piece ended in silence, before its last written bar. Leave out the
// rest of it: the notes, their tails and echoes. The coming piece starts at
// once, as the very first one does.
void Engine::startOver() {
    queue = {};
    changes.clear();
    mixes.clear();
    tempi.clear();
    for (auto& c : ch) c = {};
    hall = {}; room = {}; ring = {}; walls = {}; spread = {}; chest = {}; tape = {}; press = {}; sampler = {}; echo = {}; limiter = {};
    for (auto* f : {&tiltLow, &tiltHigh, &busBody, &kLow, &kHigh, &tiltSub, &tiltTop, &rumble, &centre, &wideMid, &wideTop, &ringCut, &hallCut, &roomCut, &echoCut, &backingEq, &ageTop, &ageLow, &pocketBand, &pocketKit, &earLow, &earHigh}) f->rest();
    setUp();
    releaseAt = -1;
    std::fill_n(&leanDb[0][0], 12, 0.f);
    duck = 1; duckT = 10; decayNow = -1; leadFocus = making = aheadNow = coverNow = stageNow = stageEase = 0; stageOn = false; stageWho = songWho = 0;
    have = used = 0;
    nextBar = barStart = (double)pos;
    composed = false;
    std::lock_guard l(mm);
    marks.clear();
    strikes.clear();
}

void Engine::setLevels(int drums, int bass, int backing, int lead) {
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    auto pct = [](int v) { return (uint32_t)std::clamp(v, 0, 150); };
    levels.store(pct(drums) | (pct(bass) << 8) | (pct(backing) << 16) | (pct(lead) << 24), std::memory_order_relaxed);
}

void Engine::lean(const std::vector<std::pair<int, float>>& shares) {
    static_assert(std::atomic<float>::is_always_lock_free);
    for (auto& x : leaning_) x.store(0, std::memory_order_relaxed);
    for (auto& [style, weight] : shares) if (style >= 0 && style < (int)leaning_.size()) leaning_[(size_t)style].store(std::max(0.f, weight), std::memory_order_relaxed);
    leans_.fetch_add(1, std::memory_order_release);
}

void Engine::planRadio(const Settings& s, int id, int bars) {
    std::lock_guard l(m);
    if (lastRadio >= 0 && id == revision) return; // already composed, possibly still in the output buffer
    // The player can report a revision several bars later. Its successor
    // still belongs to the phrase counted from the actual change.
    int64_t base = lastRadio >= 0 ? lastRadio : std::max<int64_t>(0, streamBar - 1);
    radio = Radio{s, id, bars > 0 ? base + bars : streamBar, bars <= 0};
    ask();
}

void Engine::resetRadio() {
    radio.reset();
    lastRadio = -1;
}

bool Engine::cancelRadio() {
    std::lock_guard l(m);
    bool cancelled = radio.has_value();
    bool warm = radio && !radio->banks.empty();
    resetRadio();
    if (warm) ask();
    return cancelled;
}

int64_t Engine::radioTarget() const {
    if (radio->immediate) return streamBar;
    int64_t target = std::max(streamBar, radio->due);
    // The forms have four-bar phrases except for shortened intros. Forecast
    // from the next section boundary, then recheck on its own local clock.
    int64_t boundary = streamBar + (wantSkip || wantReplay || !nextPieceBar ? 0 : sectionLeft);
    if (target >= boundary) return target + (4 - (target - boundary) % 4) % 4;
    int offset = (int)(target - streamBar);
    return target + std::min(mod(-sectionBar - offset, 4), sectionLeft - offset);
}

int Engine::radioLeft() {
    std::lock_guard l(m);
    if (!radio) return -1;
    if (radio->immediate || radio->waiting) return 0;
    int64_t remaining = radioTarget() - std::max<int64_t>(0, streamBar - 1);
    return (int)std::min<int64_t>(remaining, std::numeric_limits<int>::max());
}

uint64_t Engine::radioSeed() const {
    if (wantReplay) return wantReplay;
    if (wantSkip || radioTarget() >= streamBar + pieceLeft) return composer.seedOf(composer.pieceIndex() + 1, radio->settings);
    return playingSeed;
}

std::vector<std::string> Engine::wanted() {
    const Settings& s = jump ? jump->score.settings() : hasPending ? pending : composer.settings();
    int piece = composer.pieceIndex();
    uint64_t seed = piece < 0 || wantSkip ? composer.seedOf(piece + 1, s) : playingSeed;
    int version = wantReplay ? replayGeneration : wantSkip || !pieceLeft ? CurrentGeneration : composer.version();
    const bool goesOn = piece >= 0 && !jump && !wantReplay && !wantSkip;
    const Cast now = goesOn ? composer.casting() : Cast{};
    auto banks = Composer::banks(s, wantReplay ? wantReplay : seed, version, now);
    // The next guest needs its instruments before it comes.
    if (const int next = goesOn && !hasPending ? composer.expected() : -1; next >= 0)
        for (auto& b : Composer::banks(s, seed, version, composer.casting(next))) if (std::find(banks.begin(), banks.end(), b) == banks.end()) banks.push_back(b);
    // At a jump the original score may be mid-transition or in a solo.
    if (jump) for (auto& change : jump->first.sets) if (!change.bank.empty()) banks.push_back(change.bank);
    return banks;
}
void Engine::ask() {
    auto w = wanted();
    if (promptSwitch) {
        switchBanks = composer.openingBanks(pending);
        auto ordered = switchBanks;
        for (auto& name : w)
            if (std::find(ordered.begin(),ordered.end(),name)==ordered.end()) ordered.push_back(name);
        store.prioritize(ordered);
        return;
    }
    w.insert(w.end(), ahead.begin(), ahead.end());
    if (warmRadio()) {
        radio->seed = radioSeed();
        radio->banks = Composer::banks(radio->settings, radio->seed,
            wantReplay ? replayGeneration : radio->seed == playingSeed ? composer.version() : CurrentGeneration);
        w.insert(w.end(), radio->banks.begin(), radio->banks.end());
    }
    // Keep at most the next transition warm, even for long recordings.
    if (!hasPending && !wantSkip && !wantReplay && timeline && cue + 1 < (int)timeline->size()) {
        auto next = Composer::banks((*timeline)[cue + 1].settings, playingSeed, composer.version());
        w.insert(w.end(), next.begin(), next.end());
    }
    store.need(w);
}
bool Engine::set(const Settings& s, int id) {
    std::lock_guard l(m);
    // Somebody else has got the largest share: that is a band of its own, not a turn inside this piece.
    const bool over = !jump && !wantReplay && !wantSkip && composer.turnsOver(s);
    setLocked(s, id);
    if (over) skipLocked();
    ask();
    return over;
}
Cast Engine::coming() {
    std::lock_guard l(m);
    if (wantReplay) {
        const Settings& first = requested ? requested->front().settings : hasPending ? pending : composer.settings();
        if (replayGeneration < GuestGeneration) return {};
        Cast cast = castOf(first.styles, wantReplay);
        if (replayGeneration < BandGeneration) cast.third = -1;
        return cast;
    }
    const Settings& s = hasPending ? pending : composer.settings();
    const int piece = composer.pieceIndex();
    return piece < 0 || wantSkip ? castOf(s.styles, composer.seedOf(piece + 1, s)) : composer.casting();
}
void Engine::setAndSkip(const Settings& s, int id, bool prompt) {
    std::lock_guard l(m);
    // The destination uses a different seed. Let neither the composer nor
    // the bank loaders see the new selection on the outgoing piece.
    setLocked(s, id);
    skipLocked();
    promptSwitch = prompt && bool(slack);
    promptAt = double(pos.load());
    ask();
}
void Engine::skip() {
    std::lock_guard l(m);
    skipLocked();
    ask();
}
void Engine::setLocked(const Settings& s, int id) {
    ++command;
    resetRadio();
    // An edit made before the jump reaches the next bar belongs to the
    // destination. Enter on the original score and branch on the next bar.
    if (jump) jump->editAfter = true;
    else requested.reset();
    if (hasPending && composer.pieceIndex() < 0) composer.set(pending);   // who is added before the first bar should lead it
    pendingRevision = id;
    pending = s;
    pendingLean = leans_.load(std::memory_order_acquire);
    hasPending = true;
    waited = 0;
}
void Engine::skipLocked() {
    ++command;
    jump.reset();
    wantReplay = 0;
    requested.reset();
    wantSkip = true;
    waited = 0;
}
uint64_t Engine::reserveJump() {
    std::lock_guard l(m);
    return ++command;
}
void Engine::replay(uint64_t pieceSeed, int key, int mode, double tempo, Timeline score, int id, int generation, int fromBar, uint64_t ticket) {
    // Write only the notes, outside the render thread and the command lock.
    std::unique_ptr<Jump> entry;
    if (pieceSeed && fromBar > 0 && !score.empty())
        entry = std::make_unique<Jump>(pieceSeed, key, mode, tempo, score, generation, fromBar, voices_.load());
    auto plan = score.empty() ? nullptr : std::make_shared<const Timeline>(std::move(score));
    std::lock_guard l(m);
    if (ticket && ticket != command) return;
    ++command;
    resetRadio();
    jump = std::move(entry);
    if (jump) jump->revision = id;
    wantSkip = false;
    promptSwitch = false;
    wantReplay = pieceSeed;
    replayKey = key;
    replayMode = mode;
    replayBpm = tempo;
    replayGeneration = generation;
    pendingLean = leans_.load(std::memory_order_acquire);
    requested = std::move(plan);
    if (requested) {
        pending = jump ? jump->score.settings() : requested->front().settings;
        pendingRevision = id;
        hasPending = true;
    }
    waited = 0;
    ask();
}
void Engine::prepare() {
    std::lock_guard l(m);
    ask();
}
bool Engine::prepared() {
    std::lock_guard l(m);
    if (promptSwitch) {
        for (const auto& b : switchBanks) if (!store.settled(b)) return false;
        return true;
    }
    for (auto& b : wanted()) if (!store.settled(b)) return false;
    return true;
}
bool Engine::busy() {
    std::lock_guard l(m);
    return hasPending || wantSkip || wantReplay;
}

bool Engine::at(int64_t frame, Mark* mark, Meter* meter) {
    std::lock_guard l(mm);
    if (marks.empty()) return false;
    const Mark* best = &marks.front();
    for (auto& x : marks) if (x.frame <= frame) best = &x; else break;
    if (mark) *mark = *best;
    if (meter) {
        const Meter* b = &meters[(meterAt + meters.size() - 1) % meters.size()];
        for (size_t i = 1; i <= meters.size(); i++) { const Meter& x = meters[(meterAt + meters.size() - i) % meters.size()]; if (x.frame <= frame) { b = &x; break; } if (x.frame == 0) break; }
        *meter = *b;
    }
    return true;
}

int Engine::struck(int64_t after, int64_t until, Struck* out, int most) {
    std::lock_guard l(mm);
    int n = 0;
    for (auto& s : strikes) if (s.frame > after && s.frame <= until && n < most) out[n++] = s;
    return n;
}

// The setup of an instrument for the bar that starts at a certain frame. Mostly it is the same player with the same sound,
// only the writing around him has changed, and his last tone still rings. Then the strip goes on as it is, and what
// changes, changes on the beat.
void Engine::configure(Channel& c, const ChannelSet& s, int64_t at) {
    float f = (float)sr;
    const Patch& p = patches()[(size_t)s.patch];
    const bool same = c.p == &p && c.bank == s.bank, rings = c.p && c.quiet < 40;
    c.p = &p;
    if (!same) c.takes.fill(0);
    c.strokes = s.strokes;
    c.tune = s.tune;
    c.under = s.under;
    c.solo = s.solo || s.ch / 2 == CLead || s.ch / 2 == CVoice;
    c.singer = singerOf(s.bank);
    c.bank = s.bank;
    // An intermediate voice in a transition may already have left the
    // lookahead set. Offline, attach it before scheduling early attacks.
    // The phone's audio thread must never block on a loader.
    c.data = s.bank.empty() ? nullptr : slack ? store.get(s.bank) : store.wait(s.bank);
    const Biquad hp = c.hp, lowS = c.lowS, midP = c.midP, highS = c.highS;
    c.hp = c.lowS = c.midP = c.highS = Biquad();
    if (p.hp > 0 || (rings && hp.on)) c.hp.highpass(f, p.hp > 0 ? p.hp : 10, 0.65f);
    if (const float low = p.lowDb + s.low; low != 0 || (rings && lowS.on)) c.lowS.shelf(f, s.ch / 2 == CVoice ? 260.f : 110.f, low, false);
    if (p.midDb != 0 || (rings && midP.on)) c.midP.peak(f, p.midDb != 0 ? p.midHz : 1000, p.midDb, 0.8f);
    if (const float high = p.highDb + s.high; high != 0 || (rings && highS.on)) c.highS.shelf(f, s.corner, high, true);
    if (rings) c.hp.takeOver(hp), c.lowS.takeOver(lowS), c.midP.takeOver(midP), c.highS.takeOver(highS);
    else c.known = false;
    if (!same) {
        c.warmth = {};
        if (p.amp > 0) { c.amp = Amp(); c.amp.init(f, p.amp, !p.mono, p.cab); }
    }
    c.chorus.mix = p.chorus;
    c.chorus.depth = 0.6f + 0.5f * p.chorus;
    c.chorus.rate = 0.45f + 0.3f * p.chorus;
    if (p.leslie > 0) { c.chorus.mix = 0.6f * p.leslie; c.chorus.depth = 0.5f; c.chorus.rate = 5.8f; }
    c.comp.set(f, -20, 1.f + 3.f * p.comp, 8, 120, 2.5f * p.comp);
    if (s.ch / 2 == CVoice && !same) c.silk.init(f);
    c.near = s.silk;
    const float a = (clampf(s.pan, -0.9f, 0.9f) + 1) * kPi * 0.25f;
    const std::pair<Smooth*, float> place[] = {{&c.panL, std::cos(a) * 1.4142f}, {&c.panR, std::sin(a) * 1.4142f}, {&c.rev, s.rev}, {&c.dly, s.dly}};
    for (auto& [to, value] : place) if (rings) to->to(value, 0.05f * f); else to->jump(value);
    if (same || rings) {
        const float soon = 0.012f * f;
        changes.push_back({at, s.ch, AutoKind::Gain, s.gain, soon});
        changes.push_back({at, s.ch, AutoKind::Cut, 1, soon});
        changes.push_back({at, s.ch, AutoKind::Wobble, 0, 0});
    } else {
        c.gain.jump(dbToGain(s.gain + patchTrim(s.patch)));
        c.cut.jump(1);
        c.wobRate = c.wobDepth = 0;
    }
}

void Engine::compose(bool early) {
    BarOut b;
    bool manual = false;
    {
        std::lock_guard l(m);
        bool edited = false, replaying = false, entered = false;
        if (early && !promptSwitch) return; // replaced by a replay while acquiring m
        if (hasPending || wantReplay || wantSkip) {
            // Start turning only when the new instruments are in memory, but never keep anyone waiting for long.
            bool all = true;
            if (slack && composed) {
                if (promptSwitch) {
                    for (const auto& bank : switchBanks) if (!store.settled(bank)) { all = false; break; }
                } else for (auto& bank : wanted()) if (!store.settled(bank)) all = false;
            }
            if (early) {
                if (!all) return;
                // There is no queued downbeat (see render). Cut in on the
                // next beat, or on the half of a slow one, so that the new
                // piece takes over the pulse. The old bar keeps playing up
                // to there. Leave the incoming samples room for a pickup.
                // Somebody who just missed a beat gets a finer grid, unless
                // the instruments were late anyway.
                double grid = beatFrames;
                while (grid > .75 * sr) grid *= .5;
                const double soon = double(pos.load()) + .10 * sr - barStart;
                auto landing = [&](double g) { return barStart + std::ceil(soon / g) * g; };
                for (double g = grid; g > .2 * sr; g *= .5) if (landing(g) <= promptAt + .65 * sr) { grid = g; break; }
                nextBar = std::min(nextBar, landing(grid));
                std::vector<Pending> stays;
                for (; !queue.empty(); queue.pop()) if ((double)queue.top().frame < nextBar - 1) stays.push_back(queue.top());
                for (auto& p : stays) queue.push(p);
                std::erase_if(changes, [&](const Change& c) { return (double)c.frame >= nextBar - 1; });
                std::lock_guard seen(mm);
                std::erase_if(strikes, [&](const Struck& s) { return (double)s.frame >= nextBar - 1; });
            }
            if (!slack && jump) for (auto& change : jump->first.sets) if (!change.bank.empty()) store.wait(change.bank);
            if (all || (!promptSwitch && waited > 2)) {
                manual = composed && (wantReplay || wantSkip);
                bool followUp = jump && jump->editAfter;
                if (hasPending) {
                    if (!jump) composer.set(pending);
                    revision = jump ? jump->revision : pendingRevision;
                    composedLean = pendingLean;
                    edited = true;
                }
                if (wantReplay) {
                    if (jump) {
                        b = std::move(jump->first);
                        composer.resume(std::move(jump->score), b);
                        startKey = jump->startKey;
                        cue = jump->cue;
                        entered = true;
                        jump.reset();
                        ahead.clear();
                    } else composer.replay(wantReplay, replayKey, replayMode, replayBpm, replayGeneration);
                    timeline = std::move(requested);
                    replaying = true;
                }
                else if (wantSkip) composer.skip();
                if (wantSkip || replaying) nextPieceBar = 0;
                hasPending = followUp;
                wantSkip = false;
                promptSwitch = false;
                wantReplay = 0;
                waited = 0;
            } else waited += 1;
        }
        // A skip may land on the planned boundary. A replay or a pending
        // manual edit, on the other hand, must enter on its own settings.
        if (radio && !edited && !replaying && !hasPending && !wantSkip && !wantReplay && radioTarget() == streamBar) {
            radio->waiting = slack && std::any_of(radio->banks.begin(), radio->banks.end(),
                [&](const std::string& bank) { return !store.settled(bank); });
            if (!radio->waiting) {
                composer.set(radio->settings);
                revision = radio->revision;
                edited = true;
                lastRadio = streamBar;
                radio.reset();
            }
        }
        bool scheduled = false;
        if (nextPieceBar > 0) {
            if (edited) {
                // A manual edit takes over from here. Older marks keep the original
                // score until the speaker actually reaches the new bar.
                auto branch = std::make_shared<Timeline>(timeline->begin(), timeline->begin() + cue + 1);
                branch->push_back({nextPieceBar, composer.settings()});
                timeline = std::move(branch);
                ++cue;
            } else if (cue + 1 < (int)timeline->size() && (*timeline)[cue + 1].bar == nextPieceBar) {
                composer.set((*timeline)[++cue].settings);
                scheduled = true;
            }
        }
        composer.sings = voices_.load();
        if (!entered) b = composer.next();
        playingSeed = b.info.seed;
        if (b.info.pieceBar == 0) {
            startKey = b.info.home;
            cue = 0;
            if (!replaying || !timeline) timeline = std::make_shared<const Timeline>(Timeline{{0, composer.settings()}});
            ahead.clear();
        }
        int left = b.info.pieceBars - b.info.pieceBar;
        nextPieceBar = left == 1 ? 0 : b.info.pieceBar + 1;
        ++streamBar;
        pieceLeft = left - 1;
        sectionLeft = b.info.bars - b.info.bar - 1;
        sectionBar = sectionLeft ? b.info.bar + 1 : 0;
        bool warm = warmRadio() && (radio->banks.empty() || radio->seed != radioSeed());
        bool preload = left == 12 || left == 4 || ((scheduled || edited) && left < 12);
        if (preload) ahead = Composer::banks(composer.settings(), composer.seedOf(composer.pieceIndex() + 1));
        else composer.ponder();
        const int next = composer.expected();
        const bool relief = next != nextGuest || (b.info.guest != guestNow && b.info.pieceBar > 0);
        nextGuest = next, guestNow = b.info.guest;
        if (warm || preload || scheduled || edited || relief || b.info.pieceBar == 0) ask();
    }
    composed = true;
    double bf = 60.0 / b.bpm * sr;
    int64_t at = (int64_t)std::llround(nextBar);
    if (manual) releaseOld(at);
    if (b.info.pieceBar == 0) for (auto& channel : ch) channel.takes.fill(0);
    for (auto& s : b.sets) { configure(ch[s.ch], s, at); ch[s.ch].old = false; if (s.ch / 2 != CVoice) ch[s.ch ^ 1].old = true; }      // two people may stand at two microphones
    // Removing a part sends no replacement setup. Retire both slots
    // after any queued attacks and tails, even if a slot was quiet before
    // the change. A player resting for a few bars still owns its slot.
    for (int i = 0; i < ChanCount * 2; ++i) {
        auto& c = ch[i];
        if (!c.p || c.old || composer.enabledChannel(i / 2)) continue;
        c.old = true;
        c.quiet = std::min(c.quiet, 400);
    }
    for (auto& a : b.autos) for (int k = 0; k < 2; k++) changes.push_back({at + (int64_t)(a.beat * bf), a.chan * 2 + k, a.kind, a.kind == AutoKind::Wobble && a.value > 0 ? (float)(1.0 / (a.value * bf)) : a.value, a.kind == AutoKind::Wobble ? a.beats : a.beats * (float)bf});
    for (auto& n : b.notes) {
        Channel& c = ch[n.ch];
        if (!c.p) continue;
        double ms = n.ms;
        // Move the beginning of a slow attack, keeping the written end
        // in place. Otherwise a 90 ms clarinet pickup can be released
        // before the reed has even started to speak.
        // A resting part may have loaded since configure(). Pick up its
        // attack time now. start() retries if the bank is still loading.
        if (!c.data && c.p->kind == Kind::Sample && slack) c.data = store.get(c.bank);
        double advance = 0;
        if (c.data && c.data->lead > 0.012f) advance = c.data->lead * 0.85;
        if (c.p->kind != Kind::Sample && c.p->a > 0.05f && n.ch / 2 != CTex)
            advance = std::min(0.12f, c.p->a * 0.3f);
        ms -= advance * 1000;
        int64_t f = at + (int64_t)std::llround(n.beat * bf + ms * 0.001 * sr);
        Note v;
        v.start = std::max(pos.load(), f);
        const auto end = f + static_cast<int64_t>(n.dur * bf + advance * sr);
        v.gate = std::max<int64_t>(end - v.start, 200);
        v.channel = n.ch; v.key = n.key; v.vel = n.vel; v.slide = n.slide; v.slideTime = n.slideTime; v.swell = n.swell; v.pan = n.pan; v.mute = n.mute;
        v.guest = n.guest; v.legato = n.legato; v.arc = n.arc; v.nail = n.nail; v.thin = n.thin; v.rise = n.rise;
        if (c.p->kind == Kind::Words) {
            const Singer* who = c.singer < 0 ? nullptr : &singers()[(size_t)c.singer];
            const Block* block = who ? who->block((int)std::lround(n.key)) : nullptr;
            if (!block) continue;
            v.pace = block->beat * n.stride / bf;
            v.tape = block->start + n.from * block->beat + (double)(v.start - f) * v.pace;
            v.bend = n.shift, v.crowd = n.crowd, v.loud = n.loud, v.front = n.front;
            v.block = block, v.minor = who->minor, v.spoken = !who->sings(), v.parts = n.parts, v.choir = n.choir;
        }
        // Alternate the takes of each string, key or drum independently.
        // A four-note chord must not use the same four recordings forever.
        int key = std::clamp((int)std::lround(v.key), 0, 127);
        queue.push({v.start, order++, v, c.takes[key]++});
    }
    b.mix.lean = composedLean;
    mixes.push_back({at, b.mix});
    tempi.push_back({at, {bf, 0}});
    {
        std::lock_guard l(mm);
        marks.push_back({at, b.bpm, b.beats, b.info, timeline, cue, startKey, revision});
        while (marks.size() > 64) marks.pop_front();
        for (auto& s : strikesOf(b)) strikes.push_back({at + (int64_t)std::llround(s.beat * bf + s.ms * .001 * sr), s});
        while (strikes.size() > 1500) strikes.pop_front();
    }
    if (onBar) onBar(b, at);
    nextBar += b.beats * bf;
}

// Words go on across the bars. Every bar only says where they are by now, so a jump into the middle of a song finds them, too.
void Engine::speak(const Note& n, int delay) {
    Channel& c = ch[n.channel];
    if (!c.data) c.data = store.get(c.bank);
    if (!c.data) return;
    if (const float front = dbToGain(n.front); c.quiet >= 40) c.front.jump(front);
    else c.front.to(front, .05f * (float)sr);
    Voice* place = nullptr;
    for (auto& x : voices) {
        if (!x.active) { if (!place || place->active) place = &x; continue; }
        if (x.channel == n.channel && x.outgoing == n.outgoing) {
            if (x.goesOn(n, delay)) { x.follow(n, delay); return; }
            x.release(.05f);
        }
        if (!place || (place->active && x.level < place->level)) place = &x;
    }
    if (!place) return;
    place->start(n, *c.p, c.data, 0, delay, (float)sr, combine(age, (uint64_t)n.channel));
    place->age = ++age;
}

void Engine::start(const Note& n, int delay, uint32_t take) {
    Channel& c = ch[n.channel];
    const Patch& p = *c.p;
    if (std::exchange(c.guest, n.guest) != n.guest && c.quiet >= 40) c.known = false;
    if (p.kind == Kind::Words) { speak(n, delay); return; }
    Note v = n;
    int part = n.channel / 2;
    v.bend += c.tune;
    v.under = c.under;
    if (const int k = (int)std::lround(n.key); c.strokes >= 0) {
        if (part == CKick && (k == 35 || k == 36)) v.shape = &strokesAt(c.strokes).kick;
        if (part == CSnare && k >= 38 && k <= 40) v.shape = &strokesAt(c.strokes).snare;
        if (part == CHats && (k == 42 || k == 44 || k == 46 || k == 47)) { v.shape = &strokesAt(c.strokes).hats; v.steady = k > 44; }
    }
    if (part == CKick) { duckT = -(float)delay / (float)sr; duckLen = clampf((float)(beatFrames / sr) * mix.duckBeats, 0.10f, 0.42f); }
    int count = 0;
    Voice* free = nullptr;
    Voice* weakest = nullptr;
    Voice* old = nullptr;
    for (auto& x : voices) {
        if (!x.active) { if (!free) free = &x; continue; }
        float weight = x.level * (x.released() ? 0.25f : 1.f) * (x.channel / 2 == CVoice ? 60.f : x.channel / 2 == CBass || x.channel / 2 == CLead || x.channel / 2 == CKick ? 4.f : 1.f);
        float ww = weakest ? weakest->level * (weakest->released() ? 0.25f : 1.f) * (weakest->channel / 2 == CVoice ? 60.f : weakest->channel / 2 == CBass || weakest->channel / 2 == CLead || weakest->channel / 2 == CKick ? 4.f : 1.f) : 1e9f;
        if (weight < ww) weakest = &x;
        if (x.channel != n.channel || x.outgoing != n.outgoing) continue;
        if (part == CHats && (x.key == 46 || x.key == 47) && (n.key == 42 || n.key == 44)) x.release(0.03f);
        if (p.mono) {
            if (p.glide > 0 && v.slide == 0 && !x.released() && x.age + 1 >= age) { v.slide = clampf((float)x.key - n.key, -12, 12); v.slideTime = p.glide * 1.6f; }
            // A slow bow or breath starts ahead of the beat. Carry the
            // preceding note through its attack on connected phrases.
            float overlap = c.data && c.data->lead > 0.012f ? c.data->lead * 0.85f : 0;
            x.handoff(std::min(0.05f + overlap + 0.075f * n.legato, p.r + 0.045f * n.legato),
                      overlap * n.legato);
            continue;
        }
        if (x.key == (int)std::lround(n.key) && part > CPerc) x.release(0.08f);
        if (!x.released()) { count++; if (!old || x.age < old->age) old = &x; }
    }
    if (count >= p.poly && old) old->release(0.06f);
    Voice* t = free ? free : weakest;
    if (!t) return;
    if (p.kind == Kind::Sample && !c.data) c.data = store.get(c.bank);
    uint64_t seed = combine(age, (uint64_t)n.channel * 991 + (uint64_t)(n.key * 16));
    if (p.amp > 0 && !p.mono) {                             // rhythm guitars are played twice, one take on each side
        Rng r(seed);
        Note w = v;
        v.pan = -1; w.pan = 1;
        v.vel *= 0.93f + 0.07f * r.f();
        w.vel *= 0.93f + 0.07f * r.f();
        w.bend = r.range(-0.05f, 0.05f);
        v.bend = r.range(-0.03f, 0.03f);
        t->start(v, p, c.data, take, delay + (int)(r.range(0, 0.006f) * (float)sr), (float)sr, seed);
        t->age = ++age;
        for (auto& x : voices) if (!x.active) { x.start(w, p, c.data, take + 1, delay + (int)(r.range(0.002f, 0.014f) * (float)sr), (float)sr, seed + 1); x.age = age; break; }
        return;
    }
    t->start(v, p, c.data, take, delay, (float)sr, seed);
    t->age = ++age;
}

void Engine::releaseOld(int64_t at) {
    // Composition runs ahead of playback. New notes may start early and old
    // notes may still be queued, so identify them by insertion order, not time.
    firstIncoming = order;
    releaseAt = at;
    for (auto& v : voices) if (v.active) v.outgoing = true;
}

void Engine::block() {
    if (nextBar - (double)pos < 0.42 * sr) compose();
    int64_t end = pos + kBlock;
    while (!queue.empty() && queue.top().frame < end) {
        Pending e = queue.top();
        queue.pop();
        e.n.outgoing = e.order < firstIncoming;
        if (e.n.outgoing && e.frame >= releaseAt) continue;
        if (ch[e.n.channel].p) start(e.n, (int)std::max<int64_t>(0, e.frame - pos), e.take);
    }
    if (releaseAt >= 0 && releaseAt < end) {
        for (auto& v : voices) if (v.active && v.outgoing) v.retire();
        releaseAt = -1;
    }
    for (size_t i = 0; i < changes.size();) {
        if (changes[i].frame >= end) { i++; continue; }
        Channel& c = ch[changes[i].chan];
        if (changes[i].kind == AutoKind::Cut) c.cut.to(changes[i].value, changes[i].frames);
        else if (changes[i].kind == AutoKind::Gain) { if (c.p) c.gain.to(dbToGain(changes[i].value + patchTrim((int)(c.p - &patches()[0]))), changes[i].frames); }
        else if (changes[i].kind == AutoKind::Wobble) { c.wobRate = changes[i].value; c.wobDepth = changes[i].frames; }
        changes.erase(changes.begin() + (long)i);
    }
    while (!mixes.empty() && mixes.front().first < end) { mix = mixes.front().second; mixes.erase(mixes.begin()); if (decayNow < 0) for (int k = 0; k < MixCount; k++) mixNow[k] = mix.v[k]; }
    while (!tempi.empty() && tempi.front().first < end) { barStart = (double)tempi.front().first; beatFrames = tempi.front().second.first; tempi.erase(tempi.begin()); }

    float f = (float)sr, glide = 1 - std::exp(-(float)kBlock / (0.6f * f));
    const float follow = decayNow < 0 ? 1.f : glide;
    lowDb += follow * (mix.lowDb - lowDb);
    presenceDb += follow * (mix.presenceDb - presenceDb);
    airDb += follow * (mix.airDb - airDb);
    subDb += follow * (mix.subDb - subDb);
    topDb += follow * (mix.topDb - topDb);
    spreadNow += follow * (mix.spread - spreadNow);
    tapeNow += follow * (mix.tape - tapeNow);
    oldNow += follow * (mix.old - oldNow);
    for (int b = 0; b < 3; b++) pressNow[b] += follow * (mix.press[b] - pressNow[b]);
    aroundNow += follow * (mix.around - aroundNow);
    loopNow += follow * (mix.loop - loopNow);
    // A new genre comes in as loud as the last one was, from its very first beat.
    levelNow += (decayNow < 0 ? 1.f : 1 - std::exp(-(float)kBlock / (0.03f * f))) * (mix.level - levelNow);
    loudNow += follow * (mix.loud - loudNow);
    ringNow += follow * (mix.ring - ringNow);
    for (int k = 0; k < 2; k++) sidesNow[k] += follow * (mix.sides[k] - sidesNow[k]);
    // Every song is levelled before it plays. What the matcher had to do about the last one says nothing about the next one,
    // which would begin far too quiet after a loud one.
    if (mix.levelled && (decayNow < 0 || mix.song != songWho)) agcMeasured = -14.5f, agcDb = 0, agcPower = 0;
    songWho = mix.song;
    if (mix.stage && mix.stage != stageWho) stageWho = mix.stage, stageDb = 0;
    if ((mix.stage != 0) != stageOn) {
        // After a quiet passage the other band comes in a little softer and grows.
        if ((stageOn = !stageOn)) stageEase = clampf(0.45f * (agcMeasured - agcShort), 0, 6);
        kSum = 0, kCount = 0, beforeFaders = afterFaders = 0;
    }
    stageNow += (1 - std::exp(-(float)kBlock / (0.03f * f))) * ((stageOn ? stageDb - stageEase : 0) - stageNow);
    drumAttack += follow * (mix.drumAttack - drumAttack);
    drumRelease += follow * (mix.drumRelease - drumRelease);
    drumColour += follow * (mix.drumColour - drumColour);
    drumRoom += follow * (mix.drumRoom - drumRoom);
    for (int k = 0; k < MixCount; k++) mixNow[k] += glide * (mix.v[k] - mixNow[k]);
    if (std::fabs(mixNow[MDec] - decayNow) > 0.05f) { decayNow = mixNow[MDec]; hall.set(clampf(decayNow, 0.6f, 9.f), lerp(3200, 7800, mixNow[MBright]), 24); }
    echo.set(mix.delayBeats * (float)beatFrames / f, 0.30f + 0.28f * mixNow[MDly], 0.30f + 0.25f * mixNow[MBright]);
    const MixState::Tone desk = toneOf(mixNow[MBright], lowDb, presenceDb, airDb, subDb, topDb);
    const bool turn = (pos / kBlock) % 32 == 0;
    if (turn) {
        // Release before the next subdivision. Keep the attack on a
        // mechanical kick shorter than on picked or acoustic sounds.
        const float releaseMs = mix.clarity ?
            clampf(drumRelease * 1000.f * (float)beatFrames / f, 62.f, 245.f) : 110.f;
        drumGlue.set(f, -12.f, 2.5f, drumAttack, releaseMs, 0);
        // Reuse the same three filters. A change of genre glides at the
        // same rate as the sends, without spending another pass over PCM.
        Biquad* const filters[] = {&tiltLow, &busBody, &tiltHigh, &tiltSub, &tiltTop};
        for (int k = 0; k < 5; ++k) shadeWith(*filters[k], k, f, desk.db[k]);
        // Only the sides pass here. The middle of the record stays as it is.
        if (std::fabs(sidesNow[0]) > .05f || wideMid.on) wideMid.peak(f, 620, sidesNow[0], .42f);
        if (std::fabs(sidesNow[1]) > .05f || wideTop.on) wideTop.shelf(f, 3400, sidesNow[1], true);
        if (oldNow > 1e-4f) { ageTop.lowpass(f, lerp(16500, 4700, oldNow), 0.72f); ageLow.highpass(f, lerp(20, 130, oldNow), 0.62f); }
        // It works on the band as loud as it is going to be, whatever the level of the desk. Otherwise one mix would be
        // flattened by eight decibels and the next one not held together at all. The deep tones do not count, or every kick
        // would push the rest of the band down.
        glue.sieve = 1 - std::exp(-2 * kPi * 110.f / f);
        glue.set(f, -14.5f - 3.f * mixNow[MGlue] - levelNow - agcNow, 1.1f + 1.3f * mixNow[MGlue], 22, 190, 1.5f * mixNow[MGlue]);
    }

    alignas(16) float drum[2][kBlock]{}, body[2][kBlock]{}, bassB[2][kBlock]{}, solo[2][kBlock]{}, front[2][kBlock]{}, mouth[2][kBlock]{}, hallIn[2][kBlock]{}, roomIn[2][kBlock]{}, dlyIn[2][kBlock]{}, wet[2][kBlock]{}, wetD[2][kBlock]{};
    alignas(16) float cb[ChanCount * 2][2][kBlock];
    bool on[ChanCount * 2]{};
    int alive = 0;
    float beatPos = (float)(((double)pos - barStart) / beatFrames);
    (void)beatPos;
    float macro[ChanCount * 2];
    for (int i = 0; i < ChanCount * 2; i++) {
        Channel& c = ch[i];
        float x = c.cut.tick();
        if (c.wobDepth > 0 && c.wobRate > 0) { double ph = std::fmod(((double)pos - barStart) * c.wobRate, 1.0); x *= std::exp2(c.wobDepth * 2.6f * (0.5f - 0.5f * std::cos(2 * kPi * (float)ph)) - c.wobDepth * 1.2f); }
        macro[i] = x;
    }
    for (auto& v : voices) {
        if (!v.active) continue;
        int i = v.channel;
        if (!on[i]) { std::memset(cb[i], 0, sizeof cb[i]); on[i] = true; }
        v.render(cb[i][0], cb[i][1], kBlock, macro[i]);
        alive++;
    }
    playingNow = alive;

    // Both instrument slots and every send follow the same sample ramp.
    // Start an export at the requested mix, without a fade from 100%.
    uint32_t target = levels.load(std::memory_order_relaxed);
    bool first = pos == 0;
    auto ramp = [&](Smooth& s, float gain, float* values) {
        if (first) s.jump(gain);
        else if (gain != s.target) s.to(gain, 0.04f * f);
        float from = s.v, to = s.tick();
        for (int k = 0; k < kBlock; ++k) values[k] = lerp(from, to, (float)(k + 1) / kBlock);
        return from != 1 || to != 1;
    };
    float level[4][kBlock], tail[kBlock];
    // Most sessions stay at unity. Once all ramps have ended, skip
    // building five arrays of ones on every 64-frame block.
    bool custom = false, muteEffects = false;
    if (first || target != 0x64646464u || movingFaders) {
        for (int i = 0; i < 4; ++i)
            custom |= ramp(faders[i], (float)((target >> (8 * i)) & 255) / 100.f, level[i]);
        muteEffects = ramp(effectReturn, target == 0 ? 0.f : 1.f, tail);
        movingFaders = custom || muteEffects;
    }
    // Shares that were moved a moment ago. The bars that are written already get the difference to what they know.
    float leaned[3][4];
    {
        const bool moved = mix.lean != leans_.load(std::memory_order_acquire) && mix.genres[1] >= 0;
        float share[3]{}, all = 0;
        int others = -1;
        for (int who = 0; who < 3; ++who) if (moved && mix.genres[who] >= 0) share[who] = leaning_[(size_t)mix.genres[who]].load(std::memory_order_relaxed), all += share[who], ++others;
        const float soon = 1 - std::exp(-(float)kBlock / (.05f * f));
        static constexpr int kinds[] = {CKick, CVoice, CLead, CComp};
        for (int who = 0; who < 3; ++who) for (int k = 0; k < 4; ++k) {
            const float want = all > 0 && mix.genres[who] >= 0 ? tiltAt(share[who] > 0 ? tiltOf(share[who] / all, others) : -13.f, kinds[k]) - tiltAt(mix.tilt[who], kinds[k]) : 0.f;
            float& db = leanDb[who][k];
            db += soon * (want - db);
            if (std::fabs(want - db) < .01f) db = want;
            leaned[who][k] = db == 0 ? 1.f : dbToGain(db);
        }
    }
    // Only the split-band circuit has a high-passed side signal.
    // Keep every other bass, and the common sub oscillator, centred.
    float growl[kBlock]{}, stage[2][kBlock]{}, ear[2][kBlock]{};
    float before = 0, after = 0, leadPeak = 0;
    for (int i = 0; i < ChanCount * 2; i++) {
        Channel& c = ch[i];
        c.level *= 0.90f;
        if (!c.p) continue;
        if (solo_ && !(solo_ >> (i / 2) & 1)) { c.quiet = 0; continue; }
        if (on[i]) c.quiet = 0;
        else {
            if (++c.quiet > 400) {
                if (c.old && c.quiet > 1500) { c.data.reset(); c.p = nullptr; }
                continue;
            }
            // A rested EQ produces exactly zero from zero. Never skip
            // a delay tail, oscillator phase or compressor release.
            if (c.p->amp <= 0 && c.p->comp <= 0 && c.p->sat <= 0 && c.chorus.mix <= 0 && c.p->trem <= 0 &&
                c.hp.atRest() && c.lowS.atRest() && c.midP.atRest() && c.highS.atRest() &&
                (!c.mixed || std::all_of(std::begin(c.shade), std::end(c.shade), [](const Biquad& q) { return q.atRest(); }))) {
                c.gain.tick();
                continue;
            }
            std::memset(cb[i], 0, sizeof cb[i]);
        }
        float* L = cb[i][0];
        float* R = cb[i][1];
        const Patch& p = *c.p;
        // In a mix everybody keeps the tone he has at home. The desk has one for all of them, so each gets the difference.
        // Nobody hears a third of a decibel, nor the lowest octave of a flute.
        if (turn || !c.known) {
            const bool deep = i / 2 == CKick || i / 2 == CBass || i / 2 == CTimp;
            c.mixed = false;
            for (int k = 0; k < 5; ++k) {
                float want = c.guest < mix.bands && i / 2 != CVoice && (k != 3 || deep) && (k != 4 || i / 2 != CBass) ? clampf(mix.own[c.guest].db[k] - desk.db[k], -12, 12) : 0.f;
                if (std::fabs(want) < .3f) want = 0;
                float& db = c.shaded[k];
                db = c.known && std::fabs(want - db) > .02f ? db + .16f * (want - db) : want;
                if (db != 0 || !c.shade[k].atRest()) shadeWith(c.shade[k], k, f, db), c.mixed = true;
                else c.shade[k].off();
            }
            c.known = true;
        }
        c.hp.run(L, R, kBlock);
        if (p.amp > 0) c.amp.run(L, R, kBlock);
        c.lowS.run(L, R, kBlock); c.midP.run(L, R, kBlock); c.highS.run(L, R, kBlock);
        if (p.sat > 0) c.warmth.run(L, R, kBlock, 1 + 5 * p.sat, 1.f / (1 + 2.2f * p.sat));
        if (p.comp > 0) c.comp.run(L, R, kBlock);
        if (i / 2 == CVoice) c.silk.run(L, R, kBlock, c.near);
        c.chorus.run(L, R, kBlock);
        if (p.trem > 0) {
            for (int k = 0; k < kBlock; k++) { float s = p.trem * std::sin(2 * kPi * c.tremPh) * 0.5f; c.tremPh += p.tremHz / f; if (c.tremPh >= 1) c.tremPh -= 1; L[k] *= 1 - p.trem * 0.4f + s; R[k] *= 1 - p.trem * 0.4f - s; }
        }
        if (c.mixed) for (auto& q : c.shade) q.run(L, R, kBlock);
        int part = i / 2;
        const float* volume = level[levelPart(part)];
        // The level and the place move with every sample. In steps they would tick under a deep, clean tone.
        const float lean = leaned[std::min<int>(c.guest, 2)][part <= CBass || part == CTimp ? 0 : part == CVoice ? 1 : part == CLead || part == CCounter ? 2 : 3];
        const float g0 = c.gain.v * c.lean * c.front.v, g = c.gain.tick() * lean * c.front.tick();
        c.lean = lean;
        float l0 = g0 * c.panL.v, r0 = g0 * c.panR.v, gl = g * c.panL.tick(), gr = g * c.panR.tick();
        float (*bus)[kBlock] = part == CVoice ? mouth : mix.ahead >> i & 1 ? front : part <= CPerc || part == CTimp ? drum : (part == CBass ? bassB : (c.solo || part == CRiser || part == CImpact || part == CTex ? solo : body));
        float rv = c.rev.tick() * (0.35f + 1.3f * mixNow[MRev]), rm = part <= CPerc ? 0.16f * drumRoom : 0.06f, dl = c.dly.tick() * (0.3f + 1.5f * mixNow[MDly]) + mix.echoSend[part];
        if (part == CKick || part == CBass) rm = 0.01f;
        rm += aroundNow * (part == CBass ? 0.12f : 0.36f);
        const bool recorded = p.kind == Kind::Sample && !c.bank.starts_with("syn:");
        const bool orchestral = p.fam == std::string_view("strings") || p.fam == std::string_view("wind") ||
                                p.fam == std::string_view("brass") || p.fam == std::string_view("sax");
        // Dry sampled solos sit by the microphones. Give the supporting
        // players and the snare more reflected sound. Keep the low end
        // and drum machines out of the room microphones.
        const float distance = !recorded || part == CKick ? 0.f :
            orchestral ? (c.solo ? 0.52f : 0.74f) :
            part == CBass ? 0.07f : part == CSnare ? 0.43f :
            part <= CPerc ? 0.23f : p.amp > 0 ? 0.19f : 0.44f;
        float hallS = part <= CPerc ? rv * 0.7f : rv, pk = 0;
        const bool leads = mix.ahead >> i & 1;
        if (mix.ahead && (leads || bus == body || bus == drum)) {
            float* to = ear[leads ? 0 : 1];
            for (int k = 0; k < kBlock; ++k) to[k] += L[k] * gl + R[k] * gr;
        }
        if (kOnly && (kOnly == 'g' ? !c.guest : kOnly == 'b' ? c.guest != 0 : c.guest != kOnly - '0')) l0 = r0 = gl = gr = 0;   // it still counts, but nobody hears it
        const float rise = (gl - l0) / kBlock, turn = (gr - r0) / kBlock;
        for (int k = 0; k < kBlock; k++) {
            float a = L[k] * (l0 + rise * (float)(k + 1)), b = R[k] * (r0 + turn * (float)(k + 1));
            before += a * a + b * b;
            if (custom) {
                a *= volume[k]; b *= volume[k];
                after += a * a + b * b;
            }
            pk = std::max(pk, std::fabs(a) + std::fabs(b));
            bus[0][k] += a; bus[1][k] += b;
            stage[0][k] += a * distance; stage[1][k] += b * distance;
            if (part == CBass && p.circuit == BassCircuit::Neuro) growl[k] += 0.5f * (a - b);
            hallIn[0][k] += a * hallS; hallIn[1][k] += b * hallS;
            roomIn[0][k] += a * rm; roomIn[1][k] += b * rm;
            dlyIn[0][k] += a * dl; dlyIn[1][k] += b * dl;
        }
        c.level = std::max(c.level, pk);
        if (c.solo) leadPeak = std::max(leadPeak, pk);
    }

    if (mix.ahead || making > 1e-3f) {
        // A guest or a voice among loud guitars would drown. The middle of the band steps back by as much as it covers
        // them, not more, and only while they sound.
        earLow.run(ear[0], ear[1], kBlock); earHigh.run(ear[0], ear[1], kBlock);
        float heard = 0, cover = 0;
        for (int k = 0; k < kBlock; ++k) heard += ear[0][k] * ear[0][k], cover += ear[1][k] * ear[1][k];
        auto near = [&](float seconds) { return 1.f - std::exp(-(float)kBlock / (f * seconds)); };
        aheadNow += (heard / kBlock - aheadNow) * near(heard / kBlock > aheadNow ? .02f : .35f);
        coverNow += (cover / kBlock - coverNow) * near(.15f);
        const float need = mix.ahead && aheadNow > 1e-8f ? clampf(mix.clear - 10 * std::log10(aheadNow / (coverNow + 1e-10f)), 0, 15) / 15 : 0.f;
        const float was = making;
        making += (need - making) * near(need > making ? .05f : .3f);
        float back[2][kBlock], kit[2][kBlock];
        std::memcpy(back, body, sizeof back);
        std::memcpy(kit, drum, sizeof kit);
        pocketBand.run(back[0], back[1], kBlock);
        pocketKit.run(kit[0], kit[1], kBlock);
        for (int k = 0; k < kBlock; ++k) {
            const float t = lerp(was, making, (float)(k + 1) / kBlock), up = 1 + 1.3f * t;       // up to seven decibels
            for (int c = 0; c < 2; ++c) {
                body[c][k] = lerp(body[c][k], back[c][k], t);
                drum[c][k] = lerp(drum[c][k], kit[c][k], t);
                solo[c][k] += front[c][k] * up;
                if (mix.ahead >> (2 * CVoice) & 3) mouth[c][k] *= up;
            }
        }
    }
    if (mix.clarity) {
        // Keep the fundamentals in the direct sound. Free up a little
        // space in the backing only while the melody is actually playing.
        hallCut.run(hallIn[0], hallIn[1], kBlock);
        roomCut.run(roomIn[0], roomIn[1], kBlock);
        echoCut.run(dlyIn[0], dlyIn[1], kBlock);
        float filtered[2][kBlock];
        std::memcpy(filtered, body, sizeof filtered);
        backingEq.run(filtered[0], filtered[1], kBlock);
        float focus = clamp01(leadPeak * 9.f);
        float prev = leadFocus;
        float seconds = focus > prev ? 0.018f : 0.24f;
        leadFocus += (focus - prev) * (1.f - std::exp(-kBlock / (f * seconds)));
        for (int k = 0; k < kBlock; ++k) {
            float t = lerp(prev, leadFocus, (float)(k + 1) / kBlock);
            for (int c = 0; c < 2; ++c) body[c][k] = lerp(body[c][k], filtered[c][k], t);
        }
    }

    chest.run(bassB[0], bassB[1], kBlock);
    // The kick makes room for itself.
    float depth = clamp01(mixNow[MSide]) * clamp01(faders[BandDrums].v);
    float d0 = duck;
    duckT += (float)kBlock / f;
    float x = duckT < 0 ? 1.f : duckT / duckLen;
    float shape = x >= 1 ? 0.f : (duckT < 0.004f ? std::max(0.f, duckT / 0.004f) : (1 - x) * (1 - x) * (1 + 0.6f * x));
    duck = 1 - depth * 0.85f * clamp01(shape);
    drumGlue.run(drum[0], drum[1], kBlock);
    // Match small-signal gain while varying the way peaks round off.
    const float pushKit = 1.25f + drumColour, backKit = 1.15f / pushKit;
    for (auto& side : drum) for (float& sample : side)
        sample = backKit * fastTanh(pushKit * sample);
    echo.run(dlyIn[0], dlyIn[1], wetD[0], wetD[1], kBlock);
    for (int k = 0; k < kBlock; k++) { hallIn[0][k] += wetD[0][k] * 0.18f; hallIn[1][k] += wetD[1][k] * 0.18f; }
    hall.run(hallIn[0], hallIn[1], wet[0], wet[1], kBlock);
    room.run(roomIn[0], roomIn[1], wet[0], wet[1], kBlock);
    walls.run(stage[0], stage[1], wet[0], wet[1], kBlock);
    if (muteEffects) for (int c = 0; c < 2; ++c) for (int k = 0; k < kBlock; ++k) {
        wet[c][k] *= tail[k];
        wetD[c][k] *= tail[k];
    }
    float wide = 0.95f + 0.75f * mixNow[MWide], drive = mixNow[MDrive];
    float around[kBlock]{};
    if (spreadNow > 1e-4f) {
        for (int k = 0; k < kBlock; k++) around[k] = 0.5f * (body[0][k] + body[1][k]);
        spread.run(around, kBlock);
    }
    float lo = 0, mi = 0, record[2][kBlock];
    const bool sampled = loopNow > 1e-4f;
    for (int k = 0; k < kBlock; k++) {
        float d = lerp(d0, duck, (float)(k + 1) / kBlock), db = 1 - (1 - d) * 0.8f, ds = 1 - (1 - d) * 0.35f, dw = 1 - (1 - d) * 0.7f;
        float mL = body[0][k] * d + (wet[0][k] + wetD[0][k]) * dw, mR = body[1][k] * d + (wet[1][k] + wetD[1][k]) * dw;
        float mid = 0.5f * (mL + mR), side = 0.5f * (mL - mR) * wide + spreadNow * d * around[k];
        float bs = 0.5f * (bassB[0][k] + bassB[1][k]) * db;
        if (sampled) {
            record[0][k] = mid + side + solo[0][k] * ds;
            record[1][k] = mid - side + solo[1][k] * ds;
            buf[0][k] = growl[k] * db + bs + drum[0][k];
            buf[1][k] = -growl[k] * db + bs + drum[1][k];
        } else {
            buf[0][k] = mid + side + growl[k] * db + solo[0][k] * ds + bs + drum[0][k];
            buf[1][k] = mid - side - growl[k] * db + solo[1][k] * ds + bs + drum[1][k];
        }
        lo = std::max(lo, std::fabs(bs) + std::fabs(drum[0][k]) * 0.5f);
        mi = std::max(mi, std::fabs(mid));
    }
    if (sampled) {
        sampler.run(record[0], record[1], kBlock, loopNow);
        for (int c = 0; c < 2; ++c) for (int k = 0; k < kBlock; ++k) buf[c][k] += record[c][k];
    }
    for (int k = 0; k < kBlock; ++k) { const float ds = 1 - (1 - lerp(d0, duck, (float)(k + 1) / kBlock)) * 0.35f; mouth[0][k] *= ds; mouth[1][k] *= ds; }
    // Big speakers play everything. Nothing below the lowest note leaves the desk, it would only shake the cones and take
    // room from the music, and the deep bass stays in the middle, so that both boxes push together.
    rumble.run(buf[0], buf[1], kBlock);
    {
        float side[kBlock];
        for (int k = 0; k < kBlock; ++k) { const float m = 0.5f * (buf[0][k] + buf[1][k]); side[k] = 0.5f * (buf[0][k] - buf[1][k]); buf[0][k] = m; }
        centre.run(side, kBlock, 0);
        wideMid.run(side, kBlock, 0); wideTop.run(side, kBlock, 0);
        for (int k = 0; k < kBlock; ++k) { const float m = buf[0][k]; buf[0][k] = m + side[k]; buf[1][k] = m - side[k]; }
    }
    tiltLow.run(buf[0], buf[1], kBlock); busBody.run(buf[0], buf[1], kBlock); tiltHigh.run(buf[0], buf[1], kBlock);
    tiltSub.run(buf[0], buf[1], kBlock); tiltTop.run(buf[0], buf[1], kBlock);
    if (ringNow > 1e-3f) {
        // On a record something always rings on between two strokes of a cymbal, and it comes from everywhere. Without it they
        // stand alone in the middle of complete silence: a rattle rather than a band.
        alignas(16) float in[2][kBlock], tail[2][kBlock]{};
        for (int c = 0; c < 2; ++c) for (int k = 0; k < kBlock; ++k) in[c][k] = buf[c][k] + 0.5f * mouth[c][k];
        ringCut.run(in[0], in[1], kBlock);
        ring.run(in[0], in[1], tail[0], tail[1], kBlock);
        for (int c = 0; c < 2; ++c) for (int k = 0; k < kBlock; ++k) buf[c][k] += 1.6f * ringNow * tail[c][k];
    }
    // The words have a tone of their own. What makes the band dark or bright is not meant for them.
    for (int c = 0; c < 2; ++c) for (int k = 0; k < kBlock; ++k) buf[c][k] += mouth[c][k];
    if (oldNow > 1e-4f) {
        // One microphone, one groove: the sides move in and both ends of the spectrum fall away.
        float aged[2][kBlock];
        const float side = 0.5f * (1 - 0.94f * oldNow), blend = std::min(1.f, 5 * oldNow);
        for (int k = 0; k < kBlock; ++k) {
            const float m = 0.5f * (buf[0][k] + buf[1][k]), s = side * (buf[0][k] - buf[1][k]);
            aged[0][k] = buf[0][k] = m + s; aged[1][k] = buf[1][k] = m - s;
        }
        ageLow.run(aged[0], aged[1], kBlock); ageTop.run(aged[0], aged[1], kBlock);
        for (int c = 0; c < 2; ++c) for (int k = 0; k < kBlock; ++k) buf[c][k] = lerp(buf[c][k], aged[c][k], blend);
    }
    tape.run(buf[0], buf[1], kBlock, tapeNow);
    press.run(buf[0], buf[1], kBlock, pressNow);

    // Loudness: every style ends up equally loud, slowly enough that quiet parts stay quiet.
    float kb[2][kBlock];
    std::memcpy(kb, buf, sizeof kb);
    kLow.run(kb[0], kb[1], kBlock); kHigh.run(kb[0], kb[1], kBlock);
    for (int k = 0; k < kBlock; k++) kSum += kb[0][k] * kb[0][k] + kb[1][k] * kb[1][k];
    beforeFaders += before;
    afterFaders += custom ? after : before;
    if (++kCount >= (int)(0.4f * f / kBlock)) {
        // Undo the faders' change in dry power for the loudness detector
        // only. Cap the correction at the dry difference so an echo left
        // ringing over a nearly muted band cannot multiply the estimate.
        if (afterFaders > 0) kSum += (beforeFaders - afterFaders) * std::min(1.0, kSum / afterFaders);
        beforeFaders = afterFaders = 0;
        float lufs = -0.691f + 10 * std::log10((float)(kSum / (kCount * kBlock)) + 1e-9f) + levelNow;
        kSum = 0; kCount = 0;
        if (stageOn) {
            // Not the usual band, so its own measure stays as it is. This one is matched faster and remembered for its next visit.
            stageEase = std::max(0.f, stageEase - 0.5f);
            if (lufs > agcMeasured - 11 && !solo_) stageDb = clampf(stageDb + clampf(agcMeasured + 0.3f - lufs - stageDb, -0.7f, 0.35f), -7, 6);
            agcShort += 0.35f * (lufs + stageDb - agcShort);
        } else if (lufs > -55) {
            bool fresh = agcMeasured <= -19.99f && pos < 2 * sr;
            // One beat says little. What counts are the last two seconds, or a band that leaves room between its strokes
            // would pass for a loud one and end up quieter than all the others.
            const float power = std::pow(10.f, lufs / 10);
            agcPower += (agcPower > 0 ? 0.22f : 1.f) * (power - agcPower);
            if (mix.levelled) lufs = 10 * std::log10(agcPower);
            // A deliberate break is a poor estimate of the band's level.
            // Keep overload protection, but don't turn up a returning kick.
            // The same goes for any quiet passage: whoever turns it up is far too loud when everybody is back.
            if (!mix.breakdown || lufs > agcMeasured)
                agcMeasured += (lufs > agcMeasured ? 0.10f : mix.levelled && lufs < agcMeasured - 4 ? 0.003f : 0.022f) * (lufs - agcMeasured);
            if (fresh) agcMeasured = std::max(agcMeasured, lufs);
            float wantDb = clampf(-14.5f - agcMeasured, -12, mix.levelled ? 5 : 9);
            if (!solo_) agcDb += clampf(wantDb - agcDb, -0.22f, mix.breakdown ? 0.f : 0.10f);   // parts keep their proportions when a tool listens to them alone
            // A drop after a quiet build may come in above the band, but nobody should have to reach for the volume.
            agcShort += (mix.levelled ? 1.f : 0.35f) * (lufs - agcShort);
            if (mix.levelled && !solo_) agcDb -= clampf(agcShort + agcDb + 11.6f, 0, 0.8f);
        }
    }
    // Let written dynamics survive level matching. Smooth across the
    // downbeat and keep the result inside the master limiter.
    if (first) expressionDb = mix.expressionDb;
    else expressionDb += 5 * glide * (mix.expressionDb - expressionDb);
    // The measure above speaks up every 400 ms. What it wants arrives smoothly, or each word of it would tick in the bass.
    agcNow = first ? agcDb : agcNow + (1 - std::exp(-(float)kBlock / (0.06f * f))) * (agcDb - agcNow);
    const float g = dbToGain(agcNow + expressionDb + levelNow + stageNow), g0 = first ? g : outNow, push = 1 + 0.9f * drive, back = 1.f / (1 + 0.6f * drive);
    const float whole = dbToGain(loudNow), whole0 = first ? whole : wholeNow;
    outNow = g, wholeNow = whole;
    glue.run(buf[0], buf[1], kBlock);
    for (auto& side : buf) for (int k = 0; k < kBlock; ++k) side[k] *= lerp(g0, g, (float)(k + 1) / kBlock);
    // Only music that wants to be rough goes through a bent curve. A piano or a choir leaves the desk as it was played.
    if (drive > 1e-3f) for (auto& side : buf) for (float& y : side) y = lerp(y, 1.12f * fastTanh(y * push) * back, 0.55f * drive);
    // A record leaves louder than the desk worked, a loud genre louder than a quiet one.
    for (auto& side : buf) for (int k = 0; k < kBlock; ++k) side[k] *= lerp(whole0, whole, (float)(k + 1) / kBlock);
    limiter.run(buf[0], buf[1], kBlock);
    for (int k = 0; k < kBlock; k++) { out[2 * k] = buf[0][k]; out[2 * k + 1] = buf[1][k]; }

    for (int i = 0; i < ChanCount; i++) acc.chan[i] = std::max(acc.chan[i], std::max(ch[2 * i].level, ch[2 * i + 1].level) * g);
    acc.low = std::max(acc.low, lo * g); acc.mid = std::max(acc.mid, mi * g);
    if (++accBlocks >= 12) {
        acc.frame = pos + kBlock;
        std::lock_guard l(mm);
        meters[meterAt] = acc;
        meterAt = (meterAt + 1) % meters.size();
        acc = Meter();
        accBlocks = 0;
    }
    pos = end;
}

void Engine::render(float* o, int frames) {
    // A prepared genre selection can interrupt even a very slow bar.
    // Never rewind past early attacks, mix changes or a published mark
    // for the next bar. Ordinary playback keeps its original block clock.
    if (frames > 0 && composed && tempi.empty() && promptSwitch.load(std::memory_order_relaxed))
        compose(true);
    while (frames > 0) {
        if (used >= have) { block(); have = kBlock; used = 0; }
        int n = std::min(frames, have - used);
        std::memcpy(o, out + 2 * used, sizeof(float) * 2 * (size_t)n);
        used += n; o += 2 * n; frames -= n;
    }
}

}  // namespace mg
