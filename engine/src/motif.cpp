// A short idea shared by the verse, chorus and drop. Its rhythm belongs to
// this piece. The harmony, register and continuation belong to the section.
#include "compose.h"

namespace mg {

void Composer::makeMotif() {
    const Style& s = book()[(size_t)melodyStyle()];
    Rng r(combine(pieceSeed, hashStr("motif")));
    const bool sparse = s.kind == LeadKind::Drift || spec.traits[Melody] < 0.25f;
    const bool busy = s.kind == LeadKind::Sequence || s.kind == LeadKind::Tune;
    const float density = 0.65f * s.dens + 0.35f * spec.traits[Melody];
    const int want = sparse ? 3 : std::clamp((int)std::lround(2 + density * beats + r.range(-0.7f, 0.7f)), 3, busy ? 6 : 5);
    // Favour a rhythm with at least one contrast in note lengths. Keep
    // swing, Latin anticipations and the grouping of compound metres.
    Lottery rhythm(r.next());
    std::vector<std::vector<Ev>> choices;
    auto consider = [&](const Pattern& pattern, bool local = false) {
        if (pattern.metre != 4 && pattern.metre != metre) return;
        auto v = events(pattern, 0, 1);
        if (v.size() < 3 || v.front().pos >= beats * 0.4f) return;
        float weight = std::exp(-std::abs((float)v.size() - want) * 1.3f);
        if (metre != 4 && pattern.metre == metre) weight *= 6;
        float shortest = beats, longest = 0;
        for (size_t j = 0; j < v.size(); ++j) {
            float gap = (j + 1 < v.size() ? v[j + 1].pos : beats) - v[j].pos;
            shortest = std::min(shortest, gap);
            longest = std::max(longest, gap);
        }
        if (longest > 1.4f * shortest) weight *= 2.5f;
        if (shortest < 0.45f && (spec.bpm > 145 || sparse)) weight *= 0.25f;
        if (have.rhythm == Syncopated && v.front().pos > 0) weight *= 3;
        if (generation >= StyleGeneration) {
            // A long last syllable makes room for a breath. Reels and
            // sequences keep moving, riffs often enter off the beat.
            if (s.kind == LeadKind::Hook || s.kind == LeadKind::Theme) {
                if (beats - v.back().pos >= 0.95f) weight *= 2;
                if (shortest < 0.4f && s.family != "world") weight *= 0.45f;
            }
            if (busy && longest <= 2.1f * shortest) weight *= 3;
            if (v.front().pos > 0 && (s.kind == LeadKind::Riff || s.kind == LeadKind::Head)) weight *= 2;
            if (have.rhythm == Steady && v.front().pos > 0) weight *= 0.15f;
        }
        // The general "folk", "sync" etc. cells appear in many books.
        // Give the style's own written rhythms the opening statement
        // more often, keeping the general pool available for variation.
        if (local) weight *= 4.f;
        rhythm.add(hashStr(pattern.raw), weight);
        choices.push_back(std::move(v));
    };
    const auto& common = styles()[melodyStyle()].cells;
    for (size_t i = 0; i < s.cells.size(); ++i)
        consider(s.cells[i], spec.produced && (i >= common.size() || s.cells[i].raw != common[i].raw));
    if (metre == 3 || metre == 6) for (auto& cell : metreCells(metre)) consider(cell);

    std::vector<Ev> pattern;
    if (rhythm.winner >= 0) pattern = std::move(choices[(size_t)rhythm.winner]);
    else {
        // Some atmospheric parts have only one or two attacks per bar.
        float start = r.chance(0.3f) ? 0.5f : 0;
        float middle = metre == 6 ? 1.5f : start + 0.5f * (float)(2 + r.i(beats >= 4 ? 3 : 2));
        float end = std::max(middle + 0.5f, beats - (r.chance(0.6f) ? 1.f : 1.5f));
        pattern = {{start, middle - start, 'x'}, {middle, end - middle, 'x'}, {end, beats - end, 'x'}};
    }
    const int count = std::min((int)pattern.size(), sparse ? 3 : busy ? 6 : 5);
    // Give the line a landmark: a skip, often after a pickup or a repeated
    // syllable, followed by a step back. Each seed writes its own intervals.
    int dir = r.chance(0.6f) ? 1 : -1;
    int leap = r.chance(0.25f + s.leap * 0.5f) ? 3 : 2;
    int pivot = 1 + r.i(count - 2);
    if (count == 3 && r.chance(0.35f)) pivot = 2;
    int steps = 0;
    // Thin fast patterns evenly, without losing their first and last accents.
    auto index = [&](int j) { return (size_t)j * (pattern.size() - 1) / (count - 1); };
    for (int i = 0; i < count; ++i) {
        const auto& e = pattern[index(i)];
        bool last = i + 1 == count;
        float gap = (last ? beats : pattern[index(i + 1)].pos) - e.pos;
        float dur = gap * (sparse ? 0.97f : 0.91f);
        if (s.kind == LeadKind::Riff && !last) dur = std::min(dur, e.dur * 1.15f);
        if (generation >= StyleGeneration && busy) {
            // Run towards a turning point and step back in sequence.
            if (i) steps += (i <= pivot ? dir : -dir) * (i == pivot && leap == 3 ? 2 : 1);
        } else if (generation >= StyleGeneration && s.kind == LeadKind::Riff) {
            // Repeat a short rhythmic pedal around one displaced accent.
            steps = i == pivot ? dir * leap : (i == pivot + 1 && leap == 3 ? dir : 0);
        } else if (i == pivot) steps += dir * leap;
        else if (i == pivot + 1) steps -= dir;
        else if (i > 0 && i < pivot) {
            if (!r.chance(0.36f)) steps += r.chance(0.6f) ? -dir : dir;
        } else if (i > pivot) steps += r.chance(0.75f) ? -dir : dir;
        motif.push_back({e.pos, dur, steps, generation >= StyleGeneration && e.c == 'X'});
    }
}

// Replace the call, never the entire phrase. On alternate statements let
// the original second bar through so that each section has its own reply.
// Return the number of notes whose contour the voice leading should retain.
int Composer::recallMotif(Material& m, const Style& style, const Patch& patch, int first, int previous) {
    const Section& section = form[sec];
    const char letter = section.letter;
    const bool peak = letter == 'b' || letter == 'd';
    const bool quiet = style.kind == LeadKind::Drift || spec.traits[Melody] < 0.25f;
    const bool quote = letter == 'i' || letter == 'o' || letter == 'e' || letter == 'k';
    const bool solo = generation >= StyleGeneration && letter == 's' &&
                      (!first || (section.bars >= 12 && first == section.bars - 4));
    if (motif.empty() || first % 4 || !(peak || letter == 'a' || quote || solo)) return 0;
    if (first && !solo && (quiet || first % 16 == 12 || quote)) return 0;

    // Always use the written form rather than a playback counter. A jump,
    // a replay or a shortened intro must produce the same variation.
    const int statement = first / 4;
    const int turn = section.turn;
    const int transposeBy = mod(m.key - m.themeKey + 6, 12) - 6;
    const uint16_t scale = scaleMask(m.key, m.mode);
    const auto& changes = m.chords[(size_t)first % m.chords.size()];
    const Chord chord = chordAt(changes, motif.front().pos);
    int centre = std::clamp((patch.lo + patch.hi) / 2 - 1, 62, 73);
    const int lift = peak ? 2 : -1;
    int rise = statement % 2 ? (peak ? 3 : -2) : 0;
    if (turn && peak && spec.variety > 0.2f) rise += std::min(turn, 2);
    if (generation >= StyleGeneration) {
        if (peak) rise += section.peak == 1 ? 2 : 1;
        if (solo) rise = first ? 4 : -2;
    }
    int target = centre + lift + rise - motif.back().steps;
    // Move the entire figure closer to the preceding phrase before
    // asking the pitch fitter to adjust individual notes.
    if (previous >= 0) target = std::clamp(target, previous - 7, previous + 7);
    int anchor = nearestInMask(std::clamp(target, patch.lo + 4, patch.hi - 4), chord.mask());
    const uint16_t tones = chordScale(scale, chord);
    const float dynamics = (0.75f + 0.28f * spec.traits[Melody]) * (quote ? 0.84f : 1.f);
    auto pitch = [&](int steps) { return stepInMask(anchor, tones, steps) - transposeBy; };
    std::vector<Mel> line;
    for (const auto& n : motif) {
        bool stress = n.accent || n.pos == motif.front().pos || n.dur >= 0.95f;
        line.push_back({n.pos, n.dur, pitch(n.steps), dynamics * (stress ? 0.86f : 0.74f), 0, stress});
    }
    int head = (int)line.size();
    // Frame the solo with the song's motif but keep the improvised reply.
    // In the main sections vary both the sequence and the landing.
    bool originalReply = solo || (statement % 2 && !quiet);
    if (originalReply) {
        auto reply = std::find_if(m.phrase.begin(), m.phrase.end(), [&](const Mel& n) { return n.pos >= beats - 0.001f; });
        if (reply != m.phrase.end()) {
            int distance = reply->pitch - line.back().pitch;
            int move = std::clamp(distance, -5, 5) - distance;
            for (; reply != m.phrase.end(); ++reply) {
                line.push_back(*reply);
                line.back().pitch += move;
            }
        }
    }
    if (!quote && !originalReply && first + 1 < section.bars) {
        const float amount = clamp01(spec.variety + 0.4f * spec.traits[Improv]);
        const int version = amount < 0.15f ? 0 : (turn + statement / 2 + (int)peak) % 4;
        const int direction = motif.back().steps >= 0 ? 1 : -1;
        const int shift = version == 1 ? direction : version == 2 ? -direction : 0;
        const int size = quiet ? 1 : std::min(head - 1, version == 2 ? 3 : 2);
        // Keep a gap before the next idea. On a late pickup shorten the echo.
        float landing = beats + (beats >= 4 ? 2.f : 1.5f);
        if (beats >= 4 && !quiet && motif.back().pos >= 3 && motif.front().pos > 0)
            landing += 0.5f;
        if (version == 1 && !quiet) landing += 0.5f;
        if (version == 3 && !quiet) landing -= 0.5f;
        for (int j = 0; j < size; ++j) {
            const auto& n = motif[(size_t)j];
            float at = beats + n.pos + (version == 1 || (quiet && version == 3) ? 0.5f : 0);
            if (at > landing - 0.4f) break;
            int k = version == 3 ? -n.steps : n.steps + shift;
            line.push_back({at, std::min(n.dur, landing - at), pitch(k), 0.74f * dynamics, 0, j == 0});
        }
        int close = version == 1 ? direction * 2 : version == 2 ? -direction * 2 : 0;
        line.push_back({landing, 2 * beats - landing - 0.38f, pitch(close), 0.82f * dynamics, 0, true});
    }
    m.phrase = std::move(line);
    return head;
}

} // namespace mg
