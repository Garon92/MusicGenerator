// A guest of another genre in somebody else's piece. The leader keeps its whole band, its groove, its chords and its
// desk and plays exactly what it would play alone. The guest brings its own solo instrument and one or two things it is
// known by. What the two do together follows the form, the way it does on records that join two styles:
//   - the band states the theme first and the guest answers where the phrase breathes,
//   - whenever a section returns, they go one step further than the last time,
//   - a bridge, a solo or a second verse can belong to the guest while the band accompanies,
//   - the last chorus is played together.
// None of it is fixed. How much room the tune leaves, how busy both parts are, whose turn it is and what came just
// before decide, and every piece leans a little more towards talking, blending or handing over.
#include <cstring>
#include <limits>
#include <utility>
#include "manners.h"
#include "singers.h"
#include "stage.h"

namespace mg {
char kOnly = 0;
char kWay = 0;                                                 // tools only: the guest does this one thing all the time

const Manner& mannerOf(int genre) {
    static constexpr Manner table[] = {
#include "manners.inc"
    };
    static const auto list = [] {
        std::vector<const Manner*> v(styles().size(), nullptr);
        for (auto& m : table) if (const int i = styleIndex(m.id); i >= 0) v[(size_t)i] = &m;
        return v;
    }();
    static const Manner plain{"", 'b', 'b', true, false, {{CComp, 'b', .6f}}, -22.f, -15.5f, -19.f};
    return list[(size_t)genre] ? *list[(size_t)genre] : plain;
}

namespace {

// How loud a solo instrument sounds at an open fader, before one counts how hard, how long and how high it is played
// (fitted to six hundred recorded songs, LUFS).
constexpr struct { const char* id; float db; } horns[] = {
    {"choir", -20.0f}, {"organ", -18.6f}, {"vibes", -18.3f}, {"accordion", -17.8f}, {"brass_synth", -17.1f},
    {"cavaquinho", -16.8f}, {"gtr_concert", -16.7f}, {"piano_soft", -16.7f}, {"gtr_jazz", -16.5f},
    {"saw_pluck", -16.3f}, {"gtr_clean", -16.2f}, {"gtr_jangle", -16.2f}, {"piano", -16.1f},
    {"guitarra_pt", -16.1f}, {"vocal_cut", -16.0f}, {"organ_stab", -16.0f}, {"requinto", -15.9f},
    {"synth_stab", -15.7f}, {"gtr_nylon", -15.7f}, {"strings_spic", -15.4f}, {"gtr_echo", -15.2f},
    {"arp_saw", -14.9f}, {"harmonium", -14.8f}, {"acordeon", -14.8f}, {"arp_square", -14.7f},
    {"lead_super", -14.7f}, {"violin", -14.6f}, {"oboe", -14.5f}, {"strings", -14.4f}, {"bell_dirt", -14.4f},
    {"lead_whistle", -14.4f}, {"gtr_twang", -14.3f}, {"lead_soft", -14.3f}, {"banjo", -14.3f},
    {"clarinets", -14.0f}, {"sitar", -13.9f}, {"charchetas", -13.8f}, {"gtr_steel", -13.7f}, {"talkbox", -13.6f},
    {"voice_ooh", -13.6f}, {"harmonica", -13.3f}, {"brass_stab", -13.3f}, {"lead_fm", -13.2f}, {"gtr_fuzz", -13.2f},
    {"piano_bright", -13.1f}, {"saxes", -12.9f}, {"gtr_lead", -12.8f}, {"lead_saw", -12.8f}, {"gtr_valve", -12.7f},
    {"lead_chip", -12.6f}, {"trumpets", -12.6f}, {"lead_square", -12.5f}, {"trumpet", -12.4f}, {"fm_bell", -12.4f},
    {"flute", -12.0f}, {"trombone", -11.9f}, {"trumpet_mute", -11.7f}, {"cello", -11.6f}, {"sax_tenor", -11.2f},
    {"sax_alto", -11.0f}, {"sitar_live", -10.8f}, {"gtr_dist", -10.4f}, {"clarinet", -10.3f}, {"lead_room", -9.6f},
};
template<class Tones> float loudnessOf(int patch, const std::vector<Tones>& tune) {
    static const auto list = [] {
        std::vector<float> v(patches().size(), -14.4f);
        for (auto& h : horns) if (const int i = patchIndex(h.id); i >= 0) v[(size_t)i] = h.db;
        return v;
    }();
    float hard = 0, sounding = 0, high = 0;
    int tones = 0, bars = 0;
    for (auto& bar : tune) {
        bars += !bar.empty();
        for (auto& t : bar) ++tones, hard += t.vel * t.vel, sounding += t.dur, high += (float)t.key;
    }
    if (tones < 4) return list[(size_t)patch] - 2.2f;
    return list[(size_t)patch] + 12.2f * std::log10(hard / (float)tones) + 4.6f * std::log10(std::max(.2f, sounding / (float)bars)) +
           1.1f * (high / (float)tones - 70) / 12;
}

// ---- a line, one tone at a time
template<class Tones> Tones upper(const std::vector<NoteOut>& notes, int ch) {
    Tones all, l;
    for (auto& n : notes) if (n.ch / 2 == ch && n.vel > .05f) all.push_back({n.beat, n.dur, (int)std::lround(n.key), n.vel});
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.at == b.at ? a.key > b.key : a.at < b.at; });
    for (auto& t : all) {
        if (!l.empty() && t.at - l.back().at < .07f) continue;            // the top of a chord is the tune
        if (!l.empty()) l.back().dur = std::min(l.back().dur, t.at - l.back().at);
        l.push_back(t);
    }
    return l;
}
// The words of a bar, one tone for every syllable. They have no pitch, but everybody has to know when they pause.
template<class Tones> Tones spoken(const BarOut& bar) {
    Tones l;
    for (auto& n : bar.notes) {
        const Block* b = n.ch / 2 == CVoice && n.singer >= 0 ? singers()[(size_t)n.singer].block((int)std::lround(n.key)) : nullptr;
        for (int i = (int)std::ceil(n.from * 4 - .01f); b && (float)i / 4 < n.from + n.dur * n.stride; ++i) {
            const auto s = syllableAt(*b, i);
            const float at = n.beat + ((float)i / 4 - n.from) / n.stride, length = .25f / n.stride;
            if (s.strength <= 0 || at >= bar.beats - .02f) continue;
            if (s.begins || l.empty()) l.push_back({at, length, 64, .4f + .5f * s.strength});
            else l.back().dur = at + length - l.back().at;
        }
    }
    return l;
}
// Where the second half of a beat falls: in the middle when it is straight, later when it swings.
float swingOf(const std::vector<NoteOut>& notes, int first = 0, int last = CStab) {
    float sum = 0;
    int late = 0, even = 0;
    for (auto& n : notes) {
        if (n.ch / 2 < first || n.ch / 2 > last || n.vel < .05f) continue;
        const float x = n.beat - std::floor(n.beat);
        if (x > .44f && x < .56f) ++even;
        else if (x >= .56f && x < .72f) ++late, sum += x;
    }
    if (first > 0 && first < last && late + even < 4) return swingOf(notes);
    return late > even ? sum / (float)late : .5f;
}
// Players used to another swing fall in with the band, each from where they are.
void swingTo(BarOut& part, float to) {
    for (int ch = 0; ch <= CStab; ++ch) {
        const float from = swingOf(part.notes, ch, ch);
        if (std::fabs(from - to) < .02f) continue;
        auto move = [&](float b) {
            const float whole = std::floor(b), x = b - whole;
            return whole + (x < from ? x * to / from : to + (x - from) * (1 - to) / (1 - from));
        };
        for (auto& n : part.notes) {
            if (n.ch / 2 != ch) continue;
            const float end = move(n.beat + n.dur);
            n.beat = move(n.beat), n.dur = std::max(.05f, end - n.beat);
        }
    }
}
// How much of the bar sounds without the soloists.
float filled(const BarOut& b) {
    std::vector<std::pair<float, float>> l;
    for (auto& n : b.notes) if (const int ch = n.ch / 2; ch <= CStab && ch != CLead && ch != CCounter) l.push_back({n.beat, n.beat + std::max(n.dur, ch <= CPerc ? .3f : .1f)});
    std::sort(l.begin(), l.end());
    float sum = 0, to = 0;
    for (auto& [a, e] : l) if (const float from = std::max(a, to), end = std::min(e, b.beats); end > from) sum += end - from, to = end;
    return sum / b.beats;
}
// Where the ear stops waiting for the line: a last long note may ring on under the answer.
template<class Tones> float restsAt(const Tones& l) { return l.empty() ? 0.f : l.back().at + std::min(l.back().dur, .9f); }
template<class Tones> float centre(const Tones& l) {
    if (l.empty()) return 0;
    float a = 0;
    for (auto& t : l) a += (float)t.key;
    return a / (float)l.size();
}
std::vector<float> only(int genre) {
    std::vector<float> w(styles().size(), 0.f);
    w[(size_t)genre] = 1;
    return w;
}
bool byHand(const Settings& s) { return std::any_of(std::begin(s.band), std::end(s.band), [](int i) { return i >= 0; }); }
using Shares = std::vector<std::pair<int, float>>;
Shares sharesOf(const Shares& list) {
    Shares w;
    float sum = 0;
    for (auto& [i, x] : list) {
        if (i < 0 || i >= (int)styles().size() || !(x > 0)) continue;
        sum += x;
        auto it = std::find_if(w.begin(), w.end(), [i = i](auto& y) { return y.first == i; });
        if (it == w.end()) w.push_back({i, x}); else it->second += x;
    }
    for (auto& x : w) x.second /= sum;
    return w;
}
bool knows(const Shares& w, int genre) { return std::any_of(w.begin(), w.end(), [&](auto& x) { return x.first == genre; }); }
float shareIn(const Shares& w, int genre) {
    for (auto& [i, x] : w) if (i == genre) return x;
    return 0;
}
// The genre somebody has just added to the ones that were there. A completely new choice has none.
int newcomer(const Shares& before, const Shares& after) {
    int found = -1;
    bool stayed = false;
    for (auto& [i, x] : after) if (knows(before, i)) stayed = true; else found = i;
    return stayed ? found : -1;
}
}  // namespace

// ---- who leads and who visits

Cast castOf(const std::vector<std::pair<int, float>>& styles_, uint64_t seed) {
    Cast c;
    double first = std::numeric_limits<double>::infinity(), second = first;
    float a = 0, b = 0;
    for (auto& [i, x] : sharesOf(styles_)) {
        Rng r(combine(combine(seed, hashStr("cast")), hashStr(styles()[(size_t)i].id)));
        const double t = -std::log(std::max((double)r.f(), 1e-7)) / (double)x;   // a race: the larger the share, the faster
        if (t < first) { second = first, c.guest = c.leader, b = a; first = t, c.leader = i, a = x; }
        else if (t < second) second = t, c.guest = i, b = x;
    }
    c.share = c.guest >= 0 ? b / (a + b) : 0;
    return c;
}

// Who has just been asked for: a genre added to the ones that were there, or one that was given the largest share.
int Composer::claimed(const Settings& s) const {
    if (s.styles == want.styles) return fresh;
    const Shares before = sharesOf(want.styles), after = sharesOf(s.styles);
    int found = newcomer(before, after);
    if (found >= 0 || cast.leader < 0) return found;
    for (auto& [i, x] : after)
        if (i != cast.leader && x > shareIn(before, i) + .004f && x >= shareIn(after, cast.leader) && x > shareIn(after, found)) found = i;
    return found;
}
// Turns are dealt so that the shares already hold over a handful of pieces.
Cast Composer::turnOf(int piece, const Settings& s) const {
    const Shares w = sharesOf(s.styles);
    auto due = [&](const std::vector<float>& owed, int i, float x) {
        return x + ((size_t)i < owed.size() ? owed[(size_t)i] : 0.f) + .03f * Rng(combine(combine(root, (uint64_t)piece), (uint64_t)i)).f();
    };
    Cast c;
    if (const int asked = claimed(s); asked >= 0 && knows(w, asked)) c.leader = asked;
    float most = -9;
    if (c.leader < 0) for (auto& [i, x] : w) if (const float d = due(credit, i, x); d > most) most = d, c.leader = i;
    most = -9;
    const float others = 1 - shareIn(w, c.leader);
    for (auto& [i, x] : w) if (i != c.leader) if (const float d = due(calls, i, x / others); d > most) most = d, c.guest = i;
    return c;
}
uint64_t Composer::seedOf(int piece, const Settings& s) const {
    // Where somebody performs, the last bits of a seed count the pieces of one listening, so that the words can be dealt
    // out like cards.
    const bool deals = newest >= VoiceGeneration && std::any_of(s.styles.begin(), s.styles.end(), [this](auto& x) {
        return x.second > 0 && std::any_of(singers().begin(), singers().end(), [&](auto& who) { return who.performs(book()[(size_t)x.first].id, newest); });
    });
    const uint64_t asked = newest >= SongGeneration && (piece <= 0 || chosen || s.styles != want.styles) ? kAsked : 0;
    const Shares list = sharesOf(s.styles);
    const bool alone = newest < GuestGeneration || byHand(s) || list.size() < 2;
    const Cast wanted = alone ? Cast{} : turnOf(piece, s);
    uint64_t count = (started && newest >= RepertoireGeneration ? (uint64_t)dealt : combine(root, hashStr("deal"))) + (uint64_t)piece;
    if (deals && asked && newest >= RepertoireGeneration && !list.empty())
        count = (uint64_t)placeFor(alone ? list.front().first : wanted.leader, s, (int)(count & kDeals), piece);
    auto counted = [&](uint64_t seed) {
        if (!deals) return seed;
        if (newest >= SongGeneration) seed = (seed & ~kAsked) | asked;
        return (seed & ~kDeals) | (count & kDeals);
    };
    const uint64_t drawn = combine(root, (uint64_t)piece + 1), base = counted(drawn);
    if (alone) return base;
    uint64_t half = 0;
    for (uint64_t k = 0; k < 900; ++k) {
        const uint64_t seed = k ? counted(combine(drawn, k)) : base;
        const Cast c = castOf(s.styles, seed);
        if (c.leader != wanted.leader) continue;
        if (c.guest == wanted.guest) return seed;
        if (!half) half = seed;
    }
    return half ? half : base;
}
bool Composer::turnsOver(const Settings& s) const {
    if (!started || generation < GuestGeneration || byHand(s) || !knows(sharesOf(s.styles), cast.leader)) return false;
    const int asked = claimed(s);
    return asked >= 0 && asked != cast.leader && s.styles != want.styles;
}
// New shares inside a piece. Its band stays, somebody else can come to visit or the guest gets another share.
void Composer::welcome(const Settings& s, std::vector<float>& w) {
    if (generation < GuestGeneration && newest < GuestGeneration) return;
    fresh = claimed(s);
    if (generation < GuestGeneration || cast.leader < 0 || byHand(s)) return;
    const Shares list = sharesOf(s.styles);
    Cast c = castOf(s.styles, pieceSeed);
    // The band stays, and so does its guest as long as he is still invited. Without its genre another band takes over
    // in the middle of the piece, the way all changes worked before.
    if (knows(list, cast.leader)) {
        if (knows(list, cast.guest)) c.guest = cast.guest;
        else if (c.leader != cast.leader) c.guest = c.leader;
        c.leader = cast.leader;
    }
    if (c.guest >= 0) c.share = shareIn(list, c.guest) / (shareIn(list, c.guest) + shareIn(list, c.leader));
    Settings before = want, after = s;
    before.styles.clear(), after.styles.clear();
    const bool leaves = c.guest < 0 && cast.guest >= 0;
    if (c.guest != cast.guest) visit = Visit{}, plan = Plan{};
    else if (!(before == after)) visit.ready = false;          // another key or metre, the same visitor
    // Another share or another company, and the rest of the piece is laid out anew. More of it is wanted now, not in the next chorus.
    if (generation >= ShareGeneration && c.guest == cast.guest && (std::fabs(c.share - cast.share) > .02f || list.size() != sharesOf(want.styles).size())) {
        visit.asked = c.share > cast.share + .02f;
        visit.board.clear();
        visit.given = visit.passed = 0;
    }
    cast = c;
    w = only(cast.leader);
    if (visit.next >= 0 && !knows(list, visit.next)) visit.next = -1;
    if (leaves) wordsAgain();
}
void Composer::castPiece() {
    for (int ch = 0; ch < ChanCount; ++ch) if (seats[ch].taken) slots[ch].side = seats[ch].side, seats[ch].taken = false;
    plan = {};
    visit = Visit{};
    cast = {};
    if (generation < GuestGeneration || byHand(have)) return;
    const Shares w = sharesOf(have.styles);
    if (w.empty()) return;
    cast = castOf(have.styles, pieceSeed);
    const float others = 1 - shareIn(w, cast.leader);
    credit.resize(styles().size(), 0.f), calls.resize(styles().size(), 0.f);
    for (size_t i = 0; i < credit.size(); ++i) if (!knows(w, (int)i)) credit[i] = calls[i] = 0;
    for (auto& [i, x] : w) {
        credit[(size_t)i] = clampf(credit[(size_t)i] + x - (i == cast.leader ? 1.f : 0.f), -2, 2);
        if (i != cast.leader) calls[(size_t)i] = clampf(calls[(size_t)i] + x / others - (i == cast.guest ? 1.f : 0.f), -2, 2);
    }
    fresh = -1;
    now = to = only(cast.leader);
}

// ---- the guest, a composer of its own genre

void Composer::invite() {
    visit.ready = true;
    Settings alone = have;
    alone.styles = {{cast.guest, 1.f}};
    alone.metre = metre, alone.key = alone.mode = -1;
    // Music that is much faster or slower keeps its own feel in double or half time.
    const Style& g = book()[(size_t)cast.guest];
    visit.pace = 1;
    if (metre == 4) {
        float least = 9;
        for (float x : {1.f, 2.f, .5f}) {
            const float off = std::log2(spec.bpm * x / g.bpm);
            // A groove that runs too fast is a caricature, a slow one is only heavy.
            const float cost = generation >= ShareGeneration ? (off > 0 ? 1.25f * off : -off) + (x == 1 ? 0.f : .2f) : std::fabs(off) + (x == 1 ? 0.f : .45f);
            if (cost < least) least = cost, visit.pace = x;
        }
    }
    // Two soloists on the same instrument could not be told apart, two of one family hardly.
    auto kin = [](int patch) { return patch < 0 ? std::string_view() : std::string_view(patches()[(size_t)patch].fam); };
    // The band has not taken its instruments out yet. What it held in the piece before must not matter.
    Visit aside;
    std::swap(visit, aside);
    Composer band(*this);
    std::swap(visit, aside);
    band.ready = {};
    BarOut seen;
    band.pickInstruments(seen, true);
    const int mine = band.slots[CLead].patch;
    int best = -1;
    for (uint64_t k = 0; k < 6 && best < 2; ++k) {
        Composer c(pieceSeed, generation);                     // nothing may depend on what was played before
        c.set(alone);
        c.replay(k ? combine(pieceSeed, 900 + k) : pieceSeed, key, SkippedIntro, 0, generation);
        c.newPiece();
        BarOut desk;
        c.pickInstruments(desk, true);
        const int other = c.slots[CLead].patch, apart = kin(other) != kin(mine) ? 2 : other != mine;
        if (apart <= best) continue;
        best = apart;
        for (auto& s : desk.sets) visit.desk[s.ch / 2] = s;
        visit.s8 = c.spec.s8, visit.s16 = c.spec.s16, visit.hum = c.spec.hum, visit.lay = c.spec.lay;
        visit.voice.assign(1, c);
        visit.band.assign(1, std::move(c));
    }
    const Manner& m = mannerOf(cast.guest);
    visit.habits.assign(std::begin(m.habit), std::end(m.habit));
    if (generation < ShareGeneration) return;
    // Its usual habit may not be in tonight's band. Somebody else can always play along.
    auto& slots_ = visit.band[0].slots;
    std::erase_if(visit.habits, [&](const Habit& h) { return h.chan < 0 || !slots_[h.chan].on; });
    for (int ch : {CPad, CComp, CArp, CComp2, CStab})
        if (slots_[ch].on && std::none_of(visit.habits.begin(), visit.habits.end(), [&](const Habit& h) { return h.chan == ch; })) visit.habits.push_back({ch, m.theme, .5f});
}
void Composer::pack(BarOut& o) {
    if (cast.guest < 0) return;
    invite();
    const Manner& m = mannerOf(cast.guest);
    auto add = [&](int ch) { if (visit.voice[0].slots[ch].on) o.sets.push_back(visit.desk[ch]); };
    add(CLead);
    for (auto& h : visit.habits) if (h.chan >= 0) add(h.chan);
    if (m.kit > -90) for (int ch : {CKick, CSnare, CHats, CCym, CPerc, CBass}) add(ch);
    if (generation >= ShareGeneration) for (int ch = 0; ch < ChanCount; ++ch) if (onStage(ch)) add(ch);
}

// A written groove has to fit the metre. The leader keeps its own one when the guest knows it, too.
int Composer::sharedMetre(int drawn) const {
    if (cast.guest < 0 || have.metre > 0) return drawn;
    auto knows = [&](int who, int metre) { auto& list = book()[(size_t)who].metres; return std::any_of(list.begin(), list.end(), [&](auto& x) { return x.first == metre; }); };
    return knows(cast.guest, drawn) ? drawn : 4;
}

// The leader's chords as the guest reads them: bar `at` of its own section sounds over the leader's bar `from`.
Composer::Page Composer::pageFor(char letter, int from, int at, int total, unsigned needs) {
    const Section& s = form[sec];
    const Material& m = material(s.letter);
    Page p{letter, {}, m.mode, m.key, key, s.turn, ++visit.pages, s.energy, s.peak, needs};
    auto host = [&](int i) -> const BarChords& { const int b = from + i - at; return b < 0 ? m.chords[(size_t)mod(b, (int)m.chords.size())] : under(m, b); };
    auto cut = [&](const BarChords& b, float begin, float length, float scale, float offset, BarChords& into) {
        into.push_back({offset, chordAt(b, begin)});
        for (auto& [x, c] : b) if (x > begin + .01f && x < begin + length - .01f) into.push_back({offset + (x - begin) * scale, c});
    };
    for (int i = 0; i < total; ++i) {
        if (visit.pace == 1) p.chords.push_back(host(i));
        else if (visit.pace > 1) for (int half = 0; half < 2; ++half) cut(host(i), (float)half * beats / 2, beats / 2, 2, 0, p.chords.emplace_back());
        else if (i % 2 == 0) {
            auto& bar_ = p.chords.emplace_back();
            cut(host(i), 0, beats, .5f, 0, bar_);
            cut(host(i + 1), 0, beats, .5f, beats / 2, bar_);
        }
    }
    return p;
}
// One bar of a composer's own genre over the chords, in the key and in the time of somebody else.
BarOut Composer::recite(const Page& page, int from) {
    form.assign(1, Section{page.letter, (int)page.chords.size(), page.energy, page.turn});
    form[0].peak = page.peak;
    sec = 0, bar = from, pieceBar = from + 1, pieceBars = form[0].bars + 2;
    key = prevKey = page.home;
    Material& m = material(page.letter);
    if (clock.page != page.id) {
        clock.page = page.id;
        m.chords = page.chords, m.mode = page.mode, m.key = page.key;
        m.themed = false, m.phraseStart = -1;
    }
    clock.needs = page.needs;
    return play();
}
// The same in bars of the leader, whatever the pace.
BarOut Composer::visitBar(std::vector<Composer>& who, const Page& page, int from, bool own) {
    Composer& g = who[0];
    auto read = [&](int at, float swing) { BarOut part = g.recite(page, at); if (!own) swingTo(part, swing); return part; };
    if (visit.pace == 1) return read(from, plan.swing);
    BarOut all;
    all.bpm = bpm, all.beats = beats;
    if (visit.pace > 1) {
        for (int half = 0; half < 2; ++half) {
            BarOut part = read(2 * from + half, .5f + spec.s16 / 6);
            // Its sixteenths would be a blur at this pace. Drums can take it, a tune or a chord waits for the eighth.
            std::erase_if(part.notes, [](NoteOut& n) {
                const float x = n.beat - std::floor(n.beat);
                if (n.ch / 2 < CBass || (std::fabs(x - .25f) > .1f && std::fabs(x - .75f) > .1f)) return false;
                if (n.dur < .4f) return true;
                n.beat = std::floor(n.beat) + (x < .5f ? .5f : 1.f);
                return false;
            });
            const float at = (float)half * beats / 2;
            for (auto n : part.notes) { n.beat = n.beat / 2 + at, n.dur /= 2; all.notes.push_back(n); }
            for (auto a : part.autos) { a.beat = a.beat / 2 + at, a.beats /= 2; all.autos.push_back(a); }
            for (auto& s : part.sets) all.sets.push_back(s);
            if (!half) all.mix = part.mix, std::fill_n(all.mix.echoSend, ChanCount, 0.f);
            for (int c = 0; c < ChanCount; ++c) all.mix.echoSend[c] = std::max(all.mix.echoSend[c], part.mix.echoSend[c]);
        }
    } else {
        const BarOut part = read(from / 2, .5f);
        const float at = (float)(from % 2) * beats / 2;
        auto inside = [&](float x) { return x > at - .02f && x < at + beats / 2 - .02f; };
        for (auto n : part.notes) if (inside(n.beat)) { n.beat = std::max(0.f, (n.beat - at) * 2), n.dur *= 2; all.notes.push_back(n); }
        for (auto a : part.autos) if (inside(a.beat)) { a.beat = std::max(0.f, (a.beat - at) * 2), a.beats *= 2; all.autos.push_back(a); }
        all.sets = part.sets;
        all.mix = part.mix;
    }
    return all;
}

// ---- what they do together

namespace {
unsigned roleBit(int ch) {
    static constexpr Role roles[] = {RKick, RSnare, RHats, RHats, RPerc, RBass, RComp, RComp2, RPad, RArp, RLead, RLead, RStab};
    return ch >= 0 && ch <= CStab ? 1u << roles[ch] : 0;
}
constexpr unsigned rhythmSection = 1u << RKick | 1u << RSnare | 1u << RHats | 1u << RBass;
}

// Everybody who was chosen, in the order in which the race of the shares ends (castOf).
std::vector<int> Composer::lineUp() const {
    std::vector<std::pair<double, int>> l;
    for (auto& [i, x] : sharesOf(have.styles)) {
        Rng r(combine(combine(pieceSeed, hashStr("cast")), hashStr(styles()[(size_t)i].id)));
        l.push_back({-std::log(std::max((double)r.f(), 1e-7)) / (double)x, i});
    }
    std::sort(l.begin(), l.end());
    std::vector<int> who;
    for (auto& x : l) who.push_back(x.second);
    return who;
}
// With three genres and more the guests take over from one another where a section begins, about once a minute.
// Two of them play at a time, but nobody has to wait for the next piece.
void Composer::planRelief() {
    visit.next = -1, visit.until = 0;
    if (visit.came < 0) visit.came = pieceBar;
    std::vector<int> line = lineUp();
    std::erase_if(line, [&](int i) {
        auto& list = book()[(size_t)i].metres;
        return i == cast.leader || (metre != 4 && std::none_of(list.begin(), list.end(), [&](auto& x) { return x.first == metre; }));
    });
    if (line.size() < 2) return;
    const float second = beats * 60 / spec.bpm;
    int from = 0;
    for (auto& s : form) {
        if (from > pieceBar && s.letter != 'e' && (float)(from - visit.came) * second >= 34 && (float)(pieceBars - from) * second >= 28) { visit.until = from; break; }
        from += s.bars;
    }
    const auto at = std::find(line.begin(), line.end(), cast.guest);
    if (visit.until) visit.next = at == line.end() ? line[0] : line[(size_t)(at - line.begin() + 1) % line.size()];
}
void Composer::relieve() {
    const Shares w = sharesOf(have.styles);
    const bool staged = visit.staged == pieceBar - 1;
    cast.guest = visit.next;
    cast.share = shareIn(w, cast.guest) / (shareIn(w, cast.guest) + shareIn(w, cast.leader));
    visit = Visit{}, plan = Plan{};
    visit.follows = staged;
}

void Composer::prepareGuest() {
    if (visit.next >= 0 && pieceBar == visit.until) relieve();
    if (!visit.ready) invite();
    for (auto* who : {&visit.voice, &visit.band}) {
        Clock& c = who->front().clock;
        // The leader's swing falls on the same subdivision, whatever it is called at the other pace.
        c.on = true;
        c.s8 = visit.pace == 1 ? spec.s8 : visit.pace > 1 ? spec.s16 : 0;
        c.s16 = visit.pace == 1 ? spec.s16 : visit.pace > 1 ? 0 : spec.s8;
        c.hum = spec.hum, c.lay = spec.lay, c.bpm = bpm * visit.pace;
    }
    if (generation >= ShareGeneration) {
        tellStory();
        // On a stage of its own the guest swings the way it is used to.
        if (plan.way == Way::Stage && plan.company != Company::Over) {
            Clock& c = visit.band[0].clock;
            c.s8 = visit.s8, c.s16 = visit.s16, c.hum = visit.hum, c.lay = visit.lay;
        }
    }
    else if (plan.sec != sec || bar < plan.from || bar >= plan.from + plan.bars) planVisit();
}

// Every piece has a leaning of its own: to talk, to blend or to hand the tune over. The other two never disappear.
std::array<float, 3> Composer::leaning() const {
    Rng r(combine(pieceSeed, hashStr("leaning")));
    std::array<float, 3> lean;
    float most = 0;
    for (float& x : lean) x = r.f(), most = std::max(most, x);
    for (float& x : lean) x = .4f + .6f * (x / most) * (x / most);
    return lean;
}

void Composer::planVisit(char stand, int most) {
    const Section& s = form[sec];
    const char l = s.letter;
    const Manner& m = mannerOf(cast.guest);
    Composer &singer = visit.voice[0], &player = visit.band[0];
    Plan p;
    p.sec = sec, p.from = bar;
    int end = (bar / 8 + 1) * 8;
    if (s.bars - end < 4) end = s.bars;
    p.bars = std::min(end, s.bars) - bar;
    if (most) p.bars = most;
    p.turn.assign((size_t)p.bars, 0);
    p.reply.assign((size_t)p.bars, {});
    chordsAt(bar), chordsAfter();                              // the leader writes the chords, whoever reads them first

    // The band plays these bars for itself, so that the guest knows where the tune breathes and who is busy.
    Visit aside;
    std::swap(visit, aside);
    Composer look(*this);
    std::swap(visit, aside);
    look.ready = {};
    std::vector<BarOut> band;
    for (int k = 0; k < p.bars; ++k) { band.push_back(look.play()); look.turnPage(); }
    std::vector<Tones> tune;
    std::vector<bool> words;                                   // somebody raps or sings
    std::vector<bool> vacant;                                  // the soloist rests and the band's own answerer would come in
    std::vector<float> sound;                                  // how much of the bar the band without its voices fills
    int sung = 0, tones = 0, often[ChanCount]{};
    float held = 0, whole = 0, height = 0, strokes = 0;
    for (auto& b : band) {
        Tones t = spoken<Tones>(b);
        words.push_back(!t.empty());
        if (t.empty()) t = upper<Tones>(b.notes, CLead);
        vacant.push_back(t.empty());
        if (t.empty()) t = upper<Tones>(b.notes, CCounter);
        if (t.empty()) vacant.back() = false;
        sound.push_back(filled(b));
        bool on[ChanCount]{};
        for (auto& n : b.notes) on[n.ch / 2] = true, strokes += n.ch / 2 >= CComp && n.ch / 2 <= CStab && n.ch / 2 != CLead;
        for (int ch = 0; ch < ChanCount; ++ch) often[ch] += on[ch];
        if (!t.empty()) ++sung, tones += (int)t.size(), height += centre(t);
        for (auto& x : t) { whole += x.dur; if (x.dur > .94f) held += x.dur; }
        tune.push_back(std::move(t));
    }
    const float sings = (float)sung / (float)p.bars, dense = sung ? (float)tones / (float)sung : 0, calm = whole > 0 ? held / whole : 0;
    if (sung) height /= (float)sung;
    auto ends = [&](int k) { return (bar + k) % 4 == 3 || k + 1 == p.bars; };
    const float room = beats > 3.4f ? 1.4f : 1.1f;
    int phrases = 0, open = 0;
    for (int k = 0; k < p.bars; ++k) if (ends(k)) ++phrases, open += beats - restsAt(tune[(size_t)k]) >= room;
    const float breath = phrases ? (float)open / (float)phrases : 0;
    std::vector<NoteOut> all;
    for (auto& b : band) all.insert(all.end(), b.notes.begin(), b.notes.end());
    p.swing = plan.swing = swingOf(all, CComp, CStab);         // its drums may well be straight under a swinging band

    // Its own tune, read once for the rhythm.
    p.letter = std::strchr("sck", l) ? m.solo : m.theme;
    if (!visit.own.count(p.letter)) {
        std::vector<Composer> hum{singer};
        const Page page = pageFor(p.letter, bar, 0, 8, 1u << RLead);
        for (int k = 0; k < 8; ++k) visit.own[p.letter].push_back(upper<Tones>(visitBar(hum, page, k).notes, CLead));
    }
    const std::vector<Tones>& own = visit.own[p.letter];
    const int singing = (int)std::count_if(own.begin(), own.end(), [](auto& x) { return x.size() > 1; });
    const bool voice = singer.slots[CLead].on, able = voice && m.sings && singing >= 3;

    Rng r(combine(combine(pieceSeed, hashStr("company")), sec * 1000 + (uint64_t)bar));
    const auto [talk, blend, relay] = leaning();

    // A habit sits well when its strokes fall on those of the band or clearly between them, not just beside them.
    if (!visit.fit.count(l)) {
        auto& fit = visit.fit[l];
        for (int i = 0; i < (int)visit.habits.size(); ++i) {
            const Habit& h = visit.habits[(size_t)i];
            fit[(size_t)i] = 0;
            if (h.chan < 0 || !player.slots[h.chan].on) continue;
            if (h.chan == CPerc && often[CPerc] && player.slots[CPerc].bank != look.slots[CPerc].bank) continue;   // one pair of hands can hold only one set
            std::vector<Composer> hands{player};
            const Page page = pageFor(h.letter, 0, 0, s.bars, roleBit(h.chan));
            int count = 0, beside = 0, lows = 0;
            float high = 0, theirs = 0;
            const int bars = std::min(4, p.bars);
            for (int k = 0; k < bars; ++k) {
                float before = -1;
                for (auto& n : visitBar(hands, page, bar + k).notes) {
                    if (n.ch / 2 != h.chan || std::fabs(n.beat - before) < .05f) continue;
                    before = n.beat;
                    ++count, high += n.key;
                    float near = 9;
                    for (auto& x : band[(size_t)k].notes) if (x.ch / 2 != CTex && x.ch / 2 <= CStab && x.ch / 2 != CLead) near = std::min(near, std::fabs(x.beat - n.beat));
                    beside += near > .055f && near < .19f;
                }
                for (auto& x : band[(size_t)k].notes) if (x.ch / 2 == CComp) theirs += x.key, ++lows;
            }
            if (!count) continue;
            const float busy = (float)count / (float)bars + strokes / (float)p.bars / 2.5f;
            float x = std::max(h.weight, .55f) * (1 - .9f * (float)beside / (float)count) * (often[h.chan] ? .85f : 1.f);
            if (h.chan != CPerc && lows && std::fabs(high / (float)count - theirs / (float)lows) < 4) x -= .1f;
            fit[(size_t)i] = std::max(0.f, x - clampf((busy - 16) * .03f, 0, .3f));
        }
    }
    float fits = 0;
    for (int i = 0; i < (int)visit.habits.size(); ++i) if (const float x = visit.fit[l][(size_t)i] * (.8f + .4f * r.f()); x > fits) fits = x, p.habit = i;

    // How well every way of playing together would work in this place of the form. A section that returns goes further
    // than the last time ...
    enum { Rests, Colours, Answers, Shadows, Fronts, Trades, Unites, Ways };
    static constexpr Way ways[Ways] = {Way::Rest, Way::Colour, Way::Answer, Way::Shadow, Way::Front, Way::Trade, Way::Together};
    static constexpr float verse[3][Ways] = {{.04f, .3f, .8f, .15f, .05f, 0, 0}, {.03f, .15f, .45f, .5f, .55f, .12f, 0}, {.05f, .1f, .35f, .45f, .7f, .25f, .1f}};
    static constexpr float chorus[3][Ways] = {{.04f, .35f, .6f, .35f, .1f, 0, .1f}, {.03f, .2f, .45f, .5f, .3f, .1f, .25f}, {.03f, .1f, .35f, .5f, .35f, .15f, .4f}};
    static constexpr float solo[3][Ways] = {{0, .05f, .15f, .12f, .7f, .5f, 0}, {0, .05f, .12f, .1f, .5f, .9f, .1f}, {0, .05f, .12f, .1f, .5f, .9f, .15f}};
    const bool last = s.peak >= .99f && bar + p.bars == s.bars, peak = l == 'b' || l == 'd';
    const int stage = std::min(2, s.turn + (bar >= 8));
    float w[Ways]{};
    auto set = [&](std::initializer_list<float> v) { std::copy(v.begin(), v.end(), w); };
    switch (l) {
    case 'i': set({.45f, .25f, 0, 0, .4f, 0, 0}); break;
    case 'c': set({.04f, .15f, .15f, .2f, .8f, .15f, 0}); break;
    case 'k': set({.08f, .35f, .15f, .15f, .6f, 0, 0}); break;
    case 'u': set({.4f, .6f, 0, 0, 0, 0, 0}); break;
    case 'o': set({.15f, .3f, .5f, .2f, .1f, 0, .1f}); break;
    case 'e': set({.4f, 0, 0, 0, 0, 0, .6f}); break;
    case 's': std::copy_n(solo[stage], (int)Ways, w); break;
    default: std::copy_n((peak ? chorus : verse)[stage], (int)Ways, w);
    }
    if (last) set({0, .05f, .12f, .3f, .1f, .05f, 1.f});
    // ... how much room there is, what this piece leans to, whose turn it is and what came just before.
    const float goal = .16f + .34f * cast.share;
    const float need = clamp01((goal * (visit.passed + (float)p.bars) - visit.given) / (float)p.bars);
    w[Answers] *= sings > .3f && voice ? (.5f + .5f * breath) * clamp01(1.5f - dense / 12) * talk * (.8f + .4f * need) : 0;
    w[Shadows] *= sings > .5f && voice ? clamp01((10 - dense) / 5) * (.6f + .6f * calm) * blend : 0;
    w[Unites] *= sings > .5f && voice ? clamp01((11.5f - dense) / 4) * blend : 0;
    w[Trades] *= sings > .5f && able && p.bars >= 4 ? talk * (.6f + .8f * need) : 0;
    w[Fronts] *= able ? relay * (.35f + 1.3f * need) * (sings < .25f ? 2.2f : 1.f) : 0;
    w[Colours] *= clamp01(1.2f * fits) * blend * (1.2f - .4f * need);
    w[Rests] *= visit.heard ? 1.2f - need : l == 'i' ? 1.f : .1f;
    for (int i = 0; i < Ways; ++i) {
        const auto before = visit.course.find(l);
        if (bar == 0 && before != visit.course.end() && before->second == ways[i]) w[i] *= 1.4f;      // one recognises where one is
        else if (ways[i] == visit.last) w[i] *= bar > 0 && ways[i] == Way::Trade ? 2.f : .45f;
    }
    // Nobody plays a solo over somebody who speaks. What is left are the answers in the pauses and the colour below.
    if (std::count(words.begin(), words.end(), true) * 3 > p.bars) {
        w[Shadows] = w[Fronts] = w[Trades] = w[Unites] = 0;
        if (const Turn* t = turnIn(pieceBar); t && t->who) w[Answers] = 0;                             // it is the guest who speaks
        w[Rests] += .05f;
    }
    if (stand == 'l') {                                        // it plays along with the band, more or less of it
        w[Fronts] = w[Trades] = 0;
        w[Colours] *= .5f + 1.1f * visit.along, w[Answers] *= .5f + 1.1f * visit.along;
        w[Rests] = visit.along > .8f ? 0.f : (w[Rests] + .08f) * 2.6f * (1 - visit.along);
    } else if (stand == 't') {                                 // both bands at once
        const bool doubles = sings > .5f && voice, leads = able && !doubles;
        std::fill_n(w, (int)Ways, 0.f);
        w[doubles ? Unites : leads ? Fronts : Colours] = 1;
        if (doubles && dense < 9) w[Shadows] = .45f * blend;
    }
    if (kWay) for (int i = 0; i < Ways; ++i) w[i] = (char)ways[i] == kWay ? 1.f : 0.f;
    float sum = 0;
    for (float x : w) sum += x;
    int pick = Colours;
    if (sum > 0) { float x = r.f() * sum; for (pick = 0; pick < Ways - 1 && (x -= w[pick]) > 0;) ++pick; }
    if (sum <= 0 || (pick == Colours && p.habit < 0)) pick = p.habit >= 0 ? Colours : Rests;
    p.way = ways[pick];

    // The habit joins in under the voice when it fits, more often the further the piece has come.
    if (p.way != Way::Colour) {
        float odds = p.way == Way::Rest || fits < .25f ? 0.f : p.way == Way::Front ? .65f : p.way == Way::Together ? .75f : p.way == Way::Trade ? .45f : .35f;
        odds *= (.6f + .5f * blend + .15f * (float)stage) * (visit.stated ? 1.f : .5f);
        if (stand && fits > .12f) odds = stand == 't' ? 1.f : std::max(odds, .85f * visit.along);
        const bool goesOn = odds > 0 && visit.inside && bar > 0;
        if (!goesOn && !r.chance(odds)) p.habit = -1;
    }
    // Where nobody drums, a guest who does may bring its beat. Where somebody does, a genre known by its beat can carry
    // one whole section on its own rhythm section, once, never the first statement and never the finale.
    const bool drums = often[CKick] + often[CSnare] + often[CHats] > 0;
    if (bar > 0) p.beat = plan.beat && plan.sec == sec, p.bass = p.beat && plan.bass;
    else if (metre == 4 && m.kit > -90 && visit.stated && p.way != Way::Rest) {
        if (!drums) {
            p.beat = std::strchr("abdksp", l) && r.chance((m.beat ? .75f : .35f) * (peak || s.turn ? 1.f : .5f));
            if (stand == 't') p.beat = true;
            p.bass = p.beat && !often[CBass];
        } else if (!stand && m.beat && visit.pace == 1 && !visit.takeovers && !last && (l == 'c' || l == 'k' || (s.turn && (peak || l == 'a'))) &&
                   std::fabs(std::log2(spec.bpm / book()[(size_t)cast.guest].bpm)) < .28f) {
            p.beat = p.bass = r.chance(.06f + .34f * cast.share);
            visit.takeovers += p.beat;
        }
    }

    p.below = !sung || !voice || (float)(patches()[(size_t)singer.slots[CLead].patch].lo + patches()[(size_t)singer.slots[CLead].patch].hi) / 2 < height + 5;
    if (p.way == Way::Front) {
        p.phrase = 8 * (visit.fronts++ % 2);
        // Over a groove without a tune the guest leaves pauses, too.
        static constexpr const char* pauses[] = {"11110000", "11011100", "11101110", "00111111"};
        const char* pattern = pauses[r.i(4)];
        for (int k = 0; k < p.bars; ++k) p.turn[(size_t)k] = sings >= .25f || std::strchr("cs", l) ? 1 : pattern[k % 8] - '0';
    } else if (p.way == Way::Trade) {
        // Four bars each, then two: the closer to the end, the shorter the turns, and the last ones together.
        const bool on = bar > 0 && visit.last == Way::Trade;
        const int step = on || p.bars < 8 ? 2 : 4;
        for (int k = 0; k < p.bars; ++k) p.turn[(size_t)k] = k / step % 2;
        if (on && bar + p.bars == s.bars) for (int k = std::max(0, p.bars - 2); k < p.bars; ++k) p.turn[(size_t)k] = 2;
    } else if (p.way == Way::Together) {
        for (int& t : p.turn) t = 2;
        p.thirds = blend > .7f && dense < 7;
    }
    for (int k = 0; k < p.bars && p.way != Way::Rest && p.way != Way::Colour && p.way != Way::Together; ++k) {
        const Tones& t = tune[(size_t)k];
        const bool open = t.empty() || vacant[(size_t)k];
        const float free = open ? beats : beats - restsAt(t);
        if (p.way == Way::Answer) {
            const bool soon = !ends(k) && (bar + k) % 2 == 1 && free >= 2 && stage > 0 && talk > .7f;
            if (!ends(k) && !soon && !(open && k && p.reply[(size_t)k - 1].at < 0)) continue;
        } else if (!vacant[(size_t)k] || (p.way == Way::Front && !p.turn[(size_t)k])) continue;   // whatever else it does, it takes the answerer's place
        if (words[(size_t)k] && free < room) continue;         // a tune can be cut short, a sentence cannot
        Reply& x = p.reply[(size_t)k];
        if (open) x.at = 0;
        else if (free >= room) x.at = std::min(std::ceil((restsAt(t) + .12f) * 2) / 2, beats - 1.f);
        else x.at = beats > 3.4f ? 2.f : beats / 2, x.cut = true;
        // The end of its own theme, if it has something to say in that place. Otherwise it repeats the call.
        float best = -9;
        for (int q = 0; q < 8 && able; ++q) {
            int count = 0;
            float first = 9;
            for (auto& y : own[(size_t)q]) if (y.at >= x.at - .02f) ++count, first = std::min(first, y.at);
            if (count < 2) continue;
            const float score = -std::fabs((float)count - 1.6f * (beats - x.at)) + (q % 4 == 3 ? .8f : 0.f) + (first < x.at + .55f ? .5f : 0.f) + (q / 4 == (bar + k) / 4 % 2 ? .3f : 0.f);
            if (score > best) best = score, x.phrase = q;
        }
    }
    // Stop time: the band falls silent on purpose and leaves the soloist alone. So does everything else the guest plays.
    const bool full = *std::max_element(sound.begin(), sound.end()) > .75f;
    for (int k = 0; k < p.bars; ++k) p.stops.push_back(full && sound[(size_t)k] < .45f && !tune[(size_t)k].empty());
    if (p.way == Way::Front || p.way == Way::Trade) p.tune = pageFor(p.letter, bar, p.phrase, p.phrase + std::max(8, p.bars), 1u << RLead);

    // The leader's extra players leave room when somebody else fills it.
    auto rest = [&](int ch) { p.rests[ch] = true; };
    if (p.way != Way::Rest && p.way != Way::Colour) rest(CCounter);
    if (p.habit >= 0) {
        const int from = visit.habits[(size_t)p.habit].chan;
        if (from == CPad) rest(CPad);
        if (from == CArp) rest(CArp);
        if (from == CStab || from == CComp || from == CComp2) rest(CStab);
        int layers = 2;
        for (int ch : {CBass, CComp, CComp2, CPad, CArp, CStab}) layers += often[ch] * 3 > p.bars && !p.rests[ch];
        for (int ch : {CStab, CComp2, CArp, CPad}) if (layers > (peak ? 6 : 5) && often[ch] * 3 > p.bars && !p.rests[ch]) rest(ch), --layers;
        // It sits on a chair nobody of the band needs.
        p.lift = from;
        if (from != CPerc) {
            p.lift = -1;
            for (int ch : {from == CComp ? (int)CComp2 : from, (int)CStab, (int)CArp, (int)CComp2, (int)CPad}) if (p.lift < 0 && (!often[ch] || p.rests[ch])) p.lift = ch;
            if (p.lift < 0) p.lift = CComp2, rest(CComp2);
        }
    }
    if (stand && p.habit >= 0 && (stand == 't' || (visit.along > .8f && blend > .6f))) {
        // Both bands at once: another of its players joins in where a chair is free.
        float best = .22f;
        for (int i = 0; i < (int)visit.habits.size(); ++i) {
            const int from = visit.habits[(size_t)i].chan;
            const float x = visit.fit[l][(size_t)i] * (.8f + .4f * r.f());
            if (i == p.habit || from == CPerc || x <= best) continue;
            for (int ch : {from, (int)CStab, (int)CArp, (int)CPad, (int)CComp2})
                if (ch != p.lift && ch != CComp && (!often[ch] || p.rests[ch])) { best = x, p.also = i, p.aside = ch; break; }
        }
    }
    if (p.beat && drums) rest(CPerc);
    if (p.habit >= 0 || p.beat) {
        const int from = p.habit >= 0 ? visit.habits[(size_t)p.habit].chan : -1;
        const char letter = p.habit >= 0 ? visit.habits[(size_t)p.habit].letter : m.theme;
        p.band = bar > 0 && plan.sec == sec && !plan.band.chords.empty() && plan.band.letter == letter ? plan.band : pageFor(letter, 0, 0, s.bars, 0);
        p.band.needs = roleBit(from) | (p.also >= 0 ? roleBit(visit.habits[(size_t)p.also].chan) : 0) | (p.beat ? rhythmSection : 0);
    }

    static constexpr float worth[Ways] = {0, .1f, .35f, .3f, 1, .5f, .5f}, heard[Ways] = {0, .16f, .16f, .2f, .4f, .4f, .36f};
    visit.given += (stand ? heard : worth)[pick] * (float)p.bars;
    visit.passed += (float)p.bars;
    if (p.way != Way::Rest) visit.heard = true;
    if (std::strchr("abdp", l)) visit.stated = true;
    visit.last = p.way;
    if (bar == 0) visit.course[l] = p.way;
    visit.inside = p.habit >= 0;
    plan = std::move(p);
}

namespace {
// A second voice by the book: it moves where the tune holds, keeps to the notes that tell one chord from the next,
// goes against the tune rather than along with it and never crosses it.
template<class Tones> Tones shadow(const Tones& tune, const std::vector<NoteOut>& band, const std::vector<std::pair<float, Chord>>& chords, uint16_t key, float beats, bool below, bool inside, int lo, int hi, int& last, int& above) {
    std::vector<float> posts{0};
    if (beats > 3.4f) posts.push_back(2);
    for (auto& [at, c] : chords) if (std::none_of(posts.begin(), posts.end(), [&, at = at](float x) { return std::fabs(x - at) < .3f; })) posts.push_back(at);
    std::sort(posts.begin(), posts.end());
    Tones l;
    for (size_t i = 0; i < posts.size(); ++i) {
        const float at = posts[i], end = i + 1 < posts.size() ? posts[i + 1] : beats;
        const typename Tones::value_type* now = nullptr;
        for (auto& t : tune) if (t.at < at + .4f && t.at + t.dur > at - .1f) now = &t;
        if (!now) for (auto& t : tune) if (!now && t.at > at) now = &t;
        const int top = now ? now->key : above ? above : (lo + hi) / 2 + 7;
        Chord c = chords.front().second;
        for (auto& [x, y] : chords) if (at >= x - .01f) c = y;
        float least = 1e9f;
        int best = -1;
        for (int k = lo; k <= hi; ++k) {
            if (!c.has(k) || (below ? k > top - 3 : k < top + 3)) continue;
            const int gap = std::abs(top - k) % 12, pc = mod(k - c.root, 12);
            float cost = .06f * (float)std::abs(k - (below ? std::max((lo + hi) / 2, top - 10) : std::min((lo + hi) / 2 + 5, top + 10)));
            if (last) cost += .55f * (float)std::abs(k - last) + (k == last ? .5f : 0.f);
            cost += gap == 3 || gap == 4 || gap == 8 || gap == 9 ? 0.f : gap == 7 || gap == 5 ? 1.f : gap == 0 ? 2.2f : 1.6f;
            if (pc != mod(c.third, 12) && !(c.seventh > 0 && pc == mod(c.seventh, 12))) cost += .7f;
            for (auto& n : band) {
                const int near = std::abs((int)std::lround(n.key) - k);
                if (n.ch / 2 > CBass && n.ch / 2 <= CStab && (near == 1 || near == 13) && std::min(n.beat + n.dur, end) - std::max(n.beat, at) > .2f) { cost += 2.5f; break; }
            }
            if (last && above) {
                const int a = top - above, b = k - last;
                if (a * b > 0) cost += gap == 0 || gap == 7 ? 4.f : 1.f;
            }
            if (cost < least) least = cost, best = k;
        }
        if (best < 0) continue;
        const bool holds = !now || now->at + now->dur > at + 1.3f;
        const float length = end - at;
        if (holds && length > 1.6f) {
            // The tune stands still, so this voice walks on to where it is going.
            const int way = below ? (best - 7 > lo ? -1 : 1) : inside && best + 5 > hi ? -1 : 1;
            l.push_back({at, length / 2, best, .62f});
            l.push_back({at + length / 2, length / 4, stepInMask(best, chordScale(key, c), way), .56f});
            l.push_back({at + length * .75f, length / 4, nearestInMask(stepInMask(best, chordScale(key, c), 2 * way), c.mask()), .58f});
        } else l.push_back({at, length, best, .62f});
        last = l.back().key, above = top;
    }
    return l;
}
}  // namespace

// An instrument that is not here yet keeps its player waiting, not the band. A player who rests in this bar is not missed, though:
// then the bar has to be the same as with everybody here, because its instruments were chosen that way (openingBanks).
bool Composer::joinEarly(BarOut& o) {
    auto away = [&](int from) { const ChannelSet& d = visit.desk[from]; return d.patch >= 0 && !d.bank.empty() && !ready(d.bank); };
    bool late = away(CLead) || (plan.habit >= 0 && away(visit.habits[(size_t)plan.habit].chan));
    if (plan.beat) for (int ch : {CKick, CSnare, CHats, CCym, CPerc, CBass}) late |= away(ch);
    if (plan.also >= 0) late |= away(visit.habits[(size_t)plan.also].chan);
    if (plan.way == Way::Stage) for (int ch = 0; ch < ChanCount; ++ch) if (onStage(ch)) late |= away(ch);
    if (!late) return false;
    Composer before(*this);
    BarOut all = o;
    ready = {};
    join(all);
    const bool missed = std::any_of(all.notes.begin(), all.notes.end(), [&](const NoteOut& n) {
        const Seat& seat = seats[n.ch / 2];
        return n.guest && seat.taken && !seat.bank.empty() && !before.ready(seat.bank);
    });
    if (missed) { *this = std::move(before); return false; }
    ready = std::move(before.ready);
    o = std::move(all);
    return true;
}

void Composer::join(BarOut& o) {
    if (generation < GuestGeneration) return;
    if (cast.guest >= 0 && ready && joinEarly(o)) return;
    // Remember how the band's own players are set up, somebody may borrow their chair.
    for (auto& s : o.sets) seats[s.ch / 2].own = s;
    for (auto& a : o.autos) if (a.kind == AutoKind::Gain) seats[a.chan].own.gain = a.value;
    for (int ch = 0; ch < ChanCount; ++ch) {
        if (!seats[ch].taken || seats[ch].side != slots[ch].side) continue;
        slots[ch].side ^= 1;
        for (auto& n : o.notes) if (n.ch / 2 == ch) n.ch = ch * 2 + slots[ch].side;
        for (auto& s : o.sets) if (s.ch / 2 == ch) s.ch = ch * 2 + slots[ch].side;
    }
    if (cast.guest < 0) { for (int ch = 0; ch < ChanCount; ++ch) release(o, ch); return; }

    const Manner &m = mannerOf(cast.guest), &host = mannerOf(cast.leader);
    Composer &singer = visit.voice[0], &player = visit.band[0];
    const Section& s = form[sec];
    const int k = bar - plan.from;
    auto leave = [&](int ch, float from = -1) { std::erase_if(o.notes, [&](const NoteOut& n) { return n.ch / 2 == ch && n.beat >= from - .02f; }); };
    auto plays = [&](int ch) { return std::any_of(o.notes.begin(), o.notes.end(), [&](auto& n) { return n.ch / 2 == ch; }); };
    const Tones tune = plays(CVoice) ? spoken<Tones>(o) : upper<Tones>(o.notes, plays(CLead) ? CLead : CCounter);
    const uint16_t scale = keyMask(material(s.letter).mode);
    const BarChords& chords = chordsAt(bar);
    // Everybody breathes with the leader's drummer.
    singer.clock.pulse = player.clock.pulse = plays(CKick) ? slots[CKick].bank.starts_with("syn:") ? 1 : 0 : plays(CBass) ? 0 : 2;
    if (plan.way == Way::Stage && plan.company != Company::Over)
        player.clock.pulse = plan.company == Company::Alone ? 2 : player.slots[CKick].bank.starts_with("syn:") ? 1 : 0;

    BarOut g;                                                  // everything the guest plays, on the channels of its own band
    g.bpm = o.bpm, g.beats = o.beats, g.info = o.info;
    auto bring = [&](const BarOut& part, int ch, float from = -1) {
        for (auto& n : part.notes) if (n.ch / 2 == ch && n.beat >= from - .02f) g.notes.push_back(n);
        for (auto& a : part.autos) if (a.chan == ch && a.kind != AutoKind::Gain) g.autos.push_back(a);
        for (auto& x : part.sets) if (x.ch / 2 == ch) visit.desk[ch] = x;
        g.mix.echoSend[ch] = part.mix.echoSend[ch];
    };
    // Tones chosen here, played by the guest's soloist.
    Tones said;
    auto say = [&](Tone t, float level) { if (t.at < beats - .05f) t.vel *= level, said.push_back(t); };
    const Patch& horn = patches()[(size_t)std::max(0, singer.slots[CLead].patch)];
    const int lo = std::max(horn.lo, 48), hi = std::max(lo + 14, std::min(horn.hi, 88));

    auto together = [&](bool thirds) {
        int shift = 0;
        const float middle = (float)(lo + hi) / 2, at = centre(tune);
        for (int x : {-12, 12, 0, -24, 24}) if (std::fabs(at + (float)x - middle) < std::fabs(at + (float)shift - middle) - 3) shift = x;
        for (auto& t : tune) {
            if (t.dur < .2f && tune.size() > 8) continue;
            Tone x = t;
            x.key += shift;
            if (thirds) {
                const Chord c = chordAt(chords, t.at);
                int below = stepInMask(x.key, chordScale(scale, c), -2);
                if (!c.has(below) || t.dur > .7f) below = nearestInMask(below, c.mask());
                if (x.key - below < 3) below = stepInMask(x.key, c.mask(), -1);
                x.key = below;
            }
            while (x.key > horn.hi) x.key -= 12;
            while (x.key < horn.lo) x.key += 12;
            say(x, .9f);
        }
    };
    auto here = [&](int from) { const ChannelSet& d = visit.desk[from]; return d.patch >= 0 && (!ready || d.bank.empty() || ready(d.bank)); };
    const bool voiced = here(CLead), handy = plan.habit < 0 || here(visit.habits[(size_t)plan.habit].chan);
    // On the stage it is a whole band. Half of it would be a hole, so until everybody is here the leader plays on.
    int chairs = 0, there = 0;
    const bool booked = plan.way == Way::Stage;
    auto comes = [&](int from) { return booked && onStage(from) && (plan.company == Company::Whole || from > (plan.company == Company::Over ? CBass : CPerc)); };
    for (int ch = 0; ch < ChanCount; ++ch) if (comes(ch)) ++chairs, there += here(ch);
    const bool stage = booked && there * 4 >= chairs * 3 && (voiced || !player.slots[CLead].on);
    const Way way = booked ? stage ? Way::Stage : Way::Rest : voiced ? plan.way : plan.habit >= 0 ? Way::Colour : Way::Rest;
    bool front = false;
    const int turn = plan.turn[(size_t)k];
    const Reply& reply = plan.reply[(size_t)k];
    auto answer = [&] {
        const Reply& x = reply;
        if (x.cut) {
            leave(CLead, x.at), leave(CCounter, x.at);
            for (auto& n : o.notes) if (n.ch / 2 == CLead || n.ch / 2 == CCounter) n.dur = std::min(n.dur, std::max(.1f, x.at - n.beat + .1f));
        }
        if (x.phrase >= 0) bring(visitBar(visit.voice, pageFor(plan.letter, bar, x.phrase, 8, 1u << RLead), x.phrase), CLead, x.at);
        if (upper<Tones>(g.notes, CLead).size() < 2) {
            // The call again, turned upside down, and home.
            g.notes.clear();
            Tones call = tune;
            if (call.size() < 2) call = {{0, .5f, 67, .8f}, {.5f, .5f, 69, .75f}, {1, 1, 71, .8f}};
            int at = nearestInMask((lo + hi) / 2, chordAt(chords, x.at).mask());
            const float start = call.front().at, window = beats - x.at - .2f;
            for (size_t i = 0; i < call.size() && said.size() < 6; ++i) {
                const float when = call[i].at - start;
                if (when > window - .2f) break;
                if (i) at = stepInMask(at, chordScale(scale, chordAt(chords, x.at + when)), call[i].key > call[i - 1].key ? -1 : call[i].key < call[i - 1].key ? 1 : 0);
                at = std::clamp(at, lo, hi);
                say({x.at + when, std::min(call[i].dur, window - when), at, call[i].vel}, 1);
            }
            if (!said.empty()) {
                said.back().key = nearestInMask(said.back().key, chordAt(chords, said.back().at).mask());
                said.back().dur = std::max(said.back().dur, std::min(1.f, beats - said.back().at - .1f));
            }
        }
        for (auto& n : g.notes) n.dur = std::min(n.dur, std::max(.12f, beats - n.beat - .06f));
        front = true;
    };
    switch (way) {
    case Way::Stage: {
        const bool own = plan.company != Company::Over, theme = plan.theme && tune.size() > 1 && voiced;
        BarOut part = visitBar(visit.band, plan.band, plan.phrase + k, own);
        if (plays(CVoice)) makeRoom(part.notes, spokenIn(), player.slots[CLead].patch, true);      // his own band listens to him, too
        for (int ch = 0; ch < ChanCount; ++ch) if (comes(ch) && here(ch) && !(theme && ch == CLead)) bring(part, ch);
        if (theme) together(false);
        // A lonely chord is no stage. Where the guest leaves the bar almost empty the band's rhythm carries it on.
        std::vector<std::pair<float, float>> sounds{{0, visit.staged == pieceBar - 1 ? visit.rings : 0}};
        for (auto& n : g.notes) sounds.push_back({std::max(0.f, n.beat), n.beat + std::max(n.dur, n.ch / 2 <= CPerc ? .3f : .1f)});
        for (auto& t : said) sounds.push_back({t.at, t.at + t.dur});
        std::sort(sounds.begin(), sounds.end());
        float covers = 0, to = 0;
        for (auto& [a, e] : sounds) if (const float from = std::max(a, to), end = std::min(e, beats); end > from) covers += end - from, to = end;
        const bool thin = own && covers < .45f * beats;
        visit.rings = 0;
        for (auto& x : sounds) visit.rings = std::max(visit.rings, x.second - beats);
        if (own) {
            const float level_ = o.mix.level;
            const bool levelled = o.mix.levelled;
            o.mix = part.mix;
            o.mix.level = level_, o.mix.levelled = levelled, o.mix.stage = 1u | (uint32_t)combine(pieceSeed, (uint64_t)cast.guest);
            std::fill_n(o.mix.echoSend, ChanCount, 0.f);
        }
        // The band stops on the first beat and its drummer counts it back in. Over its beat the others just lay out.
        const bool enters = plan.enters && !k, leaves = plan.leaves && k + 1 == plan.bars;
        const float call = beats - (bpm > 150 ? 2.f : 1.f) - .02f;
        std::erase_if(o.notes, [&](NoteOut& n) {
            const int ch = n.ch / 2;
            if (ch == CTex || ch == CVoice) return false;
            if (!own && (ch <= CBass || ch == CTimp)) return false;
            if (thin && (ch <= CBass || ch == CPad)) return false;
            if (enters && n.beat < .06f && ch <= CStab && ch != CLead && ch != CCounter) { n.dur = std::min(n.dur, 1.f); return false; }
            return !(leaves && ch <= CPerc && n.beat >= call);
        });
        // A drummer used to a wall of guitars plays under a piano with half the force and without the second pedal.
        if (!own && !host.beat && host.kit - host.band > -8) {
            std::erase_if(o.notes, [&](const NoteOut& n) {
                const float x = n.beat * 2 - std::round(n.beat * 2);
                return !(leaves && n.beat >= call) && ((n.ch / 2 == CKick && std::fabs(x) > .1f) || (n.ch / 2 == CCym && (int)n.key == Crash && !(enters && n.beat < .1f)));
            });
            for (auto& n : o.notes) if (!(leaves && n.beat >= call)) n.vel *= n.ch / 2 <= CPerc ? .58f : n.ch / 2 == CBass ? .72f : 1.f;
        }
        if (own && leaves && plays(CSnare)) std::erase_if(g.notes, [&](const NoteOut& n) { return n.ch / 2 <= CPerc && n.beat >= call; });
        front = true;
        visit.staged = pieceBar;
        break;
    }
    case Way::Front:
    case Way::Trade:
        if (turn == 1) {
            bring(visitBar(visit.voice, plan.tune, plan.phrase + k), CLead);
            const Tones mine = upper<Tones>(g.notes, CLead);
            // A break belongs to whoever has something to say in it.
            float says = 0;
            for (auto& t : mine) says += t.dur;
            if (mine.empty() || (plan.stops[(size_t)k] && says < .35f * beats)) {
                if (reply.at >= 0) { g.notes.clear(), answer(); break; }
                if (!tune.empty() && (way == Way::Front || !mine.empty())) { g.notes.clear(); break; }
            }
            // At the end of the phrase the band's own soloist may answer back.
            const float free = restsAt(mine);
            const bool back = plan.way == Way::Front && bar % 4 == 3 && beats - free >= 1.2f && s.turn + bar / 8 > 0;
            front = true;
            std::erase_if(o.notes, [&](const NoteOut& n) { return (n.ch / 2 == CLead || n.ch / 2 == CCounter) && (!back || n.beat < free + .15f); });
        } else if (turn == 2) together(false);
        else if (reply.at >= 0) answer();
        break;
    case Way::Together: together(plan.thirds && k * 2 >= plan.bars); break;
    case Way::Answer:
        if (reply.at >= 0) answer();
        break;
    case Way::Shadow:
        if (reply.at >= 0) answer();
        else for (auto& t : shadow(tune, o.notes, chords, scale, beats, plan.below, generation >= ShareGeneration, lo, hi, visit.lastTone, visit.lastAbove)) say(t, 1);
        break;
    default: break;
    }
    if (!said.empty() && singer.slots[CLead].on) {
        BarOut own;
        own.bpm = o.bpm, own.beats = beats, own.info = o.info;
        singer.bpm = bpm;
        for (auto& t : said) {
            const size_t before = own.notes.size();
            singer.note(own, CLead, t.at, std::max(.1f, t.dur), (float)t.key, clampf(t.vel, .1f, 1.f));
            if (own.notes.size() > before) own.notes.back().beat = t.at, own.notes.back().dur = std::max(.1f, t.dur);   // the tune it was made from already swings
        }
        for (int& x : own.info.patch) x = -1;
        own.info.patch[CLead] = singer.slots[CLead].patch;
        singer.interpret(own);
        for (auto& n : own.notes) g.notes.push_back(n);
    }

    // Nobody plays a tune over somebody's words, the guest neither.
    if (plays(CVoice)) {
        makeRoom(g.notes, spokenIn(), player.slots[CLead].patch, true);
        front &= stage || std::any_of(g.notes.begin(), g.notes.end(), [](const NoteOut& n) { return n.ch / 2 == CLead; });
    }

    // Its habit, and its beat.
    const int habit = !booked && plan.habit >= 0 && handy && !plan.stops[(size_t)k] && (way != Way::Trade || turn > 0) ? visit.habits[(size_t)plan.habit].chan : -1;
    const int also = habit >= 0 && plan.also >= 0 && here(visit.habits[(size_t)plan.also].chan) ? visit.habits[(size_t)plan.also].chan : -1;
    const bool beatNow = !booked && plan.beat && metre == 4 && here(CKick) && here(CSnare) && here(CHats) && (!plan.bass || here(CBass));
    if (habit >= 0 || beatNow) {
        const BarOut part = visitBar(visit.band, plan.band, bar);
        for (const int who : {habit, also}) {
            if (who < 0) continue;
            bring(part, who);
            // There is one bass player.
            std::erase_if(g.notes, [&](const NoteOut& n) { return n.ch / 2 == who && who != CPerc && n.key < 48; });
            // A stroke just beside one of the band's lands with it.
            for (auto& n : g.notes) {
                if (n.ch / 2 != who) continue;
                float near = 9;
                for (auto& x : o.notes) if (x.ch / 2 <= CStab && x.ch / 2 != CLead && std::fabs(x.beat - n.beat) < std::fabs(near)) near = x.beat - n.beat;
                if (std::fabs(near) > .055f && std::fabs(near) < .14f) n.beat += near;
            }
        }
        if (beatNow) {
            for (int ch : {CKick, CSnare, CHats, CCym}) bring(part, ch), leave(ch);
            if (plan.bass) bring(part, CBass), leave(CBass);
            if (habit != CPerc && player.slots[CPerc].bank == slots[CPerc].bank) bring(part, CPerc);
        }
    }

    // In the guest's pauses the band's answerer may answer.
    if (voiced && handy && !booked) for (int ch = 0; ch < ChanCount; ++ch) if (plan.rests[ch] && (ch != CCounter || way != Way::Front || turn)) leave(ch);

    // The guest reads somebody else's chords. A long note right above a chord tone leans on it, so it settles.
    for (auto& n : g.notes) {
        if (n.ch / 2 != CLead || n.dur < .45f) continue;
        const Chord c = chordAt(chords, n.beat);
        const int key_ = (int)std::lround(n.key);
        if (!c.has(key_) && (c.has(key_ - 1) || n.dur > .95f)) n.key = (float)nearestInMask(key_, c.mask());
    }
    // Whoever has the tune is right. Others step aside when they would rub against it.
    auto rubs = [](const NoteOut& a, const NoteOut& b) {
        const int gap = std::abs((int)std::lround(a.key - b.key));
        return (gap == 1 || gap == 13) && std::min(a.beat + a.dur, b.beat + b.dur) - std::max(a.beat, b.beat) > .16f;
    };
    if (!stage) for (auto& a : g.notes) {
        const int ch = a.ch / 2;
        if (ch == CLead) {
            if (front) std::erase_if(o.notes, [&](const NoteOut& b) { return b.ch / 2 > CBass && b.ch / 2 <= CStab && b.ch / 2 != CLead && rubs(a, b); });
        }
        else if (ch > CBass && ch <= CStab)
            if (std::any_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& b) { return b.ch / 2 >= CBass && b.ch / 2 <= CStab && rubs(a, b); }) ||
                std::any_of(g.notes.begin(), g.notes.end(), [&](const NoteOut& b) { return b.ch / 2 == CLead && rubs(a, b); })) a.vel = 0;
    }
    std::erase_if(g.notes, [](const NoteOut& n) { return n.vel <= 0; });
    if (generation >= ShareGeneration) for (auto& n : g.notes) {
        const int ch = n.ch / 2, own = ch > CPerc && ch <= CStab ? visit.desk[ch].patch : -1;
        if (own < 0) continue;
        const Patch& p = patches()[(size_t)own];               // in somebody else's key a part may run off its instrument
        while (n.key > (float)p.hi + .5f && n.key - 12 >= (float)p.lo - .5f) n.key -= 12;
        while (n.key < (float)p.lo - .5f && n.key + 12 <= (float)p.hi + .5f) n.key += 12;
    }

    // Chairs and levels. In front the guest is heard a little better than the band's own soloist, beside it less.
    const float band = host.band;
    // Every genre has its own distance to full loudness. The guest plays through the leader's, so it brings the difference along.
    const float lift = generation >= ShareGeneration ? book()[(size_t)cast.guest].level - o.mix.level : 0.f, same = host.band - m.band + lift;
    const float level = clampf(host.lead < -90 ? band - 6 : host.lead + 1.2f, band - 6.5f, band - 4.5f) -
        (way == Way::Shadow ? 5.f : way == Way::Together || turn == 2 ? 3.f : way == Way::Answer ? .5f : 0.f);
    const float voice = booked || !singer.slots[CLead].on ? -30.f : generation >= ShareGeneration ?
        clampf(level - loudnessOf(singer.slots[CLead].patch, visit.own.at(plan.letter)) - .6f * (o.mix.level - 5.2f), -20, 11) :
        clampf(level - loudnessOf(singer.slots[CLead].patch, visit.own.at(plan.letter)), -20, 8);
    int place[ChanCount];
    std::fill(std::begin(place), std::end(place), -1);
    const bool speaks = way != Way::Rest && way != Way::Colour;
    bool wanted[ChanCount]{};
    if (stage) for (int ch = 0; ch < ChanCount; ++ch) if (comes(ch)) place[ch] = ch == CLead ? (int)CCounter : ch == CCounter ? (int)CLead : ch, wanted[place[ch]] = true;
    if (speaks) wanted[CCounter] = true, place[CLead] = CCounter;
    if (!booked && plan.habit >= 0 && handy) {
        const int from = visit.habits[(size_t)plan.habit].chan;
        place[from] = plan.lift;
        if (from != CPerc || player.slots[CPerc].bank != slots[CPerc].bank || !slots[CPerc].on) wanted[plan.lift] = true;
        if (plan.also >= 0) place[visit.habits[(size_t)plan.also].chan] = plan.aside, wanted[plan.aside] = true;
    }
    if (beatNow) {
        for (int ch : {CKick, CSnare, CHats, CCym}) place[ch] = ch, wanted[ch] = true;
        if (plan.bass) place[CBass] = CBass, wanted[CBass] = true;
        if (place[CPerc] < 0) place[CPerc] = CPerc;
    }
    for (int from = 0; from < ChanCount; ++from) {
        const int ch = place[from];
        if (ch >= 0 && wanted[ch] && !here(from)) wanted[ch] = false, place[from] = -1;
    }
    for (int ch = 0; ch < ChanCount; ++ch) if (!wanted[ch]) release(o, ch);
    std::erase_if(o.sets, [&](const ChannelSet& x) { return wanted[x.ch / 2]; });
    std::erase_if(o.autos, [&](const Auto& a) { return wanted[a.chan]; });
    for (int from = 0; from < ChanCount; ++from) {
        const int ch = place[from];
        if (ch < 0 || !wanted[ch]) continue;
        if (stage) {                                           // its own balance, as loud as the band it stands in for
            const bool returns = std::any_of(o.notes.begin(), o.notes.end(), [&](const NoteOut& n) { return n.ch / 2 == ch; });
            take(o, ch, from, visit.desk[from].gain + same - (plan.company == Company::Alone ? 1.f : 0.f), false);
            if (returns && !(plan.enters && !k)) {             // the leader's drummer is back a beat before the others
                ChannelSet s_ = seats[ch].own;
                s_.ch = ch * 2 + slots[ch].side, s_.gain = slots[ch].gain;
                o.sets.push_back(s_), seats[ch].back = true;
            }
            continue;
        }
        leave(ch);
        const float kit = host.kit < -90 ? band - 8 : .5f * (host.kit + m.kit + same - lift);
        take(o, ch, from, from == CLead ? voice : visit.desk[from].gain + (from <= CCym ? clampf(kit - m.kit, -10, 6) + lift : from == CBass ? same : same + (speaks && !front ? -3.f : -1.5f)), from == CLead);
    }
    for (auto n : g.notes) {
        const int ch = place[n.ch / 2];
        if (ch < 0) continue;
        if (!wanted[ch]) n.vel *= .85f;                        // two percussionists at one table
        n.ch = ch * 2 + sideNow(ch);
        n.guest = true;
        o.notes.push_back(n);
    }
    for (auto a : g.autos) if (const int ch = place[a.chan]; ch >= 0 && wanted[ch]) { a.chan = ch; o.autos.push_back(a); }
    for (int from = 0; from < ChanCount; ++from) if (const int ch = place[from]; ch >= 0 && wanted[ch]) o.mix.echoSend[ch] = g.mix.echoSend[from];

    if (generation >= ShareGeneration) {
        auto ahead = [&](int ch, float db) { if (ch >= 0 && seats[ch].taken) o.mix.ahead |= 1u << (ch * 2 + seats[ch].side), o.mix.clear = std::max(o.mix.clear, db); };
        if (stage && plan.company == Company::Over) for (int from = CComp; from <= CStab; ++from) ahead(place[from], 0);
        else if (!stage) {
            if (speaks) ahead(place[CLead], front ? 1.f : way == Way::Shadow ? -5.f : -2.f);
            if (plan.habit >= 0 && handy && plan.lift != CPerc) ahead(plan.lift, -7.f + 4.f * visit.along);
            if (plan.also >= 0) ahead(plan.aside, -99);
        }
    }

    o.info.way = (char)way;
    for (int& x : o.info.patch) x = -1;
    for (auto& n : o.notes) o.info.patch[n.ch / 2] = n.ch / 2 == CVoice ? patchIndex("words") : n.guest && seats[n.ch / 2].taken ? seats[n.ch / 2].patch : slots[n.ch / 2].patch;
}

void Composer::take(BarOut& o, int chan, int from, float gain, bool solo) {
    Seat& seat = seats[chan];
    const ChannelSet& desk = visit.desk[from];
    if (seat.taken && seat.from == from && seat.patch == desk.patch && seat.bank == desk.bank) {
        if (std::fabs(gain - seat.gain) > .4f) { seat.gain = gain; o.autos.push_back({0, chan, AutoKind::Gain, gain, 1}); }
        return;
    }
    seat.side = sideNow(chan) ^ 1, seat.back = false;
    slots[chan].side = seat.side ^ 1;
    seat.taken = true, seat.from = from, seat.gain = gain, seat.patch = desk.patch, seat.bank = desk.bank;
    ChannelSet s = desk;
    s.ch = chan * 2 + seat.side, s.gain = gain, s.solo = solo;
    if (solo) s.pan = .22f;
    o.sets.push_back(s);
}
void Composer::release(BarOut& o, int chan) {
    Seat& seat = seats[chan];
    if (!seat.taken) return;
    seat.taken = false;
    if (!slots[chan].on || std::exchange(seat.back, false)) return;
    ChannelSet s = seat.own;
    s.ch = chan * 2 + slots[chan].side, s.gain = slots[chan].gain;
    std::erase_if(o.sets, [&](const ChannelSet& x) { return x.ch / 2 == chan; });
    o.sets.push_back(s);
}

}  // namespace mg
