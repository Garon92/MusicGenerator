// Right-hand strokes and left-hand damping, after the voicing and ensemble pass.
#include "players.h"

namespace mg {
namespace {
using Notes = std::vector<NoteOut*>;

// Find the nearest four-fret position for the pitches already chosen by
// grip(). The open strings are available in every position. The same
// calculation on single notes lets a broken chord ring across strings.
struct Hand {
    int position = 1;
    std::array<int, 6> string{};
};

Hand place(const Notes& line, size_t i, int count, int from, const std::array<int, 6>& open) {
    Hand best;
    best.position = from;
    int cost = 1000;
    for (int pos = 1; pos <= 22; ++pos) {
        Hand h;
        h.position = pos;
        int penalty = 5 * std::abs(pos - from) + pos;
        int s = 0;
        for (int j = 0; j < count; ++j) {
            while (s < 6) {
                int fret = (int)line[i + j]->key - open[s];
                if (!fret || (fret >= pos && fret < pos + 4)) {
                    penalty += fret != 0;
                    break;
                }
                ++s;
            }
            if (s >= 6) { penalty = 1000; break; }
            h.string[j] = s++;
        }
        if (penalty < cost) { best = h; cost = penalty; }
    }
    // A countervoice can contain a doubling outside a normal guitar grip.
    if (cost == 1000) for (int j = 0; j < count; ++j) best.string[j] = j;
    return best;
}

void damp(NoteOut& old, const NoteOut& next, float beatMs, float prepare) {
    float available = next.beat - old.beat + (next.ms - old.ms - prepare) / beatMs;
    old.dur = std::min(old.dur, std::max(0.02f, available));
}

// A swung eighth is still an upstroke. For a sixteenth-note pattern
// the hand passes down on both eighths, including the delayed one.
bool upstroke(float beat, bool fast, const Performance& music) {
    // Reset at the second dotted quarter in 6/8.
    if (music.info.metre == 6 && beat >= 1.5f) beat -= 1.5f;
    float phase = beat - std::floor(beat);
    float mid = 0.5f + music.spec.s8 / 6.f;
    if (!fast) return phase >= mid * 0.75f;
    return phase < mid ? phase > mid * 0.32f : phase > mid + (1 - mid) * 0.32f;
}

// Choose a single gesture for each electric lead note. In particular,
// the pick that starts a bend must survive the hammer-on rules for a run.
void leadTouch(NoteOut& n, const NoteOut* prev, const NoteOut* next,
               const Performance& music, bool close, bool up, bool blues) {
    const float beatMs = music.beatMs;
    const float duration = n.dur * beatMs;
    const float step = prev ? n.key-prev->key : 0;
    const float space = (next ? next->beat : music.beats) - n.beat - n.dur;
    const bool rest = space*beatMs > 110.f || (!next && music.ending);
    const bool summit = step > 0 && (rest || (next && next->key < n.key));
    const bool held = duration > 285.f;
    const bool bend = close && step > 0 && step <= 2 && held && (summit || n.slide);
    const bool slur = close && !bend && !n.slide && step != 0 && std::abs(step) <= 3 &&
                      (n.beat-prev->beat)*beatMs < 350.f && (up || n.vel < prev->vel);
    if (bend) {
        n.slide = -step;
        n.slideTime = std::min(duration*0.00055f, blues ? 0.29f : 0.21f);
    } else if (slur) {
        n.legato = std::max(n.legato, step > 0 ? 0.66f : 0.76f);
        n.vel *= step > 0 ? 0.94f : 0.89f;
    } else if (!n.slide && !n.legato) {
        // A string pulled sideways by the pick starts a few cents sharp.
        // On the return stroke the pick only glances off the string.
        n.vel *= up ? 0.94f : 1.03f;
        if (!up && !blues && n.vel > 0.60f) {
            n.slide = 0.04f + 0.23f * (n.vel-0.60f);
            n.slideTime = 0.074f;
        }
    }

    const float high = clamp01((n.key - 68.f)/13.f);
    n.vel *= 1.f - high * (blues ? 0.18f : 0.12f);
    if (blues) {
        // Leave the warm attack of a lower string intact. Play closer
        // to the neck on the high strings and roll off the hard accents.
        n.legato = std::max(n.legato, 0.12f + high*0.24f);
        if (n.vel > 0.76f) n.vel = 0.76f + 0.22f*(n.vel-0.76f);
        const int degree = mod(int(n.key)-music.info.key, 12);
        if (!n.slide && held && (degree == 3 || degree == 7 || degree == 10)) {
            n.slide = degree == 3 ? 0.31f : degree == 7 ? -1.02f : -0.55f;
            n.slideTime = degree == 3 ? 0.34f : 0.26f;
        }
    }
    // Let a held string lose its edge as the pick leaves it. A lifted
    // finger at the end of a phrase tapers sooner than a connected note.
    n.arc = clamp01((duration - 85.f)/345.f) * (blues ? 0.56f : rest ? 0.42f : 0.23f);
    if (held && rest) n.swell = -0.25f;
}

void pick(Performance& music, Player& player, bool bass) {
    auto& line = player.notes;
    const auto& p = *player.patch;
    std::string_view id = p.id;
    bool harp = id == "harp", banjo = id == "banjo", nylon = id == "gtr_nylon";
    bool upright = id == "bass_upright", picked = id == "bass_pick";
    bool funk = id == "gtr_funk" || player.style == "funk" || player.style == "disco";
    const bool produced = music.info.generation >= GenreGeneration;
    const bool chug = produced && player.style == "metal";
    const bool punk = produced && player.style == "punk";
    const bool folk = produced && player.style == "folk" && !bass && !harp;
    const bool country = produced && player.style == "country";
    const bool post = produced && player.style == "postrock" && !bass;
    const bool indie = produced && player.style == "indie" && !bass;
    const bool blues = produced && player.style == "blues" && !bass;
    const bool driven = produced && !bass && (chug || punk || player.style == "rock");
    const bool electricLead = (driven || blues) && line.front()->ch/2 == CLead;
    const bool brush = produced && !bass && !banjo && (country || player.style == "celtic");
    const bool flamenco = produced && nylon && player.style == "flamenco";
    const bool soloFlamenco = flamenco && music.info.metre == 6 && !music.spec.blend;
    const bool roll = driven || brush || blues || indie || post || flamenco;
    const bool skank = produced && !bass && (player.style == "dub" || player.style == "reggae");
    Rng touch(combine(music.info.seed, 0x72616b65 + music.info.pieceBar * ChanCount + line.front()->ch/2));
    const std::array<int, 6> open = bass ? std::array{28, 33, 38, 43, 128, 128}
                                         : std::array{p.lo == 38 ? 38 : 40, 45, 50, 55, 59, 64};
    const float beatMs = music.beatMs;
    const NoteOut* prev = player.previous;
    int position = 1, lastString = -1;
    bool second = false;
    NoteOut* ringing[6]{};
    for (size_t i = 0; i < line.size();) {
        auto& first = *line[i];
        float beat = first.beat, start = first.ms, pressure = 0, shortest = first.dur;
        size_t end = i;
        while (end < line.size() && line[end]->beat - beat < 0.001f) {
            const auto& n = *line[end++];
            start = std::min(start, n.ms);
            pressure += n.vel;
            shortest = std::min(shortest, n.dur);
        }
        int count = (int)(end - i);
        pressure /= count;
        float before = prev ? beat - prev->beat : 100;
        float after = end < line.size() ? line[end]->beat - beat : music.beats - beat;
        bool fast = funk || before < 0.37f || (end < line.size() && after < 0.37f);
        bool downpick = punk && !fast;
        bool up = !harp && !nylon && !banjo && !folk && !downpick && upstroke(beat, fast, music);
        bool chord = count > 1, shortHit = shortest * beatMs < 180.f;
        if (flamenco && chord)
            up = std::abs(beat-2.5f) < .02f || std::abs(beat-.75f) < .02f;
        bool palm = first.mute > 0;
        bool close = prev && (before - prev->dur) * beatMs < 85.f;
        // After digging into the first string the wrist loosens. A light
        // brush travels more slowly and catches less of the low strings.
        float ease = touch.range(0.82f, 1.18f);
        bool kick = bass && std::any_of(music.part[CKick].notes.begin(), music.part[CKick].notes.end(),
            [beat](const NoteOut* k) { return std::fabs(k->beat - beat) < 0.001f && k->vel > 0.46f; });

        // A single arm movement: the harder the attack the less time
        // between strings. Fingerstyle pinches are almost simultaneous;
        // the harp rolls from the bottom and voices the upper thumb.
        Hand hand;
        bool fretted = !harp && count <= 6;
        if (fretted) hand = place(line, i, count, position, open);
        int shift = fretted ? std::abs(hand.position - position) : 0;
        float spacing = harp ? 17.f : nylon ? 6.f : banjo ? 3.5f : funk || p.amp > 0 ? 4.5f : 10.f;
        if (folk) spacing = 3.5f;
        if (brush && chord) spacing = up ? 12.f : 20.f;
        if (driven) spacing = palm ? 4.5f : chug ? 7.f : punk ? 8.f : 12.f;
        if (blues && chord) spacing = up ? 7.f : 13.f;
        if (flamenco && chord) spacing = up ? 8.f : shortHit ? 9.f : 12.f;
        if (soloFlamenco && chord) spacing *= 1.31f;
        if (roll) spacing *= ease;
        spacing *= (1.45f - 0.8f * pressure) * (up ? 0.76f : 1.f);
        if (shortHit) spacing *= roll ? 0.86f : 0.68f;
        int span = fretted ? hand.string[count-1] - hand.string[0] : count - 1;
        float spread = std::min(spacing * span, beatMs * std::max(0.f, std::min(shortest, after)) * 0.36f);

        if (shift) {
            // Moving up the neck lifts the fingers, but an open string
            // can keep sounding while the hand moves.
            for (int s = 0; s < 6; ++s) if (auto* old = ringing[s]) {
                if (old->key == open[s]) continue;
                damp(*old, first, beatMs, 12.f + std::min(48, shift * 6) + first.ms - start);
                ringing[s] = nullptr;
            }
            if (!kick && close) start += std::min(7, shift * 2);
            position = hand.position;
        }
        for (int j = 0; j < count; ++j) {
            auto& n = *line[i+j];
            int s = fretted ? hand.string[j] : j;
            if (chord) {
                float t = float(s - (fretted ? hand.string[0] : 0)) / std::max(1, span);
                float travel = up ? 1 - t : t;
                float delay = spread * travel * (1.12f - 0.12f * travel);
                n.ms = start + delay;
                float weight = 1.07f - 0.15f * travel;
                if (up) weight *= 1.f - 0.20f * travel;
                if (harp || nylon || banjo || folk) weight = j == count-1 ? 1.08f : j == 0 ? 1.02f : 0.89f;
                n.vel = lerp(n.vel, pressure, roll ? 0.24f : 0.57f) * weight;
                // A left-hand chop closes as a unit. Otherwise the heel
                // lands on the wound strings first, leaving the top free
                // until the written rest. This is independent of pick direction.
                float gate = shortHit && !harp && !roll ? shortest : n.dur;
                float release = 0;
                if (roll || skank) {
                    float lead = skank ? 12.f : palm ? 14.f : country ? 56.f : brush ? 82.f :
                                 punk ? 28.f : driven ? 38.f : 54.f;
                    release = (1.f - t) * std::min(gate * beatMs * 0.29f, lead * ease);
                    if (!palm && j == 0 && (brush || blues) && !up)
                        n.mute = touch.range(0.08f, 0.20f);
                }
                n.dur = std::min(n.dur, std::max(0.02f, gate - (delay + release) / beatMs));
                // A short, bright accent can still be stopped cleanly.
                // Reserve the dead-string take for scratches and ghost strokes.
                bool scratch = (funk && pressure < 0.8f) || (up && pressure < 0.63f) || pressure < 0.50f;
                if (!harp && !nylon && !banjo && !country && !punk && !chug && shortHit && scratch)
                    n.mute = std::max(n.mute, funk ? 0.58f : 0.32f);
            } else {
                n.ms = start;
                // Alternating fingers, except when the same finger can
                // rake straight back onto the next lower bass string.
                bool rake = bass && !picked && close && s == lastString - 1;
                if (!close || before * beatMs > 420) second = false;
                else if (!rake) second = !second;
                if (bass) {
                    if (i && s != lastString)
                        damp(*line[i-1], n, beatMs, upright ? 30.f : rake ? 6.f : 17.f);
                    float stroke = picked ? (up ? 0.91f : 1.05f) : rake ? 0.94f : second ? 0.96f : 1.03f;
                    n.vel *= kick ? std::max(1.f, stroke) : stroke;
                    if ((chug || punk) && close && prev && prev->key == n.key) {
                        // Keep the low string vibrating where the guitar
                        // re-picks it. Let the kick carry the next attack.
                        n.legato = std::max(n.legato, kick ? 0.43f : 0.24f);
                    } else if (shortHit && (n.vel < 0.48f || (picked && up && !kick && n.vel < 0.63f)))
                        n.mute = std::max(n.mute, n.dur < 0.12f ? 0.84f : 0.43f);
                    if (upright && shift >= 2 && close && !kick && n.dur * beatMs > 220) {
                        n.slide = prev->key < n.key ? -0.32f : 0.32f;
                        n.slideTime = 0.078f;
                    }
                } else if (harp || banjo || nylon || folk) {
                    // Anchor the roll with the thumb, and bring out a
                    // change of direction in a rising harp figure.
                    bool crown = (end == line.size() || n.key > line[end]->key) && (!prev || n.key > prev->key);
                    bool thumb = harp ? crown : s <= 2 || (banjo && s < lastString);
                    if (flamenco && close && i && s == lastString && before * beatMs < 255 &&
                        std::abs(n.key-prev->key) <= 2 && n.key != prev->key) {
                        n.legato = n.key > prev->key ? .57f : .72f;
                        n.vel *= .93f;
                    }
                    n.vel *= thumb ? 1.08f : second ? 0.94f : 0.99f;
                    if (second && !thumb) n.ms += 2.f;
                } else if (electricLead && !n.mute) {
                    leadTouch(n, prev, end < line.size() ? line[end] : nullptr, music, close, up, blues);
                } else {
                    bool slur = close && !shift && s == lastString && before * beatMs < 290.f &&
                                std::abs(n.key - prev->key) <= 2 && n.key != prev->key && !n.mute && !prev->mute;
                    if (slur && !n.slide && n.vel <= prev->vel) {
                        // Hammer-on or pull-off with the fretting hand.
                        // Suppress the recorded pick transient as well.
                        n.legato = n.key > prev->key ? 0.62f : 0.76f;
                        n.vel *= n.key > prev->key ? 0.90f : 0.86f;
                    } else n.vel *= up ? 0.94f : 1.03f;
                }
            }
            if (soloFlamenco) {
                // Strike towards the bridge with the nails. The thumb
                // stays rounder. Short brushes spring off a little early.
                const bool low = n.ch/2 == CBass;
                n.nail = (low ? .24f : chord ? (up ? .67f : .92f) : second ? .43f : .56f) *
                         (.57f + .42f * n.vel);
                if (chord && shortHit) n.swell = -.34f;
                if (up && chord) n.ms -= 5.f;
                if (n.legato > 0) n.nail *= .24f;
                if (low) n.ms -= 4.f;
            } else if (folk) {
                // The pad of a finger gives a rounder onset. Keep a little
                // nail on the highest voice and stop only the bass thumb.
                bool thumb = s <= 2 && n.key < 55;
                n.legato = std::max(n.legato, thumb ? 0.39f : second ? 0.61f : 0.48f);
                if (thumb && n.ch/2 == CComp) n.mute = std::max(n.mute, 0.095f);
                if (!thumb) n.ms += chord ? 0.f : 3.5f;
            } else if (post) {
                // Swells have no distinct pick. The wrist still returns
                // more lightly between accented strokes of a tremolo.
                n.legato = std::max(n.legato, n.dur > 0.6f ? 0.81f : up ? 0.64f : 0.36f);
            } else if (indie && n.ch/2 == CComp) {
                // A fresh picked accent can stand out beneath a ringing
                // high string. Keep the answering notes softer.
                bool accent = !up && (!close || n.vel > 0.66f);
                n.legato = std::max(n.legato, accent ? 0.08f : n.key >= 64 ? 0.51f : up ? 0.37f : 0.18f);
            } else if (brush && chord) {
                n.legato = std::max(n.legato, up ? 0.33f : 0.23f);
            }
            if (driven && n.ch/2 != CLead) {
                // Close the entire grip before the next pick, including
                // upper strings that are skipped by the next low note.
                // Allow time for the amp and the second take to die away.
                if ((chug || punk) && (n.ch/2 == CComp || n.ch/2 == CComp2)) {
                    float room = after * beatMs;
                    // Give a low, palm-muted string at least a few
                    // periods before stopping it for the next stroke.
                    // Across repeated eighths the pick returns while
                    // the fret stays down. A change or a deliberate
                    // stop still lifts the whole grip.
                    bool repeat = end < line.size() && first.key == line[end]->key && after <= 0.55f;
                    float gap = chug && palm ? std::min(room*0.16f, 17.f) :
                                punk ? (repeat ? 9.f : palm ? 24.f : 19.f) :
                                std::min(room * 0.39f, repeat && after > 0.37f ? 16.f : 34.f);
                    float next = end < line.size() ? line[end]->ms : 0.f;
                    n.dur = std::min(n.dur, std::max(0.02f, (room + next - n.ms - gap) / beatMs));
                }
                // The pick digs in after a rest, easing off on a repeated
                // pitch. A slight sharp attack settles back onto the fret.
                if (close && !shift && (up || (punk && std::fmod(beat, 1.f) > 0.4f)))
                    n.vel *= punk ? 0.91f : 0.94f;
                if (!n.slide && (!chord || j == 0) && n.vel > 0.62f) {
                    n.slide = (n.vel-0.58f) * (n.mute ? 0.49f : 0.28f);
                    n.slideTime = n.mute ? 0.072f : 0.12f;
                }
            }
            if (country && n.ch/2 == CLead && !bass && !chord && !n.mute) {
                // Move into a bend on the fretting hand. A connected
                // second note isn't re-picked just because the melody
                // crosses the nominal string boundary of an open shape.
                bool hammer = prev && close && n.key != prev->key && std::abs(n.key-prev->key) <= 3.f &&
                              before*beatMs < 350 && std::fmod(beat, 1.f) > 0.1f;
                if (hammer && n.legato == 0) {
                    n.legato = std::max(n.legato, n.key > prev->key ? 0.66f : 0.73f);
                    n.vel *= 0.92f;
                } else n.legato = std::max(n.legato, up ? 0.31f : 0.18f);
                if (n.key > 70) n.vel *= 1.f - clamp01((n.key - 70.f)/12.f) * 0.10f;
                if (!n.slide && n.dur * beatMs > 305.f && close && prev &&
                    n.key > prev->key && n.key-prev->key <= 2.f) {
                    n.slide = prev->key-n.key;
                    n.slideTime = 0.13f;
                }
            }
            if (harp) {
                // Place the finger on a repeating string before replucking it.
                for (size_t k = i; k-- > 0;) if (line[k]->key == n.key) {
                    damp(*line[k], n, beatMs, 34);
                    break;
                }
            } else if (fretted) {
                if (auto* old = ringing[s]) {
                    bool repeated = old->key == n.key;
                    float prepare = repeated ? (chug || punk ? 10.f : post ? 9.f : 26.f) : 8.f;
                    if (roll && repeated) prepare *= ease;
                    damp(*old, n, beatMs, prepare);
                }
                ringing[s] = &n;
                lastString = s;
            }
            n.vel = clamp01(n.vel);
        }
        prev = line[end-1];
        i = end;
    }
}
// A ringing drone, a stretched melody string and paired courses all need
// different gestures from the six-string guitar. Timing is in milliseconds
// so the pick speed doesn't depend on an automatic tempo change.
void regionalStrings(Performance& m, Player& p, std::string_view id) {
    const auto& line = p.notes;
    const NoteOut* prev = p.previous;
    for (size_t i = 0; i < line.size(); ++i) {
        NoteOut& n = *line[i];
        bool up = upstroke(n.beat, false, m);
        float delta = prev ? n.key - prev->key : 0;
        float space = prev ? (n.beat - prev->beat - prev->dur)*m.beatMs : 1000.f;
        bool close = prev && space < 105.f && prev->beat < n.beat;
        float ms = n.dur * m.beatMs;
        if (id == "tanpura") {
            // The hand lingers after returning to the upper strings.
            bool low = n.ch/2 == CBass;
            n.vel *= low ? .77f : .89f;
            n.ms += low ? 0.f : n.beat < .25f ? 43.f : 17.f;
            n.slide = 0;
        } else if (id == "sitar") {
            n.vel *= up ? .90f : 1.04f;
            if (close && delta > 0 && delta <= 4 && ms > 145.f) {
                // Meend. Pull up from the previous fret without striking
                // the new note at full velocity.
                n.slide = -delta;
                n.slideTime = std::min(.23f, .00049f*ms);
                n.legato = .86f;
            }
        } else if (id == "oud") {
            n.vel *= up ? .89f : 1.03f;
            if (close && std::abs(delta) <= 2 && delta && ms > 125.f) {
                n.slide = -.62f*delta;
                n.slideTime = .065f;
                n.legato = .49f;
            }
            if (i && close) damp(*line[i-1], n, m.beatMs, 8.f);
        } else if (id == "guitarra_pt") {
            bool thumb = i+1 < line.size() && line[i+1]->beat == n.beat;
            n.ms += thumb ? -6.f : up ? 3.f : 0.f;
            n.vel *= thumb ? .85f : up ? .94f : 1.02f;
            if (n.ch/2 != CLead) n.dur = std::min(n.dur, 340.f / m.beatMs);
        } else {
            // The four-string cavaquinho stops between the short chops;
            // each rake takes about ten milliseconds from edge to edge.
            bool treble = i+1 == line.size() || line[i+1]->beat != n.beat;
            n.vel *= treble ? 1.05f : .88f;
            if (n.ch/2 == CComp) {
                n.ms = n.ms*.28f + (up ? -1.f : 1.f) * (n.key-62.f)*.55f;
                n.dur = std::min(n.dur, (n.mute ? 42.f : up ? 78.f : 131.f)/m.beatMs);
            }
        }
        n.vel = clamp01(n.vel);
        prev = &n;
    }
}
} // namespace

void playStrings(Performance& music) {
    for (auto& player : music.part) {
        if (!player.patch || player.notes.empty() || player.patch->kind != Kind::Sample) continue;
        std::string_view family = player.patch->fam, id = player.patch->id;
        if (id == "sitar_live") id = "sitar";
        if (id == "tanpura_live") id = "tanpura";
        if (id == "saz") id = "oud";
        bool bass = id == "bass_pick" || id == "bass_finger" || id == "bass_flat" || id == "bass_upright";
        if (id == "sitar" || id == "tanpura" || id == "oud" || id == "guitarra_pt" || id == "cavaquinho")
            regionalStrings(music, player, id);
        else if (family == "guitar" || bass || id == "banjo" || id == "harp") pick(music, player, bass);
    }
}
} // namespace mg
