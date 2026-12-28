// Develop two bars at a time. The written theme stays intact across repeats and live changes.
#include "compose.h"

namespace mg {

// Find a path through the available pitches. Rounding each note separately can flatten
// a contour into repeated notes or send the player up an octave at the edge of a range.
void Composer::fitPhrase(std::vector<Mel>& notes, const Material& m, const Patch& patch,
                         int start, int previous, int shift, bool cadence, int head) {
    if (notes.empty()) return;
    struct Choice { int pitch, cost, parent; };
    struct Step { std::array<Choice, 20> choices; int count = 0; };
    std::vector<Step> path(notes.size());
    const int transposeBy = mod(m.key - m.themeKey + 6, 12) - 6;
    uint16_t scale = scaleMask(m.key, m.mode);
    const bool ensemble = generation >= EnsembleGeneration;
    const bool idiomatic = generation >= StyleGeneration;
    uint16_t priorChord = 0;
    int priorTarget = 0;
    for (size_t i = 0; i < notes.size(); i++) {
        const auto& n = notes[i];
        int b = (int)(n.pos / beats + 0.001f);
        const auto& chords = m.chords[(size_t)(start + b) % m.chords.size()];
        Chord c = chordAt(chords, n.pos - (float)b * beats);
        uint16_t mask = chordScale(scale, c);
        bool landing = cadence && i + 1 == notes.size();
        bool strong = n.strong || n.dur >= 0.95f || landing;
        if (ensemble && i == 0 && n.dur >= 0.45f) strong = true;
        int target = n.pitch + transposeBy;
        // A third above or below the call, easing back as the answer comes to rest.
        if (shift) {
            int steps = landing && std::abs(shift) > 1 ? shift / 2 : shift;
            target = stepInMask(nearestInMask(target, mask), mask, steps);
        }
        while (target > patch.hi + 5) target -= 12;
        while (target < patch.lo - 5) target += 12;
        int centre = std::clamp(target, patch.lo, patch.hi);
        int delta = std::clamp(target - priorTarget, -7, 7);
        priorTarget = target;
        auto& step = path[i];
        uint16_t allowed = strong ? c.mask() : mask;
        for (int k = std::max(patch.lo, centre - 9); k <= std::min(patch.hi, centre + 9); k++) {
            if (!(allowed >> mod(k, 12) & 1)) continue;
            int local = (k - target) * (k - target) * 3;
            if (ensemble) {
                // Reserve the most exposed accents for stable notes. A short
                // offbeat can rub against the chord if it resolves by step.
                if (!c.has(k)) {
                    if (c.has(k - 1)) local += n.dur >= 0.45f ? 16 : 6;
                    if (std::fmod(n.pos, metre == 6 ? 1.5f : 1.f) < 0.01f) local += 6;
                } else if (strong && mod(k - c.root, 12) > c.fifth) local += 5;
            }
            if (landing) {
                int degree = mod(k - c.root, 12);
                if (degree != 0 && degree != c.third && degree != c.fifth) local += 16;
                if (mod(k, 12) == m.key) local -= 5;
            }
            Choice best{k, local, -1};
            if (i == 0) {
                if (previous >= 0) {
                    int jump = std::max(0, std::abs(k - previous) - 6);
                    best.cost += (head ? 6 : 4) * jump * jump;
                    if (k == previous && !head) best.cost += 10;
                    if (idiomatic) best.cost += 6 * std::max(0, std::abs(k - previous) - 5);
                    if (spec.pianoPop) best.cost += 8 * std::max(0, std::abs(k - previous) - 4);
                }
            } else {
                best.cost = 1000000000;
                const auto& last = path[i - 1];
                for (int j = 0; j < last.count; j++) {
                    const auto& from = last.choices[(size_t)j];
                    int interval = k - from.pitch;
                    int jump = std::max(0, std::abs(interval) - 6);
                    int cost = from.cost + local + 2 * std::abs(interval - delta) + 3 * jump * jump;
                    if ((int)i < head) {
                        // A recognisable step or skip matters more here than
                        // the exact height. Match repeated syllables as well.
                        cost += 5 * std::abs(interval - delta);
                        // Prefer moving the whole phrase to reversing a step
                        // or flattening a repeated hook on a different chord.
                        if (delta * interval < 0) cost += idiomatic ? 72 : 46;
                        if ((delta == 0) != (interval == 0)) cost += idiomatic ? 54 : 28;
                        if (std::abs(delta) >= 3 && std::abs(interval) <= 2) cost += 9;
                    }
                    if (ensemble && !c.has(k) && std::abs(interval) > 2) cost += 9;
                    if (ensemble && !c.has(from.pitch) && std::abs(interval) > 2) cost += 9;
                    if (spec.pianoPop && (int)i >= head) {
                        // Keep the hook's leaps. In the answer let the
                        // right hand sing across the moving left hand,
                        // especially over the join between two phrases.
                        int before = i > 1 ? path[i - 2].choices[(size_t)from.parent].pitch : previous;
                        if (before >= 0 && std::abs(from.pitch - before) >= 4) {
                            cost += 10 * std::max(0, std::abs(interval) - 2);
                            if ((from.pitch - before) * interval > 0) cost += 7;
                        }
                    }
                    if (idiomatic && (int)i >= head) {
                        // Passing tones belong to the chord at their own
                        // attack. Lead them by step into a stable note.
                        const bool passing = !(priorChord >> mod(from.pitch, 12) & 1);
                        if (passing) {
                            if (!c.has(k)) cost += 9;
                            if (!interval || std::abs(interval) > 2) cost += 22;
                        }
                        if (std::abs(interval) == 6) cost += 16;
                        if (std::abs(interval) > 5) cost += 8 * (std::abs(interval) - 5);
                        if (i > 1) {
                            int approach = from.pitch - path[i - 2].choices[(size_t)from.parent].pitch;
                            if (std::abs(approach) >= 5 && (interval * approach >= 0 || std::abs(interval) > 3))
                                cost += 16;
                        }
                    }
                    if (interval == 0) {
                        if (delta != 0) cost += 21;
                        if (i > 1 && path[i - 2].choices[(size_t)from.parent].pitch == k) cost += 40;
                    }
                    if (interval * delta < 0) cost += 7;
                    if (cost < best.cost) best = {k, cost, j};
                }
            }
            step.choices[(size_t)step.count++] = best;
        }
        if (!step.count) return; // a future instrument with a very narrow range
        priorChord = c.mask();
    }
    const auto& last = path.back();
    int best = 0;
    for (int j = 1; j < last.count; j++) if (last.choices[(size_t)j].cost < last.choices[(size_t)best].cost) best = j;
    for (size_t i = notes.size(); i-- > 0;) {
        const auto& choice = path[i].choices[(size_t)best];
        notes[i].pitch = choice.pitch;
        best = choice.parent;
    }
}

void Composer::phrase(Material& m, const Style& style, const Patch& patch) {
    const Section& section = form[sec];
    const int first = bar - bar % 2, at = pieceBar - bar % 2;
    if (m.phraseStart == at && m.leadPatch == slots[CLead].planned) return;
    auto& line = m.phrase;
    const Material& prior = first == 0 && sec > 0 ? material(form[sec - 1].letter) : m;
    bool connected = prior.phraseStart >= 0 && prior.phraseStart + 2 == at && !prior.phrase.empty() &&
                     prior.leadPatch == slots[CLead].planned && (first || !sec || form[sec - 1].letter != 'i');
    int previous = connected ? prior.phrase.back().pitch : -1;
    // Keep the attacks and intervals of the actual call, including any
    // adaptation to the key or to the soloist's register.
    std::vector<Mel> question;
    if (generation >= StyleGeneration && connected && first % 4 == 2) {
        for (auto n : prior.phrase) {
            if (n.pos >= beats * 0.6f || question.size() == 3) break;
            question.push_back(n);
        }
    }
    m.phraseStart = at;
    m.leadPatch = slots[CLead].planned;
    const int local = first % m.themeBars;
    const float end = beats * (float)std::min(2, section.bars - first);
    auto take = [&](int sourceBar) {
        line.clear();
        float from = (float)sourceBar * beats;
        for (auto n : m.theme) {
            if (n.pos < from - 0.001f || n.pos >= from + end - 0.001f) continue;
            n.pos -= from;
            line.push_back(n);
        }
    };
    take(local);
    int head = generation >= MotifGeneration ? recallMotif(m, style, patch, first, previous) : 0;
    if (line.empty()) return; // a deliberate rest, particularly in ambient music and blues

    int pass = first / m.themeBars;
    for (size_t i = 0; i < sec; i++) {
        if (form[i].letter == section.letter) pass += (form[i].bars + m.themeBars - 1) / m.themeBars;
    }
    const bool answer = first % 4 == 2;
    const bool cadence = local + 2 >= m.themeBars || first + 2 >= section.bars;
    const bool chorus = section.letter == 'b' || section.letter == 'd';
    const bool riff = style.kind == LeadKind::Riff;
    const bool drift = style.kind == LeadKind::Drift;
    const bool solo = section.letter == 's';
    const float amount = clamp01(0.72f * spec.variety + 0.48f * spec.traits[Improv]);
    const uint64_t family = combine(pieceSeed, (uint64_t)section.letter * 101 + (uint64_t)local);
    Rng r(combine(family, (uint64_t)pass + 1700));
    // The opening stays recognisable. Returns alternate an answering sequence, a
    // shorter echo of the call and a new sustained ending over the current chords.
    int shift = 0;
    bool develop = !solo && answer && pass > 0 && r.chance(clamp01(amount * 1.45f + (cadence ? 0.10f : 0.f)));
    if (develop) {
        int variation = (Rng(family).i(4) + pass - 1) % 4;
        int direction = chorus ? 1 : -1;
        if (variation == 1 || variation == 3) direction = -direction;
        shift = direction * (variation == 1 || drift ? 1 : 2);
        // Keep the characteristic gaps and pulse of riffs and sparse styles.
        if (variation == 2 && !drift && !riff && local >= 2 && style.kind != LeadKind::Sequence) {
            auto original = line;
            take(local - 2);
            if (line.size() < 3) line = std::move(original);
            else if (cadence) {
                // Answer with a long destination note, leaving a breath before the next call.
                while (line.size() > 2 && line.back().pos > end - 0.55f * beats) line.pop_back();
                line.back().dur = std::max(line.back().dur, end - line.back().pos - 0.5f);
                line.back().strong = true;
            }
        }
        if (variation == 3 && !drift && line.size() >= 4) {
            // Let the penultimate stressed note ring through one weak attack.
            for (size_t i = line.size() - 2; i > 0; i--) {
                if (line[i].strong || line[i].pos - line[i - 1].pos > 0.8f) continue;
                line[i - 1].dur = std::min(1.75f, line[i + 1].pos - line[i - 1].pos) * 0.95f;
                line.erase(line.begin() + (long)i);
                break;
            }
        }
    }
    if (generation >= EnsembleGeneration && answer && !solo &&
        (style.kind == LeadKind::Hook || style.kind == LeadKind::Theme)) {
        // A singer needs a breath before the next four bars. Let the last
        // stressed note carry the phrase instead of filling the last upbeat.
        const float stop = end - 0.5f;
        while (line.size() > 2 && line.back().pos > stop - 0.35f) line.pop_back();
        auto& last = line.back();
        if (last.pos < stop && last.pos + 1.5f >= stop) {
            last.dur = stop - last.pos;
            last.strong = true;
        }
    }
    if (generation >= StyleGeneration && !drift) {
        // A four-bar period. Answer the opening rhythm on the new chord
        // and give it a different tail. Leave the next four bars freer.
        const bool echo = question.size() >= 2 && (first % 8 == 2 || riff) &&
                          (solo || std::strchr("abdp", section.letter));
        if (echo && end >= 2 * beats) {
            auto tail = std::find_if(line.begin(), line.end(), [&](const Mel& n) {
                return n.pos >= question.back().pos + 0.38f;
            });
            if (tail != line.end()) {
                const int transposeBy = mod(m.key - m.themeKey + 6, 12) - 6;
                const int source = question.front().pitch;
                const int direction = source < question.back().pitch ? -1 : 1;
                const int start = source + (riff ? 0 : direction * (solo ? 3 : 2)) - transposeBy;
                for (auto& n : question) {
                    n.pitch += start - source;
                    n.vel *= 0.94f;
                }
                line.erase(line.begin(), tail);
                line.insert(line.begin(), question.begin(), question.end());
                head = (int)question.size();
            }
        }
        if (!riff && line.size() > (size_t)head + 1) {
            // End an antecedent with a little upward pull. Settle the
            // consequent by step onto a shared tone or the chord root.
            auto& last = line.back();
            auto& penult = line[line.size() - 2];
            const int bi = (int)(last.pos / beats + 0.001f);
            const auto& changes = m.chords[(size_t)(first + bi) % m.chords.size()];
            const Chord chord = chordAt(changes, last.pos - bi * beats);
            const int transposeBy = mod(m.key - m.themeKey + 6, 12) - 6;
            const bool release = (answer || cadence) && section.letter != 'p';
            const int degree = mod(m.key - chord.root, 12);
            const int root = release && (degree == chord.third || degree == chord.fifth) ? m.key : chord.root;
            const uint16_t goal = release ? (1u << root) : (chord.mask() & ~(1u << chord.root));
            const int target = penult.pitch + transposeBy + (release ? -2 : 2);
            int landing = nearestInMask(target, goal);
            if (std::abs(landing - target) > 3) landing = nearestInMask(target, chord.mask());
            last.pitch = landing - transposeBy;
            last.strong = true;
            if (!penult.strong && penult.dur < 0.95f)
                penult.pitch = stepInMask(landing, chordScale(scaleMask(m.key, m.mode), chord), release ? 1 : -1) - transposeBy;
            if (solo && answer) {
                float stop = end - (cadence ? 0.9f : 0.5f);
                if (last.pos + 0.3f < stop) last.dur = std::min(stop - last.pos, std::max(last.dur, 1.2f));
            }
        }
    }
    if (spec.produced && !spec.blend && !solo && !riff && end >= 2*beats &&
        (section.letter == 'a' || section.letter == 'b')) {
        const int toWritten = mod(m.key - m.themeKey + 6, 12) - 6;
        const auto& changes = m.chords[(first+1)%m.chords.size()];
        const auto& next = changes.front().second;
        const auto& id = style.id;
        if (id == "baroque" && !answer && head >= 3 && !motif.empty()) {
            // Sequence the subject through the next harmony. The rhythm
            // and diatonic intervals belong to this particular subject.
            // On a return, invert its tail while preserving the entry.
            line.resize(head);
            int entry = nearestInMask(line.front().pitch + toWritten - 2, next.mask());
            const auto tones = chordScale(scaleMask(m.key, m.mode), next);
            const bool invert = (pass + first/4) % 2;
            for (const auto& cell : motif) {
                int steps = invert ? -cell.steps : cell.steps;
                int target = stepInMask(entry, tones, steps) - toWritten;
                line.push_back({beats+cell.pos, cell.dur, target,
                                cell.accent ? .74f : .63f, 0, cell.accent});
            }
        } else if (answer && (id == "classical" || id == "baroque") &&
                   (next.root == m.key || mod(next.root-m.key,12) == 7)) {
            // Let the ear hear the question on scale degree 2 above V.
            // Resolve 7–1 or 2–1 on the return to I. Both notes belong to
            // their sounding chords even over the cadential six-four.
            const bool home = next.root == m.key;
            const int goal = home ? m.key : mod(m.key + 2, 12);
            const auto& before = m.chords[first%m.chords.size()].back().second;
            const int approach = home ? (pass % 2 ? 2 : -1) : 1;
            const float beat = metre == 6 ? 1.5f : 1.f;
            float pickup = beats - .5f*beat;
            while (!line.empty() && line.back().pos >= pickup-.01f) line.pop_back();
            head = std::min(head, (int)line.size());
            int near = line.empty() ? (patch.lo+patch.hi)/2 : line.back().pitch+toWritten;
            const int landing = nearestInMask(near, 1u << goal);
            int step = nearestInMask(landing+approach, before.mask());
            line.push_back({pickup, .465f*beat, step-toWritten, .71f, 0, true});
            line.push_back({beats, beats*(home?.77f:.52f), landing-toWritten, home?.74f:.68f, 0, true});
            shift = 0;
        } else if (style.kind == LeadKind::Hook && !line.empty() && !drift) {
            // One line of the hook lasts through the accented beat.
            // Avoid an endless chain of different syllables. Leave the
            // original lead-in alone and lengthen only a real chord tone.
            if (chorus && answer && line.size() > (size_t)head+2) {
                auto tail = std::find_if(line.begin()+head, line.end(), [&](const Mel& n) {
                    return n.pos >= beats && n.pos < end-1.1f && n.strong;
                });
                if (tail != line.end() && tail+1 != line.end()) {
                    float stop = end - (id == "popballad" || id == "mandopop" ? .75f :
                                        id == "pop" ? .5f : .48f);
                    tail->dur = stop - tail->pos;
                    tail->vel *= 1.06f;
                    line.erase(tail+1,line.end());
                }
            } else if (!chorus && !answer && line.size() > (size_t)head+1) {
                // In the verse the short weak syllables lead into the
                // stressed word on one repeated pitch.
                for (size_t i = std::max(head,1); i+1 < line.size(); ++i) {
                    if (line[i].strong || line[i].dur > .59f || line[i].pos < beats) continue;
                    line[i].pitch = line[i+1].pitch;
                    line[i].vel *= .89f;
                    break;
                }
            }
        }
    }
    fitPhrase(line, m, patch, first, previous, shift, cadence, head);

    // One gesture per answer, chosen before playing either bar. Never break up the
    // landing, or let a grace note spill over into a different chord or bar.
    bool decorate = (develop || solo) && !drift && !riff && r.chance(amount * 0.8f);
    for (size_t i = 0; i < line.size(); i++) {
        auto& n = line[i];
        const float gap = (i + 1 < line.size() ? line[i + 1].pos : end) - n.pos;
        n.dur = std::min(n.dur, gap * 0.985f);
        int b = (int)(n.pos / beats + 0.001f);
        float offset = n.pos - (float)b * beats;
        const auto& chords = m.chords[(size_t)(first + b) % m.chords.size()];
        float available = beats - offset;
        // A held note can cross a barline in half time. Keep a common tone ringing,
        // but release it before the first chord where it would clash.
        for (int j = b; (float)j * beats < n.pos + n.dur; j++) {
            const auto& changes = m.chords[(size_t)(first + j) % m.chords.size()];
            for (auto& [pos, chord] : changes) {
                float until = (float)j * beats + pos - n.pos;
                if (until <= 0.001f) continue;
                available = std::min(available, until);
                if (!chord.has(n.pitch)) n.dur = std::min(n.dur, until * 0.97f);
            }
        }
        // Accents trace a small arc; the answer settles at the end of the phrase.
        float x = n.pos / end;
        n.vel *= (answer ? 0.97f : 1.f) + 0.085f * std::sin(kPi * x) - (cadence ? 0.09f * x : 0.f);
        if (!decorate || i == 0 || i + 1 == line.size() || n.dur < 1.f || n.dur > available + 0.001f) continue;
        if (generation >= StyleGeneration && (int)i < head) continue;
        int up = stepInMask(n.pitch, chordScale(scaleMask(m.key, m.mode), chordAt(chords, offset)), r.chance(0.5f) ? 1 : -1);
        if (up > patch.hi || up < patch.lo) continue;
        float len = n.dur;
        n.dur *= 0.5f;
        Mel passing{n.pos + len * 0.5f, len * 0.24f, up, n.vel * 0.78f};
        Mel back{n.pos + len * 0.75f, len * 0.24f, n.pitch, n.vel * 0.88f};
        line.insert(line.begin() + (long)i + 1, {passing, back});
        i += 2;
        decorate = false;
    }
}

}  // namespace mg
