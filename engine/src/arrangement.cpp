// Pick a rhythm section, a song and its interpreters separately. Keep the
// choice stable near a tie while continuously varying tempo, feel and level.
#include "compose.h"

namespace mg {

void Composer::arrangeStyles(Spec& o, const std::vector<float>& w, float sum) {
    const auto& st = o.scenes ? mg::scenes() : o.produced ? genres() : idioms();
    const int piano = styleIndex("piano"), pop = styleIndex("pop");
    auto amount = [&](int i) { return i < 0 ? 0.f : w[i] / sum; };
    auto put = [&](Role r, int i) {
        o.src[r] = i >= 0 && st[i].has(r) ? i : -1;
        o.stretch[r] = 1;
        o.share[r] = amount(o.src[r]);
    };
    for (int r = 0; r < RoleCount; ++r) put((Role)r, -1);
    std::vector<int> active;
    for (size_t i = 0; i < w.size(); ++i) if (w[i] > 0) active.push_back((int)i);
    if (active.empty()) return;
    o.blend = active.size() > 1;
    o.pianoShare = amount(piano);
    if (!o.blend) {
        for (int r = 0; r < RoleCount; ++r) put((Role)r, o.lead);
        if (o.lead == piano) put(RPad, -1);
        return;
    }

    // Proportions determine the size of the job. A small accent can add
    // syncopation without taking over all the chords in the song.
    const float top = amount(o.lead);
    auto weight = [&](int i) { return std::min(1.f, amount(i) / (top * 0.9f)); };
    auto choose = [&](auto score) {
        int winner = -1;
        float high = 0;
        for (int i : active) {
            float s = weight(i) * score(i);
            if (s > high) winner = i, high = s;
        }
        return winner;
    };
    int partner = choose([&](int i) { return i == piano ? 0.f : 1.f; });
    bool recital = o.pianoShare >= 0.2f && o.pianoShare >= 0.32f * top;
    bool pianoSong = recital && amount(partner) >= 0.15f && o.pianoShare + amount(partner) >= 0.76f;
    // Keep the partner's song when more players join. Under ten percent
    // a guest can colour the pianist's accents. Above that, give the
    // guest its own part instead of reducing the entire score to two hands.
    bool duo = pianoSong && (!o.produced || o.pianoShare + amount(partner) > 0.905f);
    o.pianoPop = duo && partner == pop;
    bool jazz = st[partner].family == "jazz";
    // In a piano arrangement use the partner's language for the song,
    // including the melody cells, while keeping the piano sample.
    int song = pianoSong ? partner : choose([&](int i) {
        auto& a = st[i];
        return (a.sig[RHarm] + a.sig[RForm]) * (a.family == "pop" ? 1.17f : 1.f);
    });
    put(RHarm, song);
    put(RForm, song);

    int kit = choose([&](int i) {
        auto& a = st[i];
        if (a.grooves.empty() || amount(i) < top * 0.26f) return 0.f;
        return a.sig[RKick] + a.sig[RSnare] + a.sig[RHats] + 0.65f * a.sig[RPerc];
    });
    int bass = choose([&](int i) {
        if (!st[i].has(RBass) || amount(i) < top * 0.26f) return 0.f;
        return st[i].sig[RBass] * (i == kit ? 1.36f : 1.f);
    });
    if (o.pianoPop) {
        // Fade the band in from silence as pop becomes the larger share.
        o.rhythmLevel = clamp01((amount(pop) - o.pianoShare) / 0.32f);
        kit = bass = o.rhythmLevel > 0 ? pop : -1;
        o.mix[MSide] = o.rise = o.crash = 0;
        o.mix[MDly] *= 0.2f;
    } else {
        float pulse = 0;
        for (int i : active) if (!st[i].grooves.empty()) pulse += amount(i);
        if (kit >= 0) {
            o.mix[MKick] *= std::sqrt(pulse);
            o.crash *= pulse;
        }
        if (duo) o.rhythmLevel = clamp01(1.7f * amount(partner));
    }
    for (Role r : {RKick, RSnare, RHats}) put(r, kit);
    put(RBass, bass);

    int lead = recital ? piano : choose([&](int i) {
        auto& a = st[i];
        float tune = a.sig[RLead] * (i == kit || i == bass ? 0.69f : 1.f);
        if (a.kind == LeadKind::Head || a.kind == LeadKind::Tune) tune *= 1.16f;
        return tune;
    });
    bool twoHands = duo && (o.pianoPop || jazz || o.pianoShare > 0.6f);
    int comp = twoHands ? piano : choose([&](int i) {
        float load = (i == kit ? 0.45f : 0.f) + (i == bass ? 0.3f : 0.f) + (i == lead ? 0.9f : 0.f);
        // Give a substantial third contributor the accompaniment.
        float bonus = i != kit && i != bass && i != lead && i != song ? 1.6f : 1.f;
        return st[i].sig[RComp] * bonus / (1.f + load);
    });
    if (!recital && o.pianoShare >= 0.05f && active.size() == 2) comp = piano;
    if (active.size() == 2 && !twoHands) {
        for (int i : active) if (i != lead && i != bass && i != kit && amount(i) >= 0.15f) comp = i;
    }
    put(RLead, lead);
    put(RComp, comp);
    o.tune = pianoSong ? partner : lead;

    auto unused = [&](int i) {
        return std::find(o.src, o.src + RoleCount, i) == o.src + RoleCount && i != o.tune;
    };
    // A section can keep its own characteristic ostinato, horn answers
    // or clave. Do not copy every optional track of every contributor.
    if (!o.pianoPop) for (Role r : {RPerc, RArp, RPad, RStab, RComp2, RTex}) {
        int owner = r == RPerc ? kit : comp;
        int source = choose([&](int i) {
            auto& a = st[i];
            if (i == piano || !a.has(r) || amount(i) < 0.12f) return 0.f;
            if (i != owner && a.sig[r] < 0.7f && r != RTex && !unused(i)) return 0.f;
            if (twoHands && (r == RComp2 || (r == RArp && a.sig[r] < 0.9f))) return 0.f;
            return a.sig[r] * (unused(i) ? 2.2f : 1.f);
        });
        put(r, source);
    }
    if (o.produced && !o.pianoPop) {
        // The music with the strongest rhythmic identity gets a rhythm
        // section, even if its partner supplies the tune and harmony.
        auto club = [&](int i) { return i >= 0 && st[i].club(); };
        auto beat = [&](int i) { return st[i].beat(); };
        int pulse = choose([&](int i) {
            if (amount(i) < top * 0.32f || !st[i].has(RKick)) return 0.f;
            if (club(i)) return 3.2f;
            if (beat(i)) return 2.8f;
            if (st[i].pulse == Pulse::Band) return 2.1f;
            return st[i].sig[RKick] + 0.6f * st[i].sig[RSnare];
        });
        if (pulse >= 0 && (beat(pulse) || st[pulse].pulse == Pulse::Band)) {
            for (Role r : {RKick, RSnare, RHats, RBass, RForm}) put(r, pulse);
            if (beat(pulse)) {
                // A swung guest phrases over the beat. Its eighths must
                // not turn a sixteenth shuffle into a dotted break.
                o.s8 = st[pulse].s8;
                o.s16 = st[pulse].s16;
                o.lay = st[pulse].lay;
                for (MixPar m : {MKick, MBass, MSide, MDrive})
                    o.mix[m] = lerp(o.mix[m], st[pulse].mix[m], 0.74f);
            }
            int tune = choose([&](int i) {
                if (i == pulse || amount(i) < 0.15f || club(i) || !st[i].has(RLead)) return 0.f;
                if (i == piano) return 2.8f;
                if (st[i].family == "orchestral" || st[i].family == "jazz") return 1.8f;
                return st[i].sig[RLead];
            });
            if (tune >= 0 && !duo && (amount(tune) >= 0.24f || club(pulse))) {
                put(RLead, tune);
                o.tune = pianoSong && tune == piano ? partner : tune;
                if (!pianoSong && amount(tune) >= 0.30f && !beat(tune)) put(RHarm, tune);
            }
            // Keep the guitar riff on a separate staff from the
            // orchestra, which can then answer with the long line.
            int guitar = choose([&](int i) {
                if (amount(i) < 0.12f || !st[i].has(RComp)) return 0.f;
                if (st[i].id == "metal" || st[i].id == "folk") return 1.5f;
                return st[i].family == "rock" ? st[i].sig[RComp] : 0.f;
            });
            if (!twoHands && guitar >= 0) put(RComp, guitar);
            else if (!twoHands && tune >= 0 && club(pulse) && st[tune].has(RComp)) put(RComp, tune);
            if (tune >= 0 && st[tune].family == "orchestral" && tune != piano) {
                for (Role r : {RPad, RArp}) if (st[tune].has(r)) put(r, tune);
                if (guitar >= 0 && st[guitar].has(RComp2) && amount(guitar) >= 0.4f)
                    put(RComp2, guitar);
            }
            // In a hybrid break the main downbeat and sub stay together.
            // A second drum machine may take the backbeat or offbeats.
            int other = choose([&](int i) {
                return i != pulse && amount(i) >= 0.12f && club(i) ? 1.f : 0.f;
            });
            if (other >= 0 && club(pulse)) {
                if (st[other].id == "industrial") put(RPerc, other);
                if (st[other].pulse == Pulse::Breaks || st[other].id == "industrial") put(RSnare, other);
                else put(RHats, other);
                if (tune < 0 && guitar < 0 && !twoHands) put(RComp, other);
            }
        }
        // A sparse soloist may rest until the chorus. Give it the backing
        // figure too when the other style already has the rhythm section.
        // Conversely a club guest can lose every part to a louder band.
        if (active.size() == 2 && !twoHands) {
            for (int i : active) {
                if (amount(i) < 0.15f || i == o.src[RKick] || i == o.src[RBass]) continue;
                if (i != o.src[RLead] || st[i].kind == LeadKind::Drift ||
                    st[i].id == "minimal" || st[i].id == "downtempo") {
                    if (st[i].has(RComp)) put(RComp, i);
                }
            }
        }
        // Give each substantial guest a sounding part, where available.
        // Changes to the song form alone do not introduce a new voice.
        auto sounding = [&](int i) {
            return std::find(o.src, o.src + RStab + 1, i) != o.src + RStab + 1;
        };
        if (!twoHands && active.size() >= 3) for (int i : active) {
            if (amount(i) < 0.095f || sounding(i)) continue;
            // A second guitarist has more identity than a generic pad.
            if ((st[i].id == "metal" || st[i].id == "folk") &&
                o.src[RComp] == piano && o.src[RLead] == piano) {
                put(RComp, i);
                continue;
            }
            // Where two guests need the same chair, move the more
            // versatile one to a compatible open part. Keep the pulse,
            // principal melody and riff intact.
            bool visited[RoleCount]{};
            auto seat = [&](auto&& self, int guest) -> bool {
                for (bool move : {false, true}) {
                    constexpr Role melodic[] = {RPad, RArp, RComp2, RStab, RPerc};
                    constexpr Role picked[] = {RComp2, RArp, RStab, RPerc, RPad};
                    const auto& order = st[guest].family == "rock" || st[guest].id == "folk" ? picked : melodic;
                    for (Role r : order) {
                        int old = o.src[r];
                        if (visited[r] || !st[guest].has(r) || old == guest) continue;
                        bool last = old >= 0 && std::count(o.src, o.src + RStab + 1, old) == 1;
                        if (move != last) continue;
                        visited[r] = true;
                        if (last && !self(self, old)) continue;
                        put(r, guest);
                        return true;
                    }
                }
                return false;
            };
            if (!seat(seat, i) && st[i].has(RComp) &&
                std::count(o.src, o.src + RStab + 1, o.src[RComp]) > 1) put(RComp, i);
        }
    }
    o.colour = choose([&](int i) { return unused(i) ? 1.f : 0.f; });
    o.colourWeight = amount(o.colour);
    if (o.colour >= 0) {
        // Even a small colour changes the articulation. It does not get
        // a full-volume extra track or replace the song's vocabulary.
        o.hum = lerp(o.hum, st[o.colour].hum, o.colourWeight);
    }
}

void Composer::colourPhrase(BarOut& o) {
    if (spec.colour < 0 || !layer[RComp] || spec.locked[BandBacking]) return;
    auto& guest = book()[spec.colour];
    const auto& patterns = guest.part[RComp].pats;
    if (patterns.empty() || !slots[CComp].on) return;
    const auto& pattern = patterns[combine(pieceSeed, (uint64_t)spec.colour) % patterns.size()];
    auto accents = events(pattern, bar, 1);
    const float amount = clamp01(spec.colourWeight * 3);
    for (auto& n : o.notes) {
        if (n.ch / 2 != CComp) continue;
        bool stress = std::any_of(accents.begin(), accents.end(), [&](const Ev& e) {
            return std::fabs(warp(e.pos) - n.beat) < 0.02f;
        });
        n.vel = std::min(1.f, n.vel * (1 + amount * (stress ? 0.25f : -0.17f)));
        if (!stress && guest.traits[Dance] > 0.55f) n.dur *= 1 - amount * 0.46f;
    }
}

} // namespace mg
