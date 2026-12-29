// Who raps or sings in a piece, which block of words comes when, and how the band makes room for it. A performance is
// never the tune played by another instrument: while somebody speaks, the tune is silent and answers only in the gaps.
#include <cstring>
#include "singers.h"
#include "stage.h"

namespace mg {

// The performer comes before the form: the tempo of a piece has to suit the words, a recording bends only so far. When
// nobody of the leading genre performs, the visitor may bring somebody who raps over a band of another kind.
void Composer::castSinger() {
    vocal = {};
    if (generation < VoiceGeneration || clock.on || metre != 4 || spec.blend || spec.pinned()) return;
    const auto& all = singers();
    for (const int genre : {cast.leader >= 0 ? cast.leader : spec.lead, cast.guest}) {
        if (genre < 0) continue;
        const bool visitor = genre == cast.guest;
        const float most = visitor ? .19f : have.bpm > 0 ? .20f : .16f;
        std::vector<std::pair<int, float>> fit;
        Lottery lot(combine(pieceSeed, hashStr("singer")));
        for (size_t i = 0; i < all.size(); ++i) {
            if (!all[i].knows(book()[(size_t)genre].id)) continue;
            for (const float stride : {1.f, 2.f, .5f}) {
                const float off = std::log2(spec.bpm * stride / all[i].bpm);
                if (std::fabs(off) > most || (stride != 1 && !visitor)) continue;
                fit.push_back({(int)i, stride});
                lot.add(combine(hashStr(all[i].id), (uint64_t)(stride * 2)), (.15f + std::exp(-off * off / .0072f)) * (stride == 1 ? 1.f : .5f));
            }
        }
        if (lot.winner < 0) continue;
        std::tie(vocal.singer, vocal.stride) = fit[(size_t)lot.winner];
        vocal.genre = genre;
        vocal.visitor = visitor;
        return;
    }
}
float Composer::paced(float tempo) const {
    if (vocal.singer < 0 || vocal.visitor || have.bpm > 0) return tempo;
    const float own = singers()[(size_t)vocal.singer].bpm;
    return clampf(tempo, own * .965f, own * 1.045f);
}
const Block& Composer::blockOf(const Turn& t) const { return singers()[(size_t)vocal.singer].blocks[(size_t)t.block]; }
int Composer::lengthOf(const Turn& t) const { return std::max(1, (int)std::lround((float)blockOf(t).bars / vocal.stride)); }

void Composer::planWords() {
    vocal.turns.clear();
    if (vocal.singer < 0) return;
    const Singer& who = singers()[(size_t)vocal.singer];
    Rng r(combine(pieceSeed, hashStr("words")));
    std::vector<int> verses, hooks;
    for (size_t i = 0; i < who.blocks.size(); ++i) (who.blocks[i].use == 'h' ? hooks : verses).push_back((int)i);
    for (size_t i = verses.size(); i > 1; --i) std::swap(verses[i - 1], verses[(size_t)r.i((int)i)]);
    const int hook = hooks.empty() ? -1 : hooks[(size_t)r.i((int)hooks.size())];
    const size_t lines = verses.size();
    size_t said = 0;
    // The end of one block and the pickup of the next must not be on top of each other. Nobody starts a song in mid-word.
    auto verse = [&](int at) {
        if (verses.empty()) return -1;
        const Turn* last = vocal.turns.empty() || vocal.turns.back().bar + lengthOf(vocal.turns.back()) != at ? nullptr : &vocal.turns.back();
        size_t best = 0;
        float least = 1e9f;
        for (size_t i = 0; i < std::min<size_t>(verses.size(), 5); ++i) {
            const Block& b = who.blocks[(size_t)verses[i]];
            const float end = last ? blockOf(*last).out - 4.f * (float)blockOf(*last).bars : at ? -4.f : 0.f;
            const float cost = 3 * std::max(0.f, end - b.in - .12f) + .05f * (float)i;
            if (cost < least) least = cost, best = i;
        }
        const int block = verses[best];
        verses.erase(verses.begin() + (long)best), verses.push_back(block);
        ++said;
        return block;
    };
    const int step = std::max(1, (int)std::lround(4 / vocal.stride));
    const bool single = std::count_if(form.begin(), form.end(), [](auto& s) { return s.letter == 'a'; }) < 2;
    int from = 0, visits = 0;
    for (auto& s : form) {
        const bool peak = s.letter == 'b' || s.letter == 'd';
        for (int at = 0; at + step <= s.bars; at += step) {
            const int slot = at / step, slots_ = s.bars / step;
            int block = -1;
            if (vocal.visitor) {
                // The band states its theme first. The visitor comes for a later verse, the bridge or the solo.
                const bool open = s.letter == 'c' || (s.letter == 's' && (visits < 1 || r.chance(.4f))) || (s.letter == 'a' && (s.turn || (single && slot * 2 >= slots_)));
                if (open && slot * step < 16) block = said < lines ? verse(from + at) : -1;
                visits += block >= 0 && slot == 0;
            }
            else if (peak) block = slot % 4 < 2 || s.peak >= .99f ? hook : -1;
            else if (s.letter == 'a') block = slots_ == 4 && slot == 3 && s.turn && r.chance(.35f) ? -1 : said < 2 * lines ? verse(from + at) : -1;
            else if (s.letter == 'c' || (s.letter == 'k' && slot == 0 && r.chance(.45f))) block = said < lines ? verse(from + at) : -1;
            if (block < 0) continue;
            const Turn t{from + at, block, peak && slot % 2 ? .42f : peak ? .26f : 0.f};
            if (at + lengthOf(t) <= s.bars) vocal.turns.push_back(t);
        }
        from += s.bars;
    }
}

// The turn that sounds in a bar of the piece, or none.
const Composer::Turn* Composer::turnIn(int at) const {
    if (vocal.singer < 0) return nullptr;
    for (auto& t : vocal.turns) if (at >= t.bar && at < t.bar + lengthOf(t)) return &t;
    return nullptr;
}
bool Composer::mayPerform() const {
    return vocal.singer >= 0 && have.words && slots[CVoice].on && (cast.leader < 0 || vocal.genre == (vocal.visitor ? cast.guest : cast.leader));
}

// The words begin with a block, never in the middle of one, and stop at once when nobody wants to hear them.
void Composer::makeRoom(BarOut& o) {
    if (generation < VoiceGeneration || clock.on) return;
    const bool may = mayPerform();
    const Turn* t = may ? turnIn(pieceBar) : nullptr;
    if (!t) vocal.on = false;
    else if (t->bar == pieceBar || pieceBar == 0) vocal.on = true;
    const Turn* next = may ? turnIn(pieceBar + 1) : nullptr;
    if (next && next->bar != pieceBar + 1) next = nullptr;
    if (!vocal.on && !next) return;
    // The sixteenths in which somebody speaks, with a breath around them.
    const int steps = (int)std::lround(beats * 4);
    std::vector<char> taken((size_t)steps + 8, 0);
    auto speak = [&](const Turn& turn, int shift) {
        const Block& b = blockOf(turn);
        for (int i = -2; i < (int)taken.size(); ++i) {
            const float at = (float)(i + shift) * vocal.stride;
            bool heard = at < 0 && at / 4 >= b.in - .1f;
            for (int k = (int)at; at >= 0 && (float)k < at + std::max(1.f, vocal.stride); ++k) heard |= syllableAt(b, k).strength > 0;
            if (heard) for (int k = std::max(0, i - 1); k <= std::min((int)taken.size() - 1, i + 1); ++k) taken[(size_t)k] = 1;
        }
    };
    if (vocal.on) speak(*t, (pieceBar - t->bar) * steps);
    if (next) speak(*next, -steps);
    auto quietTo = [&](float beat) { int i = std::max(0, (int)std::floor(beat * 4 + .02f)); while (i < (int)taken.size() && !taken[(size_t)i]) ++i; return (float)i / 4; };
    auto quietFrom = [&](float beat) { int i = (int)std::floor(beat * 4 + .02f); while (i > 0 && !taken[(size_t)i - 1]) --i; return (float)i / 4; };
    const std::string_view tune = slots[CLead].patch >= 0 ? patches()[(size_t)slots[CLead].patch].fam : "";
    std::erase_if(o.notes, [&](NoteOut& n) {
        const int ch = n.ch / 2;
        if (ch != CLead && ch != CCounter) return false;
        if (ch == CLead && tune == "voice" && vocal.on) return true;      // two voices at once are a crowd, not an answer
        const float to = quietTo(n.beat);
        if (to < n.beat + .2f || to - quietFrom(n.beat) < 1.2f) return true;
        n.dur = std::min(n.dur, to - n.beat);
        return false;
    });
}

void Composer::words(BarOut& o) {
    if (clock.on || !mayPerform()) return;
    const int channel = CVoice * 2 + slots[CVoice].side;
    const float stride = vocal.stride;
    auto say = [&](const Turn& t, float beat, float dur, float from) {          // from: in beats of the performer
        const Block& b = blockOf(t);
        NoteOut n{beat, dur, channel, (float)t.block, b.use == 'h' ? .95f : .9f};
        n.from = from, n.stride = stride, n.shift = vocal.shift, n.crowd = t.crowd, n.guest = vocal.visitor;
        o.notes.push_back(n);
        o.info.singer = vocal.singer;
        o.info.patch[CVoice] = slots[CVoice].patch;
    };
    if (const Turn* t = turnIn(pieceBar); t && vocal.on) {
        const Block& b = blockOf(*t);
        const int at = pieceBar - t->bar;
        const bool last = at + 1 == lengthOf(*t);
        const float from = (float)at * beats * stride, in = at ? 0.f : std::max(0.f, b.in / stride - .2f);       // the one before may finish the last word
        const float end = last ? clampf((b.out - from) / stride + .15f, .5f, beats + 1.5f) : beats + .25f;
        if (end > in) say(*t, in, end - in, from + in * stride);
        if (last && !turnIn(pieceBar + 1)) o.mix.echoSend[CVoice] = .16f;
    }
    if (const Turn* next = turnIn(pieceBar + 1); next && next->bar == pieceBar + 1)
        if (const Block& b = blockOf(*next); b.in < -.04f) {
            const float early = std::min((-b.in + .1f) / stride, beats);
            say(*next, beats - early, early + .25f, -early * stride);
        }
}

}  // namespace mg
