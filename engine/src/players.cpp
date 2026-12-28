#include "players.h"

namespace mg {
namespace {
constexpr Role source[ChanCount] = {
    RKick, RSnare, RHats, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp,
    RLead, RLead, RStab, RTex, RTex, RTex, RPerc
};

// Everybody leans into the middle of a phrase and settles at the end.
// A small, continuous change in pace is shared by the hands and feet.
// Unlike independent offsets it preserves the distance inside a strum.
void pulse(const Performance& music) {
    const auto& info = music.info;
    const auto& kick = music.part[CKick];
    bool sequencer = !kick.notes.empty() && kick.bank.starts_with("syn:");
    bool free = kick.notes.empty() && music.part[CBass].notes.empty();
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
    Performance music{{}, o.info, beats, 60000.f / (float)o.bpm, s.peak >= 0, bar + 1 == s.bars, spec};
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
