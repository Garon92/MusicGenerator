// Who raps or sings in a piece, which words come when, and how the band makes room for them. A performance is never the
// tune played by another instrument: while somebody speaks, the tune is silent and answers only in the gaps.
//
// Words were written in blocks of four lines that rhyme in pairs, so half a block stands on its own, too. The band has a
// performer of its own when its genre has one, and the guest brings another: he takes the word with his own band on the
// stage (storyboard.cpp) and may stay for a few lines when the leader's band is back.
#include <cstring>
#include "manners.h"
#include "singers.h"
#include "stage.h"

namespace mg {

namespace {
constexpr float kFar = .165f, kFurther = .25f;                 // how far words may be bent in tempo, in octaves: 12 and 19 %
// Everybody has a genre of his own, the first one, and others that he knows less and less.
int distance(const Singer& who, std::string_view genre) {
    const std::string_view list = who.genres;
    const size_t at = (" " + std::string(list) + " ").find(" " + std::string(genre) + " ");
    return at == std::string::npos ? 9 : (int)std::count(list.begin(), list.begin() + (long)at, ' ');
}
}  // namespace

// The pieces of one listening are counted in their seeds. Whoever performs goes through his verses like through a pack of
// cards: the next piece goes on where this one ends, and nothing comes back before everything has been heard.
// A hand is about as much as one piece needs.
std::vector<int> Composer::deal(const std::vector<int>& all, uint64_t pack, int hand) const {
    const int count = (int)all.size(), at = (int)(pieceSeed & kDeals) * hand;
    if (count < 2) return all;
    std::vector<int> out;
    for (int round = at / count, from = at % count; (int)out.size() < count; ++round, from = 0) {
        auto cards = all;
        Rng r(combine(pack, (uint64_t)round));
        for (size_t i = cards.size(); i > 1; --i) std::swap(cards[i - 1], cards[(size_t)r.i((int)i)]);
        for (int i = from; i < count; ++i) if (std::find(out.begin(), out.end(), cards[(size_t)i]) == out.end()) out.push_back(cards[(size_t)i]);
    }
    return out;
}

// A song brings its key, its chords and its tempo with it, and the band plays along as long as its genre knows that tempo.
bool Composer::singsWith(const Singer& who, int genre) const {
    if (genre < 0 || !who.sings() || have.key >= 0 || have.mode >= 0) return false;
    const Style& band = book()[(size_t)genre];
    if (!who.performs(band.id, generation)) return false;
    return have.bpm > 0 ? std::fabs(std::log2(have.bpm / who.bpm)) < kFar : who.bpm > band.bpmLo * .96f && who.bpm < band.bpmHi * 1.04f;
}
// Somebody who suits the genre and the tempo. A visitor may count the band's beat in halves or doubles.
Composer::Vocal Composer::audition(int genre, bool visitor) const {
    Vocal v;
    v.genre = genre;
    if (genre < 0) return v;
    const Style& band = book()[(size_t)genre];
    const std::string_view name = band.id;
    const float most = visitor ? kFurther : have.bpm > 0 ? .2f : kFar;
    const auto& all = singers();
    struct Fit { int singer; float stride, weight; };
    std::vector<Fit> fit;
    float sum = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        if (!all[i].performs(name, generation) || (all[i].sings() && (visitor || !singsWith(all[i], genre)))) continue;
        for (const float stride : {1.f, 2.f, .5f}) {
            const float right = all[i].bpm / stride, off = std::log2(spec.bpm / right);
            if ((std::fabs(off) > most && !all[i].sings()) || (stride != 1 && !visitor)) continue;
            // A band of his own plays as fast as he speaks. Only a tempo that the genre does not know counts against him.
            const float strange = visitor || have.bpm > 0 ? off : std::log2(clampf(right, band.bpmLo, band.bpmHi) / right);
            fit.push_back({(int)i, stride, (.12f + std::exp(-strange * strange / .0072f)) * (stride == 1 ? 1.f : .6f) * std::pow(visitor ? .3f : .7f, (float)distance(all[i], name))});
            sum += fit.back().weight;
        }
    }
    if (fit.empty()) return v;
    // Steps of the golden section round the list: everybody comes as often as he deserves, hardly ever twice in a row.
    const double place = (double)(pieceSeed & kDeals) * .6180339887 + (visitor ? .37 : .13);
    // Once everybody has sung his song the band plays one on its own, so that no song comes back too soon. A listener who
    // has just chosen the genre hears a singer.
    const auto songs = std::count_if(fit.begin(), fit.end(), [&](auto& f) { return all[(size_t)f.singer].sings(); });
    const float alone = songs && songs == (long)fit.size() && !(pieceSeed & kAsked) ? sum / (float)songs : 0;
    float x = (float)(place - std::floor(place)) * (sum + alone);
    if (alone > 0 && x >= sum) return v;
    size_t who = 0;
    while (who + 1 < fit.size() && x >= fit[who].weight) x -= fit[who++].weight;
    v.singer = fit[who].singer, v.stride = fit[who].stride;
    if (all[(size_t)v.singer].sings()) {
        Lottery step(combine(pieceSeed, hashStr("pitch")));
        for (int k = -2; k <= 2; ++k) step.add((uint64_t)(k + 2), k == 0 ? 1.f : std::abs(k) == 1 ? .8f : .45f);
        v.shift = (float)(step.winner - 2);
        v.version = (int)(pieceSeed & kDeals) / ((int)songs + 1);
    }
    return v;
}
// The performers come before the form: the tempo of a piece has to suit the words, a recording bends only so far.
void Composer::castSingers(float tempo) {
    vocal[0] = vocal[1] = {}, turns.clear(), echoes.clear(), chart.clear(), speaking = false, met = 1;
    if (generation < VoiceGeneration || clock.on || metre != 4 || spec.blend || spec.pinned()) return;
    vocal[0] = audition(cast.leader >= 0 ? cast.leader : spec.lead, false);
    if (vocal[0].singer < 0) met = meets(spec.bpm) / spec.bpm;
    spec.bpm = tempo > 0 ? tempo : paced(spec.bpm);
    vocal[1] = audition(cast.guest, true);
}
// A rapper who visits a band cannot follow it everywhere. The band meets him at a tempo its own genre knows.
float Composer::meets(float tempo) const {
    if (cast.guest < 0 || have.bpm > 0) return tempo;
    const Style& band = book()[(size_t)cast.leader];
    const std::string_view name = book()[(size_t)cast.guest].id;
    float best = tempo, least = 1e9f;
    for (auto& s : singers()) {
        if (!s.performs(name, generation) || s.sings()) continue;
        for (const float stride : {1.f, 2.f, .5f}) {
            const float right = s.bpm / stride, t = clampf(tempo, right * std::exp2(-kFar), right * std::exp2(kFar));
            if (t < band.bpmLo * .98f || t > band.bpmHi * 1.02f) continue;
            const float cost = std::fabs(std::log2(t / tempo)) + (stride == 1 ? 0.f : .04f) + .2f * (float)distance(s, name);
            if (cost < least) least = cost, best = t;
        }
    }
    return best;
}
float Composer::paced(float tempo) const {
    if (have.bpm > 0) return tempo;
    if (vocal[0].singer < 0) return tempo * met;
    const float right = singers()[(size_t)vocal[0].singer].bpm;
    return clampf(tempo, right * .965f, right * 1.045f);
}

const Block& Composer::blockOf(const Turn& t) const { return singers()[(size_t)vocal[t.who].singer].blocks[(size_t)t.block]; }
Composer::Span Composer::spanOf(const Turn& t) const {
    const Block& b = blockOf(t);
    return {t.half == 2 ? 2.f * (float)b.bars : 0.f, t.half == 2 ? b.mid : b.in, t.half == 1 ? b.mid : b.out};
}
int Composer::lengthOf(int who, const Block& b, bool half) const { return std::max(1, (int)std::lround((float)b.bars / vocal[who].stride / (half ? 2.f : 1.f))); }

void Composer::planWords() {
    // What somebody has begun to say is said to the end, as long as it is his bar.
    std::erase_if(turns, [&](const Turn& t) { return t.bar >= pieceBar || vocal[t.who].singer < 0; });
    chart.clear(), echoes.clear();
    if (vocal[0].singer < 0 && vocal[1].singer < 0) return;
    const auto stands = [&](int k) { return k < (int)visit.board.size() ? visit.board[(size_t)k] : 'l'; };
    const auto whose = [&](int k) { return stands(k) == 'g' ? 1 : vocal[0].singer >= 0 ? 0 : 1; };
    int from = pieceBar;
    if (!turns.empty()) {
        Turn& t = turns.back();
        const int end = t.bar + t.bars;
        for (int k = pieceBar; k < end; ++k) if (whose(k) != t.who) { t.bars = k - t.bar; break; }
        from = std::max(from, t.bar + t.bars);
    }
    const auto [talk, blend, relay] = leaning();
    Rng r(combine(combine(pieceSeed, hashStr("words")), (uint64_t)pieceBar));

    // Everybody brings his verses in an order of his own. What was said goes to the back.
    std::vector<int> verses[2];
    int hook[2] = {-1, -1}, said[2] = {0, 0};
    for (int who = 0; who < 2; ++who) {
        if (vocal[who].singer < 0) continue;
        const Singer& s = singers()[(size_t)vocal[who].singer];
        std::vector<int> hooks;
        for (size_t i = 0; i < s.blocks.size(); ++i) (s.blocks[i].use == 'h' ? hooks : verses[who]).push_back((int)i);
        if (!s.sings() && !verses[who].empty()) verses[who] = deal(verses[who], hashStr(s.id), std::clamp(32 / s.blocks[(size_t)verses[who][0]].bars, 3, 8));      // a song is sung in its own order
        if (!hooks.empty()) hook[who] = deal(hooks, hashStr(s.bank), 1).front();
        if (s.sings() && !verses[who].empty()) std::rotate(verses[who].begin(), verses[who].begin() + vocal[who].version % (long)verses[who].size(), verses[who].end());
        for (auto& t : turns) if (t.who == who)
            if (const auto at = std::find(verses[who].begin(), verses[who].end(), t.block); at != verses[who].end()) verses[who].erase(at), verses[who].push_back(t.block), ++said[who];
    }
    auto add = [&](int who, int bar, int block, int half, float crowd = 0) {
        const Block& b = singers()[(size_t)vocal[who].singer].blocks[(size_t)block];
        turns.push_back({bar, lengthOf(who, b, half), who, block, half, crowd});
        return turns.back().bars;
    };
    // The next words, whole or half of them. The end of the ones before and their pickup must not be on top of each other,
    // and nobody starts a piece in mid-word.
    auto verse = [&](int who, int bar, int room) {
        auto& list = verses[who];
        if (list.empty() || said[who] >= 2 * (int)list.size()) return 0;
        constexpr int kRest = 16;                              // bars before the same words may come back
        const Turn* last = turns.empty() || turns.back().bar + turns.back().bars != bar ? nullptr : &turns.back();
        size_t best = list.size();
        float least = 1e9f;
        for (size_t i = 0; i < std::min<size_t>(list.size(), 6); ++i) {
            const Block& b = singers()[(size_t)vocal[who].singer].blocks[(size_t)list[i]];
            int uses = 0;
            bool fresh = true;
            for (auto& t : turns) if (t.who == who && t.block == list[i]) ++uses, fresh &= bar - t.bar - t.bars >= kRest;
            if (!fresh) continue;
            const bool whole = lengthOf(who, b, false) <= room;
            if (!whole && (b.mid <= 0 || lengthOf(who, b, true) > room)) continue;
            const Span before = last ? spanOf(*last) : Span{};
            const float end = last ? (before.out - before.begin) / vocal[last->who].stride - (float)last->bars * beats : bar ? -4.f : 0.f;
            const float cost = 3 * std::max(0.f, end - b.in / vocal[who].stride - .12f) + .05f * (float)i + 2 * (float)uses;
            if (cost < least) least = cost, best = i;
        }
        if (best == list.size()) return 0;
        const int block = list[best];
        list.erase(list.begin() + (long)best), list.push_back(block);
        ++said[who];
        return add(who, bar, block, lengthOf(who, singers()[(size_t)vocal[who].singer].blocks[(size_t)block], false) <= room ? 0 : 1);
    };
    auto fill = [&](int who, int bar, int room) { while (room > 0) { const int n = verse(who, bar, room); if (!n) break; bar += n, room -= n; } };
    // A hook belongs to its place in the chorus. Who comes back in the middle of it goes on in the middle.
    auto chorus = [&](int who, int start, int bar, int room, bool all) {
        if (hook[who] < 0) return fill(who, bar, room);
        const Block& b = singers()[(size_t)vocal[who].singer].blocks[(size_t)hook[who]];
        const int whole = lengthOf(who, b, false), half = lengthOf(who, b, true);
        const bool splits = b.mid > 0 && half * 2 == whole;
        while (room > 0) {
            const int at = bar - start, time = at / whole, phase = at % whole;
            int n = 1;
            if (all || time * whole % 16 < 8) {
                const float crowd = time % 2 ? .42f : .26f;
                if (!phase && room >= whole) n = add(who, bar, hook[who], 0, crowd);
                else if (splits && !phase && room >= half) n = add(who, bar, hook[who], 1, crowd);
                else if (splits && phase == half && room >= half) n = add(who, bar, hook[who], 2, crowd);
            }
            bar += n, room -= n;
        }
    };

    int first = 0;
    for (auto& s : form) {
        const bool peak = s.letter == 'b' || s.letter == 'd', last = s.peak >= .99f;
        for (int at = std::max(0, from - first); at < s.bars;) {
            const int bar = first + at, who = whose(bar);
            const char way = stands(bar);
            int n = 1;
            while (at + n < s.bars && whose(bar + n) == who && (who == 0 || stands(bar + n) == way)) ++n;
            at += n;
            if (vocal[who].singer < 0) continue;
            if (who == 0) {
                if (peak) chorus(0, first, bar, n, last);
                else if (s.letter == 'a') {
                    // A long verse of a later turn may leave its last four bars to the band.
                    const bool breathes = s.bars >= 16 && s.turn && at == s.bars && n > 4 && r.chance(.35f);
                    fill(0, bar, breathes ? n - 4 : n);
                }
                else if (s.letter == 'c') fill(0, bar, std::min(n, 8));
                else if (s.letter == 'k') { if (bar == first && r.chance(.45f)) verse(0, bar, n); }
                else if (s.letter == 'o') { if (bar == first && r.chance(.4f)) chorus(0, first, bar, std::min(n, 4), true); }
                else if (s.letter == 'i' && at == s.bars && hook[0] >= 0 && tuneful() && vocal[0].version / 2 % 2) {
                    // Every other time the song opens with its chorus over the few who play the introduction.
                    const Block& b = singers()[(size_t)vocal[0].singer].blocks[(size_t)hook[0]];
                    if (n >= b.bars) add(0, first + at - b.bars, hook[0], 0);
                    else if (b.mid > 0 && n * 2 >= b.bars) add(0, first + at - b.bars / 2, hook[0], 1);
                }
            } else if (way == 'g') {
                if (peak && s.turn) chorus(1, bar, bar, n, true); else fill(1, bar, n);
            } else if (way == 't') {                           // both bands: the last chorus, or the opening
                if (peak) chorus(1, bar, bar, last ? (n + 1) / 2 : n, true);
                else if (s.letter != 'e' && s.letter != 'o' && r.chance(.7f)) verse(1, bar, std::min(n, 4));
            } else if (!turns.empty() && turns.back().who == 1 && turns.back().bar + turns.back().bars == bar && !last) {
                // The leader's band is back and he stays for a few more lines.
                if (r.chance(.25f + .55f * blend)) verse(1, bar, std::min(n / 2, 4));
            }
        }
        first += s.bars;
    }
    compSong();
}
// The guest or the shares have changed in the middle of a piece, and the board with them.
void Composer::wordsAgain() {
    if (generation < VoiceGeneration || clock.on || metre != 4) return;
    const bool nobody = spec.blend || spec.pinned();
    const int genres[2] = {cast.leader >= 0 ? cast.leader : spec.lead, cast.guest};
    for (int who = 0; who < 2; ++who) {
        if (vocal[who].genre == genres[who] && !(nobody && vocal[who].singer >= 0)) continue;
        std::erase_if(turns, [&](const Turn& t) { return t.who == who; });
        vocal[who] = nobody ? Vocal{} : audition(genres[who], who == 1);
        vocal[who].genre = genres[who];
        // The piece has a key already. A tune that is too far from it has to wait for the next one.
        if (vocal[who].singer >= 0) if (const Singer& s = singers()[(size_t)vocal[who].singer]; s.sings()) {
            vocal[who].shift = (float)(mod(key - s.key + 6, 12) - 6);
            if (std::fabs(vocal[who].shift) > 2) vocal[who].singer = -1;
        }
    }
    planWords();
}

// ---- a tune that somebody sings. It was sung over certain chords, so the band plays those and nothing else.
const Singer* Composer::tuneful() const {
    if (generation < VoiceGeneration || clock.on || vocal[0].singer < 0) return nullptr;
    const Singer& s = singers()[(size_t)vocal[0].singer];
    return s.sings() ? &s : nullptr;
}
const Composer::BarChords& Composer::under(const Material& m, int b) const {
    const size_t at = (size_t)(pieceBar - bar + b);
    if (!chart.empty() && b >= 0 && b < form[sec].bars && at < chart.size() && !chart[at].empty()) return chart[at];
    return m.chords[(size_t)b % m.chords.size()];
}
void Composer::compSong() {
    chart.clear(), echoes.clear();
    // The band knows the chorus, too: it plays its tune before the first verse and where the singer leaves a chorus to it.
    if (const Singer* s = tuneful()) {
        const auto hook = std::find_if(s->blocks.begin(), s->blocks.end(), [](const Block& b) { return b.use == 'h' && *b.tune; });
        int first = 0;
        if (hook != s->blocks.end()) for (auto& part : form) {
            const int whole = hook->bars, begin = part.letter == 'i' ? first + part.bars % whole : first;
            if (std::strchr("ibd", part.letter)) for (int at = part.letter == 'i' && part.bars < whole ? first : begin; at + 4 <= first + part.bars; at += whole) {
                const int bars = std::min(whole, first + part.bars - at);
                bool free = true;
                for (int k = at; k < at + bars; ++k) free &= !turnIn(k);
                if (free) echoes.push_back({at, bars, 0, (int)(hook - s->blocks.begin()), 0, 0});
            }
            first += part.bars;
        }
    }
    for (auto* list : {&turns, &echoes}) for (auto& t : *list) {
        const Block& b = blockOf(t);
        if (!*b.chords) continue;
        if (chart.empty()) chart.resize((size_t)pieceBars);
        const int home = singers()[(size_t)vocal[t.who].singer].key + (int)vocal[t.who].shift, from = t.half == 2 ? b.bars / 2 : 0;
        for (int k = 0; k < t.bars && t.bar + k < pieceBars; ++k) chart[(size_t)(t.bar + k)] = chordsUnder(b, from + k, home);
    }
}
void Composer::playTune(BarOut& o) {
    const Turn* t = nullptr;
    for (auto& x : echoes) if (pieceBar >= x.bar && pieceBar < x.bar + x.bars) t = &x;
    if (!t || !slots[CLead].on || turnIn(pieceBar)) return;
    const Vocal& v = vocal[t->who];
    const Patch& p = patches()[(size_t)slots[CLead].patch];
    const auto line = tuneOf(blockOf(*t), pieceBar - t->bar, mod(singers()[(size_t)v.singer].key + (int)v.shift, 12));
    int lo = 127, hi = 0;
    for (int k = 0; k < t->bars; ++k) for (auto& n : tuneOf(blockOf(*t), k, mod(singers()[(size_t)v.singer].key + (int)v.shift, 12))) lo = std::min(lo, n.pitch), hi = std::max(hi, n.pitch);
    int up = 0;
    while ((lo + hi) / 2 + up < std::min((p.lo + p.hi) / 2, 74) - 6 && hi + up + 12 <= p.hi) up += 12;
    while (hi + up > p.hi && lo + up - 12 >= p.lo) up -= 12;
    std::erase_if(o.notes, [](const NoteOut& n) { return n.ch / 2 == CLead || n.ch / 2 == CCounter; });
    for (auto& n : line) note(o, CLead, n.beat, std::max(.2f, n.dur * .96f), (float)(n.pitch + up), .58f + .3f * n.strength);
}
// What the band plays before the singer comes in and between his verses is made of the same chords.
bool Composer::singHarmony(Material& m, char letter) {
    const Singer* s = tuneful();
    if (!s) return false;
    const char wanted = std::strchr("bse", letter) ? 'h' : 'v';
    const Block* model = nullptr;
    for (auto& b : s->blocks) if (*b.chords && (!model || (b.use == wanted && model->use != wanted))) model = &b;
    if (!model) return false;
    m.mode = s->minor ? Aeolian : Ionian, m.key = key;
    m.chords.clear();
    for (int k = 0; k < model->bars; ++k) m.chords.push_back(chordsUnder(*model, k, key));
    if (letter == 'c' || letter == 'p') std::rotate(m.chords.begin(), m.chords.begin() + (long)m.chords.size() / 2, m.chords.end());
    if (letter == 'e' || letter == 'o') {                      // everybody comes home together
        const int length = std::max(1, form.back().bars), round = (int)m.chords.size();
        m.chords.resize((size_t)length);
        for (int k = round; k < length; ++k) m.chords[(size_t)k] = m.chords[(size_t)(k % round)];
        if (length > 2) m.chords[(size_t)length - 3] = {{0.f, transpose(parseRoman("V"), key)}};
        for (int k = std::max(0, length - 2); k < length; ++k) m.chords[(size_t)k] = {{0.f, transpose(parseRoman(s->minor ? "i" : "I"), key)}};
    }
    return true;
}

// The turn that sounds in a bar of the piece, or none.
const Composer::Turn* Composer::turnIn(int at) const {
    for (auto& t : turns) if (at >= t.bar && at < t.bar + t.bars) return &t;
    return nullptr;
}
bool Composer::performs(int who) const {
    return sings && vocal[who].singer >= 0 && vocal[who].genre == (who ? cast.guest : cast.leader >= 0 ? cast.leader : spec.lead);
}
bool Composer::loaded(int who) const { return !ready || ready(singers()[(size_t)vocal[who].singer].bank); }

// The sixteenths in which somebody speaks, with a breath around them, and a little of the bar after this one.
std::vector<char> Composer::spokenIn() const {
    const int steps = (int)std::lround(beats * 4);
    std::vector<char> taken((size_t)steps + 8, 0);
    auto speak = [&](const Turn& turn, int shift) {
        const Block& b = blockOf(turn);
        const Span span = spanOf(turn);
        const float stride = vocal[turn.who].stride;
        if (*b.chords && shift >= 0) { std::fill(taken.begin(), taken.end(), 1); return; }        // nobody else has a tune while somebody sings
        for (int i = -2; i < (int)taken.size(); ++i) {
            const float at = span.begin * 4 + (float)(i + shift) * stride;
            if (at / 4 < span.in - .1f || at / 4 >= span.out + .05f) continue;
            bool heard = at < 0;                               // the signs begin with the bar, a pickup is all words
            for (int k = (int)at; at >= 0 && (float)k < at + std::max(1.f, stride); ++k) heard |= syllableAt(b, k).strength > 0;
            if (heard) for (int k = std::max(0, i - 1); k <= std::min((int)taken.size() - 1, i + 1); ++k) taken[(size_t)k] = 1;
        }
    };
    if (const Turn* t = turnIn(pieceBar); t && speaking) speak(*t, (pieceBar - t->bar) * steps);
    if (const Turn* next = turnIn(pieceBar + 1); next && next->bar == pieceBar + 1 && performs(next->who) && loaded(next->who)) speak(*next, -steps);
    return taken;
}
void Composer::makeRoom(std::vector<NoteOut>& notes, const std::vector<char>& taken, int patch, bool voices) const {
    auto quietTo = [&](float beat) { int i = std::max(0, (int)std::floor(beat * 4 + .02f)); while (i < (int)taken.size() && !taken[(size_t)i]) ++i; return (float)i / 4; };
    auto quietFrom = [&](float beat) { int i = std::clamp((int)std::floor(beat * 4 + .02f), 0, (int)taken.size()); while (i > 0 && !taken[(size_t)i - 1]) --i; return (float)i / 4; };
    const bool choir = patch >= 0 && std::string_view(patches()[(size_t)patch].fam) == "voice";
    std::erase_if(notes, [&](NoteOut& n) {
        const int ch = n.ch / 2;
        if (ch != CLead && ch != CCounter) return false;
        if (ch == CLead && choir && voices) return true;       // two voices at once are a crowd, not an answer
        const float to = quietTo(n.beat);
        if (to < n.beat + .2f || to - quietFrom(n.beat) < 1.2f) return true;
        n.dur = std::min(n.dur, to - n.beat);
        return false;
    });
}
// The words begin with a turn, never in the middle of one, and stop at once when nobody wants to hear them.
void Composer::makeRoom(BarOut& o) {
    if (generation < VoiceGeneration || clock.on) return;
    Turn* t = nullptr;
    for (auto& x : turns) if (pieceBar >= x.bar && pieceBar < x.bar + x.bars) t = &x;
    if (!t || !performs(t->who)) speaking = false;
    else {
        // Somebody wants to hear them after all. The second half of the words can begin on its own.
        if (!speaking && !t->half && blockOf(*t).mid > 0 && pieceBar - t->bar == lengthOf(t->who, blockOf(*t), true))
            t->bars -= pieceBar - t->bar, t->bar = pieceBar, t->half = 2;
        if (t->bar == pieceBar) speaking = loaded(t->who);
    }
    if (!echoes.empty()) playTune(o);
    if (const auto taken = spokenIn(); std::any_of(taken.begin(), taken.end(), [](char x) { return x; })) makeRoom(o.notes, taken, slots[CLead].patch, speaking);
}

// Two people, two microphones. Both are set up as soon as one knows that they will be needed.
void Composer::microphones(BarOut& o) {
    if (generation < VoiceGeneration || clock.on) return;
    for (int who = 0; who < 2; ++who) {
        const int singer = vocal[who].singer;
        if (singer < 0 || singer == microphone[who]) continue;
        microphone[who] = singer;
        const Singer& s = singers()[(size_t)singer];
        const Patch& p = patches()[(size_t)patchIndex("words")];
        // Whoever raps stands right in front of the listener, a singer has a room around him, a larger one in a slow song.
        o.sets.push_back({CVoice * 2 + who, patchIndex("words"), s.bank, -6.f + s.level + kTweak[CVoice], 0, s.sings() ? s.bpm < 90 ? .13f : .09f : p.rev, s.sings() ? .05f : p.dly});
    }
}

void Composer::words(BarOut& o) {
    if (generation < VoiceGeneration || clock.on) return;
    auto say = [&](const Turn& t, float beat, float dur, float from) {          // from: in beats of the recorded block
        const Block& b = blockOf(t);
        const Vocal& v = vocal[t.who];
        NoteOut n{beat, dur, CVoice * 2 + t.who, (float)t.block, b.use == 'h' ? .95f : .9f};
        n.from = from, n.stride = v.stride, n.shift = v.shift, n.crowd = t.crowd, n.guest = t.who == 1, n.singer = v.singer;
        n.loud = voiceLevel(book()[(size_t)v.genre].id);
        if (singers()[(size_t)v.singer].sings()) n.loud += b.use == 'h' ? .9f : -.9f;       // people sing out in a chorus
        // The visitor is as far in front of this band as he is in front of his own.
        if (t.who) n.loud += mannerOf(cast.leader).band - mannerOf(cast.guest).band + book()[(size_t)cast.guest].level - o.mix.level;
        o.notes.push_back(n);
        o.info.singer = v.singer;
        o.info.patch[CVoice] = patchIndex("words");
    };
    const Turn *t = turnIn(pieceBar), *next = turnIn(pieceBar + 1);
    if (t && speaking && performs(t->who)) {
        const Span span = spanOf(*t);
        const float stride = vocal[t->who].stride;
        const int at = pieceBar - t->bar;
        const bool last = at + 1 == t->bars;
        const float from = span.begin + (float)at * beats * stride, in = at ? 0.f : std::max(0.f, (span.in - from) / stride - .2f);      // the one before may finish the last word
        // Half of the words ends in the breath between two lines, right before the next one begins.
        const float rings = t->half == 1 ? .04f : .15f, end = last ? clampf((span.out - from) / stride + rings, .5f, beats + 1.5f) : beats + .25f;
        if (end > in) say(*t, in, end - in, from + in * stride);
        if (last && !next) o.mix.echoSend[CVoice] = .16f;
    }
    if (next && next->bar == pieceBar + 1 && performs(next->who) && loaded(next->who))
        if (const Span span = spanOf(*next); span.in - span.begin < -.04f) {
            const float stride = vocal[next->who].stride, early = std::min((span.begin - span.in + .1f) / stride, beats);
            say(*next, beats - early, early + .25f, span.begin - early * stride);
        }
}

}  // namespace mg
