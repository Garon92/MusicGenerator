// What the eyes see of a bar. The ring around the genres dances note by note, in the colour of whoever plays the note.
#include <algorithm>
#include <cmath>
#include "compose.h"
#include "singers.h"

namespace mg {
std::vector<Strike> strikesOf(const BarOut& bar) {
    struct Role { Strike::Kind kind; float weight; };
    static constexpr Role roles[ChanCount] = {
        {Strike::Kick, .95f}, {Strike::Snare, .8f}, {Strike::Light, .22f}, {Strike::Light, .5f}, {Strike::Light, .4f},
        {Strike::Bass, .6f}, {Strike::Chord, .5f}, {Strike::Chord, .45f}, {Strike::Chord, .5f}, {Strike::Chord, .34f},
        {Strike::Tune, 1.f}, {Strike::Tune, .8f}, {Strike::Chord, .55f}, {Strike::Light, 0}, {Strike::Light, 0},
        {Strike::Light, .5f}, {Strike::Kick, .7f}, {Strike::Tune, 1.f},
    };
    const float msInBeat = 60000 / (float)bar.bpm;
    std::vector<Strike> all;
    for (auto& n : bar.notes) {
        const Role& r = roles[n.ch / 2];
        if (n.ch / 2 == CVoice) {                              // every syllable is a stroke of its own
            const Block* words = bar.info.singer < 0 ? nullptr : singers()[(size_t)bar.info.singer].block((int)std::lround(n.key));
            for (int i = (int)std::ceil(n.from * 4 - .01f); words && (float)i / 4 < n.from + n.dur * n.stride; ++i)
                if (const float at = n.beat + ((float)i / 4 - n.from) / n.stride; at < bar.beats - .02f)
                    if (const auto s = syllableAt(*words, i); s.begins) all.push_back({at, 0, .45f + .55f * s.strength, r.kind, 64, n.guest});
            continue;
        }
        const float strength = r.weight * std::sqrt(std::clamp(n.vel, 0.f, 1.f));
        if (strength < .1f) continue;
        all.push_back({n.beat, n.ms, strength, r.kind, (uint8_t)std::clamp((int)std::lround(n.key), 0, 127), n.guest});
    }
    auto at = [&](const Strike& s) { return s.beat + s.ms / msInBeat; };
    std::stable_sort(all.begin(), all.end(), [&](auto& a, auto& b) { return at(a) < at(b); });
    std::vector<Strike> out;
    for (auto& s : all) {
        bool joined = false;
        for (size_t i = out.size(); i-- > 0 && (at(s) - at(out[i])) * msInBeat < 32;) {
            Strike& o = out[i];
            if (o.kind != s.kind || o.guest != s.guest) continue;
            if (s.key > o.key) o.key = s.key;                  // the top of a chord is what one hears
            o.strength = std::min(1.f, std::max(o.strength, s.strength) + .04f);
            joined = true;
            break;
        }
        if (!joined) out.push_back(s);
    }
    return out;
}
}  // namespace mg
