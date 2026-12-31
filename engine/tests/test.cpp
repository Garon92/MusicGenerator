// Checks of the composer and of the sound: mgtest <bank folder> [name of one test]
#include <chrono>
#include <complex>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <thread>
#include "engine.h"
using namespace mg;

static std::string gBank;
static int gFails = 0;
static std::mutex gPrint;
#define CHECK(c, ...) do { if (!(c)) { std::lock_guard l_(gPrint); gFails++; printf("  CHYBA %s:%d  ", __FILE_NAME__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static std::vector<uint8_t> readAll(const std::string& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static ReadFile reader() { return [](const std::string& n) { return readAll(gBank + "/" + n); }; }
static Settings mixOf(std::initializer_list<std::pair<const char*, float>> v) { Settings s; for (auto& [n, w] : v) s.styles.push_back({styleIndex(n), w}); return s; }
// Starts with a piece from the middle of a listening that the band has for itself. The first one is a song.
static void instrumental(Composer& c, int count) {
    const Settings s = c.settings();
    while (c.songAt(s.styles.front().first, s, count) >= 0) ++count;
    c.replay((c.seedOf(0) & ~63ull) | (uint64_t)(count & 31), -1, FirstPiece);
}
// Several checks describe the generic band. A genre that got a written score (see scenes.h) keeps to them in its older pieces.
static int bandOf(std::string_view id) { return scenes()[(size_t)styleIndex(id)].scene ? GenreGeneration : CurrentGeneration; }
// Until version 1.25 all the genres of a mix played at once. The checks of that way of mixing keep to it, see duet.h for the new one.
static constexpr int Mixed = SceneGeneration;
template <class F> static void spread(int n, F f) {        // runs f(0..n-1) on all cores, or on as many as MG_CORES says
    std::atomic<int> next{0};
    std::vector<std::thread> t;
    const char* some = std::getenv("MG_CORES");
    const unsigned cores = some ? (unsigned)std::max(1, std::atoi(some)) : std::max(2u, std::thread::hardware_concurrency() - 1);
    for (unsigned k = 0; k < cores; k++) t.emplace_back([&] { for (int i; (i = next++) < n;) f(i); });
    for (auto& x : t) x.join();
}
static bool sameBar(const BarOut& a, const BarOut& b) {
    if (a.notes.size() != b.notes.size() || a.bpm != b.bpm || a.sets.size() != b.sets.size()) return false;
    for (size_t i = 0; i < a.notes.size(); i++) if (a.notes[i].beat != b.notes[i].beat || a.notes[i].key != b.notes[i].key || a.notes[i].vel != b.notes[i].vel || a.notes[i].ch != b.notes[i].ch) return false;
    return true;
}
static Settings randomSettings(Rng& r) {
    Settings s;
    int n = 1 + r.i(4);
    for (int i = 0; i < n; i++) s.styles.push_back({r.i((int)styles().size()), r.range(0.05f, 1)});
    if (r.chance(0.3f)) s.bpm = r.range(55, 200);
    if (r.chance(0.4f)) s.mood = r.i(8);
    if (r.chance(0.3f)) s.rhythm = r.i(4);
    for (float& t : s.traits) if (r.chance(0.3f)) t = r.chance(0.5f) ? (float)r.i(2) : r.f();
    if (r.chance(0.3f)) s.variety = r.f();
    if (r.chance(0.3f)) s.surprise = r.f();
    if (r.chance(0.2f)) s.reverb = r.f();
    if (r.chance(0.2f)) s.bass = r.f();
    if (r.chance(0.2f)) s.swing = r.f();
    if (r.chance(0.2f)) s.morphBars = 1 + r.i(16);
    if (r.chance(0.3f)) s.key = r.i(12);
    if (r.chance(0.2f)) s.mode = r.i(ModeCount);
    if (r.chance(0.2f)) { static const int m[] = {3, 4, 6, 7}; s.metre = m[r.i(4)]; }
    return s;
}

#include "samples.h"
#include "bank122.h"
#include "bowing.h"
#include "drummer.h"
#include "picking.h"
#include "interpretation.h"
#include "clubbass.h"
#include "clubkits.h"
#include "club.h"
#include "breaks122.h"
#include "hands122.h"
#include "punk122.h"
#include "arcade122.h"
#include "genres.h"
#include "factory.h"
#include "reset.h"
#include "fusion.h"
#include "register122.h"
#include "guitars.h"
#include "roots.h"
#include "recital.h"
#include "band.h"
#include "direction.h"
#include "phrasing122.h"
#include "islands123.h"
#include "guitar123.h"
#include "rap123.h"
#include "scenes.h"
#include "exchanges.h"
#include "answers122.h"
#include "guestcalls122.h"

static void data() {
    CHECK(completeDirections(), "chybí profil hráčů nebo barvy zvuku");
    for (auto& e : styleErrors()) CHECK(false, "%s", e.c_str());
    CHECK(styles().size() >= 45, "málo stylů: %zu", styles().size());
    std::set<std::string> files;
    for (auto& p : patches()) if (p.bank) files.insert(p.bank);
    for (const char* k : {"kit_rock", "kit_jazz", "kit_brush", "kit_loud", "kit_studio", "perc", "orch_perc"}) files.insert(k);
    std::vector<std::string> v(files.begin(), files.end());
    spread((int)v.size(), [&](int i) {
        auto raw = readAll(gBank + "/" + v[(size_t)i] + ".mgi");
        CHECK(!raw.empty(), "chybí zvuky %s", v[(size_t)i].c_str());
        auto b = decodeBank(v[(size_t)i], raw);
        CHECK(b && !b->zones.empty(), "zvuky %s nejdou přečíst", v[(size_t)i].c_str());
        if (b) sampleTests::checkMapping(*b);
        raw.resize(raw.size() / 2);
        CHECK(!decodeBank(v[(size_t)i], raw), "půlka souboru %s prošla jako celá", v[(size_t)i].c_str());
        CHECK(!decodeBank("x", {}), "prázdný soubor prošel");
    });
    kVisitors = false;               // what the regular band of each genre does; scenes.h looks after those who sit in
    testSamples();
    testBank122();
    testDrummer();
    testPicking();
    testBowing();
    testKeys();
    testExpression();
    testPlayers();
    testClubBass();
    testClubKits();
    testClub();
    testBreaks122();
    testHands122();
    testPunk122();
    testArcade122();
    testFactory();
    testReset();
    kVisitors = true;
    testGenres();
    kVisitors = false;
    testGuitars();
    testRoots();
    testRecital();
    testBand();
    testDirection();
    testPhrasing122();
    testIslands123();
    testGuitar123();
    testRap123();
    testExchanges();
    testAnswers122();
    testGuestCalls122();
    testRegister122();
    kVisitors = true;
}

static void repeatable() {
    spread((int)styles().size(), [&](int i) {
        Settings s; s.styles = {{i, 1.f}, {(i + 7) % (int)styles().size(), 0.5f}};
        Composer a(42), b(42), c(43);
        a.set(s); b.set(s); c.set(s);
        bool other = false;
        for (int k = 0; k < 120; k++) { auto x = a.next(), y = b.next(), z = c.next(); CHECK(sameBar(x, y), "%s: stejné zrno dalo jinou hudbu v taktu %d", styles()[(size_t)i].id.c_str(), k); other |= !sameBar(x, z); if (!sameBar(x, y)) break; }
        CHECK(other, "%s: jiné zrno dalo stejnou hudbu", styles()[(size_t)i].id.c_str());
    });
    // The sound too: the same settings and seed give the same samples.
    std::vector<float> x[2];
    for (auto& v : x) { Engine e(reader(), 48000, 7, 4); e.set(mixOf({{"funk", 1}, {"house", 1}})); v.resize(48000 * 2 * 12); e.render(v.data(), 48000 * 12); }
    CHECK(x[0] == x[1], "stejné zrno dalo jiný zvuk");
}

// Compare attacks and pitches, ignoring mixer channels, dynamics and humanisation.
using LeadLine = std::vector<std::pair<float, int>>;
static LeadLine leadLine(const BarOut& b) {
    LeadLine notes;
    for (auto& n : b.notes) if (n.ch / 2 == CLead) notes.emplace_back(n.beat, (int)n.key);
    return notes;
}

static void phraseBoundaries() {
    // At 7/8 the barline falls on an offbeat. Swing must not delay the
    // previous note's release past a new attack on the following downbeat.
    Settings swing = mixOf({{"swing", 1}});
    swing.metre = 7; swing.swing = 1; swing.traits[Melody] = 1;
    int downbeats = 0;
    for (int seed = 1; seed <= 4; seed++) {
        Composer c(seed);
        c.set(swing);
        float previousEnd = 0;
        int length = 1;
        for (int bar = 0; bar < length; bar++) {
            BarOut b = c.next();
            length = b.info.pieceBars;
            if (!bar) CHECK(b.beats == 3.5f && b.info.metre == 7, "chybí takt 7/8");
            float end = 0;
            for (const auto& n : b.notes) if (n.ch / 2 == CLead) {
                if (n.beat < 0.001f && previousEnd > 0) {
                    downbeats++;
                    float overlap = previousEnd - b.beats - n.beat;
                    CHECK(overlap <= 0.001f, "swing 7/8, zrno %d, takt %d: překryv melodie %.4f doby", seed, bar, overlap);
                }
                end = std::max(end, n.beat + n.dur);
            }
            previousEnd = end;
        }
    }
    CHECK(downbeats > 0, "chybí nástupy melodie na první dobu v 7/8");

    // In saved 1.7–1.9 pieces, punk's ending has a triad per bar. Recover their
    // pitch classes from the public chord names, independently of the lead.
    Settings punk = mixOf({{"punk", 1}});
    punk.key = 0; punk.metre = 4; punk.traits[Harmony] = 0;
    std::map<std::string, Chord> triads;
    for (int root = 0; root < 12; root++) for (auto degree : {"I", "i"}) {
        auto chord = transpose(parseRoman(degree), root);
        triads[chord.name()] = triads[chord.name(true)] = chord;
    }
    int released = 0, sustained = 0;
    for (int seed = 1; seed <= 24; seed++) {
        Composer c(seed);
        c.set(punk);
        c.replay(c.seedOf(0), punk.key, FirstPiece, 0, FormGeneration);
        BarOut a = c.next();
        while (a.info.pieceBar + 2 < a.info.pieceBars) a = c.next();
        BarOut b = c.next();
        CHECK(a.info.section == 'e' && b.info.section == 'e' && b.info.bar == b.info.bars - 1, "chybí závěr skladby %d", seed);
        bool known = triads.count(a.info.chord) && triads.count(b.info.chord);
        CHECK(known, "neočekávané závěrečné akordy %s → %s", a.info.chord.c_str(), b.info.chord.c_str());
        if (!known) continue;
        const auto& from = triads.at(a.info.chord);
        const auto& to = triads.at(b.info.chord);
        for (const auto& n : a.notes) if (n.ch / 2 == CLead) {
            bool held = n.beat + n.dur > a.beats + 0.001f;
            released += !(from.mask() & to.mask()) && !held;
            sustained += from.mask() != to.mask() && held;
            CHECK(from.has((int)n.key) && (!held || to.has((int)n.key)),
                  "závěr %d: tón %.0f nesedí na %s → %s (%.2f doby)", seed, n.key, a.info.chord.c_str(), b.info.chord.c_str(), n.dur);
        }
    }
    CHECK(released && sustained, "chybí ukončení před změnou akordu či společný držený tón v závěru");
}

static void phrases() {
    phraseBoundaries();
    Settings blues = mixOf({{"blues", 1}});
    blues.metre = 4;
    blues.bpm = 120;
    blues.key = 4;
    // The short intro and the twelve-bar head share the same chords. An early
    // glimpse of the melody must not shorten the head to a four-bar loop.
    for (int seed = 1; seed <= 48; seed++) {
        Composer withIntro(1), withoutIntro(2);
        for (auto* c : {&withIntro, &withoutIntro}) {
            c->set(blues);
            c->replay(seed, 4, c == &withIntro ? FirstPiece : SkippedIntro);
        }
        auto b = withIntro.next();
        while (b.info.section == 'i') b = withIntro.next();
        CHECK(b.info.bars == 12 && std::strchr("ab", b.info.section), "chybí dvanáctitaktové blues");
        for (int k = 0; k < 12; k++) {
            if (k) b = withIntro.next();
            CHECK(leadLine(b) == leadLine(withoutIntro.next()), "intro změnilo blues %d, takt %d", seed, k);
        }
    }

    // Listen through a range of seeds. The call stays, the answer changes.
    int calls = 0, recognised = 0, answered = 0;
    for (auto name : {"funk", "pop", "synthpop", "rock", "piano", "house"}) for (int seed = 1; seed <= 12; seed++) {
        Settings s = mixOf({{name, 1}});
        s.traits[Melody] = 1; s.variety = 0.9f; s.metre = 4;
        Composer c(seed);
        c.set(s);
        instrumental(c, seed);
        std::array<LeadLine, 16> bars;
        int length = 1;
        for (int i = 0; i < length; i++) {
            BarOut b = c.next();
            length = b.info.pieceBars;
            if (b.info.bars != 16 || !std::strchr("abd", b.info.section)) continue;
            bars[(size_t)b.info.bar] = leadLine(b);
            if (b.info.bar != 15 || bars[0].empty() || bars[8].empty()) continue;
            calls++;
            if (bars[0] == bars[8]) {
                recognised++;
                if (bars[6] != bars[14] || bars[7] != bars[15]) answered++;
            }
        }
    }
    printf("  %d návratů, %d stejných začátků, %d s jinou odpovědí\n", calls, recognised, answered);
    CHECK(calls > 100 && recognised * 4 > calls * 3 && answered * 2 > recognised, "ztratila se hlava či obměna tématu");
}

#include "groove.h"
#include "form.h"
#include "bass.h"
#include "ensemble.h"
#include "motif.h"
#include "dynamics.h"
#include "idioms.h"
#include "performance.h"
#include "songwriting.h"

static void theory() {
    testIdioms();
    testPerformance();
    testSongwriting();
    testGroove();
    testForm();
    phrases();
    testBass();
    testEnsemble();
    testMotif(MotifGeneration);
    testMotif(DynamicsGeneration);
    testMotif(MixGeneration);
    testMotif(StyleGeneration);
    testDynamics(DynamicsGeneration);
    testDynamics(StyleGeneration);
    testDynamics(PlayerGeneration);
    testDynamics(GenreGeneration);
    std::atomic<long> strong{0}, good{0}, chordNotes{0}, inScale{0}, notes{0};
    spread((int)styles().size() * 3, [&](int job) {
        int i = job / 3;
        Settings s; s.styles = {{i, 1.f}};
        Composer c((uint64_t)(job % 3) + 11);
        c.set(s);
        float ring = 0;
        for (int k = 0; k < 150; k++) {
            BarOut b = c.next();
            CHECK(b.bpm > 30 && b.bpm < 260, "%s: tempo %.1f", styles()[(size_t)i].id.c_str(), b.bpm);
            int voices = 0;
            for (auto& n : b.notes) {
                notes++;
                int ch = n.ch / 2;
                CHECK(n.beat >= -0.01f && n.beat < b.beats + (ch == CLead ? b.beats : 0.5f) && n.dur > 0 && n.vel > 0 && n.vel <= 1, "%s: nota mimo takt (část %d, %.2f, délka %.2f, síla %.2f)", styles()[(size_t)i].id.c_str(), ch, n.beat, n.dur, n.vel);
                voices += ch != CTex && ch != CRiser && ch != CImpact;
                if (ch < CBass || ch > CStab) continue;
                int id = b.info.patch[ch];
                CHECK(id >= 0, "%s: nota bez nástroje", styles()[(size_t)i].id.c_str());
                if (id < 0) continue;
                const Patch& p = patches()[(size_t)id];
                if (ch == CLead || ch == CCounter) {
                    CHECK(n.key >= p.lo && n.key <= p.hi && n.beat < b.beats,
                          "%s: melodie mimo rozsah či takt, %s %.0f v %.3f", styles()[(size_t)i].id.c_str(), p.id, n.key, n.beat);
                }
                CHECK(n.key >= p.lo - 13 && n.key <= p.hi + 13, "%s: %s hraje tón %.0f mimo rozsah %d–%d", styles()[(size_t)i].id.c_str(), p.id, n.key, p.lo, p.hi);
                if (ch == CComp || ch == CPad || ch == CArp || ch == CLead) { chordNotes++; uint16_t m = scaleMask(b.info.key, parentMode((Mode)b.info.mode)); inScale += m >> mod((int)n.key, 12) & 1; }
            }
            for (auto& n : b.notes) ring = std::max(ring, n.beat + n.dur);
            CHECK(ring > 0.4f * b.beats || (b.info.section == 'e' && b.info.bar == b.info.bars - 1), "%s: prázdný takt %d (část %c)", styles()[(size_t)i].id.c_str(), k, b.info.section);
            ring -= b.beats;
        }
    });
    printf("  %ld not, v tónině %.1f %% tónů harmonie a melodie\n", notes.load(), 100.0 * (double)inScale / (double)chordNotes);
    CHECK((double)inScale / (double)chordNotes > 0.88, "příliš mnoho tónů mimo tóninu");
    (void)strong; (void)good;
}

static void variety() {
    // Hours with one setting: no two pieces alike, and they differ in more than the key.
    spread((int)styles().size(), [&](int i) {
        Settings s; s.styles = {{i, 1.f}};
        Composer c(5);
        c.set(s);
        std::map<int, std::vector<int>> tune;
        std::set<std::string> titles;
        // A single bar may be a written rest or a drums-only intro.
        // Compare who actually plays in each section, ignoring its length.
        using Lineup = std::set<std::tuple<char, int, int>>;
        std::set<Lineup> sounds;
        const auto& id = styles()[(size_t)i].id;
        // A piano rag, a guitar with palmas or a pitched vocal chop should
        // not have to change solo instruments to demonstrate variety.
        // Compare performed answers within the first eight bars of the
        // main section, ignoring key, patch, velocity and human jitter.
        bool small = id=="ragtime" || id=="flamenco" || id=="garage";
        using Attacks = std::set<std::tuple<int, int, int>>;
        std::set<Attacks> patterns;
        Attacks attacks;
        int bars = 0;
        Lineup lineup;
        std::map<int, std::set<int>> soloists;       // who sings the tune, and in which pieces
        std::set<int> tempi, keys;
        double seconds = 0;
        int last = -1;
        while (seconds < 3 * 3600) {
            BarOut b = c.next();
            seconds += b.beats * 60 / b.bpm;
            if (b.info.piece != last) { last = b.info.piece; titles.insert(b.info.title); tempi.insert((int)std::lround(b.bpm)); keys.insert(b.info.key); }
            for (int ch=0; ch<=CStab; ++ch) if (b.info.patch[ch]>=0)
                lineup.emplace(b.info.section, ch, b.info.patch[ch]);
            if (b.info.patch[CLead]>=0) soloists[b.info.patch[CLead]].insert(b.info.piece);
            if (small && bars<8 && b.info.section==(id=="garage" ? 'd' : 'a')) {
                for (auto& note : b.notes) {
                    const int part = note.ch/2;
                    if (part==CLead || part==CComp || part==CBass || (id=="garage" && part<=CPerc))
                        attacks.emplace(bars, part, (int)std::lround(4*note.beat));
                }
                ++bars;
            }
            if (b.info.pieceBar+1==b.info.pieceBars) {
                if (small) {
                    CHECK(bars>=4 && !attacks.empty(), "%s: chybí hlavní fráze", id.c_str());
                    patterns.insert(attacks);
                    attacks.clear();
                    bars = 0;
                }
                sounds.insert(lineup);
                lineup.clear();
            }
            auto& t = tune[b.info.piece];
            // A song comes back, but with other words first or with another band, which may show only later in the piece.
            if (b.info.voiced && !b.info.pieceBar) for (int ch = 0; ch <= CStab; ++ch) t.push_back(-1 - b.info.patch[ch]);
            if (t.size() < 200) for (auto& n : b.notes) if (n.ch / 2 == CVoice) t.push_back(-1000 - (int)n.key * 100 - (int)n.from);
            // Melody, or the chords and the bass where there is none, as steps from the key.
            for (int ch : {(int)CLead, (int)CArp, (int)CComp, (int)CComp2, (int)CBass, (int)CPad}) for (auto& n : b.notes) if (n.ch / 2 == ch && t.size() < 900) t.push_back(mod((int)n.key - b.info.key, 12) * 100 + (int)(n.beat * 8) % 100);
        }
        std::set<std::vector<int>> all;
        for (auto& [k, t] : tune) CHECK(all.insert(t).second, "%s: skladba %d se zopakovala", styles()[(size_t)i].id.c_str(), k);
        size_t n = tune.size();
        CHECK(n >= 20 && n <= 130, "%s: %zu skladeb za 3 hodiny", styles()[(size_t)i].id.c_str(), n);
        CHECK(keys.size() >= 5, "%s: jen %zu tónin", styles()[(size_t)i].id.c_str(), keys.size());
        bool few = id == "piano" || id == "chiptune" || id == "classicalguitar";     // one instrument on purpose
        const auto regular = std::max_element(soloists.begin(), soloists.end(), [](auto& a, auto& b) { return a.second.size() < b.second.size(); });
        const bool stays = regular != soloists.end() && 2*regular->second.size() > n;
        if (small) {
            CHECK(patterns.size() >= n/2,
                  "%s: jen %zu odlišných rytmických odpovědí z %zu skladeb", id.c_str(),patterns.size(),n);
            if (id=="garage") CHECK(sounds.size()>=9 && stays, "garage: nevyužité obsazení");
            if (id=="ragtime") CHECK(stays && regular->first==patchIndex("piano_bright"), "ragtime: změna sólového nástroje");
            if (id=="flamenco") {                    // either of the two nylon guitars, a singer or a violin only visits
                std::set<int> guitar = soloists[patchIndex("gtr_nylon")];
                guitar.insert(soloists[patchIndex("gtr_concert")].begin(), soloists[patchIndex("gtr_concert")].end());
                CHECK(2*guitar.size() > n, "flamenco: kytara vede jen %zu skladeb z %zu", guitar.size(), n);
            }
            printf("  %s: %zu rytmických odpovědí, %zu obsazení, %zu skladeb\n",id.c_str(),patterns.size(),sounds.size(),n);
        } else if (id=="hindustaniclassical") {
            CHECK(soloists.size()>=3 && sounds.size()>=3, "nestřídají se sólisté nad tanpúrou");
        } else CHECK(few || sounds.size() >= std::min<size_t>(n / 4, 12), "%s: jen %zu různých obsazení z %zu skladeb", styles()[(size_t)i].id.c_str(), sounds.size(), n);
        CHECK(tempi.size() >= 4, "%s: jen %zu temp", styles()[(size_t)i].id.c_str(), tempi.size());
    });
}

static void bandParts() {
    const int piano = styleIndex("piano"), swing = styleIndex("swing"), chip = styleIndex("chiptune");
    const int metal = styleIndex("metal"), film = styleIndex("film"), celtic = styleIndex("celtic");
    Settings base = mixOf({{"film", 1}});
    base.metre = 4;
    base.traits[Melody] = 1;
    base.morphBars = 4;
    Settings pinned = base;
    pinned.band[BandDrums] = metal;
    pinned.band[BandBass] = swing;
    pinned.band[BandBacking] = chip;
    pinned.band[BandLead] = piano;
    pinned.band[BandHarmony] = swing;
    Spec autoMix = Composer::preview(base), chosen = Composer::preview(pinned);
    CHECK(chosen.lead == film && chosen.src[RForm] == film && chosen.bpm == autoMix.bpm, "host změnil hlavní styl nebo tempo");
    CHECK(chosen.stretch[RKick] == 0.5f && chosen.stretch[RBass] == 0.5f, "hosté se nepřizpůsobili tempu");
    Settings half = pinned; half.rhythm = HalfTime;
    CHECK(Composer::preview(half).stretch[RKick] == 1.f, "půlený rytmus se nepromítl do zamčených bicích");
    CHECK(!supportsBandPart(styles()[(size_t)piano], BandDrums) && !supportsBandPart(styles()[(size_t)piano], BandBass) &&
          supportsBandPart(styles()[(size_t)celtic], BandDrums), "chybná nabídka partů");

    // Unknown styles and styles without that part must sound just like Auto.
    Settings invalid = base;
    invalid.band[BandBass] = invalid.band[BandDrums] = piano;
    invalid.band[BandLead] = (int)styles().size();
    invalid.band[BandBacking] = -2;
    Composer plain(39), ignored(39), band(39);
    plain.set(base); ignored.set(invalid); band.set(pinned);
    auto banks = Composer::banks(pinned, band.seedOf(0));
    for (auto name : {"kit_loud", "bass_upright", "piano"}) CHECK(std::find(banks.begin(), banks.end(), name) != banks.end(), "chybí nástroj hosta %s", name);
    CHECK(std::find(banks.begin(), banks.end(), "timpani") == banks.end(), "po výměně bicích zůstaly tympány");
    bool kick = false, bass = false, backing = false, lead = false, harmony = false, resting = false;
    for (int k = 0; k < 64; k++) {
        BarOut a = plain.next(), b = band.next();
        CHECK(sameBar(a, ignored.next()), "neplatná volba změnila takt %d", k);
        const Info& info = b.info;
        for (int r = 0; r < RoleCount; r++) CHECK(info.assigned[r] == chosen.src[r], "chybný zdroj role %d v taktu %d", r, k);
        resting |= info.source[RLead] < 0 && info.assigned[RLead] == piano;
        harmony |= info.chord != a.info.chord;
        for (auto& n : b.notes) {
            int ch = n.ch / 2;
            kick |= ch == CKick;
            bass |= ch == CBass && info.patch[ch] == patchIndex("bass_upright");
            backing |= ch == CComp && info.patch[ch] == patchIndex("chip_arp");
            lead |= ch == CLead && std::string_view(patches()[(size_t)info.patch[ch]].id).starts_with("piano");
            CHECK(ch != CComp2 && ch != CPad && ch != CStab && ch != CTimp, "cizí nástroj v zamčeném partu %d", ch);
        }
    }
    CHECK(kick && bass && backing && lead && harmony && resting, "některý z hostů se neprojevil nebo chybí při pauze: %d%d%d%d%d%d", kick, bass, backing, lead, harmony, resting);

    // Switch live to percussion only. The drum kit changes together, including its missing roles.
    pinned.band[BandDrums] = celtic;
    band.set(pinned);
    bool perc = false;
    for (int k = 0; k < 20; k++) {
        BarOut b = band.next();
        auto& src = b.info.assigned;
        bool old = src[RKick] == metal && src[RSnare] == metal && src[RHats] == metal && src[RPerc] == -1;
        bool changed = src[RKick] == -1 && src[RSnare] == -1 && src[RHats] == -1 && src[RPerc] == celtic;
        CHECK(changed || (k < pinned.morphBars - 1 && old), "smíšená sada bicích po změně v taktu %d", k);
        if (changed) for (auto& n : b.notes) {
            int ch = n.ch / 2;
            perc |= ch == CPerc;
            CHECK(ch >= CPerc && ch != CTimp, "po výměně zůstaly původní bicí %d", ch);
        }
    }
    CHECK(perc, "samotné perkuse nebyly slyšet");
    band.set(base);
    for (int k = 1; k < base.morphBars; k++) band.next();
    auto unlocked = band.next();
    CHECK(std::equal(autoMix.src, autoMix.src + RoleCount, unlocked.info.assigned), "po odemčení se nevrátilo Auto");

    // A long solo borrows chords from its theme. Unlocking must release that cached harmony too.
    Settings jazz = mixOf({{"swing", 1}});
    jazz.key = 2; jazz.metre = 4; jazz.morphBars = 1;
    Settings heavy = jazz; heavy.band[BandHarmony] = metal;
    Composer solo(3), reference(3);
    solo.set(heavy); reference.set(heavy);
    bool released = false, newChords = false;
    for (int k = 0; k < 80; k++) {
        auto x = solo.next(), y = reference.next();
        if (x.info.section != 's') continue;
        if (released) newChords |= x.info.assigned[RHarm] == swing && x.info.chord != y.info.chord;
        else if (x.info.bar == 1) { solo.set(jazz); released = true; }
    }
    CHECK(newChords, "po odemčení uprostřed sóla zůstala stará harmonie");
}

#include "mix.h"
#include "arrangement.h"
#include "duet.h"
#include "lineups.h"

static void blends() {
    bandParts();
    testMix();
    testArrangement();
    testFusion();
    // Every pair of styles plays, and both of them are really heard in it.
    int n = (int)styles().size();
    std::vector<std::pair<int, int>> pairs;
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pairs.push_back({a, b});
    std::atomic<int> both{0};
    spread((int)pairs.size(), [&](int i) {
        auto [a, b] = pairs[(size_t)i];
        Settings s; s.styles = {{a, 0.5f}, {b, 0.5f}};
        Composer c((uint64_t)i + 1, Mixed);
        c.set(s);
        bool ha = false, hb = false;
        for (int k = 0; k < 40; k++) {
            BarOut o = c.next();
            CHECK(!o.notes.empty(), "%s + %s: ticho v taktu %d", styles()[(size_t)a].id.c_str(), styles()[(size_t)b].id.c_str(), k);
            auto& src = o.info.assigned;
            auto machine = [](int i) {
                return i >= 0 && styles()[i].club();
            };
            // Only a second club sequencer can lend a snare or hats.
            // Salsa uses just the hat line, cumbia has no hats.
            int kit = src[RKick] >= 0 ? src[RKick] : std::max(src[RSnare], src[RHats]);
            for (Role r : {RKick, RSnare, RHats}) {
                int who = src[r];
                bool hybrid = machine(kit) && machine(who) && who != kit;
                CHECK(hybrid ? (r != RKick && (who == a || who == b) && styles()[who].has(r)) :
                      who == (kit >= 0 && styles()[kit].has(r) ? kit : -1), "nesourodé bicí");
            }
            CHECK((src[RHarm] == a || src[RHarm] == b) &&
                  (src[RForm] == src[RHarm] || (kit >= 0 && src[RForm] == kit && src[RBass] == kit)),
                  "formu neurčuje harmonie ani rytmická sekce");
            for (auto& note : o.notes) {
                int ch = note.ch / 2;
                // The hook of a written score may sit on its arpeggio or its stabs.
                if (ch == CPerc || ch == CCym || ch > CStab) continue;
                int player = ch == CLead || ch == CCounter ? src[RLead] : ch == CComp ? src[RComp] : ch == CComp2 ? src[RComp2] : ch == CPad ? src[RPad] : ch == CArp ? src[RArp] :
                             ch == CStab ? src[RStab] : ch == CBass ? src[RBass] : src[ch == CKick ? RKick : ch == CSnare ? RSnare : RHats];
                if (player < 0) continue;
                ha |= player == a;
                hb |= player == b;
                // The pianist performs the pop lead and changes with two hands.
                if (ch == CLead && styles()[player].id == "piano" && styles()[src[RHarm]].id == "pop") {
                    ha |= src[RHarm] == a;
                    hb |= src[RHarm] == b;
                }
            }
        }
        both += ha && hb;
        CHECK(ha && hb, "%s + %s: hraje jen jeden z nich", styles()[(size_t)a].id.c_str(), styles()[(size_t)b].id.c_str());
    });
    printf("  %zu dvojic, oba styly slyšet v %d\n", pairs.size(), both.load());
}

static std::string names(const Settings& s) {
    std::string text;
    for (auto& [i, x] : s.styles) text += (text.empty() ? "" : " ") + styles()[(size_t)i].id;
    return text;
}

static void anySettings() {
    std::vector<std::string> bad;
    spread(1200, [&](int i) {
        Rng r((uint64_t)i * 77 + 5);
        Composer c((uint64_t)i);
        c.set(randomSettings(r));
        float ring = 0;
        for (int k = 0; k < 90; k++) {
            if (k % 13 == 12) c.set(randomSettings(r));
            if (r.chance(0.02f)) c.skip();
            BarOut o = c.next();
            for (auto& n : o.notes) ring = std::max(ring, n.beat + n.dur);
            // A band that stops together before the next part has played a beat and a half by then.
            bool ok = std::isfinite(o.bpm) && o.bpm > 25 && o.bpm < 300 && (ring > std::min(0.4f * o.beats, 1.45f) || (o.info.section == 'e' && o.info.bar == o.info.bars - 1));
            ring -= o.beats;
            for (auto& n : o.notes) ok &= std::isfinite(n.beat) && std::isfinite(n.dur) && std::isfinite(n.vel) && std::isfinite(n.key) && (n.ch / 2 == CVoice ? n.key >= 0 : n.key > 10) && n.key < 125 && n.ch >= 0 && n.ch < ChanCount * 2;
            CHECK(ok, "náhodné nastavení %d (%s), takt %d (%c %d/%d): tempo %.1f, %zu not, zní %.1f", i, names(c.settings()).c_str(), k, o.info.section, o.info.bar, o.info.bars, o.bpm, o.notes.size(), ring + o.beats);
            if (!ok) break;
        }
    });
}

struct Sound { double lufs, peak, quiet, jump, dc; bool finite; };
static Sound listen(const std::vector<float>& x, int sr, size_t from = 0) {
    Sound s{0, 0, 0, 0, 0, true};
    Biquad lo, hi; lo.highpass((float)sr, 60, 0.6f); hi.shelf((float)sr, 1500, 4, true);
    double e = 0, dc = 0, w = 0; size_t n = 0; int run = 0, win = sr / 50;
    for (size_t i = from; i < x.size() / 2; i++) {
        float a = x[2 * i], b = x[2 * i + 1];
        if (!std::isfinite(a) || !std::isfinite(b)) { s.finite = false; return s; }
        s.peak = std::max<double>({s.peak, std::fabs(a), std::fabs(b)});
        if (i > from) s.jump = std::max<double>({s.jump, std::fabs(a - x[2 * i - 2]), std::fabs(b - x[2 * i - 1])});
        dc += a + b; w += a * a + b * b; n++;
        if (n % (size_t)win == 0) { run = w / win < 1e-6 ? run + 1 : 0; s.quiet = std::max(s.quiet, run * 0.02); w = 0; }
        float p[1] = {a}, q[1] = {b}; lo.run(p, q, 1); hi.run(p, q, 1); e += p[0] * p[0] + q[0] * q[0];
    }
    s.lufs = -0.691 + 10 * std::log10(e / (double)n + 1e-12); s.dc = std::fabs(dc / (double)(2 * n));
    return s;
}

#include "mixer.h"
#include "charts.h"
#include "clean.h"

static void sound() {
    testClean();
    // Every style as sound: level, no clicks, no holes, no overload.
    std::vector<std::string> out(styles().size());
    std::atomic<int> next{0};
    std::vector<std::thread> t;
    for (int k = 0; k < 5; k++) t.emplace_back([&] { for (int i; (i = next++) < (int)styles().size();) {
        Engine e(reader(), 48000, 3, 2);
        Settings s; s.styles = {{i, 1.f}};
        e.set(s);
        std::vector<float> x(48000 * 2 * 40);
        e.render(x.data(), 48000 * 40);
        Sound q = listen(x, 48000, 48000);
        const char* id = styles()[(size_t)i].id.c_str();
        CHECK(q.finite, "%s: neplatné vzorky", id);
        CHECK(q.peak <= 0.895, "%s: špička %.3f", id, q.peak);
        CHECK(q.lufs > -23 && q.lufs < -10.5, "%s: hlasitost %.1f", id, q.lufs);
        CHECK(q.quiet < 1.0, "%s: ticho %.2f s", id, q.quiet);
        CHECK(q.dc < 0.01, "%s: posun nuly %.4f", id, q.dc);
        CHECK(e.store.failures() == 0, "%s: %d zvuků se nenačetlo", id, e.store.failures());
    } });
    for (auto& x : t) x.join();

    // Let the automatic level matcher settle across a whole song. A larger
    // velocity in the score alone used to disappear in the final mix.
    constexpr int sr = 24000;
    Settings pop = mixOf({{"pop", 1}});
    pop.metre = 4;
    pop.bpm = 120;
    double rise = 0;
    for (const uint64_t seed : {24, 1, 4}) {
        Engine e(reader(), sr, seed, 2);
        e.set(pop);
        Composer form(seed);
        form.set(pop);
        std::vector<double> verses, choruses;
        for (auto b = form.next(); b.info.piece == 0; b = form.next()) {
            int frames = 2 * sr * b.info.bars;
            std::vector<float> x(frames * 2);
            e.render(x.data(), frames);
            auto level = listen(x, sr);
            CHECK(level.finite && level.peak <= 0.895, "přebuzení při gradaci");
            if (b.info.section == 'a') verses.push_back(level.lufs);
            if (b.info.section == 'b') choruses.push_back(level.lufs);
            for (int j = 1; j < b.info.bars; ++j) form.next();
        }
        CHECK(!verses.empty() && choruses.size() >= 2 && choruses.front() > verses.front() + .4 &&
              choruses.back() > choruses.front() + 0.4, "ve výsledném zvuku zanikla gradace popové skladby");
        rise += (choruses.front() - verses.front()) / 3;
    }
    CHECK(rise > 1, "refrén je proti sloce hlasitější jen o %.1f dB", rise);     // recordings: 1.2 to 3.3 dB
}

static void morphs() {
    // From one world to another: the tempo glides, nothing stops, nothing clicks.
    struct M { Settings a, b; const char* name; };
    std::vector<M> v = {
        {mixOf({{"techno", 1}, {"ambient", 1}}), mixOf({{"swing", 1}, {"funk", 1}}), "techno+ambient -> swing+funk"},
        {mixOf({{"classical", 1}}), mixOf({{"dnb", 1}}), "klasika -> drum & bass"},
        {mixOf({{"metal", 1}}), mixOf({{"bossa", 1}}), "metal -> bossa nova"},
        {mixOf({{"ambient", 1}}), mixOf({{"trance", 1}}), "ambient -> trance"},
        {mixOf({{"reggae", 1}}), mixOf({{"baroque", 1}}), "reggae -> baroko"},
        {mixOf({{"trap", 1}, {"film", 1}}), mixOf({{"salsa", 1}, {"house", 1}}), "trap+film -> salsa+house"},
    };
    std::vector<std::thread> t;
    for (auto& m : v) t.emplace_back([&m] {
        Engine e(reader(), 48000, 9, 2);
        std::vector<double> bpm; std::vector<int> pieces, voice;
        e.onBar = [&](const BarOut& b, int64_t) {
            bpm.push_back(b.bpm); pieces.push_back(b.info.piece);
            const auto sung = std::find_if(b.notes.begin(), b.notes.end(), [](auto& n) { return n.ch / 2 == CVoice; });
            voice.push_back(sung == b.notes.end() ? -1 : (int)sung->singer);
        };
        e.set(m.a);
        std::vector<float> x(48000 * 2 * 70);
        e.render(x.data(), 48000 * 25);
        size_t before = bpm.size();
        e.set(m.b);
        e.render(&x[48000 * 2 * 25], 48000 * 45);
        // Where another singer starts, the band is in the tempo of the song at once.
        for (size_t i = std::max<size_t>(1, before); i < bpm.size(); i++) if (pieces[i] == pieces[i - 1] && (voice[i] < 0 || voice[i] == voice[i - 1])) {
            double r = bpm[i] / bpm[i - 1];
            for (double k : {2.0, 0.5}) if (std::fabs(std::log(r * k)) < std::fabs(std::log(r))) r *= k;      // twice as many beats is the same speed
            CHECK(std::fabs(std::log(r)) < 0.16, "%s: tempo skočilo %.0f -> %.0f", m.name, bpm[i - 1], bpm[i]);
        }
        Sound q = listen(x, 48000, 48000);
        CHECK(q.finite && q.peak <= 0.895, "%s: špička %.3f", m.name, q.peak);
        CHECK(q.quiet < 0.5, "%s: ticho %.2f s", m.name, q.quiet);
        std::lock_guard l(gPrint);
        printf("  %-32s tempo %.0f -> %.0f, nejdelší ticho %.2f s\n", m.name, bpm[before - 1], bpm.back(), q.quiet);
    });
    for (auto& x : t) x.join();
}

static bool sameMusic(const BarOut& a, const BarOut& b) {
    const Info& x = a.info;
    const Info& y = b.info;
    if (a.bpm != b.bpm || a.beats != b.beats || x.seed != y.seed || x.title != y.title ||
        x.section != y.section || x.bar != y.bar || x.bars != y.bars || x.pieceBar != y.pieceBar || x.pieceBars != y.pieceBars ||
        x.key != y.key || x.home != y.home || x.mode != y.mode || x.metre != y.metre || x.chord != y.chord ||
        x.energy != y.energy || x.startMode != y.startMode || x.startBpm != y.startBpm || x.generation != y.generation ||
        a.mix.expressionDb != b.mix.expressionDb || a.mix.breakdown != b.mix.breakdown ||
        !std::equal(x.patch, x.patch + ChanCount, y.patch) || !std::equal(x.source, x.source + RoleCount, y.source) ||
        !std::equal(x.assigned, x.assigned + RoleCount, y.assigned)) return false;
    // The mixer's two slots per part may swap depending on what was ringing before the piece.
    return std::equal(a.notes.begin(), a.notes.end(), b.notes.begin(), b.notes.end(), [](const NoteOut& p, const NoteOut& q) {
        return p.ch / 2 == q.ch / 2 && p.beat == q.beat && p.dur == q.dur && p.key == q.key && p.vel == q.vel &&
               p.slide == q.slide && p.slideTime == q.slideTime && p.swell == q.swell && p.pan == q.pan && p.ms == q.ms && p.mute == q.mute &&
               p.legato == q.legato && p.arc == q.arc && p.nail == q.nail;
    });
}

static void replayTimeline(int generation) {
    Settings a = mixOf({{"house", 1}}), b = mixOf({{"swing", 1}}), c = mixOf({{"film", 1}});
    a.key = 3; b.key = 7; c.key = 1;
    a.bpm = 160; b.bpm = 140; c.bpm = 150;
    a.metre = 4;
    b.band[BandLead] = styleIndex("chiptune");
    c.band[BandDrums] = styleIndex("rock");
    constexpr int frames = 48000 * 24;
    std::vector<float> live(frames * 2), saved(frames * 2);
    std::vector<BarOut> bars;
    Engine e(reader(), 48000, 13);
    if (generation == CurrentGeneration) e.set(a, 1);
    else e.replay(Composer(13).seedOf(0), a.key, FirstPiece, a.bpm, {{0, a}}, 1, generation);
    e.onBar = [&](const BarOut& bar, int64_t) {
        bars.push_back(bar);
        if (bar.info.pieceBar == 3) { e.set(c, 2); e.set(b, 3); }  // only the last edit reaches bar 4
        if (bar.info.pieceBar == 7) e.set(c, 4);
    };
    e.render(live.data(), frames);
    Mark start, last;
    bool recorded = e.at(0, &start, nullptr) && e.at(frames - 1, &last, nullptr) &&
                    last.timeline && last.timeline->size() == 3;
    CHECK(recorded, "neuložily se obě změny skladby");
    if (!recorded) return;
    const Timeline& score = *last.timeline;
    CHECK(start.timeline && start.timeline->size() == 1 && start.revision == 1, "pozdější změna přepsala první takt");
    CHECK(start.info.generation == generation && last.info.generation == generation, "živá změna nezachovala verzi %d", generation);
    CHECK(score[0].bar == 0 && score[1].bar == 4 && score[1].settings.styles == b.styles && score[2].bar == 8 &&
          last.startKey == a.key && last.info.home == c.key && last.cue == 2 && last.revision == 4, "špatné pořadí změn nebo tónina");

    // Export in a fresh engine must play both transitions at the same sample.
    auto replay = [&](Engine& target) {
        target.replay(last.info.seed, last.startKey, last.info.startMode, last.info.startBpm, score, 5, generation);
    };
    // With less cache than the instruments in a transition, an export
    // must still match sample for sample, regardless of loader timing.
    Engine out(reader(), 48000, 97, 3, 32u << 20);
    replay(out);
    // Check the export against a composer receiving the two settings changes
    // directly. Keep playing old recordings through the change of generation.
    Composer ref(71);
    ref.set(a);
    ref.replay(last.info.seed, last.startKey, last.info.startMode, last.info.startBpm, generation);
    size_t n = 0;
    Mark following;
    out.onBar = [&](const BarOut& bar, int64_t frame) {
        if (bar.info.seed != last.info.seed) {
            if (bar.info.pieceBar == 0) out.at(frame, &following, nullptr);
            return;
        }
        if (n == 4) ref.set(b);
        if (n == 8) ref.set(c);
        Mark m;
        CHECK(out.at(frame, &m, nullptr) && m.info.generation == generation && m.revision == 5 &&
              m.cue == (n < 4 ? 0 : n < 8 ? 1 : 2), "verze %d, chybná změna v taktu %zu", generation, n);
        CHECK(sameMusic(ref.next(), bar), "verze %d, jiná hudba při přehrávání v taktu %zu", generation, n);
        if (n < bars.size()) CHECK(sameMusic(bars[n], bar), "verze %d, při exportu se změnil takt %zu", generation, n);
        n++;
        // A change during the final bar belongs to bar zero of the following piece.
        if (bar.info.pieceBar == bar.info.pieceBars - 1) out.set(b, 7);
    };
    out.render(saved.data(), frames);
    CHECK(n == bars.size() && saved == live, "verze %d, po obnovení změn se liší zvuk", generation);

    if (generation != CurrentGeneration) {
        for (int sec = 0; sec < 420 && !following.timeline; sec++) out.render(saved.data(), 48000);
        const Info automatic = ref.next().info; // no last-bar edit in the reference composer
        CHECK(n > 8 && automatic.pieceBar == 0 && automatic.startMode == FullIntro &&
              automatic.generation == CurrentGeneration && following.info.generation == CurrentGeneration,
              "po dohrání skladby zůstal starý generátor verze %d", generation);
        CHECK(following.timeline && following.timeline->size() == 1 && following.cue == 0 && following.revision == 7 &&
              following.info.startMode == FullIntro && following.timeline->front().bar == 0 && following.timeline->front().settings.styles == b.styles,
              "změna po posledním taktu se neuložila k nové skladbě");
    }

    // A live edit between the two recorded changes replaces the rest of the score.
    replay(e);
    Mark before, after;
    e.onBar = [&](const BarOut& bar, int64_t frame) {
        int k = bar.info.pieceBar;
        if (k == 5) { e.at(frame, &before, nullptr); e.set(a, 6); }
        if (k == 10) e.at(frame, &after, nullptr);
    };
    e.render(saved.data(), frames);
    CHECK(before.timeline && before.timeline->size() == 3 && before.cue == 1 && before.revision == 5 &&
          after.timeline && after.timeline->size() == 3 && after.cue == 2 && after.revision == 6 && after.info.generation == generation &&
          (*after.timeline)[2].bar == 6 && (*after.timeline)[2].settings.styles == a.styles && after.info.home == a.key,
          "ruční změna nezrušila budoucí přechod nebo přepsala minulost");

    // Skipping during a replay must not carry future changes into the next piece.
    replay(e);
    Mark next;
    e.onBar = [&](const BarOut& bar, int64_t frame) {
        if (bar.info.seed == last.info.seed && bar.info.pieceBar == 1) {
            CHECK(bar.info.generation == generation, "před přeskočením nehrála verze %d", generation);
            e.skip();
        }
        if (bar.info.seed != last.info.seed && bar.info.pieceBar == 0) e.at(frame, &next, nullptr);
    };
    e.render(saved.data(), frames);
    CHECK(next.info.startMode == SkippedIntro && next.info.generation == CurrentGeneration && next.timeline && next.timeline->size() == 1 && next.cue == 0 &&
          next.timeline->front().bar == 0 && next.timeline->front().settings.styles == a.styles, "po přeskočení chybí začátek nové skladby");
    Mark end;
    CHECK(e.at(e.position() - 1, &end, nullptr) && end.info.seed == next.info.seed && end.info.pieceBar > 8 &&
          end.cue == 0 && end.info.home == a.key && end.info.generation == CurrentGeneration, "po přeskočení se provedla změna z předchozí skladby");
}

#include "seek.h"
#include "transitions.h"
#include "radio.h"
#include "atomic_skip.h"
#include "priority.h"
#include "prompt.h"
#include "vocals.h"

static void testSwitches() {
    testAtomicSkip();
    testPriority();
    testPromptSwitch();
    testFreshStart();
    testSwitchLevels();
}

// A saved rock piece from 1.5 and 1.6. Bar 16 has two distinct melodic
// answers and two drum fills. All three versions shared the same form.
static void legacyPiece() {
    Settings s = mixOf({{"rock", 1}});
    s.metre = 4; s.key = 2; s.swing = 0; s.traits[Melody] = 1; s.variety = 1;
    const std::vector<std::pair<char, int>> form = {
        {'a', 16}, {'p', 8}, {'b', 16}, {'a', 16}, {'b', 16}, {'c', 8}, {'s', 16}, {'b', 16}, {'e', 4}
    };
    const std::vector<std::pair<float, int>> drums15 = {
        {0, 36}, {0.5f, 36}, {2, 36}, {2.5f, 36}, {1, 38},
        {0, 51}, {0.5f, 51}, {1, 51}, {1.5f, 51}, {2, 51}, {2.5f, 51},
        {1, 54}, {3, 54}, {3, 50}, {3.25f, 38}, {3.5f, 38}, {3.75f, 38}
    };
    const std::vector<std::pair<float, int>> drums16 = {
        {0, 36}, {1.5f, 36}, {2, 36}, {1, 38}, {0, 51}, {0.5f, 51}, {1, 51},
        {1, 54}, {3, 54}, {2, 50}, {2.5f, 45}, {3, 41}, {3.25f, 41}, {3.5f, 41}, {3.75f, 41}
    };
    for (int generation : {ClassicGeneration, PhraseGeneration, DrumGeneration}) {
        Composer c(33);
        c.set(s);
        c.replay(1701, 2, SkippedIntro, 132, generation);
        std::vector<std::pair<char, int>> sections;
        BarOut fill;
        for (int k = 0; k < 116; ++k) {
            auto bar = c.next();
            if (bar.info.bar == 0) sections.emplace_back(bar.info.section, bar.info.bars);
            if (k == 15) fill = std::move(bar);
        }
        auto next = c.next().info;
        CHECK(sections == form && next.pieceBar == 0 && next.generation == CurrentGeneration,
              "verze %d, změněná stavba uložené skladby nebo přechod na další", generation);
        std::vector<std::pair<float, int>> hits;
        std::vector<int> melody;
        for (const auto& n : fill.notes) {
            if (n.ch / 2 <= CPerc) hits.emplace_back(n.beat, (int)n.key);
            if (n.ch / 2 == CLead) melody.push_back((int)n.key);
        }
        const std::vector<int> expected = generation == ClassicGeneration ? std::vector<int>{62, 64, 62} : std::vector<int>{59, 62, 62};
        const auto& drums = generation == DrumGeneration ? drums16 : drums15;
        CHECK(fill.info.generation == generation && hits == drums && melody == expected,
              "verze %d, změněné bicí nebo melodie uložené skladby", generation);
    }
}

static void again() {
    legacyPiece();
    seekTests();
    transitionTests();
    radioTests();
    // Older favourites have neither an intro flag nor a saved tempo. Starting
    // playback while another track is playing must still match a fresh export.
    Settings legacy = mixOf({{"chiptune", 1}});
    legacy.bpm = 154;
    Composer exportV1(12), playerV1(13);
    auto slower = legacy;
    slower.bpm = 145;
    playerV1.set(slower);
    playerV1.next();
    for (auto c : {&exportV1, &playerV1}) {
        c->set(legacy);
        c->replay(1234, 2, FullIntro, 0, ClassicGeneration);
    }
    for (int bar = 0; bar < 40; ++bar)
        CHECK(sameMusic(exportV1.next(), playerV1.next()), "starší oblíbená změnila tempo nebo noty v taktu %d", bar);

    // 'Next' may be the first button pressed, before any key has been chosen.
    Composer skipped(7), restored(8);
    skipped.skip();
    BarOut initial = skipped.next();
    restored.replay(initial.info.seed, initial.info.home, initial.info.startMode, initial.info.startBpm);
    CHECK(initial.info.startMode == SkippedIntro && sameMusic(initial, restored.next()), "chybný nástup po přeskočení před spuštěním");

    // Compare every bar with both a fresh composer (export) and one playing something else (favourites).
    spread((int)styles().size(), [&](int i) {
        const char* id = styles()[(size_t)i].id.c_str();
        for (int variant = 0; variant < 3; variant++) {
            Settings s; s.styles = {{i, 1.f}};
            if (variant == 1) s.styles.push_back({(i + 11) % (int)styles().size(), 0.4f});
            if (variant == 2) { s.key = i % 12; s.metre = 3; }
            Composer original(77 + variant);
            original.set(s);
            for (int mode : {FirstPiece, FullIntro, SkippedIntro}) {
                if (mode == SkippedIntro) { original.next(); original.skip(); }
                BarOut bar = original.next();
                const Info start = bar.info;
                CHECK(start.startMode == mode && start.startBpm > 0 && start.pieceBar == 0 && start.pieceBars > 0, "%s: chybný nástup %d", id, mode);
                Composer fresh(42), playing(5);
                playing.set(mixOf({{"techno", 1}}));
                for (int k = 0; k < 9; k++) playing.next();
                for (Composer* c : {&fresh, &playing}) {
                    c->set(s);
                    c->replay(start.seed, start.home, start.startMode, start.startBpm);
                }
                for (int k = 0; k < start.pieceBars; k++) {
                    if (k) bar = original.next();
                    bool ok = bar.info.startMode == mode && bar.info.startBpm == start.startBpm &&
                              sameMusic(bar, fresh.next()) && sameMusic(bar, playing.next());
                    CHECK(ok, "%s: varianta %d, nástup %d, jiná hudba v taktu %d/%d", id, variant, mode, k + 1, start.pieceBars);
                    if (!ok) return;
                }
            }
        }
    });
    for (int generation = ClassicGeneration; generation <= CurrentGeneration; ++generation) replayTimeline(generation);
}

static void live() {
    // As on a phone: a thread renders in small pieces while another one keeps changing everything.
    Engine e(reader(), 48000, 21, 2, 60u << 20);
    e.slack = [] { return 0.5; };                       // little sound in the buffer, so the composer must never wait
    Rng r(4);
    e.set(randomSettings(r));
    std::atomic<bool> stop{false};
    std::thread hands([&] { while (!stop) { std::this_thread::sleep_for(std::chrono::milliseconds(3)); switch (r.i(6)) { case 0: e.skip(); break; case 1: e.replay(r.next()); break; case 2: e.prepare(); break; default: e.set(randomSettings(r)); } Mark m; Meter q; e.at(e.position(), &m, &q); } });
    std::vector<float> x(48000 * 2 * 100);
    double worst = 0;
    for (size_t f = 0; f < x.size() / 2; f += 480) {
        auto t0 = std::chrono::steady_clock::now();
        e.render(&x[2 * f], 480);
        worst = std::max(worst, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    }
    stop = true; hands.join();
    Sound q = listen(x, 48000, 48000 * 5);
    CHECK(q.finite && q.peak <= 0.895, "špička %.3f", q.peak);
    printf("  nejdelší výpočet 10 ms zvuku %.1f ms, zvuky v paměti %.0f MB\n", worst * 1000, (double)e.store.bytes() / 1e6);
    CHECK(worst < 0.25, "výpočet se zdržel %.0f ms", worst * 1000);
    CHECK(e.store.bytes() < (260u << 20), "zvuky zabírají %.0f MB", (double)e.store.bytes() / 1e6);
}

static void little() {
    // Little memory: the instruments of one piece may not fit, and yet the music must start and change.
    Rng r(9);
    size_t most = 0;
    int late = 0;
    for (int i = 0; i < 40; i++) {
        Engine e(reader(), 48000, 100 + (uint64_t)i, 3, 20u << 20);
        e.slack = [] { return 1.0; };
        Settings s;
        for (int k = 0; k < 5; k++) s.styles.push_back({r.i((int)styles().size()), 0.2f});
        e.set(s);
        e.prepare();
        auto t0 = std::chrono::steady_clock::now();
        while (!e.prepared() && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(8)) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        CHECK(e.prepared(), "směs %d se nenačetla", i);
        std::vector<float> x(4800 * 2);
        for (int f = 0; f < 60; f++) e.render(x.data(), 4800);
        e.skip();
        for (int f = 0; f < 200 && e.busy(); f++) { e.render(x.data(), 4800); std::this_thread::sleep_for(std::chrono::milliseconds(4)); }
        CHECK(!e.busy(), "směs %d nepřešla na další skladbu", i);
        Mark a, b;
        e.at(e.position(), &a, nullptr);
        for (int f = 0; f < 60; f++) e.render(x.data(), 4800);
        e.at(e.position(), &b, nullptr);
        if (b.info.piece == 0) late++;
        most = std::max(most, e.store.bytes());
    }
    CHECK(late == 0, "další skladba nepřišla %d×", late);
    printf("  s malou pamětí nejvýš %.0f MB zvuků\n", (double)most / 1e6);
}

int main(int argc, char** argv) {
    gBank = argc > 1 ? argv[1] : "app/src/main/assets/bank";
    std::string only = argc > 2 ? argv[2] : "";
    std::pair<const char*, void (*)()> all[] = {{"data", data}, {"repeatable", repeatable}, {"theory", theory}, {"variety", variety}, {"blends", blends}, {"duets", duets}, {"lineups", testLineUps}, {"settings", anySettings}, {"sound", sound}, {"mixer", testMixer}, {"charts", testCharts}, {"morphs", morphs}, {"again", again}, {"atomicSkip", testSwitches}, {"live", live}, {"little", little}, {"scenes", testScenes}, {"vocals", testVocals}};
    bool ran = false;
    for (auto& [name, f] : all) {
        if (!only.empty() && only != name) continue;
        auto t0 = std::chrono::steady_clock::now();
        int before = gFails;
        ran = true;
        f();
        printf("%s %-11s %.1f s\n", gFails == before ? "OK   " : "CHYBA", name, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
        fflush(stdout);
    }
    if (!only.empty() && !ran) { printf("Test %s neznám.\n", only.c_str()); return 1; }
    printf(gFails ? "%d chyb\n" : "Všechny testy prošly.\n", gFails);
    return gFails ? 1 : 0;
}
