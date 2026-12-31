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
constexpr float kSung = .115f;                                 // and a tune, 8 %
// Everybody has a genre of his own, the first one, and others that he knows less and less.
int distance(const Singer& who, std::string_view genre) {
    const std::string_view list = who.genres;
    const size_t at = (" " + std::string(list) + " ").find(" " + std::string(genre) + " ");
    return at == std::string::npos ? 9 : (int)std::count(list.begin(), list.begin() + (long)at, ' ');
}
// How a genre spells its chords, read from its own charts: with a bare fifth, a seventh, a ninth, and whether the seventh
// of its major chords is the blue one.
struct Spelling { bool fifths = false, sevenths = false, ninths = false, blue = false; };
Spelling spellingOf(const Style& s) {
    int all = 0, fifths = 0, sevenths = 0, ninths = 0, blue = 0, bright = 0;
    for (auto& p : s.progs) for (auto& bar : p.bars) for (auto& c : bar) {
        ++all, fifths += c.third < 0, sevenths += c.seventh >= 10, ninths += c.ninth >= 0;
        if (c.third == 4 && c.root != 7) blue += c.seventh == 10, bright += c.seventh == 11;
    }
    return {2 * fifths >= all, 5 * sevenths >= 3 * all, 2 * ninths >= all, blue > bright};
}
}  // namespace

// The pieces of one listening are counted in their seeds. Whoever performs goes through his verses like through a pack of
// cards: the next piece goes on where this one ends, and nothing comes back before everything has been heard.
// A hand is about as much as one piece needs.
std::vector<int> Composer::deal(const std::vector<int>& all, uint64_t pack, int hand) const {
    const int count = (int)all.size();
    if (count < 2) return all;
    // Since DealGeneration any order may come, and whoever looks for the next piece takes one whose words are the least worn.
    const int at = generation >= DealGeneration ? Rng(combine(combine(pieceSeed, hashStr("verses")), pack)).i(8 * count) : (int)(pieceSeed & kDeals) * hand;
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
// How far a song has to be moved to be sung in the piece that is playing. Major and its relative minor share their notes.
int Composer::shiftTo(const Singer& who) const {
    int home = key;
    if (!mats.empty()) if (const bool minor = isMinor(mats.begin()->second.mode); minor != who.minor) home += minor ? 3 : -3;
    return mod(home - who.key + 6, 12) - 6;
}
// With somebody else's band. A piece that begins takes the key of the song, one that is on its way has a key already.
// Two songs at once would have nothing in common.
bool Composer::visits(const Singer& who, float stride, bool amid) const {
    if (generation < RepertoireGeneration || have.key >= 0 || have.mode >= 0 || tuneful()) return false;
    return std::fabs(std::log2(spec.bpm * stride / who.bpm)) < kSung + .002f && (!amid || std::abs(shiftTo(who)) <= 2);
}
// Somebody who suits the genre and the tempo. A visitor may count the band's beat in halves or doubles.
Composer::Vocal Composer::audition(int genre, bool visitor, bool amid) const {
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
        if (!all[i].performs(name, generation) || (all[i].sings() && !visitor && !singsWith(all[i], genre))) continue;
        for (const float stride : {1.f, 2.f, .5f}) {
            const float right = all[i].bpm / stride, off = std::log2(spec.bpm / right);
            if ((std::fabs(off) > most && !all[i].sings()) || (stride != 1 && !visitor) || (visitor && all[i].sings() && !visits(all[i], stride, amid))) continue;
            // A band of his own plays as fast as he speaks. Only a tempo that the genre does not know counts against him.
            const float strange = visitor || have.bpm > 0 ? off : std::log2(clampf(right, band.bpmLo, band.bpmHi) / right);
            fit.push_back({(int)i, stride, (.12f + std::exp(-strange * strange / .0072f)) * (stride == 1 ? 1.f : .6f) * std::pow(visitor ? .3f : .7f, (float)distance(all[i], name))});
            sum += fit.back().weight;
        }
    }
    if (fit.empty()) return v;
    // Steps of the golden section round the list: everybody comes as often as he deserves, hardly ever twice in a row.
    // Somebody who raps is drawn since DealGeneration, and the words that were heard lately decide between the seeds.
    const bool drawn = generation >= DealGeneration && std::any_of(fit.begin(), fit.end(), [&](auto& f) { return !all[(size_t)f.singer].sings(); });
    const double place = drawn ? (double)Rng(combine(combine(pieceSeed, hashStr("voice")), (uint64_t)visitor)).f() : (double)(pieceSeed & kDeals) * .6180339887 + (visitor ? .37 : .13);
    // Once everybody has sung his song the band plays one on its own, so that no song comes back too soon.
    const auto songs = std::count_if(fit.begin(), fit.end(), [&](auto& f) { return all[(size_t)f.singer].sings(); });
    // The fewer songs a genre has, the more it plays without words, so that each comes about every fourth time. Whoever
    // has just asked for a singer as a guest wants to hear him, and a genre that has just been chosen starts with a song (placeFor).
    const bool asked = pieceSeed & kAsked;
    const int rests = !songs || songs != (long)fit.size() ? 0 : generation < RepertoireGeneration ? !asked : asked && visitor ? 0 : std::max(1, 4 - (int)songs);
    // A step round the list is .62 of it. A song that takes less than the rest never comes twice in a row.
    if (const float most = songs ? .36f * (1 + (float)rests / (float)songs) : 1; generation >= RepertoireGeneration && songs == (long)fit.size() && most < 1) {
        auto& first = *std::max_element(fit.begin(), fit.end(), [](auto& a, auto& b) { return a.weight < b.weight; });
        const float others = sum - first.weight;
        if (others > 0) first.weight = std::min(first.weight, others * most / (1 - most)), sum = others + first.weight;
    }
    const float alone = rests ? sum / (float)songs * (float)rests : 0;
    float x = (float)(place - std::floor(place)) * (sum + alone);
    if (alone > 0 && x >= sum) return v;
    size_t who = 0;
    while (who + 1 < fit.size() && x >= fit[who].weight) x -= fit[who++].weight;
    v.singer = fit[who].singer, v.stride = fit[who].stride;
    if (all[(size_t)v.singer].sings()) {
        Lottery step(combine(pieceSeed, hashStr("pitch")));
        for (int k = -2; k <= 2; ++k) step.add((uint64_t)(k + 2), k == 0 ? 1.f : std::abs(k) == 1 ? .8f : .45f);
        v.shift = (float)(step.winner - 2);
        v.version = (int)(pieceSeed & kDeals) / ((int)songs + (generation < RepertoireGeneration ? 1 : std::max(1, 4 - (int)songs)));
        if (amid && generation >= RepertoireGeneration) v.shift = (float)shiftTo(all[(size_t)v.singer]);
    }
    return v;
}
bool Composer::opensWithSong(int genre) const {
    // Fewer than half of the recordings of these have a singer. Their songs come when their turn comes.
    static constexpr std::string_view kSometimes = " house techhouse electrohouse progressivehouse bigroom trance liquidfunk nudisco synthwave dub jazz jazzballad bigband dixieland ";
    bool songs = false;
    if (genre >= 0 && kSometimes.find(" " + std::string(book()[(size_t)genre].id) + " ") == std::string_view::npos) for (auto& who : singers()) if (who.performs(book()[(size_t)genre].id, newest)) {
        if (!who.sings()) return false;
        songs = true;
    }
    return songs;
}
int Composer::songAt(int genre, const Settings& s, int count) const {
    Composer c(root, newest);
    c.have = c.want = s, c.generation = newest, c.pieceSeed = (uint64_t)count & kDeals;
    return c.audition(genre, false).singer;
}
// Whoever has just chosen a genre hears it sung, so the count of his listening goes on from a place where the genre has
// a song. When he has just heard its songs, from one that belongs to the band.
int Composer::placeFor(int genre, const Settings& s, int count, int piece) const {
    if (!opensWithSong(genre)) return count;
    int rest = -1;
    for (int k = 0; k <= (int)kDeals; ++k) {
        const int song = songAt(genre, s, count + k);
        if (song < 0) { if (rest < 0) rest = count + k; }
        else if (std::none_of(sungLately.begin(), sungLately.end(), [&](auto& x) { return x.first == song && x.second >= piece - 3; })) return count + k;
    }
    return rest < 0 ? count : rest;
}
// The performers come before the form: the tempo of a piece has to suit the words, a recording bends only so far.
void Composer::castSingers(float tempo, bool amid) {
    const float before = met;
    vocal[0] = vocal[1] = {}, turns.clear(), echoes.clear(), chart.clear(), speaking = joined = false, met = 1;
    if (together()) {
        if (tempo > 0) met = before;
        castVoices(tempo, amid);
        castRhythm();
        return;
    }
    if (generation < VoiceGeneration || clock.on || metre != 4 || spec.blend || spec.pinned()) return;
    vocal[0] = audition(cast.leader >= 0 ? cast.leader : spec.lead, false);
    // A genre with only one or two who rap in it borrows somebody who is as fast.
    if (generation >= DealGeneration && cast.leader >= 0 && raps(cast.leader) && have.bpm <= 0) {
        const Style& band = book()[(size_t)cast.leader];
        if (const Vocal other_ = drawVoice(true, -1, band.bpmLo * .95f, band.bpmHi * 1.05f); other_.singer >= 0) vocal[0] = other_;
    }
    if (const Vocal* v = stayer(cast.leader)) vocal[0] = *v;
    const float own = spec.bpm;
    if (vocal[0].singer < 0) met = meets(own) / own;
    spec.bpm = tempo > 0 ? tempo : paced(own);
    vocal[1] = audition(cast.guest, true, amid);
    // The band has moved for nobody when the singer who visits it has this piece off.
    if (generation >= RepertoireGeneration && vocal[0].singer < 0 && vocal[1].singer < 0) {
        met = 1;
        if (tempo <= 0) spec.bpm = own;
    }
}
// Whoever loads the voices in advance has to come to the same choice, so he is told the key of the piece as well.
Cast Composer::casting(int comes) const {
    Cast c = cast;
    c.bpm = started ? spec.bpm : 0;
    if (comes >= 0) c.guest = comes;
    if (started && (comes >= 0 || joined) && !mats.empty()) c.key = key, c.minor = isMinor(mats.begin()->second.mode);
    if (started && generation >= BandGeneration) for (int i = 0; i < 2; ++i) c.voice[i] = vocal[i].singer, c.of[i] = vocal[i].genre;
    return c;
}
// A rapper who visits a band cannot follow it everywhere. The band meets him at a tempo its own genre knows.
float Composer::meets(float tempo) const {
    if (cast.guest < 0 || have.bpm > 0) return tempo;
    const Style& band = book()[(size_t)cast.leader];
    const std::string_view name = book()[(size_t)cast.guest].id;
    float best = tempo, least = 1e9f;
    for (auto& s : singers()) {
        if (!s.performs(name, generation) || (s.sings() && (generation < RepertoireGeneration || have.key >= 0 || have.mode >= 0))) continue;
        for (const float stride : {1.f, 2.f, .5f}) {
            const float most = s.sings() ? kSung : kFar, right = s.bpm / stride, t = clampf(tempo, right * std::exp2(-most), right * std::exp2(most));
            if (t < band.bpmLo * .98f || t > band.bpmHi * 1.02f) continue;
            const float cost = std::fabs(std::log2(t / tempo)) + (stride == 1 ? 0.f : .04f) + .2f * (float)distance(s, name);
            if (cost < least) least = cost, best = t;
        }
    }
    return best;
}
// ---- several genres in one band
bool Composer::raps(int genre) const {
    return genre >= 0 && std::any_of(singers().begin(), singers().end(), [&](const Singer& s) { return !s.sings() && s.performs(book()[(size_t)genre].id, generation); });
}
// The tempo at which everybody is at home, or nearly: one that the genre which wrote the piece knows, close to those of the
// others in their own count and to one at which somebody can rap or sing. whose: he has been chosen already.
float Composer::agrees(float own, int rap, const Vocal* whose) const {
    const Style& band = book()[(size_t)cast.leader];
    const float lowest = std::min(own, band.bpmLo * .97f), highest = std::max(own, band.bpmHi * 1.03f);
    float best = own, least = 1e9f;
    const auto tunes = whose && whose->singer >= 0 && !singers()[(size_t)whose->singer].sings() ? songsFor(whose->genre) : std::vector<float>();
    for (float t = lowest; t <= highest; t *= 1.005f) {
        float cost = .5f * std::fabs(std::log2(t / own));
        for (const int genre : {cast.guest, cast.third}) if (genre >= 0) cost += std::max(0.f, strain(genre, t * paceAt(genre, t)) - .06f) + (paceAt(genre, t) == 1 ? 0.f : .04f);
        if (whose && whose->singer >= 0) {
            const Singer& s = singers()[(size_t)whose->singer];
            const float off = std::fabs(std::log2(t * whose->stride / s.bpm));
            cost += s.sings() ? off < .06f ? 0.f : off < .9f * kSung ? .03f : 9.f : 2.5f * std::max(0.f, off - .08f) + (off > kFar ? 9.f : 0.f);
            float song = tunes.empty() ? 0.f : .12f;           // whether somebody can sing the chorus to it
            for (const float x : tunes) if (const float far = std::fabs(std::log2(t / x)); far < .9f * kSung) song = std::min(song, far < .06f ? 0.f : .03f);
            cost += song;
            if (cost < least - 1e-5f) least = cost, best = t;
            continue;
        }
        float word = rap >= 0 ? 1.f : .06f, song = .06f;
        for (auto& s : singers()) for (const float stride : {1.f, 2.f, .5f}) {
            const float off = std::fabs(std::log2(t * stride / s.bpm));
            if (!s.sings()) {
                if (rap >= 0 && generation >= s.since && generation <= s.until)
                    word = std::min(word, 2.5f * std::max(0.f, off - .08f) + (stride == 1 ? 0.f : .02f) + (s.knows(book()[(size_t)rap].id) ? 0.f : .05f));
            } else if (off < .9f * kSung) for (const int genre : {cast.leader, cast.guest, cast.third}) if (genre >= 0 && s.performs(book()[(size_t)genre].id, generation)) song = std::min(song, off < .06f ? 0.f : .03f);
        }
        cost += rap >= 0 ? word + song : song;
        if (cost < least - 1e-5f) least = cost, best = t;
    }
    return best;
}
// Those who rap in this genre are asked first, but anybody else who is at home in the tempo may come as well.
Composer::Vocal Composer::anybody(int genre) const {
    struct Fit { int singer; float stride, weight; };
    std::vector<Fit> fit;
    float sum = 0;
    for (size_t i = 0; i < singers().size(); ++i) {
        const Singer& s = singers()[i];
        if (s.sings() || generation < s.since || generation > s.until) continue;
        const std::string_view name = book()[(size_t)genre].id;
        for (const float stride : {1.f, 2.f, .5f}) {
            const float off = std::log2(spec.bpm * stride / s.bpm);
            if (std::fabs(off) > .42f) continue;
            fit.push_back({(int)i, stride, (.002f + std::exp(-off * off / .0085f)) * (stride == 1 ? 1.f : .7f) * (s.knows(name) ? std::pow(.6f, (float)distance(s, name)) : .3f)});
            sum += fit.back().weight;
        }
    }
    Vocal v;
    v.genre = genre;
    if (fit.empty()) return v;
    const double place = (double)(pieceSeed & kDeals) * .6180339887 + .37;
    float x = (float)(place - std::floor(place)) * sum;
    size_t who = 0;
    while (who + 1 < fit.size() && x >= fit[who].weight) x -= fit[who++].weight;
    v.singer = fit[who].singer, v.stride = fit[who].stride;
    return v;
}
// The tempos at which somebody from another genre of the piece than this one can sing, in beats of the band.
std::vector<float> Composer::songsFor(int but) const {
    std::vector<float> l;
    if (have.key >= 0 || have.mode >= 0) return l;
    for (auto& s : singers()) {
        if (!s.sings() || generation < s.since || generation > s.until) continue;
        bool known = false;
        for (const int g : {cast.leader, cast.guest, cast.third}) known |= g >= 0 && g != but && s.knows(book()[(size_t)g].id);
        if (known) for (const float stride : {1.f, 2.f, .5f}) l.push_back(s.bpm / stride);
    }
    return l;
}
// Since DealGeneration whoever performs is drawn before the tempo, from everybody whom the genre of the piece can reach
// with one that it knows. Otherwise the same two or three would come in all songs of a mix, those who fit the one tempo
// at which its genres meet. but: this genre has somebody already.
Composer::Vocal Composer::drawVoice(bool raps_, int but, float lowest, float highest) const {
    struct Fit { int singer, genre; float stride, weight; };
    std::vector<Fit> fit;
    std::vector<int> songs;
    std::vector<float> tunes;
    float sum = 0;
    int asked = -1;
    const auto& all = singers();
    for (size_t i = 0; i < all.size(); ++i) {
        const Singer& s = all[i];
        if (s.sings() == raps_ || generation < s.since || generation > s.until || (!raps_ && (have.key >= 0 || have.mode >= 0))) continue;
        int genre = -1;
        float liking = 0;
        for (const int g : {cast.leader, cast.guest, cast.third}) if (g >= 0 && g != but && (!raps_ || raps(g))) {
            const std::string_view name = book()[(size_t)g].id;
            const float x = (.35f + portion(numberOf(g))) * (s.knows(name) ? std::pow(raps_ ? .7f : .75f, (float)distance(s, name)) : raps_ ? .25f : 0.f);
            if (x > liking) liking = x, genre = g;
        }
        if (genre < 0) continue;
        Fit best{(int)i, genre, 1, 0};
        for (const float stride : {1.f, 2.f, .5f}) {
            const float t = clampf(s.bpm / stride, lowest, highest), off = std::fabs(std::log2(t * stride / s.bpm));
            if (off > (!raps_ ? .9f * kSung : cast.guest < 0 ? .03f : kFar)) continue;
            float cost = off * off / .02f;
            for (const int g : {cast.guest, cast.third}) if (g >= 0) cost += 3 * std::max(0.f, strain(g, t * paceAt(g, t)) - .08f);
            if (const float x = liking * std::exp(-cost) * (stride == 1 ? 1.f : .6f); x > best.weight) best.weight = x, best.stride = stride;
        }
        if (best.weight <= 0) continue;
        // Verses that somebody raps and a chorus that somebody from another genre sings are the best of both.
        if (raps_ && cast.guest >= 0) {
            if (genre != asked) asked = genre, tunes = songsFor(genre);
            const float right = s.bpm / best.stride, from = std::max(lowest, right * std::exp2(-kFar)), to = std::min(highest, right * std::exp2(kFar));
            for (const float x : tunes) if (std::fabs(std::log2(clampf(x, from, to) / x)) < .9f * kSung) { best.weight *= 3; break; }
        }
        fit.push_back(best), sum += best.weight, songs.push_back((int)i);
    }
    Vocal v;
    if (fit.empty()) return v;
    Rng r(combine(combine(pieceSeed, hashStr("voice")), (uint64_t)raps_));
    // Now and then the band has a piece for itself, the more often the fewer songs there are. Not right after somebody has
    // chosen the genres, and seldom when somebody raps in it anyway.
    const float alone = raps_ || pieceSeed & kAsked ? 0.f : sum * (float)std::max(1, 4 - (int)songs.size()) / (float)songs.size() * (but >= 0 ? .3f : 1.f);
    float x = r.f() * (sum + alone);
    if (x >= sum) return v;
    size_t who = 0;
    while (who + 1 < fit.size() && x >= fit[who].weight) x -= fit[who++].weight;
    v.singer = fit[who].singer, v.genre = fit[who].genre, v.stride = fit[who].stride;
    if (!raps_) {
        Lottery step(combine(pieceSeed, hashStr("pitch")));
        for (int k = -2; k <= 2; ++k) step.add((uint64_t)(k + 2), k == 0 ? 1.f : std::abs(k) == 1 ? .8f : .45f);
        v.shift = (float)(step.winner - 2), v.version = r.i(8);
    }
    return v;
}
// Somebody who raps does it over the whole band, whichever genre he comes from, and when a song of another one fits his
// tempo its singer has the chorus. Without a rapper it is the first of the genres that has a song for this piece.
void Composer::castVoices(float tempo, bool amid) {
    const int genres[3] = {cast.leader, cast.guest, cast.third};
    const float own = spec.bpm;
    const bool words = generation >= VoiceGeneration && metre == 4 && !spec.blend && !spec.pinned();
    int rap = -1;
    auto speaks = [&](int genre) { const Vocal* v = stayer(genre); return v && !singers()[(size_t)v->singer].sings(); };
    if (words) for (const bool already : {true, false}) for (const int genre : genres) if (rap < 0 && raps(genre) && speaks(genre) == already) rap = genre;
    if (generation >= DealGeneration && words && tempo <= 0 && !amid) {
        const Style& band = book()[(size_t)cast.leader];
        const bool set = have.bpm > 0;
        vocal[0] = drawVoice(rap >= 0, -1, set ? own : std::min(own, band.bpmLo * .97f), set ? own : std::max(own, band.bpmHi * 1.03f));
        if (!set) met = agrees(own, rap, &vocal[0]) / own, spec.bpm = own * met;
        if (vocal[0].singer >= 0 && !singers()[(size_t)vocal[0].singer].sings()) vocal[1] = drawVoice(false, vocal[0].genre, spec.bpm, spec.bpm);
        return;
    }
    if (tempo <= 0) met = have.bpm > 0 ? 1.f : agrees(own, rap) / own;
    spec.bpm = tempo > 0 ? tempo : own * met;
    if (!words) return;
    // Whoever has begun a song in this piece stays in it as long as his genre does.
    if (rap >= 0) vocal[0] = speaks(rap) ? *stayer(rap) : anybody(rap);
    Vocal& v = vocal[rap >= 0 ? 1 : 0];
    for (const int genre : genres) if (genre >= 0 && genre != rap && v.singer < 0 && stayer(genre)) v = *stayer(genre);
    for (const int genre : genres) {
        if (genre < 0 || genre == rap || v.singer >= 0) continue;
        v = audition(genre, rap >= 0 || amid || genre != cast.leader, amid);
    }
    if (rap < 0 && tempo <= 0) spec.bpm = paced(own);
}
// ---- the same words not too soon again

std::vector<Composer::Said> Composer::said() const {
    std::vector<Said> l;
    for (auto& t : turns) l.push_back({vocal[t.who].singer, t.block, t.bars, pieceNo});
    return l;
}
// Only the beginning of a piece has to be written for that, which takes less than one of its bars.
std::vector<Composer::Said> Composer::wordsOf(const Settings& s, uint64_t seed) {
    Composer c(seed);
    c.set(s), c.replay(seed, -1, SkippedIntro);
    c.newPiece();
    return c.said();
}
// Words heard in the piece before are the worst. After a dozen pieces nobody minds. The same voice with other words is a small thing.
float Composer::worn(const std::vector<Said>& words, const std::vector<Said>& heard, int piece) {
    float sum = 0, bars = 0;
    for (auto& w : words) {
        int text = 99, voice = 99;
        for (auto& h : heard) if (h.singer == w.singer) voice = std::min(voice, piece - h.piece), text = h.block == w.block ? std::min(text, piece - h.piece) : text;
        auto fades = [](int age, float half) { return age > 24 ? 0.f : std::exp2(-(float)std::max(0, age - 1) / half); };
        sum += (float)w.bars * std::max(fades(text, 3), .3f * fades(voice, 1.2f)), bars += (float)w.bars;
    }
    return bars > 0 ? sum / bars : 0.f;
}
// The first seed says whether there are words at all and whether any of them are sung, or else the few songs would lose to
// the many verses. When the best of the others would only repeat what has just been heard, the band has the piece for
// itself, but not twice in a row, and not when somebody has just chosen these genres.
void Composer::weigh(Pick& p, uint64_t seed, const Settings& s, const std::vector<Said>& heard, int piece) {
    const bool silent = std::none_of(heard.begin(), heard.end(), [&](auto& x) { return x.piece == piece - 1; }), wanted = silent || seed & kAsked;
    const auto words = wordsOf(s, seed);
    const bool first = !p.tried++, sung = std::any_of(words.begin(), words.end(), [](auto& x) { return singers()[(size_t)x.singer].sings(); });
    if (first) p.sung = sung;
    if (first && words.empty() && !wanted) { p.best = seed, p.done = true; return; }
    const float cost = words.empty() ? wanted ? .9f : .45f : worn(words, heard, piece) + (p.sung && !sung ? .35f : 0.f);
    if (first || cost < p.least - .01f) p.least = cost, p.best = seed;
    p.done = p.least < .03f;
}
// Who has the word in a bar of the piece: a rapper in the verses and a singer in the choruses, two rappers verse by verse.
int Composer::speakerAt(int at) const {
    if (vocal[0].singer < 0 || vocal[1].singer < 0) return vocal[0].singer >= 0 ? 0 : 1;
    int first = 0;
    for (auto& s : form) {
        if (at < first + s.bars) {
            const bool peak = s.letter == 'b' || s.letter == 'd';
            return songster() ? peak || s.letter == 'p' : s.turn % 2 != (peak ? 0 : at - first >= 8 ? 1 : 0);
        }
        first += s.bars;
    }
    return 0;
}
float Composer::paced(float tempo) const {
    if (have.bpm > 0) return tempo;
    if (together()) {
        tempo *= met;
        for (auto& v : vocal) {
            if (v.singer < 0) continue;
            const Singer& s = singers()[(size_t)v.singer];
            const float right = s.bpm / v.stride, most = s.sings() ? .06f : kFurther;
            tempo = clampf(tempo, right * std::exp2(-most), right * std::exp2(most));
        }
        const Style& band = book()[(size_t)cast.leader];       // but never one that the genre does not know
        return clampf(tempo, std::min(spec.bpm, band.bpmLo * .97f), std::max(spec.bpm, band.bpmHi * 1.03f));
    }
    if (vocal[0].singer < 0) return tempo * met;
    const float right = singers()[(size_t)vocal[0].singer].bpm;
    return clampf(tempo, right * .965f, right * 1.045f);
}

const Block& Composer::blockOf(const Turn& t) const { return singers()[(size_t)vocal[t.who].singer].blocks[(size_t)t.block]; }
Composer::Span Composer::spanOf(const Turn& t) const {
    const Block& b = blockOf(t);
    return {t.half == 2 ? 2.f * (float)b.bars : 0.f, t.half == 2 ? b.mid : b.in, t.half == 1 ? b.mid : b.out};
}
// Nobody sings two lines at once. A long last note may end where the next line begins, a word may not: so many syllables
// would be cut off if he went on with these words right after those.
int Composer::lost(const Turn& t, int block, int half) const {
    const Block &said = blockOf(t), &next = singers()[(size_t)vocal[t.who].singer].blocks[(size_t)block];
    const Span span = spanOf(t);
    const float cut = span.begin + (float)t.bars * beats * vocal[t.who].stride + (half == 2 ? next.mid - 2.f * (float)next.bars : next.in) - .1f;
    if (generation < RepertoireGeneration || !*said.chords || cut >= span.out) return 0;
    const std::string_view signs = said.words;
    int n = span.out - std::max(cut, 4.f * (float)said.bars) > 1;
    for (size_t k = (size_t)std::max(0, (int)std::ceil((cut - .2f) * 4)); k < signs.size() && (float)k < span.out * 4; ++k) n += signs[k] >= 'a';
    return n;
}
int Composer::lengthOf(int who, const Block& b, bool half) const { return std::max(1, (int)std::lround((float)b.bars / vocal[who].stride / (half ? 2.f : 1.f))); }

void Composer::planWords() {
    // What somebody has begun to say is said to the end, as long as it is his bar.
    std::erase_if(turns, [&](const Turn& t) { return t.bar >= pieceBar || vocal[t.who].singer < 0; });
    chart.clear(), echoes.clear();
    if (vocal[0].singer < 0 && vocal[1].singer < 0) return;
    const auto stands = [&](int k) { return k < (int)visit.board.size() ? visit.board[(size_t)k] : 'l'; };
    const bool one = together();                               // one band, and everybody in front of it is its own performer
    const auto whose = [&](int k) { return one ? speakerAt(k) : stands(k) == 'g' ? 1 : vocal[0].singer >= 0 ? 0 : 1; };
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
        for (size_t i = 0; i < s.blocks.size(); ++i) if (const char use = s.blocks[i].use; use != '-') (use == 'h' ? hooks : verses[who]).push_back((int)i);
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
    // ahead: the chorus that comes right after this room, or -1.
    auto verse = [&](int who, int bar, int room, int ahead = -1) {
        auto& list = verses[who];
        if (list.empty() || said[who] >= 2 * (int)list.size()) return 0;
        constexpr int kRest = 16;                              // bars before the same words may come back
        const Turn* last = turns.empty() || turns.back().bar + turns.back().bars != bar ? nullptr : &turns.back();
        size_t best = list.size();
        bool part = false;
        float least = 1e9f;
        for (size_t i = 0; i < std::min<size_t>(list.size(), 6); ++i) {
            const Block& b = singers()[(size_t)vocal[who].singer].blocks[(size_t)list[i]];
            int uses = 0;
            bool fresh = true;
            for (auto& t : turns) if (t.who == who && t.block == list[i]) ++uses, fresh &= bar - t.bar - t.bars >= kRest;
            if (!fresh) continue;
            const bool whole = lengthOf(who, b, false) <= room;
            if (!whole && (b.mid <= 0 || lengthOf(who, b, true) > room)) continue;
            if (last && last->who == who && lost(*last, list[i], 0)) continue;
            // Words that would run into the chorus are sung as far as the breath in the middle.
            const int length = lengthOf(who, b, !whole);
            const bool late = ahead >= 0 && length == room && lost({bar, length, who, list[i], whole ? 0 : 1, 0}, ahead, 0);
            if (late && (!whole || b.mid <= 0)) continue;
            const Span before = last ? spanOf(*last) : Span{};
            const float end = last ? (before.out - before.begin) / vocal[last->who].stride - (float)last->bars * beats : bar ? -4.f : 0.f;
            const float cost = 3 * std::max(0.f, end - b.in / vocal[who].stride - .12f) + .05f * (float)i + 2 * (float)uses + (late ? .5f : 0.f);
            if (cost < least) least = cost, best = i, part = late || !whole;
        }
        if (best == list.size()) return 0;
        const int block = list[best];
        list.erase(list.begin() + (long)best), list.push_back(block);
        ++said[who];
        return add(who, bar, block, part ? 1 : 0);
    };
    auto fill = [&](int who, int bar, int room, int ahead = -1) {
        while (room > 0) {
            int n = verse(who, bar, room, ahead);
            // The line before is still being sung, so the band has a few bars before the next verse begins.
            if (!n && room > 4 && generation >= RepertoireGeneration && singers()[(size_t)vocal[who].singer].sings()) n = 4;
            if (!n) break;
            bar += n, room -= n;
        }
    };
    // A hook belongs to its place in the chorus. Who comes back in the middle of it goes on in the middle.
    auto chorus = [&](int who, int start, int bar, int room, bool all) {
        if (hook[who] < 0) return fill(who, bar, room);
        const Block& b = singers()[(size_t)vocal[who].singer].blocks[(size_t)hook[who]];
        const int whole = lengthOf(who, b, false), half = lengthOf(who, b, true);
        const bool splits = b.mid > 0 && half * 2 == whole;
        if (who && songster() && room < whole && !splits) return fill(who, bar, room);
        while (room > 0) {
            const int at = bar - start, time = at / whole, phase = at % whole;
            int n = 1;
            Turn* last = turns.empty() || turns.back().bar + turns.back().bars != bar || turns.back().who != who ? nullptr : &turns.back();
            if (last && lost(*last, hook[who], phase ? 2 : 0)) {
                // A chorus that would begin in its own last line is answered by the band before it comes again. A verse makes way.
                if (last->block == hook[who]) { n = phase ? whole - phase : std::min(whole, room); bar += n, room -= n; continue; }
                if (const Block& v = blockOf(*last); !last->half && v.mid > 0 && last->bar >= pieceBar) last->half = 1, last->bars = lengthOf(who, v, true);
            }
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
    for (size_t part = 0; part < form.size(); ++part) {
        const auto& s = form[part];
        const bool peak = s.letter == 'b' || s.letter == 'd', last = s.peak >= .99f;
        for (int at = std::max(0, from - first); at < s.bars;) {
            const int bar = first + at, who = whose(bar);
            const char way = stands(bar);
            int n = 1;
            while (at + n < s.bars && whose(bar + n) == who && (who == 0 || stands(bar + n) == way)) ++n;
            at += n;
            if (vocal[who].singer < 0) continue;
            if (who == 0 || one) {
                if (peak) chorus(who, first, bar, n, last);
                else if (s.letter == 'a') {
                    // A long verse of a later turn may leave its last four bars to the band.
                    const bool breathes = s.bars >= 16 && s.turn && at == s.bars && n > 4 && r.chance(.35f);
                    const bool into = !breathes && at == s.bars && part + 1 < form.size() && std::strchr("bd", form[part + 1].letter) && whose(first + at) == who;
                    fill(who, bar, breathes ? n - 4 : n, into ? hook[who] : -1);
                }
                else if (s.letter == 'c') fill(who, bar, std::min(n, 8));
                else if (s.letter == 'k') { if (bar == first && r.chance(.45f)) verse(who, bar, n); }
                else if (s.letter == 'o') { if (bar == first && r.chance(.4f)) chorus(who, first, bar, std::min(n, 4), true); }
                else if (s.letter == 'i' && at == s.bars && hook[0] >= 0 && tuneful() && vocal[0].version / 2 % 2) {
                    // Every other time the song opens with its chorus over the few who play the introduction.
                    const Block& b = singers()[(size_t)vocal[0].singer].blocks[(size_t)hook[0]];
                    const int whole = lengthOf(0, b, false), half = lengthOf(0, b, true);
                    if (n >= whole) add(0, first + at - whole, hook[0], 0);
                    else if (b.mid > 0 && n >= half) add(0, first + at - half, hook[0], 1);
                }
            } else if (way == 'g') {
                // A singer visits for the sake of his chorus. It is the answer to every verse and to the band's own chorus.
                const long before = std::count_if(turns.begin(), turns.end(), [](auto& t) { return t.who == 1; });
                if (songster() ? peak || before % 2 : peak && s.turn) chorus(1, bar, bar, n, true); else fill(1, bar, n);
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
    if (one && generation >= AccordGeneration) thinWords();
    compSong();
    if (generation < DealGeneration) return;
    std::erase_if(heardLately, [&](auto& x) { return x.piece == pieceNo || x.piece < pieceNo - 24; });
    for (auto& w : Composer::said()) heardLately.push_back(w);
}
// The guest or the shares have changed in the middle of a piece, and the board with them.
void Composer::wordsAgain() {
    if (generation < VoiceGeneration || clock.on || metre != 4) return;
    const bool nobody = spec.blend || spec.pinned();
    const int genres[2] = {cast.leader >= 0 ? cast.leader : spec.lead, cast.guest};
    for (int who = 0; who < 2; ++who) {
        if (vocal[who].genre == genres[who] && !(nobody && vocal[who].singer >= 0)) continue;
        std::erase_if(turns, [&](const Turn& t) { return t.who == who; });
        vocal[who] = nobody ? Vocal{} : audition(genres[who], who == 1, true);
        joined |= who == 1;
        vocal[who].genre = genres[who];
        // The piece has a key already. A tune that is too far from it has to wait for the next one.
        if (vocal[who].singer >= 0) if (const Singer& s = singers()[(size_t)vocal[who].singer]; s.sings() && (generation < RepertoireGeneration || !who)) {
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
const Singer* Composer::songster() const {
    if (generation < RepertoireGeneration || clock.on || vocal[1].singer < 0) return nullptr;
    const Singer& s = singers()[(size_t)vocal[1].singer];
    return s.sings() ? &s : nullptr;
}
// A song is written in plain chords. Every band spells them its own way, as far as the tune leaves room for it: what a
// singer holds a semitone away from an added note, the band does not add.
void Composer::spell(BarChords& chords, const Block& b, float from, float stride, int home, bool minor) const {
    if (generation < RepertoireGeneration) return;
    const Spelling way = spellingOf(book()[(size_t)(cast.leader >= 0 ? cast.leader : spec.lead)]);
    const uint16_t scale = scaleMask(home, minor ? Aeolian : Ionian);
    for (size_t i = 0; i < chords.size(); ++i) {
        Chord& c = chords[i].second;
        if (c.fifth != 7 || (c.third != 3 && c.third != 4)) continue;
        if (way.fifths) { c.third = c.seventh = -1; continue; }
        const uint16_t sung = sungOver(b, from + chords[i].first * stride, from + (i + 1 < chords.size() ? chords[i + 1].first : beats) * stride, home);
        auto has = [&](uint16_t mask, int step) { return mask >> mod(c.root + step, 12) & 1; };
        auto free = [&](int step) { return !has(sung, step - 1) && !has(sung, step + 1); };
        if (way.sevenths && c.seventh < 0) {
            const int seventh = c.third == 3 || way.blue || !has(scale, 11) ? 10 : 11;
            if (free(seventh)) c.seventh = seventh;
            else if (c.third == 4 && has(scale, 9) && free(9)) c.seventh = 9;
        }
        if (way.ninths && c.seventh >= 0 && has(scale, 2) && !has(sung, 1) && (c.third == 3 || !has(sung, 3))) c.ninth = 14;
    }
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
        const float stride = vocal[t.who].stride;
        for (int k = 0; k < t.bars && t.bar + k < pieceBars; ++k) {
            auto& bar = chart[(size_t)(t.bar + k)];
            const float at = 4 * ((float)from + (float)k * stride);
            bar = chordsUnder(b, at, stride, home);
            spell(bar, b, at, stride, mod(home, 12), singers()[(size_t)vocal[t.who].singer].minor);
        }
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
    if (generation >= RepertoireGeneration) while (lo + up < p.lo && hi + up + 6 <= p.hi) up += 12;
    auto within = [&](int pitch) {
        if (generation >= RepertoireGeneration) while (pitch < p.lo && pitch + 12 <= p.hi) pitch += 12;
        if (generation >= RepertoireGeneration) while (pitch > p.hi && pitch - 12 >= p.lo) pitch -= 12;
        return pitch;
    };
    std::erase_if(o.notes, [](const NoteOut& n) { return n.ch / 2 == CLead || n.ch / 2 == CCounter; });
    for (auto& n : line) note(o, CLead, n.beat, std::max(.2f, n.dur * .96f), (float)within(n.pitch + up), .58f + .3f * n.strength);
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
    const float stride = vocal[0].stride;                      // a song from another genre may count two of its bars in one of the band's
    if (stride == 1) for (int k = 0; k < model->bars; ++k) m.chords.push_back(chordsUnder(*model, k, key)), spell(m.chords.back(), *model, 4.f * (float)k, 1, mod(key, 12), s->minor);
    else for (int k = 0; (float)k * stride < (float)model->bars; ++k) m.chords.push_back(chordsUnder(*model, 4.f * (float)k * stride, stride, key)), spell(m.chords.back(), *model, 4.f * (float)k * stride, stride, mod(key, 12), s->minor);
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
    if (together()) {
        const Vocal& v = vocal[who];
        return sings && v.singer >= 0 && (v.genre == cast.leader || v.genre == cast.guest || v.genre == cast.third);
    }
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
    replySinger(o);
}

// Two people, two microphones. Both are set up as soon as one knows that they will be needed.
void Composer::microphones(BarOut& o) {
    if (generation < VoiceGeneration || clock.on) return;
    for (int who = 0; who < 2; ++who) {
        const int singer = vocal[who].singer;
        if (singer < 0 || (singer == microphone[who] && vocal[who].genre == strip[who])) continue;
        microphone[who] = singer, strip[who] = vocal[who].genre;
        const Singer& s = singers()[(size_t)singer];
        const Patch& p = patches()[(size_t)patchIndex("words")];
        // Whoever raps stands right in front of the listener, a singer has a room around him, a larger one in a slow song.
        const Style& genre = book()[(size_t)vocal[who].genre];
        ChannelSet c{CVoice * 2 + who, patchIndex("words"), s.bank, -6.f + s.level + genre.seat[CVoice] + kTweak[CVoice], 0, s.sings() ? s.bpm < 90 ? .13f : .09f : p.rev, s.sings() ? .05f : p.dly};
        c.low = genre.weight[CVoice], c.high = genre.shine[CVoice] - brightness(s.bank), c.corner = 4000, c.silk = genre.silk;
        o.sets.push_back(c);
    }
}

void Composer::words(BarOut& o) {
    if (generation < VoiceGeneration || clock.on) return;
    auto say = [&](const Turn& t, float beat, float dur, float from) {          // from: in beats of the recorded block
        const Block& b = blockOf(t);
        const Vocal& v = vocal[t.who];
        NoteOut n{beat, dur, CVoice * 2 + t.who, (float)t.block, b.use == 'h' ? .95f : .9f};
        n.from = from, n.stride = v.stride, n.shift = v.shift, n.crowd = t.crowd, n.guest = (uint8_t)(together() ? numberOf(v.genre) : t.who == 1), n.singer = v.singer;
        n.loud = voiceLevel(book()[(size_t)v.genre].id);
        if (singers()[(size_t)v.singer].sings()) n.loud += b.use == 'h' ? .9f : -.9f;       // people sing out in a chorus
        if (const Choir along = choirOf(book()[(size_t)v.genre].id); generation >= ReplyGeneration && singers()[(size_t)v.singer].sings() && (along.always || b.use == 'h')) {
            // The first time one of them joins the singer, then everybody does.
            const bool first = b.use == 'h' && std::none_of(turns.begin(), turns.end(), [&](const Turn& x) { return x.who == t.who && x.bar < t.bar - 8 && blockOf(x).use == 'h'; });
            n.parts = first ? 1 : along.parts, n.choir = along.level * (first ? .8f : 1.f);
        }
        // The visitor is as far in front of this band as he is in front of his own.
        if (together() ? v.genre != cast.leader : t.who != 0) n.loud += mannerOf(cast.leader).band - mannerOf(v.genre).band + book()[(size_t)v.genre].level - o.mix.level;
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
        const float rings = t->half == 1 ? .04f : .15f;
        float end = last ? clampf((span.out - from) / stride + rings, .5f, beats + 1.5f) : beats + .25f;
        if (last && next && next->who == t->who && generation >= RepertoireGeneration) if (const Span after = spanOf(*next); true) end = std::min(end, std::max(.5f, beats + (after.in - after.begin - .12f) / stride));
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
