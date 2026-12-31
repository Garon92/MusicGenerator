// What a player can do in one bar of a written arrangement (see scenes.cpp).
#pragma once
#include <initializer_list>
#include "production.h"

namespace mg {

// General MIDI places for the kit, the tokens of style.cpp for hand percussion.
enum Drum : int {
    Kick = 36, Rim = 37, Snare = 38, Clap = 39, Flam = 40, Floor = 41, Hat = 42, Pedal = 44, Low = 45, Open = 46,
    Crash = 49, High = 50, Ride = 51, Bell = 53, Splash = 57,
    CajonB = 33, CajonS = 34, Tamb = 54, Jingle = 55, Cowbell = 56, Frame = 58, BongoH = 60, BongoL = 61,
    Slap = 62, Conga = 63, Tumba = 64, Doum = 65, Tek = 66, AgogoH = 67, AgogoL = 68, Cabasa = 69, Shaker = 70, Soft = 71,
    Guiro = 73, Scrape = 74, Clave = 75, WoodH = 76, WoodL = 77, Vibraslap = 79, Muted = 80, Triangle = 81, Chimes = 83,
    BassDrum = 35, Gong = 85, CymbalRoll = 86, Ghe = 90, Bend = 91, Ke = 92, Te = 93, Tun = 100, Na = 110
};

// A tune grown from one rhythmic idea. Its first bar states the motif, the next
// ones move it to the current chord, and the last one closes the phrase.
struct Tune {
    std::vector<const char*> cells;             // bar rhythms: X on a chord tone, x free, - held
    int lo = 60, hi = 84, centre = 70;
    float v = 0.84f, gate = 0.92f;
    int bars = 4;                               // length of the phrase
    int leap = 2;                               // widest step inside the motif, in scale steps
    bool five = false;                          // only the pentatonic notes of the key
    int under = 0, second = -1;                 // the second voice, in chord-aware scale steps below
    float grace = 0;                            // how often an accent is approached from the neighbour
    int salt = 0;
    int land = 0;                               // cadence on the root (0), third (1) or fifth (2)
};

struct Stage {
    Composer& c;
    BarOut& o;
    const Style& style;
    const Composer::Section& part;
    char l;                    // section letter, or the closest one this score knows
    int bar, bars, turn;       // place in the section, and how often it has been here before
    int in4, in8;
    int passed;                // bars since the piece began
    float beats;
    bool last, peak, solo;     // solo: the genre plays alone, not as a guest
    uint64_t seed;

    Stage(Composer& composer, BarOut& out, const Style& s, char letter = 0)
        : c(composer), o(out), style(s), part(composer.form[composer.sec]), l(letter ? letter : known(s, part.letter)),
          bar(composer.bar), bars(part.bars), turn(part.turn), in4(bar % 4), in8(bar % 8), passed(composer.pieceBar), beats(composer.beats),
          last(bar + 1 == bars), peak(l == 'b' || l == 'd'), solo(!composer.spec.blend), seed(composer.pieceSeed) {}

    static bool has(const Style& s, char letter) {
        auto in = [&](const SongForm& f) { return std::any_of(f.begin(), f.end(), [&](auto& p) { return p.first == letter; }); };
        return in(s.form) || std::any_of(s.alternatives.begin(), s.alternatives.end(), in);
    }
    // A guest follows the form of the host and may be asked for a section its own songs never have.
    static char known(const Style& s, char letter) {
        const char* close = letter == 'b' ? "bda" : letter == 'd' ? "dba" : letter == 'p' ? "pua" : letter == 'u' ? "upa" : letter == 'c' ? "cka" :
                            letter == 'k' ? "kca" : letter == 's' ? "sdba" : letter == 'o' ? "oa" : letter == 'e' ? "eo" : letter == 'i' ? "ia" : "";
        for (const char* x = close; *x; ++x) if (has(s, *x)) return *x;
        return letter;
    }
    bool dealt() const { return c.generation >= LineUpGeneration; }   // the choices below go round like cards
    // Choices that last the whole piece, or one section wherever it returns.
    int pick(int n, int salt) const {
        if (dealt()) return c.card(n, combine(hashStr(style.id), 7000 + (uint64_t)salt));
        return Rng(combine(seed, 7000 + (uint64_t)salt)).i(n);
    }
    int vary(int n, int salt) const {
        const uint64_t part = (uint64_t)l * 16 + (uint64_t)(turn % 2);
        if (dealt()) return c.card(n, combine(combine(hashStr(style.id), 8000 + (uint64_t)salt), part));
        return Rng(combine(combine(seed, 8000 + (uint64_t)salt), part)).i(n);
    }
    const char* any(std::initializer_list<const char*> v, int salt) const { return v.begin()[pick((int)v.size(), salt)]; }
    const char* each(std::initializer_list<const char*> v, int salt) const { return v.begin()[vary((int)v.size(), salt)]; }
    bool on(int ch) const { return c.slots[ch].on; }
    const Patch& patch(int ch) const { return patches()[(size_t)std::max(0, c.slots[ch].patch)]; }
    bool is(int ch, std::string_view id) const { return on(ch) && patch(ch).id == id; }
    bool minor() const { return isMinor(c.material(part.letter).mode); }
    int home() const { return c.tonic; }
    bool in2() const { return bar % 2 == 1; }
    float x() const { return (float)bar / (float)std::max(1, bars - 1); }

    const Composer::BarChords& harmony() const { return c.chordsAt(bar); }
    Chord chord(float beat) const { return c.chordAt(harmony(), beat); }
    Chord next() const { return c.chordsAfter().front().second; }
    // A song may bring a chord in the middle of a bar, where the genre's own charts have none. Everybody arrives with it.
    bool arrives(float beat) const {
        if (beat < 0.1f || c.generation < RepertoireGeneration || !(c.tuneful() || c.songster())) return false;
        for (const auto& [at, chord] : harmony()) if (std::fabs(at - beat) < 0.01f) return true;
        return false;
    }
    uint16_t key() const { return c.keyMask(c.material(part.letter).mode); }
    uint16_t scale(const Chord& ch, bool five = false) const {
        if (!five) return chordScale(key(), ch);
        return (uint16_t)(scaleMask(c.tonic, minor() ? MinorPenta : MajorPenta));
    }

    // ---- grids: one character per step, four beats long; "3:" covers three. Bars are split by '|' and repeat.
    template <class F> void steps(std::string_view g, int index, F&& f) const {
        float span = 4;
        if (g.size() > 2 && g[1] == ':') { span = (float)(g[0] - '0'); g.remove_prefix(2); }
        int n = 1 + (int)std::count(g.begin(), g.end(), '|');
        for (index %= n; index > 0; --index) g.remove_prefix(g.find('|') + 1);
        if (size_t e = g.find('|'); e != g.npos) g = g.substr(0, e);
        const float step = span / (float)g.size();
        for (float from = 0; from < beats - 0.01f; from += span)
            for (size_t i = 0; i < g.size(); ++i) {
                if (g[i] == '.' || g[i] == '-') continue;
                const float at = from + (float)i * step;
                if (at > beats - 0.01f) return;
                size_t j = i + 1;
                while (j < g.size() && g[j] == '-') ++j;
                f(g[i], at, (float)(j - i) * step);
            }
    }
    static float force(char k) {
        return k >= '1' && k <= '9' ? (float)(k - '0') / 9.2f : k == 'X' ? 0.95f : k == 'x' ? 0.74f : k == 'o' ? 0.46f : k == 'g' ? 0.24f : 0.f;
    }
    NoteOut* put(int ch, float at, float dur, float key, float v, float ms = 0) {
        if (at > beats - 0.01f) return nullptr;             // a fill written for four beats, in a shorter bar
        const size_t n = o.notes.size();
        c.note(o, ch, at, dur, key, std::min(1.f, v), ms);
        return o.notes.size() > n ? &o.notes.back() : nullptr;
    }
    static int laneOf(int key) {
        if (key == Kick) return CKick;
        if (key == Rim || key == Snare || key == Clap || key == Flam) return CSnare;
        if (key == Hat || key == Pedal || key == Open || key == Ride || key == Bell) return CHats;
        return CCym;
    }
    // The kit. An acoustic kit borrows the clap from the percussionist.
    void kit(int key, std::string_view g, float gain = 1, float ms = 0) {
        int ch = laneOf(key);
        if (key == Clap && !c.slots[CSnare].bank.starts_with("syn:")) ch = CPerc;
        steps(g, bar, [&](char k, float at, float) { put(ch, at, 0.4f, (float)key, force(k) * gain, ms); });
    }
    void hand(int key, std::string_view g, float gain = 1, float ms = 0) {
        steps(g, bar, [&](char k, float at, float d) { put(CPerc, at, std::max(0.4f, d), (float)key, force(k) * gain, ms); });
    }
    void hit(int key, float at, float v) { put(laneOf(key), at, 0.4f, (float)key, v); }

    // ---- bass. 1 root, 8 octave, v fifth below, h seventh below, s sixth below, 2-7 above the root,
    // a and b lead into the next note's root from below or above, w from a whole step below, x is a dead note.
    void low(std::string_view g, int reg, float v = 0.86f, float gate = 0.92f, float slide = 0) {
        if (!on(CBass)) return;
        steps(eased(g, true), bar, [&](char k, float at, float d) {
            const Chord ch = chord(at);
            const int root = production::registerAt(ch.bass, reg);
            const uint16_t m = scale(ch);
            auto degree = [&](int n) { return stepInMask(root, m, n - 1); };
            const Chord to = at + d >= beats - 0.05f ? next() : chord(at + d);
            int goal = production::registerAt(to.bass, reg);
            if (goal - root > 7) goal -= 12;
            if (root - goal > 7) goal += 12;
            float key = (float)root, vel = v, dur = d * gate;
            // Where the harmony moves inside the bar, the bass says so.
            if (at > 0.01f && std::strchr("234567hsv", k) && std::any_of(harmony().begin(), harmony().end(), [&](auto& x) { return std::fabs(x.first - at) < 0.02f; })) k = '1';
            if (std::strchr("abw", k) && arrives(at)) k = '1';
            switch (k) {
            case '8': case 'O': key += 12; break;
            case '9': key = (float)degree(9); break;
            case '5': key = (float)(root + ch.fifth); break;
            case 'v': key = (float)(root + ch.fifth - 12); break;
            case '3': key = (float)(ch.third > 0 ? root + ch.third : degree(3)); break;
            case '7': key = (float)(ch.seventh > 0 ? root + ch.seventh : degree(7)); break;
            case 'h': key = (float)((ch.seventh > 0 ? root + ch.seventh : degree(7)) - 12); break;
            case 's': key = (float)(degree(6) - 12); break;
            case '2': case '4': case '6': key = (float)degree(k - '0'); break;
            case 'a': key = (float)(goal - 1); vel *= 0.92f; break;
            case 'b': key = (float)(goal + 1); vel *= 0.92f; break;
            case 'w': key = (float)(goal - 2); vel *= 0.92f; break;
            case 'x': vel *= 0.42f; dur = 0.09f; break;
            default: break;
            }
            vel *= at < 0.01f ? 1.f : std::fmod(at, 1.f) < 0.01f ? 0.95f : 0.89f;
            if (auto* n = put(CBass, at, dur, key, vel)) {
                if (k == 'x') n->mute = 0.8f;
                if (slide != 0 && at > 0.01f) { n->slide = slide; n->slideTime = 0.09f; }
            }
        });
    }

    // ---- chords. X x o strike and hold, T t clipped, m muted strings, D U full and d u partial strums,
    // digits pick one voice of the shape (1 lowest), r and f the root and fifth below it.
    void comp(int ch, std::string_view g, Voicing shape, int size, int lo, int hi, float v = 0.8f, float strum = 0, float gate = 0.95f) {
        if (!on(ch)) return;
        steps(eased(g, false), bar, [&](char k, float at, float d) {
            const Chord h = chord(at);
            if (k == 'r' || k == 'f') {
                const int root = production::registerAt(h.bass, std::max(patch(ch).lo, 40));
                put(ch, at, d * gate, (float)(k == 'r' ? root : root + h.fifth - (root + h.fifth > 52 ? 12 : 0)), v * 0.95f);
                return;
            }
            auto notes = voiceChord(h, shape, size, lo, hi, c.lastVoicing[ch]);
            if (notes.empty()) return;
            c.lastVoicing[ch] = notes;
            if (k >= '1' && k <= '9') {
                const int i = k - '1';
                put(ch, at, d * gate, (float)(notes[(size_t)i % notes.size()] + 12 * (i / (int)notes.size())), v);
                return;
            }
            float vel = v * (k == 'X' || k == 'D' || k == 'T' ? 1.f : k == 'U' ? 0.9f : k == 'x' || k == 't' || k == 'd' ? 0.8f : k == 'u' ? 0.68f : k == 'm' ? 0.55f : 0.55f);
            float dur = k == 'T' || k == 't' ? std::min(d, 0.17f) : k == 'm' ? 0.07f : d * gate;
            const bool up = k == 'U' || k == 'u', some = k == 'd' || k == 'u' || k == 'm';
            const bool held = !some && k != 'T' && k != 't' && d > 0.4f;
            if (held && at > 0.01f && style.lively > 0) regroup(notes, ch, at, lo, hi);
            if (held) if (const int under = handBelow(ch, h, notes)) put(ch, at, dur, (float)under, vel * style.body);
            const int n = (int)notes.size(), from = some && n > 3 ? n - 3 : 0;
            for (int i = from; i < n; ++i) {
                const int order = up ? n - 1 - i : i - from;
                auto* q = put(ch, at, dur, (float)notes[(size_t)i], vel * (up && i == from ? 0.8f : 1.f), strum * (float)order);
                if (q && k == 'm') q->mute = 0.95f;
            }
        });
    }
    // Held through the bar, struck again only where the chord changes.
    void bed(int ch, Voicing shape, int size, int lo, int hi, float v = 0.6f, float swell = 0) {
        if (!on(ch)) return;
        const auto& h = harmony();
        for (size_t i = 0; i < h.size(); ++i) {
            const float at = h[i].first, end = i + 1 < h.size() ? h[i + 1].first : beats;
            auto notes = voiceChord(h[i].second, shape, size, lo, hi, c.lastVoicing[ch]);
            c.lastVoicing[ch] = notes;
            if (notes.empty()) continue;
            const float length = end - at + 0.04f;
            // One voice leaves the chord for a neighbour and comes back, or arrives there late.
            Rng w(combine(combine(seed, 560 + (uint64_t)ch), (uint64_t)l * 64 + (uint64_t)(bar % 8) * 4 + i));
            const int mover = length > 1.9f && w.chance(style.lively * 1.6f) ? w.i((int)notes.size()) : -1;
            const bool late = w.chance(.4f);
            const int way = w.chance(.62f) ? 1 : -1;
            if (const int under = handBelow(ch, h[i].second, notes)) if (auto* q = put(ch, at, length, (float)under, v * style.body)) q->swell = swell;
            for (int j = 0; j < (int)notes.size(); ++j) {
                const float key = (float)notes[(size_t)j];
                if (j != mover) { if (auto* q = put(ch, at, length, key, v)) q->swell = swell; continue; }
                const float next = (float)stepInMask(notes[(size_t)j], scale(h[i].second), way), turn = late ? std::min(1.f, length * .5f) : length > 3.5f ? length * .5f : length * .5f, back = late ? length : std::min(length, turn + 1.f);
                if (late) { put(ch, at, turn, next, v); put(ch, at + turn, length - turn, key, v * .96f); continue; }
                if (auto* q = put(ch, at, turn, key, v)) q->swell = swell;
                put(ch, at + turn, back - turn, next, v);
                if (length - back > .2f) put(ch, at + back, length - back, key, v * .96f);
            }
        }
    }
    // The left hand, the low strings of a guitar, the lowest desk of the section: root or fifth in the octave above the bass.
    int handBelow(int ch, const Chord& h, const std::vector<int>& notes) const {
        const Patch& p = patch(ch);
        if (style.body <= 0 || notes.size() < 2) return 0;
        const int bottom = std::max(p.lo, 43), top = notes.front() - 4;
        const int root = production::registerAt(h.root, bottom), fifth = production::registerAt(h.root + h.fifth, bottom);
        return root <= std::min(top, 55) ? root : fifth <= std::min(top, 55) ? fifth : 0;
    }
    // Hands that play the same chord twice seldom take the same grip.
    void regroup(std::vector<int>& notes, int ch, float at, int lo, int hi) const {
        Rng w(combine(combine(seed, 550 + (uint64_t)ch), (uint64_t)l * 256 + (uint64_t)(bar % 4) * 32 + (uint64_t)std::lround(at * 4)));
        if (notes.size() < 3 || !w.chance(style.lively)) return;
        if (w.chance(.55f) && notes.front() + 12 <= hi + 3) notes.front() += 12;
        else if (notes.back() - 12 >= lo - 3) notes.back() -= 12;
        std::sort(notes.begin(), notes.end());
        notes.erase(std::unique(notes.begin(), notes.end()), notes.end());
    }

    static uint64_t nameOf(std::string_view g) {
        uint64_t name = 1469598103934665603ull;
        for (char k : g) name = (name ^ (uint64_t)(uint8_t)k) * 1099511628211ull;
        return name;
    }
    // A player does not hit every weak stroke on the page either. Each piece leaves out up to two of them (never in a
    // pattern without accents, where the even stroke is the point) and leads the bass into the next note its own way.
    std::string eased(std::string_view g, bool bass) const {
        std::string text(g);
        Rng r(combine(combine(seed, 77), nameOf(g)));
        std::vector<size_t> weak;
        bool accents = bass;
        for (size_t i = g.size() > 2 && g[1] == ':' ? 2 : 0; i < g.size(); ++i) {
            const char k = g[i];
            if (bass && (k == 'a' || k == 'b' || k == 'w')) text[i] = "aabw"[r.i(4)];
            if (bass ? k == 'x' : k == 'x' || k == 't' || k == 'u' || k == 'd' || k == 'm') weak.push_back(i);
            accents |= !bass && k >= 'A' && k <= 'Z';
        }
        if (accents && weak.size() > 1) for (int k = r.i(3); k > 0; --k) text[weak[(size_t)r.i((int)weak.size())]] = '.';
        return text;
    }
    // No two pieces play the same riff: up to three notes off the beat move to the next higher or lower note of the
    // same line. Its rhythm, its first note, its cadence and its range stay.
    std::string turned(std::string_view g) const {
        struct Tone { size_t at, size; int step, height; };
        std::vector<Tone> tones;
        const size_t from = g.size() > 2 && g[1] == ':' ? 2 : 0;
        int step = 0;
        for (size_t i = from; i < g.size();) {
            if (g[i] == ' ') { ++i; continue; }
            if (g[i] == '|') { step = 0; ++i; continue; }
            size_t e = i;
            int height = 0;
            bool plain = true;
            while (e < g.size() && g[e] != ' ' && g[e] != '|') {
                const char k = g[e++];
                if (k >= '1' && k <= '9') height += k - '0';
                else if (k == '\'') height += 7;
                else if (k == ',') height -= 7;
                else plain = false;                                     // a rest, an accent, an accidental or a slide
            }
            if (plain) tones.push_back({i, e - i, step, height});
            ++step;
            i = e;
        }
        std::string text(g);
        if (tones.size() < 5) return text;
        Rng r(combine(seed, nameOf(g)));
        std::map<int, std::string> pool;
        for (auto& x : tones) pool.emplace(x.height, std::string(g.substr(x.at, x.size)));
        std::map<std::pair<int, int>, std::string> change;              // a bar and its repeat turn the same way
        for (int k = 1 + r.i(3); k > 0; --k) {
            const auto& x = tones[(size_t)(1 + r.i((int)tones.size() - 2))];
            if (x.step % 4 == 0) continue;
            auto it = pool.find(x.height);
            const bool up = r.chance(0.5f);
            if (up ? std::next(it) == pool.end() : it == pool.begin()) continue;
            it = up ? std::next(it) : std::prev(it);
            if (std::abs(it->first - x.height) <= 3) change[{x.step, x.height}] = it->second;
        }
        for (size_t i = tones.size(); i-- > 1;) {
            const auto& x = tones[i];
            if (auto it = change.find({x.step, x.height}); it != change.end() && i + 1 < tones.size()) text.replace(x.at, x.size, it->second);
        }
        return text;
    }

    // ---- a written line. Steps are split by spaces: a degree 1-7 with # or b, ' and , for the octave, ! accent,
    // _ soft, * clipped, m under the palm, / and \ slide in from below or above. In the key, or from the root of the chord.
    struct Line {
        bool onChord = false;
        float v = 0.82f, gate = 0.93f;
        int under = 0, second = -1;        // scale steps to the second voice and its channel
        float ms = 0;
        int index = -1;                    // which bar of the line, -1: follow the section
        bool own = true;                   // the piece may turn a few of the weaker notes its own way
        int stack = 0;                     // 1 a fifth on top of every open note, 2 the octave too
    };
    void line(int ch, std::string_view written, int centre, Line how) {
        if (!on(ch)) return;
        const std::string mine = how.own ? turned(written) : std::string(written);
        std::string_view g = mine;
        float span = 4;
        if (g.size() > 2 && g[1] == ':') { span = (float)(g[0] - '0'); g.remove_prefix(2); }
        int n = 1 + (int)std::count(g.begin(), g.end(), '|');
        for (int i = (how.index < 0 ? bar : how.index) % n; i > 0; --i) g.remove_prefix(g.find('|') + 1);
        if (size_t e = g.find('|'); e != g.npos) g = g.substr(0, e);
        std::vector<std::string_view> t;
        for (size_t i = 0; i < g.size();) {
            if (g[i] == ' ') { ++i; continue; }
            size_t e = std::min(g.find(' ', i), g.size());
            t.push_back(g.substr(i, e - i));
            i = e;
        }
        if (t.empty()) return;
        const float step = span / (float)t.size();
        const int home = nearestInMask(centre, (uint16_t)(1u << mod(c.tonic, 12)));
        for (size_t i = 0; i < t.size(); ++i) {
            if (t[i] == "." || t[i] == "-") continue;
            const float at = (float)i * step;
            if (at > beats - 0.01f) break;
            size_t j = i + 1;
            while (j < t.size() && t[j] == "-") ++j;
            float dur = (float)(j - i) * step * how.gate, vel = how.v, slide = 0, palm = 0;
            int degree = 1, bend = 0, octave = 0;
            for (char k : t[i]) {
                if (k >= '1' && k <= '9') degree = k - '0';
                else if (k == '#') ++bend;
                else if (k == 'b') --bend;
                else if (k == '\'') ++octave;
                else if (k == ',') --octave;
                else if (k == '!') vel *= 1.14f;
                else if (k == '_') vel *= 0.72f;
                else if (k == '*') dur = std::min(dur, 0.14f);
                else if (k == 'm') palm = 0.9f, vel *= 0.9f;
                else if (k == '/') slide = -2;
                else if (k == '\\') slide = 2;
            }
            const Chord h = chord(at);
            const uint16_t m = how.onChord ? scale(h) : key();
            const int root = how.onChord ? nearestInMask(centre, (uint16_t)(1u << mod(h.root, 12))) : home;
            int pitch = stepInMask(root, m, degree - 1) + bend + 12 * octave;
            // A riff stays in its key while chords pass above it.
            if ((!how.onChord || (ch == CBass && c.generation >= ReplyGeneration)) && !h.has(pitch) && arrives(at)) pitch = nearestInMask(pitch, (uint16_t)(1u << mod(h.bass, 12)));
            for (int top : {0, 7, 12}) {
                if (top && (palm > 0 || how.stack < (top == 7 ? 1 : 2))) continue;
                auto* q = put(ch, at, dur, (float)(pitch + top), vel * (top ? 0.9f : 1.f), how.ms + 0.25f * (float)top);
                if (q && slide != 0) { q->slide = slide; q->slideTime = 0.07f; }
                if (q) q->mute = palm;
            }
            if (how.second >= 0 && on(how.second)) {
                int below = stepInMask(pitch, m, how.under);
                if (at == std::floor(at) || dur > 0.45f) below = nearestInMask(below, h.mask(), 0);
                if (below == pitch) below = stepInMask(pitch, h.mask(), how.under < 0 ? -1 : 1);
                if (auto* q = put(how.second, at, dur, (float)below, vel * 0.86f, how.ms + 3)) if (slide != 0) { q->slide = slide; q->slideTime = 0.07f; }
            }
        }
    }

    // An ostinato of its own for every piece, as text for line(): the attacks of one of the cells, filled with a walk
    // over a few notes. The second bar keeps the beginning and ends differently.
    std::string riff(std::initializer_list<const char*> cells, std::string_view notes, int salt, int bars = 2) const {
        Rng r(combine(seed, 6000 + (uint64_t)salt));
        const std::string_view cell = cells.begin()[r.i((int)cells.size())];
        std::vector<std::string_view> set;
        for (size_t i = 0; i < notes.size();) {
            const size_t e = std::min(notes.find(' ', i), notes.size());
            if (e > i) set.push_back(notes.substr(i, e - i));
            i = e + 1;
        }
        const int n = (int)set.size(), home = r.chance(0.6f) ? 0 : r.i(n);
        std::vector<int> first;
        std::string text;
        for (int b = 0; b < bars; ++b) {
            int at = home, way = r.chance(0.7f) ? 1 : -1, i = 0;
            const int keep = (int)std::count_if(cell.begin(), cell.end(), [](char c) { return c != '.' && c != '-'; }) * 5 / 8;
            if (b) text += '|';
            for (char c : cell) {
                if (!text.empty() && text.back() != '|') text += ' ';
                if (c == '.' || c == '-') { text += c; continue; }
                if (b && i < keep) at = first[(size_t)i];
                else if (i) {
                    const float u = r.f();
                    if (at + way < 0 || at + way >= n || r.chance(0.25f)) way = -way;
                    if (u < 0.22f && at != home) at = home;             // back to the pedal note
                    else if (u < 0.86f) at = std::clamp(at + way * (u > 0.7f ? 2 : 1), 0, n - 1);
                }
                if (!b) first.push_back(at);
                text += set[(size_t)at];
                if (c == 'X') text += '!';
                ++i;
            }
        }
        return text;
    }

    // ---- a tune
    void sing(int ch, const Tune& s) {
        if (!on(ch)) return;
        const int k = bar % s.bars, round = bar / s.bars;
        // The call stays the same whenever the section comes back. Its answer is new in the second half of a long
        // section, and a verse or a solo goes on from where the last one ended.
        const int chapter = 2 * k < s.bars ? 0 : round / 2 + (l == 'a' || l == 's' ? 2 * turn : 0);
        Rng r(combine(combine(seed, 9000 + (uint64_t)s.salt), (uint64_t)(l == 'd' ? 'b' : l)));
        const int n = (int)s.cells.size();
        const int a = r.i(n), b = n > 1 ? (a + 1 + r.i(n - 1)) % n : a, d = n > 2 ? r.i(n) : b;
        static constexpr int plans[][4] = {{0, 0, 1, 2}, {0, 1, 0, 2}, {0, 0, 0, 2}, {0, 1, 1, 2}, {0, 1, 0, 1}};
        const int* plan = plans[r.i(5)];
        const int which = k + 1 == s.bars ? (s.bars > 1 ? plan[3] : 0) : plan[k % 3];
        const char* cell = s.cells[(size_t)((which == 0 ? a : which == 1 ? b : d) + (chapter ? chapter % n : 0)) % (size_t)n];
        // One contour for each cell. Repeated notes and steps, a leap at most once.
        int contour[24], at = 0;
        const int bias = r.i(3) - 1;
        for (int q = 0; q <= which; ++q) {
            Rng w(combine(r.s, 31 + (uint64_t)q + 101 * (uint64_t)chapter));
            at = 0;
            bool jumped = false;
            int way = w.chance(0.5f) ? 1 : -1;
            for (int& y : contour) {
                y = at;
                const float u = w.f();
                if (w.chance(0.34f)) way = -way;
                if (std::abs(at) > 4) way = at > 0 ? -1 : 1;
                int step = u < 0.2f ? 0 : u < 0.72f || s.leap < 2 ? 1 : 2;
                if (!jumped && s.leap > 2 && u > 0.9f) step = s.leap, jumped = true;
                at += way * step + (u > 0.97f ? bias : 0);
            }
        }
        // The answer rises or falls away from the call; a repeat of the whole phrase closes differently.
        static constexpr int arches[][4] = {{0, 2, 3, -1}, {0, -2, 1, 0}, {3, 1, 0, -2}, {0, 3, -1, 1}};
        const int* arch = arches[r.i(4)];
        const int lift = arch[std::min(3, k * 4 / std::max(1, s.bars))] + (round % 2 && k + 1 < s.bars ? 1 : 0);
        int j = 0;
        std::string_view text = cell;
        float end = 0;
        steps(text, 0, [&](char, float t, float dur) { end = std::max(end, t + dur * 0.01f); });
        steps(text, 0, [&](char q, float t, float dur) {
            const Chord h = chord(t);
            const uint16_t m = scale(h, s.five);
            int from = nearestInMask(s.centre + lift, h.mask());
            int pitch = stepInMask(from, m, contour[std::min(j, 23)]);
            const bool strong = q == 'X' || dur >= 0.9f;
            const bool close = k + 1 == s.bars && t + 0.01f >= end;
            if (strong) pitch = nearestInMask(pitch, h.mask());
            if (close) {
                const int goal = s.land == 1 && h.third > 0 ? h.third : s.land == 2 ? h.fifth : round % 2 ? 0 : h.fifth;
                pitch = nearestInMask(pitch, (uint16_t)(1u << mod(h.root + goal, 12)));
            }
            while (pitch > s.hi) pitch -= 12;
            while (pitch < s.lo) pitch += 12;
            const float vel = s.v * (q == 'X' ? 1.07f : q == 'o' ? 0.68f : 0.94f);
            Rng orn(combine(combine(seed, (uint64_t)l * 64 + (uint64_t)k), 400 + (uint64_t)j));
            auto say = [&](int channel, int key, float level, float late) {
                auto* note = put(channel, t, dur * s.gate, (float)key, level, late);
                if (note && s.grace > 0 && q == 'X' && dur > 0.4f && orn.chance(s.grace)) {
                    note->slide = orn.chance(0.6f) ? -2.f : 1.5f;
                    note->slideTime = 0.08f;
                }
            };
            say(ch, pitch, vel, 0);
            if (s.second >= 0 && on(s.second)) {
                int below = stepInMask(pitch, scale(h), s.under);
                if (strong || !h.has(below)) below = nearestInMask(below, h.mask());
                if (std::abs(below - pitch) < 3) below = stepInMask(pitch, h.mask(), s.under < 0 ? -1 : 1);
                say(s.second, below, vel * 0.86f, 4);
            }
            ++j;
        });
    }

    std::vector<int> voices(int ch, const Chord& h, Voicing shape, int size, int lo, int hi) {
        return c.lastVoicing[ch] = voiceChord(h, shape, size, lo, hi, c.lastVoicing[ch]);
    }
    float time(float beat) const { return c.warp(beat); }

    // ---- the desk
    void cut(int ch, float from, float to) {      // a filter move over the bar, 0 closed .. 1 open
        o.autos.push_back({0, ch, AutoKind::Cut, from, 0.05f});
        o.autos.push_back({0.06f, ch, AutoKind::Cut, to, beats - 0.1f});
    }
    void wobble(float at, int ch, float cycle, float depth) { o.autos.push_back({at, ch, AutoKind::Wobble, cycle, depth}); }
    void echo(int ch, float send) { o.mix.echoSend[ch] = send; }
    // Everybody but the named channels stops before the beat.
    void stop(float at, std::initializer_list<int> keep = {}) {
        const float t = c.warp(at);
        auto stays = [&](int ch) { return std::find(keep.begin(), keep.end(), ch) != keep.end(); };
        std::erase_if(o.notes, [&](const NoteOut& n) { return n.ch / 2 <= CStab && !stays(n.ch / 2) && n.beat >= t - 0.02f; });
        for (auto& n : o.notes) if (n.ch / 2 >= CBass && n.ch / 2 <= CStab && !stays(n.ch / 2)) n.dur = std::min(n.dur, std::max(0.03f, t - n.beat - 0.02f));
    }
    void rest(std::initializer_list<int> lanes) {
        std::erase_if(o.notes, [&](const NoteOut& n) { return std::find(lanes.begin(), lanes.end(), n.ch / 2) != lanes.end(); });
    }
};

} // namespace mg
