// Pick a rhythm section, a song and its interpreters separately. Keep the
// choice stable near a tie while continuously varying tempo, feel and level.
#include "compose.h"

namespace mg {

void Composer::arrangeStyles(Spec& o, const std::vector<float>& w, float sum) {
    const auto& st = idioms();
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
    bool duo = recital && amount(partner) >= 0.15f && o.pianoShare + amount(partner) >= 0.76f;
    o.pianoPop = duo && partner == pop;
    bool jazz = st[partner].family == "jazz";
    // In a piano arrangement use the partner's language for the song,
    // including the melody cells, while keeping the piano sample.
    int song = duo ? partner : choose([&](int i) {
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
    o.tune = duo ? partner : lead;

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
