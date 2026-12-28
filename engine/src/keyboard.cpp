// The same note on a keyboard can be the top of the tune, an inner
// voice held under a finger, or the bass note caught by the pedal.
#include "players.h"

namespace mg {
namespace {
bool onBeat(float at) { return std::fabs(at - std::round(at)) < 0.015f; }

void touch(Performance& m, Player& hand, int channel) {
    const auto& line = hand.notes;
    const auto& tune = m.part[CLead];
    const std::string_view family = hand.patch->fam, id = hand.patch->id;
    const bool piano = family == "piano", organ = family == "organ";
    const bool mallet = family == "mallet", pluck = id == "harpsi" || id == "clav";
    const bool lead = channel == CLead || channel == CCounter;
    const bool left = piano && !lead && m.spec.pianoShare && channel == CComp;
    const bool alone = m.part[CBass].notes.empty() && m.part[CKick].notes.empty();
    const bool arrival = m.ending || m.info.bar % 4 == 3;
    const bool dry = (m.spec.produced && hand.style == "ragtime") ||
                     pluck || hand.style == "funk" || hand.style == "baroque" ||
                     hand.style == "swing" || hand.style == "reggae" || hand.style == "bossa";
    const float beat = m.beatMs;
    const float time = std::min(1.f, beat / 500.f);
    Rng pianist(combine(m.info.seed, 0x68616e64));
    float lean = time * pianist.range(0.82f, 1.16f) * (alone ? 1.f : 0.52f);

    // Aim the phrase at a high, sustained or already stressed note.
    // Repeated figures in different registers keep the same emphasis.
    const NoteOut* summit = line.front();
    auto weight = [](const NoteOut& n) {
        return n.key + 10.f * n.vel + 2.4f * std::min(1.f, n.dur);
    };
    for (auto* note : line) if (weight(*note) > weight(*summit)) summit = note;
    const auto* previous = hand.previous;
    bool alternate = false;
    for (size_t i = 0; i < line.size();) {
        size_t end = i + 1;
        while (end < line.size() && line[end]->beat - line[i]->beat < 0.001f) ++end;
        const auto* next = end < line.size() ? line[end] : nullptr;
        const auto& low = *line[i];
        auto& top = *line[end - 1];
        const float at = low.beat;
        const float interval = previous ? top.key - previous->key : 0;
        const bool repeat = previous && !interval;
        const bool rest = !previous || (at - previous->beat - previous->dur) * beat > 155;
        const bool chord = end - i > 1;
        const bool tied = next && (next->beat - at - top.dur) * beat < 95;
        const bool closing = !next && arrival && m.info.section != 'e';
        const bool goal = lead && &top == summit && line.size() > 1;
        const bool answering = !lead && std::none_of(tune.notes.begin(), tune.notes.end(), [&](auto* n) {
            return n->beat <= at + 0.08f && n->beat + n->dur > at;
        });
        // Spend a little time reaching a melodic summit or changing
        // hand position, take it back on the light notes leading there.
        float cue = low.ms;
        if (lead && !mallet) {
            float reach = std::min(1.f, std::fabs(interval) / 9.f);
            cue += lean * (goal ? 14.f : closing ? 10.f : repeat ? -3.f :
                   !rest && tied && interval > 0 ? -6.f : 5.f * reach);
        } else if (left) {
            cue += lean * (at < 0.01f ? -6.f : onBeat(at) ? -2.f : 1.5f);
        }
        // Short, percussive chords land as a unit. Let a wider, slower
        // hand open from the bass upwards, without turning it into a strum.
        float spread = (dry || organ || top.dur < 0.36f ? 3.f : m.peak ? 8.f : 12.f) * time;
        if (piano && !dry && !m.peak) spread += std::min(12.f, (top.key - low.key) * 0.85f) * lean;
        if (mallet) spread = end - i > 2 ? 19.f : 3.f;
        alternate = mallet && previous && (at - previous->beat) * beat < 300 && !alternate;
        for (size_t k = i; k < end; ++k) {
            auto& n = *line[k];
            const bool upper = k == end - 1;
            const float finger = chord ? (float)(k - i) / (float)(end - i - 1) : 0;
            n.ms = cue + spread * finger;
            if (mallet) {
                if (alternate) { n.vel *= 0.91f; n.ms += 2.f; }
                if (repeat && !rest && !alternate) n.vel *= 1.06f;
                if (id == "marimba" || id == "kalimba") n.dur = std::min(n.dur, 390.f / beat);
            } else if (organ || id == "harpsi") {
                // Pipe volume and plectrum pressure hardly respond to
                // finger speed. Separate voices with key release instead.
                n.vel = lerp(n.vel, 0.64f, organ ? 0.52f : 0.34f);
                if (organ && n.dur * beat > 470 && id != "pipeorgan")
                    n.swell = arrival ? -0.24f : 0.18f;
            } else if (lead) {
                // Carry the tune above its harmony. Keep grace notes soft.
                if (goal) n.vel += std::min(0.055f, (1.f - n.vel) * 0.135f);
                else if (closing) n.vel *= 0.91f;
                else if (repeat && !onBeat(at)) n.vel *= 0.89f;
                else if (n.dur * beat < 135 || (tied && !onBeat(at))) n.vel *= 0.925f;
                else if (rest) n.vel *= 1.045f;
            } else {
                if (left && at < 0.01f && k == i) n.vel *= alone ? 1.055f : 0.96f;
                else if (!answering) n.vel *= onBeat(at) ? 0.95f : 0.91f;
                else if (upper && !closing) n.vel *= 1.045f;
                if (closing) n.vel *= 0.90f;
            }
            if (chord && !organ && (!left || k != i))
                n.vel *= upper ? (left ? 0.94f : 1.055f) : k == i ? 0.96f : 0.855f;

            // Keep written staccatos and notes tied across the bar.
            // A repeated key has to rise before it can sound again.
            if (n.dur * beat < 80 || n.beat + n.dur > m.beats + 0.001f) continue;
            for (size_t j = end; j < line.size(); ++j) {
                const auto& later = *line[j];
                if (later.key != n.key) continue;
                float gap = (organ ? 60.f : mallet ? 15.f : 43.f) / beat;
                n.dur = std::min(n.dur, std::max(0.04f, later.beat - at - gap));
                break;
            }
            if (next && !chord && lead && !mallet && tied && next->key != n.key) {
                float step = std::fabs(next->key - n.key);
                float space = next->beat - at;
                float gap = dry ? 51.f : step > 5 ? 31.f : organ ? 12.f : -8.f;
                if (dry || step > 5) n.dur = std::min(n.dur, space - gap / beat);
                else if (n.dur > 0.67f * space) n.dur = std::min(space - gap / beat, n.dur + 0.085f);
            }
            if (closing && !mallet) {
                float lift = (alone ? 112.f : 66.f) / beat;
                n.dur = std::min(n.dur, std::max(n.dur * 0.64f, m.beats - at - lift));
            }
        }
        previous = &top;
        i = end;
    }
}
} // namespace

void playKeys(Performance& m) {
    for (int c = CComp; c <= CStab; ++c) {
        auto& p = m.part[c];
        if (!p.patch || p.notes.empty()) continue;
        std::string_view family = p.patch->fam;
        if (family == "piano" || family == "keys" || family == "organ" || family == "mallet" ||
            (family == "synth" && played(*p.patch, p.bank, c)))
            touch(m, p, c);
    }
}
} // namespace mg
