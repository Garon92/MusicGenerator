// Between two lines of a song somebody of the band replies: a lick, a figure of the horns, a broken chord, a few
// backing singers or the end of the line once more. The first verse belongs to the singer, who gets a reply only where
// a thought ends. Later the band talks more, and a chorus brings the same reply every time it returns. A guest of
// another genre does all this himself (duet.cpp).
#include <array>
#include "singers.h"
#include "stage.h"

namespace mg {

namespace {

// What people say between the lines in a genre, and in how many of its songs.
// b a lick of the blues scale, p of five notes, d a run along the scale, a broken chords, h horns in two voices, e an echo of the tune.
struct Custom { std::string_view genres; char way; float often; };
constexpr Custom customs[] = {
    {" blues rock hardrock grunge alternativerock latinrock psychedelicrock progressiverock ", 'b', .9f},
    {" country countrypop bluegrass folkrock poprock soul neosoul rb gospel motown funk acidjazz newjackswing jazzballad popballad reggae dub afrobeats kizomba triphop downtempo ", 'p', .9f},
    {" swing bigband jazz dixieland electroswing ska salsa merengue cumbia mariachi banda ranchera corrido norteno sertanejo disco soca polka ", 'h', 1.f},
    {" filmi dangdut fado irishfolk celtic folk symphonicmetal turkishpop arabpop mandopop flamenco opera ", 'd', 1.f},
    {" bachata bossa samba pagode indiefolk singersongwriter acousticpop latinpop ", 'a', .95f},
    {" pop synthpop electropop dancepop indiepop indie bedroompop kpop jpop citypop newwave hyperpop tropicalhouse synthwave nudisco ", 'e', .75f},
};
const Custom* customOf(std::string_view genre) {
    const std::string name = " " + std::string(genre) + " ";
    for (auto& h : customs) if (h.genres.find(name) != std::string_view::npos) return &h;
    return nullptr;
}

struct Post { float at; uint16_t chord, scale; bool firm; };

// A line of so many tones from one height to another: small steps, tones of the chord where the beat falls and at the end.
std::vector<int> lineOf(const std::vector<Post>& steps, float from, float to, float arch, int lo, int hi, char way, Rng& r) {
    const size_t n = steps.size(), wide = (size_t)(hi - lo + 1);
    std::vector<std::vector<float>> cost(n, std::vector<float>(wide, 1e9f));
    std::vector<std::vector<int>> before(n, std::vector<int>(wide, -1));
    auto leap = [&](int d) {
        if (way == 'a') return d == 0 ? 1.5f : d < 3 ? .6f : d < 6 ? 0.f : d < 10 ? .3f : 1.8f;
        if (way == 'h') return d == 0 ? .35f : d < 3 ? 0.f : d < 6 ? .15f : d < 8 ? .5f : 1.6f;
        return d == 0 ? 1.2f : d < 3 ? 0.f : d < 5 ? .15f : d < 8 ? .6f : 1.9f;
    };
    for (size_t i = 0; i < n; ++i) {
        const float x = n > 1 ? (float)i / (float)(n - 1) : 1.f, path = lerp(from, to, x) + arch * 4 * x * (1 - x);
        const bool last = i + 1 == n;
        for (size_t k = 0; k < wide; ++k) {
            const int pitch = lo + (int)k, bit = 1 << mod(pitch, 12);
            const float luck = .15f * r.f();
            if (!(steps[i].chord & bit) && (last || way == 'a' || !(steps[i].scale & bit))) continue;
            const float own = .12f * std::fabs((float)pitch - path) + (steps[i].chord & bit ? 0.f : steps[i].firm ? 1.3f : .2f) + luck;
            if (!i) cost[i][k] = own;
            else for (size_t j = 0; j < wide; ++j) if (const float c = cost[i - 1][j] + own + leap(std::abs((int)k - (int)j)); c < cost[i][k]) cost[i][k] = c, before[i][k] = (int)j;
        }
    }
    std::vector<int> out(n);
    int k = (int)(std::min_element(cost[n - 1].begin(), cost[n - 1].end()) - cost[n - 1].begin());
    if (cost[n - 1][(size_t)k] >= 1e9f) return {};
    for (size_t i = n; i-- > 0; k = before[i][(size_t)k]) out[i] = lo + k;
    return out;
}

// Rhythms, read backwards from the tone that the reply is aiming at.
constexpr std::array<std::string_view, 6> kEighths{"1101", "111", "1011", "0111", "11011", "1111"};
constexpr std::array<std::string_view, 6> kSixteenths{"1111011", "11111", "1101101", "0110111", "111111", "1011011"};
constexpr std::array<std::string_view, 6> kHorns{"101", "11", "1011", "011", "0101", "110"};
constexpr std::array<std::string_view, 4> kBroken{"1111", "111", "11111", "1101"};

}  // namespace

// An instrument that stands for a singer is out of place next to a real one, except where people are used to backing singers.
int Composer::soloist(uint64_t seed, int avoid, std::string* bank) const {
    static constexpr std::string_view kBacked = " gospel soul motown neosoul rb disco newjackswing nudisco afrobeats soca reggae pop synthpop electropop dancepop poprock indiepop bedroompop kpop jpop hyperpop citypop edm ";
    int p = choosePatch(have, spec, RLead, seed, avoid, bank);
    if (generation < ReplyGeneration || vocal[0].singer < 0 || !singers()[(size_t)vocal[0].singer].sings() || spec.lead < 0) return p;
    if (kBacked.find(" " + std::string(book()[(size_t)spec.lead].id) + " ") != std::string_view::npos) return p;
    // A voice cut to pieces is a different matter, it belongs to the drums.
    auto stands = [&] { return p >= 0 && std::string_view(patches()[(size_t)p].fam) == "voice" && patches()[(size_t)p].kind != Kind::Chop; };
    for (uint64_t k = 1; k <= 12 && stands(); ++k) p = choosePatch(have, spec, RLead, combine(seed, k), avoid, bank);
    return p;
}

// Whether a word of the song sounds in a sixteenth, counted from the beginning of this bar.
bool Composer::sungAt(int step) const {
    for (auto& t : turns) {
        const Span span = spanOf(t);
        const float stride = vocal[t.who].stride, at = span.begin + ((float)(pieceBar - t.bar) * beats + (float)step / 4) * stride;
        if (at < span.in - .12f || at > span.out - .02f) continue;
        if (at < 0) return true;
        const std::string_view words = blockOf(t).words;
        for (int k = (int)(at * 4 + .01f), n = std::max(1, (int)stride); n > 0; ++k, --n) if (k < (int)words.size() && words[(size_t)k] != '.') return true;
    }
    return false;
}

void Composer::replySinger(BarOut& o) {
    if (generation < ReplyGeneration || cast.guest >= 0 || !speaking || metre != 4) return;
    const Turn* now = turnIn(pieceBar);
    if (!now || now->who || !*blockOf(*now).tune) return;
    const Custom* custom = customOf(book()[(size_t)spec.lead].id);
    if (!custom || Rng(combine(pieceSeed, hashStr("reply"))).f() > custom->often) return;
    const bool two = slots[CLead].on && slots[CCounter].on, swap = Rng(combine(pieceSeed, hashStr("who replies"))).chance(.5f);
    if (!slots[CLead].on && !slots[CCounter].on) return;
    const Vocal& v = vocal[0];
    const Singer& singer = singers()[(size_t)v.singer];
    const int home = mod(singer.key + (int)v.shift, 12);
    const float beat = 60.f / (float)o.bpm;

    // The tune as it is sung, in beats from the beginning of this bar.
    std::vector<Sung> tune;
    for (auto& t : turns) if (t.who == 0 && std::abs(t.bar - pieceBar) < 12) {
        const Block& b = blockOf(t);
        const Span span = spanOf(t);
        for (int k = (int)span.begin / 4; k * 4 < (int)std::ceil(span.out); ++k) for (auto n : tuneOf(b, k, home)) {
            const float at = (float)k * 4 + n.beat;
            if (at < span.in - .3f || at >= span.out) continue;
            n.beat = (float)(t.bar - pieceBar) * beats + (at - span.begin) / v.stride, n.dur /= v.stride;
            tune.push_back(n);
        }
    }
    if (tune.empty()) return;                                  // whoever has just come in the middle of a piece may have nothing but words around here
    std::sort(tune.begin(), tune.end(), [](auto& a, auto& b) { return a.beat < b.beat; });
    auto chordAt = [&](float x) {
        const int k = (int)std::floor(x / beats + .001f);
        const size_t at = (size_t)std::max(0, pieceBar + k);
        const BarChords& in = at < chart.size() && !chart[at].empty() ? chart[at] : chordsAt(std::clamp(bar + k, 0, form[sec].bars - 1));
        Chord c = in.front().second;
        for (auto& [from, chord] : in) if (x - (float)k * beats >= from - .01f) c = chord;
        return c;
    };

    // Pauses, from two bars ago to two bars ahead. After the last line of a turn the band has its own tune again.
    constexpr int kReach = 32;
    int stop = (now->bar + now->bars - pieceBar) * 16;
    for (const Turn* t = turnIn(now->bar + now->bars); t && stop < 16 + kReach; t = turnIn(t->bar + t->bars)) stop = (t->bar + t->bars - pieceBar) * 16;
    for (int a = 1 - kReach; a < 16; ++a) {
        if (sungAt(a) || !sungAt(a - 1)) continue;
        int b = a;
        while (b < 16 + kReach && b < stop && !sungAt(b)) ++b;
        if (b <= 0 || b - a < 6) continue;
        const Turn* t = turnIn(pieceBar + (int)std::floor((float)(a - 1) / 16));
        if (!t || t->who) continue;
        const bool chorus = blockOf(*t).use == 'h';
        const int place = (pieceBar - t->bar) * 16 + a;
        const bool thought = (int)((float)((place - 1) / 16) * v.stride) % 4 >= 2;
        const int verses = (int)std::count_if(turns.begin(), turns.end(), [&](const Turn& x) { return x.bar < t->bar && blockOf(x).use != 'h'; });
        if (!chorus && !verses && !thought) continue;
        // Where two people share a tune, one of them replies in the verses and the other one in the choruses.
        const int chan = two && chorus == swap ? CCounter : slots[CLead].on ? CLead : CCounter;
        const Patch& p = patches()[(size_t)slots[chan].patch];
        const std::string_view family = p.fam;
        const char way = family == "voice" && custom->way != 'e' ? 'o' : custom->way;
        const uint16_t scale = scaleMask(home, way == 'b' ? Blues : way == 'p' ? singer.minor ? MinorPenta : MajorPenta : singer.minor ? Aeolian : Ionian);
        // Above a low voice, between the tones of a high one.
        float mean = 0;
        int tones = 0;
        for (int k = 0; k < blockOf(*t).bars; ++k) for (auto& n : tuneOf(blockOf(*t), k, home)) mean += (float)n.pitch, ++tones;
        if (tones < 4) continue;
        mean /= (float)tones;
        const float centre = clampf(mean + 12 <= (float)std::min(p.hi, 84) - 6 ? mean + 12 : mean, (float)p.lo + 6, std::max((float)p.lo + 6, (float)p.hi - 6));
        const int lo = std::max(p.lo, (int)centre - 11), hi = std::min(p.hi, (int)centre + 11);
        if (hi - lo < 9) continue;

        // Time to breathe on both sides, and never longer than a line.
        const float most = std::min(4.f, 2.8f / beat), start = std::ceil(((float)a / 4 + std::max(.25f, .2f / beat)) * 2 - .01f) / 2;
        const float end = std::min((float)b / 4 - std::max(.2f, .15f / beat), start + most);
        if (end - start < 1 || (end - start) * beat < .5f) continue;
        Rng r(combine(combine(pieceSeed, hashStr(chorus ? "refrain" : "line")), (uint64_t)(chorus ? place : place + 1000 * (verses + 1))));
        Rng figure(combine(pieceSeed, hashStr(chorus ? "figure h" : "figure v")));
        auto say = [&](float at, float dur, int pitch, float vel, int who = -1) { if (at > -.01f && at < beats - .01f) note(o, who < 0 ? chan : who, std::max(0.f, at), dur, (float)pitch, vel); };
        auto below = [&](int pitch, float at) {                // a second voice, a third or a sixth lower
            const Chord c = chordAt(at);
            int k = stepInMask(pitch, chordScale(scaleMask(home, singer.minor ? Aeolian : Ionian), c), -2);
            if (!c.has(k)) k = nearestInMask(k, c.mask(), -1);
            return pitch - k > 9 ? stepInMask(pitch, c.mask(), -1) : k;
        };
        auto firm = [](float at) { return std::fabs(at - std::round(at)) < .01f; };
        const float loud = chorus ? .62f : .55f;

        if (way == 'e') {
            // The last tones of the line again, by the instrument, moved to where there is room and to the chord that is there by now.
            size_t last = 0;
            while (last < tune.size() && tune[last].beat < (float)a / 4 - .01f) ++last;
            size_t first = last;
            while (first > 0 && last - first < 5 && tune[first - 1].beat > (float)a / 4 - 2.6f && tune[last - 1].beat - tune[first - 1].beat < end - start - .4f) --first;
            float shift = 0;
            for (; last - first >= 3; ++first) {
                shift = std::ceil(start - tune[first].beat - .01f);
                if (tune[last - 1].beat + shift < end - .3f) break;
            }
            const int up = 12 * (int)std::lround((centre - mean) / 12);
            std::vector<int> line;
            int moves = 0;
            for (size_t i = first; last - first >= 3 && i < last; ++i) {
                const float at = tune[i].beat + shift;
                const Chord c = chordAt(at);
                int k = std::clamp(tune[i].pitch + up, p.lo, p.hi);
                if ((firm(at) || i + 1 == last) && !c.has(k)) k = nearestInMask(k, c.mask());
                else if (!(chordScale(scale, c) >> mod(k, 12) & 1)) k = nearestInMask(k, chordScale(scale, c));
                if (generation >= BandGeneration && (k < p.lo || k > p.hi))
                    k = nearestInMask(std::clamp(k, p.lo, p.hi), firm(at) || i + 1 == last ? c.mask() : chordScale(scale, c), k < p.lo ? 1 : -1);
                moves += !line.empty() && line.back() != k, line.push_back(k);
            }
            if (moves >= 2) {                                  // the same tone over and over is no tune
                for (size_t i = first; i < last; ++i) {
                    const float at = tune[i].beat + shift;
                    say(at, std::max(.15f, std::min(i + 1 < last ? tune[i + 1].beat - tune[i].beat : end - at, 1.5f) * .95f), line[i - first], loud - .03f + .05f * (float)firm(at));
                }
                continue;
            }
        }
        std::vector<Post> steps;
        std::vector<float> ends;
        if (way == 'o') {                                      // backing singers hold a few tones
            const float each = beat < .5f ? 2 : 1;
            for (float x = std::ceil(start); x + .6f < end && steps.size() < 3; x += each) { const Chord c = chordAt(x); steps.push_back({x, c.mask(), c.mask(), true}); }
        } else {
            const bool fine = beat > .72f && way != 'h';
            const float grid = fine ? .25f : .5f;
            float target = std::floor(end - .3f);
            for (float x = target; x >= start + 2 * grid && end - x < 2.6f; --x) if (mod((int)x, 4) == 0) { target = x; break; }
            if (target < start + 2 * grid - .01f) target = start + std::floor((end - start - .25f) / grid + .01f) * grid;
            // The song has a rhythm of its own for this. Where there is not enough room for it, the next one is tried.
            std::vector<float> at;
            auto fit = [&](const auto& shapes, size_t least) {
                const size_t own = (size_t)figure.i((int)shapes.size());
                for (size_t k = 0; k < shapes.size() && at.size() < least; ++k) {
                    const std::string_view shape = shapes[(own + k) % shapes.size()];
                    at = {target};
                    for (size_t j = 0; j < shape.size(); ++j) if (const float x = target - grid * (float)(j + 1); x > start - .01f && shape[j] == '1') at.push_back(x);
                }
            };
            if (way == 'h') fit(kHorns, 2);
            else if (fine) fit(kSixteenths, 4);
            else if (way == 'a') fit(kBroken, 3);
            else fit(kEighths, 3);
            std::reverse(at.begin(), at.end());
            for (float x : at) { const Chord c = chordAt(x); steps.push_back({x, c.mask(), way == 'd' || way == 'h' || way == 'e' ? chordScale(scale, c) : scale, firm(x)}); }
        }
        if (steps.size() < 2) continue;
        const Sung* last = &tune.front();
        for (auto& n : tune) if (n.beat < (float)a / 4) last = &n;
        float from = (float)last->pitch;
        while (from < centre - 6) from += 12;
        while (from > centre + 6) from -= 12;
        const float way_ = ((float)last->pitch < mean) == r.chance(.8f) ? 1.f : -1.f, to = clampf(from + way_ * (3 + 4 * r.f()), (float)lo + 1, (float)hi - 1);
        const auto line = lineOf(steps, from, to, r.range(-1.f, 3.f) * way_, lo, hi, way, r);
        if (line.empty()) continue;
        // A wind instrument has one tone at a time, so its second voice needs a second player.
        int second = way == 'h' || way == 'o' ? p.mono ? two ? CLead + CCounter - chan : -1 : chan : -1;
        if (second >= 0 && second != chan) {
            const std::string_view mate = patches()[(size_t)slots[second].patch].fam;
            if (mate != family && !((mate == "brass" || mate == "sax" || mate == "wind") && (family == "brass" || family == "sax" || family == "wind"))) second = -1;
        }
        for (size_t i = 0; i < line.size(); ++i) {
            const bool ends_ = i + 1 == line.size();
            const float at = steps[i].at, room = (ends_ ? end : steps[i + 1].at) - at;
            const float dur = way == 'h' ? std::min(room * .85f, ends_ ? 1.4f : .5f) : std::min(room * .96f, ends_ ? 1.9f : 2.f);
            const float vel = loud - (way == 'o' ? .08f : 0) + .05f * (float)steps[i].firm + .05f * (float)i / (float)line.size();
            say(at, dur, line[i], vel);
            if (const int k = second >= 0 ? below(line[i], at) : 0; second >= 0 && k >= patches()[(size_t)slots[second].patch].lo) say(at, dur, k, vel * .86f, second);
        }
    }
}

}  // namespace mg
