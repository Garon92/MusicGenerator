#include "players.h"

namespace mg {
namespace {
constexpr Role source[ChanCount] = {
    RKick, RSnare, RHats, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp,
    RLead, RLead, RStab, RTex, RTex, RTex, RPerc, RTex
};

// Everybody leans into the middle of a phrase and settles at the end.
// A small, continuous change in pace is shared by the hands and feet.
// Unlike independent offsets it preserves the distance inside a strum.
void pulse(const Performance& music) {
    const auto& info = music.info;
    const auto& kick = music.part[CKick];
    bool sequencer = !kick.notes.empty() && kick.bank.starts_with("syn:");
    bool free = kick.notes.empty() && music.part[CBass].notes.empty();
    if (music.pulse >= 0) sequencer = music.pulse == 1, free = music.pulse == 2;
    Rng player(combine(info.seed, 0x726974));
    float room = (free ? 0.031f : sequencer ? 0.004f : 0.012f) *
        std::min(music.beatMs, 680.f) * player.range(0.82f, 1.12f);
    const float phase = player.range(0.42f, 0.67f);
    for (int ch = 0; ch < ChanCount; ++ch) {
        auto& part = music.part[ch];
        if (!part.patch || !played(*part.patch, part.bank, ch)) continue;
        for (auto* note : part.notes) {
            float x = clamp01(note->beat / music.beats);
            float pos = (info.bar % 4 + x) * 0.25f;
            float lift = 1.f - std::fabs(pos - phase) / (pos < phase ? phase : 1 - phase);
            float weight = music.ending || info.bar % 4 == 3 ? 0.9f : music.peak ? -0.5f : 0.4f - lift;
            // The four-bar motion crosses barlines and returns to the
            // common downbeat at the end of the phrase.
            float drift = 5.f * pos * (1 - pos) * (pos - 0.64f);
            note->ms += room * ((4 * x * (1 - x)) * weight + drift);
            note->vel = clampf((note->vel - 0.72f * note->scatter) * (0.962f + lift * 0.081f), 0.04f, 1.f);
        }
    }
}
} // namespace

void Composer::interpret(BarOut& o) {
    const Section& s = form[sec];
    Performance music{{}, o.info, beats, 60000.f / (float)o.bpm, s.peak >= 0, bar + 1 == s.bars, spec, clock.on ? clock.pulse : -1};
    for (auto& n : o.notes) music.part[n.ch / 2].notes.push_back(&n);
    for (int ch = 0; ch < ChanCount; ++ch) {
        auto& part = music.part[ch];
        part.bank = slots[ch].bank;
        int id = o.info.patch[ch];
        if (id < 0) continue;
        part.patch = &patches()[id];
        int src = spec.src[source[ch]];
        part.style = book()[src >= 0 ? src : spec.lead].id;
        if (pieceBar && lastTouch[ch].patch == id) part.previous = &lastTouch[ch].note;
        std::stable_sort(part.notes.begin(), part.notes.end(), [](auto a, auto b) {
            return a->beat == b->beat ? a->key < b->key : a->beat < b->beat;
        });
    }
    pulse(music);
    playDrums(music);
    playStrings(music);
    playBows(music);
    playKeys(music);
    if (spec.produced) {
        // Leave headroom for the last stroke of a roll. The machine kits
        // keep their programmed accents and sample-accurate time.
        auto& snare = music.part[CSnare];
        if (snare.bank.starts_with("kit_")) {
            for (size_t i = 1; i < snare.notes.size(); ++i) {
                auto& n = *snare.notes[i];
                float gap = (n.beat - snare.notes[i - 1]->beat) * music.beatMs;
                if (gap > 0 && gap < 225 && (n.key == 38 || n.key == 40) &&
                    std::abs(n.beat - std::round(n.beat)) > 0.08f)
                    n.vel *= i % 2 ? 0.87f : 0.95f;
            }
        }
        for (auto& part : music.part) {
            if (!part.patch) continue;
            const std::string_view family = part.patch->fam;
            if (family == "piano" || family == "mallet") {
                for (auto* n : part.notes) {
                    if (n->vel > 0.83f) n->vel = 0.83f + (n->vel - 0.83f) * 0.64f;
                    n->vel *= 1.f - 0.079f * clamp01((n->key - 73.f) / 12.f);
                    if (family == "mallet" && part.style == "minimal")
                        n->vel *= 0.92f + 0.06f * std::sin((bar * beats + n->beat) * 1.17f);
                }
            }
        }
    }

    // Keep the previous gesture in the composer, not the audio thread,
    // so export, replay and a jump into the piece all agree.
    for (int ch = 0; ch < ChanCount; ++ch) {
        const auto& notes = music.part[ch].notes;
        for (auto* n : notes) {
            n->vel = clampf(n->vel, 0.025f, 1.f);
            n->dur = std::max(n->dur, 0.02f);
        }
        auto& last = lastTouch[ch];
        last.patch = o.info.patch[ch];
        if (notes.empty()) { last.patch = -1; continue; }
        last.note = *notes.back();
        last.note.beat -= beats;
    }
}
} // namespace mg
