// Shape the performance from the written form, including on a seek or replay.
#include "compose.h"

namespace mg {

float Composer::dynamics(MixState& mix) const {
    const Section& s = form[sec];
    const char l = s.letter;
    const float drive = 0.52f + 0.72f * spec.traits[Energy];
    if (generation < DynamicsGeneration) {
        float frac = (float)bar / (float)s.bars, e = s.energy;
        if (l == 'p') e += 0.12f * frac;
        if (l == 'u') e = lerp(0.42f, 0.95f, frac);
        if (l == 'k') e += frac > 0.6f ? 0.12f : 0.f;
        if (l == 'a' || l == 's') e += 0.07f * (frac >= 0.5f);
        if (s.openingHook && bar < 4) e -= 0.12f;
        if (l == 'i') e += 0.18f * frac;
        if (l == 'o') e -= 0.12f * frac;
        return clamp01(e * drive);
    }

    // Keep the groove stable for a phrase. Sustained sounds, on the other
    // hand, can open up gradually across all the bars of a crescendo.
    const float x = (float)bar / std::max(1, s.bars - 1);
    const float phrase = (float)(bar / 4) / std::max(1, s.bars / 4 - 1);
    float level, db;
    if (s.peak >= 0) {
        // Full entrance, a little space for the reply, then a second lift.
        const bool reply = bar % 8 >= 2 && bar % 8 < 4;
        level = 0.78f + 0.18f * s.peak + 0.04f * phrase;
        db = -0.20f + 1.65f * s.peak + 0.20f * x - (reply ? 0.24f : 0.f);
    } else if (s.openingHook) {
        level = bar < 4 ? 0.44f : 0.59f;
        db = lerp(-1.9f, -1.35f, x);
    } else switch (l) {
        case 'a':
            level = (s.turn ? 0.49f : 0.42f) + 0.11f * phrase;
            db = (s.turn ? -1.85f : -2.2f) + 0.5f * x;
            break;
        case 'p':
            level = lerp(0.50f, 0.71f, x);
            db = lerp(-1.95f, -1.15f, x);
            break;
        case 's':
            level = lerp(0.56f, 0.80f, phrase);
            db = lerp(-1.1f, 0.1f, x);
            break;
        case 'c':
            level = lerp(0.36f, 0.61f, phrase);
            db = lerp(-2.2f, -1.05f, x);
            break;
        case 'k':
            level = lerp(0.25f, 0.43f, phrase);
            db = lerp(-1.4f, -0.85f, x);
            break;
        case 'u':
            level = lerp(0.41f, 0.84f, x);
            db = lerp(-1.2f, -0.35f, x);
            break;
        case 'i':
            level = lerp(0.28f, 0.45f, x);
            db = lerp(-1.75f, -1.3f, x);
            break;
        default:  // thinning outro or final held chord
            level = lerp(0.55f, 0.28f, x);
            db = lerp(-0.65f, -2.7f, x);
            break;
    }
    // The band leaves more room under a singer who tells a story, and joins in when everybody sings.
    if (generation >= ReplyGeneration && tuneful()) db += s.peak >= 0 ? .6f : l == 'a' ? -.35f : 0.f;
    // An exposed piano or a wash of strings already has a large natural
    // dynamic range. Keep a light touch audible without a rhythm section.
    if (spec.src[RKick] < 0 && spec.src[RBass] < 0) {
        level = 0.25f + 0.75f * level;
        mix.expressionDb = 1.f + 0.45f * db;
    } else {
        mix.expressionDb = db * (0.5f + std::min(0.5f, spec.traits[Energy]));
    }
    mix.breakdown = l == 'k' || l == 'u';
    const float colour = level - 0.65f;
    mix.v[MWide] = clamp01(mix.v[MWide] + 0.48f * colour);
    mix.v[MBright] = clamp01(mix.v[MBright] + 0.14f * colour);

    // At high energy settings keep some room above the first drop.
    if (s.peak < 0) level += s.energy;
    return drive <= 1 ? level * drive : level + (drive - 1) * 2 * level * (1 - level);
}

void Composer::stageLayers() {
    const Section& s = form[sec];
    const bool late = bar >= s.bars / 2;
    const bool answer = bar % 4 >= 2;
    auto signature = [&](Role r) {
        return spec.src[r] >= 0 && styles()[spec.src[r]].sig[r] >= 0.7f;
    };
    // Let a melody-only guest answer the groove in the verse, then
    // lead the call at the peak. Keep the written rests and pickups.
    const int guest = spec.src[RLead];
    if (spec.produced && spec.blend && !spec.pianoPop && guest >= 0 &&
        !have.families && !spec.locked[BandLead] && have.traits[Melody] < 0 &&
        spec.share[RLead] >= .35f && !s.openingHook &&
        ((s.letter == 'a' && answer) || (s.peak >= 0 && !answer)) &&
        std::count(spec.src, spec.src + RStab + 1, guest) == 1)
        layer[RLead] = 1;
    if (s.letter == 'a' || s.letter == 'c' || s.letter == 'p') {
        // Keep a characteristic pulse (clave, ostinato, ...) throughout.
        // A later verse picks up where the first one left off.
        const bool returning = s.letter == 'a' && s.turn;
        if (!late && !signature(RPerc)) layer[RPerc] = 0;
        layer[RStab] = 0;
        if (!layer[RComp]) return;
        if (spec.src[RKick] >= 0 && !signature(RPad) && !(late && (returning || s.letter == 'p')))
            layer[RPad] = 0;
        if (!answer || !late) layer[RComp2] = 0;
        if (!signature(RArp) && (!late || (!returning && !answer))) layer[RArp] = 0;
    } else if (s.peak >= 0) {
        // Let the hook come back after four bars even if the lead usually
        // sits out this section. Sparse melodies keep their long rests.
        if (spec.src[RLead] >= 0 && spec.traits[Melody] >= 0.35f && !answer)
            layer[RLead] = 1;
        if (spec.traits[Density] >= 0.3f) {
            if (spec.src[RPad] >= 0 && spec.src[RKick] >= 0) layer[RPad] = 1;
            if (s.peak == 1 && spec.src[RPerc] >= 0) layer[RPerc] = 1;
        }
        // Let the secondary parts answer the melody in turn. Save the
        // brass hits and the second accompanist for later in the song.
        if (s.peak == 0 && !late) {
            layer[RStab] = layer[RComp2] = 0;
            if (!signature(RPerc)) layer[RPerc] = 0;
        }
        if (!answer && layer[RLead]) layer[RStab] = 0;
        if (layer[RStab] && answer && layer[RComp]) {
            layer[RComp2] = 0;
            if (!signature(RArp)) layer[RArp] = 0;
        }
    }
}

void Composer::playTransition(BarOut& o) {
    const Section& s = form[sec];
    if (s.peak >= 0) {
        // Bring out the first stroke of each four-bar call, including a
        // syncopated melody or bass that enters after the downbeat.
        if (bar % 4) return;
        bool struck[ChanCount]{};
        for (auto& n : o.notes) {
            int ch = n.ch / 2;
            if (ch != CLead && ch != CBass && ch != CKick && ch != CSnare) continue;
            if (struck[ch]) continue;
            struck[ch] = true;
            n.vel = std::min(1.f, n.vel * (1.05f + 0.07f * s.peak));
        }
        return;
    }
    // A restrained backbeat leaves room for the first chorus. Preserve
    // the placement of the kit's accents, especially in uneven metres.
    if (s.letter == 'a' || s.letter == 'p' || s.letter == 'c') {
        float rise = (float)bar / std::max(1, s.bars - 1);
        for (auto& n : o.notes) {
            const int ch = n.ch / 2;
            if (ch == CKick || ch == CSnare) n.vel *= lerp(0.90f, 0.98f, rise);
            if (ch == CHats || ch == CPerc) n.vel *= lerp(0.78f, 0.94f, rise);
        }
    }
    if (bar + 1 != s.bars || sec + 1 >= form.size() || form[sec + 1].peak < 0 ||
        !std::strchr("apcs", s.letter)) return;

    // Let the fill, the singer and held harmony carry the last upbeat.
    // Preserve anticipations where the next chord already starts here.
    const float cut = warp(beats - (s.letter == 'p' && metre == 4 ? 1.f : 0.5f));
    bool rest[ChanCount]{};
    for (auto [role, ch] : {std::pair{RBass, CBass}, {RComp, CComp}, {RComp2, CComp2}, {RArp, CArp}, {RStab, CStab}})
        rest[ch] = spec.src[role] >= 0 && styles()[spec.src[role]].antic == 0;
    if (s.letter == 'p') rest[CKick] = rest[CHats] = true;
    std::erase_if(o.notes, [&](const NoteOut& n) { return rest[n.ch / 2] && n.beat >= cut - 0.02f; });
    for (auto& n : o.notes) if (rest[n.ch / 2]) n.dur = std::min(n.dur, cut - n.beat);
}

} // namespace mg
