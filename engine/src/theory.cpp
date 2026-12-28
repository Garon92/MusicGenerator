#include "theory.h"

namespace mg {

static const std::vector<int> kModes[ModeCount] = {
    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 8, 10},
    {0, 2, 3, 5, 7, 8, 11}, {0, 2, 3, 5, 7, 9, 11}, {0, 1, 4, 5, 7, 8, 10}, {0, 2, 4, 7, 9}, {0, 3, 5, 7, 10}, {0, 3, 5, 6, 7, 10}};
static const char* kModeNames[ModeCount] = {"major", "dorian", "phrygian", "lydian", "mixolydian", "minor", "harmonic", "melodic", "phrygdom", "majpenta", "minpenta", "blues"};

const std::vector<int>& modeSteps(Mode m) { return kModes[m]; }
Mode parentMode(Mode m) {
    if (m == MajorPenta) return Ionian;
    if (m == MinorPenta) return Aeolian;
    if (m == Blues) return Dorian;
    return m;
}
bool isMinor(Mode m) { return modeSteps(m)[1] == 3 || modeSteps(m)[2] == 3; }
const char* modeName(Mode m) { return kModeNames[m]; }
int modeFromName(std::string_view s) {
    for (int i = 0; i < ModeCount; i++) if (s == kModeNames[i]) return i;
    return -1;
}

static const char* kFlat[12] = {"C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B"};
static const char* kSharp[12] = {"C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"};
const char* noteName(int pc, bool sharps) { return (sharps ? kSharp : kFlat)[mod(pc, 12)]; }
bool sharpKey(int tonic, Mode m) {                       // by the signature of the scale
    static const int up[ModeCount] = {0, 10, 8, 7, 5, 3, 3, 3, 8, 0, 3, 10};
    int major = mod(tonic + up[m], 12);
    if (m == Lydian) major = mod(tonic + 7, 12);
    if (m == Mixolydian) major = mod(tonic + 5, 12);
    return major == 7 || major == 2 || major == 9 || major == 4 || major == 11 || major == 6;
}

uint16_t Chord::mask() const {
    uint16_t m = 1u << mod(root, 12) | 1u << mod(bass, 12);
    for (int t : {third, fifth, seventh, ninth, eleventh, thirteenth}) if (t >= 0) m |= 1u << mod(root + t, 12);
    return m;
}

std::string Chord::name(bool sharps) const {
    std::string s = noteName(root, sharps);
    bool sixth = seventh == 9 && fifth != 6;
    if (third < 0) s += "5";
    else if (third == 3 && fifth == 6) s += seventh == 9 ? "dim7" : (seventh == 10 ? "m7♭5" : "dim");
    else {
        if (third == 3) s += "m";
        if (fifth == 8) s += "+";
        int top = thirteenth == 21 ? 13 : eleventh == 17 ? 11 : ninth == 14 ? 9 : 0;
        if (sixth) s += top == 9 ? "6/9" : "6";
        else if (seventh == 11) s += top ? "maj" + std::to_string(top) : "maj7";
        else if (seventh == 10) s += std::to_string(top ? top : 7);
        else if (ninth == 14) s += "add9";
        if (ninth == 13) s += "♭9";
        if (ninth == 15) s += "♯9";
        if (third == 5) s += "sus4";
        if (third == 2) s += "sus2";
    }
    if (mod(bass - root, 12)) s += std::string("/") + noteName(bass, sharps);
    return s;
}

Chord parseRoman(std::string_view t) {
    Chord c;
    size_t i = 0;
    int acc = 0;
    while (i < t.size() && (t[i] == 'b' || t[i] == '#')) acc += t[i++] == 'b' ? -1 : 1;
    static const std::pair<const char*, int> R[] = {{"VII", 11}, {"vii", 11}, {"III", 4}, {"iii", 4}, {"VI", 9}, {"vi", 9}, {"IV", 5}, {"iv", 5}, {"II", 2}, {"ii", 2}, {"V", 7}, {"v", 7}, {"I", 0}, {"i", 0}};
    bool upper = true;
    for (auto& [n, st] : R) {
        std::string_view v(n);
        if (t.substr(i, v.size()) == v) { c.root = mod(st + acc, 12); upper = v[0] < 'a'; i += v.size(); break; }
    }
    c.bass = c.root;
    c.third = upper ? 4 : 3;
    std::string_view q = t.substr(i);
    size_t slash = q.find('/');
    std::string_view sl;
    if (slash != q.npos) { sl = q.substr(slash + 1); q = q.substr(0, slash); }
    auto is = [&](const char* s) { return q == s; };
    if (is("7")) c.seventh = 10;
    else if (is("maj7")) c.seventh = 11;
    else if (is("9")) c.seventh = 10, c.ninth = 14;
    else if (is("maj9")) c.seventh = 11, c.ninth = 14;
    else if (is("6")) c.seventh = 9;
    else if (is("69")) c.seventh = 9, c.ninth = 14;
    else if (is("11")) c.seventh = 10, c.ninth = 14, c.eleventh = 17;
    else if (is("13")) c.seventh = 10, c.ninth = 14, c.thirteenth = 21;
    else if (is("sus4")) c.third = 5;
    else if (is("sus2")) c.third = 2;
    else if (is("7sus4")) c.third = 5, c.seventh = 10;
    else if (is("9sus4")) c.third = 5, c.seventh = 10, c.ninth = 14;
    else if (is("add9")) c.ninth = 14;
    else if (is("o")) c.third = 3, c.fifth = 6;
    else if (is("o7")) c.third = 3, c.fifth = 6, c.seventh = 9;
    else if (is("h7")) c.third = 3, c.fifth = 6, c.seventh = 10;
    else if (is("+")) c.fifth = 8;
    else if (is("5")) c.third = -1;
    else if (is("7alt")) c.seventh = 10, c.fifth = 8, c.ninth = 15;
    else if (is("7b9")) c.seventh = 10, c.ninth = 13;
    else if (is("7#9")) c.seventh = 10, c.ninth = 15;
    else if (is("mM7")) c.third = 3, c.seventh = 11;
    else if (is("maj7#11")) c.seventh = 11, c.eleventh = 18;
    if (!sl.empty()) {
        int a = 0;
        size_t k = 0;
        while (k < sl.size() && (sl[k] == 'b' || sl[k] == '#')) a += sl[k++] == 'b' ? -1 : 1;
        static const int deg[] = {0, 0, 2, 4, 5, 7, 9, 11};
        if (k < sl.size() && sl[k] >= '1' && sl[k] <= '7') c.bass = mod(deg[sl[k] - '0'] + a, 12);
    }
    return c;
}

Chord transpose(Chord c, int key) {
    c.root = mod(c.root + key, 12);
    c.bass = mod(c.bass + key, 12);
    return c;
}

void enrich(Chord& c, float amount, Rng& rng, uint16_t keyMask) {
    auto inKey = [&](int iv) { return keyMask >> mod(c.root + iv, 12) & 1; };
    if (c.third < 0 || c.fifth == 6) return;
    if (c.seventh < 0 && amount > 0.22f && rng.chance((amount - 0.12f) * 1.6f)) {
        if (c.third == 4) c.seventh = inKey(11) ? 11 : 10;
        else c.seventh = 10;
        if (c.third == 4 && c.seventh == 11 && rng.chance(0.18f)) c.seventh = 9;
    }
    if (c.ninth < 0 && c.third != 2 && amount > 0.38f && inKey(2) && rng.chance((amount - 0.25f) * 1.5f)) c.ninth = 14;
    if (c.thirteenth < 0 && c.third == 4 && c.seventh == 10 && c.ninth >= 0 && amount > 0.55f && rng.chance(0.5f)) c.thirteenth = 21;
    if (c.eleventh < 0 && c.third == 3 && c.seventh == 10 && c.ninth >= 0 && amount > 0.55f && inKey(5) && rng.chance(0.45f)) c.eleventh = 17;
}

uint16_t scaleMask(int key, Mode m) {
    uint16_t r = 0;
    for (int s : modeSteps(m)) r |= 1u << mod(key + s, 12);
    return r;
}

uint16_t chordScale(uint16_t key, const Chord& c) {
    uint16_t tones = c.mask(), out = key;
    for (int pc = 0; pc < 12; pc++) {
        if (!(tones >> pc & 1) || (key >> pc & 1)) continue;
        out |= 1u << pc;
        for (int d : {-1, 1}) {
            int q = mod(pc + d, 12);
            if (!(tones >> q & 1)) out &= ~(1u << q);
        }
    }
    return out;
}

int nearestInMask(int note, uint16_t mask, int dir) {
    if (!mask) return note;
    for (int d = 0; d < 12; d++) {
        if (dir <= 0 && (mask >> mod(note - d, 12) & 1)) {
            if (dir == 0 && d > 0 && (mask >> mod(note + d, 12) & 1) && (note & 1)) return note + d;
            return note - d;
        }
        if (dir >= 0 && (mask >> mod(note + d, 12) & 1)) return note + d;
    }
    return note;
}

int stepInMask(int note, uint16_t mask, int steps) {
    if (!mask) return note;
    int d = steps < 0 ? -1 : 1;
    for (int k = 0; k < std::abs(steps); k++) {
        do note += d; while (!(mask >> mod(note, 12) & 1));
    }
    return note;
}

static int fitUp(int pc, int above) { return above + mod(pc - above, 12); }

std::vector<int> voiceChord(const Chord& c, Voicing type, int size, int lo, int hi, const std::vector<int>& prev) {
    // Which chord tones to use, most telling first.
    std::vector<int> iv;
    auto push = [&](int x) { if (x >= 0 && std::find_if(iv.begin(), iv.end(), [&](int y) { return mod(y, 12) == mod(x, 12); }) == iv.end()) iv.push_back(x); };
    switch (type) {
        case Voicing::Power: push(0); push(c.fifth == 6 ? 6 : 7); break;
        case Voicing::Octaves: push(0); break;
        case Voicing::Rootless: push(c.third); push(c.seventh); push(c.ninth); push(c.thirteenth); push(c.eleventh); push(c.fifth); push(0); break;
        case Voicing::Shell: push(0); push(c.third); push(c.seventh); push(c.ninth); push(c.fifth); break;
        case Voicing::Quartal: push(c.third == 3 ? 5 : c.third); push(c.seventh >= 0 ? c.seventh : 0); push(c.third == 3 ? 3 : (c.ninth >= 0 ? c.ninth : 7)); push(7); break;
        default: push(0); push(c.third); push(c.fifth); push(c.seventh); push(c.ninth); push(c.thirteenth); push(c.eleventh); break;
    }
    if (type == Voicing::Triad && c.seventh >= 0 && size >= 4 && iv.size() > 4) iv.erase(std::remove(iv.begin(), iv.end(), c.fifth), iv.end());
    if ((int)iv.size() > size) iv.resize((size_t)std::max(1, size));

    if (type == Voicing::Power || type == Voicing::Octaves || type == Voicing::Guitar || type == Voicing::Wide) {
        std::vector<int> v;
        int r = fitUp(c.root, lo);
        if (r > lo + 9 && type == Voicing::Power) r -= 12;
        v.push_back(r);
        if (type == Voicing::Power) { v.push_back(r + (c.fifth == 6 ? 6 : 7)); if (size > 2) v.push_back(r + 12); }
        else if (type == Voicing::Octaves) v.push_back(r + 12);
        else if (type == Voicing::Guitar) {
            v.push_back(r + c.fifth);
            int third = c.third < 0 ? 12 : c.third;
            v.push_back(c.seventh >= 0 && size > 4 ? r + c.seventh + (c.seventh < c.fifth ? 12 : 0) : r + 12);
            v.push_back(r + 12 + third);
            if (size > 4) v.push_back(r + 12 + (c.ninth >= 0 ? c.ninth : c.fifth));
            if (size > 5) v.push_back(r + 24);
        } else {
            v.push_back(r + c.fifth);
            v.push_back(r + 12 + (c.third < 0 ? 0 : c.third));
            if (size > 3) v.push_back(r + 12 + (c.seventh >= 0 ? c.seventh : c.fifth));
            if (size > 4 && c.ninth >= 0) v.push_back(r + 24 + c.ninth - 12);
        }
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        while (!v.empty() && v.back() > hi + 5) v.pop_back();
        return v;
    }

    float centre = 0.5f * (lo + hi);
    std::vector<int> best;
    float bestCost = 1e9f;
    std::vector<int> pcs;
    for (int x : iv) pcs.push_back(mod(c.root + x, 12));
    std::sort(pcs.begin(), pcs.end());
    int n = (int)pcs.size();
    for (int inv = 0; inv < n; inv++) {
        for (int base = lo; base <= hi; base++) {
            if (mod(base, 12) != pcs[(size_t)inv]) continue;
            std::vector<int> close{base};
            for (int k = 1; k < n; k++) close.push_back(fitUp(pcs[(size_t)((inv + k) % n)], close.back() + 1));
            for (int spread = 0; spread < 3; spread++) {
                std::vector<int> v = close;
                if (spread == 1 && n >= 4) v[(size_t)(n - 2)] -= 12;          // drop 2
                else if (spread == 2 && n >= 3) v[1] += 12;                     // opened triad
                else if (spread) continue;
                if (type == Voicing::Triad && spread == 2) continue;
                if (type == Voicing::Open && spread == 0) continue;
                std::sort(v.begin(), v.end());
                if (v.front() < lo - 3 || v.back() > hi) continue;
                float cost = 0;
                if (!prev.empty()) {
                    for (int x : v) { int d = 99; for (int p : prev) d = std::min(d, std::abs(p - x)); cost += (float)d; }
                    cost += 1.2f * std::abs(v.back() - prev.back());
                }
                float avg = 0;
                for (int x : v) avg += (float)x;
                cost += 0.35f * std::fabs(avg / (float)v.size() - centre) * (prev.empty() ? 3.f : 1.f);
                for (size_t k = 1; k < v.size(); k++) {
                    int gap = v[k] - v[k - 1];
                    if (v[k - 1] < 48 && gap < 5) cost += 6;                    // close intervals turn to mud down low
                    if (gap == 1 && k == v.size() - 1) cost += 4;               // no harsh semitone on top
                    // The seventh and the root can be neighbours on
                    // paper. In the lower middle register prefer a
                    // different inversion to a sustained minor second.
                    if (gap == 1) cost += v[k-1] < 60 ? 22.f : 6.f;
                    if (gap == 2 && v[k-1] < 54) cost += 6.f;
                }
                if (cost < bestCost) bestCost = cost, best = v;
            }
        }
    }
    if (best.empty()) { int r = fitUp(c.root, lo); for (int x : iv) best.push_back(r + mod(x, 12)); std::sort(best.begin(), best.end()); }
    return best;
}

}  // namespace mg
