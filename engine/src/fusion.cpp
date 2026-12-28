#include "compose.h"

namespace mg {

static constexpr Role roleOf(int channel) {
    constexpr Role owner[ChanCount] = {RKick, RSnare, RHats, RKick, RPerc, RBass, RComp, RComp2,
        RPad, RArp, RLead, RLead, RStab, RTex, RForm, RForm, RPerc};
    return owner[channel];
}

int Composer::producerOf(int channel) const {
    if (channel > CStab) return -1; // shared transitions stay with the conductor
    if (channel == CCym && spec.src[RPerc] == styleIndex("industrial")) return spec.src[RPerc];
    return spec.src[roleOf(channel)];
}

void Composer::productionFor(BarOut& o, int owner) {
    electronic(o, owner);
    song(o, owner);
    band(o, owner);
    recital(o, owner);
    roots(o, owner);
    guitars(o, owner);
    direct(o, owner);
    // Rewritten breaks can add or silence the kick after stageLayers.
    // Drive the sidechain and source indicators from the performed bar.
    // combineParts already does this after assembling all the guests.
    if (!spec.blend) {
        std::fill_n(layer, RStab + 1, 0.f);
        for (const auto& n : o.notes) {
            int ch = n.ch / 2;
            if (ch <= CStab && ch != CCym) layer[roleOf(ch)] = 1;
        }
    }
}

// Each player reads the same bar (including the other players' rests,
// pickups and chord changes). Only the assigned parts, with their own
// performance and automation, make it back into the ensemble.
void Composer::combineParts(BarOut& o) {
    if (have.families || spec.pianoPop ||
        std::any_of(std::begin(spec.locked), std::end(spec.locked), [](bool lock){ return lock; })) return;
    const auto& st = book();
    int owners[ChanCount];
    int distinct[RoleCount], count = 0;
    for (int c = 0; c < ChanCount; ++c) {
        const int who = owners[c] = producerOf(c);
        if (who < 0 || !slots[c].on) continue;
        if (std::find(distinct, distinct + count, who) == distinct + count)
            distinct[count++] = who;
    }
    const BarOut score = o;
    float original[RoleCount];
    std::copy_n(layer, RoleCount, original);
    for (int i = 0; i < count; ++i) {
        const int who = distinct[i];
        if (st[who].id == "piano") continue; // both hands already follow the guest's tune
        auto owns = [&](int c) { return c >= 0 && c < ChanCount && owners[c] == who; };
        BarOut part = score;
        std::copy_n(original, RoleCount, layer);
        auto previous = lastVoicing[CComp];
        if (!club(part, who)) productionFor(part, who);
        if (!owns(CComp)) lastVoicing[CComp] = std::move(previous);
        // Keep the relative order of reconfigurations on a channel.
        auto take = [&](auto& dest, const auto& from, auto channel) {
            auto mine = [&](const auto& event) { return owns(channel(event)); };
            std::erase_if(dest, mine);
            for (const auto& event : from) if (mine(event)) dest.push_back(event);
        };
        auto channel = [](const auto& event) { return event.ch / 2; };
        take(o.notes, part.notes, channel);
        take(o.sets, part.sets, channel);
        take(o.autos, part.autos, [](const Auto& a) { return a.chan; });
        for (int c = 0; c < ChanCount; ++c)
            if (owns(c)) o.mix.echoSend[c] = part.mix.echoSend[c];
        if (spec.src[RForm] == who) o.mix.expressionDb = part.mix.expressionDb;
    }
    const auto& section = form[sec];
    // Alternate the orchestra's pulse with the rhythm section. In a
    // breakbeat or fast guitar passage, timpani and spiccato in every
    // subdivision mask both the kit and the initial pick of the riff.
    const int rhythm = owners[CKick];
    if (rhythm >= 0 && (st[rhythm].family == "electronic" || st[rhythm].id == "metal" ||
                        st[rhythm].id == "punk")) {
        bool busy = std::count_if(o.notes.begin(), o.notes.end(), [](const auto& n) {
            return n.ch / 2 <= CHats;
        }) >= 9;
        if (busy) std::erase_if(o.notes, [&](const NoteOut& n) {
            int ch = n.ch / 2;
            if (owners[ch] < 0 || st[owners[ch]].id != "film") return false;
            if (ch == CPerc) return bar%4 != 3 && (n.beat >= 0.25f || bar%4 != 0);
            if (ch == CArp && bar%4 != 3)
                return static_cast<int>(std::lround(4*n.beat)) % (bar%2 ? 2 : 4) != 0;
            return false;
        });
    }
    // Long guest leads leave the fourth bar to the rhythm player.
    // Preserve the attack of the line and answer with the bass at its end.
    if (owners[CLead] >= 0 && rhythm >= 0 && owners[CLead] != rhythm &&
        st[owners[CLead]].id == "trance" && bar%4 == 3 && slots[CBass].on) {
        std::erase_if(o.notes, [&](const auto& n) {
            return n.ch/2 == CLead && n.beat >= beats*0.52f;
        });
    }
    if (spec.src[RComp] >= 0 && spec.src[RComp] != spec.src[RKick] &&
        st[spec.src[RComp]].id == "metal" && spec.share[RComp] < 0.32f) {
        // At low proportions let the riff answer once per phrase; the
        // main groove is exposed again before the next downbeat.
        const int length = spec.share[RComp] < 0.2f ? 1 : 2;
        if (bar % 4 < 4 - length - (section.peak >= 0 ? 1 : 0))
            std::erase_if(o.notes, [&](const NoteOut& n) {
                int ch = n.ch / 2;
                return ch == CComp || (ch == CComp2 && owners[CComp2] == owners[CComp]);
            });
    }
    // A secondary part can have no written entrance in the conductor's
    // form (e.g. dub chords over garage). Give the guest a short answer
    // in its own rhythm, staggered across the four-bar phrase. Never
    // double a sounding part or fill a breakdown.
    if (count >= 3 && (section.letter == 'a' || section.letter == 'b' || section.letter == 'd')) {
        int turn = 0;
        for (int i = 0; i < count; ++i) {
            int guest = distinct[i];
            if (owners[CLead] == guest || owners[CComp] == guest || owners[CBass] == guest ||
                owners[CKick] == guest || owners[CSnare] == guest || owners[CHats] == guest) continue;
            if (bar % 4 != (turn++ + 1) % 4) continue;
            if (std::any_of(o.notes.begin(), o.notes.end(), [&](const auto& n) {
                return owners[n.ch / 2] == guest;
            })) continue;
            const auto& player = st[guest];
            for (int ch : {CComp2, CArp, CStab, CPad, CPerc}) {
                if (owners[ch] != guest || !slots[ch].on) continue;
                if (ch == CPerc) {
                    if (player.percs.empty()) continue;
                    auto& part = player.percs[pieceSeed % player.percs.size()];
                    for (auto& line : part.lines) if (line.perc)
                        for (auto& e : events(line.pat, bar, 1))
                            if (e.pos >= beats / 2) note(o, ch, e.pos, 0.36f, line.key, 0.73f);
                    break;
                }
                const auto& patch = patches()[slots[ch].patch];
                const auto& cells = player.part[roleOf(ch)].pats;
                if (cells.empty()) continue;
                auto phrase = events(cells[pieceSeed % cells.size()], bar, 1);
                int hits = 0;
                for (auto& e : phrase) {
                    if (hits == 2 || e.pos >= beats) break;
                    auto c = chordAt(chordsAt(bar), e.pos);
                    auto keys = voiceChord(c, patch.voicing, 3, patch.lo,
                        std::min(patch.hi, std::max(75, patch.lo + 12)), lastVoicing[ch]);
                    if (keys.empty()) continue;
                    float gate = std::min(e.dur, ch == CPad ? 1.94f : 0.53f);
                    if (ch == CArp) note(o, ch, e.pos, gate, keys[(hits + bar/4) % keys.size()], 0.73f);
                    else for (int key : keys) note(o, ch, e.pos, gate, key, 0.66f);
                    ++hits;
                }
                if (hits) break;
            }
        }
    }

    // When two players both bring a full arrangement, keep their main
    // parts and trade the extra lines over four bars. Never take away the
    // only voice of a guest or shorten a soloist's written line.
    if (count > 1 && (section.letter == 'a' || section.letter == 'b' ||
                      section.letter == 's' || section.letter == 'd')) {
        int hits[ChanCount]{};
        for (const auto& n : o.notes) ++hits[n.ch / 2];
        auto doubled = [&](int ch) {
            if (owners[ch] < 0) return false;
            for (int primary : {CKick, CSnare, CBass, CComp, CLead})
                if (hits[primary] && owners[ch] == owners[primary]) return true;
            return false;
        };
        const bool front = hits[CLead] && (hits[CComp] || hits[CArp]);
        const bool call = bar % 4 < 2;
        const bool lastPeak = section.peak >= 0 && (section.turn || bar >= section.bars / 2);
        const bool rhythmBusy = hits[CKick] + hits[CHats] + hits[CSnare] >= 10;
        if (front) {
            // A sustained pad is much more masking than a short answer.
            // Its attack can wait for the return of the theme.
            bool thin[ChanCount]{};
            thin[CPad] = doubled(CPad) && !lastPeak && (call || rhythmBusy);
            thin[CComp2] = doubled(CComp2) && hits[CComp] && (call || hits[CArp]) && !lastPeak;
            thin[CCounter] = doubled(CCounter) && call && !lastPeak;
            thin[CStab] = doubled(CStab) && rhythmBusy && !call && hits[CComp];
            std::erase_if(o.notes, [&](const NoteOut& n) { return thin[n.ch / 2]; });
            for (auto& n : o.notes) {
                int ch = n.ch / 2;
                if (ch == CPad || ch == CComp2 || ch == CCounter)
                    n.vel *= lastPeak ? .91f : .8f;
                // Leave the opening for the theme, then bring out the
                // guest's picking as it answers the second half.
                if (ch == CArp && hits[CComp] && rhythmBusy && call && !lastPeak)
                    n.vel *= .76f;
            }
        }
    }

    // A break can leave only the guest's answer. Fall back to the score
    // if everybody expected someone else to play this bar.
    auto played = [](const NoteOut& n) { return n.ch / 2 <= CStab; };
    if (std::none_of(o.notes.begin(), o.notes.end(), played)) {
        o.notes = score.notes;
        o.autos = score.autos;
        if (o.notes.empty() && slots[CBass].on && spec.src[RBass] >= 0) {
            // A held chord can straddle the whole bar. Let the bass
            // anticipate the next entry instead of losing the pulse.
            int low = patches()[slots[CBass].patch].lo;
            auto root = chordsAt(bar).front().second.bass;
            note(o, CBass, 0, beats * 0.7f, low + mod(root-low, 12), 0.65f);
        }
    }
    // Both guests may cut off a muted pickup early to make room for the
    // other. A bass pickup cues the downbeat after that shared rest.
    if (section.letter == 'k' && bar + 1 == section.bars &&
        slots[CBass].on && owners[CBass] >= 0 && sounding < .5f * beats &&
        std::none_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& n) {
            return played(n) && n.beat + n.dur > .5f * beats;
        })) {
        int low = patches()[slots[CBass].patch].lo;
        auto root = chordsAt(bar).back().second.bass;
        note(o, CBass, .625f * beats, .19f * beats, low + mod(root-low, 12), .74f);
    }
    std::copy_n(original, RoleCount, layer);
    std::fill_n(layer, RStab + 1, 0.f);
    for (auto& n : o.notes) if (played(n)) {
        int channel = n.ch / 2;
        if (channel != CCym) layer[roleOf(channel)] = 1;
        if (channel < CBass) continue;
        // A borrowed chord inversion can extend below the guest's lowest
        // key. Transpose that voice by octaves, preserving its harmony.
        const auto& p = patches()[slots[channel].patch];
        while (n.key < p.lo) n.key += 12;
        while (n.key > p.hi) n.key -= 12;
    }
}

} // namespace mg
