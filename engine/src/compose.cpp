// Form, harmony, tempo and the slow turning of one music into another. The parts themselves are in parts.cpp.
#include <utility>
#include "compose.h"
#include "singers.h"

namespace mg {

const ChordChange& ChordBar::at(float phase) const {
    for (size_t i = 1; i < changes.size(); ++i)
        if (phase < changes[i].phase) return changes[i - 1];
    return changes.back();
}

static float modeBrightness(Mode m) {
    switch (m) {
        case Lydian: return 0.80f; case Ionian: return 0.85f; case MajorPenta: return 0.85f; case Mixolydian: return 0.70f;
        case Dorian: return 0.48f; case Blues: return 0.45f; case MelodicMinor: return 0.35f; case Aeolian: return 0.28f; case MinorPenta: return 0.32f;
        case HarmonicMinor: return 0.18f; case PhrygianDominant: return 0.15f; case Phrygian: return 0.08f; default: return 0.5f;
    }
}

float Composer::warp(float b) const {
    // Swing moves the off-beats later; patterns are always written straight.
    // In 7/8 the final eighth has no partner. Restart the pairs at the barline,
    // even for the release of a note that lasts into the next bar.
    float offset = 0;
    if (generation >= PhraseGeneration && metre == 7 && spec.s8 > 0.01f) {
        offset = std::floor(b / beats) * beats;
        if (b - offset >= beats - 0.5f) return b;
        b -= offset;
    }
    float whole = std::floor(b), x = b - whole;
    if (spec.s8 > 0.01f) {
        float mid = 0.5f + spec.s8 / 6.f;
        x = x < 0.5f ? x * mid / 0.5f : mid + (x - 0.5f) * (1 - mid) / 0.5f;
    } else if (spec.s16 > 0.01f) {
        float half = x < 0.5f ? 0.f : 0.5f, y = (x - half) * 2, mid = 0.5f + spec.s16 / 6.f;
        y = y < 0.5f ? y * mid / 0.5f : mid + (y - 0.5f) * (1 - mid) / 0.5f;
        x = half + y * 0.5f;
    }
    return offset + whole + x;
}

void Composer::set(const Settings& s) {
    std::vector<float> w(styles().size(), 0.f);
    float sum = 0;
    for (auto& [i, x] : s.styles) if (i >= 0 && i < (int)w.size() && x > 0) { w[(size_t)i] += x; sum += x; }
    if (sum <= 0) { w[0] = 1; sum = 1; }
    for (float& x : w) x /= sum;
    welcome(s, w);
    to = w;
    chosen |= s.styles != want.styles;
    want = s;
    if (!started) { now = from = to; have = want; morphLeft = 0; return; }
    from = now;
    have = want;
    double barSec = beats * 60.0 / std::max(40.0, bpm);
    // Pieces saved before the quick change keep the length they were played with.
    morphTotal = s.morphBars > 0 ? s.morphBars : generation >= SceneGeneration ? (barSec < 1.6 ? 2 : 1) :
        (int)clampf((float)std::lround(11.0 / barSec / 2) * 2.f, 4, 12);
    morphLeft = morphTotal;
}

void Composer::replay(uint64_t seed, int inKey, int mode, double tempo, int version) {
    forced = seed;
    forcedKey = inKey;
    forcedMode = mode == FirstPiece || mode == SkippedIntro ? mode : FullIntro;
    forcedBpm = tempo;
    forcedGeneration = version >= ClassicGeneration && version <= CurrentGeneration ? version : CurrentGeneration;
    wantSkip = true;
}

// Keep the original editing rules and RNG draws for recordings from 1.0–1.6.
void Composer::legacyForm(const Style& fs, Rng& r) {
    std::map<char, int> seen;
    for (auto [c, n] : fs.form) {
        if (metre != 4 && n == 12) n = 8;
        form.push_back({c, n, 0.5f, seen[c]++});
    }
    auto minutes = [&] { float b = 0; for (auto& s : form) b += (float)s.bars; return b * beats / spec.bpm; };
    if (spec.bpm > 0 && form.size() > 5 && r.chance(0.3f * spec.variety * 2)) {   // a small surprise in the plan
        size_t i = 2 + (size_t)r.i((int)form.size() - 4);
        if (std::strchr("abc", form[i].letter) && std::strchr("abc", form[i + 1].letter)) std::swap(form[i], form[i + 1]);
    }
    for (int guard = 0; minutes() > 5.2f && form.size() > 5 && guard < 12; guard++) {
        size_t at = form.size() / 2 + (size_t)r.i((int)form.size() / 2 - 1);
        if (form[at].letter == 'u' || form[at].letter == 'd' || form[at].letter == 'p') { for (auto& s : form) if (s.bars >= 16) { s.bars /= 2; break; } }
        else form.erase(form.begin() + (long)at);
    }
    if (minutes() < 2.0f) { auto copy = form; size_t from2 = 1; form.insert(form.end() - 1, copy.begin() + (long)from2, copy.end() - 1); }
    while (minutes() > 6.f) { bool any = false; for (auto& s : form) if (s.bars >= 16) { s.bars /= 2; any = true; } if (!any) break; }
}

void Composer::newPiece() {
    bool first = !started, again = forced != 0;
    const int nextGeneration = again ? forcedGeneration : newest;
    // Reopen the two piano channels when switching between the old and
    // new room settings, even if the sample itself hasn't changed.
    if ((generation >= StyleGeneration) != (nextGeneration >= StyleGeneration))
        for (auto& slot : slots) if (slot.bank == "piano") slot.on = false;
    generation = nextGeneration;
    startMode = again ? forcedMode : (wantSkip ? SkippedIntro : (first ? FirstPiece : FullIntro));
    wantSkip = false;
    pieceNo++;
    pieceSeed = forced ? forced : seedOf(pieceNo);             // a listening begins somewhere else in the repertoire every time
    started = true;
    dealt = (int)(pieceSeed & kDeals) - pieceNo;
    chosen = false;
    int wantKey = again ? forcedKey : -1;
    forced = 0;
    now = to;
    morphLeft = 0;
    have = want;
    castPiece();
    mats.clear();
    Rng r(combine(pieceSeed, 3));
    Spec old = spec;
    spec = resolve(have, now, lineUp(now), generation);
    if (first || old.bpm <= 0) old = spec;
    auto& st = book();
    const Style& fs = st[(size_t)(spec.src[RForm] >= 0 ? spec.src[RForm] : spec.lead)];

    if (have.metre > 0) metre = have.metre;
    else {
        float sum = 0, x;
        for (auto& [m, w] : fs.metres) sum += w;
        x = r.f() * sum;
        metre = 4;
        for (auto& [m, w] : fs.metres) { x -= w; if (x <= 0) { metre = m; break; } }
        if (spec.traits[Dance] > 0.6f && metre == 7) metre = 4;
        // A written groove has to fit the form. Keep a shared waltz or
        // compound metre, otherwise use the common four-beat bar.
        if (spec.blend && metre != 4) for (size_t i = 0; i < now.size(); ++i) {
            if (now[i] > 0 && std::none_of(st[i].metres.begin(), st[i].metres.end(),
                [&](auto x) { return x.first == metre; })) metre = 4;
        }
    }
    metre = sharedMetre(metre);
    if (generation >= SongGeneration && metre != 4 && have.metre <= 0) {      // every song with words is in four
        const float tempo = spec.bpm;
        const int drawn = std::exchange(metre, 4);
        castSingers();
        if (together() ? vocal[0].singer < 0 && vocal[1].singer < 0 : !tuneful()) spec.bpm = tempo, metre = drawn, castSingers();
    } else castSingers();
    std::erase_if(sungLately, [&](auto& x) { return x.second < pieceNo - 3; });
    for (auto& v : vocal) if (v.singer >= 0 && singers()[(size_t)v.singer].sings()) sungLately.push_back({v.singer, pieceNo});
    beats = metre == 6 || metre == 3 ? 3.f : (metre == 7 ? 3.5f : (float)metre);

    if (have.key >= 0) key = have.key;
    else if (startMode == FirstPiece) {
        // The first automatic key consumes a draw from the form's RNG, even when the key was saved.
        key = r.i(12);
        if (wantKey >= 0) key = mod(wantKey, 12);
    }
    else if (wantKey >= 0) key = mod(wantKey, 12);
    else if (prevKey < 0) key = Rng(r).i(12);                  // skipped before play: keep the skipped form's RNG position
    else {
        static const int step[] = {0, 5, 7, 2, 10, 3, 9, 1, 8};
        static const float w[] = {0.5f, 2, 2, 1.2f, 1.2f, 1, 1, 0.5f, 0.6f};
        Lottery l(combine(pieceSeed, 4));
        for (int i = 0; i < 9; i++) l.add((uint64_t)i, w[i]);
        key = mod(prevKey + step[l.winner], 12);
    }
    // A tune is sung where it was recorded, or a step or two away.
    if (const Singer* s = tuneful()) key = mod(s->key + (int)vocal[0].shift, 12);
    prevKey = key;

    form.clear();
    if (generation >= FormGeneration) {
        const auto draw = [&](uint64_t seed) { return fs.arrange(seed, spec.variety, spec.bpm / beats); };
        for (auto [letter, count] : draw(generation >= LineUpGeneration ? another(hashStr("form"), draw) : pieceSeed))
            form.push_back({letter, count, 0.5f, 0});
    } else legacyForm(fs, r);
    if (startMode != FullIntro && form[0].letter == 'i') {
        if (startMode == SkippedIntro && form.size() > 1) form.erase(form.begin());
        else form[0].bars = std::min(form[0].bars, 4.f * beats * 60.f / spec.bpm > 9.f ? 2 : 4);
    }
    // A piece takes its key from a song that a guest will sing in it, whichever of the two is in minor.
    if (const Singer* s = songster()) {
        const bool minor = isMinor(material(form[0].letter).mode);
        key = prevKey = mod(s->key + (int)vocal[1].shift + (minor == s->minor ? 0 : minor ? -3 : 3), 12);
        mats.clear();
    }
    pieceBars = 0;
    std::map<char, int> total;
    for (auto& s : form) total[s.letter]++;
    if (generation >= FormGeneration && total['a'] && total['b'] > 1) {
        auto& first = form[form.front().letter == 'i' ? 1 : 0];
        first.openingHook = first.letter == 'b' && first.bars == 8;
    }
    // A drop can follow a chorus or lead back into one. Both advance the
    // same arc, even when two of them are written back to back.
    int peakCount = (int)std::count_if(form.begin(), form.end(), [](const Section& s) {
        return !s.openingHook && (s.letter == 'b' || s.letter == 'd');
    });
    int peak = 0;
    std::map<char, int> seen;
    for (auto& s : form) {
        // Shortening, copying or reordering a form can change which chorus is the last one.
        if (generation >= PhraseGeneration) s.turn = seen[s.letter]++;
        pieceBars += s.bars;
        if (generation >= DynamicsGeneration) {
            if (!s.openingHook && (s.letter == 'b' || s.letter == 'd'))
                s.peak = peakCount > 1 ? (float)peak++ / (peakCount - 1) : 1.f;
            s.energy = r.range(-0.02f, 0.02f);  // small deviations around the written dynamics
            continue;
        }
        float e = 0.55f;
        switch (s.letter) {
            case 'i': e = 0.36f; break; case 'a': e = 0.56f; break; case 'p': e = 0.66f; break; case 'b': e = 0.82f; break; case 'c': e = 0.52f; break;
            case 's': e = 0.76f; break; case 'k': e = 0.28f; break; case 'u': e = 0.62f; break; case 'd': e = 0.98f; break; case 'o': e = 0.40f; break; case 'e': e = 0.5f; break;
        }
        e += 0.07f * (float)std::min(2, s.turn);
        if (s.openingHook) e = 0.68f;
        if (s.letter == 'b' && s.turn == total['b'] - 1 && s.turn > 0) e += 0.08f;
        s.energy = clampf(e + r.range(-0.05f, 0.05f), 0.1f, 1.05f);
    }

    // Who comes in first and who leaves last.
    for (int k = 0; k < RoleCount; k++) introAt[k] = 0.5f, outroAt[k] = 0.75f;
    bool dance = spec.traits[Dance] > 0.62f;
    int plan = dance && r.chance(0.6f) ? 0 : 1 + r.i(3);
    auto in = [&](std::initializer_list<std::pair<int, float>> v) { for (auto [k, x] : v) introAt[k] = x; };
    if (plan == 0) in({{RKick, 0}, {RHats, 0}, {RPerc, 0.25f}, {RSnare, 0.25f}, {RBass, 0.5f}, {RComp, 0.5f}, {RPad, 0.25f}, {RArp, 0.5f}, {RComp2, 0.75f}});
    if (plan == 1) in({{RPad, 0}, {RComp, 0}, {RArp, 0.25f}, {RHats, 0.5f}, {RKick, 0.5f}, {RSnare, 0.75f}, {RBass, 0.5f}, {RPerc, 0.5f}, {RComp2, 0.5f}});
    if (plan == 2) in({{RArp, 0}, {RComp, 0}, {RPad, 0.5f}, {RHats, 0.25f}, {RKick, 0.5f}, {RSnare, 0.5f}, {RBass, 0.5f}, {RPerc, 0.25f}, {RComp2, 0.5f}});
    if (plan == 3) in({{RBass, 0}, {RHats, 0}, {RKick, 0.25f}, {RSnare, 0.5f}, {RComp, 0.5f}, {RPerc, 0}, {RPad, 0.75f}, {RArp, 0.75f}, {RComp2, 0.75f}});
    if (form[0].letter == 'i' && form[0].bars <= 4) {              // a short intro shows the chords at once
        introAt[RComp] = introAt[RPad] = introAt[RArp] = 0;
        introAt[RHats] = std::min(introAt[RHats], 0.5f);
        introAt[RKick] = std::min(introAt[RKick], 0.5f);
        introAt[RBass] = r.chance(0.5f) ? 0.5f : 0.f;
    }
    if (together()) introAt[RComp] = introAt[RComp2] = introAt[RPad] = introAt[RArp] = 0;      // everybody shows who he is at once
    introAt[RTex] = 0;
    introAt[RLead] = r.chance(0.25f) ? 0.5f : 2.f;
    introAt[RStab] = 2.f;
    if (spec.src[RComp] < 0) introAt[RPad] = 0;
    auto out = [&](std::initializer_list<std::pair<int, float>> v) { for (auto [k, x] : v) outroAt[k] = x; };
    out({{RLead, 0.25f}, {RStab, 0}, {RComp2, 0.25f}, {RArp, 0.75f}, {RComp, dance ? 0.75f : 2.f}, {RPad, 2.f}, {RBass, 0.75f}, {RSnare, 0.5f}, {RHats, dance ? 2.f : 0.6f}, {RKick, dance ? 2.f : 0.5f}, {RPerc, 0.75f}, {RTex, 2.f}});

    mood_[0] = spec.traits[Valence];
    mood_[1] = spec.traits[Energy];
    title = makeTitle(pieceSeed, mood_[0], mood_[1]);
    sec = 0;
    bar = pieceBar = 0;
    sounding = 0;
    heldBars = 0;                                                // nothing of the piece before decides how this one is played
    held = Chord{};
    lastBass = 36;
    lastCounter = 62;
    for (auto& v : lastVoicing) v.clear();
    if (again && forcedBpm > 0 && std::isfinite(forcedBpm)) bpm = forcedBpm;
    else if (first || again) bpm = spec.bpm; // v1 favourites had no saved start tempo. Match a fresh export.
    else {
        double ratio = spec.bpm / bpm;
        // After a real ending, or too far to glide. A listener who has just
        // picked a genre wants to hear its own tempo at once.
        if (ringing || ratio > 1.3 || ratio < 0.77 || (generation >= SceneGeneration && startMode == SkippedIntro)) bpm = spec.bpm;
    }
    startBpm = bpm;
    motif.clear();
    if (generation >= MotifGeneration && spec.src[RLead] >= 0) makeMotif();
    ringing = false;
    if (cast.guest < 0 || together()) planWords();             // with a guest who takes turns the board comes first
}

Composer::Material& Composer::material(char letter) {
    char k = letter == 'd' || letter == 'k' || letter == 'u' ? 'b' : (letter == 'i' || letter == 'o' ? 'a' : letter);
    bool hasB = false, hasA = false;
    for (auto& s : form) { hasB |= s.letter == 'b' || s.letter == 'd'; hasA |= s.letter == 'a'; }
    if (k == 'a' && !hasA) k = 'b';
    if (k == 'b' && !hasB) k = 'a';
    if (letter == 's') k = 's';
    if (generation >= StyleGeneration && letter == 'o' && spec.src[RHarm] >= 0) {
        // A fading dance loop can stay open. Give a sung outro its own
        // cadence without rewriting the verse used earlier in the piece.
        const auto& song = book()[spec.src[RHarm]];
        if (song.kind == LeadKind::Hook && (song.family == "pop" || song.family == "rock")) k = 'o';
    }
    Material& m = mats[k];
    m.letter = k;
    if (m.chords.empty()) planHarmony(m, k);
    return m;
}

void Composer::planHarmony(Material& m, char letter) {
    auto& st = book();
    int hs = spec.src[RHarm] >= 0 ? spec.src[RHarm] : spec.lead;
    m.harmSrc = hs;
    m.lockedHarmony = spec.locked[BandHarmony];
    if (singHarmony(m, letter)) return;
    const Style& s = st[(size_t)hs];
    const bool idiomatic = generation >= StyleGeneration;
    const bool ownHarmony = spec.produced && !spec.blend && !m.lockedHarmony && have.mode < 0;
    // The high open tonic is a guitar colour over bII. In a shared
    // four-beat chart the other chord player or pad would sustain it
    // under the returning root. Give them bII, keeping the approach
    // from iv7 and bIII7. Keep the open string in the guitar's own
    // accompaniment and in the compound metre.
    const bool sharedFlamenco = spec.produced && spec.blend && !m.lockedHarmony &&
        have.mode < 0 && metre == 4 && s.id == "flamenco" &&
        ((spec.src[RComp] >= 0 && spec.src[RComp] != hs) ||
         (spec.src[RPad] >= 0 && spec.src[RPad] != hs));
    const bool chamber = ownHarmony && (s.id == "classical" || s.id == "baroque");
    const bool fifths = ownHarmony && s.family == "rock";
    const bool jazz = s.family == "jazz" || s.id == "neosoul" || s.id == "lofi";
    const bool loop = s.family == "electronic" || s.kind == LeadKind::Riff || s.kind == LeadKind::Drift;
    Rng r(combine(combine(pieceSeed, (uint64_t)letter), 21));
    if (letter == 's') {                                         // solos go over the changes of the theme
        char theme = mats.count('b') || std::any_of(form.begin(), form.end(), [](auto& f) { return f.letter == 'b'; }) ? 'b' : 'a';
        Material& base = material(theme);
        if (((idiomatic || m.lockedHarmony || base.lockedHarmony) && base.harmSrc != hs) ||
            (idiomatic && have.mode >= 0 && base.mode != have.mode)) {
            // Write the solo over the new harmony without changing the cached theme out of turn.
            planHarmony(m, theme);
            return;
        }
        m.chords = base.chords;
        m.mode = base.mode;
        m.key = base.key;
        return;
    }
    std::vector<std::pair<const Progression*, float>> c;
    float val = spec.traits[Valence], best = 0;
    const Material* base = nullptr;                              // the part that set the key of the piece
    for (auto& [k, o] : mats) if (k != letter && !o.chords.empty() && o.key == key) { base = &o; break; }
    auto add = [&](const Progression& p, float w) {
        if (have.mode >= 0) { if (p.mode != have.mode) w *= 0.0001f; }
        else { float d = (modeBrightness(p.mode) - val) / (have.mood >= 0 || have.traits[Valence] >= 0 ? 0.22f : 0.45f); w *= std::exp(-d * d) + 0.01f; }
        for (auto& [k, o] : mats) if (k != letter && !o.chords.empty() && o.mode == p.mode && o.chords.size() % p.bars.size() == 0 && o.chords[0][0].second == transpose(p.bars[0][0], key)) w *= 0.3f;
        if (base && !p.section && isMinor(p.mode) != isMinor(base->mode)) w *= 0.3f;
        if (idiomatic && base && base->harmSrc == hs && have.mode < 0) {
            // A new section can change chords without changing the collection
            // of notes. Allow the relative key, especially in the bridge.
            int root = key;
            if (have.key < 0 && isMinor(p.mode) != isMinor(base->mode))
                root += isMinor(p.mode) ? -3 : 3;
            const auto home = scaleMask(key, parentMode(base->mode));
            const auto here = scaleMask(root, parentMode(p.mode));
            if (home != here) w *= letter == 'c' ? 0.45f : 0.09f;
            if (loop && letter != 'c' && p.mode != base->mode) w *= 0.25f;
        }
        c.push_back({&p, w});
        best = std::max(best, w);
    };
    for (auto& p : s.progs) {
        float w = 1;
        if (p.section) w = p.section == letter ? 3.f : (letter == 'p' && p.section == 'b' ? 0.5f : 0.05f);
        else if (letter == 'c') w = 0.6f;
        if (spec.scenes && !spec.blend) w *= s.worthOf(modeName(p.mode));
        add(p, w);
    }
    if (have.mode >= 0 || (!spec.produced && best < 0.25f)) for (auto& p : commonProgressions()) add(p, 0.35f);
    auto draw = [&](uint64_t seed) {
        Lottery lot(seed);
        for (size_t i = 0; i < c.size(); ++i) lot.add(hashStr(modeName(c[i].first->mode)) + (i + 1) * 977, c[i].second);
        return c[(size_t)std::max(0, lot.winner)].first;
    };
    const Progression& p = *draw(generation >= LineUpGeneration ? another(combine(hashStr(s.id), (uint64_t)letter), draw) : combine(combine(pieceSeed, (uint64_t)letter), 22));
    m.mode = p.mode;
    if (have.mode >= 0) m.mode = (Mode)have.mode;
    // Switch to the relative key between sections, but keep the tonic
    // for the ending even if the player just requested a different mode.
    const bool cadence = (generation >= EnsembleGeneration && letter == 'e') || (idiomatic && letter == 'o');
    m.key = key;
    if (base && !cadence && (!p.section || generation >= EnsembleGeneration) && have.key < 0 && isMinor(m.mode) != isMinor(base->mode))
        m.key = mod(key + (isMinor(m.mode) ? -3 : 3), 12);
    int key = m.key;
    uint16_t km = scaleMask(key, parentMode(m.mode));
    float ha = spec.traits[Harmony];
    // The style book already spells out its colour chords. Adding a seventh
    // to every power chord, ostinato or folk triad obscures the progression.
    const float colour = !idiomatic || have.traits[Harmony] >= 0 ? ha :
                         jazz ? ha * 0.8f : (loop || s.family == "rock" ? 0.f : ha * 0.55f);
    int slow = 1;
    if (s.family == "electronic" && spec.bpm >= 137 && p.bars.size() <= 4 && r.chance(0.75f)) slow = 2;
    int L = (int)p.bars.size(), cycles = L * slow <= 4 ? 2 : 1;
    std::vector<BarChords> out;
    Rng er(combine(combine(pieceSeed, (uint64_t)letter), 23));
    for (int cy = 0; cy < cycles; cy++) for (int b = 0; b < L; b++) for (int q = 0; q < slow; q++) {
        BarChords bc;
        auto& src = p.bars[(size_t)b];
        Rng cr(er.s + (uint64_t)b * 31);                          // the same chord keeps its colour in every round
        for (size_t i = 0; i < src.size(); i++) {
            Chord ch = transpose(src[i], key);
            // A written power chord leaves the third open. In a solo rock
            // arrangement the singer may supply it, the distorted rhythm
            // section should not commit the riff to major or minor.
            if (ch.third < 0 && !fifths) { ch.third = km >> mod(ch.root + 4, 12) & 1 ? 4 : 3; }
            enrich(ch, colour, cr, km);
            if (sharedFlamenco && ch.root == mod(key + 1, 12) && ch.seventh == 11)
                ch.seventh = -1;
            if (ha < 0.3f) ch.ninth = ch.eleventh = ch.thirteenth = -1;
            if (ha < 0.15f && s.traits[Harmony] < 0.5f && !ch.dominant() && ch.fifth != 6) ch.seventh = -1;
            float at = src.size() == 1 ? 0.f : (beats == 4 ? 2.f * (float)i : (metre == 6 ? 1.5f * (float)i : (i ? std::ceil(beats / 2) : 0.f)));
            bc.push_back({at, ch});
        }
        out.push_back(bc);
    }
    // Small changes on the way back to the beginning, more of them in richer harmony.
    // A modal riff should turn around on its own bass pattern. Reserve
    // secondary dominants for a real resolution or a requested surprise.
    const bool turnaround = !idiomatic || spec.surprise > 0.5f || (!loop && letter != 'p' &&
        (jazz || (out.front().front().second.root == key && (m.mode == Ionian || m.mode == HarmonicMinor))));
    if (cycles == 2 && turnaround && r.chance(0.25f + 0.6f * std::max(ha, spec.surprise) * 0.8f)) {
        BarChords& last = out.back();
        Chord home = out.front()[0].second, v = parseRoman(isMinor(m.mode) ? "V7" : (r.chance(0.5f) ? "V7" : "V7sus4"));
        v = transpose(v, home.root);
        if (ha < 0.15f) v.seventh = -1;
        if (ha > 0.7f && (!idiomatic || jazz || spec.surprise > 0.5f) && r.chance(0.4f)) { v = transpose(parseRoman("bII7"), home.root); v.ninth = 14; }
        if (m.mode != Phrygian && m.mode != PhrygianDominant && m.mode != Lydian) {
            float at = generation >= PhraseGeneration && metre == 6 ? 1.5f : std::ceil(beats / 2);
            if (!(last.back().second.root == v.root)) { if (last.size() > 1) last.back().second = v; else last.push_back({at, v}); }
        }
    }
    if (cycles == 2 && spec.surprise > 0.3f && r.chance(spec.surprise * 0.5f)) {      // one borrowed chord
        BarChords& x = out[out.size() / 2 + 1];
        Chord b = transpose(parseRoman(isMinor(m.mode) ? (r.chance(0.5f) ? "IV" : "bVImaj7") : (r.chance(0.5f) ? "iv" : "bVII")), key);
        if (ha < 0.2f) b.seventh = -1;
        x = {{0.f, b}};
    }
    // Keep the cadence audible under both hands. The first four bars
    // of a period end on V. The answer accelerates the harmonic rhythm,
    // holding the dominant bass under the cadential six-four and V7.
    // A sequence in the baroque part needs its intermediate links,
    // so only its final two bars are redirected.
    if (chamber && (letter == 'a' || letter == 'b') && out.size() == 8) {
        const bool minor = isMinor(m.mode);
        const auto degree = [key](const char* name){ return transpose(parseRoman(name), key); };
        auto home = degree(minor ? "i" : "I");
        if (s.id == "classical") {
            Chord subdominant = degree(minor ? "iv" : "IV");
            Chord firstInversion = degree(minor ? "iio/4" : "ii/4");
            bool alternate = r.chance(.5f);
            out[2] = {{0, alternate ? subdominant : firstInversion}};
            out[3] = {{0, degree("V")}};
            out[4] = {{0, home}};
            out[5] = {{0, alternate ? firstInversion : subdominant}};
            float split = metre == 6 ? 1.5f : std::ceil(beats/2);
            out[6] = {{0, degree(minor ? "i/5" : "I/5")}, {split, degree("V7")}};
        } else {
            out[6] = {{0, degree("V7")}};
        }
        out[7] = {{0, home}};
    }
    if (ownHarmony && s.id == "flamenco" && metre == 6 && !cadence && out.size() >= 4) {
        // Count ten of the last twelve is a resolution, leaving eleven
        // open. Spell it in the shared chart so the falseta lands there too.
        out.back() = {{0,transpose(parseRoman("bII"), key)}, {2,transpose(parseRoman("I"), key)}};
    }
    if (letter == 'p') {
        if (idiomatic) {
            // Even the short, four-bar pre-chorus reaches the turnaround.
            for (const auto& section : form) if (section.letter == 'p' && section.bars < (int)out.size())
                out.resize(section.bars);
        }
        Chord v = transpose(parseRoman(isMinor(m.mode) ? (m.mode == Aeolian || m.mode == Dorian ? "bVII" : "V") : "V"), key);
        if (ha > 0.4f && (!idiomatic || v.root == mod(key + 7, 12))) v.seventh = 10;
        if (idiomatic && out.size() >= 4 && (m.mode == Ionian || m.mode == Aeolian || m.mode == HarmonicMinor)) {
            // Give the pre-chorus its own predominant -> dominant motion.
            auto iv = transpose(parseRoman(isMinor(m.mode) ? "iv" : (jazz ? "ii7" : "IV")), key);
            out[out.size() - 2] = {{0.f, iv}};
        }
        out.back() = {{0.f, v}};
    }
    if (cadence) {
        // All players hold the penultimate attack for two bars. Write that
        // cadence into the chart too, in the home key established by the theme.
        if (base && base->harmSrc == hs && (have.mode < 0 || have.mode == base->mode)) {
            m.mode = base->mode;
            m.key = base->key;
            out = base->chords;
        }
        const int length = form.back().bars, cycle = (int)out.size();
        out.resize(length);
        for (int i = cycle; i < length - 3; ++i) out[i] = out[i % cycle];
        bool blues = m.mode == Blues;
        const char* approach = m.mode == Phrygian || m.mode == PhrygianDominant ? "bII" :
                               m.mode == Mixolydian || m.mode == Dorian ? "bVII" : ha > 0.3f ? "V7" : "V";
        const char* home = blues ? "I7" : isMinor(m.mode) ? "i" : "I";
        // A two-bar ending is the final chord alone, approached from the section before it.
        if (length > 2) out[length - 3] = {{0, transpose(parseRoman(approach), m.key)}};
        for (int i = std::max(0, length - 2); i < length; ++i) out[i] = {{0, transpose(parseRoman(home), m.key)}};
    }
    m.chords = out;
}

const Composer::BarChords& Composer::chordsAt(int b) {
    return under(material(form[sec].letter), b);
}
Composer::BarChords Composer::chordsAfter() {
    if (bar + 1 < form[sec].bars) return chordsAt(bar + 1);
    if (sec + 1 < form.size()) {
        const Material& next = material(form[sec + 1].letter);
        return pieceBar + 1 < (int)chart.size() && !chart[(size_t)pieceBar + 1].empty() ? chart[(size_t)pieceBar + 1] : next.chords[0];
    }
    return chordsAt(bar);
}
Chord Composer::chordAt(const BarChords& b, float beat) const {
    Chord c = b[0].second;
    for (auto& [at, x] : b) if (beat >= at - 0.01f) c = x;
    return c;
}

BarOut Composer::next() {
    if (!started && now.empty()) set(want);
    if (!started || wantSkip || sec >= form.size()) newPiece();
    if (regrouped || (reshared && generation >= AccordGeneration)) recast();
    const bool one = together();
    if (one) prepareBand();
    else if (cast.guest >= 0) prepareGuest();
    BarOut o = play();
    if (one) unite(o); else join(o);
    if (generation >= BandGeneration) rebalance(o);
    turnPage();
    return o;
}

void Composer::turnPage() {
    bar++;
    pieceBar++;
    if (bar >= form[sec].bars) { ringing = form[sec].letter == 'e'; sec++; bar = 0; }
}

// One bar of the band. With several genres since GuestGeneration that is the one which leads, playing as if it were alone.
BarOut Composer::play() {
    BarOut o;
    // Move the mixture a step nearer to what was asked for.
    bool arrive = false;
    if (morphLeft > 0) {
        float t = 1.f - (float)(morphLeft - 1) / (float)morphTotal;
        t = t * t * (3 - 2 * t);
        for (size_t i = 0; i < now.size(); i++) now[i] = lerp(from[i], to[i], t);
        morphLeft--;
        arrive = morphLeft == 0;
        if (arrive) now = to;
    }
    bool changedHarmony = false;
    {
        Spec t = resolve(have, now, lineUp(now), generation);
        auto slew = [](float& v, float x, float d) { v += clampf(x - v, -d, d); };
        for (int i = 0; i < TraitCount; i++) slew(spec.traits[i], t.traits[i], 0.16f);
        for (int i = 0; i < MixCount; i++) slew(spec.mix[i], t.mix[i], i == MDec ? 0.8f : 0.16f);
        slew(spec.s8, t.s8, 0.25f); slew(spec.s16, t.s16, 0.2f); slew(spec.hum, t.hum, 0.1f); slew(spec.lay, t.lay, 5);
        spec.crash = t.crash; spec.rise = t.rise; spec.vinyl = t.vinyl; spec.air = t.air; spec.variety = t.variety; spec.surprise = t.surprise; spec.lead = t.lead; spec.bright = t.bright;
        const int writing = melodyStyle();
        spec.blend = t.blend;
        spec.pianoShare = t.pianoShare;
        spec.pianoPop = t.pianoPop;
        spec.colour = t.colour;
        spec.colourWeight = t.colourWeight;
        if (generation >= StyleGeneration) {
            spec.rhythmLevel = t.rhythmLevel;
            std::copy_n(t.share, RoleCount, spec.share);
            if (arrive || bar % 2 == 0) spec.tune = t.tune;
        }
        spec.bpm = t.bpm;
        if (morphLeft > 0) spec.bpm = resolve(have, to, lineUp(to), generation).bpm;
        spec.bpm = paced(spec.bpm);
        if (clock.on) {                                        // a guest keeps the time of its host
            spec.s8 = clock.s8, spec.s16 = clock.s16, spec.hum = clock.hum, spec.lay = clock.lay;
            spec.bpm = bpm = clock.bpm;
        } else if (timing.on) spec.s8 = timing.s8, spec.s16 = timing.s16, spec.hum = timing.hum, spec.lay = timing.lay;     // or that of a drummer from another genre
        // Parts change hands one or two at a time, light ones first.
        static const int order[] = {RTex, RPad, RHats, RPerc, RStab, RComp2, RArp, RSnare, RBass, RKick, RComp, RHarm, RLead, RForm};
        int quota = morphTotal <= 2 ? 6 : 2;
        for (int r : order) {
            BandPart part = roleBand[r];
            bool grouped = part != BandCount && (t.locked[part] || spec.locked[part] ||
                (generation >= MixGeneration && (part == BandDrums || part == BandBacking || part == BandLead)));
            if (spec.src[r] == t.src[r] && spec.stretch[r] == t.stretch[r] &&
                (!grouped || t.locked[part] == spec.locked[part])) continue;
            bool phrase = bar % 4 == 0, half = bar % 2 == 0;
            if (r == RHarm && !phrase && !arrive) continue;
            if ((r == RKick || r == RBass || (grouped && part == BandDrums)) && !half && !arrive) continue;
            if (quota-- <= 0 && !arrive) break;
            if (grouped) {
                // Change a pinned kit or accompaniment together, even with a one-part quota.
                if (part == BandBacking && spec.src[RPad] != t.src[RPad]) heldBars = 0;
                if (part == BandLead && spec.src[RLead] != t.src[RLead]) {
                    for (auto& [letter, m] : mats) m.themed = false;
                }
                if (part == BandHarmony) changedHarmony = true;
                spec.locked[part] = t.locked[part];
                for (int k = 0; k < RoleCount; k++) if (roleBand[k] == part) {
                    spec.src[k] = t.src[k];
                    spec.stretch[k] = t.stretch[k];
                }
            } else {
                spec.src[r] = t.src[r];
                spec.stretch[r] = t.stretch[r];
            }
        }
        if (generation >= MixGeneration && writing != melodyStyle()) {
            for (auto& [letter, m] : mats) m.themed = false;
            motif.clear();
            if (spec.src[RLead] >= 0) makeMotif();
        }
    }
    if (have.key >= 0 && have.key != key && bar % 4 == 0) {
        int d = have.key - key;
        key = prevKey = have.key;
        for (auto& [k, m] : mats) {
            m.key = mod(m.key + d, 12);
            for (auto& b : m.chords) for (auto& [at, c] : b) c = transpose(c, d);
            int up = d > 6 ? d - 12 : (d < -6 ? d + 12 : d);
            if (generation == ClassicGeneration) for (auto& n : m.theme) n.pitch += up;
            m.phraseStart = -1;
        }
    }

    Section& S = form[sec];
    char L = S.letter;
    Material& M = material(L);
    tonic = M.key;
    int hs = spec.src[RHarm] >= 0 ? spec.src[RHarm] : spec.lead;
    if ((M.harmSrc != hs || (have.mode >= 0 && M.mode != have.mode)) &&
        ((bar % 4 == 0 && L != 's') || changedHarmony || ((spec.locked[BandHarmony] || M.lockedHarmony) && M.harmSrc != hs))) {
        char letter = L == 'd' || L == 'k' || L == 'u' ? 'b' : (L == 'i' || L == 'o' ? 'a' : L);
        planHarmony(M, generation >= PhraseGeneration ? M.letter : letter);
        tonic = M.key;
        M.phraseStart = -1;
        if (M.themed && generation == ClassicGeneration) {
            for (auto& n : M.theme) {
                int bi = (int)(n.pos / beats);
                auto& bc = M.chords[(size_t)bi % M.chords.size()];
                Chord c = chordAt(bc, n.pos - (float)bi * beats);
                n.pitch = nearestInMask(n.pitch, n.strong ? c.mask() : chordScale(keyMask(M.mode), c));
            }
        }
    }

    // Let the conductor ease out of a cadence as the rhythm section
    // enters. A change of genre and the end of rubato share one glide.
    auto phraseTempo = [&](double tempo) {
        int rs = spec.src[RForm] >= 0 ? spec.src[RForm] : spec.lead;
        double rubato = book()[rs].rubato;
        if (rubato > 0 && (generation < StyleGeneration || (spec.src[RKick] < 0 && have.bpm <= 0))) {
            double amount = generation >= GenreGeneration ? rubato : 1.0;
            tempo *= 1.0 + amount * 0.035 * std::sin((double)pieceBar * 0.9 + (double)(pieceSeed % 7))
                         - (bar % 8 == 7 ? amount * 0.05 : 0.0);
        }
        if (L == 'e' && spec.traits[Dance] < 0.7f)
            tempo *= bar == S.bars - 3 ? 0.95 : (bar >= S.bars - 2 ? 0.88 : 1.0);
        return tempo;
    };
    // Older recordings added the phrase timing after the tempo glide.
    if (generation >= StyleGeneration) {
        double goal = generation >= GenreGeneration ? phraseTempo(spec.bpm) : spec.bpm;
        double d = std::log(goal / bpm);
        double step = std::clamp(std::fabs(d) / std::max(1, morphLeft + 1), 0.03, 0.085);
        if (generation >= SongGeneration && tuneful() && turnIn(pieceBar)) step = std::fabs(d);      // nobody can sing in a tempo that is still on its way
        bpm *= std::exp(std::clamp(d, -step, step));
    } else {
        double goal = spec.bpm, k = 1;
        for (double q : {0.5, 2.0}) if (std::fabs(std::log(goal * q / bpm)) < std::fabs(std::log(goal * k / bpm))) k = q;
        double d = std::log(goal * k / bpm), most = morphLeft > 0 ? std::max(0.03, std::fabs(d) / std::max(1, morphLeft)) : 0.03;
        bpm *= std::exp(std::clamp(d, -most, most));
        if (k != 1 && std::fabs(d) < 0.015 && (bar % 4 == 0 || arrive)) bpm = goal;
    }
    o.bpm = generation >= GenreGeneration ? bpm : phraseTempo(bpm);
    o.beats = beats;

    // How strong this bar is and who plays in it.
    o.mix.clarity = generation >= StyleGeneration;
    for (int k = 0; k < MixCount; k++) o.mix.v[k] = spec.mix[k];
    float frac = (float)bar / (float)S.bars;
    intensity = dynamics(o.mix);
    float dens = spec.traits[Density];
    static const float need[RoleCount] = {0.10f, 0.16f, 0.12f, 0.46f, 0.10f, 0.0f, 0.60f, 0.38f, 0.52f, 0.0f, 0.62f, 0, 0, 0};
    for (int k = 0; k < RoleCount; k++) {
        bool has = spec.src[k] >= 0;
        if (!has) { layer[k] = 0; continue; }
        Rng jr(combine(combine(pieceSeed, (uint64_t)k * 17 + 3), (uint64_t)L));
        float jit = jr.range(-0.12f, 0.12f), sig = book()[(size_t)spec.src[k]].sig[k];
        bool on;
        switch (L) {
            case 'i': on = frac >= introAt[k]; break;
            case 'o': on = frac < outroAt[k]; break;
            case 'k': on = k == RPad || k == RArp || k == RTex || k == RLead || (k == RComp && jit > -0.06f) || (k == RPerc && dens > 0.6f && jit > 0) || (k == RHats && frac >= 0.5f && spec.traits[Dance] > 0.5f && jit > 0); break;
            case 'u': on = k == RPad || k == RArp || k == RComp || k == RTex || k == RSnare || (k == RHats && frac >= 0.5f) || (k == RKick && frac >= 0.25f && jit > 0.02f); break;
            case 'e': on = k != RStab && k != RPerc; break;
            default: on = intensity * 0.55f + dens * 0.55f + jit + 0.34f * (sig - 0.5f) + (frac >= 0.5f ? 0.05f : 0.f) + 0.04f * (float)std::min(S.turn, 2) > need[k]; break;
        }
        if (L == 'e' && k == RHats && bar >= S.bars - 2) on = false;
        layer[k] = on ? 1.f : 0.f;
    }
    if (layer[RComp] + layer[RPad] + layer[RArp] <= 0) for (int k : {RComp, RPad, RArp}) if (spec.src[k] >= 0 && (L != 'i' || introAt[RKick] > 0.1f || spec.src[RKick] < 0)) { layer[k] = 1; break; }
    // Melody comes and goes, silence is part of it.
    if (spec.src[RLead] >= 0) {
        float me = spec.traits[Melody], p = 1;
        Rng jr(combine(combine(pieceSeed, (uint64_t)L), 91));
        LeadKind kind = book()[(size_t)melodyStyle()].kind;
        if (L == 'a') p = kind == LeadKind::Riff || kind == LeadKind::Drift ? me * 1.35f - 0.12f : me * 1.1f + 0.28f; else if (L == 'b' || L == 'd') p = me * 1.2f + 0.45f; else if (L == 'p') p = me; else if (L == 'c') p = me + 0.2f;
        else if (L == 'k') p = 0.45f; else if (L == 'u') p = 0; else if (L == 'i' || L == 'o' || L == 'e' || L == 's') p = 1;
        bool on = jr.f() < p;
        if ((kind == LeadKind::Riff || kind == LeadKind::Drift) && L == 'a' && S.bars >= 16 && bar % 16 < 8) on = false;
        if (!on) layer[RLead] = 0;
        // The rest of the section can still be instrumental. A quiet
        // lead gets a short statement instead of losing every verse.
        const bool openingBreak = L == 'k' && (sec == 0 || (sec == 1 && form.front().letter == 'i'));
        if (!motif.empty() && (L == 'a' || L == 'b' || L == 'd' || openingBreak) && bar < 2)
            layer[RLead] = 1;
    }
    // Let the opening hook speak over chords and a pulse. Bring the bass
    // in four bars later and save the full arrangement for the return.
    if (S.openingHook && bar < 4 && layer[RLead] && (layer[RComp] || layer[RArp] || layer[RPad])) {
        for (auto k : {RBass, RComp2, RStab, RPerc, RHats}) layer[k] = 0;
    }
    if (generation >= DynamicsGeneration) stageLayers();
    if (generation >= EnsembleGeneration) arrangeBacking();
    // Carry a quiet breakdown with a chord pulse when the pad holds
    // through the next bar and the rest of the rhythm section sits out.
    if (spec.blend && L == 'k' && heldBars && spec.src[RComp] >= 0 && !layer[RArp]) layer[RComp] = 1;
    if (spec.pianoShare > 0) stagePiano();
    // A verse still needs a singer when a sparse arrangement is drawn.
    // Bring back the actual tune in the first half of each four-bar phrase.
    if (spec.produced && !spec.pianoPop && (L == 'a' || L == 'p') && bar % 4 < 2 &&
        (spec.src[RLead] == styleIndex("pop") || spec.src[RLead] == styleIndex("synthpop")))
        layer[RLead] = 1;
    if (clock.on) for (int k = 0; k <= RStab; ++k) if (clock.needs >> k & 1 && spec.src[k] >= 0) layer[k] = 1;
    pickInstruments(o, bar == 0);

    static const int chanOf[RoleCount] = {CKick, CSnare, CHats, CPerc, CBass, CComp, CComp2, CPad, CArp, CLead, CStab, CTex, -1, -1};
    if (spec.produced && !spec.blend && club(o, spec.lead)) {
        sounding = 0;
    } else {
        drums(o);
        if (layer[RBass] > 0) bass(o);
        if (layer[RComp] > 0) chords(o, RComp, CComp);
        if (layer[RComp2] > 0) chords(o, RComp2, CComp2);
        if (layer[RArp] > 0) chords(o, RArp, CArp);
        if (layer[RPad] > 0) pad(o);
        lead(o);
        if (layer[RStab] > 0) stab(o);
        effects(o);
        if (generation >= DynamicsGeneration) playTransition(o);
        if (generation >= StyleGeneration) {
            colourPhrase(o);
            perform(o);
            shapePiano(o);
        }
        {   // Never an empty bar: when nothing sounds, the chords do.
            auto heard = [&] { float e = 0; for (auto& n : o.notes) { int c = n.ch / 2; if (c != CTex && c != CRiser && c != CImpact) e = std::max(e, n.beat + n.dur); } return e; };
            float e = heard();
            if (e < beats * 0.45f && sounding < beats * 0.6f && !(L == 'e' && bar == S.bars - 1)) {
                heldBars = 0;
                if (slots[CPad].on) pad(o);
                if (heard() < beats * 0.45f) for (auto [r, c] : {std::pair<Role, int>{RComp, CComp}, {RArp, CArp}, {RComp2, CComp2}}) if (spec.src[r] >= 0 && slots[c].on && heard() < beats * 0.45f) chords(o, r, c);
                if (heard() < beats * 0.45f && slots[CBass].on && spec.src[RBass] >= 0) bass(o);
                e = heard();
            }
            if (generation >= EnsembleGeneration) {
                fitEnsemble(o);
                e = heard();
            }
            if (generation >= GenreGeneration) {
                if (spec.blend || (generation >= SceneGeneration && spec.pinned())) combineParts(o);
                else productionFor(o, spec.lead);
                // The genre players may have written a new riff or
                // replaced the tune after reading the shared score.
                fitVoices(o);
                if (generation >= SceneGeneration) holdBass(o), cutLows(o);
                e = heard();
            }
            sounding = std::max(sounding - beats, e - beats);
        }

    }
    o.mix.v[MSide] *= layer[RKick] > 0 ? 1.f : 0.f;
    if (spec.produced) balance(o.mix);
    if (generation >= VoiceGeneration && !together() && vocal[0].genre != (cast.leader >= 0 ? cast.leader : spec.lead)) wordsAgain();
    makeRoom(o);
    float beatSec = 60.f / (float)o.bpm;
    o.mix.delayBeats = beatSec > 0.62f ? 0.5f : (metre == 4 ? 0.75f : 0.5f);

    Info& I = o.info;
    I.piece = pieceNo; I.bar = bar; I.bars = S.bars; I.pieceBar = pieceBar; I.pieceBars = pieceBars; I.key = tonic; I.home = key; I.valence = mood_[0]; I.liveliness = mood_[1]; I.mode = M.mode; I.metre = metre;
    I.section = L; I.energy = intensity; I.seed = pieceSeed; I.title = title;
    I.startMode = startMode; I.startBpm = startBpm;
    I.generation = generation;
    I.morph = morphTotal > 0 ? 1.f - (float)morphLeft / (float)morphTotal : 1.f;
    const auto& written = chordsAt(bar);
    auto harmony = std::make_shared<ChordBar>();
    harmony->metre = metre;
    harmony->changes.reserve(written.size());
    bool sharps = sharpKey(tonic, M.mode);
    for (const auto& [at, chord] : written) {
        float phase = warp(at) / o.beats;
        if (phase >= 1) break;
        harmony->changes.push_back({phase, chord.root, chord.bass, chord.mask(), sharps, chord.name(sharps)});
    }
    I.chord = harmony->changes.front().name;
    I.harmony = std::move(harmony);
    for (int& p : I.patch) p = -1;
    for (auto& n : o.notes) I.patch[n.ch / 2] = slots[n.ch / 2].patch;
    for (int k = 0; k < RoleCount; k++) {
        I.assigned[k] = spec.src[k];
        I.source[k] = (chanOf[k] < 0 || layer[k] > 0) ? spec.src[k] : -1;
    }

    I.leader = cast.leader;
    I.guest = cast.guest;
    I.third = cast.third;
    I.voiced = !turns.empty();

    if (generation >= LineUpGeneration) for (auto& n : o.notes) {      // rare players sit in more often, and a tune written for another one may run off their instrument
        const int ch = n.ch / 2;
        if (ch < CBass || ch > CStab || slots[ch].patch < 0) continue;
        const Patch& p = patches()[(size_t)slots[ch].patch];
        while (n.key > (float)p.hi + .5f && n.key - 12 >= (float)p.lo - .5f) n.key -= 12;
        while (n.key < (float)p.lo - .5f && n.key + 12 <= (float)p.hi + .5f) n.key += 12;
    }
    if (generation >= PlayerGeneration) interpret(o);
    words(o);
    return o;
}

bool Composer::playing(Role r) const { return layer[r] > 0; }

}  // namespace mg
