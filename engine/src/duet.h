// How players of different genres listen to one another. Shared by duet.cpp, where they take turns, and together.cpp,
// where they are one band.
#pragma once
#include <cstring>
#include <limits>
#include <utility>
#include "manners.h"
#include "singers.h"
#include "stage.h"

namespace mg {
namespace company {

// How loud a solo instrument sounds at an open fader, before one counts how hard, how long and how high it is played
// (fitted to six hundred recorded songs, LUFS).
inline constexpr struct { const char* id; float db; } horns[] = {
    {"choir", -20.0f}, {"organ", -18.6f}, {"vibes", -18.3f}, {"accordion", -17.8f}, {"brass_synth", -17.1f},
    {"cavaquinho", -16.8f}, {"gtr_concert", -16.7f}, {"piano_soft", -16.7f}, {"gtr_jazz", -16.5f},
    {"saw_pluck", -16.3f}, {"gtr_clean", -16.2f}, {"gtr_jangle", -16.2f}, {"piano", -16.1f},
    {"guitarra_pt", -16.1f}, {"vocal_cut", -16.0f}, {"organ_stab", -16.0f}, {"requinto", -15.9f},
    {"synth_stab", -15.7f}, {"gtr_nylon", -15.7f}, {"strings_spic", -15.4f}, {"gtr_echo", -15.2f},
    {"arp_saw", -14.9f}, {"harmonium", -14.8f}, {"acordeon", -14.8f}, {"arp_square", -14.7f},
    {"lead_super", -14.7f}, {"violin", -14.6f}, {"oboe", -14.5f}, {"strings", -14.4f}, {"bell_dirt", -14.4f},
    {"lead_whistle", -14.4f}, {"gtr_twang", -14.3f}, {"lead_soft", -14.3f}, {"banjo", -14.3f},
    {"clarinets", -14.0f}, {"sitar", -13.9f}, {"charchetas", -13.8f}, {"gtr_steel", -13.7f}, {"talkbox", -13.6f},
    {"voice_ooh", -13.6f}, {"harmonica", -13.3f}, {"brass_stab", -13.3f}, {"lead_fm", -13.2f}, {"gtr_fuzz", -13.2f},
    {"piano_bright", -13.1f}, {"saxes", -12.9f}, {"gtr_lead", -12.8f}, {"lead_saw", -12.8f}, {"gtr_valve", -12.7f},
    {"lead_chip", -12.6f}, {"trumpets", -12.6f}, {"lead_square", -12.5f}, {"trumpet", -12.4f}, {"fm_bell", -12.4f},
    {"flute", -12.0f}, {"trombone", -11.9f}, {"trumpet_mute", -11.7f}, {"cello", -11.6f}, {"sax_tenor", -11.2f},
    {"sax_alto", -11.0f}, {"sitar_live", -10.8f}, {"gtr_dist", -10.4f}, {"clarinet", -10.3f}, {"lead_room", -9.6f},
};
template<class Tones> float loudnessOf(int patch, const std::vector<Tones>& tune) {
    static const auto list = [] {
        std::vector<float> v(patches().size(), -14.4f);
        for (auto& h : horns) if (const int i = patchIndex(h.id); i >= 0) v[(size_t)i] = h.db;
        return v;
    }();
    float hard = 0, sounding = 0, high = 0;
    int tones = 0, bars = 0;
    for (auto& bar : tune) {
        bars += !bar.empty();
        for (auto& t : bar) ++tones, hard += t.vel * t.vel, sounding += t.dur, high += (float)t.key;
    }
    if (tones < 4) return list[(size_t)patch] - 2.2f;
    return list[(size_t)patch] + 12.2f * std::log10(hard / (float)tones) + 4.6f * std::log10(std::max(.2f, sounding / (float)bars)) +
           1.1f * (high / (float)tones - 70) / 12;
}

// ---- a line, one tone at a time
template<class Tones> Tones upper(const std::vector<NoteOut>& notes, int ch) {
    Tones all, l;
    for (auto& n : notes) if (n.ch / 2 == ch && n.vel > .05f) all.push_back({n.beat, n.dur, (int)std::lround(n.key), n.vel});
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.at == b.at ? a.key > b.key : a.at < b.at; });
    for (auto& t : all) {
        if (!l.empty() && t.at - l.back().at < .07f) continue;            // the top of a chord is the tune
        if (!l.empty()) l.back().dur = std::min(l.back().dur, t.at - l.back().at);
        l.push_back(t);
    }
    return l;
}
// The words of a bar, one tone for every syllable. They have no pitch, but everybody has to know when they pause.
template<class Tones> Tones spoken(const BarOut& bar) {
    Tones l;
    for (auto& n : bar.notes) {
        const Block* b = n.ch / 2 == CVoice && n.singer >= 0 ? singers()[(size_t)n.singer].block((int)std::lround(n.key)) : nullptr;
        for (int i = (int)std::ceil(n.from * 4 - .01f); b && (float)i / 4 < n.from + n.dur * n.stride; ++i) {
            const auto s = syllableAt(*b, i);
            const float at = n.beat + ((float)i / 4 - n.from) / n.stride, length = .25f / n.stride;
            if (s.strength <= 0 || at >= bar.beats - .02f) continue;
            if (s.begins || l.empty()) l.push_back({at, length, 64, .4f + .5f * s.strength});
            else l.back().dur = at + length - l.back().at;
        }
    }
    return l;
}
// Where the second half of a beat falls: in the middle when it is straight, later when it swings.
inline float swingOf(const std::vector<NoteOut>& notes, int first = 0, int last = CStab) {
    float sum = 0;
    int late = 0, even = 0;
    for (auto& n : notes) {
        if (n.ch / 2 < first || n.ch / 2 > last || n.vel < .05f) continue;
        const float x = n.beat - std::floor(n.beat);
        if (x > .44f && x < .56f) ++even;
        else if (x >= .56f && x < .72f) ++late, sum += x;
    }
    if (first > 0 && first < last && late + even < 4) return swingOf(notes);
    return late > even ? sum / (float)late : .5f;
}
// Players used to another swing fall in with the band, each from where they are.
inline void swingTo(BarOut& part, float to) {
    for (int ch = 0; ch <= CStab; ++ch) {
        const float from = swingOf(part.notes, ch, ch);
        if (std::fabs(from - to) < .02f) continue;
        auto move = [&](float b) {
            const float whole = std::floor(b), x = b - whole;
            return whole + (x < from ? x * to / from : to + (x - from) * (1 - to) / (1 - from));
        };
        for (auto& n : part.notes) {
            if (n.ch / 2 != ch) continue;
            const float end = move(n.beat + n.dur);
            n.beat = move(n.beat), n.dur = std::max(.05f, end - n.beat);
        }
    }
}
// How much of the bar sounds without the soloists.
inline float filled(const BarOut& b) {
    std::vector<std::pair<float, float>> l;
    for (auto& n : b.notes) if (const int ch = n.ch / 2; ch <= CStab && ch != CLead && ch != CCounter) l.push_back({n.beat, n.beat + std::max(n.dur, ch <= CPerc ? .3f : .1f)});
    std::sort(l.begin(), l.end());
    float sum = 0, to = 0;
    for (auto& [a, e] : l) if (const float from = std::max(a, to), end = std::min(e, b.beats); end > from) sum += end - from, to = end;
    return sum / b.beats;
}
// Where the ear stops waiting for the line: a last long note may ring on under the answer.
template<class Tones> float restsAt(const Tones& l) { return l.empty() ? 0.f : l.back().at + std::min(l.back().dur, .9f); }
template<class Tones> float centre(const Tones& l) {
    if (l.empty()) return 0;
    float a = 0;
    for (auto& t : l) a += (float)t.key;
    return a / (float)l.size();
}
inline std::vector<float> only(int genre) {
    std::vector<float> w(styles().size(), 0.f);
    w[(size_t)genre] = 1;
    return w;
}
inline bool byHand(const Settings& s) { return std::any_of(std::begin(s.band), std::end(s.band), [](int i) { return i >= 0; }); }
using Shares = std::vector<std::pair<int, float>>;
// What a stroke adds to how hard a kit is played. The foot and the snare are most of it.
inline float poundOf(int chan, float vel) { return vel * vel * (chan == CKick ? 1.f : chan == CSnare ? .6f : .15f); }
inline Shares sharesOf(const Shares& list) {
    Shares w;
    float sum = 0;
    for (auto& [i, x] : list) {
        if (i < 0 || i >= (int)styles().size() || !(x > 0)) continue;
        sum += x;
        auto it = std::find_if(w.begin(), w.end(), [i = i](auto& y) { return y.first == i; });
        if (it == w.end()) w.push_back({i, x}); else it->second += x;
    }
    for (auto& x : w) x.second /= sum;
    return w;
}
inline bool knows(const Shares& w, int genre) { return std::any_of(w.begin(), w.end(), [&](auto& x) { return x.first == genre; }); }
inline float shareIn(const Shares& w, int genre) {
    for (auto& [i, x] : w) if (i == genre) return x;
    return 0;
}
// The genre somebody has just added to the ones that were there. A completely new choice has none.
inline int newcomer(const Shares& before, const Shares& after) {
    int found = -1;
    bool stayed = false;
    for (auto& [i, x] : after) if (knows(before, i)) stayed = true; else found = i;
    return stayed ? found : -1;
}
// A second voice by the book: it moves where the tune holds, keeps to the notes that tell one chord from the next,
// goes against the tune rather than along with it and never crosses it.
template<class Tones> Tones shadow(const Tones& tune, const std::vector<NoteOut>& band, const std::vector<std::pair<float, Chord>>& chords, uint16_t key, float beats, bool below, bool inside, int lo, int hi, int& last, int& above) {
    std::vector<float> posts{0};
    if (beats > 3.4f) posts.push_back(2);
    for (auto& [at, c] : chords) if (std::none_of(posts.begin(), posts.end(), [&, at = at](float x) { return std::fabs(x - at) < .3f; })) posts.push_back(at);
    std::sort(posts.begin(), posts.end());
    Tones l;
    for (size_t i = 0; i < posts.size(); ++i) {
        const float at = posts[i], end = i + 1 < posts.size() ? posts[i + 1] : beats;
        const typename Tones::value_type* now = nullptr;
        for (auto& t : tune) if (t.at < at + .4f && t.at + t.dur > at - .1f) now = &t;
        if (!now) for (auto& t : tune) if (!now && t.at > at) now = &t;
        const int top = now ? now->key : above ? above : (lo + hi) / 2 + 7;
        Chord c = chords.front().second;
        for (auto& [x, y] : chords) if (at >= x - .01f) c = y;
        float least = 1e9f;
        int best = -1;
        for (int k = lo; k <= hi; ++k) {
            if (!c.has(k) || (below ? k > top - 3 : k < top + 3)) continue;
            const int gap = std::abs(top - k) % 12, pc = mod(k - c.root, 12);
            float cost = .06f * (float)std::abs(k - (below ? std::max((lo + hi) / 2, top - 10) : std::min((lo + hi) / 2 + 5, top + 10)));
            if (last) cost += .55f * (float)std::abs(k - last) + (k == last ? .5f : 0.f);
            cost += gap == 3 || gap == 4 || gap == 8 || gap == 9 ? 0.f : gap == 7 || gap == 5 ? 1.f : gap == 0 ? 2.2f : 1.6f;
            if (pc != mod(c.third, 12) && !(c.seventh > 0 && pc == mod(c.seventh, 12))) cost += .7f;
            for (auto& n : band) {
                const int near = std::abs((int)std::lround(n.key) - k);
                if (n.ch / 2 > CBass && n.ch / 2 <= CStab && (near == 1 || near == 13) && std::min(n.beat + n.dur, end) - std::max(n.beat, at) > .2f) { cost += 2.5f; break; }
            }
            if (last && above) {
                const int a = top - above, b = k - last;
                if (a * b > 0) cost += gap == 0 || gap == 7 ? 4.f : 1.f;
            }
            if (cost < least) least = cost, best = k;
        }
        if (best < 0) continue;
        const bool holds = !now || now->at + now->dur > at + 1.3f;
        const float length = end - at;
        if (holds && length > 1.6f) {
            // The tune stands still, so this voice walks on to where it is going.
            const int way = below ? (best - 7 > lo ? -1 : 1) : inside && best + 5 > hi ? -1 : 1;
            l.push_back({at, length / 2, best, .62f});
            l.push_back({at + length / 2, length / 4, stepInMask(best, chordScale(key, c), way), .56f});
            l.push_back({at + length * .75f, length / 4, nearestInMask(stepInMask(best, chordScale(key, c), 2 * way), c.mask()), .58f});
        } else l.push_back({at, length, best, .62f});
        last = l.back().key, above = top;
    }
    return l;
}
inline unsigned roleBit(int ch) {
    static constexpr Role roles[] = {RKick, RSnare, RHats, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp, RLead, RLead, RStab};
    return ch >= 0 && ch <= CStab ? 1u << roles[ch] : 0;
}
inline constexpr unsigned rhythmSection = 1u << RKick | 1u << RSnare | 1u << RHats | 1u << RBass;

}  // namespace company

// What a soloist of another genre plays in one bar of a band: his own tune, an answer, or a voice beside the tune that is there.
struct Soloist {
    Composer& c;
    BarOut &o, &g;                                             // the bar of the band, and what the guest plays, on the channels of its own band
    const Composer::Tones& tune;                               // of the band's own soloist or its singer
    const uint16_t scale;
    const Composer::BarChords& chords;
    const Patch& horn;
    const int lo, hi;
    Composer::Tones said;                                      // tones chosen here, played on his instrument
    bool front = false;                                        // he has the tune

    Soloist(Composer& c, BarOut& o, BarOut& g, const Composer::Tones& tune);
    void bring(const BarOut& part, int ch, float from = -1);
    void leave(int ch, float from = -1);
    void say(Composer::Tone t, float level) { if (t.at < c.beats - .05f) t.vel *= level, said.push_back(t); }
    void together(bool thirds);
    void answer(const Composer::Reply& reply);
    void play(Composer::Way way, int k);                       // whatever the plan says for its bar k
    void finish();
};

}  // namespace mg
