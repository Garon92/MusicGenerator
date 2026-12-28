#include "style.h"
#include <map>
#include <unordered_map>

namespace mg {

static const char* kText =
#include "../data/styles.inc"
#include "../data/beats.inc"
#include "../data/bands.inc"
#include "../data/world.inc"
#include "../data/songs.inc"
    ;

static std::vector<std::string> gErrors;
const std::vector<std::string>& styleErrors() { styles(); return gErrors; }

namespace {

std::string trim(std::string s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == s.npos ? "" : s.substr(a, b - a + 1);
}
std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> r;
    size_t at = 0;
    for (;;) { size_t e = s.find(d, at); r.push_back(trim(s.substr(at, e == s.npos ? e : e - at))); if (e == s.npos) break; at = e + 1; }
    return r;
}
std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> r;
    for (auto& w : split(s, ' ')) if (!w.empty()) r.push_back(w);
    return r;
}

struct Parser {
    std::string where;
    std::map<std::string, std::vector<Pattern>> cells;
    void fail(const std::string& m) { gErrors.push_back(where + ": " + m); }

    Pattern pattern(std::string t) {
        Pattern p;
        t.erase(std::remove(t.begin(), t.end(), ' '), t.end());
        p.raw = t;
        if (t == "walk" || t == "walk8") return p;
        if (t.size() > 2 && t[1] == ':') { p.metre = t[0] - '0'; t = t.substr(2); }
        float beats = p.metre == 4 ? 4.f : 3.f;
        for (auto& bar : split(t, '|')) {
            Bar b;
            b.beats = beats;
            int n = (int)bar.size();
            float step;
            bool trip = false;
            if (p.metre == 4 && (n == 16 || n == 8 || n == 4)) step = 4.f / (float)n;
            else if (p.metre == 4 && n == 12) step = 0.25f, trip = true;
            else if (p.metre != 4 && (n == 12 || n == 6)) step = 3.f / (float)n;
            else if (p.metre == 4 && n < 16 && p.bars.size()) step = 0.25f;      // a short tail bar: the rest is silence
            else { fail("bad length " + std::to_string(n) + " of '" + bar + "'"); continue; }
            for (int i = 0; i < n; i++) {
                float pos = trip ? (float)(i / 3) + 0.25f * (float)(i % 3) : step * (float)i;
                b.steps.push_back({pos, bar[(size_t)i], trip ? (i % 3 == 2 ? 0.5f : 0.25f) : step});
            }
            p.bars.push_back(b);
        }
        return p;
    }
    std::vector<Pattern> patterns(const std::string& t) {
        std::vector<Pattern> r;
        for (auto& s : split(t, ';')) if (!s.empty()) r.push_back(pattern(s));
        return r;
    }
    std::vector<PatchWeight> patchList(const std::string& t) {
        std::vector<PatchWeight> r;
        for (auto& w : words(t)) {
            auto kv = split(w, ':');
            float x = kv.size() > 1 ? std::stof(kv[1]) : 1.f;
            if (x <= 0) continue;
            int i = patchIndex(kv[0]);
            if (i < 0) { fail("no patch " + kv[0]); continue; }
            r.push_back({i, x});
        }
        return r;
    }
    int drumKey(const std::string& k, bool& perc) {
        static const std::map<std::string, int> drum = {{"k", 36}, {"s", 38}, {"c", 39}, {"i", 37}, {"m", 40}, {"h", 42}, {"p", 44}, {"o", 46}, {"H", 47}, {"r", 51}, {"b", 53}, {"C", 49}, {"y", 57}, {"t1", 50}, {"t2", 45}, {"t3", 41}, {"st", 139}};
        static const std::map<std::string, int> pc = {{"qh", 62}, {"qm", 63}, {"ql", 64}, {"gh", 60}, {"gl", 61}, {"cw", 56}, {"cv", 75}, {"sk", 70}, {"su", 71}, {"tb", 54}, {"ts", 55}, {"gu", 73}, {"gd", 74}, {"ca", 69}, {"ah", 67}, {"al", 68}, {"wh", 76}, {"wl", 77}, {"tr", 81}, {"tm", 80}, {"dd", 65}, {"dt", 66}, {"fr", 58}, {"jb", 33}, {"js", 34}, {"vs", 79}, {"ch", 83}, {"bd", 35}, {"gg", 85}, {"rl", 86},
            {"ghe", 90}, {"bend", 91}, {"ke", 92}, {"te", 93}, {"tun", 100}, {"na", 110}};
        auto a = drum.find(k);
        if (a != drum.end()) { perc = false; return a->second; }
        auto b = pc.find(k);
        if (b != pc.end()) { perc = true; return b->second; }
        fail("no drum " + k);
        return -1;
    }
    Groove groove(int level, const std::string& t) {
        Groove g;
        g.level = level;
        for (auto& w : words(t)) {
            size_t c = w.find(':');
            if (c == w.npos) { fail("drum line without a name: " + w); continue; }
            DrumLine l;
            l.key = drumKey(w.substr(0, c), l.perc);
            l.pat = pattern(w.substr(c + 1));
            if (l.key >= 0) g.lines.push_back(l);
        }
        return g;
    }
    Progression progression(const std::string& t, char section) {
        Progression p;
        p.section = section;
        auto w = words(t);
        int m = w.empty() ? -1 : modeFromName(w[0]);
        if (m < 0) { fail("no mode in '" + t + "'"); return p; }
        p.mode = (Mode)m;
        for (size_t i = 1; i < w.size(); i++) {
            std::vector<Chord> bar;
            for (auto& c : split(w[i], ',')) bar.push_back(parseRoman(c));
            p.bars.push_back(bar);
        }
        if (p.bars.empty()) fail("empty progression");
        return p;
    }
    void form(const std::string& rest, SongForm& plan) {
        for (auto& w : words(rest)) {
            if (!std::strchr("iapbcskudoe", w[0]) || w.size() < 2 || w.size() > 3 ||
                w.find_first_not_of("0123456789", 1) != std::string::npos) {
                fail("unknown section: " + w);
                continue;
            }
            int n = std::atoi(w.c_str() + 1);
            if (n != 4 && n != 8 && n != 12 && n != 16 && n != 32) fail("bad length: " + w);
            plan.emplace_back(w[0], n);
        }
        if (plan.size() < 3 || !std::strchr("oe", plan.back().first)) fail("incomplete form");
        for (size_t j = 0; j + 1 < plan.size(); ++j) {
            char section = plan[j].first, next = plan[j + 1].first;
            if (next == 'i' || section == 'o' || section == 'e' ||
                (section == 'p' && next != 'b' && next != 'u') || (section == 'u' && next != 'd'))
                fail("bad transition in " + rest);
        }
    }
    template <class F> void pairs(const std::string& t, F f) {
        for (auto& w : words(t)) {
            size_t e = w.find('=');
            if (e == w.npos) { fail("expected name=value: " + w); continue; }
            f(w.substr(0, e), w.substr(e + 1));
        }
    }
};

// Shared by arrangement and tempo selection. No shared notes or samples are implied.
Pulse pulseFor(std::string_view id) {
    auto any = [id](std::initializer_list<std::string_view> ids) {
        return std::find(ids.begin(), ids.end(), id) != ids.end();
    };
    if (any({"dnb", "jungle", "liquidfunk"})) return Pulse::Breaks;
    if (id == "industrial") return Pulse::Industrial;
    if (any({"techno", "dubstep", "psytrance", "hardstyle", "bigroom"})) return Pulse::Club;
    if (any({"hiphop", "trap", "garage", "modernhiphop", "rap", "grime", "phonk", "drill",
             "traplatino", "amapiano", "techhouse", "funkcarioca"})) return Pulse::Tight;
    if (any({"house", "deephouse", "trance", "electro", "reggaeton", "futurebass", "edm", "electrohouse",
             "progressivehouse", "tropicalhouse", "bigbeat", "triphop", "electroswing", "nudisco", "dancepop",
             "gangsterrap", "jazzrap", "westcoastrap", "poprap", "afrohouse", "afrobeats", "soca", "dancehall"}))
        return Pulse::Beat;
    if (any({"metal", "punk", "metalcore", "deathmetal", "blackmetal", "numetal", "poppunk",
             "alternativemetal", "symphonicmetal"})) return Pulse::Band;
    return Pulse::Flexible;
}

std::vector<Style> parse() {
    Parser P;
    std::vector<Style> out;
    std::map<std::string, std::vector<Pattern>> rhythms;
    Style* s = nullptr;
    auto idx = [](const char* const* names, int n, const std::string& k) { for (int i = 0; i < n; i++) if (k == names[i]) return i; return -1; };
    static const char* T[] = {"en", "da", "ac", "ha", "me", "de", "va", "im"};
    static const char* M[] = {"rev", "dec", "dly", "side", "kick", "bass", "bright", "wide", "glue", "drive"};
    static const char* S[] = {"k", "s", "h", "q", "b", "c", "d", "p", "a", "l", "x", "t", "m", "f"};
    static const char* F[] = {"none", "soft", "edm", "break", "trap", "tom", "drum", "reggae", "rock", "jazz", "latin", "film"};
    static const char* K[] = {"hook", "head", "riff", "solo", "drift", "tune", "theme", "sequence"};
    for (auto& line : split(kText, '\n')) {
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '@') {
            auto a = split(line.substr(1), '|');
            P.where = a[0];
            s = nullptr;
            if (a.size() != 3 && a.size() != 4) { P.fail("bad style header"); continue; }
            auto find = [&](const std::string& id) {
                return std::find_if(out.begin(), out.end(), [&](const Style& other) { return other.id == id; });
            };
            if (find(a[0]) != out.end()) { P.fail("duplicate style"); continue; }
            Style next;
            // A fourth field borrows production settings and articulation.
            // Notes, grooves, chords and instrumentation always belong to the new score.
            if (a.size() == 4) {
                auto base = find(a[3]);
                if (base == out.end()) { P.fail("unknown base " + a[3]); continue; }
                next = *base;
                next.form.clear(); next.alternatives.clear();
                next.grooves.clear(); next.percs.clear();
                next.kickPhrases.clear(); next.hatPhrases.clear();
                next.rimPhrases.clear(); next.peakHats.clear();
                for (auto& part : next.part) part = {};
                next.cells.clear(); next.progs.clear();
            }
            next.id = a[0]; next.name = a[1]; next.family = a[2];
            next.pulse = pulseFor(next.id);
            s = &out.emplace_back(std::move(next));
            continue;
        }
        size_t sp = line.find(' ');
        std::string key = line.substr(0, sp), rest = sp == line.npos ? "" : trim(line.substr(sp));
        if (key == "cells") { size_t q = rest.find(' '); P.where = "cells"; P.cells[rest.substr(0, q)] = P.patterns(rest.substr(q)); continue; }
        if (key == "rhythms") {
            size_t q = rest.find(' ');
            P.where = rest.substr(0, q);
            auto patterns = P.patterns(rest.substr(q + 1));
            for (auto& p : patterns) {
                if (p.raw.find_first_not_of("Xxo.|") != std::string::npos || p.bars.size() > 2) P.fail("bad drum phrase");
                for (auto& b : p.bars) if (b.steps.size() != 12 && b.steps.size() != 16) P.fail("short drum phrase");
            }
            if (!rhythms.emplace(P.where, std::move(patterns)).second) P.fail("duplicate rhythms");
            continue;
        }
        if (!s) { P.fail("line before the first style"); continue; }
        auto num = [](const std::string& v) { return std::stof(v); };
        auto bars = split(rest, '|');
        auto part = [&](Role r) {
            s->part[r].patches = P.patchList(bars[0]);
            size_t cut = rest.find('|');
            if (cut != rest.npos) s->part[r].pats = P.patterns(rest.substr(cut + 1));
            if (s->part[r].pats.empty()) P.fail("part without patterns: " + key);
        };
        if (key == "bpm") { auto w = words(rest); s->bpm = num(w[0]); s->bpmLo = num(w[1]); s->bpmHi = num(w[2]); }
        else if (key == "feel") P.pairs(rest, [&](auto k, auto v) { if (k == "s8") s->s8 = num(v); else if (k == "s16") s->s16 = num(v); else if (k == "hum") s->hum = num(v); else if (k == "lay") s->lay = num(v); else P.fail("feel " + k); });
        else if (key == "char") P.pairs(rest, [&](auto k, auto v) { int i = idx(T, TraitCount, k); if (i < 0) P.fail("char " + k); else s->traits[i] = num(v); });
        else if (key == "mix") P.pairs(rest, [&](auto k, auto v) { int i = idx(M, MixCount, k); if (i < 0) P.fail("mix " + k); else s->mix[i] = num(v); });
        else if (key == "sig") P.pairs(rest, [&](auto k, auto v) { int i = idx(S, RoleCount, k); if (i < 0) P.fail("sig " + k); else s->sig[i] = num(v); });
        else if (key == "kit") { s->kits.clear(); for (auto& w : words(rest)) { auto kv = split(w, ':'); float x = num(kv[1]); s->kits.push_back({kv[0], std::max(0.01f, x)}); } }
        else if (key == "pkit") s->percKit = rest;
        else if (key == "hats" || key == "kicks" || key == "rims" || key == "peak") {
            auto it = rhythms.find(rest);
            if (it == rhythms.end()) P.fail("unknown rhythms: " + rest);
            else if (key == "hats") s->hatPhrases = it->second;
            else if (key == "kicks") s->kickPhrases = it->second;
            else if (key == "peak") s->peakHats = it->second;
            else s->rimPhrases = it->second;
        }
        else if (key.size() == 2 && key[0] == 'd' && isdigit(key[1])) s->grooves.push_back(P.groove(key[1] - '0', rest));
        else if (key.size() == 2 && key[0] == 'p' && isdigit(key[1])) s->percs.push_back(P.groove(key[1] - '0', rest));
        else if (key == "b") part(RBass);
        else if (key == "c") part(RComp);
        else if (key == "c2") part(RComp2);
        else if (key == "pad") part(RPad);
        else if (key == "arp") part(RArp);
        else if (key == "stab") part(RStab);
        else if (key == "l") {
            s->part[RLead].patches = P.patchList(bars[0]);
            P.pairs(bars[1], [&](auto k, auto v) { if (k == "kind") { int i = idx(K, 8, v); if (i < 0) P.fail("kind " + v); else s->kind = (LeadKind)i; } else if (k == "dens") s->dens = num(v); else if (k == "leap") s->leap = num(v); else if (k == "orn") s->orn = num(v); else P.fail("lead " + k); });
            for (auto& w : words(bars[2])) { auto it = P.cells.find(w); if (it == P.cells.end()) P.fail("no cells " + w); else s->cells.insert(s->cells.end(), it->second.begin(), it->second.end()); }
        }
        else if (key == "tex") P.pairs(rest, [&](auto k, auto v) { (k == "vinyl" ? s->vinyl : s->air) = num(v); });
        else if (key == "fx") P.pairs(rest, [&](auto k, auto v) { if (k == "crash") s->crash = num(v); else if (k == "rise") s->rise = num(v); else { int i = idx(F, 12, v); if (i < 0) P.fail("fill " + v); else s->fill = (Fill)i; } });
        else if (key == "h" || key == "ha" || key == "hb" || key == "hc") { for (auto& t : split(rest, ';')) s->progs.push_back(P.progression(t, key.size() > 1 ? key[1] : 0)); }
        else if (key == "form" || key == "altform") {
            SongForm& plan = key == "form" ? s->form : s->alternatives.emplace_back();
            if (!plan.empty()) P.fail("duplicate form");
            P.form(rest, plan);
        }
        else if (key == "paths") {
            auto phrases = split(rest, '|');
            if (phrases.size() != 4 || !s->form.empty()) { P.fail("expected two openings and two returns"); continue; }
            for (int i : {0, 1}) for (int j : {2, 3}) {
                SongForm& plan = i == 0 && j == 2 ? s->form : s->alternatives.emplace_back();
                P.form(phrases[i] + " " + phrases[j], plan);
            }
        }
        else if (key == "metre") { s->metres.clear(); for (auto& w : words(rest)) s->metres.push_back({w[0] - '0', num(w.substr(2))}); }
        else if (key == "acid") s->acid = num(rest);
        else if (key == "wob") s->wob = num(rest);
        else if (key == "hroll") s->hroll = num(rest);
        else if (key == "antic") s->antic = num(rest);
        else if (key == "harm") s->harm = num(rest);
        else if (key == "timp") s->timp = num(rest);
        else if (key == "rubato") s->rubato = num(rest);
        else P.fail("unknown line " + key);
    }
    for (auto& st : out) {
        P.where = st.id;
        if (st.metres.empty()) st.metres.push_back({4, 1.f});
        if (st.kits.empty()) st.kits.push_back({"kit_rock", 1});
        if (st.progs.empty() || st.form.empty() || st.cells.empty()) P.fail("incomplete style");
    }
    return out;
}

std::vector<Progression> common() {
    Parser P;
    P.where = "common";
    std::vector<Progression> r;
    for (const char* t : {
             "major I V vi IV", "major I IV vi V", "major vi IV I V", "major I vi ii V", "major I iii IV V", "major Iadd9 IVmaj7 vi7 V",
             "minor i bVI bIII bVII", "minor i bVII bVI bVII", "minor i iv bVII bIII", "minor i iv bVI v", "minor bVI bVII i i", "minor i v bVI iv",
             "dorian i IV i IV", "dorian i bIII IV i", "dorian i7 bVII IV i7", "dorian i ii bIII IV",
             "phrygian i bII i bII", "phrygian i bII bIII bII", "phrygian i bvii bII i",
             "lydian I II I II", "lydian Imaj7 II vii I", "lydian I II iii II", "lydian Imaj7 V II I",
             "mixolydian I bVII IV I", "mixolydian I v IV I", "mixolydian I bVII I IV", "mixolydian I IV bVII I",
             "harmonic i iv V i", "harmonic i bVI iv V", "harmonic i bVI bIII V", "harmonic i V i V",
             "melodic i IV i V", "melodic i ii V i", "melodic i IV V i",
             "phrygdom I bII I bII", "phrygdom I iv bII I", "phrygdom I bII bvii I",
             "majpenta I vi I V", "majpenta I V vi I", "majpenta I IV I V", "minpenta i bVII i bIII", "minpenta i iv i bVII", "minpenta i bIII bVII i",
             "blues I7 IV7 I7 V7", "blues I7 I7 IV7 I7", "blues i7 IV7 i7 V7#9"})
        r.push_back(P.progression(t, 0));
    return r;
}
}  // namespace

int Pattern::notes() const { int n = 0; for (auto& b : bars) for (auto& s : b.steps) n += s.c != '.' && s.c != '-'; return n; }

bool Style::has(Role r) const {
    auto drums = [&](std::initializer_list<int> keys) { for (auto& g : grooves) for (auto& l : g.lines) for (int k : keys) if (l.key == k) return true; return false; };
    switch (r) {
        case RKick: return drums({36});
        case RSnare: return drums({38, 39, 37, 40});
        case RHats: return drums({42, 44, 46, 47, 51, 53, 139});
        case RPerc: return !percs.empty();
        case RTex: return vinyl > 0 || air > 0;
        case RHarm: case RForm: return true;
        default: return !part[r].empty();
    }
}

const std::vector<Style>& styles() { static const std::vector<Style> s = parse(); return s; }
const std::vector<Pattern>& metreCells(int metre) {
    static const std::vector<Pattern> three = Parser().patterns("3:x-------x--- ; 3:x---x---x--- ; 3:x-----x-x--- ; 3:x---x-x-x--- ; 3:x----------- ; 3:....x---x-x- ; 3:x-x-x-x-x---");
    static const std::vector<Pattern> six = Parser().patterns("6:x-x-x-x---x- ; 6:x---x-x---x- ; 6:x-----x----- ; 6:x-x-x-x-x-x- ; 6:x---x-x----- ; 6:..x-x-x----- ; 6:x-----x-x-x-");
    return metre == 6 ? six : three;
}
const std::vector<Progression>& commonProgressions() { static const std::vector<Progression> p = common(); return p; }
int styleIndex(std::string_view id) {
    // The catalog is immutable. Its strings outlive these views.
    static const auto index = [] {
        std::unordered_map<std::string_view, int> map;
        const auto& all = styles();
        map.reserve(all.size());
        for (size_t i = 0; i < all.size(); ++i) map.emplace(all[i].id, (int)i);
        return map;
    }();
    auto it = index.find(id);
    return it == index.end() ? -1 : it->second;
}

}  // namespace mg

namespace mg {

// Read the new repertoire into a private copy. In particular, never append
// patterns to styles() itself: the old lotteries depend on the exact order.
Pattern genrePattern(const std::string& raw) { return Parser().pattern(raw); }

std::vector<Style> readIdioms(const char* text) {
    auto book = styles();
    Parser p;
    Style* style = nullptr;
    std::vector<bool> seen(book.size());
    for (auto& line : split(text, '\n')) {
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '@') {
            p.where = line.substr(1);
            int i = styleIndex(p.where);
            if (i < 0 || seen[(size_t)i]) { p.fail("unknown or duplicate profile"); style = nullptr; continue; }
            seen[(size_t)i] = true;
            style = &book[(size_t)i];
            continue;
        }
        size_t pos = line.find(' ');
        if (!style || pos == line.npos) { p.fail("invalid profile line"); continue; }
        auto key = line.substr(0, pos), value = line.substr(pos + 1);
        if (key == "h" || key == "ha" || key == "hb" || key == "hc") {
            for (auto& progression : split(value, ';'))
                style->progs.push_back(p.progression(progression, key.size() == 1 ? 0 : key[1]));
            continue;
        }
        static const std::map<std::string, Role> parts = {
            {"b", RBass}, {"c", RComp}, {"c2", RComp2}, {"pad", RPad}, {"arp", RArp}, {"l", RLead}, {"stab", RStab}};
        auto it = parts.find(key);
        size_t cut = value.find('|');
        if (it == parts.end() || !style->has(it->second) || cut == value.npos) { p.fail("invalid profile part " + key); continue; }
        Role role = it->second;
        auto& part = style->part[role];
        if (cut > 0) part.patches = p.patchList(value.substr(0, cut));
        auto& target = role == RLead ? style->cells : part.pats;
        for (auto& pat : p.patterns(value.substr(cut + 1))) {
            if (std::none_of(target.begin(), target.end(), [&](const Pattern& old) { return old.raw == pat.raw; }))
                target.push_back(std::move(pat));
        }
    }
    for (size_t i = 0; i < book.size(); ++i) if (!seen[i]) { p.where = book[i].id; p.fail("missing profile"); }
    return book;
}

}  // namespace mg
