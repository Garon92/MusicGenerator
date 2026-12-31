// Written arrangements for the genres that used to share one generic band.
// Every score names its players and tempo in a setup, then plays bar by bar:
// who carries the groove, who answers, where the floor drops out.
#include "stage.h"

namespace mg {
using namespace production;

namespace {
using Choices = std::initializer_list<std::pair<const char*, float>>;

// ---- setup: the band, its charts, the desk

void cast(Style& s, std::initializer_list<std::pair<Role, Choices>> band) {
    for (Role r : {RBass, RComp, RComp2, RPad, RArp, RLead, RStab}) s.part[r].patches.clear();
    for (auto& [role, list] : band) palette(s, role, list);
}
void reply(Style& s, Choices items) {
    s.reply.clear();
    for (auto [id, weight] : items) s.reply.push_back({patchIndex(id), weight});
}
void tempo(Style& s, float lo, float mid, float hi) { s.bpmLo = lo; s.bpm = mid; s.bpmHi = hi; }
void feel(Style& s, float s8, float s16, float hum, float lay = 0) { s.s8 = s8; s.s16 = s16; s.hum = hum; s.lay = lay; }
void mix(Style& s, float rev, float dec, float dly, float side, float bright, float wide, float glue, float drive) {
    s.mix[MRev] = rev; s.mix[MDec] = dec; s.mix[MDly] = dly; s.mix[MSide] = side;
    s.mix[MBright] = bright; s.mix[MWide] = wide; s.mix[MGlue] = glue; s.mix[MDrive] = drive;
    s.mix[MKick] = s.mix[MBass] = 1;
}
SongForm outline(std::string_view text) {
    SongForm f;
    for (size_t i = 0; i < text.size();) {
        if (text[i] == ' ') { ++i; continue; }
        const char letter = text[i++];
        int n = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') n = n * 10 + text[i++] - '0';
        f.push_back({letter, n});
    }
    return f;
}
void plan(Style& s, std::initializer_list<const char*> forms) {
    s.alternatives.clear();
    for (auto f : forms) s.alternatives.push_back(outline(f));
    s.form = s.alternatives.front();
    s.alternatives.erase(s.alternatives.begin());
}
// "minor i bVII bVI bVII": the mode, an optional section letter with a colon, then a chord for each bar
// (two chords in a bar are joined by a comma).
void charts(Style& s, std::initializer_list<const char*> list) {
    s.progs.clear();
    for (std::string_view text : list) {
        Progression p;
        bool first = true;
        while (!text.empty()) {
            size_t e = std::min(text.find(' '), text.size());
            std::string_view w = text.substr(0, e);
            text = e == text.size() ? "" : text.substr(e + 1);
            if (w.empty()) continue;
            if (first) { p.mode = (Mode)std::max(0, modeFromName(w)); first = false; continue; }
            if (w.size() == 2 && w[1] == ':') { p.section = w[0]; continue; }
            std::vector<Chord> bar;
            while (!w.empty()) {
                size_t c = std::min(w.find(','), w.size());
                bar.push_back(parseRoman(w.substr(0, c)));
                w = c == w.size() ? "" : w.substr(c + 1);
            }
            p.bars.push_back(std::move(bar));
        }
        s.progs.push_back(std::move(p));
    }
}
void drumkit(Style& s, std::initializer_list<std::pair<const char*, float>> kits, bool plays = true) {
    s.kits.clear();
    for (auto [id, w] : kits) s.kits.push_back({id, w});
    if (!plays) { s.grooves.clear(); return; }
    if (s.grooves.empty()) s.grooves.push_back({1, {{36, false, genrePattern("x...............")}, {38, false, genrePattern("....x...........")}, {42, false, genrePattern("..x.............")}}});
}

// Who comes forward, in dB against the usual place of the part.
void seats(Style& s, std::initializer_list<std::pair<int, float>> list) { for (auto [ch, db] : list) s.seat[ch] = db; }

// A sampler or a sequencer plays every bar exactly like the one before.
void loop(Style& s) { s.lively = 0; }

// The last two bars of a piece that ends: one stroke that rings.
bool closing(Stage& s, Voicing shape = Voicing::Open, int crash = Crash) {
    if (s.l != 'e' || s.bar < s.bars - 2) return false;
    if (s.last) return true;
    const Chord h = s.chord(0);
    for (int ch : {CComp, CComp2, CPad, CStab}) if (s.on(ch)) {
        const auto& p = s.patch(ch);
        for (int n : s.voices(ch, h, shape, 4, std::max(p.lo, 48), std::min(p.hi, 78)))
            s.put(ch, 0, ch == CStab ? 1.5f : s.beats * 1.8f, (float)n, 0.72f, ch == CComp ? 6.f * (n % 4) : 0.f);
    }
    if (s.on(CBass)) s.put(CBass, 0, s.beats * 1.7f, (float)registerAt(h.root, std::max(28, s.patch(CBass).lo)), 0.85f);
    if (s.on(CLead)) s.put(CLead, 0, s.beats * 1.6f, (float)nearestInMask(72, 1u << mod(h.root, 12)), 0.7f);
    if (s.on(CKick)) s.hit(Kick, 0, 0.9f);
    if (s.on(CKick) && crash) s.hit(crash, 0, 0.7f);
    return true;
}
// A run of sixteenths into the next section, spread over the kit. No two drummers' fills are alike, nor two of one drummer.
void tumble(Stage& s, float from, std::initializer_list<int> drums, float v = 0.72f) {
    static constexpr std::string_view beat[] = {"xxxx", "xxxx", "x.xx", "xx.x", ".xxx", "x.x."}, two[] = {"xxxxxxxx", "x.xxx.xx", "x..x..xx", "xx.xx.xx", ".xxx.xxx", "x.x.xxxx", "xxx.xxxx"};
    const int n = (int)std::lround((s.beats - from) * 4);
    Rng r(combine(combine(s.seed, 5000), (uint64_t)s.passed));
    const std::string_view shape = n > 4 ? two[r.i((int)std::size(two))] : beat[r.i((int)std::size(beat))];
    for (int i = 0; i < n; ++i) {
        if (shape[(size_t)i % shape.size()] == '.') continue;
        const int k = drums.begin()[(size_t)(i * (int)drums.size() / std::max(1, n))];
        s.hit(k, from + 0.25f * (float)i, v * (0.74f + 0.32f * (float)i / (float)n) * (i % 4 == 0 ? 1.08f : 1.f));
    }
}
void clear(Stage& s, int lane, float from) {
    const float t = s.time(from);
    std::erase_if(s.o.notes, [&](const NoteOut& n) { return n.ch / 2 == lane && n.beat >= t - 0.02f; });
}

#include "scenes_africa.inc"
#include "scenes_latin.inc"
#include "scenes_east.inc"
#include "scenes_club.inc"
#include "scenes_room.inc"
#include "scenes_loud.inc"
#include "scenes_roots.inc"
#include "scenes_street.inc"
#include "scenes_charts.inc"
#include "scenes_hall.inc"

struct Score { const char* id; void (*setup)(Style&); void (*play)(Stage&); };
constexpr Score scores[] = {
    SCENES_AFRICA SCENES_LATIN SCENES_EAST SCENES_CLUB SCENES_ROOM SCENES_LOUD SCENES_ROOTS SCENES_STREET SCENES_CHARTS SCENES_HALL
};
// One mixing desk per genre: a fader for each channel, the low end and the top of the drums, the top of the band and
// of the tune, then the tone of the whole (low, presence, air), the width of the backing, the lowest octave and the very
// top of the whole, and changes to the room, the echo, the bus compression and the drive. Last the bass: its low end, how
// long its notes ring, how softly they begin and what is left above the fundamental. Then how evenly the lows, the middle
// and the top are filled.
// At the end the shared room, the age of the recording and the distance to full loudness, and the depth: how many semitones
// the kick is tuned up or down, and how loud a soft octave is under a bass that plays high.
// Fitted to released recordings, in dB except for the width, the changes, the ringing, the density, the finish and the depth.
struct Desk { const char* id; float fader[ChanCount], shelf[4], tone[6], room[4], bass[4], press[3], finish[3], depth[2]; };
constexpr Desk desks[] = {
#include "scenes_desk.inc"
};
// The last stage, where a song becomes a record: how much louder than the common level it leaves, how wide the middle and
// the top of it are and how much of a room there is around the top. All fitted to released recordings. Loud genres stay
// two or three decibels under them on purpose, so that the limiter never has to do what an ear would notice.
struct Record { const char* id; float loud, middle, top, ring; };
constexpr Record records[] = {
#include "scenes_record.inc"
};
// A voice has a strip of its own: its level, the lows, the top, and how loud an s may be next to the vowels. Fitted to the
// voices of released recordings of the genre.
struct Strip { const char* id; float level, low, high, silk; };
constexpr Strip voiceStrips[] = {
#include "scenes_voice.inc"
};
// How each genre treats a kick, a snare and the hats: the average stroke on released recordings against ours.
constexpr Strokes strokeBook[] = {
#include "scenes_strokes.inc"
};
struct Visitors { const char *id, *names; };
void each(std::string_view text, char mark, auto&& f) {
    while (!text.empty()) {
        const size_t end = std::min(text.find(mark), text.size());
        f(text.substr(0, end));
        text.remove_prefix(std::min(end + 1, text.size()));
    }
}
// Every player and every kit on every seat was recorded alone. The table says how far each is from the usual loudness there.
constexpr Visitors seatLevels[] = {
#include "scenes_levels.inc"
};
void settle(Style& s, std::string_view rows) {
    static constexpr std::pair<std::string_view, int> seats[] = {{"kick", CKick}, {"snare", CSnare}, {"hats", CHats}, {"cym", CCym}, {"bass", CBass},
        {"comp", CComp}, {"comp2", CComp2}, {"pad", CPad}, {"arp", CArp}, {"lead", CLead}, {"stab", CStab}};
    each(rows, ' ', [&](std::string_view group) {
        const size_t mark = group.find(':');
        for (auto& [name, chan] : seats) if (name == group.substr(0, mark)) each(group.substr(mark + 1), ',', [&](std::string_view entry) {
            const size_t sign = entry.find_first_of("+-");
            const float db = std::strtof(std::string(entry.substr(sign)).c_str(), nullptr);
            s.levels.push_back({chan, std::string(entry.substr(0, sign)), db});
            if (chan == CLead) s.levels.push_back({CCounter, std::string(entry.substr(0, sign)), db});
        });
    });
}
// Who did the genre good and who led away from it, in thousands of songs compared with released recordings.
constexpr Visitors verdicts[] = {
#include "scenes_worth.inc"
};
void judge(Style& s, std::string_view rows) {
    each(rows, ' ', [&](std::string_view entry) {
        const size_t mark = entry.find('*');
        s.worth.push_back({std::string(entry.substr(0, mark)), std::strtof(std::string(entry.substr(mark + 1)).c_str(), nullptr)});
    });
}
// Who else can sit in with each genre for a piece: every one was auditioned alone, those that led away from it went home.
constexpr Visitors visitors[] = {
#include "scenes_guests.inc"
};
void invite(Style& s, std::string_view names) {
    static constexpr std::pair<std::string_view, Role> seats[] = {{"bass", RBass}, {"comp", RComp}, {"comp2", RComp2}, {"pad", RPad}, {"arp", RArp}, {"lead", RLead}, {"stab", RStab}};
    each(names, ' ', [&](std::string_view group) {
        const size_t mark = group.find('=');
        const std::string_view seat = group.substr(0, mark), list = group.substr(mark + 1);
        // Together they come for about two pieces in five, however many there are.
        const float count = 1 + (float)std::count(list.begin(), list.end(), ','), part = .75f / std::max(2.f, count);
        float regulars = 0;
        if (seat == "kit") {
            for (auto& k : s.kits) regulars += k.w;
            each(list, ',', [&](std::string_view id) { s.spareKits.push_back({std::string(id), part * regulars}); });
        } else if (seat == "all") each(list, ',', [&](std::string_view pair) {
            const size_t to = pair.find('>');
            s.swaps.push_back({patchIndex(pair.substr(0, to)), patchIndex(pair.substr(to + 1)), .75f / count});
        });
        else for (auto& [name, role] : seats) if (name == seat) {
            for (auto& x : s.part[role].patches) regulars += x.w;
            each(list, ',', [&](std::string_view id) { s.guests[role].push_back({patchIndex(id), part * regulars}); });
        }
    });
}
} // namespace

std::string_view kitName(std::string_view bank) { return bank.starts_with("syn:") ? bank.substr(4, bank.rfind(':') - 4) : bank; }
int strokesFor(std::string_view style, std::string_view bank) {
    bank = kitName(bank);
    for (size_t i = 0; i < std::size(strokeBook); ++i)
        if (style == strokeBook[i].style && bank == strokeBook[i].kit) return (int)i;
    return -1;
}
const Strokes& strokesAt(int index) { return strokeBook[(size_t)index]; }

void sceneBook(std::vector<Style>& book) {
    static_assert(ChanCount == std::extent_v<decltype(Style::fader)>);
    for (auto& score : scores) {
        const int i = styleIndex(score.id);
        if (i < 0) continue;
        Style& s = book[(size_t)i];
        s.scene = true;
        s.vinyl = s.air = 0;
        s.fill = Fill::None;
        s.crash = s.rise = 0;
        s.timp = 0;
        s.traits[Harmony] = .32f;           // the charts are already spelled out
        s.lively = .38f;
        score.setup(s);
        // The shared arranger still sketches every bar before the score
        // replaces it, and lends a guest's part to a mix. Give each player
        // a plain rhythm to sketch with.
        for (Role r : {RBass, RComp, RComp2, RPad, RArp, RLead, RStab})
            if (!s.part[r].patches.empty() && s.part[r].pats.empty()) s.part[r].pats.push_back(genrePattern("x.......x......."));
    }
    for (const char* id : {"newwave", "pop", "rock", "indiepop", "gospel", "motown", "norteno", "mandopop"})
        for (auto& k : book[(size_t)styleIndex(id)].kits) if (k.id == "kit_rock") k.id = "kit_studio";
    for (auto& v : visitors) if (const int i = styleIndex(v.id); i >= 0) invite(book[(size_t)i], v.names);
    for (auto& v : verdicts) if (const int i = styleIndex(v.id); i >= 0) judge(book[(size_t)i], v.names);
    for (auto& v : seatLevels) if (const int i = styleIndex(v.id); i >= 0) settle(book[(size_t)i], v.names);
    for (auto& d : desks) {
        const int i = styleIndex(d.id);
        if (i < 0) continue;
        Style& s = book[(size_t)i];
        for (int ch = 0; ch < ChanCount; ++ch) {
            const bool drums = ch <= CPerc || (ch >= CRiser && ch != CVoice), tune = ch == CLead || ch == CCounter || ch == CVoice;
            s.fader[ch] = d.fader[ch];
            s.weight[ch] = drums ? d.shelf[0] : ch == CBass ? d.bass[0] : 0;
            s.shine[ch] = drums ? d.shelf[1] : ch == CBass ? d.bass[3] : d.shelf[tune ? 3 : 2];
        }
        std::copy(std::begin(d.tone), std::end(d.tone), s.tone);
        s.hold = d.bass[1], s.soft = d.bass[2];
        s.drop = d.depth[0], s.under = d.depth[1];
        std::copy(std::begin(d.press), std::end(d.press), s.press);
        s.around = d.finish[0], s.old = std::max(s.old, d.finish[1]), s.level = d.finish[2];
        const MixPar room[] = {MRev, MDly, MGlue, MDrive};
        for (int k = 0; k < 4; ++k) s.mix[room[k]] = std::max(0.f, s.mix[room[k]] + d.room[k]);
    }
    for (auto& r : records) if (const int i = styleIndex(r.id); i >= 0) {
        Style& s = book[(size_t)i];
        s.loud = r.loud, s.sides[0] = r.middle, s.sides[1] = r.top, s.ring = r.ring;
    }
    for (auto& v : voiceStrips) if (const int i = styleIndex(v.id); i >= 0) {
        Style& s = book[(size_t)i];
        s.seat[CVoice] = v.level, s.weight[CVoice] = v.low, s.shine[CVoice] = v.high, s.silk = v.silk;
    }
}

namespace {
// What two hands and one breath cannot do: a closed hat under an open one, and a melody that is still
// sounding when its next bar begins because the swing pushed its last note back.
void tidy(BarOut& o) {
    auto hat = [](const NoteOut& n) { return n.ch / 2 == CHats && ((int)n.key == Hat || (int)n.key == Open || (int)n.key == Pedal); };
    auto rank = [](const NoteOut& n) { return ((int)n.key == Open ? 2.f : (int)n.key == Hat ? 1.f : 0.f) + 0.5f * n.vel; };
    std::vector<NoteOut> kept;
    kept.reserve(o.notes.size());
    for (auto& n : o.notes) {
        auto other = !hat(n) ? kept.end() : std::find_if(kept.begin(), kept.end(), [&](const NoteOut& x) { return hat(x) && std::fabs(x.beat - n.beat) < 0.02f; });
        if (other == kept.end()) kept.push_back(n);
        else if (rank(n) > rank(*other)) *other = n;
    }
    o.notes = std::move(kept);
    for (auto& n : o.notes) {
        const float over = n.beat + n.dur - o.beats;
        if ((n.ch / 2 == CLead || n.ch / 2 == CCounter) && over > 0 && over < 0.34f && n.dur > over + 0.1f) n.dur -= over;
    }
}
}
bool Composer::scene(BarOut& o, int owner) {
    static const auto players = [] {
        std::vector<const Score*> list(styles().size(), nullptr);
        for (auto& score : scores) if (int i = styleIndex(score.id); i >= 0) list[(size_t)i] = &score;
        return list;
    }();
    const Score* score = players[(size_t)owner];
    if (!score) return false;
    std::erase_if(o.notes, [](const NoteOut& n) { return n.ch / 2 <= CStab || n.ch / 2 == CTimp; });
    Stage stage(*this, o, book()[(size_t)owner], spec.blend || spec.pinned() ? lentSection(owner, score->play) : 0);
    score->play(stage);
    tidy(o);
    return true;
}
// The microphones by the drums carry their bodies, the pair above adds only the air. Uncut, a crash that is
// struck on every beat hums like a gong under the whole song, and a shaker brings the rumble of its room.
void Composer::cutLows(BarOut& o) const {
    for (auto& n : o.notes) {
        const int ch = n.ch / 2, key = (int)n.key;
        if (ch == CPerc && slots[ch].bank == "perc") {
            n.thin = key == Shaker || key == Cabasa || key == Tamb || key == Jingle || key == Triangle ? 1900.f : key == Clap ? 500.f :
                     key == Guiro || key == Scrape ? 1100.f : key == Cowbell || key == Clave || key == WoodH || key == WoodL || key == AgogoH || key == AgogoL ? 420.f : 0.f;
        } else if ((ch == CHats || ch == CCym) && slots[ch].bank.starts_with("kit_")) {
            const int who = producerOf(ch);
            const float hz = who < 0 ? 420.f : book()[(size_t)who].overheads;
            const bool stick = key == Ride || key == Bell;
            if (stick || key == Crash || key == Splash || key == Hat || key == Pedal || key == Open) n.thin = hz * (stick ? .7f : 1.f);
        }
    }
}
// Between two notes a bass player keeps the string ringing. A stop of the whole band stays a stop.
void Composer::holdBass(BarOut& o) const {
    const int who = producerOf(CBass);
    if (who < 0) return;
    const Style& s = book()[(size_t)who];
    for (auto& n : o.notes) {
        if (n.ch / 2 != CBass || n.mute > .3f) continue;
        n.rise = s.soft;
        if (s.hold <= 0) continue;
        float next = beats, after = beats;
        for (auto& x : o.notes) {
            if (x.beat <= n.beat + .04f) continue;
            if (x.ch == n.ch) next = std::min(next, x.beat);
            if (x.ch / 2 <= CStab && x.beat >= n.beat + n.dur - .04f) after = std::min(after, x.beat);
        }
        if (after >= beats && next >= beats && n.beat + n.dur < beats - 1.f) continue;
        const float room = std::min(next - n.beat - .03f, n.dur + 1.5f);
        if (room > n.dur) n.dur += s.hold * (room - n.dur);
    }
}
// A guest lends one or two parts and follows the form of its host. Its own refrain may leave out exactly those, so
// take the first section of its score where they do play. Quiet sections stay quiet.
char Composer::lentSection(int owner, void (*play)(Stage&)) {
    const Style& style = book()[(size_t)owner];
    const char letter = Stage::known(style, form[sec].letter);
    if (!std::strchr("abds", form[sec].letter)) return letter;
    Lent& place = lent[owner];
    if (place.piece == pieceNo && place.sec == sec) return place.letter;
    place = {pieceNo, sec, letter};
    const int now = bar, bars = std::min(8, form[sec].bars);
    std::vector<int> voicing[ChanCount];
    std::copy(std::begin(lastVoicing), std::end(lastVoicing), voicing);
    std::string order{letter};
    for (char x : {'b', 'd', 'a', 's', 'c', 'k'}) if (x != letter && Stage::has(style, x)) order += x;
    for (char x : order) {
        int heard = 0;
        for (bar = 0; bar < bars; ++bar) {
            BarOut probe;
            Stage stage(*this, probe, style, x);
            play(stage);
            heard += std::any_of(probe.notes.begin(), probe.notes.end(), [&](const NoteOut& n) { return producerOf(n.ch / 2) == owner; });
        }
        if (heard * 3 >= bars) { place.letter = x; break; }
    }
    bar = now;
    std::copy(std::begin(voicing), std::end(voicing), lastVoicing);
    return place.letter;
}
} // namespace mg
