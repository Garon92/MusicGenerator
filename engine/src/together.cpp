// Several genres in one band. Players of every genre are there in every bar and nobody waits for his turn; the sections
// only change how many of them play. One genre writes the form and the chords, which nobody has to know. The work is
// shared the way people do it who join two styles:
//   - there is one drummer and one bass player, and the others fall in with their swing,
//   - what a genre is known by always plays: the riff of a metal band, the skank of reggae, the piano of a waltz,
//   - no two players do the same thing in the same register. Whoever would only be in the way has the section off,
//   - since AccordGeneration they have one rhythm at a time, which another genre gives every eight bars (accord.cpp).
//     Before, everybody played his own,
//   - somebody who raps or sings does it over all of them. Without words the tune passes between the soloists, as in
//     any band, while everybody else goes on playing.
// The shares decide who writes and drums, how many players a genre has, how long its rhythm is played and how loud it is.
// Since DealGeneration the beat is dealt out like the writing (turnOf in duet.cpp), so over a few pieces everybody has it
// as often as his share says. Before, a strong drummer had it nearly always.
#include "duet.h"

namespace mg {
using namespace company;

namespace {
constexpr int kBody[] = {CComp, CComp2, CPad, CArp, CStab};    // the players between the bass and the tune
constexpr int kDrums[] = {CKick, CSnare, CHats, CCym};
constexpr bool amplified(int patch) { return patch >= 0 && patches()[(size_t)patch].amp > 0; }

// ---- how loud everything is, measured on our own songs
struct Weight { std::string_view id; float band, drums, bass, body, tune, voice, carry; };
const Weight& weightOf(int genre) {
    static constexpr Weight list[] = {
#include "balance.inc"
    };
    static const auto at = [] {
        std::vector<int> v(styles().size(), 0);
        for (int i = 0; i < (int)std::size(list); ++i) if (const int g = styleIndex(list[i].id); g >= 0) v[(size_t)g] = i;
        return v;
    }();
    return list[at[(size_t)genre]];
}
// How hard the drums of a genre are hit in a song of its own.
float hitsOf(int genre) {
    struct Hits { std::string_view id; float db; };
    static constexpr Hits list[] = {
#include "hits.inc"
    };
    static const auto at = [] {
        std::vector<float> v(styles().size(), 3.f);
        for (auto& x : list) if (const int g = styleIndex(x.id); g >= 0) v[(size_t)g] = x.db;
        return v;
    }();
    return at[(size_t)genre];
}
// Of an instrument, before one counts how hard and how long it is played.
float loudnessOf(std::string_view id) {
    struct Level { std::string_view id; float db; };
    static constexpr Level list[] = {
#include "instruments.inc"
    };
    for (auto& l : list) if (l.id == id) return l.db;
    return -99;
}
float loudnessOf(int patch, std::string_view job = {}) {       // job: "solo " plays a tune, "bass " is the lowest of all
    const std::string id = patches()[(size_t)patch].id;
    float db = loudnessOf(std::string(job) + id);
    if (db < -90) db = job.empty() ? -23.5f : loudnessOf(patch) + (job == "solo " ? 1.5f : 4.5f);
    return db;
}
float power(float db) { return db < -90 ? 0 : std::pow(10.f, db / 10); }
float together_(std::initializer_list<float> parts) {          // of several parts that sound at once
    float sum = 0;
    for (const float x : parts) sum += power(x);
    return 10 * std::log10(sum + 1e-9f);
}
// What his strip and the tone of his genre do to that, dB. Both that and how he plays are fitted to six hundred songs (tools/balance).
float colourOf(const ChannelSet& strip, const MixState& mix, std::string_view job = {}) {
    const auto [low, presence, air, sub, top] = toneOf(mix).db;
    if (job == "bass ") return .26f * strip.low + .08f * strip.high + .59f * low + .11f * presence - .08f * air + .13f * sub + .02f * top;
    if (job == "solo ") return .47f * presence + .14f * air + .07f * low - .04f * strip.high;
    return .39f * presence + .09f * low + .02f * strip.high;
}
constexpr float kFull = -14.5f;                                // how loud any music is in the end
constexpr float kVoice = -23.5f;                               // and a voice at its microphone, where nobody has measured it at home

// What one player of a genre does in a section, read from what he would play there.
struct Player {
    int who = 0, chan = -1, twin = -1, patch = -1;             // twin: a second one who strikes with him, like the other of two guitars
    float worth = .45f;                                        // how much the genre is known by him
    float strokes = 0, held = 0, low = 0, high = 0, centre = 0;   // in a bar, how much of it he fills, his lowest, highest and middle tone
    float loud = -30, desk = 0;                                // LUFS with his own desk, and what that does to him
    int shift = 0;                                             // he moves an octave out of the way of the others
    std::vector<std::pair<int, float>> at;                     // bar and beat of every stroke
    std::string_view family() const { return patch < 0 ? std::string_view() : std::string_view(patches()[(size_t)patch].fam); }
};
// How many of his strokes fall just beside those of somebody else: neither with them nor clearly between them.
float beside(const Player& a, const Player& b) {
    int count = 0;
    for (auto& [bar, beat] : a.at) {
        float near = 9;
        for (auto& [other, x] : b.at) if (other == bar) near = std::min(near, std::fabs(x - beat));
        count += near > .055f && near < .19f;
    }
    return a.at.empty() ? 0.f : (float)count / (float)a.at.size();
}
bool alike(const Player& a, const Player& b) {
    if (a.family() != b.family() || a.at.empty()) return false;
    int same = 0;
    for (auto& x : a.at) same += std::any_of(b.at.begin(), b.at.end(), [&](auto& y) { return x.first == y.first && std::fabs(x.second - y.second) < .06f; });
    return same * 5 >= (int)a.at.size() * 4 && a.at.size() * 5 >= b.at.size() * 4;
}
// spb: seconds of a beat, desk: his fader, the level of his genre and what its tone does to him.
Player study(const std::vector<BarOut>& bars, int who, int chan, float spb, float desk) {
    Player p;
    p.who = who, p.chan = chan;
    float low = 0, sum = 0, hit = 0, hold = 0, seconds = 0;
    int tones = 0, sounding = 0;
    for (size_t k = 0; k < bars.size(); ++k) {
        std::vector<float> on;
        float deepest = 200, fills = 0, to = 0;
        std::vector<std::pair<float, float>> spans;
        for (auto& n : bars[k].notes) {
            if (n.ch / 2 != chan || n.vel < .05f || bars[k].info.patch[chan] < 0) continue;
            p.patch = bars[k].info.patch[chan];
            on.push_back(n.beat), spans.push_back({n.beat, n.beat + n.dur});
            deepest = std::min(deepest, n.key), p.high = std::max(p.high, n.key), sum += n.key, ++tones;
            hit += n.vel * n.vel, hold += n.vel * n.vel * std::min(4.f, n.dur * spb);
        }
        if (on.empty()) continue;
        ++sounding, low += deepest, seconds += bars[k].beats * spb;
        std::sort(on.begin(), on.end()), std::sort(spans.begin(), spans.end());
        for (auto& [a, e] : spans) if (const float from = std::max(a, to), end = std::min(e, bars[k].beats); end > from) fills += end - from, to = end;
        p.held += fills / bars[k].beats;
        for (size_t i = 0; i < on.size(); ++i) if (!i || on[i] - on[i - 1] > .05f) p.at.push_back({(int)k, on[i]});
    }
    if (!tones) return p;
    p.strokes = (float)p.at.size() / (float)bars.size(), p.held /= (float)bars.size();
    p.low = low / (float)sounding, p.centre = sum / (float)tones;
    // How hard, how long, how high and how many tones at a time.
    const float hits = std::log10(hit / seconds + .001f), holds = std::log10(hold / seconds + .001f);
    p.loud = desk + (chan == CBass ? loudnessOf(p.patch, "bass ") + 1.6f * hits + 4.4f * holds + .3f * (p.centre - 40) / 12
                                   : loudnessOf(p.patch) + 2.6f * hits + 4.3f * holds + 1.7f * (p.centre - 60) / 12 + .9f * std::log10((float)tones / (float)p.at.size()));
    return p;
}
// The hats of a drum machine can tick beside another drummer. A second kit of real drums would only have to be loaded.
bool ticks(const ChannelSet& hats) { return hats.patch >= 0 && hats.bank.starts_with("syn:"); }
int barsWith(const std::vector<BarOut>& bars, int chan) {
    return (int)std::count_if(bars.begin(), bars.end(), [&](auto& b) { return std::any_of(b.notes.begin(), b.notes.end(), [&](auto& n) { return n.ch / 2 == chan; }); });
}
}  // namespace

// Most of what a guest does is written for one of them. The third genre takes his place for a moment.
struct Composer::Aside {
    Composer& c;
    const bool on;
    Aside(Composer& composer, int who) : c(composer), on(who == 2) { if (on) c.swapGuests(); }
    ~Aside() { if (on) c.swapGuests(); }
    Aside(const Aside&) = delete;
    Aside& operator=(const Aside&) = delete;
};

// ---- who is in the band

// How far a genre has to go from the tempi it knows, in octaves. A groove that runs too fast is a caricature, a slow one is only heavy.
float Composer::strain(int genre, float tempo) const {
    const Style& g = book()[(size_t)genre];
    return tempo < g.bpmLo ? std::log2(g.bpmLo / tempo) : tempo > g.bpmHi ? 1.25f * std::log2(tempo / g.bpmHi) : 0.f;
}
// How it counts a tempo that is not its own: as it is, or two of its bars in one, or one in two.
float Composer::paceAt(int genre, float tempo) const {
    float best = 1, least = strain(genre, tempo);
    if (metre == 4) for (const float x : {2.f, .5f}) if (const float cost = strain(genre, tempo * x) + .12f; cost < least) least = cost, best = x;
    return best;
}
// Whoever plays stays as long as he is invited. The others come in the order in which the race of the shares ends.
Cast Composer::stays(const Cast& present, const Settings& s) const {
    const Shares list = sharesOf(s.styles);
    std::vector<int> who;
    auto add = [&](int genre) { if (genre >= 0 && knows(list, genre) && std::find(who.begin(), who.end(), genre) == who.end()) who.push_back(genre); };
    add(present.leader), add(present.guest), add(present.third);
    for (const int genre : lineUp(s)) {
        auto& known = book()[(size_t)genre].metres;
        if (who.empty() || metre == 4 || std::any_of(known.begin(), known.end(), [&](auto& x) { return x.first == metre; })) add(genre);
    }
    Cast c;
    if (!who.empty()) c.leader = who[0];
    if (who.size() > 1) c.guest = who[1], c.share = shareIn(list, c.guest) / (shareIn(list, c.guest) + shareIn(list, c.leader));
    if (who.size() > 2) c.third = who[2];
    return c;
}
// New shares or another company in the middle of a piece. Whoever stays keeps his instruments.
void Composer::regroup(const Settings& s, std::vector<float>& w) {
    const Cast c = stays(cast, s);
    Visit kept[2];
    for (int i = 0; i < 2; ++i) if (const int genre = i ? c.third : c.guest; genre >= 0 && (genre == cast.guest || genre == cast.third)) kept[i] = std::move(genre == cast.guest ? visit : other);
    Settings before = want, after = s;
    before.styles.clear(), after.styles.clear();
    if (!(before == after)) kept[0].ready = kept[1].ready = false;       // another key or metre
    regrouped |= c.leader != cast.leader || c.guest != cast.guest || c.third != cast.third;
    reshared = true, rules.clear();
    visit = std::move(kept[0]), other = std::move(kept[1]);
    cast = c;
    layout.sec = ~size_t(0), plan = Plan{};
    w = only(cast.leader);
}
void Composer::recast() {
    if (!std::exchange(regrouped, false)) {                    // the same people, but somebody else may sit at the drums now
        reshared = false;
        if (!together()) return;
        castRhythm(), planWords();
        return;
    }
    reshared = false, timing = Clock{};
    if (generation < BandGeneration) return;
    const Vocal before[2] = {vocal[0], vocal[1]};
    const std::vector<Turn> said = turns;
    const bool on = speaking;
    staying.assign(before, before + 2);
    castSingers(spec.bpm, true);
    staying.clear(), joined = true;
    // Whoever is in the middle of a line finishes it, if he is still there.
    for (auto t : said) for (int who = 0; who < 2; ++who) if (t.bar <= pieceBar && vocal[who].singer >= 0 && before[t.who].singer == vocal[who].singer) { t.who = who, turns.push_back(t); break; }
    if (const Turn* t = turnIn(pieceBar)) speaking = on && t->bar < pieceBar;
    planWords();
}

float driveOf(int genre) {
    if (genre < 0 || mannerOf(genre).kit < -90) return 0;
    return clamp01((weightOf(genre).carry + 19) / 17) * (mannerOf(genre).beat ? 1.f : .8f);
}

// Whose drummer and whose bass player: the race of the shares once more, among those who have one, with how much the
// genre is known by them. A genre that has the word already leaves the beat to somebody else more often. Since
// DealGeneration the seed says whose beat it is, and only somebody without drums of his own has to borrow a drummer.
void Composer::castRhythm() {
    beat = low = keeper = 0, drummer = -1;
    if (!together()) return;
    const Shares w = sharesOf(have.styles);
    if (generation >= DealGeneration) {
        // Whoever has clearly become the main thing in the middle of a piece takes the beat over at once.
        const Shares start = sharesOf(written);
        int owner = beatOf(have.styles, cast, pieceSeed), most = cast.leader;
        for (const int genre : {cast.guest, cast.third}) if (genre >= 0 && shareIn(w, genre) > shareIn(w, most)) most = genre;
        float next = 0;
        for (const int genre : {cast.leader, cast.guest, cast.third}) if (genre >= 0 && genre != most) next = std::max(next, shareIn(w, genre));
        if (shareIn(w, most) > shareIn(start, most) + .004f && shareIn(w, most) >= 1.4f * next) owner = most;
        keeper = numberOf(owner);
    }
    // Since AccordGeneration a clear majority has its way: from about two thirds on both belong to it in every piece.
    auto poll = [&](const char* what, float least, float most, auto weight) {
        float best = -99;
        int winner = 0;
        for (int who = 0; who <= guests(); ++who) {
            const int genre = genreOf(who);
            const float x = weight(who, genre);
            if (x <= 0) continue;
            const float luck = Rng(combine(combine(pieceSeed, hashStr(what)), hashStr(styles()[(size_t)genre].id))).f();
            if (const float votes = 1.7f * std::log(std::max(portion(who), .01f)) + std::log(clampf(x, least, most)) + .5f * (luck - .5f); votes > best) best = votes, winner = who;
        }
        return winner;
    };
    auto race = [&](const char* what, auto weight) {
        if (generation >= AccordGeneration && (generation < DealGeneration || *what == 'd')) return *what == 'd' ? poll(what, .7f, 1.4f, weight) : poll(what, .6f, 1.5f, weight);
        double first = std::numeric_limits<double>::infinity();
        int winner = 0;
        for (int who = 0; who <= guests(); ++who) {
            const int genre = genreOf(who);
            const float x = shareIn(w, genre) * weight(who, genre);
            if (x <= 0) continue;
            Rng r(combine(combine(pieceSeed, hashStr(what)), hashStr(styles()[(size_t)genre].id)));
            const double t = -std::log(std::max((double)r.f(), 1e-7)) / (double)x;
            if (t < first) first = t, winner = who;
        }
        return winner;
    };
    beat = race("drummer", [&](int who, int genre) {
        const Manner& m = mannerOf(genre);
        if (m.kit < -90) return 0.f;
        const bool speaks = vocal[0].singer >= 0 && vocal[0].genre == genre;
        const float off = who ? strain(genre, spec.bpm * paceAt(genre, spec.bpm)) : 0.f;
        const Weight& x = weightOf(genre);                     // brushes that hardly anybody hears cannot carry the others
        return (m.beat ? 1.5f : .8f) * clampf((x.carry + 19) / 9, .1f, 1) * (who ? 1.f : 1.15f) * (speaks ? .5f : 1.f) * (off > .25f ? .4f : 1.f);
    });
    if (generation >= DealGeneration && mannerOf(genreOf(keeper)).kit > -90) beat = keeper;
    drummer = genreOf(beat);
    low = race("bass player", [&](int who, int genre) {
        const Style& s = book()[(size_t)genre];
        if (s.part[RBass].empty()) return 0.f;
        if (generation >= DealGeneration) {
            // On a dance floor the bass and the kick are one thing: with another bass one no longer knows it, and hardly anybody
            // gains by that. Whoever dances himself is known by his bass even over the drums of others. Between bands it is
            // about even, and a drummer in somebody else's piece brings his own. Heard on sixty songs with either of the two.
            // Music without drums keeps its bass as well, or nothing below would be its own.
            const Manner& home = mannerOf(genreOf(keeper));
            const bool idle = !(vocal[0].singer >= 0 && vocal[0].genre == genre), floor = home.beat || home.kit < -90, floats = mannerOf(genre).beat;
            if (keeper) return s.sig[RBass] * (who == keeper ? 3.f : who ? idle ? 1.4f : 1.f : .6f);
            return s.sig[RBass] * (!who ? floor ? 3.2f : 1.6f : (floats ? floor ? 1.6f : 2.f : floor ? .8f : 1.2f) * (idle ? 1.25f : 1.f));
        }
        // The bass and the kick of a dance floor are one thing. But whoever has neither the beat nor the word needs something to do.
        const bool idle = who != beat && !(vocal[0].singer >= 0 && vocal[0].genre == genre);
        return s.sig[RBass] * (who == beat ? mannerOf(genre).beat ? 3.f : 2.f : idle ? mannerOf(genre).beat ? 4.f : 2.4f : 1.f);
    });
    bassist = low;
}

void Composer::prepareBand() {
    for (int who = 1; who <= guests(); ++who) {
        Aside a(*this, who);
        if (!visit.ready) invite();
    }
    // The time of the drummer, in beats of the genre that wrote the piece.
    timing = Clock{};
    if (const int time = generation >= DealGeneration ? keeper : beat) {
        const Visit& v = time == 2 ? other : visit;
        timing.on = true, timing.hum = v.hum, timing.lay = v.lay;
        timing.s8 = v.pace == 1 ? v.s8 : v.pace > 1 ? 0 : v.s16;
        timing.s16 = v.pace == 1 ? v.s16 : v.pace > 1 ? v.s8 : 0;
        spec.s8 = timing.s8, spec.s16 = timing.s16, spec.hum = timing.hum, spec.lay = timing.lay;
    }
    // At the first bar the chairs of the writer still hold what was played in the piece before.
    const std::string& kick = beat ? (beat == 2 ? other : visit).band[0].slots[CKick].bank : visit.house;
    const int pulse = mannerOf(genreOf(beat)).kit < -90 ? 2 : kick.starts_with("syn:") ? 1 : 0;
    for (int who = 1; who <= guests(); ++who) {
        Aside a(*this, who);
        for (auto* part : {&visit.voice, &visit.band}) {
            Clock& c = part->front().clock;
            c.on = true;
            c.s8 = visit.pace == 1 ? spec.s8 : visit.pace > 1 ? spec.s16 : 0;
            c.s16 = visit.pace == 1 ? spec.s16 : visit.pace > 1 ? 0 : spec.s8;
            c.hum = spec.hum, c.lay = spec.lay, c.bpm = bpm * visit.pace, c.pulse = pulse;
        }
    }
    if (generation >= AccordGeneration && rules.empty()) shareRhythm();
    if (layout.sec != sec || (generation >= AccordGeneration && bar >= layout.until)) seatBand();
    if (plan.sec != sec || bar < plan.from || bar >= plan.from + plan.bars) {
        // The soloist beside the band's own: whoever has neither the beat nor the word, and with three genres not the same one again.
        int who = 1;
        float most = -9;
        Rng r(combine(combine(pieceSeed, hashStr("soloist")), sec * 100 + (uint64_t)bar));
        for (int k = 1; k <= guests(); ++k) {
            const Visit& v = k == 2 ? other : visit;
            const bool speaks = vocal[0].singer >= 0 && vocal[0].genre == genreOf(k);
            const float x = (v.voice[0].slots[CLead].on ? 1.f : 0.f) - (speaks ? .6f : 0.f) - (beat == k ? .25f : 0.f) - (guests() > 1 && plan.who == k && plan.bars ? .5f : 0.f) + .3f * r.f();
            if (x > most) most = x, who = k;
        }
        Aside a(*this, who);
        plan.swing = groove;
        planVisit('b');
        plan.who = who, plan.swing = groove;
    }
}

// ---- who plays in a section

void Composer::seatBand() {
    const Section& s = form[sec];
    const char l = s.letter;
    const Shares w = sharesOf(have.styles);
    const Layout before = layout;
    Layout now_;
    now_.sec = sec;
    chordsAt(bar), chordsAfter();
    const int n = guests();
    const bool accord = generation >= AccordGeneration;
    int until = s.bars;
    if (accord) if (const int next = (bar / 8 + 1) * 8; s.bars - next >= 4) until = next;       // whoever gives the rhythm does it for eight bars
    now_.from = bar, now_.until = until, now_.rule = accord ? ruleAt(sec, bar) : 0;
    if (accord) for (int who = 0; who <= n; ++who) now_.tilt[who] = tiltOf(portion(who), n);
    const int rule = now_.rule, count = std::clamp((accord ? until : s.bars) - bar, 1, 8);

    // Everybody plays the section for himself first, on a copy of the band.
    std::vector<BarOut> heard[3];
    {
        Visit a, b;
        std::swap(visit, a), std::swap(other, b);
        Composer look(*this);
        std::swap(visit, a), std::swap(other, b);
        look.ready = {};
        for (int k = 0; k < count; ++k) { heard[0].push_back(look.play()); look.turnPage(); }
        // What the drummer has in front of him. Before the first bar the chairs of the writer still hold what was played in the piece before.
        const Visit& home = beat == 2 ? other : visit;
        for (const int ch : kDrums) if (beat ? home.desk[ch].patch >= 0 && home.band[0].slots[ch].on : look.slots[ch].on) now_.drums |= 1u << ch;
    }
    plan.swing = groove = .5f;
    for (int who = 1; who <= n; ++who) {
        Aside a(*this, who);
        auto listen = [&](char letter, unsigned needs) {
            Page& page = now_.page[who - 1] = pageFor(letter, 0, 0, s.bars, needs);
            std::vector<Composer> hands{visit.band[0]};
            heard[who].clear();
            for (int k = 0; k < count; ++k) heard[who].push_back(visitBar(hands, page, bar + k, true));
        };
        // The same section of its own music, as long as what the genre is known by plays there.
        const auto known = std::find_if(visit.habits.begin(), visit.habits.end(), [&](const Habit& h) { return h.chan > CBass || (h.chan == CPerc && visit.habits.size() == 1); });
        listen(l, 0);
        if (l != 'e' && known != visit.habits.end() && barsWith(heard[who], known->chan) * 2 < count) listen(known->letter, roleBit(known->chan));
        if (beat == who && std::strchr("abcds", l) && barsWith(heard[who], CKick) + barsWith(heard[who], CSnare) == 0) now_.page[who - 1].needs |= rhythmSection;
        if (accord && rule == who && std::strchr("abcds", l)) listen(now_.page[who - 1].letter, now_.page[who - 1].needs | rhythmSection);      // he brings all of his rhythm
    }
    // Music without a drummer begins without one. Whoever was borrowed waits for the chorus or for the bars of his own genre.
    // Only somebody who raps needs him all the time.
    if (generation >= DealGeneration && beat != keeper && mannerOf(genreOf(rule)).kit < -90 && rapper() < 0 && (std::strchr("ikco", l) || (l == 'a' && !s.turn))) now_.bare = true, now_.drums = 0;
    if (accord) {
        // Whoever wrote the piece may have nobody in these bars but his drummer and his bass player. Then one of them plays.
        low = bassist;
        int body = 0;
        for (const int ch : kBody) body = std::max(body, barsWith(heard[0], ch));
        if (beat && low && body * 2 < count && barsWith(heard[0], CBass) * 2 >= count) low = 0;
    }
    {
        const auto& drums = heard[generation >= DealGeneration ? keeper : beat];
        std::vector<NoteOut> all;
        for (auto& b : drums) all.insert(all.end(), b.notes.begin(), b.notes.end());
        const float at = swingOf(all, 0, CPerc);
        groove = plan.swing = at == .5f ? swingOf(all, CBass, CStab) : at;
    }

    // Who there is, and how much his genre is known by him.
    const Weight* weight[3]{};
    for (int who = 0; who <= n; ++who) weight[who] = &weightOf(genreOf(who));
    now_.base = heard[0][0].mix.level + kFull - weight[0]->band;
    float deep = -99, string = 0;                              // how loud the bass would be with its own fader, and where that stands
    std::vector<Player> all;
    for (int who = 0; who <= n; ++who) {
        const Manner& m = mannerOf(genreOf(who));
        for (const int ch : {(int)CComp, (int)CComp2, (int)CPad, (int)CArp, (int)CStab, (int)CBass}) {
            ChannelSet strip = who ? (who == 2 ? other : visit).desk[ch] : seats[ch].own;
            for (auto& b : heard[who]) {
                for (auto& x : b.sets) if (x.ch / 2 == ch) strip = x;
                for (auto& x : b.autos) if (x.chan == ch && x.kind == AutoKind::Gain) strip.gain = x.value;
            }
            const float desk = strip.gain + (who ? book()[(size_t)genreOf(who)].level : now_.base) + colourOf(strip, heard[who][0].mix, ch == CBass ? "bass " : "");
            Player p = study(heard[who], who, ch, 60 / bpm, desk);
            if (p.at.empty()) continue;
            p.desk = desk;
            if (ch == CBass) { if (who == low) deep = p.loud, string = desk; continue; }
            for (auto& h : m.habit) if (h.chan == ch) p.worth = std::max(.55f, h.weight);
            const auto twin = std::find_if(all.begin(), all.end(), [&](const Player& x) { return x.who == who && x.twin < 0 && alike(x, p); });
            if (twin != all.end()) twin->twin = ch, twin->worth = std::max(twin->worth, p.worth), twin->loud = together_({twin->loud, p.loud});
            else all.push_back(std::move(p));
        }
    }
    const bool words = [&] { int sung = 0; for (int k = 0; k < count; ++k) sung += turnIn(pieceBar + k) != nullptr; return sung * 2 > count; }();
    // Two in one register, two left hands, or somebody behind a wall of guitars.
    auto inTheWay = [](const Player& p, const Player& q) {
        const float a = p.centre + (float)p.shift, b = q.centre + (float)q.shift;
        float x = std::fabs(a - b) >= 5 ? 0.f : p.held > .7f && q.held > .7f && p.strokes < 4 && q.strokes < 4 ? .32f : p.strokes > 5 && q.strokes > 5 ? .24f : .1f;
        if (p.low + (float)p.shift < 46 && q.low + (float)q.shift < 46) x += .3f;
        for (auto [wall, behind] : {std::pair{&p, b}, std::pair{&q, a}}) if (amplified(wall->patch) && wall->low < 46 && wall->who != (wall == &p ? q : p).who) x += .22f * clamp01((68 - behind) / 12);
        return x;
    };
    std::vector<Player*> chosen;
    int has[3]{};
    Rng r(combine(combine(pieceSeed, hashStr("layers")), hashStr(std::string(1, material(l).letter))));
    std::vector<float> luck;
    for (size_t i = 0; i < all.size(); ++i) luck.push_back(.12f * r.f());
    auto fits = [&](const Player& p) {
        const float share = shareIn(w, genreOf(p.who));
        float x = p.worth * (accord ? 1.05f : .7f + .7f * share) * (p.strokes < .6f && p.held < .4f ? .35f : 1.f) + luck[(size_t)(&p - all.data())];
        for (int ch = 0; ch < ChanCount; ++ch) if (before.chairs[ch].from == p.chan && before.chairs[ch].who == p.who) x += .15f;      // the band stays the band
        for (auto* q : chosen) {
            x -= (accord ? .1f : .5f) * std::min(beside(p, *q), beside(*q, p));             // whoever is beside the others will join them
            if (p.family() == q->family() && p.who != q->who) x -= .12f;
            x -= inTheWay(p, *q);
        }
        if (words && p.strokes > 7 && p.centre > 55 && p.centre < 76) x -= .1f;
        return x;
    };
    auto choose = [&](auto may, float least) {
        Player* best = nullptr;
        for (auto& p : all) {
            if (!may(p) || std::find(chosen.begin(), chosen.end(), &p) != chosen.end()) continue;
            if (const float x = fits(p); x > least) least = x, best = &p;
        }
        if (best) chosen.push_back(best), ++has[best->who];
        return best != nullptr;
    };
    // The figure of these bars belongs to somebody who strikes, not to one who holds long chords.
    auto figures = [](const Player& p) { return p.strokes >= 1.4f && !(p.held > .85f && p.strokes < 2.6f); };
    if (accord && l != 'e' && !choose([&](const Player& p) { return p.who == rule && figures(p) && p.worth >= .55f; }, -9)) choose([&](const Player& p) { return p.who == rule && figures(p); }, -9);
    // Everybody has at least one player. Whoever has neither the beat nor the word starts, and has two.
    std::vector<int> order;
    for (int who = 0; who <= n; ++who) order.push_back(who);
    auto rich = [&](int who) { return (beat == who && mannerOf(genreOf(who)).kit > -90 ? 1 : 0) + (vocal[0].singer >= 0 && vocal[0].genre == genreOf(who) ? 1 : 0); };
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return rich(a) < rich(b); });
    for (const int who : order) if (!has[who]) choose([&](const Player& p) { return p.who == who; }, -9);
    int most = std::strchr("iouke", l) ? 2 : std::strchr("bds", l) ? 4 : 3;
    if (words) most = std::min(most, 3);
    if (s.peak >= .99f) ++most;
    most = std::max(most, n + 1);
    int room[3]{3, 3, 3};                                      // since AccordGeneration a genre has as many players as its share says
    if (accord) for (int who = 0; who <= n; ++who) room[who] = std::clamp((int)std::floor((float)most * portion(who) + .5f), 1, std::max(1, most - n));
    if (n == 1) for (const int who : order) if (!rich(who) && (int)chosen.size() < most && has[who] < room[who]) choose([&](const Player& p) { return p.who == who; }, .1f);
    while ((int)chosen.size() < most && choose([&](const Player& p) { return has[p.who] < room[p.who]; }, .3f)) {}

    // Who comes in only now and then would be forgotten in between: somebody else of his genre joins, or its percussion.
    int hands = -1, tool = CPerc;
    for (const int who : order) {
        if (l == 'e') continue;
        std::vector<bool> there((size_t)count, false);
        auto plays = [&](size_t k, int chan) { auto& bar_ = heard[who][k].notes; return std::any_of(bar_.begin(), bar_.end(), [&](auto& x) { return x.ch / 2 == chan; }); };
        auto fills = [&](int chan) { int fresh = 0; for (size_t k = 0; k < there.size(); ++k) fresh += !there[k] && plays(k, chan); return fresh; };
        auto mark = [&](int chan) { for (size_t k = 0; k < there.size(); ++k) if (plays(k, chan)) there[k] = true; };
        for (auto* p : chosen) if (p->who == who) mark(p->chan);
        if (who == low) mark(CBass);
        if (who == beat) for (const int ch : kDrums) mark(ch);
        for (auto& v : vocal) if (v.singer >= 0 && v.genre == genreOf(who)) for (int k = 0; k < count; ++k) if (const Turn* t = turnIn(pieceBar + k); t && &vocal[t->who] == &v) there[(size_t)k] = true;
        auto missing = [&] { return (int)std::count(there.begin(), there.end(), false); };
        if (missing() * 8 <= count) continue;
        Player* best = nullptr;
        float most_ = 0;
        for (auto& p : all) if (p.who == who && std::find(chosen.begin(), chosen.end(), &p) == chosen.end())
            if (const float x = (float)fills(p.chan) + fits(p); fills(p.chan) > 0 && x > most_) most_ = x, best = &p;
        if (best && (int)chosen.size() <= std::max(most, 3)) chosen.push_back(best), ++has[who], mark(best->chan);
        if (missing() * 8 <= count || hands >= 0) continue;
        for (const int ch : {(int)CPerc, (int)CHats}) if (hands < 0 && (ch == CPerc || (who && ticks((who == 2 ? other : visit).desk[ch]))) && fills(ch) * 2 > missing()) hands = who, tool = ch;
    }

    // An octave higher or lower somebody may be out of the way of all the others.
    for (auto* p : chosen) {
        if (!p->who) continue;
        const Patch& instrument = patches()[(size_t)p->patch];
        float least = 1e9f;
        int best = 0;
        for (const int by : {0, 12, -12}) {
            if (by && (p->low + (float)by < (float)std::max(48, instrument.lo) || p->high + (float)by > (float)std::min(instrument.hi, 92))) continue;
            p->shift = by;
            float cost = by ? .12f : 0.f;
            for (auto* q : chosen) if (q != p) cost += inTheWay(*p, *q);
            if (cost < least - 1e-4f) least = cost, best = by;
        }
        p->shift = best;
    }

    // Everybody of the leading genre sits where he always does. The others take the free chairs, the same ones as before if they can.
    bool taken[ChanCount]{};
    for (auto* p : chosen) if (!p->who) { taken[p->chan] = true; if (p->twin >= 0) taken[p->twin] = true; }
    for (const int ch : kBody) now_.rests[ch] = !taken[ch];
    auto seat = [&](int who, int from, int shift) {
        if (from < 0) return -1;
        int found = -1;
        for (const int ch : kBody) if (!taken[ch] && before.chairs[ch].who == who && before.chairs[ch].from == from) found = ch;
        if (found < 0 && !taken[from]) found = from;
        for (const int ch : {(int)CStab, (int)CArp, (int)CPad, (int)CComp2, (int)CComp}) if (found < 0 && !taken[ch]) found = ch;
        if (found >= 0) taken[found] = true, now_.chairs[found] = {who, from, shift};
        return found;
    };
    float figure = 0;
    for (auto* p : chosen) {
        const int ch = p->who ? seat(p->who, p->chan, p->shift) : p->chan;
        if (now_.known[p->who] < 0) now_.known[p->who] = ch;
        if (accord && ch >= 0) {
            now_.held[ch] = p->held > .7f && p->strokes < 2.6f, now_.strokes[ch] = p->centre + (float)p->shift < 50 ? -p->strokes : p->strokes;
            if (p->twin >= 0 && !p->who) now_.held[p->twin] = now_.held[ch], now_.strokes[p->twin] = now_.strokes[ch];
            if (const float x = p->worth + .06f * std::min(p->strokes, 5.f); p->who == rule && figures(*p) && x > figure) figure = x, now_.model = p->chan;
        }
        if (p->who) if (const int two = seat(p->who, p->twin, p->shift); accord && two >= 0 && ch >= 0) now_.held[two] = now_.held[ch], now_.strokes[two] = now_.strokes[ch];
        if (p->who) now_.page[p->who - 1].needs |= roleBit(p->chan) | (p->twin >= 0 ? roleBit(p->twin) : 0);
    }

    if (accord && l != 'e') {
        // Who answers, and where. Of three genres not the same one again.
        Rng q(combine(combine(pieceSeed, hashStr("answers")), (uint64_t)(unitOf(l, bar) * 16 + s.turn)));
        float best = 0;
        for (auto* p : chosen) if (p->who != rule && !(p->held > .7f && p->strokes < 2.6f))
            if (const float x = p->worth + .4f * portion(p->who) - (p->who == before.reply ? .3f : 0.f) + .1f * q.f(); x > best) best = x, now_.reply = p->who;
        const float share = now_.reply >= 0 ? portion(now_.reply) : 0;
        now_.answers = now_.reply < 0 ? 0 : share > .38f && q.chance(.3f) ? 4 : 1 + q.i(3);
        // At the end of a thought the band may leave the last words alone. Not every time, and never right before the end.
        if (words && until - bar >= 4 && sec + 1 < form.size() && form[sec + 1].letter != 'e' && turnIn(pieceBar + until - bar - 1) && q.chance(l == 'a' || l == 'c' ? .6f : .25f))
            now_.stop = until - 1, now_.stopAt = beats == 4 && q.chance(.6f) ? 2.f : beats - 1;
    }

    // One drummer, one bass player. Congas or a tambourine that a genre is known by join any drummer.
    if (beat) for (const int ch : kDrums) now_.chairs[ch] = {beat, ch};
    if (beat) now_.chairs[CRiser] = {beat, CRiser}, now_.chairs[CImpact] = {beat, CImpact};
    if (low && barsWith(heard[low], CBass)) now_.chairs[CBass] = {low, CBass}, now_.page[low - 1].needs |= roleBit(CBass);
    if (float best = 0; hands < 0) {
        hands = beat;
        for (int who = 0; who <= n; ++who) {
            if (!barsWith(heard[who], CPerc) || (now_.bare && who != keeper)) continue;
            float x = who == beat ? .3f : 0;
            for (auto& h : mannerOf(genreOf(who)).habit) if (h.chan == CPerc) x += h.weight;
            if (x > best) best = x, hands = who;
        }
        if ((beat || now_.bare) && best <= 0) now_.rests[CPerc] = true;
    }
    if (hands) now_.chairs[CPerc] = {hands, tool}, now_.page[hands - 1].needs |= roleBit(tool);
    for (const int ch : {CTimp, CTex}) if (!barsWith(heard[0], ch)) for (int who = 1; who <= n; ++who) if (barsWith(heard[who], ch)) { now_.chairs[ch] = {who, ch}; break; }


    // Whoever plays the rhythm of somebody else is as loud as that makes him, not as he is at home.
    if (accord) {
        Visit a, b;
        std::swap(visit, a), std::swap(other, b);
        Composer look(*this);
        std::swap(visit, a), std::swap(other, b);
        look.layout = now_, look.ready = {};
        std::vector<BarOut> played[3];
        float pound = 0, drumming = 0;
        for (int k = 0; k < count; ++k, look.bar++, look.pieceBar++) {
            const BarOut* const sheets[3] = {&heard[0][(size_t)k], n > 0 ? &heard[1][(size_t)k] : nullptr, n > 1 ? &heard[2][(size_t)k] : nullptr};
            std::vector<Heard> line;
            int patch[ChanCount];
            std::fill_n(patch, ChanCount, -1);
            auto bring = [&](int who, int from, int ch) {
                if (from < 0 || !sheets[who]) return;
                patch[ch] = sheets[who]->info.patch[from];
                for (auto x : sheets[who]->notes) if (x.ch / 2 == from) x.ch = ch * 2, line.push_back({x, who, from});
            };
            for (int ch = 0; ch < ChanCount; ++ch) {
                const Chair& c = now_.chairs[ch];
                if (ch == CLead || ch == CCounter || ch > CTex || (now_.bare && ch <= CCym)) continue;
                if (c.who) bring(c.who, c.from, ch); else if (!now_.rests[ch]) bring(0, ch, ch);
            }
            if (const int from = look.sheet(sheets); from != beat) look.readSheet(line, *sheets[from], false);
            look.agree(line, sheets, patch, false);
            float hard = 0;
            for (auto& x : line) if (x.note.ch / 2 <= CCym) hard += poundOf(x.note.ch / 2, x.note.vel);
            if (hard > 0) pound += hard, drumming += heard[0][(size_t)k].beats * 60 / bpm;
            for (int who = 0; who <= n; ++who) {
                BarOut o;
                o.beats = heard[who][(size_t)k].beats, o.info = heard[who][(size_t)k].info;
                for (auto& x : line) if (x.who == who) o.notes.push_back(x.note), o.notes.back().ch = x.from * 2;
                played[who].push_back(std::move(o));
            }
        }
        for (auto* p : chosen) {
            const float desk = p->desk;
            p->loud = study(played[p->who], p->who, p->chan, 60 / bpm, desk).loud;
            if (p->twin >= 0) p->loud = together_({p->loud, study(played[p->who], p->who, p->twin, 60 / bpm, desk).loud});
        }
        // So is the drummer, who may have four strokes to a bar now where he had two, and whoever has the bass.
        if (generation >= DealGeneration) {
            if (pound > 0) now_.kit = clampf(hitsOf(genreOf(beat)) - 10 * std::log10(pound / drumming), -9, 3);
            if (const Player p = study(played[low], low, CBass, 60 / bpm, string); !p.at.empty()) deep = p.loud;
        }
    }

    // ---- how loud everybody is
    // The drums and the bass are what they are at home. What the genres have in between adds up to the one that makes the
    // most of it, a wall of guitars or a single piano: the others come nearer to it, each by its share.
    auto at = [&](int who, float x) { return x < -90 ? -99.f : kFull + x - weight[who]->band; };
    auto natural = [&](int who) { return at(who, weight[who]->body < -90 ? weight[who]->band - 12.5f : weight[who]->body); };
    float drums = now_.bare ? -99.f : at(beat, weight[beat]->drums) + tiltAt(now_.tilt[beat], CKick), bass = at(low, weight[low]->bass) + tiltAt(now_.tilt[low], CBass);
    float top = -99, want[3] = {-99, -99, -99};
    for (int who = 0; who <= n; ++who) top = std::max(top, natural(who));
    for (int who = 0; who <= n; ++who)
        want[who] = top - (n == 1 ? 1.2f : 2.f) - std::min(3.f, .4f * (top - natural(who))) + (accord ? now_.tilt[who] : clampf(5 * (shareIn(w, genreOf(who)) - 1.f / (float)(n + 1)), -2, 2)) + (rich(who) ? -.8f : .8f);
    // A dance floor is mostly drums. Over it the others would be a whisper.
    if (const float short_ = together_({drums, bass}) - 6.5f - together_({want[0], want[1], want[2]}); short_ > 0) for (float& x : want) x += x < -90 ? 0.f : std::min(short_, 6.f);
    // Under the players of two or three bands one bass drum and one bass player would be a thin foundation. They grow with them.
    now_.ground = accord ? clampf(.7f * (together_({drums, bass, want[0], want[1], want[2]}) - kFull), 0, 2.5f) : 0.f;
    if (drums > -90) drums += .5f * now_.ground;               // the rest of the kit stays where it is
    if (bass > -90) bass += now_.ground;
    const float most_ = together_({drums, bass, want[0], want[1], want[2]});
    now_.level = kFull - together_({most_, most_ - 5});        // with a voice or a tune, and the same in every section: a break stays quieter than a chorus
    const float softer = std::strchr("bds", l) ? 0.f : std::strchr("apc", l) ? -1.2f : -2.5f;
    for (int who = 0; who <= n; ++who) {
        float loud = 0;
        for (auto* p : chosen) if (p->who == who) loud += power(p->loud);
        now_.body[who] = loud > 0 ? clampf(want[who] + softer - 10 * std::log10(loud), accord ? -18.f : -9.f, 10) : 0.f;
        want[who] += softer;
    }
    now_.rest = together_({drums, bass, want[0], want[1], want[2]});
    now_.bass = deep > -90 && bass > -90 ? clampf(bass - deep, -8, 8) : 0.f;
    now_.lead = clampf(now_.rest - kFull + 1, 0, 4) + tiltAt(now_.tilt[0], CLead);
    layout = now_;
}

// ---- a bar of the whole band

// Somebody whose instrument is still loading, or nobody will miss him: the bar would be the same with everybody here
// (openingBanks), and then it has to be, because its instruments were chosen that way.
bool Composer::uniteEarly(BarOut& o) {
    auto away = [&](const Visit& v) { return std::any_of(std::begin(v.desk), std::end(v.desk), [&](const ChannelSet& d) { return d.patch >= 0 && !d.bank.empty() && !ready(d.bank); }); };
    if (!away(visit) && !(cast.third >= 0 && away(other))) return false;
    Composer before(*this);
    BarOut all = o;
    ready = {};
    unite(all);
    const bool missed = std::any_of(all.notes.begin(), all.notes.end(), [&](const NoteOut& n) {
        const Seat& seat = seats[n.ch / 2];
        return n.ch / 2 != CVoice && seat.taken && n.ch % 2 == seat.side && !seat.bank.empty() && !before.ready(seat.bank);
    });
    if (missed) { *this = std::move(before); return false; }
    ready = std::move(before.ready);
    o = std::move(all);
    return true;
}

void Composer::unite(BarOut& o) {
    if (ready && uniteEarly(o)) return;
    // Remember how the band's own players are set up, somebody else may sit on their chair.
    for (auto& s : o.sets) seats[s.ch / 2].own = s;
    for (auto& a : o.autos) if (a.kind == AutoKind::Gain) seats[a.chan].own.gain = a.value;
    for (int ch = 0; ch < ChanCount; ++ch) {
        if (!seats[ch].taken || seats[ch].side != slots[ch].side) continue;
        slots[ch].side ^= 1;
        for (auto& n : o.notes) if (n.ch / 2 == ch) n.ch = ch * 2 + slots[ch].side;
        for (auto& s : o.sets) if (s.ch / 2 == ch) s.ch = ch * 2 + slots[ch].side;
    }
    const int n = guests();
    const BarChords& chords = chordsAt(bar);
    o.mix.level = layout.base + layout.level;
    auto plays = [&](int ch) { return std::any_of(o.notes.begin(), o.notes.end(), [&](auto& x) { return x.ch / 2 == ch; }); };
    const bool spoken_ = plays(CVoice);
    if (generation >= DealGeneration ? keeper : beat) swingTo(o, groove);
    const Tones tune = spoken_ ? spoken<Tones>(o) : upper<Tones>(o.notes, plays(CLead) ? CLead : CCounter);

    BarOut part[3];
    for (int who = 1; who <= n; ++who) {
        Aside a(*this, who);
        part[who] = visitBar(visit.band, layout.page[who - 1], bar);
        for (auto& x : part[who].sets) visit.desk[x.ch / 2] = x;
    }
    // An instrument that is still loading is missed only where it would play. Until it is here the own player keeps his chair.
    auto here = [&](int who, int from) {
        const ChannelSet& d = (who == 2 ? other : visit).desk[from];
        return d.patch >= 0 && (!ready || d.bank.empty() || ready(d.bank) || std::none_of(part[who].notes.begin(), part[who].notes.end(), [&](auto& x) { return x.ch / 2 == from; }));
    };
    Chair chairs[ChanCount];
    std::copy(std::begin(layout.chairs), std::end(layout.chairs), std::begin(chairs));
    if (beat) {
        bool all = true;
        for (const int ch : kDrums) if ((beat == 2 ? other : visit).desk[ch].patch >= 0) all &= here(beat, ch);
        if (!all) for (const int ch : kDrums) chairs[ch] = {};
    }
    bool rests[ChanCount]{};
    for (int ch = 0; ch < ChanCount; ++ch) {
        rests[ch] = layout.rests[ch];
        if (chairs[ch].who && !here(chairs[ch].who, chairs[ch].from)) {
            const bool none = (chairs[ch].who == 2 ? other : visit).desk[chairs[ch].from].patch < 0;
            chairs[ch] = {}, rests[ch] = none && ch > CPerc && rests[ch];
        }
    }

    // The soloist who is not of the band.
    const int soloist = std::min(plan.who, n), k = bar - plan.from;
    BarOut g;
    g.bpm = o.bpm, g.beats = o.beats, g.info = o.info;
    bool front = false, speaks = false;
    float voice = -30;
    {
        Aside a(*this, soloist);
        const ChannelSet& horn = visit.desk[CLead];
        const bool there = horn.patch >= 0 && (!ready || horn.bank.empty() || ready(horn.bank));
        speaks = there && plan.way != Way::Rest && plan.way != Way::Colour;
        if (speaks) {
            Soloist solo(*this, o, g, tune);
            solo.play(plan.way, k);
            solo.finish();
            front = solo.front;
            const int turn = plan.turn[(size_t)k];
            const float below = plan.way == Way::Shadow ? 9.f : plan.way == Way::Together || turn == 2 ? 7.f : plan.way == Way::Answer ? 5.f : 4.5f;
            // From how long and how high it is played.
            const float spb = 60 / (float)o.bpm;
            float hold = 0, seconds = 0, high = 0, count = 0;
            if (visit.own.count(plan.letter)) for (auto& tones : visit.own.at(plan.letter)) {
                if (tones.empty()) continue;
                seconds += o.beats * spb;
                for (auto& x : tones) hold += x.vel * x.vel * std::min(4.f, x.dur * spb), high += (float)x.key, ++count;
            }
            const float tune_ = (count > 3 ? 6.6f * std::log10(hold / seconds + .001f) + 1.6f * (high / count - 60) / 12 : -3.4f) + colourOf(horn, g.mix, "solo ");
            voice = clampf(layout.rest - below - layout.base - loudnessOf(visit.voice[0].slots[CLead].patch, "solo ") - tune_, -24, 14);
            voice += tiltAt(layout.tilt[soloist], CCounter);
            if (plan.rests[CCounter] && (plan.way != Way::Front || turn)) std::erase_if(o.notes, [](const NoteOut& x) { return x.ch / 2 == CCounter; });
        }
        // Nobody plays a tune over somebody's words.
        if (spoken_) {
            makeRoom(g.notes, spokenIn(), visit.voice[0].slots[CLead].patch, true);
            front &= !g.notes.empty();
        }
        std::erase_if(g.notes, [](const NoteOut& x) { return x.ch / 2 != CLead; });
        for (auto& x : g.notes) {                              // a long note right above a tone of the chord leans on it, so it settles
            if (x.dur < .45f) continue;
            const Chord c = chordAt(chords, x.beat);
            const int key_ = (int)std::lround(x.key);
            if (!c.has(key_) && (c.has(key_ - 1) || x.dur > .95f)) x.key = (float)nearestInMask(key_, c.mask());
        }
    }

    // Everybody on his chair.
    std::vector<Heard> all;
    const bool stop = k < (int)plan.stops.size() && plan.stops[(size_t)k];                 // the band falls silent for the soloist, everybody does
    for (auto& x : o.notes) {
        const int ch = x.ch / 2;
        if (chairs[ch].who || (rests[ch] && ch != CVoice) || (layout.bare && ch <= CCym)) continue;
        all.push_back({x, 0, ch});
    }
    for (int ch = 0; ch < ChanCount; ++ch) {
        const Chair& c = chairs[ch];
        if (!c.who || (stop && ch > CPerc) || (layout.bare && ch <= CCym)) continue;
        const Visit& v = c.who == 2 ? other : visit;
        const int patch = v.desk[c.from].patch;
        for (auto x : part[c.who].notes) {
            if (x.ch / 2 != c.from) continue;
            if (ch > CPerc && ch <= CStab) {                   // over chords of another genre a part may run off its instrument
                x.key += (float)c.shift;
                const Patch& p = patches()[(size_t)patch];
                while (x.key > (float)p.hi + .5f && x.key - 12 >= (float)p.lo - .5f) x.key -= 12;
                while (x.key < (float)p.lo - .5f && x.key + 12 <= (float)p.hi + .5f) x.key += 12;
            }
            x.ch = ch * 2;
            all.push_back({x, c.who, c.from});
        }
    }
    const BarOut* const sheets[3] = {&o, &part[1], &part[2]};
    if (generation >= AccordGeneration) if (const int from = sheet(sheets); from != beat) {
        const std::string& kit = beat ? (beat == 2 ? other : visit).desk[CKick].bank : slots[CKick].bank;
        const bool all_ = (!beat || chairs[CKick].who == beat) && !layout.bare;                 // his kit is there already
        if (all_) readSheet(all, *sheets[from], kit.starts_with("syn:"));
    }
    // There is one bass player. A piano without its left hand, but a guitar keeps its low strings.
    std::erase_if(all, [&](const Heard& x) {
        const int ch = x.note.ch / 2;
        if (ch <= CBass || ch > CStab || ch == CLead || ch == CCounter || x.who == low || x.note.key >= 46) return false;
        const int patch = x.who ? (x.who == 2 ? other : visit).desk[x.from].patch : slots[ch].patch;
        return !amplified(patch) && (chairs[CBass].who == low && (low || plays(CBass)));
    });
    // A stroke just beside one of the drummer or of the band lands with it.
    for (auto& x : all) {
        if (!x.who || x.who == beat || x.note.ch / 2 > CStab) continue;
        float near = 9;
        for (auto& y : all) if (y.who != x.who && y.note.ch / 2 <= CStab && y.note.ch / 2 != CLead && y.note.ch / 2 != CCounter && std::fabs(y.note.beat - x.note.beat) < std::fabs(near)) near = y.note.beat - x.note.beat;
        if (std::fabs(near) > .055f && std::fabs(near) < .14f) x.note.beat += near;
    }
    for (auto& x : g.notes) { x.ch = CCounter * 2; all.push_back({x, soloist, CLead}); }
    if (generation >= AccordGeneration) {
        int patch[ChanCount];
        for (int ch = 0; ch < ChanCount; ++ch) patch[ch] = chairs[ch].who ? (chairs[ch].who == 2 ? other : visit).desk[chairs[ch].from].patch : slots[ch].patch;
        agree(all, sheets, patch, spoken_);
    }
    // Two of them a semitone apart: whoever has the tune is right, then what a genre is known by.
    auto rank = [&](const Heard& x) {
        const int ch = x.note.ch / 2;
        if (ch == CLead || ch == CCounter) return front && x.who == soloist && ch == CCounter ? 5 : 4;
        return ch == CBass ? 3 : layout.known[x.who] == ch ? 2 : 1;
    };
    for (auto& a : all) {
        if (a.note.ch / 2 < CBass || a.note.ch / 2 > CStab) continue;
        for (auto& b : all) {
            if (b.who == a.who || b.note.ch / 2 < CBass || b.note.ch / 2 > CStab || b.note.vel <= 0 || rank(b) < rank(a) || (rank(b) == rank(a) && b.who > a.who)) continue;
            const int gap = std::abs((int)std::lround(a.note.key - b.note.key));
            if ((gap == 1 || gap == 13) && std::min(a.note.beat + a.note.dur, b.note.beat + b.note.dur) - std::max(a.note.beat, b.note.beat) > .16f) { a.note.vel = 0; break; }
        }
    }
    std::erase_if(all, [](const Heard& x) { return x.note.vel <= 0; });

    // Desks. Drums and basses are as loud as in a song of their own, the others as it was planned for the section.
    const Shares w = sharesOf(have.styles);
    const float mine = shareIn(w, cast.leader);
    auto lift = [&](int who, int ch) {
        const int genre = genreOf(who);
        return book()[(size_t)genre].level - layout.base + (ch == CBass ? layout.bass : ch > CBass && ch <= CStab ? layout.body[who] : kFull - weightOf(genre).band + tiltAt(layout.tilt[who], ch) + (ch == CKick ? layout.ground : 0.f) + (ch <= CCym ? layout.kit : 0.f));
    };
    bool wanted[ChanCount]{};
    for (int ch = 0; ch < ChanCount; ++ch) if (chairs[ch].who) wanted[ch] = true;
    // Two percussionists with the same set share one table.
    const bool table = chairs[CPerc].who && !rests[CPerc] && slots[CPerc].on && slots[CPerc].bank == (chairs[CPerc].who == 2 ? other : visit).desk[chairs[CPerc].from].bank;
    if (table) wanted[CPerc] = false;
    if (speaks) wanted[CCounter] = true;
    for (int ch = 0; ch < ChanCount; ++ch) if (!wanted[ch]) release(o, ch);
    std::erase_if(o.sets, [&](const ChannelSet& x) { return wanted[x.ch / 2]; });
    std::erase_if(o.autos, [&](const Auto& a) { return wanted[a.chan] || rests[a.chan]; });
    for (int ch = 0; ch < ChanCount; ++ch) {
        if (!wanted[ch]) continue;
        const bool horn = speaks && ch == CCounter;
        const Chair c = horn ? Chair{soloist, CLead} : chairs[ch];
        const float gain = horn ? voice : (c.who == 2 ? other : visit).desk[c.from].gain + lift(c.who, ch);
        Aside a(*this, c.who);
        take(o, ch, c.from, gain, horn);
    }
    for (int who = 1; who <= n; ++who) for (auto a : part[who].autos) {
        if (a.kind == AutoKind::Gain) continue;
        for (int ch = 0; ch < ChanCount; ++ch) if (wanted[ch] && chairs[ch].who == who && chairs[ch].from == a.chan && !(speaks && ch == CCounter)) { a.chan = ch; o.autos.push_back(a); break; }
    }
    for (int ch = 0; ch < ChanCount; ++ch) if (wanted[ch]) o.mix.echoSend[ch] = speaks && ch == CCounter ? g.mix.echoSend[CLead] : part[chairs[ch].who].mix.echoSend[chairs[ch].from];
    o.notes.clear();
    for (auto& x : all) {
        const int ch = x.note.ch / 2;
        if (ch != CVoice) x.note.ch = ch * 2 + sideNow(ch);
        if (x.who) x.note.guest = (uint8_t)x.who;
        if (ch == CVoice && x.note.singer >= 0) {
            // As far in front of all of them as at home, but never behind them.
            const Singer& s = singers()[(size_t)x.note.singer];
            const Block* b = s.block((int)std::lround(x.note.key));
            const int genre = genreOf(x.note.guest);
            const Style& theirs = book()[(size_t)genre];
            const Weight& home = weightOf(genre);
            const bool known = home.voice > -90;
            // The whole band is measured with the voice in it, and the voice against the rest.
            const float level = voiceLevel(theirs.id), mouth = known ? home.band + home.voice - 10 * std::log10(1 + power(home.voice)) - theirs.level : kVoice + level + theirs.seat[CVoice];
            x.note.loud = level + (!s.sings() || !b ? 0.f : b->use == 'h' ? .9f : -.9f);
            x.note.front = tiltAt(layout.tilt[x.note.guest], CVoice) + layout.rest + clampf(known ? home.voice : -4.f, -5.5f, -2.3f) - layout.base - mouth;
        }
        if (table && ch == CPerc) x.note.vel *= .85f;
        o.notes.push_back(x.note);
    }

    if (generation >= AccordGeneration) for (int who = 0; who <= n; ++who) o.mix.genres[who] = genreOf(who), o.mix.tilt[who] = layout.tilt[who];

    // One record: the pump of the drummer's genre, and a room somewhere between those of all of them. The tone as well, but
    // everybody keeps his own. The bass of reggae or the guitars of metal are made at the desk as much as by those who play them.
    MixState& mix = o.mix;
    mix.bands = n + 1;
    for (int who = 0; who <= n; ++who) mix.own[who] = toneOf(who ? part[who].mix : mix);
    if (beat) {
        const MixState& theirs = part[beat].mix;
        for (const int m : {MSide, MGlue}) mix.v[m] = theirs.v[m];
        mix.drumAttack = theirs.drumAttack, mix.drumRelease = theirs.drumRelease, mix.duckBeats = theirs.duckBeats, mix.drumColour = theirs.drumColour, mix.drumRoom = theirs.drumRoom;
    }
    const MixState own = mix;
    auto between = [&](auto of) {
        float sum = mine * of(own), whole = mine;
        for (int who = 1; who <= n; ++who) { const float x = shareIn(w, genreOf(who)); sum += x * of(part[who].mix), whole += x; }
        return whole > 0 ? sum / whole : of(own);
    };
    for (const int m : {MRev, MDec, MDly, MBright, MWide, MDrive}) mix.v[m] = between([&](const MixState& x) { return x.v[m]; });
    mix.lowDb = between([](auto& x) { return x.lowDb; }), mix.presenceDb = between([](auto& x) { return x.presenceDb; }), mix.airDb = between([](auto& x) { return x.airDb; });
    mix.subDb = between([](auto& x) { return x.subDb; }), mix.topDb = between([](auto& x) { return x.topDb; });
    mix.spread = between([](auto& x) { return x.spread; }), mix.around = between([](auto& x) { return x.around; });
    mix.tape = between([](auto& x) { return x.tape; }), mix.old = between([](auto& x) { return x.old; }), mix.loop = between([](auto& x) { return x.loop; });
    for (int b = 0; b < 3; ++b) mix.press[b] = between([b](auto& x) { return x.press[b]; });
    mix.loud = .5f + between([](auto& x) { return x.loud; });
    mix.ring = between([](auto& x) { return x.ring; });
    for (int k = 0; k < 2; ++k) mix.sides[k] = between([k](auto& x) { return x.sides[k]; });

    // What stands in front has to be heard through all of them, and nobody's characteristic part may drown.
    auto ahead = [&](int ch, float db) { mix.ahead |= uint64_t(1) << (ch * 2 + sideNow(ch)), mix.clear = std::max(mix.clear, db); };
    if (spoken_) ahead(CVoice, 0), mix.ahead |= uint64_t(1) << (CVoice * 2 + 1);
    else if (speaks) ahead(CCounter, front ? 1.f : plan.way == Way::Shadow ? -5.f : -2.f);
    else for (int who = 1; who <= n; ++who) if (const int ch = layout.known[who]; ch >= 0 && wanted[ch] && !amplified(seats[ch].patch)) ahead(ch, -5);

    o.info.way = 'b';
    for (int& x : o.info.patch) x = -1;
    for (auto& x : o.notes) {
        const int ch = x.ch / 2;
        o.info.patch[ch] = ch == CVoice ? patchIndex("words") : wanted[ch] ? seats[ch].patch : slots[ch].patch;
    }
    static constexpr int roles[] = {RKick, RSnare, RHats, -1, RPerc, RBass, RComp, RComp2, RPad, RArp, RLead, -1, RStab, RTex};
    for (int ch = 0; ch <= CTex; ++ch) if (const int role = roles[ch]; role >= 0) {
        if (wanted[ch]) o.info.source[role] = o.info.assigned[role] = genreOf(chairs[ch].who);
        else if (rests[ch]) o.info.source[role] = -1;
    }
}

// The players of the leading genre leave the balance of their own band as well, and take it up again when they are alone.
void Composer::rebalance(BarOut& o) {
    for (const int ch : {(int)CKick, (int)CSnare, (int)CHats, (int)CCym, (int)CPerc, (int)CBass, (int)CComp, (int)CComp2, (int)CPad, (int)CArp, (int)CStab, (int)CLead, (int)CCounter}) {
        const bool own = !seats[ch].taken;
        if (ch < CBass && generation < AccordGeneration) continue;
        const float want = together() && own && layout.sec != ~size_t(0) ? ch < CBass ? tiltAt(layout.tilt[0], ch) + (ch == CKick ? layout.ground : 0.f) + (ch <= CCym ? layout.kit : 0.f) : ch == CLead || ch == CCounter ? layout.lead : ch == CBass ? layout.bass : layout.body[0] : 0.f;
        bool said = false;
        if (own && want != 0) {
            for (auto& s : o.sets) if (s.ch / 2 == ch) s.gain += want, said = true;
            for (auto& a : o.autos) if (a.chan == ch && a.kind == AutoKind::Gain) a.value += want, said = true;
        } else for (auto& s : o.sets) said |= s.ch / 2 == ch;
        if (own && !said && std::fabs(want - trimmed[ch]) > .3f) o.autos.push_back({0, ch, AutoKind::Gain, seats[ch].own.gain + want, generation >= AccordGeneration ? .1f : 1.f}), said = true;
        if (said || !own) trimmed[ch] = own ? want : 0.f;
    }
}

}  // namespace mg
