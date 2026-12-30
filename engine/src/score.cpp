// Read the written score without a synthesizer. A map and a jump follow the
// exact same changes as playback, including changes inside a tempo glide.
#include "engine.h"

namespace mg {

namespace {
template<class Visit>
void walk(Composer& composer, uint64_t seed, int key, int mode, double tempo,
          const Timeline& score, int generation, int target, Visit visit) {
    if (score.empty()) return;
    composer.set(score.front().settings);
    composer.replay(seed, key, mode, tempo, generation);
    int cue = 0;
    for (int i = 0; ; ++i) {
        while (cue + 1 < (int)score.size() && score[cue + 1].bar <= i)
            composer.set(score[++cue].settings);
        auto b = composer.next();
        bool last = i == target || i + 1 >= b.info.pieceBars;
        visit(b, cue, last);
        if (last) return;
    }
}
}  // namespace

std::vector<BarInfo> Engine::map(uint64_t seed, int key, int mode, double tempo, const Timeline& score, int generation) {
    Composer composer(0);
    std::vector<BarInfo> out;
    walk(composer, seed, key, mode, tempo, score, generation, -1, [&](BarOut& b, int, bool) {
        float activity = 0;
        unsigned parts = 0;
        for (auto& n : b.notes) {
            activity += n.vel * n.vel;
            if (n.vel > 0) parts |= 1u << levelPart(n.ch / 2);
        }
        out.push_back({b.info.section, b.info.bar, b.beats * 60.0 / b.bpm, b.info.energy, b.bpm, activity / b.beats, parts,
                       b.info.leader, b.info.guest, b.info.third, b.info.way});
    });
    return out;
}

std::vector<ChordBar> Engine::chordChart(uint64_t seed, int key, int mode, double tempo, const Timeline& score, int generation) {
    Composer composer(0);
    std::vector<ChordBar> out;
    walk(composer, seed, key, mode, tempo, score, generation, -1, [&](BarOut& b, int, bool) {
        if (out.empty()) out.reserve((size_t)b.info.pieceBars);
        out.push_back(*b.info.harmony);
    });
    return out;
}

Engine::Jump::Jump(uint64_t seed, int key, int mode, double tempo, const Timeline& timeline, int generation, int target, bool sings) {
    score.sings = sings;
    ChannelSet active[ChanCount]{};
    std::vector<NoteOut> held;
    walk(score, seed, key, mode, tempo, timeline, generation, target, [&](BarOut& b, int index, bool last) {
        if (b.info.pieceBar == 0) startKey = b.info.home;
        for (auto& s : b.sets) {
            active[s.ch / 2] = s;
            std::erase_if(held, [&](const NoteOut& n) { return n.ch / 2 == s.ch / 2; });
        }
        for (auto& a : b.autos) if (a.kind == AutoKind::Gain) active[a.chan].gain = a.value;
        if (!last) {
            // Only sustained notes need a fresh attack on entry. Durations here
            // are seconds, since a tempo change may occur under a held chord.
            double duration = b.beats * 60.0 / b.bpm;
            for (auto& n : held) n.dur -= (float)duration;
            std::erase_if(held, [](const NoteOut& n) { return n.dur <= 0.04f; });
            for (auto n : b.notes) {
                if (n.ch / 2 < CBass || n.ch / 2 > CTex) continue;
                n.dur = (float)((n.beat + n.dur - b.beats) * 60.0 / b.bpm);
                if (n.dur > 0.04f) held.push_back(n);
            }
            return;
        }
        cue = index;
        first = std::move(b);
        first.sets.clear();
        for (auto& s : active) first.sets.push_back(std::move(s));
        for (auto n : held) {
            n.beat = n.ms = n.slide = n.legato = 0;
            n.dur *= (float)(first.bpm / 60.0);
            first.notes.push_back(n);
        }
    });
}

// Each instrument has two mixer slots. Configure the unused one so the old
// sound can fade out while the selected bar starts. Keep the stream's own
// seed sequence, not the scratch composer's.
void Composer::resume(Composer&& prepared, BarOut& entry) {
    prepared.root = root;
    prepared.pieceNo = entry.info.piece = pieceNo + 1;
    prepared.ready = std::move(ready);
    for (int i = 0; i < ChanCount; ++i) {
        const int side = sideNow(i) ^ (int)prepared.enabledChannel(i);
        if (prepared.seats[i].taken) prepared.seats[i].side = side;
        prepared.slots[i].side = side ^ (int)prepared.seats[i].taken;
        entry.sets[i].ch = i * 2 + side;
    }
    prepared.microphone[0] = prepared.microphone[1] = -1;
    entry.sets.resize(CVoice);                                 // the last one: people keep to their own microphones
    prepared.microphones(entry);
    std::erase_if(entry.sets, [&](const ChannelSet& s) { return !prepared.enabledChannel(s.ch / 2); });
    std::erase_if(entry.notes, [&](const NoteOut& n) { return !prepared.enabledChannel(n.ch / 2); });
    for (auto& n : entry.notes) if (n.ch / 2 != CVoice) n.ch = n.ch / 2 * 2 + prepared.sideNow(n.ch / 2);
    *this = std::move(prepared);
}
}  // namespace mg
