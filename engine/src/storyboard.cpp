// How a piece of two genres is told. What one hears of the guest follows its share: at 35 % about a third of the piece
// belongs to it. The time is laid out over the whole form before the first note, the way people who join two styles do it:
//   - both are there within the first seconds: the guest opens, or the band does and gets an answer at once,
//   - bridges, breaks, solos and the second halves of returning sections are where the guest's own band takes the stage,
//     over the chords, in the key and at the tempo of the piece, now and then with its tune,
//   - in between it stays and plays along, and the last chorus belongs to both.
// A third genre takes over from the guest after a while (relieve in duet.cpp), and then the board is drawn again for it.
// Which of that a piece does more of, handing over, trading short turns or playing together, is its own leaning.
#include <cstring>
#include "manners.h"
#include "stage.h"

namespace mg {

namespace {
constexpr float kStage = .93f, kBoth = .38f, kAlong = .16f;    // how much of a bar is the guest for the ear (measured)
enum Shape { All, First, Second, Tail, Turns, Shapes };        // of a stage within eight bars: turns are two and two
// How well a shape suits a section.
void suits(char letter, int turn, bool last, float (&w)[Shapes]) {
    auto set = [&](float a, float b, float c, float d, float e) { w[All] = a, w[First] = b, w[Second] = c, w[Tail] = d, w[Turns] = e; };
    switch (letter) {
    case 'i': return set(.8f, .5f, .3f, 0, 0);
    case 'c': case 'k': return set(1.1f, .6f, .7f, .2f, .45f);
    case 's': return set(.7f, .45f, .7f, .4f, 1.1f);
    case 'o': return set(.6f, .4f, .7f, .3f, .2f);
    case 'p': return set(.5f, 0, .3f, .3f, .2f);
    case 'u': return set(.35f, .4f, 0, 0, 0);
    case 'e': return set(0, 0, 0, 0, 0);
    case 'b': case 'd': return last ? set(0, 0, .1f, .2f, .1f) : turn ? set(.25f, .25f, .5f, .5f, .5f) : set(.05f, .05f, .3f, .4f, .3f);
    default: return turn ? set(.55f, .45f, .75f, .5f, .75f) : set(.15f, .1f, .5f, .45f, .4f);
    }
}
}  // namespace

void Composer::drawBoard() {
    planRelief();
    const int total = visit.next >= 0 ? visit.until : std::max(pieceBars, pieceBar + 1), start = pieceBar, left = total - start;
    const bool arrives = start > 0 && (!visit.heard || visit.asked);
    visit.asked = false;
    visit.board.assign((size_t)total, 'l');
    // Guests who take turns have together what the leader leaves to them.
    const auto everybody = lineUp();
    float sum = 0, mine = 0;
    for (auto& [i, x] : have.styles) if (x > 0) sum += x, mine += i == cast.leader ? x : 0.f;
    const float share = std::min(.5f, everybody.size() > 2 && sum > 0 ? 1 - mine / sum : cast.share), second = beats * 60 / spec.bpm;     // how long a bar lasts
    const auto [talk, blend, relay] = leaning();
    Rng r(combine(combine(pieceSeed, hashStr("board")), (uint64_t)start));
    auto put = [&](int from, int bars, char c) { for (int k = std::max(from, start); k < std::min(from + bars, total); ++k) visit.board[(size_t)k] = c; };
    auto at = [&](int k) { return k < start || k >= total ? ' ' : visit.board[(size_t)k]; };
    // A turn is long enough to be recognised, at least two bars of the guest's own, and short enough not to be a piece of
    // its own. Everything else is counted in turns.
    const int unit = second < 1.45f || visit.pace < 1 ? 4 : 2, most = second > 2.2f ? 2 * unit : 4 * unit;
    auto within = [&](float seconds) { int n = 8; while (n > 1 && (float)n * second > seconds) n /= 2; return n; };

    // The beginning. Nobody should have to wait to hear what was chosen.
    const int first = form[sec].bars - bar;
    if (arrives) {
        const int phrase = 4 - bar % 4, quick = visit.follows ? std::max(2, within(7)) : 0;      // the band between two guests
        put(start + quick, phrase >= unit ? phrase : phrase + 4, 'g');
    } else if (start == 0) {
        const int soon = std::max(unit, within(10)), quick = std::max(2, within(6.5f)), reply = std::max(unit, soon);
        float x = r.f() * (.9f * relay + .8f * talk + .8f * blend);
        if (share < .13f) put(quick, unit, 'g');
        else if ((x -= .9f * relay) < 0) put(0, form[0].letter == 'i' && first <= 2 * soon && (float)first * second < 10.5f ? first : soon, 'g');
        else if ((x -= .8f * talk) < 0) put(quick, reply, 'g');
        else {
            put(0, std::min(8, std::max(first, 4)), 't');
            if (share > .22f) put(quick, reply, 'g');          // together at first, then it shows itself
        }
    }
    // The last chorus is played by both, and so is the end.
    int from = 0;
    for (auto& s : form) {
        if (s.peak >= .99f) put(from + std::max(0, s.bars - 8), 8, 't');
        else if (s.letter == 'e') put(from, s.bars, 't');
        else if ((s.letter == 'b' || s.letter == 'd') && s.turn && at(from) == 'l' && r.chance(.55f * blend * std::min(1.f, 3 * share))) put(from, s.bars, 't');
        from += s.bars;
    }

    auto heard = [&] {
        float sum = 0;
        for (int k = start; k < total; ++k) sum += at(k) == 'g' ? kStage : at(k) == 't' ? kBoth : kAlong;
        return sum;
    };
    const float want = share * (float)left;
    struct Place { int from, bars, shape; float fit; };
    std::vector<Place> places;
    from = 0;
    for (size_t i = 0; i < form.size(); from += form[i].bars, ++i) {
        const Section& s = form[i];
        float w[Shapes];
        suits(s.letter, s.turn, s.peak >= .99f, w);
        const bool closes = i + 1 == form.size() || (i + 2 == form.size() && form.back().letter == 'e');
        for (int part = 0; part < s.bars; part += 4 * unit) {
            const int size = std::min(4 * unit, s.bars - part), here = from + part, half = size / 2;
            if (here < start || size < 2) continue;
            auto add = [&](int begin, int bars, int shape, float x) { if (x > 0) places.push_back({here + begin, bars, shape, x * r.range(.75f, 1.3f)}); };
            if (size <= most) add(0, size, All, w[All] * (.35f + .75f * relay) * (closes && at(0) == 'g' ? 1.6f : 1.f));      // whoever opened may close
            if (half >= unit && half % 2 == 0) {
                add(0, half, First, w[First] * (.35f + .45f * relay + .3f * talk));
                add(half, size - half, Second, w[Second] * (.35f + .4f * relay + .4f * talk));
            }
            if (size == 4 * unit) {
                add(3 * unit, unit, Tail, w[Tail] * (.3f + .7f * talk));
                add(unit, 3 * unit, Turns, w[Turns] * (.2f + .9f * talk));
            }
        }
    }
    auto distance = [&](int k, int step) {                     // to the guest's next stage, in seconds
        float d = 0;
        while (k >= start && k < total && at(k) != 'g') d += (at(k) == 't' ? .5f : 1.f) * second, k += step;
        return k < start && start > 0 ? d + 4 : d;
    };
    while (heard() < want - .4f * (float)unit) {
        size_t best = places.size();
        float top = 0;
        for (size_t i = 0; i < places.size(); ++i) {
            const Place& p = places[i];
            bool free = true;
            for (int k = p.from; k < p.from + p.bars; ++k) free &= at(k) != 'g' && (at(k) == 'l' || p.shape == Tail || p.shape == Second);
            const float before = distance(p.from - 1, -1), after = distance(p.from + p.bars, 1), near = std::min(before, after);
            if (!free || near < std::min(5.f, .8f * (float)p.bars * second)) continue;
            // Too long without the guest is worse than an unusual place for it.
            // And whoever has just pressed play decides within the first minute.
            const float x = p.fit * (.35f + std::min(1.f, near / 14)) * (1 + 1.5f * clamp01((before + after - 20) / 30)) *
                            (1 + .8f * std::exp(-(float)(p.from - start) * second / 45));
            const float over = heard() + (kStage - kAlong) * (float)(p.shape == Turns ? 2 * unit : p.bars) - want;
            if (const float y = x / (1 + .35f * std::max(0.f, over)); y > top) top = y, best = i;
        }
        if (best == places.size()) break;
        const Place p = places[best];
        places.erase(places.begin() + (long)best);
        if (p.shape == Turns) put(p.from, unit, 'g'), put(p.from + 2 * unit, unit, 'g');
        else put(p.from, p.bars, 'g');
    }
    // However the shares fall, half a minute of one genre alone is not a mix.
    for (int guard = 0; share > .2f && guard < 6; ++guard) {
        size_t best = places.size();
        float gap = 30;
        for (size_t i = 0; i < places.size(); ++i) {
            const Place& p = places[i];
            if (p.shape == All || p.shape == Turns || at(p.from) != 'l' || at(p.from + p.bars - 1) != 'l') continue;
            const float before = distance(p.from - 1, -1), after = distance(p.from + p.bars, 1);
            if (std::min(before, after) > 9 && before + after > gap) gap = before + after, best = i;
        }
        if (best == places.size()) break;
        put(places[best].from, places[best].bars, 'g');
        places.erase(places.begin() + (long)best);
    }
    if (kWay == 'g' || kWay == 'l' || kWay == 't') put(start, left, kWay);

    // The rest comes from playing along: less of it for a small share.
    float stage = 0;
    int others = 0;
    for (int k = start; k < total; ++k) if (at(k) == 'l') ++others; else stage += at(k) == 'g' ? kStage : kBoth;
    visit.along = others ? clampf((want - stage) / (float)others / kAlong, .25f, 1.f) : 1.f;
    wordsAgain();
}

void Composer::tellStory() {
    const bool drawn = visit.board.empty();
    if (drawn) drawBoard();
    if (!drawn && plan.sec == sec && bar >= plan.from && bar < plan.from + plan.bars) return;
    auto stands = [&](int k) { return k < (int)visit.board.size() ? visit.board[(size_t)k] : 'l'; };
    const char stand = stands(pieceBar);
    const int bars = form[sec].bars;
    int n = 1;
    while (bar + n < bars && stands(pieceBar + n) == stand && ((bar + n) % 8 || bars - bar - n < 4)) ++n;
    if (stand == 'g') planStage(n); else planVisit(stand, n);
}

bool Composer::onStage(int from) const {
    if (from == CTex || from == CRiser || from == CImpact || from == CVoice) return false;
    return visit.band[0].slots[from].on;
}

void Composer::planStage(int bars) {
    const Section& s = form[sec];
    const Manner &m = mannerOf(cast.guest), &host = mannerOf(cast.leader);
    const Composer& player = visit.band[0];
    chordsAt(bar), chordsAfter();                              // the leader writes the chords
    Plan p;
    p.way = Way::Stage, p.sec = sec, p.from = bar, p.bars = bars;
    p.turn.assign((size_t)bars, 1), p.reply.assign((size_t)bars, {}), p.stops.assign((size_t)bars, false);
    Rng r(combine(combine(pieceSeed, hashStr("stage")), (uint64_t)pieceBar));
    const bool goesOn = visit.staged + 1 == pieceBar && plan.way == Way::Stage;
    if (goesOn) p.company = plan.company, p.theme = plan.theme, p.letter = plan.letter;
    else {
        // Who comes along. A guest with a drummer brings its whole band, always when one knows it by its beat. One without
        // plays over the leader's beat where that is what the genre stands on, and alone where the band is a wall of sound.
        const float off = metre == 4 ? std::fabs(std::log2(spec.bpm * visit.pace / book()[(size_t)cast.guest].bpm)) : 9.f;
        const bool kit = m.kit > -90 && (off < (m.beat ? .62f : .45f) || (metre != 4 && metre == book()[(size_t)cast.guest].metres.front().first)), drums = host.kit > -90;
        const float over = !drums ? 0.f : kit ? (m.beat ? 0.f : host.beat ? .3f : .12f) : m.kit > -90 ? .75f : host.beat ? .62f : host.kit - host.band > -8 ? .2f : .5f;
        Rng habit(combine(pieceSeed, hashStr("company")));
        const bool usual = habit.f() < over;                   // a piece has its own way of doing it and keeps to it, mostly
        p.company = (r.chance(.22f) ? r.f() < over : usual) ? Company::Over : kit ? Company::Whole : Company::Alone;
        p.letter = std::strchr("sck", s.letter) || visit.stages % 3 == 1 ? m.solo : m.theme;
        p.theme = visit.stated && m.sings && player.slots[CLead].on && r.chance(visit.stages < 2 ? .55f : .35f);
        ++visit.stages;
        if (bars >= 8 || visit.page % bars || visit.page % 8 + bars > 8) visit.page = 0;
    }
    p.phrase = visit.page;
    visit.page += bars;
    p.enters = !goesOn && pieceBar > 0;
    p.leaves = pieceBar + bars < (int)visit.board.size() && visit.board[(size_t)(pieceBar + bars)] != 'g';
    p.band = pageFor(p.letter, bar, p.phrase, p.phrase + std::max(8, bars), player.slots[CLead].on ? 1u << RLead : 0);
    p.band.turn = visit.stages - 1;
    if (std::strchr("bd", p.letter)) p.band.peak = std::max(.4f, s.peak); else p.band.peak = -1;
    visit.given += kStage * (float)bars, visit.passed += (float)bars;
    visit.heard = true, visit.inside = false, visit.last = Way::Stage;
    plan = std::move(p);
}

}  // namespace mg
