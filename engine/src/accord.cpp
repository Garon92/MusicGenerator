// How the players of one band listen to one another, since AccordGeneration. Before, everybody played the part of his own
// genre from the first bar to the last, and two good bands at once are a quarrel.
//   - eight bars at a time have one rhythm: the pattern of the drums, the bass and the figure of one genre. The others play
//     it with their own sound. A wall of guitars strikes with the kick under a rapper, strings strike the accents of a riff,
//   - the genres take turns in giving it, verse by chorus, as their shares say. The sound of all of them never leaves,
//   - where the figure breathes, or whoever speaks takes a breath, another genre answers with what it would play at home,
//   - under words everybody plays less and softer, and at the end of a thought the band may leave the last ones alone.
#include "duet.h"

namespace mg {
using namespace company;

namespace {
constexpr int kBody[] = {CComp, CComp2, CPad, CArp, CStab};
constexpr float kWith = .08f;                                  // strokes as near as this are one, in beats
constexpr bool amplified(int patch) { return patch >= 0 && patches()[(size_t)patch].amp > 0; }

// One player's bar, stroke by stroke. A chord that is rolled is one of them.
struct Stroke { float at = 0, vel = 0, dur = 0; std::vector<NoteOut> notes; };
std::vector<Stroke> strokesOf(std::vector<NoteOut> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](auto& a, auto& b) { return a.beat < b.beat; });
    std::vector<Stroke> l;
    for (auto& n : notes) {
        if (n.vel < .05f) continue;
        if (l.empty() || n.beat - l.back().at > .1f) l.push_back({n.beat});
        Stroke& s = l.back();
        s.vel = std::max(s.vel, n.vel), s.dur = std::max(s.dur, n.dur), s.notes.push_back(n);
    }
    return l;
}
// How much a place in the bar weighs by itself.
float metric(float at, float beats) {
    const float x = at - std::floor(at + kWith);
    if (x < kWith) { const int b = (int)std::floor(at + kWith); return b == 0 ? 1.f : beats == 4 && b == 2 ? .8f : .62f; }
    return x > .4f && x < .72f ? .36f : .14f;
}
template<class Figure> bool strikes(const Figure& figure, float at, float near = kWith) {
    return std::any_of(figure.begin(), figure.end(), [&](auto& x) { return std::fabs(x.at - at) < near; });
}
// The kits share their places, only a few are missing on a machine and others on a real drum set.
int placeOn(int key, bool machine) {
    if (machine) switch (key) {
        case 35: return Kick; case 40: return Snare; case 43: return Low; case 47: case 48: return High;
        case Bell: case 59: return Ride; case Splash: return Crash; default: return key;
    }
    switch (key) {
        case 35: return Kick; case Clap: return Snare; case 43: return Low; case 48: return 47; case 59: return Ride;
        case Tamb: case Shaker: case Soft: return Hat; case Cowbell: return Bell; case Slap: return Low; case Tumba: return Floor; default: return key;
    }
}
}  // namespace

// ---- what a share is

float tiltOf(float share, int others) {
    if (others < 1 || share <= 0) return 0;
    const float apart = 16 * std::log10(share * (float)others / std::max(.02f, 1 - share)), up = 4.5f * std::tanh(std::fabs(apart) / 9);
    return apart > 0 ? up : clampf(apart + up, -13, 0);
}
float tiltAt(float tilt, int channel) {
    if (channel <= CBass || channel == CTimp) return clampf(.3f * tilt, -2, 2);
    if (channel == CVoice) return clampf(.45f * tilt, -3.5f, 1.5f);
    if (channel == CLead || channel == CCounter) return clampf(.6f * tilt, -6, 3);
    return tilt;
}
float Composer::portion(int who) const {
    const Shares w = sharesOf(have.styles);
    float all = 0;
    for (int k = 0; k <= guests(); ++k) all += shareIn(w, genreOf(k));
    return all > 0 ? shareIn(w, genreOf(who)) / all : who ? 0.f : 1.f;
}
int Composer::rapper() const {
    for (auto& v : vocal) if (v.singer >= 0 && !singers()[(size_t)v.singer].sings()) return numberOf(v.genre);
    return -1;
}
// A dance floor lives by its beat. Its drummer goes on whatever happens above him.
bool Composer::dances(int genre) const {
    const Style& s = book()[(size_t)genre];
    return (mannerOf(genre).beat && s.family != "groove") || s.id == "nudisco" || s.id == "disco";
}

bool Composer::dancing() const { return dances(genreOf(beat)) && (generation < DealGeneration || beat == keeper || layout.rule == beat); }

// ---- who gives the rhythm

int Composer::unitOf(char letter, int at) { return letter * 2 + (at / 8 & 1); }
int Composer::ruleAt(size_t section, int at) const {
    if (section >= form.size() || form[section].letter == 'e') return 0;
    for (auto& [unit, who] : rules) if (unit == unitOf(form[section].letter, at)) return who;
    return 0;
}
// Every kind of section belongs to one genre, long ones in halves. Of all the ways to deal them out the best one is taken:
// the bars come near to the shares, whoever raps has the first verse on his own beat, and a chorus is another world.
void Composer::shareRhythm() {
    rules.clear();
    const int n = guests();
    float due[3]{}, whole = 0;
    for (int who = 0; who <= n; ++who) due[who] = std::max(0.f, portion(who) - (n == 1 ? .13f : .1f)), whole += due[who];
    for (float& x : due) x /= std::max(whole, .01f);
    struct Unit { int key; char letter; float bars = 0, words = 0; };
    std::vector<Unit> units;
    int first = 0;
    for (auto& s : form) {
        if (s.letter != 'e') for (int at = 0; at < s.bars; ++at) {
            const int key_ = unitOf(s.letter, at);
            auto u = std::find_if(units.begin(), units.end(), [&](auto& x) { return x.key == key_; });
            if (u == units.end()) units.push_back({key_, s.letter}), u = units.end() - 1;
            ++u->bars, u->words += turnIn(first + at) != nullptr;
        }
        first += s.bars;
    }
    std::stable_sort(units.begin(), units.end(), [](auto& a, auto& b) { return a.bars > b.bars; });
    if (units.size() > 9) units.resize(9);
    float bars = 0;
    for (auto& u : units) bars += u.bars;
    const int word = rapper();
    std::vector<std::array<float, 3>> taste(units.size());
    for (size_t i = 0; i < units.size(); ++i) for (int who = 0; who <= n; ++who) {
        const Unit& u = units[i];
        const bool peak = u.letter == 'b' || u.letter == 'd', wordy = u.words * 2 > u.bars;
        float x = .16f * Rng(combine(combine(pieceSeed, (uint64_t)u.key), hashStr(styles()[(size_t)genreOf(who)].id))).f();
        if (word >= 0) x += peak ? who == word ? .18f : 0.f : wordy && who != word ? u.letter == 'a' && !(u.key & 1) ? .3f : .1f : 0.f;
        else if (peak && who) x += .06f;                       // the tune is at home with the genre that wrote it
        taste[i][(size_t)who] = x;
    }
    size_t ways = 1;
    for (size_t i = 0; i < units.size(); ++i) ways *= (size_t)n + 1;
    float least = 1e9f;
    size_t best = 0;
    for (size_t way = 0; way < ways; ++way) {
        float has[3]{}, cost = 0;
        int verse = -1, chorus = -1;
        size_t rest = way;
        for (size_t i = 0; i < units.size(); ++i, rest /= (size_t)n + 1) {
            const int who = (int)(rest % ((size_t)n + 1));
            has[who] += units[i].bars, cost += taste[i][(size_t)who];
            if (units[i].letter == 'a' && !(units[i].key & 1)) verse = who;
            if ((units[i].letter == 'b' || units[i].letter == 'd') && !(units[i].key & 1) && chorus < 0) chorus = who;
        }
        for (int who = 0; who <= n; ++who) cost += 2.4f * std::fabs(has[who] / bars - due[who]);
        if (verse >= 0 && verse == chorus) cost += .2f;
        if (cost < least) least = cost, best = way;
    }
    for (auto& u : units) rules.push_back({u.key, (int)(best % ((size_t)n + 1))}), best /= (size_t)n + 1;
}

// ---- the drummer

// He reads the part of whoever gives the rhythm. A dance floor keeps its own, and so does somebody without a kick or a snare.
int Composer::sheet(const BarOut* const parts[3]) const {
    if (layout.rule == beat || dancing() || !drummerHas(CKick) || !drummerHas(CSnare)) return beat;
    const auto& notes = parts[layout.rule]->notes;
    return std::any_of(notes.begin(), notes.end(), [](auto& x) { return x.ch / 2 == CKick || x.ch / 2 == CSnare; }) ? layout.rule : beat;
}
void Composer::readSheet(std::vector<Heard>& all, const BarOut& from, bool machine) const {
    std::erase_if(all, [](const Heard& x) { return x.note.ch / 2 <= CCym; });
    float last = -1;
    std::vector<NoteOut> drums;
    for (auto& x : from.notes) if (x.ch / 2 <= CCym) drums.push_back(x);
    std::stable_sort(drums.begin(), drums.end(), [](auto& a, auto& b) { return a.beat < b.beat; });
    const float second = (float)bpm / 60;
    for (auto x : drums) {
        const int ch = x.ch / 2;
        x.key = (float)placeOn((int)std::lround(x.key), machine);
        // A foot is slower than a machine, and so is a machine made for one stroke at a time.
        if (ch == CKick) { if (x.beat - last < .13f * second) continue; last = x.beat; }
        x.ch = ch * 2;
        if (drummerHas(ch)) all.push_back({x, beat, ch});
    }
}
// Two in four belongs to whoever raps. A band that runs twice as fast plays half time under him, so that his words and
// the snare agree about where the beat is.
void Composer::halfTime(std::vector<Heard>& all) const {
    float stride = 0;
    for (auto& v : vocal) if (v.singer >= 0 && !singers()[(size_t)v.singer].sings()) stride = v.stride;
    if (stride <= 0 || beats != 4 || dancing()) return;
    std::vector<float> back;
    if (stride == 1) back = {1, 3}; else if (stride < 1) back = {2}; else back = {.5f, 1.5f, 2.5f, 3.5f};
    auto main = [](const Heard& x) { const int k = (int)std::lround(x.note.key); return x.note.ch / 2 == CSnare && k >= Snare && k <= Flam && x.note.vel > .5f; };
    auto right = [&](float at) { return std::any_of(back.begin(), back.end(), [&](float x) { return std::fabs(x - at) < .12f; }); };
    int on = 0, off = 0, last = 0;
    const NoteOut* model = nullptr;
    for (auto& x : all) if (main(x)) { ++(right(x.note.beat) ? on : off), last += x.note.beat > beats - 1.1f; if (!model || x.note.vel > model->vel) model = &x.note; }
    if (off <= on || !model) return;
    const NoteOut snare = *model;
    const bool fill = last >= 3 && (bar % 4 == 3 || bar + 1 == form[sec].bars);
    std::erase_if(all, [&](const Heard& x) { return main(x) && !right(x.note.beat) && !(fill && x.note.beat > beats - 1.1f); });
    for (const float at : back) {
        if (fill && at > beats - 1.1f) continue;
        std::erase_if(all, [&](const Heard& x) { return x.note.ch / 2 == CKick && std::fabs(x.note.beat - at) < kWith; });
        if (std::any_of(all.begin(), all.end(), [&](const Heard& x) { return main(x) && std::fabs(x.note.beat - at) < .12f; })) continue;
        NoteOut hit = snare;
        hit.beat = at;
        all.push_back({hit, beat, CSnare});
    }
}

// Under music that never had a drummer he only marks what the others strike, and a fast one takes half the pace.
void Composer::calm(std::vector<Heard>& all, const Figure& figure) const {
    const bool fast = bpm > 138 && beats == 4;
    const bool fill = bar + 1 == form[sec].bars;
    int hats = 0;
    for (auto& x : all) hats += x.note.ch / 2 == CHats || x.note.ch / 2 == CCym;
    std::erase_if(all, [&](const Heard& x) {
        const int ch = x.note.ch / 2;
        const float at = x.note.beat, off = std::fabs(at - std::round(at));
        if (ch > CCym || (fill && at > beats - 1.1f)) return false;
        if (ch == CKick) return at > kWith && !strikes(figure, at);
        if (ch == CSnare) return fast && std::fabs(at - 2) > .12f;
        return hats > (fast ? 4 : 8) && off > kWith;
    });
    if (!fast) return;
    const auto has = [&](int ch, float at) { return std::any_of(all.begin(), all.end(), [&](const Heard& x) { return x.note.ch / 2 == ch && std::fabs(x.note.beat - at) < .12f; }); };
    const bool drums = std::any_of(all.begin(), all.end(), [](const Heard& x) { return x.note.ch / 2 == CKick || x.note.ch / 2 == CHats || x.note.ch / 2 == CCym; });
    if (drums && !has(CSnare, 2) && drummerHas(CSnare)) all.push_back({NoteOut{2, .3f, CSnare * 2, (float)Snare, .9f}, beat, CSnare});
}

// ---- one rhythm for everybody

Composer::Figure Composer::figureOf(const std::vector<NoteOut>& notes, int first, int last) const {
    Figure l;
    float loudest = .01f;
    for (auto& n : notes) if (n.ch / 2 >= first && n.ch / 2 <= last && n.vel > .05f && n.beat < beats - .02f) loudest = std::max(loudest, n.vel);
    for (auto& n : notes) {
        if (n.ch / 2 < first || n.ch / 2 > last || n.vel < .3f * loudest || n.beat >= beats - .02f) continue;
        const float weight = n.vel / loudest;
        auto near = std::find_if(l.begin(), l.end(), [&](auto& x) { return std::fabs(x.at - n.beat) < kWith; });
        if (near == l.end()) l.push_back({std::max(0.f, n.beat), weight, 0}); else near->weight = std::max(near->weight, weight), near->at = std::min(near->at, std::max(0.f, n.beat));
    }
    std::sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.at < b.at; });
    for (size_t i = 0; i < l.size(); ++i) l[i].room = (i + 1 < l.size() ? l[i + 1].at : beats) - l[i].at, l[i].weight = .55f * l[i].weight + .45f * metric(l[i].at, beats);
    return l;
}
// The same player with the strokes of another rhythm: at each of them he strikes what he is holding anyway.
std::vector<NoteOut> Composer::lock(const std::vector<NoteOut>& own, const Figure& wanted, const BarChords& chords, int most, int patch) const {
    const auto mine = strokesOf(own);
    if (mine.empty() || wanted.empty()) return own;
    Figure figure = wanted;
    if ((int)figure.size() > most) {
        // The strongest ones, and not two in a row where there is no time for them.
        Figure by = figure;
        std::stable_sort(by.begin(), by.end(), [](auto& a, auto& b) { return a.weight + .2f * std::min(a.room, 1.f) > b.weight + .2f * std::min(b.room, 1.f); });
        by.resize((size_t)most);
        std::erase_if(figure, [&](auto& x) { return !strikes(by, x.at, .001f); });
        for (size_t i = 0; i < figure.size(); ++i) figure[i].room = (i + 1 < figure.size() ? figure[i + 1].at : beats) - figure[i].at;
    }
    const Patch& p = patches()[(size_t)patch];
    float tones = 0, vel = 0, legato = 0;
    for (size_t i = 0; i < mine.size(); ++i) {
        tones += (float)mine[i].notes.size(), vel += mine[i].vel;
        legato += std::min(1.f, mine[i].dur / std::max(.1f, (i + 1 < mine.size() ? mine[i + 1].at : beats) - mine[i].at));
    }
    tones /= (float)mine.size(), vel /= (float)mine.size(), legato /= (float)mine.size();
    const bool one = p.mono || tones < 1.15f;                  // one string at a time, or a line
    const size_t hand = one && (p.mono || amplified(patch)) ? 1 : (size_t)clampf(std::round(tones) + (tones < 2.5f ? 1.f : 0.f), 2, 6);
    std::vector<NoteOut> out;
    for (auto& f : figure) {
        const Chord c = chordAt(chords, f.at + .02f);
        const Stroke* now = &mine.front();
        for (auto& s : mine) if (s.at <= f.at + .13f) now = &s;
        std::vector<NoteOut> grip;
        auto add = [&](const NoteOut& n) {
            if (grip.size() >= hand || !c.has((int)std::lround(n.key))) return;
            if (std::none_of(grip.begin(), grip.end(), [&](auto& x) { return std::fabs(x.key - n.key) < .5f; })) grip.push_back(n);
        };
        for (auto& n : now->notes) add(n);
        // Broken chords come together: what he has touched a moment ago, or will touch, belongs to the same grip.
        if (!p.mono) for (const float reach : {.8f, 1.6f}) if (grip.size() < hand)
            for (auto& s : mine) if (std::fabs(s.at - f.at) < reach) for (auto& n : s.notes) if (std::none_of(grip.begin(), grip.end(), [&](auto& x) { const float gap = std::fabs(x.key - n.key); return gap > 16 || (gap < 3 && n.key < 52); })) add(n);
        if (grip.empty()) {
            NoteOut n = now->notes.back();
            n.key = (float)nearestInMask((int)std::lround(n.key), c.mask());
            grip.push_back(n);
        }
        float first = 9;
        for (auto& n : grip) first = std::min(first, n.beat);
        for (auto& n : grip) {
            const float roll = clampf(n.beat - first, 0, .06f);
            n.beat = f.at + (grip.size() > 1 && std::fabs(n.beat - now->at) < .1f ? roll : 0.f);
            n.dur = clampf(legato > .8f ? .94f * f.room : std::min(now->dur, .9f * f.room), .1f, 2.6f);
            n.vel = clampf(vel * (.78f + .34f * f.weight), .1f, 1.f);
            n.legato = n.arc = 0;
            out.push_back(n);
        }
    }
    return out;
}

// One bar of the band, when everybody has said what he would play. parts: what it is in the band of each genre.
void Composer::agree(std::vector<Heard>& all, const BarOut* const parts[3], const int patch[ChanCount], bool spoken) {
    const int rule = layout.rule;
    const BarChords chords = chordsAt(bar);
    const char l = form[sec].letter;
    const bool peak = l == 'b' || l == 'd', floor_ = dancing();
    // Below, the kick and the bass of whoever gives the rhythm, and above, his figure.
    Figure deep, figure;
    {
        std::vector<NoteOut> low_;
        for (auto& x : parts[rule]->notes) if (x.ch / 2 == CBass) low_.push_back(x);
        if (rule != beat && !floor_ && sheet(parts) == beat) {
            Figure own = figureOf(low_, CBass, CBass);
            if (layout.model >= 0) if (Figure f = figureOf(parts[rule]->notes, layout.model, layout.model); f.size() > own.size() || own.size() < 2) own = std::move(f);
            if (own.size() < 2) own = {{0, 1, beats / 2}, {std::floor(beats / 2), .8f, beats / 2}};         // somebody who only holds: a stroke in each half
            calm(all, own);
        }
        low_.clear();
        halfTime(all);
        if (!floor_) for (auto& x : all) if (x.note.ch / 2 == CKick) low_.push_back(x.note);
        for (auto& x : parts[rule]->notes) if (x.ch / 2 == CBass) low_.push_back(x);
        deep = figureOf(low_, CKick, CBass);
        if (layout.model >= 0) figure = figureOf(parts[rule]->notes, layout.model, layout.model);
        if (figure.size() < 2) figure = deep;
        if (deep.size() < 2) deep = figure;
    }

    // Where nobody speaks. Without words the plan of these bars says where the figure breathes.
    const int steps = (int)std::lround(beats * 4);
    std::vector<char> said((size_t)steps, 0);
    std::vector<std::pair<float, float>> open;
    float punch = -1;
    if (spoken) {
        BarOut voice;
        voice.beats = beats;
        float stride = 1;
        bool raps = false;
        for (auto& x : all) if (x.note.ch / 2 == CVoice) {
            voice.notes.push_back(x.note);
            if (x.note.singer >= 0) stride = x.note.stride, raps = !singers()[(size_t)x.note.singer].sings();
        }
        const Tones words = company::spoken<Tones>(voice);
        const float cap = (raps ? .5f : 1.5f) / stride;        // what is left of a word after that is only its echo
        for (auto& t : words) for (int i = std::max(0, (int)std::floor(t.at * 4 + .2f)); i < std::min(steps, (int)std::ceil((t.at + std::min(t.dur, cap)) * 4 - .2f)); ++i) said[(size_t)i] = 1;
        const int need = (int)std::lround((raps ? 3 : 4) / std::min(stride, 1.f));
        // The word a thought ends with, once in four bars. The whole band strikes with it, as if it knew the lines by heart.
        if (raps && bar != layout.stop && (bar - layout.from) % 4 == 3) {
            float best = 0;
            for (size_t i = 0; i < words.size(); ++i) {
                const auto& t = words[i];
                if (t.at < beats / 2 - .1f || t.at > beats - .4f) continue;
                const float next = i + 1 < words.size() ? words[i + 1].at : beats, rest = next - t.at - std::min(t.dur, cap);
                if (const float x = t.vel + .35f * std::min(rest * stride, 1.f) + .02f * t.at; x > best) best = x, punch = t.at;
            }
        }
        for (int i = 0; i < steps;) {
            int to = i;
            while (to < steps && !said[(size_t)to]) ++to;
            if (to - i >= need) open.push_back({(float)i / 4, (float)to / 4});
            i = std::max(to, i + 1);
        }
    } else if (layout.answers) {
        const int phase = (bar - layout.from) % 4;
        const float half = beats == 4 ? 2 : beats / 2;
        if (layout.answers == 1 && phase % 2) open.push_back({half, beats});
        if (layout.answers == 2 && phase == 3) open.push_back({0, beats});
        if (layout.answers == 3 && phase == 3) open.push_back({half, beats});
        if (layout.answers == 4 && phase >= 2) open.push_back({0, beats});
    }
    const auto breaths = open;
    // A tune that is there already is the answer.
    std::erase_if(open, [&](auto& w) {
        float sounds = 0;
        for (auto& x : all) if (x.note.ch / 2 == CLead || x.note.ch / 2 == CCounter) sounds += std::max(0.f, std::min(w.second, x.note.beat + x.note.dur) - std::max(w.first, x.note.beat));
        return sounds > .5f * (w.second - w.first);
    });
    auto inside = [&](float at) { return std::any_of(open.begin(), open.end(), [&](auto& w) { return at > w.first - kWith && at < w.second - kWith; }); };
    auto quiet = [&](float at) { return !spoken || !said[(size_t)std::clamp((int)(at * 4 + .3f), 0, steps - 1)]; };

    // Whoever answers has to have something to say.
    if (!open.empty()) {
        int says = 0;
        for (const int ch : kBody) {
            std::vector<NoteOut> own;
            for (auto& x : all) if (x.note.ch / 2 == ch && x.who == layout.reply && x.who != rule && inside(x.note.beat)) own.push_back(x.note);
            says = std::max(says, (int)strokesOf(own).size());
        }
        if (says < 2) open.clear();
    }

    std::vector<Heard> then;
    bool stream = false;                                       // somebody runs on in even steps already
    auto rewrite = [&](int ch) {
        std::vector<NoteOut> own;
        int who = -1, from = -1;
        for (auto& x : all) if (x.note.ch / 2 == ch) own.push_back(x.note), who = x.who, from = x.from;
        if (own.empty()) return;
        std::vector<NoteOut> out = own;
        const auto mine = strokesOf(own);
        const bool loud = amplified(patch[ch]), leads = who == rule;
        const int count = (int)mine.size();
        if (layout.held[ch]) { if (spoken) for (auto& n : out) n.vel *= peak ? .95f : .84f; }
        else if (leads) {
            // He gives the figure, and listens when somebody answers it.
            if (!spoken || !peak) {
                std::erase_if(out, [&](const NoteOut& n) { return inside(n.beat) && (!spoken || !strikes(deep, n.beat)); });
                for (auto& n : out) for (auto& w : open) if (n.beat < w.first && !spoken) n.dur = std::max(.1f, std::min(n.dur, w.first - n.beat));
            }
            if (spoken && !peak) {
                auto list = strokesOf(out);
                std::vector<std::pair<float, float>> rank;
                for (auto& s : list) if (!quiet(s.at)) rank.push_back({(strikes(deep, s.at) ? .5f : 0.f) + metric(s.at, beats) + .3f * s.vel, s.at});
                std::sort(rank.rbegin(), rank.rend());
                const size_t keeps = loud ? 5 : 6;
                out.clear();
                for (auto& s : list) {
                    if (!quiet(s.at)) if (const auto at = std::find_if(rank.begin(), rank.end(), [&](auto& x) { return x.second == s.at; }); (size_t)(at - rank.begin()) >= keeps) continue;
                    for (auto n : s.notes) {
                        n.vel *= quiet(n.beat) ? .95f : .84f;
                        if (loud && !quiet(n.beat) && n.dur < 1.2f) n.mute = std::max(n.mute, .7f), n.dur = std::min(n.dur, .34f);
                        out.push_back(n);
                    }
                }
            } else if (spoken) for (auto& n : out) n.vel *= .95f;
        } else {
            const Figure& to = loud || (count && layout.strokes[ch] < 0) ? deep : figure;
            int same = 0;
            for (auto& s : mine) same += strikes(to, s.at);
            const bool fits = same * 4 >= count * 3 && count <= (int)to.size() + 1;
            // In even steps, some of them may be missing.
            bool even = count >= 6;
            float step = beats;
            for (int i = 1; i < count; ++i) step = std::min(step, mine[(size_t)i].at - mine[(size_t)i - 1].at);
            int long_ = 0;
            for (int i = 1; even && i < count; ++i) {
                const float x = (mine[(size_t)i].at - mine[(size_t)i - 1].at) / std::max(step, .05f);
                even = std::fabs(x - std::round(x)) < .15f, long_ += x > 1.5f;
            }
            even &= long_ * 5 <= count;
            if (fits) { if (spoken) for (auto& n : out) n.vel *= peak ? .92f : .82f; }
            else if (even && !loud && !spoken && !stream && to.size() < 7) {
                // Even steps go with any figure, as long as they lean on its accents.
                stream = true;
                for (auto& n : out) n.vel *= strikes(to, n.beat) ? 1.04f : .74f;
            } else {
                const int most = loud ? spoken && !peak ? 5 : 8 : std::clamp(count, 2, spoken ? 3 : 5);
                out = lock(own, to, chords, most, patch[ch]);
                if (spoken) for (auto& n : out) {
                    n.vel *= peak ? .92f : .82f;
                    if (loud && !peak) n.mute = std::max(n.mute, .8f), n.dur = std::min(n.dur, .3f);
                }
            }
            if (who == layout.reply && !open.empty()) {
                std::erase_if(out, [&](const NoteOut& n) { return inside(n.beat); });
                for (auto& n : out) for (auto& w : open) if (n.beat < w.first) n.dur = std::max(.1f, std::min(n.dur, w.first - n.beat));
                for (auto n : own) if (inside(n.beat)) n.vel = std::min(1.f, n.vel * 1.06f), out.push_back(n);
            }
        }
        for (auto& n : out) then.push_back({n, who, from});
    };
    for (const int ch : kBody) rewrite(ch);

    // The bass keeps his notes and takes the rhythm of whoever gives it. On a dance floor he belongs to the kick.
    std::vector<NoteOut> bass;
    for (auto& x : all) if (x.note.ch / 2 == CBass) bass.push_back(x.note);
    if (!bass.empty() && low != rule && !(floor_ && low == beat)) {
        for (auto& n : lock(bass, deep, chords, 8, patch[CBass])) then.push_back({n, low, CBass});
        bass.clear();
    }
    for (auto& n : bass) then.push_back({n, low, CBass});
    for (auto& x : all) {
        const int ch = x.note.ch / 2;
        if (ch == CBass || std::find(std::begin(kBody), std::end(kBody), ch) != std::end(kBody)) continue;
        if (spoken && !peak && (ch == CPerc || ch == CHats)) x.note.vel *= .88f;
        then.push_back(x);
    }
    all = std::move(then);

    // Feet that run on in even steps leave no room for words. They strike with the guitars, and run while he takes a breath.
    if (spoken && !peak && !floor_ && (float)std::count_if(all.begin(), all.end(), [](auto& x) { return x.note.ch / 2 == CKick; }) > 3.4f * beats * 60 / (float)bpm) {
        std::vector<NoteOut> loud, soft;
        for (auto& x : all) if (const int ch = x.note.ch / 2; std::find(std::begin(kBody), std::end(kBody), ch) != std::end(kBody) && amplified(patch[ch])) loud.push_back(x.note); else if (ch == CBass) soft.push_back(x.note);
        Figure riff = figureOf(loud, CBass, CStab);
        if (riff.size() < 2) {
            riff = figureOf(soft, CBass, CBass);
            std::stable_sort(riff.begin(), riff.end(), [](auto& a, auto& b) { return a.weight > b.weight; });
            if (riff.size() > 5) riff.resize(5);
        }
        std::erase_if(all, [&](const Heard& x) {
            const float at = x.note.beat;
            return x.note.ch / 2 == CKick && at > kWith && !strikes(riff, at) && std::none_of(breaths.begin(), breaths.end(), [&](auto& w) { return at > w.first - kWith && at < w.second - kWith; });
        });
    }

    if (punch >= 0) {
        for (int ch = CBass; ch <= CStab; ++ch) {
            if (ch == CLead || ch == CCounter || layout.held[ch]) continue;
            std::vector<NoteOut> own;
            int who = 0, from = ch;
            float loudest = 0;
            for (auto& x : all) if (x.note.ch / 2 == ch) own.push_back(x.note), who = x.who, from = x.from, loudest = std::max(loudest, x.note.vel);
            if (own.empty()) continue;
            std::erase_if(all, [&](const Heard& x) { return x.note.ch / 2 == ch && x.note.beat > punch - .3f && x.note.beat < punch + .45f && std::fabs(x.note.beat - punch) >= kWith; });
            for (auto& x : all) if (x.note.ch / 2 == ch && x.note.beat < punch - .3f) x.note.dur = std::min(x.note.dur, punch - x.note.beat);
            if (std::none_of(all.begin(), all.end(), [&](const Heard& x) { return x.note.ch / 2 == ch && std::fabs(x.note.beat - punch) < kWith; }))
                for (auto& n : lock(own, {{punch, 1, .5f}}, chords, 1, patch[ch])) all.push_back({n, who, from});
            for (auto& x : all) if (x.note.ch / 2 == ch && std::fabs(x.note.beat - punch) < kWith) x.note.vel = std::max(x.note.vel, std::min(1.f, 1.05f * loudest)), x.note.mute = 0, x.note.dur = std::max(x.note.dur, .4f);
        }
        if (!floor_ && drummerHas(CKick) && std::none_of(all.begin(), all.end(), [&](const Heard& x) { return (x.note.ch / 2 == CKick || x.note.ch / 2 == CSnare) && std::fabs(x.note.beat - punch) < .12f; }))
            all.push_back({NoteOut{punch, .3f, CKick * 2, (float)Kick, .95f}, beat, CKick});
    }

    // The last words of a thought alone. Everybody strikes once more and is back on the next one.
    if (spoken && bar == layout.stop) {
        const float cut = layout.stopAt;
        int left = 0;
        for (int i = (int)(cut * 4) + 1; i < steps; ++i) left += said[(size_t)i];
        if (left >= 3) {
            std::erase_if(all, [&](const Heard& x) { return x.note.ch / 2 != CVoice && x.note.beat > cut + kWith; });
            for (auto& x : all) if (x.note.ch / 2 != CVoice) x.note.dur = std::max(.1f, std::min(x.note.dur, cut + .3f - x.note.beat));
            stopped = pieceBar;
        }
    } else if (stopped == pieceBar - 1 && pieceBar > 0) {
        if (drummerHas(CCym) && std::none_of(all.begin(), all.end(), [](const Heard& x) { return x.note.ch / 2 == CCym && x.note.beat < .1f; }))
            all.push_back({NoteOut{0, 2, CCym * 2, (float)Crash, .82f}, beat, CCym});
    }
}

// A genre with a small share has not much to say. Its rapper comes for some of the verses, and the first ones are his.
void Composer::thinWords() {
    const int word = rapper();
    if (word < 0) return;
    const float share = portion(word), part = clampf(share / .42f, .25f, 1);
    if (part >= 1) return;
    int count = 0, before = -1;
    bool keep = true;
    std::erase_if(turns, [&](const Turn& t) {
        if (singers()[(size_t)vocal[t.who].singer].sings()) return false;
        if (t.bar / 8 != before) before = t.bar / 8, keep = std::ceil((float)(count + 1) * part - .001f) > std::ceil((float)count * part - .001f), ++count;
        return !keep && t.bar >= pieceBar;
    });
}

}  // namespace mg
