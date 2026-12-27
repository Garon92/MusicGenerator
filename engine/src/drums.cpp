// The drummer keeps a two-bar idea, with room for an answer in bars 4 and 8.
// Work in straight beats here. The same warp as the bass is applied in note().
#include "compose.h"

namespace mg {

std::vector<Composer::Ev> Composer::drumPhrase(const Style& s, const DrumLine& line, Role role,
                                              int level, bool mainLine, bool hasOpen) const {
    const Section& section = form[sec];
    bool kick = role == RKick, hats = role == RHats;
    float stretch = spec.stretch[role];
    // A mixed kit still has one pulse. Keep half-time hats independent.
    if (generation >= EnsembleGeneration && spec.src[RKick] >= 0 &&
        spec.src[role] != spec.src[RKick] && !(hats && have.rhythm == HalfTime))
        stretch = spec.stretch[RKick];
    bool straight = have.rhythm == Steady;
    float variety = spec.variety * (straight ? 0.45f : 1.f);
    uint64_t seed = combine(combine(pieceSeed, hashStr(s.id)), (uint64_t)role);
    Rng player(seed);
    // Let the first half come back intact, including on a later verse.
    // Only the answer is re-picked for the next pair of phrases.
    int step = bar % 4;
    Rng reply(combine(seed, 100 + sec * 256 + bar / 4));
    bool answer = step == 3 && level > 0 && reply.chance(1.7f * variety);
    std::vector<Ev> out;
    auto add = [&](float pos, char c) {
        if (pos >= 0 && pos < beats && std::none_of(out.begin(), out.end(), [&](const Ev& e) {
                return std::fabs(e.pos - pos) < 0.01f;
            })) out.push_back({pos, 0.25f, c});
    };

    if (metre != 4 && line.pat.metre == 4) {
        // One voice per limb, even when a 4/4 kit layers claps, hats and rides.
        // 6/8 is in two, 7/8 in 2+2+3, 5/4 in 3+2.
        if (!mainLine) return {};
        float back = metre == 6 ? 1.5f : (metre == 3 ? 1.f : 2.f);
        if (kick) {
            add(0, 'X');
            if (metre == 5) add(3, 'x');
            if (level && player.chance(variety + 0.15f * level)) {
                float pickup = player.chance(0.5f) ? back - 0.5f : beats - 0.5f;
                if (step % 2 || level >= 2) add(pickup, 'o');
            }
        } else if (!hats) {
            add(back, 'x');
            if (metre == 3) add(2, 'o');
            if (metre == 5) add(4, 'x');
            if (metre == 7) add(3, 'o');
        } else {
            int space = player.i((int)(2 * beats));
            for (float b = 0; b < beats; b += 0.5f) {
                bool accent = metre == 6 ? b == 0 || b == 1.5f : std::floor(b) == b && (metre != 7 || b < 3);
                if (accent || (level && space != int(2 * b))) add(b, accent ? 'x' : 'o');
            }
            if (answer) add(beats - 0.25f, 'o');
        }
    } else {
        bool peak = hats && level >= 2 && !s.peakHats.empty();
        const auto& choices = kick ? s.kickPhrases : !hats ? s.rimPhrases : peak ? s.peakHats : s.hatPhrases;
        const Pattern* pat = &line.pat;
        // Keep sparse intros and specialist peak patterns. Start with a
        // characteristic kick/hat pair, then give choruses their own colour.
        bool choose = mainLine && (kick || hats || line.key == 37) && !choices.empty() && level > 0 && (level < 3 || peak);
        // A four-on-the-floor chorus (e.g. synth-pop) keeps all four kicks.
        bool floor = kick && pat->raw == "X...X...X...X...";
        if (choose && !floor && player.chance(std::min(0.91f, spec.variety * 2.f))) {
            int n = (int)choices.size();
            int i = player.i(n);
            if (section.letter == 'b' || section.letter == 'd') i = (i + 1) % n;
            if (straight) i = std::min(i, player.i(n));
            else if (have.rhythm == Syncopated) i = std::max(i, player.i(n));
            const Pattern& candidate = choices[(size_t)i];
            // Avoid losing a double-kick run, or emptying a busy chorus.
            if (level == 1 || peak || line.key == 37 || candidate.notes() * 5 * pat->bars.size() >= 4 * pat->notes() * candidate.bars.size())
                pat = &candidate;
        }
        out = events(*pat, bar, stretch);
        if (!mainLine || level == 0 || stretch != 1.f) return out;

        if (kick && !floor && !choices.empty() && answer && level < 3) {
            // Borrow only the final two beats from another foot pattern.
            auto tail = events(reply.pick(choices), bar, 1);
            std::erase_if(out, [](const Ev& e) { return e.pos >= 2; });
            for (auto e : tail) if (e.pos >= 2) out.push_back(e);
        } else if (hats && !choices.empty()) {
            // Take a breath before the last accent, or lead into it softly.
            // When the kit has a separate open hat it owns the offbeats.
            if (hasOpen) std::erase_if(out, [](const Ev& e) { return std::fmod(e.pos, 1.f) == 0.5f; });
            // In a layered break the ride already carries all the accents.
            if (peak && line.pat.raw == "oooooooooooooooo") for (auto& e : out) e.c = 'o';
            if (answer) {
                if (reply.chance(0.5f)) std::erase_if(out, [](const Ev& e) { return e.pos >= 2.5f && e.pos < 3 && e.c != 'X'; });
                else add(2.5f, 'o');
                if (line.key == 42 && reply.chance(0.55f)) add(3.75f, 'o');
            }
        } else if (role == RSnare && line.key == 38 && (step % 2) && !out.empty()) {
            // Soft left-hand pickup or echo. Never displace the backbeat.
            auto snare = std::find_if(out.begin(), out.end(), [](const Ev& e) { return e.c == 'X' || e.c == 'x'; });
            if (snare != out.end() && player.chance(variety * 1.5f)) {
                float pos = snare->pos + (player.chance(0.5f) ? -0.25f : 0.5f);
                if (answer && snare->pos == 1) pos += 2;
                add(pos, '3');
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const Ev& a, const Ev& b) { return a.pos < b.pos; });
    return out;
}

} // namespace mg
