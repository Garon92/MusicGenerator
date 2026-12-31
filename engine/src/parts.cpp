// What the players do in one bar: drums, bass, chords, melody and effects.
#include "players.h"

namespace mg {

// ---------------------------------------------------------------- shared

void Composer::note(BarOut& o, int chan, float beat, float dur, float key_, float vel, float ms) {
    const Slot& s = slots[chan];
    if (!s.on || vel <= 0.02f || dur <= 0) return;
    Rng r(combine(combine(pieceSeed, (uint64_t)(sec * 1000 + (size_t)bar)), (uint64_t)(o.notes.size() * 31 + (size_t)chan)));
    bool drum = chan <= CPerc;
    NoteOut n;
    n.beat = warp(beat);
    n.dur = std::max(0.02f, warp(beat + dur) - n.beat);
    n.ch = chan * 2 + s.side;
    n.key = key_;
    // Both the written part and a guest's reply use the same two
    // symbols. The open tabla strokes in perc.mgi start on A.
    if (chan == CPerc && (key_ == 100 || key_ == 110))
        n.key = (key_ == 100 ? 94 : 106) + mod(key - 9, 12);
    n.vel = clampf(vel + r.gauss() * (0.02f + 0.05f * spec.hum), 0.05f, 1.f);
    // Keep the original velocities through all score decisions. Players
    // replace most of the independent scatter with deliberate accents.
    float spread = drum ? 5.f : 9.f;
    if (generation >= PlayerGeneration && s.patch >= 0 && played(patches()[s.patch], s.bank, chan)) {
        n.scatter = n.vel - clampf(vel, 0.05f, 1.f);
        spread *= 0.28f;
    }
    n.ms = ms + r.gauss() * spec.hum * spread;
    if (chan == CSnare) n.ms += spec.lay * 0.6f;
    if (chan == CBass) n.ms += spec.lay * 0.35f;
    if (chan == CLead) n.ms += spec.lay * 0.9f;
    if (chan == CComp || chan == CComp2) n.ms += spec.lay * 0.5f;
    if (chan == CComp || chan == CComp2 || chan == CArp || chan == CPad) n.pan = clampf((key_ - 64.f) / 26.f, -1, 1) * 0.55f * spec.mix[MWide];   // low strings left, high right
    if (chan == CPerc) n.pan = (float)((int)key_ * 37 % 11 - 5) / 9.f;
    if (chan == CCym) n.pan = key_ == 50 ? 0.45f : (key_ == 45 ? 0.05f : (key_ == 41 ? -0.45f : (key_ == 57 ? -0.4f : 0.35f)));
    o.notes.push_back(n);
}

static float offbeat(const Pattern& p) {
    float a = 0, n = 0;
    for (auto& b : p.bars) for (auto& s : b.steps) if (s.c != '.' && s.c != '-') { float x = s.pos - std::floor(s.pos); a += x < 0.01f ? 0.f : (std::fabs(x - 0.5f) < 0.01f ? 0.5f : 1.f); n++; }
    return n > 0 ? a / n : 0;
}

const Pattern& Composer::pickPattern(const std::vector<Pattern>& v, uint64_t seed, float target) const {
    Lottery l(seed);
    for (auto& p : v) {
        float w = 1;
        if (p.raw.rfind("walk", 0) != 0) {
            float n = (float)p.notes() / (float)std::max<size_t>(1, p.bars.size());
            w = std::exp(-std::fabs(n - target) / 5.f);
            float off = offbeat(p);
            if (have.rhythm == Steady) w *= std::exp(-3.f * off);
            if (have.rhythm == Syncopated) w *= std::exp(3.f * off);
        }
        if (p.metre != 4) w *= p.metre == metre ? 30.f : 0.f;
        l.add(hashStr(p.raw), w);
    }
    return v[(size_t)std::max(0, l.winner)];
}

// The pattern of a section. Since LineUpGeneration hardly ever the one that the piece before had there.
const Pattern& Composer::nextPattern(const std::vector<Pattern>& v, char letter, uint64_t salt, float target) const {
    if (generation < LineUpGeneration) return pickPattern(v, combine(combine(pieceSeed, (uint64_t)letter), salt), target);
    // How busy a bar is meant to be changes on the way. Which draw counts must not, or the player would jump between two patterns.
    return pickPattern(v, another(combine((uint64_t)letter, salt), [&](uint64_t seed) { return &pickPattern(v, seed, 6); }), target);
}

std::vector<Composer::Ev> Composer::events(const Pattern& p, int b, float stretch) const {
    std::vector<Ev> out;
    if (p.bars.empty()) return out;
    auto put = [&](const Bar& src, float from, float to, float scale, float shift) {
        for (size_t i = 0; i < src.steps.size(); i++) {
            const Step& s = src.steps[i];
            if (s.pos < from - 0.001f || s.pos >= to - 0.001f || s.c == '.' || s.c == '-') continue;
            float d = s.len;
            for (size_t k = i + 1; k < src.steps.size() && src.steps[k].c == '-'; k++) d += src.steps[k].len;
            float at = (s.pos - from) * scale + shift;
            if (at < beats - 0.001f) out.push_back({at, d * scale, s.c});
        }
    };
    int n = (int)p.bars.size();
    // The DnB hat pattern in the original book ends with a stray "|k:x".
    // Ignore this incomplete bar before folding the pattern to another
    // tempo. Old recordings still play the tail exactly as it was written.
    if (generation >= DrumGeneration && n > 1 && p.raw.ends_with("|k:x")) --n;
    if (stretch > 1.5f && metre == 4) { const Bar& s = p.bars[(size_t)((b / 2) % n)]; float h = s.beats / 2; put(s, (float)(b % 2) * h, (float)(b % 2 + 1) * h, 2, 0); return out; }
    if (stretch < 0.7f && metre == 4) { for (int k = 0; k < 2; k++) { const Bar& s = p.bars[(size_t)((b * 2 + k) % n)]; put(s, 0, s.beats, 0.5f, (float)k * 2); } return out; }
    const Bar& s = p.bars[(size_t)(b % n)];
    for (float at = 0; at < beats - 0.01f; at += s.beats) put(s, 0, std::min(s.beats, beats - at), 1, at);
    return out;
}

void Composer::personal(std::vector<Ev>& ev, Role role, char letter) const {
    float amount = 0.10f + 0.30f * spec.variety;
    Rng q(combine(combine(pieceSeed, 900 + (uint64_t)role), (uint64_t)letter));
    int swapOf[10];                                              // broken chords start on other notes of the chord
    for (int i = 0; i < 10; i++) swapOf[i] = i;
    if (q.chance(0.75f)) { int by = q.i(3); bool flip = q.chance(0.4f); for (int i = 1; i <= 4; i++) { int x = flip ? 5 - i : i; swapOf[i] = (x - 1 + by) % 4 + 1; } }
    std::vector<Ev> out;
    for (size_t i = 0; i < ev.size(); i++) {
        Ev e = ev[i];
        Rng r(combine(combine(pieceSeed, 1000 + (uint64_t)role * 50 + (uint64_t)letter), (uint64_t)std::lround(e.pos * 24)));   // the same place changes the same way in every bar
        float inBeat = std::fmod(e.pos, 1.f);
        bool strong = e.pos < 0.01f || (inBeat < 0.01f && e.c == 'X');
        float before = i ? e.pos - ev[i - 1].pos : e.pos, after = (i + 1 < ev.size() ? ev[i + 1].pos : beats) - e.pos;
        if (isdigit(e.c)) {
            // Bass digits name chord degrees, not positions in an arpeggio.
            if ((role != RBass || generation < EnsembleGeneration) && e.c >= '1' && e.c <= '4')
                e.c = (char)('0' + swapOf[e.c - '0']);
        } else if (!strong && ev.size() > 2) {
            if (r.chance(amount * 0.45f)) { if (!out.empty() && r.chance(0.5f)) out.back().dur += e.dur; continue; }                // leave it out
            if (inBeat < 0.01f && before > 0.45f && r.chance(amount * 0.5f)) { e.pos -= before >= 0.99f && spec.s16 < 0.05f ? 0.5f : 0.25f; e.dur += 0.25f; if (!out.empty()) out.back().dur = std::min(out.back().dur, e.pos - out.back().pos); }  // come early
        }
        if (role == RBass) {
            if ((e.c == '5' || e.c == '7' || e.c == '3' || e.c == 'O') && r.chance(amount * 0.8f)) { static const char alt[] = "R5O73a"; e.c = alt[r.i(6)]; }
        }
        out.push_back(e);
        if (!isdigit(e.c) && std::strchr("XxRr", e.c) && after >= 0.74f && e.dur < 0.5f && r.chance(amount * 0.35f)) { Ev x = e; x.pos += after >= 0.99f ? 0.5f : 0.25f; x.c = role == RBass ? (r.chance(0.6f) ? 'r' : '5') : (e.c == 'r' ? 'r' : 'o'); out.push_back(x); }
    }
    ev = out;
}

// ---------------------------------------------------------------- drums

static float hit(char c, Rng& r) {
    switch (c) {
        case 'X': return 0.93f; case 'x': return 0.72f; case 'o': return 0.40f; case '?': return r.chance(0.45f) ? 0.5f : 0.f;
        default: return c >= '1' && c <= '9' ? (float)(c - '0') / 9.f : 0.f;
    }
}

void Composer::drums(BarOut& o) {
    auto& st = book();
    Section& S = form[sec];
    char L = S.letter;
    int level = intensity < 0.30f ? 0 : (intensity < 0.60f ? 1 : (intensity < 0.93f ? 2 : 3));
    if (spec.pianoPop && !spec.locked[BandDrums]) level = std::min(level, 1);
    bool lastBar = bar == S.bars - 1, phraseEnd = (bar + 1) % 8 == 0;
    size_t first = o.notes.size();
    Rng r(combine(combine(pieceSeed, 4000 + (uint64_t)sec), (uint64_t)bar));

    auto choose = [&](const std::vector<Groove>& g, uint64_t salt) -> const Groove* {
        int best = 99;
        for (auto& x : g) best = std::min(best, std::abs(x.level - level) * 2 + (x.level > level));
        std::vector<const Groove*> c;
        for (auto& x : g) if (std::abs(x.level - level) * 2 + (x.level > level) == best) c.push_back(&x);
        if (c.empty()) return nullptr;
        auto draw = [&](uint64_t seed) {
            Lottery l(seed);
            for (size_t i = 0; i < c.size(); i++) l.add(i + 1, 1);
            return c[(size_t)l.winner];
        };
        const uint64_t letter = (uint64_t)(L == 'd' ? 'b' : L);
        return draw(generation >= LineUpGeneration ? another(combine(letter, salt), draw) : combine(combine(pieceSeed, letter), salt));
    };
    enum G { GK, GS, GH, GC };
    auto group = [](int k) { return k == 36 ? GK : (k == 38 || k == 39 || k == 37 || k == 40 ? GS : (k == 49 || k == 57 || k == 41 || k == 45 || k == 50 ? GC : GH)); };
    bool phrasing = generation >= DrumGeneration;
    auto play = [&](int k, float at, float v, float ms = 0) {
        int chan = CKick;
        switch (group(k)) { case GK: chan = CKick; break; case GS: chan = CSnare; break; case GH: chan = CHats; break; case GC: chan = CCym; break; }
        if (k == 139) k = 39;
        else if (k == 39 && slots[CSnare].bank.rfind("syn:", 0) != 0) chan = CPerc;       // acoustic kits borrow the clap
        if (phrasing && v > 0) {
            // A fill can land on a written hit. Keep a single stroke, and
            // never trigger the closed and open hat simultaneously.
            float t = warp(at);
            for (size_t i = first; i < o.notes.size(); ++i) {
                auto& n = o.notes[i];
                if (n.ch / 2 != chan || std::fabs(n.beat - t) >= 0.001f) continue;
                bool hat = (k == 42 || k == 46) && (n.key == 42 || n.key == 46);
                if (k != n.key && !hat) continue;
                if (hat && k == 46) n.key = 46;
                n.vel = std::max(n.vel, std::min(v, 1.f));
                return;
            }
        }
        note(o, chan, at, 0.4f, (float)k, v, ms);
    };
    float loud = 0.86f + 0.16f * intensity;
    bool build = L == 'u', groove = !build && !(L == 'e' && bar >= S.bars - 2);

    for (int q = 0; q < 4 && groove; q++) {
        Role role = q == GK ? RKick : (q == GS ? RSnare : (q == GH ? RHats : RKick));
        if (spec.src[role] < 0 || layer[role] <= 0) continue;
        const Style& s = st[(size_t)spec.src[role]];
        const Groove* g = choose(s.grooves, 1);
        if (!g) continue;
        bool roll = q == GH && s.hroll > 0 && slots[CHats].bank.rfind("syn:", 0) == 0;
        const DrumLine* main = nullptr;
        bool open = false;
        if (phrasing) for (auto& ln : g->lines) if (group(ln.key) == q) {
            if (!main || ln.key == 42) main = &ln;
            if (ln.key == 46 && ln.pat.notes() >= 4) open = true;
        }
        for (auto& ln : g->lines) {
            if (group(ln.key) != q) continue;
            if (ln.key == 49 && bar % 4) continue;
            auto ev = phrasing && q != GC ? drumPhrase(s, ln, role, level, &ln == main, open && ln.key == 42) :
                                           events(ln.pat, bar, spec.stretch[role]);
            if (!phrasing && metre != 4 && ln.pat.metre == 4) {                         // original saved pieces
                ev.clear();
                float back = metre == 6 ? 1.5f : (metre == 3 ? 1.f : (metre == 7 ? 2.f : 2.f));
                if (q == GK) { ev.push_back({0, 0.5f, 'X'}); if (level > 1 && metre != 3) ev.push_back({metre == 6 ? 1.25f : back + 1.f, 0.5f, 'o'}); if (metre == 5) ev.push_back({3.f, 0.5f, 'x'}); }
                else if (q == GS) { ev.push_back({back, 0.5f, 'x'}); if (metre == 3) ev.push_back({2, 0.5f, 'o'}); if (metre == 5) ev.push_back({4, 0.5f, 'x'}); if (metre == 7) ev.push_back({3, 0.5f, 'o'}); }
                else if (q == GH) for (float b = 0; b < beats - 0.01f; b += 0.5f) ev.push_back({b, 0.4f, std::fmod(b, metre == 6 ? 1.5f : 1.f) < 0.01f ? 'x' : 'o'});
            }
            for (size_t i = 0; i < ev.size(); ++i) {
                auto& e = ev[i];
                float v = hit(e.c, r) * loud;
                if (e.c == 'o' && q == GS && r.chance(0.3f)) continue;                   // ghost notes breathe
                if (q == GH && level < 2) v *= 0.9f;
                int key = ln.key;
                if (phrasing && q == GH) {
                    if (key == 46 && std::fmod(e.pos, 1.f) != 0.5f && level < 3) key = 42;
                    if (key == 42 && !open && bar % 4 == 3 && e.pos == beats - 0.5f && level && r.chance(spec.variety)) key = 46;
                    if (level >= 2) {
                        if (e.c == 'o') v *= 1.24f;
                        if (e.c == 'x' && std::floor(e.pos) == e.pos) v *= 1.08f;
                    } else if (e.c == 'x' && std::fmod(e.pos, 1.f) != 0 && key == 42) v *= 0.94f;
                }
                if (roll && e.pos >= 1 && r.chance(s.hroll * 0.10f * (0.6f + intensity))) {
                    int n = r.chance(0.5f) ? 3 : (r.chance(0.5f) ? 4 : 2);
                    float span = n == 3 ? 0.5f : (r.chance(0.5f) ? 0.5f : 0.25f);
                    if (phrasing) {
                        float until = i + 1 < ev.size() ? ev[i + 1].pos : beats;
                        span = std::min(span, until - e.pos);
                        n = std::min(n, std::max(1, (int)(span * 8)));
                    }
                    for (int k = 0; k < n; k++) play(phrasing ? 42 : key, e.pos + span * (float)k / (float)n, v * lerp(0.7f, 1.f, (float)k / (float)n));
                    continue;
                }
                play(key, e.pos, v);
            }
        }
        // Original one-bar embellishments in older recordings.
        if (phrasing) continue;
        if (q == GK && level >= 1 && metre == 4 && bar % 4 == 3 && r.chance(0.35f * spec.variety * 2)) play(36, 3.5f, 0.6f * loud);
        if (q == GH && bar % 4 == 3 && level >= 1 && r.chance(0.5f)) play(46, beats - 0.5f, 0.55f * loud);
    }
    bool alap = !spec.blend && L == 'i' && st[spec.lead].id == "hindustaniclassical";
    if (layer[RPerc] > 0 && spec.src[RPerc] >= 0 && groove && !alap) {
        const Style& s = st[(size_t)spec.src[RPerc]];
        // A shaker has a strong and a returning stroke. Leave a small gap
        // before the answer. Clave and hand drums keep their written accents.
        Rng hand(combine(pieceSeed, 4073));
        int accent = hand.i(2);
        // Two beats of returning strokes. Sixteenth notes 1, 3, 5 and 7
        // can rest. The stronger eighths are always left in place.
        static constexpr std::array<int, 5> rests{0, 0x22, 0x88, 0x82, 0x28};
        int gap = hand.pick(rests);
        if (have.rhythm == Steady || spec.variety < 0.2f) gap = 0;
        if (const Groove* g = choose(s.percs, 2)) for (auto& ln : g->lines) for (auto& e : events(ln.pat, bar, spec.stretch[RPerc])) {
            float v = hit(e.c, r) * loud * (ln.key == 70 || ln.key == 54 ? 0.8f : 1.f);
            if (phrasing && (ln.key == 70 || ln.key == 54) && e.c != 'X') {
                int step = (int)std::lround(4 * e.pos) % 8;
                if ((gap & (1 << step)) && (bar % 4 != 3 || e.pos < 2)) continue;
                bool strong = std::fmod(e.pos, 1.f) == 0.5f * accent;
                v *= strong ? 1.08f : 0.86f;
            }
            if (ln.perc) note(o, CPerc, e.pos, 0.5f, (float)ln.key, v); else play(ln.key, e.pos, v);
        }
    }
    int ts = -1;
    for (int k : {RPerc, RForm, RHarm}) {
        if (spec.locked[BandDrums] && k != RPerc) continue;
        if (spec.src[k] >= 0 && st[(size_t)spec.src[k]].timp > 0) ts = spec.src[k];
    }
    if (ts >= 0 && slots[CTimp].on && L != 'i' && L != 'k' && r.chance(st[(size_t)ts].timp * clampf(intensity * 1.3f - 0.25f, 0, 1))) {
        Chord c = chordsAt(bar)[0].second;
        int root_ = 30 + mod(c.root - 30, 12), fifth = 30 + mod(c.root + 7 - 30, 12);
        note(o, CTimp, 0, 1.5f, (float)root_, 0.55f + 0.4f * intensity);
        if (intensity > 0.6f && r.chance(0.6f)) note(o, CTimp, beats - 1, 0.9f, (float)fifth, 0.5f + 0.3f * intensity);
        if (lastBar) for (int k = 0; k < 8; k++) note(o, CTimp, beats - 2 + (float)k * 0.25f, 0.25f, (float)root_, 0.3f + 0.075f * (float)k);
    }

    // The build: a roll that gets denser and louder.
    if (build && slots[CSnare].on && layer[RSnare] > 0) {
        float x = (float)bar / (float)S.bars;
        int div = lastBar ? 4 : (x < 0.5f ? 1 : (x < 0.75f ? 2 : 4));
        float stop = lastBar ? beats - 1 : beats;
        for (float b = 0; b < stop - 0.01f; b += 1.f / (float)div) {
            float v = lerp(0.35f, 0.9f, (x + b / beats / (float)S.bars));
            play(slots[CSnare].bank.rfind("syn:", 0) == 0 && x < 0.5f ? 39 : 38, b, v);
        }
        return;
    }

    // Fills lead into what comes next.
    int fs = spec.src[RKick] >= 0 ? spec.src[RKick] : (spec.src[RSnare] >= 0 ? spec.src[RSnare] : spec.src[RHats]);
    if (fs < 0 || layer[RSnare] + layer[RKick] + layer[RHats] <= 0 || L == 'e' || L == 'k') return;
    Fill f = st[(size_t)fs].fill;
    bool big = lastBar || morphLeft == 1, small = phraseEnd && r.chance(0.75f);
    if (f == Fill::None || !(big || small)) return;
    float len = big ? (r.chance(0.35f) && metre == 4 ? 2.f : 1.f) : (r.chance(0.5f) ? 1.f : 0.5f), from2 = beats - len;
    auto cut = [&](std::initializer_list<int> chans) {
        for (size_t i = first; i < o.notes.size();) { int c = o.notes[i].ch / 2; bool gone = o.notes[i].beat >= from2 - 0.02f && std::find(chans.begin(), chans.end(), c) != chans.end(); if (gone) o.notes.erase(o.notes.begin() + (long)i); else i++; }
    };
    static const int toms[] = {50, 50, 45, 45, 41, 41, 41, 41};
    auto run = [&](bool tom, float density) {
        int n = (int)(len * 4);
        for (int i = 0; i < n; i++) if (i % 2 == 0 || r.chance(density)) {
            int k = tom ? toms[i * 8 / n] : (r.chance(0.65f) ? 38 : toms[i * 8 / n]);
            play(k, from2 + (float)i * 0.25f, (0.55f + 0.35f * (float)i / (float)n + 0.1f * (i % 4 == 0)) * loud);
        }
    };
    switch (f) {
        case Fill::Soft: if (len > 0.6f) { play(38, beats - 0.75f, 0.35f); play(38, beats - 0.25f, 0.45f); } play(46, beats - 0.5f, 0.5f); break;
        case Fill::Edm:
            if (big) { cut({CKick}); for (float b = from2; b < beats - 0.01f; b += 0.25f) play(39, b, lerp(0.4f, 0.8f, (b - from2) / len)); }
            else play(39, beats - 0.25f, 0.55f);
            break;
        case Fill::Break: cut({CSnare, CKick}); for (float b = from2; b < beats - 0.01f; b += 0.25f) if (r.chance(0.75f)) play(r.chance(0.7f) ? 38 : 36, b, r.range(0.5f, 0.9f)); break;
        case Fill::Trap: cut({CKick}); for (int i = 0; i < (int)(len * 8); i++) play(42, from2 + (float)i * 0.125f, 0.4f + 0.4f * (float)i / (len * 8)); if (big) play(38, beats - 0.5f, 0.6f); break;
        case Fill::Tom: cut({CSnare}); run(true, 0.9f); break;
        case Fill::Drum: cut({CSnare, CHats}); run(false, 0.55f); break;
        case Fill::Rock: cut({CSnare, CHats}); run(r.chance(0.5f), 0.7f); break;
        case Fill::Reggae: cut({CSnare}); for (float b : {0.f, 0.5f, 0.75f, 1.25f, 1.5f}) if (from2 + b < beats) play(r.chance(0.6f) ? 38 : 50, from2 + b, 0.65f + 0.1f * b); break;
        case Fill::Jazz: for (int i = 0; i < (int)(len * 3); i++) if (r.chance(0.6f)) { float b = from2 + (float)(i / 3) + 0.25f * (float)(i % 3); play(r.chance(0.7f) ? 38 : 45, b, r.range(0.35f, 0.7f)); } break;
        case Fill::Latin: cut({CSnare}); for (float b = from2; b < beats - 0.01f; b += 0.25f) if (r.chance(0.8f)) play(r.chance(0.5f) ? 50 : 45, b, r.range(0.55f, 0.9f)); break;
        case Fill::Film: for (float b = from2; b < beats - 0.01f; b += 0.25f) play(41, b, lerp(0.45f, 0.95f, (b - from2) / len)); break;
        default: break;
    }
}

// ---------------------------------------------------------------- bass

void Composer::bass(BarOut& o) {
    if (!slots[CBass].on) return;
    const Style& s = book()[(size_t)spec.src[RBass]];
    const Patch& p = patches()[(size_t)slots[CBass].patch];
    if (!spec.blend && s.id == "hindustaniclassical" && std::string_view(p.id) == "tanpura") {
        // The last and lowest drone string answers the three open strings.
        int tonicString = 35 + mod(key - 35, 12);
        note(o, CBass, .71f * beats, .29f * beats, (float)tonicString, .72f);
        lastBass = tonicString;
        return;
    }
    Section& S = form[sec];
    char L = S.letter;
    const BarChords& now_ = chordsAt(bar);
    BarChords nxt = chordsAfter();
    Rng r(combine(combine(pieceSeed, 5000 + (uint64_t)sec), (uint64_t)bar));
    const bool ensemble = generation >= EnsembleGeneration;
    int lo = std::max(p.lo, 28);
    // Keep pitch classes intact, even on a sub bass with only 20 playable notes.
    auto fit = [&](int k) {
        while (k > p.hi) k -= 12;
        while (k < p.lo) k += 12;
        if (k > lastBass + 12 && k - 12 >= p.lo) k -= 12;
        if (k < lastBass - 12 && k + 12 <= p.hi) k += 12;
        return k;
    };
    auto low = [&](int pc) {                                    // the octave nearest to where the line is, but low
        int a = lo + mod(pc - lo, 12);
        if (a + 12 - lastBass < lastBass - a && a + 12 <= std::min(p.hi, 45)) a += 12;
        return a;
    };
    float v0 = 0.62f + 0.22f * intensity;
    if (L == 'e' && bar >= S.bars - 2) {
        const auto& c = now_[0].second;
        if (bar == S.bars - 2) note(o, CBass, 0, beats * 1.8f, (float)low(ensemble ? c.bass : c.root), v0);
        return;
    }
    if (spec.pianoPop && !spec.locked[BandBass]) {
        for (size_t j = 0; j < now_.size(); ++j) {
            const auto& [at, chord] = now_[j];
            float len = (j + 1 < now_.size() ? now_[j + 1].first : beats) - at;
            int k = low(chord.bass);
            bool pulse = S.peak >= 0 && len >= 3;
            note(o, CBass, at, pulse ? 1.8f : len * 0.88f, (float)k, v0);
            if (pulse) note(o, CBass, at + 2, (len - 2) * 0.8f, (float)k, v0 * 0.92f);
            lastBass = k;
        }
        return;
    }
    uint16_t km = keyMask(material(L).mode);
    auto approach = [&](bool chromatic) {
        const auto& to = nxt[0].second;
        int target = low(to.bass);
        uint16_t scale = chromatic ? 0xFFF : chordScale(km, to);
        int below = stepInMask(target, scale, -1), above = stepInMask(target, scale, 1);
        if (below < p.lo || (above <= p.hi && std::abs(above - lastBass) < std::abs(below - lastBass))) return above;
        return below;
    };

    if (s.acid > 0 && std::string_view(p.id) == "bass_acid") {   // sixteen steps with slides, new for every section letter
        Rng a(combine(combine(pieceSeed, (uint64_t)L), 77));
        int prev = -1;
        for (int i = 0; i < (int)(beats * 4); i++) {
            bool on = a.chance(i % 4 == 0 ? 0.55f : 0.72f), acc = a.chance(0.3f), sl = a.chance(0.25f);
            int iv = a.chance(0.55f) ? 0 : (a.chance(0.5f) ? 12 : (int)std::array<int, 5>{3, 7, 10, 1, 5}[(size_t)a.i(5)]);
            if (!on) { prev = -1; continue; }
            float at = (float)i * 0.25f;
            Chord c = chordAt(now_, at);
            int k = nearestInMask(low(c.root) + iv, iv == 1 ? 0xFFF : chordScale(km, c));
            if (ensemble) {
                if (at == 0 || at == now_.back().first) k = low(c.bass);
                else if (acc || i % 4 == 0) k = nearestInMask(k, c.mask());
                k = fit(k);
                lastBass = k;
            }
            note(o, CBass, at, sl ? 0.3f : 0.17f, (float)k, acc ? 0.95f : 0.6f);
            if (prev >= 0 && sl) { o.notes.back().slide = (float)(prev - k); o.notes.back().slideTime = 0.07f; }
            prev = k;
        }
        return;
    }
    const Pattern& pat = nextPattern(s.part[RBass].pats, L == 'd' ? 'b' : L, 60, 2.f + 9.f * intensity * (0.5f + spec.traits[Density] * 0.5f));
    if (pat.raw.rfind("walk", 0) == 0) {
        float step = pat.raw == "walk8" ? 0.5f : 1.f;
        int n = (int)(beats / step);
        int k = lastBass, target = low(nxt[0].second.bass), hi = std::min(p.hi, 50);
        for (int i = 0; i < n; i++) {
            float at = (float)i * step;
            Chord c = chordAt(now_, at);
            bool fresh = i == 0;
            for (auto& [b, x] : now_) {
                if (ensemble ? (b > at - step && b <= at) : std::fabs(b - at) < 0.01f) fresh = true;
            }
            uint16_t sc = chordScale(km, c);
            if (fresh) k = low(c.bass);
            else if (ensemble && i == n - 1) k = approach(r.chance(0.55f));
            else if (i == n - 1) {
                int below = target - 1, above = target + 1;
                k = r.chance(0.55f) ? (std::abs(below - k) < std::abs(above - k) ? below : above) : stepInMask(target, chordScale(km, nxt[0].second), k > target ? 1 : -1);
            } else {
                int dir = target + (r.chance(0.5f) ? 7 : 0) > k ? 1 : -1;
                if (k > hi - 3) dir = -1;
                if (k < lo + 3) dir = 1;
                if (i % 2 == 0 && r.chance(0.65f)) { k = nearestInMask(k + dir * (2 + r.i(3)), c.mask(), dir); }
                else k = stepInMask(k, sc, dir);
            }
            k = ensemble ? fit(k) : (int)clampf((float)k, (float)lo - 1, (float)hi + 1);
            note(o, CBass, at, step * 0.94f, (float)k, v0 * (i % 2 ? 1.f : 0.93f));
            if (step == 1.f && r.chance(0.10f + 0.12f * spec.variety)) {
                if (ensemble && now_.back().first == at + 0.5f) k = low(now_.back().second.bass);
                note(o, CBass, at + 0.5f, 0.3f, (float)k, v0 * 0.62f);
            }
            lastBass = k;
        }
        return;
    }
    auto ev = events(pat, bar, spec.stretch[RBass]);
    if (s.antic <= 0) personal(ev, RBass, L == 'd' ? 'b' : L);
    bool vary = bar % 4 == 3 && r.chance(0.6f * spec.variety * 1.6f);
    int anchor = 0;
    bool octaves = pat.raw.find('O') != std::string::npos;
    for (size_t i = 0; i < ev.size(); i++) {
        auto& e = ev[i];
        Chord c = chordAt(now_, e.pos);
        bool push = s.antic > 0 && e.pos >= beats - 1.01f;       // Latin bass is always one step ahead of the bar
        if (push) c = nxt[0].second;
        bool fresh = i == 0 || (ev[i - 1].pos < now_.back().first && now_.back().first <= e.pos);
        if (ensemble && (fresh || push)) {
            anchor = low(c.bass);
            // Leave room for the written octave. Returning to R must then
            // return to this register, even if the last note was high.
            if (octaves && anchor + 12 > p.hi && anchor - 12 >= p.lo) anchor -= 12;
        }
        int rt = ensemble ? anchor : low(c.bass);
        int root = ensemble ? rt + mod(c.root - c.bass + 6, 12) - 6 : rt;
        int k = rt;
        float v = v0, d = e.dur * 0.93f;
        switch (e.c) {
            case 'R': break;
            case 'r': d = std::min(d, 0.2f); v *= 0.88f; break;
            case 'O': k = rt + 12; break;
            case '5': k = root + c.fifth; if (k > lo + 14) k -= 12; break;
            case '3': k = root + (c.third < 0 ? 12 : c.third); break;
            case '7': k = root + (c.seventh > 0 ? c.seventh : (km >> mod(c.root + 10, 12) & 1 ? 10 : 9)); if (k > lo + 14) k -= 12; break;
            case '6': k = root + 9; break;
            case '2': k = root + 2; break;
            case 'a': {
                if (ensemble) break;
                int t = low(nxt[0].second.bass);
                k = r.chance(0.5f) ? t - 1 : stepInMask(t, chordScale(km, nxt[0].second), lastBass > t ? 1 : -1);
                break;
            }
            case 's': k = stepInMask(lastBass, chordScale(km, c), 1); break;
            case 'g': k = lastBass; d = 0.06f; v *= 0.4f; break;
            default: continue;
        }
        bool fill = vary && i + 1 == ev.size() && ev.size() > 2;
        if (ensemble) {
            // Introduce each harmony on its bass note. Reserve chromatic approaches
            // for the last upbeat. Salsa already anticipates the coming harmony.
            if (fresh && s.antic <= 0) k = rt;
            else if (!push && (fill || e.c == 'a') && e.c != 'g' && i + 1 == ev.size() && e.pos >= beats - 0.51f)
                k = approach(e.c == 'a' && r.chance(0.5f));
            else if (isdigit(e.c) || e.c == 's') {
                bool passing = d < 0.5f && std::fmod(e.pos, 1.f) > 0.01f;
                k = nearestInMask(k, passing ? chordScale(km, c) : c.mask());
                k = nearestInMask(lastBass, 1u << mod(k, 12));
            }
            k = fit(k);
        } else {
            if (fill) { int t = low(nxt[0].second.bass); k = stepInMask(t, chordScale(km, nxt[0].second), r.chance(0.5f) ? 1 : -1); }
            k = (int)clampf((float)k, (float)lo - 2, (float)p.hi);
        }
        if (std::fabs(e.pos) < 0.01f) v += 0.07f;
        note(o, CBass, e.pos, d, (float)k, v);
        if (e.c != 'g') {
            if (std::string_view(p.id) == "bass_808" && i && r.chance(0.18f)) { o.notes.back().slide = (float)(lastBass - k); o.notes.back().slideTime = 0.12f; }
            lastBass = k;
        }
    }
    if (s.wob > 0 && std::string_view(p.id) == "bass_wobble") {
        static const float rates[] = {0.5f, 0.3333f, 0.25f, 1.f, 0.6667f, 0.25f};
        Rng w(combine(combine(pieceSeed, (uint64_t)L), (uint64_t)(bar % 4)));
        for (float b = 0; b < beats; b += 2) o.autos.push_back({b, CBass, AutoKind::Wobble, rates[w.i(6)], s.wob});
    } else o.autos.push_back({0, CBass, AutoKind::Wobble, 0, 0});
}

// ---------------------------------------------------------------- chords, arpeggios, pads

void Composer::chords(BarOut& o, Role role, int chan) {
    if (!slots[chan].on || spec.src[role] < 0) return;
    const Style& s = book()[(size_t)spec.src[role]];
    const Patch& p = patches()[(size_t)slots[chan].patch];
    if (!spec.blend && s.id == "hindustaniclassical" && std::string_view(p.id) == "tanpura") {
        int tonicString = 35 + mod(key - 35, 12);
        note(o, chan, 0, .66f * beats, (float)tonicString + 7, .69f);
        note(o, chan, .23f * beats, .54f * beats, (float)tonicString + 12, .62f);
        note(o, chan, .46f * beats, .5f * beats, (float)tonicString + 12, .66f);
        return;
    }
    if (generation >= MixGeneration && role == RComp && s.id == "piano" && std::string_view(p.fam) == "piano") {
        pianoBacking(o);
        return;
    }
    Section& S = form[sec];
    char L = S.letter;
    const BarChords& ch = chordsAt(bar);
    BarChords nxt = chordsAfter();
    Rng r(combine(combine(pieceSeed, 6000 + (uint64_t)sec + (uint64_t)chan * 100), (uint64_t)bar));
    float dens = spec.traits[Density];
    int lo = std::max(p.lo, chan == CComp ? 47 : 53), hi = std::min(p.hi, chan == CComp ? 77 : 84);
    if (p.voicing == Voicing::Guitar || p.voicing == Voicing::Power) lo = p.lo, hi = std::min(p.hi, 76);
    int size = p.size;
    if (p.voicing != Voicing::Guitar && p.voicing != Voicing::Power && spec.traits[Harmony] > 0.7f && size == 4 && r.chance(0.0f)) size = 5;
    auto voice = [&](const Chord& c) -> const std::vector<int>& {
        auto v = voiceChord(c, p.voicing, size, lo, hi, lastVoicing[chan]);
        lastVoicing[chan] = v;
        return lastVoicing[chan];
    };
    float v0 = (chan == CComp ? 0.56f : 0.52f) + 0.24f * intensity;
    if (L == 'k' && chan == CComp) v0 *= 0.8f;
    if (L == 's' && chan == CComp) v0 *= 0.92f;
    auto strike = [&](const std::vector<int>& v, float at, float d, float vel, bool up) {
        int n = (int)v.size();
        for (int i = 0; i < n; i++) {
            int k = up ? n - 1 - i : i;
            float ms = p.strum ? (float)i * lerp(16.f, 7.f, clamp01(vel)) : (spec.hum > 0.3f ? r.range(0, 6) : 0.f);
            note(o, chan, at, d, (float)v[(size_t)k], vel * (p.strum && up && i > 2 ? 0.7f : 1.f) * (k == n - 1 ? 1.04f : 0.95f), ms);
        }
    };
    if (L == 'e' && bar >= S.bars - 2) { if (bar == S.bars - 2) strike(voice(ch[0].second), 0, beats * 1.9f, v0 * 0.95f, false); return; }
    if (L == 'u' && role == RComp) {                                // in a build the chords pulse
        float step = bar * 2 < S.bars ? 1.f : 0.5f;
        for (float b = 0; b < beats - 0.01f - (bar == S.bars - 1 ? 1.f : 0.f); b += step) strike(voice(chordAt(ch, b)), b, step * 0.6f, v0 * lerp(0.7f, 1.05f, (float)bar / (float)S.bars), false);
        return;
    }
    const Pattern& pat = nextPattern(s.part[role].pats, L == 'd' ? 'b' : L, 70 + (uint64_t)role, 1.5f + 8.f * dens * (0.5f + 0.6f * intensity));
    auto ev = events(pat, bar, spec.stretch[role]);
    if (role != RComp || s.antic <= 0) personal(ev, role, L == 'd' ? 'b' : L);
    bool sustain = p.s > 0.4f && p.kind != Kind::Pluck;
    std::vector<int> arp;
    Chord cur{};
    bool have_ = false;
    int skip = role != RArp && bar % 8 == 7 && r.chance(0.3f) ? (int)ev.size() - 1 : -1;
    for (size_t i = 0; i < ev.size(); i++) {
        auto& e = ev[i];
        Chord c = chordAt(ch, e.pos);
        bool push = e.pos >= beats - 0.51f && !isdigit(e.c) && e.c != 'm' && e.c != 'B' && e.c != 'F' && i + 1 == ev.size() && std::fmod(e.pos, 1.f) > 0.1f;
        // Anticipate only when the rhythm section actually plays that figure.
        if (generation >= EnsembleGeneration && s.antic <= 0) push = false;
        if (push) c = nxt[0].second;
        if (!have_ || !(c == cur)) {
            cur = c;
            have_ = true;
            arp.clear();
            if (isdigit(e.c) || e.c == 'T' || role == RArp) {
                auto v = voiceChord(c, p.fam == std::string_view("guitar") && p.voicing != Voicing::Rootless ? Voicing::Open : Voicing::Triad, std::min(4, c.seventh >= 0 && spec.traits[Harmony] > 0.35f ? 4 : 3), std::max(p.lo, role == RArp ? 57 : 52), std::min(p.hi, role == RArp ? 80 : 76), lastVoicing[chan]);
                lastVoicing[chan] = v;
                arp = v;
            }
        }
        if ((int)i == skip) continue;
        float d = e.dur, vel = v0;
        if (isdigit(e.c)) {
            if (arp.empty()) arp = voice(c);
            int k = e.c - '1', n = (int)arp.size();
            int key_ = arp[(size_t)(k % n)] + 12 * (k / n);
            if (key_ > p.hi + 3) key_ -= 12;
            float ring = p.s <= 0.01f || p.kind == Kind::Sample ? std::max(d, 0.9f) : d * 0.85f;
            if (p.bank && std::string_view(p.bank).rfind("strings_spic", 0) == 0) ring = 0.4f;
            vel *= std::fmod(e.pos, 1.f) < 0.01f ? 1.05f : 0.88f;
            if (r.chance(0.04f * spec.variety)) {
                if (generation < EnsembleGeneration) key_ = std::min(p.hi, key_ + 12);
                else if (key_ + 12 <= p.hi && !layer[RLead]) key_ += 12;
            }
            if (generation >= EnsembleGeneration) {
                // Keep broken chords below the tune, especially the left hand of a solo piano.
                int ceiling = p.hi;
                if (layer[RLead]) ceiling = std::min(ceiling, role == RComp ? 69 : 76);
                while (key_ > ceiling && key_ - 12 >= p.lo) key_ -= 12;
            }
            note(o, chan, e.pos, ring, (float)key_, vel);
            continue;
        }
        switch (e.c) {
            case 'X': vel *= 1.13f; break;
            case 'x': break;
            case 'o': vel *= 0.66f; break;
            case 'm': {
                if (p.fam != std::string_view("guitar") && std::string_view(p.id) != "clav") continue;
                for (int k = 0; k < 2; k++) {
                    int pitch = 58 + 7 * k;
                    if (generation >= EnsembleGeneration) pitch = nearestInMask(pitch, c.mask());
                    note(o, chan, e.pos, 0.05f, (float)pitch, 0.30f, (float)k * 4);
                    if (generation >= EnsembleGeneration) o.notes.back().mute = 1;
                }
                continue;
            }
            case 'B': case 'F': {
                if (layer[RBass] > 0 && chan == CComp && p.fam != std::string_view("guitar")) { note(o, chan, e.pos, 0.9f, (float)(48 + mod(c.root - 48, 12)), vel * 0.8f); continue; }
                int k = 36 + mod((e.c == 'B' ? c.bass : mod(c.root + c.fifth, 12)) - 36, 12);
                if (k < p.lo) k += 12;
                note(o, chan, e.pos, std::min(beats - e.pos, 2.f) * 0.97f, (float)k, vel * 0.95f);
                continue;
            }
            case 'T': {
                if (arp.empty()) arp = voice(c);
                std::vector<int> top(arp.end() - std::min<long>(2, (long)arp.size()), arp.end());
                strike(top, e.pos, 0.4f, vel, false);
                continue;
            }
            case 'r': {                                                // a chug of a muted guitar, a short low note elsewhere
                bool g = p.fam == std::string_view("guitar");
                auto v = voice(c);
                if (v.size() > 2) v.resize(2);
                size_t from = o.notes.size();
                strike(v, e.pos, g ? std::min(d, 0.5f) : 0.2f, vel * (std::fmod(e.pos, 1.f) < 0.01f ? 1.02f : 0.9f), false);
                if (g) for (; from < o.notes.size(); from++) o.notes[from].mute = 1;
                continue;
            }
            default: continue;
        }
        if (d < 0.3f) d = sustain ? 0.22f : 0.3f;
        else d *= 0.96f;
        if (push && d < 0.6f && r.chance(0.5f)) d = 0.5f;
        bool up = p.strum && std::fmod(e.pos * 2.f, 1.f) > 0.4f;
        if (p.strum && std::fmod(e.pos, 1.f) > 0.4f && std::fmod(e.pos, 1.f) < 0.6f) up = true;
        strike(voice(c), e.pos, d, vel, up);
    }
    if (role == RArp && (L == 'u' || L == 'k')) {
        float a = L == 'k' ? 0.45f : 0.55f;
        o.autos.push_back({0, chan, AutoKind::Cut, lerp(a, 1.f, (float)(bar + 1) / (float)S.bars), beats});
    }
}

void Composer::pad(BarOut& o) {
    if (!slots[CPad].on) return;
    const Patch& p = patches()[(size_t)slots[CPad].patch];
    Section& S = form[sec];
    char L = S.letter;
    int lo = std::max(p.lo, 48), hi = std::min(p.hi, 78);
    float v0 = 0.46f + 0.26f * intensity;
    if (L == 'k') v0 += 0.10f;
    const BarChords& ch = chordsAt(bar);
    if (L == 'e' && bar == S.bars - 1) return;
    for (size_t i = 0; i < ch.size(); i++) {
        Chord c = ch[i].second;
        float at = ch[i].first, d = (i + 1 < ch.size() ? ch[i + 1].first : beats) - at;
        if (i == 0 && heldBars > 0 && c == held) { heldBars--; continue; }                       // still sounding from the bar before
        int more = 0;
        if (i + 1 == ch.size()) while (more < 3 && bar + 1 + more < S.bars) { auto& n = chordsAt(bar + 1 + more); if (n.size() == 1 && n[0].second == c) more++; else break; }
        if (L == 'e') more = bar == S.bars - 2 ? 1 : 0;
        auto v = voiceChord(c, p.voicing, p.size, lo, hi, lastVoicing[CPad]);
        if (spec.produced) {
            // Wide voicings can extend a fifth above the requested register.
            // Use an inversion for low strings and dark synths, preserving
            // the chord's pitch classes without doubling the folded note.
            for (int& k : v) {
                while (k > p.hi) k -= 12;
                while (k < p.lo) k += 12;
            }
            std::sort(v.begin(), v.end());
            v.erase(std::unique(v.begin(), v.end()), v.end());
        }
        lastVoicing[CPad] = v;
        // Slow releases used to start only after the next chord had attacked.
        float tail = generation >= EnsembleGeneration ? -std::min(0.3f, p.r * (float)o.bpm / 240.f) : 0.12f;
        for (int k : v) { note(o, CPad, at, d + (float)more * beats + tail, (float)k, v0, 0); if (more == 0 && d > 2 && spec.traits[Energy] < 0.5f) o.notes.back().swell = 0.35f; }
        held = c;
        heldBars = more;
    }
    if (L == 'k' || L == 'u') o.autos.push_back({0, CPad, AutoKind::Cut, lerp(0.4f, 1.f, (float)(bar + 1) / (float)S.bars), beats});
}

void Composer::stab(BarOut& o) {
    if (!slots[CStab].on) return;
    const Style& s = book()[(size_t)spec.src[RStab]];
    const Patch& p = patches()[(size_t)slots[CStab].patch];
    Section& S = form[sec];
    if (!std::strchr("bdsc", S.letter) && !(S.letter == 'a' && S.turn > 0)) return;
    Rng q(combine(combine(pieceSeed, (uint64_t)S.letter), 81));
    int every = q.chance(0.5f) ? 2 : 4, at = every - 1;
    if (bar % every != at && !(bar == S.bars - 1)) return;       // answers, not a carpet
    const Pattern& pat = nextPattern(s.part[RStab].pats, S.letter, 82, 3);
    const BarChords& ch = chordsAt(bar);
    for (auto& e : events(pat, 0, spec.stretch[RStab])) {
        auto v = voiceChord(chordAt(ch, e.pos), Voicing::Triad, 4, std::max(p.lo, 55), std::min(p.hi, 79), lastVoicing[CStab]);
        lastVoicing[CStab] = v;
        for (int k : v) note(o, CStab, e.pos, std::max(0.22f, e.dur * 0.9f), (float)k, (e.c == 'X' ? 0.82f : 0.68f) * (0.8f + 0.25f * intensity));
    }
}

// ---------------------------------------------------------------- melody

Composer::Unit Composer::makeUnit(const std::vector<BarChords>& ch, int bar0, int bars, Rng& r, float dens, float leap, int lo, int hi, float centre, const std::vector<Pattern>& cells, float stretch, int start, int contour, bool cadence, Mode mode) {
    // Rhythm first: cells with about the wanted number of notes, the last one leaves room to breathe.
    struct RN { float pos, dur; bool acc; };
    std::vector<RN> rn;
    float want_ = lerp(1.3f, 8.5f, dens) * beats / 4.f * (stretch > 1.5f ? 1.6f : 1.f);
    const Pattern* lastCell = nullptr;
    auto pick = [&](float t) -> const Pattern& {
        std::vector<float> w;
        float sum = 0;
        for (auto& c : cells) { float n = (float)c.notes() / (float)c.bars.size(); float x = c.metre == 4 || c.metre == metre ? std::exp(-std::fabs(n - t) / 1.3f) : 0.f; if (metre != 4 && c.metre == metre) x *= 6; if (&c == lastCell) x *= 0.22f; w.push_back(x + 1e-6f); sum += w.back(); }
        float x = r.f() * sum;
        for (size_t i = 0; i < w.size(); i++) if ((x -= w[i]) <= 0) return cells[i];
        return cells.back();
    };
    for (int b = 0; b < bars; b += stretch > 1.5f ? 2 : 1) {
        bool last = b + (stretch > 1.5f ? 2 : 1) >= bars;
        const bool pair = generation >= StyleGeneration && b % 2 && lastCell && lastCell->bars.size() > 1;
        const Pattern& c = pair ? *lastCell : pick(last ? want_ * 0.72f : want_);
        lastCell = &c;
        for (int q = 0; q < (stretch > 1.5f ? 2 : 1); q++) for (auto& e : events(c, b + q, stretch)) rn.push_back({(float)(b + q) * beats + e.pos, e.dur, e.c == 'X'});
    }
    float end = (float)bars * beats;
    if (cadence) {                                              // the phrase comes to rest
        float at = end - beats * (bars > 1 ? 1.f : 0.5f);
        while (rn.size() > 1 && rn.back().pos > at + 0.01f) rn.pop_back();
        if (rn.empty() || rn.back().pos < at - 0.01f) rn.push_back({at, beats * 0.75f, true});
        else rn.back().dur = beats * 0.75f;
    } else if (rn.size() > 3 && r.chance(0.6f)) while (rn.size() > 2 && rn.back().pos > end - 0.8f) rn.pop_back();
    if (rn.empty()) rn.push_back({0, beats, true});
    for (size_t i = 0; i < rn.size(); i++) { float gap = (i + 1 < rn.size() ? rn[i + 1].pos : end) - rn[i].pos; rn[i].dur = std::min(gap, std::max(rn[i].dur, std::min(gap, 0.5f))) * 0.97f; }

    uint16_t km = keyMask(mode);
    if (mode == MajorPenta || mode == MinorPenta || mode == Blues) km = scaleMask(tonic, mode);
    auto shape = [&](float x) {
        switch (contour) { case 0: return 7.f * std::sin(kPi * x); case 1: return 8.f * x; case 2: return 7.f * (1 - x); case 3: return 4.f * std::sin(2 * kPi * x); case 4: return -5.f * std::sin(kPi * x); default: return 3.f * std::sin(3 * kPi * x); }
    };
    Unit best;
    float bestScore = -1e9f;
    for (int tryNo = 0; tryNo < 18; tryNo++) {
        Unit u;
        float total = 0;
        int prev = start, prev2 = start, rep = 0;
        for (size_t i = 0; i < rn.size(); i++) {
            auto& n = rn[i];
            int bi = bar0 + (int)(n.pos / beats + 0.001f);
            float inBar = n.pos - std::floor(n.pos / beats + 0.001f) * beats;
            Chord c = chordAt(ch[(size_t)bi % ch.size()], inBar);
            uint16_t sc = chordScale(km, c), tones = c.mask();
            float pulse = generation >= PhraseGeneration && metre == 6 ? 1.5f : 2.f;
            bool strong = std::fmod(inBar, pulse) < 0.01f || n.dur >= 0.95f || i + 1 == rn.size();
            if (generation >= StyleGeneration && n.acc) strong = true;
            float target = centre + shape(n.pos / end) - 2.f;
            int cand[24]; float w[24]; int m = 0; float top = -1e9f;
            for (int k = std::max(lo, prev - 12); k <= std::min(hi, prev + 12) && m < 24; k++) {
                if (!(sc >> mod(k, 12) & 1)) continue;
                int iv = k - prev, a = std::abs(iv);
                float x = 0;
                if (a == 0) x += rep ? -1.6f : -0.35f;
                else if (a <= 2) x += 1.15f;
                else if (a <= 4) x += 0.45f + 0.5f * leap;
                else if (a <= 5) x += -0.1f + 0.9f * leap;
                else if (a == 7) x += -0.45f + 1.1f * leap;
                else if (a == 12) x += -0.9f + 1.3f * leap;
                else x += -1.7f + 0.8f * leap;
                int lastIv = prev - prev2;
                if (std::abs(lastIv) >= 5) x += iv * lastIv < 0 && a <= 4 ? 0.8f : -0.8f;     // a leap is answered by a step back
                bool chordTone = tones >> mod(k, 12) & 1;
                if (strong) {
                    x += chordTone ? 1.6f : -0.9f;
                    int q = mod(k - c.root, 12);
                    if (q == c.third) x += 0.35f;
                    if (!chordTone && (tones >> mod(k - 1, 12) & 1)) x -= 1.6f;                // a semitone above a chord tone grates
                } else x += chordTone ? 0.25f : 0.f;
                if (cadence && i + 1 == rn.size()) { int q = mod(k - tonic, 12); x += q == 0 ? 1.6f : (q == 7 || q == 3 || q == 4 ? 0.7f : -0.6f); }
                x -= std::fabs((float)k - target) * 0.13f;
                w[m] = x; cand[m] = k; top = std::max(top, x); m++;
            }
            if (!m) { u.n.push_back({n.pos, n.dur, nearestInMask(prev, tones), 0.6f, 0, strong}); continue; }
            float sum = 0;
            for (int q = 0; q < m; q++) { w[q] = std::exp((w[q] - top) * 2.4f); sum += w[q]; }
            float x = r.f() * sum;
            int q = 0;
            while (q < m - 1 && (x -= w[q]) > 0) q++;
            total += std::log(w[q] / sum + 1e-6f) * 0.15f + (w[q] >= 0.3f ? 0.3f : 0.f);
            int k = cand[q];
            rep = k == prev ? rep + 1 : 0;
            prev2 = prev; prev = k;
            float accent = generation >= PhraseGeneration && metre == 6 ? 1.5f : 1.f;
            float v = 0.60f + (n.acc ? 0.12f : 0.f) + (std::fmod(inBar, accent) < 0.01f ? 0.05f : 0.f) + 0.08f * std::sin(kPi * n.pos / end);
            u.n.push_back({n.pos, n.dur, k, v, 0, strong});
        }
        int mn = 200, mx = 0, atTop = 0;
        for (auto& n : u.n) { mn = std::min(mn, n.pitch); mx = std::max(mx, n.pitch); }
        for (auto& n : u.n) atTop += n.pitch == mx;
        float range = (float)(mx - mn);
        total /= (float)std::max<size_t>(1, u.n.size());
        total += (range >= 4 && range <= 14 ? 0.5f : -0.3f) + (atTop == 1 ? 0.4f : (atTop > 3 ? -0.4f : 0.f));
        if (total > bestScore) bestScore = total, best = u;
    }
    return best;
}

Composer::Unit Composer::varyUnit(const Unit& u, const std::vector<BarChords>& ch, int bar0, int shift, int lo, int hi, bool cadence, Rng& r, Mode mode) {
    // The same motif over other chords: the rhythm and the shape stay, the notes fit the new harmony.
    Unit v = u;
    uint16_t km = keyMask(mode);
    if (mode == MajorPenta || mode == MinorPenta || mode == Blues) km = scaleMask(tonic, mode);
    int prevOld = 0, prevNew = 0;
    for (size_t i = 0; i < v.n.size(); i++) {
        auto& n = v.n[i];
        int bi = bar0 + (int)(n.pos / beats + 0.001f);
        float inBar = n.pos - std::floor(n.pos / beats + 0.001f) * beats;
        Chord c = chordAt(ch[(size_t)bi % ch.size()], inBar);
        uint16_t sc = chordScale(km, c);
        int k;
        if (i == 0) k = nearestInMask(stepInMask(nearestInMask(n.pitch, sc), sc, shift), n.strong ? c.mask() : sc);
        else {
            int iv = u.n[i].pitch - prevOld;
            k = nearestInMask(prevNew + iv, sc);
            if (n.strong) k = nearestInMask(k, c.mask());
            if (iv != 0 && k == prevNew && !n.strong) k = stepInMask(k, sc, iv > 0 ? 1 : -1);
        }
        while (k > hi) k -= 12;
        while (k < lo) k += 12;
        prevOld = u.n[i].pitch;
        prevNew = k;
        n.pitch = k;
        if (r.chance(0.12f) && n.dur > 0.9f) n.vel += 0.05f;
    }
    if (cadence && !v.n.empty()) {
        auto& n = v.n.back();
        int t = nearestInMask(n.pitch, (uint16_t)(1u << tonic | 1u << mod(tonic + 7, 12)));
        if (std::abs(t - n.pitch) <= 4) n.pitch = t;
        n.dur = std::max(n.dur, 1.2f);
    }
    return v;
}

std::vector<Composer::Mel> Composer::makeTheme(const std::vector<BarChords>& ch, uint64_t seed, char letter, int bars, float dens, float leap, int lo, int hi, float centre, LeadKind kind, const std::vector<Pattern>& cells, float stretch, Mode mode) {
    Rng r(seed);
    std::vector<Mel> out;
    int ub = bars >= 8 ? 2 : (bars >= 4 ? 1 : 1);
    if (stretch > 1.5f && bars % 2 == 0) ub = std::max(ub, 2);
    int units = bars / ub;
    static const char* hook[] = {"AaBC", "ABaC", "AaaC", "ABAC", "AAaC"};
    static const char* head[] = {"ABaC", "AaBC", "ABbC"};
    static const char* riff[] = {"AAaC", "AaAB", "AaBa"};
    static const char* drift[] = {"A-a-", "AB-C", "A-B-", "-A-a"};
    static const char* solo[] = {"AaBC", "ABbC", "ABCB", "A-aB"};
    const char* plan;
    switch (kind) {
        case LeadKind::Riff: plan = riff[r.i(3)]; break;
        case LeadKind::Drift: plan = drift[r.i(4)]; break;
        case LeadKind::Head: plan = head[r.i(3)]; break;
        case LeadKind::Solo: plan = solo[r.i(4)]; break;
        case LeadKind::Sequence: plan = "AsSC"; break;
        default: plan = hook[r.i(5)]; break;
    }
    if (bars == 12) { plan = "A-a-BC"; units = 6; ub = 2; }
    int plen = (int)std::strlen(plan);
    std::vector<Unit> made((size_t)units);
    Unit A, B;
    int prev = nearestInMask((int)centre - 1 + r.i(4), ch[0][0].second.mask()), shapeA = r.i(6);
    for (int i = 0; i < units; i++) {
        int b0 = i * ub;
        bool last = i == units - 1, again = i >= plen;
        char c = plan[i % plen];
        if (last && c != '-' && kind != LeadKind::Riff) c = again ? 'e' : 'C';
        Unit u;
        float up = i % plen == 2 ? 2.5f : 0.f;                  // the third unit reaches the highest
        if (c == '-') continue;
        if (again && c != 'e') u = varyUnit(made[(size_t)(i % plen)], ch, b0, r.chance(0.3f) ? r.i(3) - 1 : 0, lo, hi, false, r, mode);
        else if (c == 'e') u = varyUnit(made[(size_t)(plen - 1)].n.empty() ? A : made[(size_t)(plen - 1)], ch, b0, 0, lo, hi, true, r, mode);
        else if (c == 'A' && A.n.empty()) { u = makeUnit(ch, b0, ub, r, dens, leap, lo, hi, centre, cells, stretch, prev, shapeA, false, mode); A = u; }
        else if (c == 'A') u = varyUnit(A, ch, b0, 0, lo, hi, false, r, mode);
        else if (c == 'a') u = varyUnit(A, ch, b0, r.chance(0.55f) ? (r.chance(0.6f) ? 1 : 2) : 0, lo, hi, false, r, mode);
        else if (c == 's') u = varyUnit(A, ch, b0, -1, lo, hi, false, r, mode);
        else if (c == 'S') u = varyUnit(A, ch, b0, -2, lo, hi, false, r, mode);
        else if (c == 'B' && B.n.empty()) { u = makeUnit(ch, b0, ub, r, clamp01(dens * 1.12f), leap, lo, hi, centre + up, cells, stretch, prev, r.i(6), false, mode); B = u; }
        else if (c == 'B' || c == 'b') u = varyUnit(B, ch, b0, c == 'b' ? 1 : 0, lo, hi, false, r, mode);
        else u = makeUnit(ch, b0, ub, r, dens * 0.85f, leap, lo, hi, centre, cells, stretch, prev, r.chance(0.6f) ? 2 : 0, true, mode);
        if (generation >= EnsembleGeneration && kind == LeadKind::Hook && letter == 'b' &&
            bars == 8 && i == 2 && !A.n.empty()) {
            // The fifth bar recalls the start of the chorus. Keep the
            // second bar of the new idea and refit both to the current chords.
            auto split = [&](const Mel& n) { return n.pos >= beats - 0.001f; };
            u.n.erase(u.n.begin(), std::find_if(u.n.begin(), u.n.end(), split));
            u.n.insert(u.n.begin(), A.n.begin(), std::find_if(A.n.begin(), A.n.end(), split));
        }
        made[(size_t)i] = u;
        if (!u.n.empty()) prev = u.n.back().pitch;
        for (auto n : u.n) { n.pos += (float)b0 * beats; out.push_back(n); }
    }
    return out;
}

void Composer::lead(BarOut& o) {
    Section& S = form[sec];
    char L = S.letter;
    const bool develop = generation >= PhraseGeneration;
    // A second, slow voice under the richest parts.
    auto counter = [&](bool on) {
        if (!on || !slots[CCounter].on) return;
        const Patch& p = patches()[(size_t)slots[CCounter].patch];
        const auto& chords = chordsAt(bar);
        for (size_t i = 0; i < chords.size(); i++) {
            const auto& [at, c] = chords[i];
            uint16_t guide = 1u << mod(c.root + (c.third < 0 ? 7 : c.third), 12) | 1u << mod(c.root + (c.seventh > 0 ? c.seventh : 7), 12) | (c.ninth > 0 ? 1u << mod(c.root + 2, 12) : 0);
            int lo = std::max(p.lo, 53), k = nearestInMask(lastCounter, guide);
            while (k < lo) k += 12;
            while (k > (develop ? std::min(p.hi, 74) : 74)) k -= 12;
            float len = chords.size() > 1 ? beats / 2 : beats;
            if (develop) {
                len = (i + 1 == chords.size() ? beats : chords[i + 1].first) - at;
                if (len <= 0 || k < p.lo) continue;
            }
            note(o, CCounter, at, len * 0.98f, (float)k, 0.42f + 0.22f * intensity);
            o.notes.back().swell = 0.3f;
            lastCounter = k;
        }
    };
    float dens = spec.traits[Density];
    bool wantCounter = (L == 'b' || L == 'd' || L == 'c' || L == 'p') && S.turn + (bar >= S.bars / 2) >= 1 && dens * 0.7f + intensity * 0.5f > 0.62f && Rng(combine(pieceSeed, (uint64_t)L * 3)).chance(0.7f);
    if (S.peak >= 0) {
        wantCounter = wantCounter && S.peak > 0;
        if (layer[RStab]) wantCounter = false;
    }
    if (generation >= EnsembleGeneration && layer[RLead] && (bar % 4 < 2 || layer[RComp2] || layer[RArp]))
        wantCounter = false;
    if (spec.src[RLead] < 0) { counter(wantCounter); return; }
    const Style& s = book()[(size_t)melodyStyle()];
    bool pianist = generation >= MixGeneration && spec.src[RLead] == styleIndex("piano");

    // Solos and middle parts may go to another instrument.
    if (!pianist && !clock.on && (L == 's' || L == 'c')) {
        uint64_t who = combine(lineUp(spec.src[RLead]), L == 's' ? 300 + (uint64_t)sec * 2 + (uint64_t)(S.bars >= 24 && bar >= S.bars / 2) : 299);
        std::string b;
        int p = soloist(who, develop ? slots[CComp].planned : slots[CComp].patch, &b);
        if (p >= 0 && Rng(combine(who, 1)).chance(0.35f + 0.6f * spec.variety)) setSlot(o, CLead, p, b, -5.5f);
    }
    if (layer[RLead] <= 0) { counter(wantCounter); return; }
    if (!slots[CLead].on) return;
    int leadPatch = develop ? slots[CLead].planned : slots[CLead].patch;
    Patch p = patches()[(size_t)leadPatch];
    if (spec.produced && !spec.blend && s.id == "flamenco" && metre == 6) {
        p.lo = 62;
        p.hi = 79;
    }
    if (spec.produced && !spec.blend && s.id == "ragtime" && std::string_view(p.fam) == "piano") {
        // Write the melody above the short left-hand chords from the
        // outset. Folding individual notes later can invert the motif.
        p.lo = 63;
        p.hi = 88;
    }
    if (pianist && std::string_view(p.fam) == "piano") {
        p.lo = 62;
        p.hi = 84;
    }
    Material& M = material(L);
    if (develop && (L == 'i' || L == 'o') && bar % 4 >= 2) return;

    if (!M.themed || (L == 's' && bar == 0) || (spec.locked[BandLead] && M.leadSrc != spec.src[RLead])) {
        // Even when a short intro foreshadows it, write the whole verse or chorus.
        char theme = develop ? M.letter : L;
        Rng r(combine(combine(pieceSeed, (uint64_t)theme), 31 + (L == 's' ? (uint64_t)sec : 0)));
        // A written idiom has its own continuation too. For most main
        // sections keep that rhythm vocabulary across the whole theme.
        // Retain the full book for solos and some contrasting sections.
        const auto& common = styles()[melodyStyle()].cells;
        size_t begin = 0;
        if (spec.produced && theme != 's' && s.cells.size() > common.size() &&
            combine(pieceSeed, (uint64_t)theme + 0x726879) % 4 != 0 &&
            std::equal(common.begin(), common.end(), s.cells.begin(),
                [](const Pattern& a, const Pattern& b){ return a.raw == b.raw; }))
            begin = common.size();
        std::vector<Pattern> cells(s.cells.begin() + begin, s.cells.end());
        if (metre == 3 || metre == 6) for (auto& c : metreCells(metre)) cells.push_back(c);
        float d = clamp01(s.dens * 0.6f + spec.traits[Melody] * 0.35f + (have.traits[Melody] >= 0 ? (have.traits[Melody] - 0.5f) * 0.5f : 0.f));
        float leap = clamp01(s.leap + (have.traits[Melody] >= 0 ? (have.traits[Melody] - 0.5f) * 0.4f : 0.f));
        if (generation >= StyleGeneration && s.kind == LeadKind::Hook) {
            // Broader notes in the chorus and a more conversational verse.
            if (theme == 'b') d *= 0.86f;
            if (theme == 'p') d = clamp01(d + 0.08f);
        }
        float centre = 0.5f * (float)(p.lo + p.hi) - 1 + (theme == 'b' ? 2.f : (theme == 'c' ? 0.f : -2.f));
        centre = clampf(centre, 60, 78);
        if (p.hi < 74) centre = 0.5f * (float)(p.lo + p.hi);
        int lo = std::max(p.lo, (int)centre - 11), hi = std::min(p.hi, (int)centre + 13);
        float st = (bpm > 150 && s.s8 < 0.5f) || (bpm > 210) ? 2.f : 1.f;
        if (spec.locked[BandLead] && spec.stretch[RLead] != 1.f) st = spec.stretch[RLead];
        if (L == 's') {
            M.theme.clear();
            M.themeBars = S.bars;
            int block = M.chords.size() == 12 ? 12 : (S.bars >= 8 ? 8 : 4);
            for (int b = 0; b < S.bars; b += block) {
                std::vector<BarChords> part;
                for (int k = 0; k < block; k++) part.push_back(M.chords[(size_t)(b + k) % M.chords.size()]);
                float x = (float)b / (float)S.bars;
                float activity = d * lerp(1.0f, 1.45f, x) + 0.12f * spec.traits[Improv];
                float lift = 4 * x;
                if (generation >= StyleGeneration) {
                    // The middle chorus stretches out. Leave headroom for
                    // the later high notes, then hand the melody back.
                    const float arc = std::sin(kPi * std::min(1.f, x * 0.85f));
                    activity = d * (0.78f + 0.62f * arc) + 0.1f * spec.traits[Improv];
                    lift = 6 * arc - 2;
                }
                auto t = makeTheme(part, r.next(), L, block, clamp01(activity), clamp01(leap + 0.15f), lo, hi, centre + lift, LeadKind::Solo, cells, st, M.mode);
                for (auto n : t) { n.pos += (float)b * beats; M.theme.push_back(n); }
            }
        } else {
            M.themeBars = std::max(8, (int)M.chords.size());
            if (S.bars < 8 && (!develop || (theme != 'a' && theme != 'b'))) M.themeBars = 4;
            std::vector<BarChords> part;
            for (int k = 0; k < M.themeBars; k++) part.push_back(M.chords[(size_t)k % M.chords.size()]);
            M.theme = makeTheme(part, r.next(), theme, M.themeBars, d, leap, lo, hi, centre, s.kind, cells, st, M.mode);
        }
        M.leadSrc = spec.src[RLead];
        M.themeKey = tonic;
        M.phraseStart = -1;
        M.themed = true;
    }

    // Quote the hook once before the long closing note.
    if (L == 'e' && !(generation >= MotifGeneration && bar == 0)) {
        if (bar < S.bars - 2 || bar == S.bars - 1) return;
        float length = beats * 1.6f;
        uint16_t tones = chordsAt(bar)[0].second.mask();
        if (develop) {
            // Hold a common tone through the cadence or release before the change.
            for (int j = 0; j < 2; j++) for (auto& [pos, chord] : chordsAt(bar + j)) {
                float at = (float)j * beats + pos;
                if (at >= length) break;
                uint16_t common = tones & chord.mask();
                if (!common) { length = at * 0.97f; break; }
                tones = common;
            }
        }
        int centre = (p.lo + p.hi) / 2;
        if (generation >= MotifGeneration && !M.phrase.empty())
            centre = std::clamp(M.phrase.back().pitch, p.lo + 4, p.hi - 4);
        int k = nearestInMask(centre, tones);
        if (generation >= StyleGeneration && (tones >> tonic & 1)) {
            int home = nearestInMask(centre, 1u << tonic);
            if (home >= p.lo && home <= p.hi) k = home;
        }
        note(o, CLead, 0, length, (float)k, 0.55f);
        o.notes.back().swell = -0.5f;
        return;
    }
    if (develop) phrase(M, s, p);
    const auto& melody = develop ? M.phrase : M.theme;
    int tb = develop ? bar % 2 : bar % M.themeBars;
    float from2 = (float)tb * beats, to2 = from2 + beats;
    Rng r(combine(combine(pieceSeed, 7000 + (uint64_t)sec), (uint64_t)bar));
    float improv = spec.traits[Improv], change = develop ? 0.f : (float)std::min(3, S.turn + bar / M.themeBars) * (0.05f + 0.18f * improv * spec.variety * 2);
    // State the hook clearly before ornamenting its answer. Random grace
    // notes here used to obscure the link between verse and chorus.
    const bool openingCall = generation >= StyleGeneration && !bar && std::strchr("abd", L);
    float orn = s.orn * (0.5f + 0.6f * improv), loud = (0.84f + 0.2f * intensity) * (L == 'k' || L == 'i' || L == 'o' ? 0.86f : 1.f);
    uint16_t km = keyMask(M.mode);
    bool harmony = s.harm > 0 && (L == 'b' || L == 'c') && S.turn + (bar >= 8) > 0 && Rng(combine(pieceSeed, 311)).chance(s.harm);
    if (S.peak == 0 || (S.peak > 0 && layer[RStab])) harmony = false;
    // Only the accented syllables of the final hook get a second voice.
    // Keep the quick notes, answers and sparse arrangements clear.
    const bool duet = S.peak == 1 && bar % 4 < 2 && s.kind == LeadKind::Hook &&
                      dens >= 0.4f && spec.traits[Melody] >= 0.35f && !have.families;
    if ((L == 'i' || L == 'o') && tb % 4 >= 2) return;
    const Patch& playingPatch = patches()[(size_t)slots[CLead].patch];
    int range = playingPatch.hi;
    for (const Mel& n : melody) {
        if (n.pos < from2 - 0.001f || n.pos >= to2 - 0.001f) continue;
        float at = n.pos - from2, d = n.dur, v = n.vel * loud;
        int k = n.pitch;
        while (k > range) k -= 12;
        while (k < playingPatch.lo) k += 12;
        Chord c = chordAt(chordsAt(bar), at);
        uint16_t sc = chordScale(km, c);
        if (!n.strong && r.chance(change * 0.35f)) continue;                                        // leave a note out
        if (n.strong && !(c.mask() >> mod(k, 12) & 1) && d > 0.9f) k = nearestInMask(k, c.mask());
        if (d >= 0.95f && r.chance(change)) {                                                       // fill a long note with a turn
            int up = stepInMask(k, sc, r.chance(0.6f) ? 1 : -1);
            note(o, CLead, at, d * 0.5f, (float)k, v);
            note(o, CLead, at + d * 0.5f, d * 0.25f, (float)up, v * 0.85f);
            note(o, CLead, at + d * 0.75f, d * 0.25f, (float)k, v * 0.88f);
            continue;
        }
        if (!openingCall && s.kind == LeadKind::Tune && d >= 0.45f && (!develop || (&n != &melody.back() && at + 0.12f < beats)) && r.chance(orn * 0.35f)) {
            int cut = stepInMask(k, sc, 1);
            if (develop && cut > range) cut = stepInMask(k, sc, -1);
            note(o, CLead, at, 0.12f, (float)cut, v * 0.7f);
            note(o, CLead, at + 0.12f, d - 0.12f, (float)k, v);
            continue;
        }
        note(o, CLead, at, d, (float)k, v);
        NoteOut& e = o.notes.back();
        if (p.mono && d >= 0.45f && r.chance(orn * (n.strong ? 0.55f : 0.25f))) { e.slide = r.chance(0.65f) ? -1.f : -2.f; e.slideTime = r.range(0.05f, 0.12f); }
        if (p.mono && d >= 1.4f && r.chance(0.5f)) e.swell = 0.4f;
        // On the return of a piano chorus, play the accented melody
        // in two-note harmony within the span of the right hand.
        if (pianist && S.peak > 0 && n.strong && d >= 0.45f && k >= 66 &&
            std::string_view(p.fam) == "piano" && spec.traits[Density] >= 0.35f) {
            int inner = nearestInMask(k - 4, c.mask(), -1);
            if (inner >= 62 && inner <= k - 3 && inner >= k - 7) {
                float held = std::min(d, beats - at);
                if (generation >= StyleGeneration) for (auto& [pos, chord] : chordsAt(bar))
                    if (pos > at && !chord.has(inner)) held = std::min(held, pos - at);
                note(o, CLead, at, held * 0.88f, (float)inner, v * 0.73f, 4.f);
            }
        }
        if ((harmony && d >= 0.2f) || (duet && n.strong && d >= 0.45f)) {
            int h = nearestInMask(stepInMask(k, sc, -2), n.strong ? c.mask() : sc, -1);
            const Slot& cs = slots[CCounter];
            if (develop && cs.on) {
                const Patch& second = patches()[(size_t)cs.patch];
                while (h > second.hi) h -= 12;
                if (h < second.lo) continue;
                for (auto& [pos, chord] : chordsAt(bar)) if (pos > at && !chord.has(h)) d = std::min(d, pos - at);
                d = std::min(d, beats - at);
            }
            if (cs.on && h < k && (harmony || (k - h >= 3 && k - h <= 9)))
                note(o, CCounter, at, d, (float)h, v * 0.8f);
        }
    }
    if (!harmony) counter(wantCounter);
}

// ---------------------------------------------------------------- transitions and atmosphere

void Composer::effects(BarOut& o) {
    Section& S = form[sec];
    char L = S.letter;
    Rng r(combine(combine(pieceSeed, 8000 + (uint64_t)sec), (uint64_t)bar));
    bool begin = bar == 0 && pieceBar > 0, nextBig = bar == S.bars - 1 && sec + 1 < form.size() && std::strchr("bd", form[sec + 1].letter);
    if (begin && (L == 'b' || L == 'd' || L == 's' || (L == 'a' && S.turn > 0) || L == 'c') && layer[RHats] + layer[RKick] > 0 && r.chance(spec.crash + 0.1f)) note(o, CCym, 0, 3, 49, 0.55f + 0.3f * intensity);
    if (begin && (L == 'd' || (L == 'b' && spec.rise > 0.4f)) && r.chance(spec.rise)) note(o, CImpact, 0, 2, 36, 0.6f + 0.3f * intensity);
    if (L == 'k' && begin && spec.rise > 0.3f) note(o, CImpact, 0, 2, 36, 0.6f);
    if (L == 'e' && bar == S.bars - 2 && layer[RKick] + layer[RSnare] > 0) { note(o, CKick, 0, 0.5f, 36, 0.8f); note(o, CCym, 0, 3, 49, 0.7f); }
    // Noise that rises towards the big moment.
    if (L == 'u' && bar % 4 == 0 && spec.rise > 0.2f) { float len = std::min(4.f, (float)(S.bars - bar)) * beats; note(o, CRiser, 0, len - 0.1f, 60, 0.45f + 0.25f * (float)(bar + 4) / (float)S.bars); }
    else if (nextBig && L != 'u' && spec.rise > 0.25f && r.chance(spec.rise)) note(o, CRiser, 0, beats - 0.05f, 62, 0.45f);
    if (layer[RTex] > 0 && slots[CTex].on && bar % 4 == 0) note(o, CTex, 0, beats * 4 + 0.6f, 60, 0.7f);
    if (L == 'k' || L == 'u') {
        for (int c : {CComp, CComp2}) o.autos.push_back({0, c, AutoKind::Cut, lerp(0.35f, 1.f, (float)(bar + 1) / (float)S.bars), beats});
    } else if (bar == 0) for (int c : {CComp, CComp2, CArp, CPad, CBass}) o.autos.push_back({0, c, AutoKind::Cut, 1, 0.5f});
    if (L == 'i' && spec.traits[Dance] > 0.7f && spec.traits[Acoustic] < 0.4f) for (int c : {CComp, CArp}) o.autos.push_back({0, c, AutoKind::Cut, lerp(0.3f, 0.95f, (float)(bar + 1) / (float)S.bars), beats});
    // The last beat before a drop belongs to silence and echo.
    if (L == 'u' && bar == S.bars - 1) {
        float cut = beats - 1;
        for (size_t i = 0; i < o.notes.size();) { int c = o.notes[i].ch / 2; if (o.notes[i].beat >= cut - 0.02f && c != CRiser && c != CSnare) o.notes.erase(o.notes.begin() + (long)i); else { if (c == CPad || c == CComp) o.notes[i].dur = std::min(o.notes[i].dur, cut - o.notes[i].beat); i++; } }
    }
}

}  // namespace mg
