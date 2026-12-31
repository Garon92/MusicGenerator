// Several genres in one piece: one of them writes it, all of them play (together.cpp). In pieces saved before generation 19
// one led with its whole band and another one visited it (duet.cpp).
static void turns() {
    const int reggae = styleIndex("reggae"), bossa = styleIndex("bossa"), techno = styleIndex("techno");
    auto two = [&](float x) { Settings s; s.styles = {{reggae, x}, {bossa, 1 - x}}; return s; };
    // The shares are odds, and a genre that gains never loses its place by that.
    int first = 0;
    for (uint64_t seed = 1; seed <= 4000; ++seed) {
        const Cast a = castOf(two(.6f).styles, seed);
        CHECK(a.leader != a.guest && a.leader >= 0 && a.guest >= 0 && a == castOf(two(.6f).styles, seed), "nejisté obsazení");
        first += a.leader == reggae;
        if (a.leader == reggae) CHECK(castOf(two(.75f).styles, seed).leader == reggae, "větší podíl vzal žánru vedení");
    }
    CHECK(std::abs(first - 2400) < 130, "z 4000 skladeb vede 60%% žánr %d", first);
    CHECK(castOf({{reggae, 1.f}}, 5).guest < 0 && castOf({}, 5).leader < 0, "host u jediného žánru");

    // Already a handful of pieces keeps the shares.
    auto leads = [&](Composer& c, int pieces) {
        std::map<int, int> n;
        for (int k = 0; k < pieces; ++k) { c.skip(); ++n[c.next().info.leader]; }
        return n;
    };
    for (uint64_t root = 1; root <= 6; ++root) {
        Composer c(root);
        c.set(two(.6f));
        for (int block = 0; block < 3; ++block) {
            auto n = leads(c, 10);
            CHECK(n[reggae] >= 5 && n[reggae] <= 7, "60:40, ale z 10 skladeb vede první %d", n[reggae]);
        }
        Composer d(root);
        Settings trio;
        trio.styles = {{reggae, .5f}, {bossa, .3f}, {techno, .2f}};
        d.set(trio);
        auto n = leads(d, 20);
        CHECK(std::abs(n[reggae] - 10) < 2 && std::abs(n[bossa] - 6) < 2 && std::abs(n[techno] - 4) < 2, "50:30:20 vede %d, %d a %d z 20", n[reggae], n[bossa], n[techno]);
    }
    // Three play at once. Out of five everybody gets his turn soon.
    Settings five;
    for (const char* id : {"reggae", "bossa", "techno", "metal", "folk"}) five.styles.push_back({styleIndex(id), .2f});
    for (uint64_t root = 1; root <= 6; ++root) {
        Composer d(root);
        d.set(five);
        std::map<int, int> n;
        for (int k = 0; k < 15; ++k) {
            d.skip();
            const Info b = d.next().info;
            for (const int i : {b.leader, b.guest, b.third}) ++n[i];
        }
        for (auto& [i, x] : five.styles) CHECK(n[i] >= 7 && n[i] <= 11, "%s hraje jen v %d z 15 skladeb pěti žánrů", styles()[(size_t)i].id.c_str(), n[i]);
    }
    // Whoever has just been asked for writes the next piece. Other shares are another balance of the same band, until
    // somebody has clearly more than the author of the piece.
    Composer c(9);
    Settings alone;
    alone.styles = {{reggae, 1.f}};
    c.set(alone);
    c.next();
    c.set(two(.5f));
    c.skip();
    CHECK(c.next().info.leader == bossa, "přidaný žánr nevede");
    CHECK(!c.turnsOver(two(.45f)) && !c.turnsOver(two(.57f)) && !c.turnsOver(two(.1f)), "jiný podíl přerušil skladbu");
    CHECK(c.turnsOver(two(.6f)) && c.turnsOver(two(.9f)), "žánr, který dostal nejvíc, hraje dál v cizí skladbě");
    for (const float share : {.4f, .7f, .2f}) {
        const auto before = c.next().info;
        c.set(two(share));
        const auto after = c.next().info;
        CHECK(after.piece == before.piece && after.pieceBar == before.pieceBar + 1 && after.leader == bossa && after.guest == reggae, "změna podílu přerušila skladbu");
    }
    CHECK(!c.turnsOver(two(.1f)), "autor skladby ji přerušil sám sobě");
    Settings three = two(.5f);
    three.styles.push_back({techno, .5f});
    CHECK(c.turnsOver(three), "přidaný žánr nezačíná skladbu");

    // The player says who comes before the first bar, right after a tap. Nothing has been played yet.
    for (uint64_t root = 1; root <= 12; ++root) {
        Engine e([](const std::string&) { return std::vector<uint8_t>(); }, 48000, root);
        CHECK(e.coming().leader < 0 && e.coming().guest < 0, "bez výběru někdo vede");
        e.set(alone);
        CHECK(e.coming().leader == reggae && e.coming().guest < 0, "jediný žánr nevede");
        e.setAndSkip(two(.5f), 1);
        CHECK(e.coming().leader == bossa && e.coming().guest == reggae, "žánr přidaný před začátkem nevede");
        CHECK(!e.set(two(.55f), 2) && e.coming().leader >= 0 && e.coming().guest >= 0, "podíl před začátkem přerušil skladbu");
    }
    // A finger that goes slowly counts from where the piece began, and a piece of the smaller genre is not lost by a small move.
    for (uint64_t root = 1; root <= 4; ++root) {
        Engine e([](const std::string&) { return std::vector<uint8_t>(); }, 48000, root);
        std::vector<float> sound(2 * 480);
        std::vector<Info> bars;
        e.onBar = [&](const BarOut& b, int64_t) { bars.push_back(b.info); };
        auto play = [&](size_t more) { for (const size_t to = bars.size() + more; bars.size() < to;) e.render(sound.data(), 480); };
        e.set(two(.7f));
        play(3);
        const int author = bars.back().leader, piece = bars.back().piece;
        CHECK(author == reggae, "70:30 nezačal větší žánr");
        CHECK(!e.set(two(.6f)) && !e.set(two(.5f)) && !e.set(two(.44f)), "malý posun přerušil skladbu");
        play(2);
        CHECK(bars.back().piece == piece && bars.back().leader == reggae, "malý posun vyměnil skladbu");
        CHECK(e.set(two(.38f)) && e.coming().leader == bossa, "větší žánr nedostal svou skladbu");
        CHECK(!e.set(two(.3f)), "jeden tah přerušil skladbu dvakrát");
        play(2);
        CHECK(bars.back().piece == piece + 1 && bars.back().leader == bossa && bars.back().guest == reggae, "větší žánr nehraje svou skladbu");
        CHECK(!e.set(two(.2f)) && !e.set(two(.45f)), "autor skladby o ni přišel");
        play(1);
        CHECK(bars.back().piece == piece + 1, "autor skladby o ni přišel");
        // Now and then the smaller one has his turn.
        e.set(two(.7f));
        play(2);
        for (int k = 0; k < 6 && bars.back().leader != bossa; ++k) e.skip(), play(2);
        CHECK(bars.back().leader == bossa && !e.set(two(.75f)) && e.set(two(.85f)), "skladba menšího žánru");
    }
}

// The shares deal out the rhythm as well, and what has been said comes back as late as it can.
static void dealing() {
    const int celtic = styleIndex("celtic"), rap = styleIndex("rap"), jazz = styleIndex("jazz"), acid = styleIndex("acidjazz");
    auto two = [](float x) { return mixOf({{"celtic", x}, {"deephouse", 1 - x}}); };
    int first = 0;
    for (uint64_t seed = 1; seed <= 4000; ++seed) {
        const Cast a = castOf(two(.6f).styles, seed);
        CHECK(a.beat >= 0 && (a.beat == a.leader || a.beat == a.guest), "rytmus dává někdo, kdo nehraje");
        first += a.beat == celtic;
        if (a.beat == celtic) CHECK(castOf(two(.75f).styles, seed).beat == celtic, "větší podíl vzal žánru rytmus");
        CHECK(castOf(two(.95f).styles, seed).beat == celtic, "rytmus má někdo, kdo skoro nehraje");
    }
    CHECK(std::abs(first - 2400) < 130, "z 4000 skladeb má rytmus 60%% žánru %d", first);

    // A handful of pieces is enough for that. The first one of a genre that has just been chosen is all his.
    auto beats = [](Composer& c, const Settings& s, int pieces, int& together) {
        std::map<int, int> n;
        for (int k = 0; k < pieces; ++k) {
            c.skip();
            const Cast now = castOf(s.styles, c.next().info.seed);
            ++n[now.beat], together += now.beat == now.leader;
        }
        return n;
    };
    const Settings trio = mixOf({{"rap", .4f}, {"jazz", .3f}, {"acidjazz", .3f}});
    int together = 0, pieces = 0;
    for (uint64_t root = 1; root <= 6; ++root) {
        Composer c(root), d(root), e(root);
        c.set(two(.6f)), d.set(trio);
        for (int block = 0; block < 2; ++block) {
            auto n = beats(c, two(.6f), 10, together);
            CHECK(n[celtic] >= 5 && n[celtic] <= 7, "60:40, ale z 10 skladeb má rytmus prvního %d", n[celtic]);
        }
        auto n = beats(d, trio, 20, together);
        CHECK(std::abs(n[rap] - 8) <= 2 && std::abs(n[jazz] - 6) <= 2 && std::abs(n[acid] - 6) <= 2, "40:30:30 dává rytmus %d, %d a %d z 20", n[rap], n[jazz], n[acid]);
        pieces += 40;
        e.set(mixOf({{"celtic", 1.f}}));
        e.next();
        e.set(two(.5f));
        e.skip();
        const Cast now = castOf(two(.5f).styles, e.next().info.seed);
        CHECK(now.leader != celtic && now.beat == now.leader, "přidaný žánr nemá svůj rytmus");
        e.set(mixOf({{"celtic", 1.f}}));
        e.skip(), e.next();
        e.set(two(.95f));
        e.skip();
        CHECK(e.next().info.leader != celtic, "přidaný žánr s malým podílem nepíše svou skladbu");
    }
    CHECK(together * 2 > pieces && together < pieces, "autor má svůj rytmus v %d z %d skladeb", together, pieces);

    // On a dance floor the bass stays with its own kick in most pieces.
    int floors = 0, own = 0;
    const Settings barn = mixOf({{"house", .5f}, {"country", .5f}});
    for (uint64_t root = 1; root <= 60; ++root) {
        Composer c(root);
        c.set(barn);
        std::map<int, int> strokes;
        Cast now;
        for (int k = 0; k < 20; ++k) {
            const BarOut o = c.next();
            now = castOf(barn.styles, o.info.seed);
            for (auto& x : o.notes) if (x.ch / 2 == CBass) ++strokes[x.guest];
        }
        if (now.beat != styleIndex("house")) continue;
        const int number = now.leader == now.beat ? 0 : 1;
        ++floors, own += strokes[number] > strokes[1 - number];
    }
    CHECK(floors > 20 && own * 10 >= floors * 6, "house má svou basu v %d z %d skladeb se svým kopákem", own, floors);

    // The seed of the next piece is looked for while this one plays. Whoever has asked for it once gets no other one.
    for (uint64_t root = 1; root <= 6; ++root) for (const int bars : {1, 5, 14}) {
        Composer c(root);
        c.set(root % 2 ? trio : two(.6f));
        for (int k = 0; k < bars; ++k) c.next(), c.ponder();
        const uint64_t coming = c.seedOf(c.pieceIndex() + 1);
        c.next(), c.ponder();
        CHECK(coming == c.seedOf(c.pieceIndex() + 1), "další skladba si to rozmyslela");
        c.skip();
        CHECK(c.next().info.seed == coming, "začala jiná skladba, než která byla ohlášená");
    }

    // Words are dealt like cards: whoever has just spoken has the longest rest.
    int soon = 0, spoken = 0;
    for (auto& s : {trio, mixOf({{"hiphop", .4f}, {"metal", .6f}}), mixOf({{"trap", .5f}, {"soul", .5f}})}) for (uint64_t root = 1; root <= 4; ++root) {
        Composer c(root);
        c.set(s);
        std::vector<std::vector<Composer::Said>> heard;
        for (int k = 0; k < 14; ++k) {
            c.skip();
            for (int bar = 0; bar < 5; ++bar) c.next(), c.ponder();
            auto now = c.said();
            int again = 0;
            for (auto& x : now) again += std::any_of(heard.end() - std::min<std::ptrdiff_t>(4, (std::ptrdiff_t)heard.size()), heard.end(), [&](auto& before) {
                return std::any_of(before.begin(), before.end(), [&](auto& y) { return y.singer == x.singer && y.block == x.block; });
            });
            spoken += !now.empty(), soon += !now.empty() && again * 2 > (int)now.size();
            heard.push_back(std::move(now));
        }
    }
    CHECK(spoken > 130 && soon * 25 <= spoken, "ze %d skladeb se slovy se jich %d vrátilo dřív než po pěti skladbách", spoken, soon);
}

// How much of a bar has something in it.
static float covered(const BarOut& o) {
    std::vector<std::pair<float, float>> l;
    for (auto& n : o.notes) if (n.ch / 2 <= CStab) l.push_back({n.beat, n.beat + std::max(n.dur, n.ch / 2 <= CPerc ? .3f : .1f)});
    std::sort(l.begin(), l.end());
    float sum = 0, to = 0;
    for (auto& [a, b] : l) if (const float from = std::max(a, to), end = std::min(b, o.beats); end > from) sum += end - from, to = end;
    return sum / o.beats;
}

static void visits() {
    constexpr int kOld = ReplyGeneration;
    const int n = (int)styles().size();
    const std::string ways = "-casftug";                       // rests, colours, answers, shadows, is in front, trades, plays along, has the stage
    std::atomic<int> pieces{0}, bars{0}, silent{0}, sung{0}, visited{0}, wrong{0}, last_{0}, both{0}, seen{0}, holes{0}, varied{0}, late{0}, played[8]{};
    std::atomic<int> gaps{0}, songs[3]{}, asked[3]{}, given[3]{};   // by the share of the guest: a sixth, a third, a half
    spread(n, [&](int i) {
        Rng r(500 + (uint64_t)i);
        const int a = i % n, b = (a + 1 + r.i(n - 1)) % n;
        Settings s, solo;
        const float x = r.range(.5f, .85f);
        s.styles = {{a, x}, {b, 1 - x}};
        Composer duo(1, kOld), lonely(1, kOld);
        duo.sings = lonely.sings = false;                      // two bands without words, those have tests of their own
        duo.set(s);
        // From the middle of a listening. The first piece is a song wherever somebody has one, and those are in vocals.h.
        const uint64_t seed = (duo.seedOf(0) & ~63ull) | (uint64_t)(i % 32);
        const Cast cast = castOf(s.styles, seed);
        solo.styles = {{cast.leader, 1.f}};
        lonely.set(solo);
        duo.replay(seed, -1, FullIntro, 0, kOld), lonely.replay(seed, -1, FullIntro, 0, kOld);
        const std::string pair = styles()[(size_t)cast.leader].id + " + " + styles()[(size_t)cast.guest].id;
        BarOut o = duo.next(), own = lonely.next();
        // The guest may not know the metre, and for one who raps the band moves to a tempo in which he can.
        // A song brings its key and its chords with it, whoever of the two sings it (vocals.h).
        auto sings = [&](const Settings& who) {
            const auto banks = Composer::banks(who, seed, kOld);
            return std::any_of(banks.begin(), banks.end(), [](auto& bank) { const int i = singerOf(bank); return i >= 0 && singers()[(size_t)i].sings(); });
        };
        const bool song = sings(s) || sings(solo);
        const bool moved = o.info.voiced && o.bpm != own.bpm, same = o.info.metre == own.info.metre && !moved && !song;
        const Style& home = scenes()[(size_t)cast.leader];
        CHECK(!moved || (o.bpm > home.bpmLo * .98 && o.bpm < home.bpmHi * 1.02), "%s: kvůli rapperovi hraje kapela %.0f", pair.c_str(), o.bpm);
        int guests = 0, tune = 0, silence = 0, length = o.info.pieceBars, here[8]{};
        double at = 0, heard = -1, gone = 0, longest = 0, stage = 0, whole = 0;
        for (int k = 0; k < length; ++k) {
            if (k) { o = duo.next(); if (same) own = lonely.next(); }
            const Info& info = o.info;
            CHECK(info.leader == cast.leader && info.guest == cast.guest, "%s: jiná dvojice v taktu %d", pair.c_str(), k);
            CHECK(!same || (o.bpm == own.bpm && info.key == own.info.key && info.section == own.info.section && info.chord == own.info.chord),
                  "%s: host změnil tempo, tóninu nebo akordy v taktu %d", pair.c_str(), k);
            bool leads = false, visits_ = false;
            for (auto& x : o.notes) {
                const int ch = x.ch / 2;
                CHECK(x.beat > -.6f && x.beat < o.beats + .6f && x.dur > 0 && x.vel > 0 && x.vel <= 1.3f, "%s: nehratelná nota v taktu %d", pair.c_str(), k);
                if (ch > CPerc && ch <= CStab) {
                    // The band's last stroke still sounds on its own instrument when the guest takes the chair.
                    const int patch = x.guest || !same ? info.patch[ch] : own.info.patch[ch];
                    CHECK(patch >= 0, "%s: nota bez nástroje", pair.c_str());
                    if (patch >= 0 && (x.key < patches()[(size_t)patch].lo - .5f || x.key > patches()[(size_t)patch].hi + .5f)) ++(x.guest || same ? wrong : last_);
                }
                if (x.guest) { visits_ = true; if (ch == CCounter) leads = true; }
                else {
                    if (ch == CLead) leads = true;
                    // The band plays what it would play alone, it only leaves something out.
                    if (same) CHECK(std::any_of(own.notes.begin(), own.notes.end(), [&](auto& y) { return y.ch / 2 == ch && y.beat == x.beat && y.key == x.key; }),
                                    "%s: vedoucí kapela hraje v taktu %d něco jiného než sama", pair.c_str(), k);
                }
            }
            guests += visits_, tune += leads, silence += o.notes.empty();
            const double second = o.beats * 60 / o.bpm;
            if (visits_) { if (heard < 0) heard = at; longest = std::max(longest, at - gone), gone = at + second; }
            at += second, whole += second, stage += info.way == 'g' ? second : 0;
            const size_t way = ways.find(info.way);
            CHECK(way != std::string::npos, "%s: neznámá souhra v taktu %d", pair.c_str(), k);
            if (way != std::string::npos) ++played[way], ++here[way];
            // When the band stops for its soloist, somebody has to fill the break.
            holes += same && info.section != 'e' && covered(o) < (info.way == 'g' ? .2f : .3f) && covered(own) > .6f;
            float last = -9;
            const auto strikes = strikesOf(o);
            for (auto& x : strikes) {
                const float at = x.beat + x.ms * (float)o.bpm / 60000;
                CHECK(at >= last && x.strength > 0 && x.strength <= 1 && x.kind <= Strike::Tune, "%s: chybný úder pro kruh", pair.c_str());
                last = at;
                seen += x.guest;
            }
        }
        // Nobody waits for the second genre: it is there within the first moments and never gone for long.
        CHECK(guests >= 8 && heard >= 0 && heard < 16, "%s: host zazněl v %d taktech z %d, poprvé za %.0f s", pair.c_str(), guests, length, heard);
        late += heard > 8, gaps += longest > 34;
        const int bin = cast.share < .27f ? 0 : cast.share < .39f ? 1 : 2;
        ++songs[bin], asked[bin] += (int)(1000 * cast.share), given[bin] += (int)(1000 * stage / whole);
        ++pieces, bars += length, silent += silence, sung += tune, visited += guests, both += same;
        varied += std::count_if(here + 1, here + 8, [](int x) { return x >= 4; }) >= 3;
    });
    printf("  %d skladeb, melodie v %d %% taktů, host v %d %%, později než za 8 s %d, delší pauza %d\n", pieces.load(), 100 * sung / bars, 100 * visited / bars, late.load(), gaps.load());
    float share[3], stage[3];
    for (int b = 0; b < 3; ++b) share[b] = (float)asked[b] / 1000 / (float)std::max(1, songs[b].load()), stage[b] = (float)given[b] / 1000 / (float)std::max(1, songs[b].load());
    printf("  podíl a čas na pódiu:"); for (int b = 0; b < 3; ++b) printf("  %.2f %.2f", share[b], stage[b]);
    for (size_t w = 0; w < ways.size(); ++w) printf(w ? "  %c %.0f %%" : "\n  %c %.0f %%", ways[w], 100. * played[w] / bars);
    printf("\n");
    CHECK(silent * 200 < bars, "ticho v %d taktech z %d", silent.load(), bars.load());
    CHECK(wrong * 1000 < bars * 10, "mimo rozsah nástroje %d not", wrong.load());
    CHECK(last_ * 1000 < bars * 15, "v písničkách je mimo rozsah nástroje %d not", last_.load());         // with the last strokes from above
    CHECK(sung * 100 > bars * 65 && visited * 100 > bars * 60 && seen > bars, "málo melodie nebo hosta");
    CHECK(both * 2 > pieces, "jen v %d skladbách z %d jde kapelu porovnat s tím, co hraje sama", both.load(), pieces.load());
    CHECK(holes == 0, "%d pauz kapely zůstalo prázdných", holes.load());
    CHECK(late * 20 < pieces && gaps * 20 < pieces, "na hosta se čeká v %d skladbách a v %d chybí příliš dlouho", late.load(), gaps.load());
    // The slider means something: a bigger share has the stage for longer, never for more than its share says.
    for (int b = 0; b < 3; ++b) CHECK(stage[b] > .5f * share[b] && stage[b] < 1.1f * share[b], "host s podílem %.2f má pódium %.2f skladby", share[b], stage[b]);
    CHECK(stage[0] < stage[1] && stage[1] < stage[2], "větší podíl nedostal víc času");
    // They neither only take turns nor only play at once: every way has its place and none takes over.
    for (size_t w = 0; w < ways.size(); ++w) if (ways[w] == 'g' || ways[w] == 'c' || ways[w] == 'a' || ways[w] == 's' || ways[w] == 'u')
        CHECK(played[w] * 25 > bars && played[w] * 2 < bars, "souhra %c v %d taktech z %d", ways[w], played[w].load(), bars.load());
    CHECK(varied * 5 > pieces * 4, "jen %d skladeb z %d střídá aspoň tři způsoby souhry", varied.load(), pieces.load());
}

// With three genres the guests take over from one another inside the piece.
static bool sameMusic(const BarOut& a, const BarOut& b);
static void reliefs() {
    constexpr int kOld = ReplyGeneration;
    const int n = (int)styles().size() / 2;
    std::atomic<int> pieces{0}, waited{0}, missing{0}, strange{0}, left{0}, lost{0};
    spread(n, [&](int i) {
        Rng r(900 + (uint64_t)i);
        const int all = 2 * n, a = 2 * i, b = (a + 1 + r.i(all - 1)) % all, c = (a + 1 + r.i(all - 1)) % all;
        if (b == c) return;
        Settings s;
        s.styles = {{a, .45f}, {b, .3f}, {c, .25f}};
        Composer trio(1, kOld), again(1, kOld), lonely(1, kOld);
        trio.set(s), again.set(s);
        const uint64_t seed = trio.seedOf(0);
        const Cast first = castOf(s.styles, seed);
        trio.replay(seed, -1, FullIntro, 0, kOld), again.replay(seed, -1, FullIntro, 0, kOld);
        Settings alone;
        alone.styles = {{first.leader, 1.f}};
        lonely.set(alone), lonely.replay(seed, -1, FullIntro, 0, kOld);
        const std::string mix = styles()[(size_t)a].id + " + " + styles()[(size_t)b].id + " + " + styles()[(size_t)c].id;
        std::set<int> came;
        std::set<std::string> loaded;
        auto load = [&](int guest) { for (auto& x : Composer::banks(s, seed, kOld, trio.casting(guest))) loaded.insert(x); };
        load(first.guest);
        double at = 0, next = -1;
        int guest = first.guest, length = 1, metre = 4;
        for (int k = 0; k < length; ++k) {
            const BarOut o = trio.next();
            CHECK(sameMusic(o, again.next()), "%s: skladba se podruhé liší v taktu %d", mix.c_str(), k);
            length = o.info.pieceBars, metre = o.info.metre;
            CHECK(o.info.leader == first.leader && o.info.guest != first.leader && o.info.guest >= 0, "%s: v taktu %d vede někdo jiný", mix.c_str(), k);
            if (o.info.guest != guest) {
                CHECK(o.info.bar == 0 && at > 25, "%s: host se střídá uprostřed části v taktu %d", mix.c_str(), k);
                if (next < 0) next = at;
                guest = o.info.guest;
                load(guest);
            }
            for (auto& x : lonely.next().sets) loaded.insert(x.bank);                       // the band may bring somebody for a solo
            for (auto& x : o.sets) if (!x.bank.empty() && !loaded.count(x.bank)) ++strange;
            came.insert(guest);
            at += o.beats * 60 / o.bpm;
        }
        if (at < 100 || metre != 4) return;
        ++pieces, waited += (int)next, missing += came.size() < 2;
        // Without the third genre, taken away in the middle of the piece, the first guest stays to its end.
        Composer less(1, kOld);
        less.set(s), less.replay(seed, -1, FullIntro, 0, kOld);
        Settings two = s;
        std::erase_if(two.styles, [&](auto& x) { return x.first != first.leader && x.first != first.guest; });
        int bars = 0, heard = 0;
        for (int k = 0; k < length; ++k) {
            if (k == 9) less.set(two);
            const BarOut o = less.next();
            if (k > 9) left += o.info.guest != first.guest || o.info.leader != first.leader;
            if (k < length / 2) continue;
            ++bars, heard += std::any_of(o.notes.begin(), o.notes.end(), [](auto& n) { return n.guest; });
        }
        lost += heard * 3 < bars;
    });
    printf("  %d mixů tří žánrů, třetí přijde průměrně za %d s\n", pieces.load(), waited / std::max(1, pieces.load()));
    CHECK(pieces > 40 && missing == 0 && waited < 62 * pieces, "třetí žánr chybí v %d skladbách, průměrně se na něj čeká %d s", missing.load(), waited / std::max(1, pieces.load()));
    CHECK(strange == 0, "%d nástrojů, které se předem nenačetly", strange.load());
    CHECK(left == 0 && lost == 0, "po vyhození třetího žánru je v %d taktech jiný host a v %d skladbách se host odmlčel", left.load(), lost.load());
}

// Everybody at once, from the first bar to the last: one drummer, one bass player, nobody on somebody else's chair.
static void oneBand() {
    const int n = (int)styles().size();
    std::atomic<int> pieces{0}, bars{0}, full{0}, late{0}, long_{0}, wrong{0}, strange{0}, alone_{0}, drums[2]{}, kits{0};
    std::atomic<int64_t> rubbed{0}, sounding{0};
    spread(3 * n, [&](int i) {
        Rng r(700 + (uint64_t)i);
        const bool trio = i >= 2 * n;
        const int a = i % n, b = (a + 1 + r.i(n - 1)) % n, c = (a + 1 + r.i(n - 1)) % n, genres = trio && c != b ? 3 : 2;
        Settings s;
        s.styles = {{a, .6f}, {b, .4f}};
        if (genres == 3) s.styles = {{a, .4f}, {b, .33f}, {c, .27f}};
        Composer band(1), again(1);
        band.set(s), again.set(s);
        const uint64_t seed = (band.seedOf(0) & ~63ull) | (uint64_t)(i % 32);
        const Cast cast = castOf(s.styles, seed);
        band.replay(seed), again.replay(seed);
        std::string mix;
        for (auto& x : s.styles) mix += (mix.empty() ? "" : " + ") + styles()[(size_t)x.first].id;
        const auto loaded = Composer::banks(s, seed, CurrentGeneration);
        const int who[3] = {cast.leader, cast.guest, cast.third};
        const Style& home = scenes()[(size_t)cast.leader];
        int length = 1, away[3]{}, longest = 0, drummer = -1, here_ = 0;
        std::string bank[2 * ChanCount];
        for (int k = 0; k < length; ++k) {
            const BarOut o = band.next();
            CHECK(sameMusic(o, again.next()), "%s: skladba se podruhé liší v taktu %d", mix.c_str(), k);
            const Info& info = o.info;
            length = info.pieceBars;
            CHECK(info.way == 'b' && info.leader == cast.leader && info.guest == cast.guest && info.third == cast.third, "%s: v taktu %d hraje někdo jiný", mix.c_str(), k);
            CHECK(o.mix.bands == genres, "%s: v taktu %d má svou barvu zvuku %d žánrů", mix.c_str(), k, o.mix.bands);
            for (int x = 0; x < 5; ++x) {                      // the desk is somewhere between them
                float low = 99, high = -99;
                for (int g = 0; g < genres; ++g) low = std::min(low, o.mix.own[g].db[x]), high = std::max(high, o.mix.own[g].db[x]);
                CHECK(toneOf(o.mix).db[x] > low - .01f && toneOf(o.mix).db[x] < high + .01f, "%s: mixpult má barvu %d mimo oba žánry", mix.c_str(), x);
            }
            if (!k) CHECK(o.bpm > home.bpmLo * .95 && o.bpm < home.bpmHi * 1.05, "%s: tempo %.0f, které první žánr nezná", mix.c_str(), o.bpm);
            for (auto& x : o.sets) {
                bank[x.ch] = x.bank;
                // The first genre may bring somebody else for a solo, as when it plays alone. He is asked for in time.
                if (x.ch / 2 != CLead && !x.bank.empty() && std::find(loaded.begin(), loaded.end(), x.bank) == loaded.end()) ++strange;
            }
            bool here[3]{};
            int owner[ChanCount];
            std::fill(std::begin(owner), std::end(owner), -1);
            struct Tone { float from, to, key; int who, ch; };
            std::vector<Tone> tones;
            for (auto& x : o.notes) {
                const int ch = x.ch / 2;
                CHECK(x.beat > -.6f && x.beat < o.beats + .6f && x.dur > 0 && x.vel > 0 && x.vel <= 1.3f && x.guest < genres, "%s: nehratelná nota v taktu %d", mix.c_str(), k);
                here[x.guest] = true;
                if (ch == CVoice) continue;
                if (ch <= CCym) {
                    if (drummer < 0) drummer = x.guest;
                    CHECK(drummer == x.guest, "%s: v taktu %d bubnuje někdo jiný", mix.c_str(), k);
                }
                if (ch != CPerc) CHECK(owner[ch] < 0 || owner[ch] == x.guest, "%s: v taktu %d sedí dva na jedné židli (%d)", mix.c_str(), k, ch);
                owner[ch] = x.guest;
                if (ch < CBass || ch > CStab) continue;
                const int patch = info.patch[ch];
                CHECK(patch >= 0, "%s: nota bez nástroje", mix.c_str());
                // On its way to the next chord a bass may go two semitones lower than it likes to (parts.cpp).
                if (patch >= 0 && (x.key < patches()[(size_t)patch].lo - 2.5f || x.key > patches()[(size_t)patch].hi + 1.5f)) ++wrong;
                tones.push_back({x.beat, x.beat + x.dur, x.key, x.guest, ch});
            }
            for (auto& x : tones) {
                sounding += (int)(100 * (x.to - x.from));
                for (auto& y : tones) if (y.who < x.who && (std::abs((int)std::lround(x.key - y.key)) == 1 || std::abs((int)std::lround(x.key - y.key)) == 13))
                    rubbed += (int)(100 * std::max(0.f, std::min(x.to, y.to) - std::max(x.from, y.from)));
            }
            bool all = true;
            for (int g = 0; g < genres; ++g) {
                all &= here[g];
                away[g] = here[g] || info.section == 'e' ? 0 : away[g] + 1;
                longest = std::max(longest, away[g]);
            }
            if (k == 1 && !all) ++late;
            here_ += all, ++bars;
        }
        full += here_;
        ++pieces, long_ += longest > 6, alone_ += here_ * 10 < length * 8;
        // Whoever has more of the mix has the beat more often, as often as his share says (dealing).
        if (genres == 2 && drummer >= 0 && mannerOf(a).kit > -90 && mannerOf(b).kit > -90) ++kits, ++drums[who[drummer] == a ? 0 : 1];
    });
    printf("  %d mixů, všichni hrají v %.1f %% taktů, tření %.2f %%, bubnuje větší podíl %d a menší %d\n", pieces.load(), 100. * full / bars, 100. * (double)rubbed / (double)sounding, drums[0].load(), drums[1].load());
    CHECK(full * 100 > bars * 94 && late * 25 < pieces && long_ * 50 < pieces && alone_ * 50 < pieces, "žánr chybí: %d taktů z %d, na začátku %d, dlouho %d, většinou %d", bars - full, bars.load(), late.load(), long_.load(), alone_.load());
    CHECK(rubbed * 100 < sounding * 1, "žánry se o sebe třou v %.2f %% času", 100. * (double)rubbed / (double)sounding);
    CHECK(wrong * 1000 < bars && strange == 0, "mimo rozsah nástroje %d not, %d nástrojů se předem nenačetlo", wrong.load(), strange.load());
    CHECK(drums[0] * 100 > kits * 50 && drums[0] * 100 < kits * 72, "větší podíl bubnuje %dkrát, menší %dkrát", drums[0].load(), drums[1].load());
}

// Somebody comes or goes in the middle of a piece. The others play on.
static void comeAndGo() {
    const int n = (int)styles().size();
    std::atomic<int> silent{0}, ghosts{0}, waited{0}, cut{0}, strange{0};
    spread(n, [&](int i) {
        Rng r(1700 + (uint64_t)i);
        const int a = i, b = (a + 1 + r.i(n - 1)) % n, c = (a + 1 + r.i(n - 1)) % n;
        if (b == c) return;
        Settings three, two, one;
        three.styles = {{a, .4f}, {b, .35f}, {c, .25f}}, two.styles = {{a, .55f}, {b, .45f}}, one.styles = {{a, 1.f}};
        Composer band(3);
        band.set(one);
        std::set<std::string> loaded;
        auto play = [&](int bars, const Settings& s, bool first) {
            std::set<int> here;
            for (int k = 0; k < bars; ++k) {
                const BarOut o = band.next();
                for (auto& x : Composer::banks(s, o.info.seed, CurrentGeneration, band.casting(-1))) loaded.insert(x);
                for (auto& x : o.sets) strange += x.ch / 2 != CLead && !x.bank.empty() && !loaded.count(x.bank);
                silent += o.notes.empty() && o.info.section != 'e';
                for (auto& x : o.notes) {
                    const int genre = x.guest == 0 ? o.info.leader : x.guest == 1 ? o.info.guest : o.info.third;
                    here.insert(genre);
                    if (first || k) ghosts += std::none_of(s.styles.begin(), s.styles.end(), [&](auto& y) { return y.first == genre; });
                }
            }
            return here;
        };
        play(9, one, true);
        const int piece = band.next().info.piece;
        band.set(two);
        waited += play(2, two, true).size() < 2;
        band.set(three);
        waited += play(2, three, true).size() < 3;
        band.set(two);
        waited += play(3, two, true).size() < 2;
        band.set(one);
        play(3, one, true);
        cut += band.next().info.piece != piece;
    });
    CHECK(ghosts == 0, "vyhozený žánr hraje dál: %d not", ghosts.load());
    CHECK(waited * 20 < n && silent * 50 < n, "přidaný žánr se neozval hned v %d mixech, ticho v %d taktech", waited.load(), silent.load());
    CHECK(strange == 0, "%d nástrojů, které se předem nenačetly", strange.load());
    CHECK(cut * 6 < n, "změna výběru přerušila skladbu %dkrát", cut.load());
}

// They listen to one another. Before, everybody played his own part: the same pieces with both composers.
// The beats of a bar with words of a rapper in them, none of them = he does not rap here.
static std::vector<char> rapped(const BarOut& o) {
    std::vector<char> said;
    for (auto& x : o.notes) {
        const Block* b = x.ch / 2 == CVoice && x.singer >= 0 && !singers()[(size_t)x.singer].sings() ? singers()[(size_t)x.singer].block((int)std::lround(x.key)) : nullptr;
        for (int q = (int)std::ceil(x.from * 4 - .01f); b && (float)q / 4 < x.from + x.dur * x.stride; ++q) {
            const float at = x.beat + ((float)q / 4 - x.from) / x.stride;
            if (syllableAt(*b, q).strength > 0 && at > -.02f && at < o.beats - .02f) said.resize((size_t)std::ceil(o.beats)), said[(size_t)(at + .02f)] = 1;
        }
    }
    return said;
}
static void listening() {
    const int n = (int)styles().size();
    struct Sum { std::atomic<int64_t> strokes{0}, places{0}, bars{0}, wordy{0}, wordBeats{0}, quiet{0}, quietBeats{0}; } sum[2];
    auto raps = std::vector<int>();
    for (int i = 0; i < n; ++i) if (std::any_of(singers().begin(), singers().end(), [&](auto& s) { return !s.sings() && s.performs(styles()[(size_t)i].id, CurrentGeneration); })) raps.push_back(i);
    std::atomic<int> alone{0}, both{0};
    spread(n + (int)raps.size(), [&](int i) {
        Rng r(2700 + (uint64_t)i);
        const int a = i < n ? i : raps[(size_t)(i - n)], b = (a + 1 + r.i(n - 1)) % n;
        Settings s;
        s.styles = {{a, .5f}, {b, .5f}};
        for (int now = 0; now < 2; ++now) {
            Composer band(1);
            band.set(s);
            band.replay(band.seedOf(0) + (uint64_t)i * 64, -1, SkippedIntro, 0, now ? AccordGeneration : BandGeneration);
            for (int k = 0, length = 1; k < length; ++k) {
                const BarOut o = band.next();
                length = o.info.pieceBars;
                if (std::strchr("ioe", o.info.section)) continue;
                std::vector<std::pair<int, float>> strokes;        // of the players who have chords
                std::vector<float> places;                         // where anybody of the band strikes, the kick and the bass, too
                bool here[2]{};
                for (auto& x : o.notes) {
                    const int ch = x.ch / 2;
                    if (x.vel < .08f || !(ch == CKick || (ch >= CBass && ch <= CArp) || ch == CStab)) continue;
                    here[x.guest] = true;
                    if (std::none_of(places.begin(), places.end(), [&](float y) { return std::fabs(y - x.beat) < .07f; })) places.push_back(x.beat);
                    if (ch > CBass && std::none_of(strokes.begin(), strokes.end(), [&](auto& y) { return y.first == ch && std::fabs(y.second - x.beat) < .07f; })) strokes.push_back({ch, x.beat});
                }
                if (now) both += here[0] && here[1], ++alone;
                sum[now].strokes += (int64_t)strokes.size(), sum[now].places += (int64_t)places.size(), ++sum[now].bars;
                // Under words, and where he takes a breath.
                const auto said = rapped(o);
                if (said.empty() || std::strchr("bd", o.info.section)) continue;
                for (int beat = 0; beat < (int)o.beats; ++beat) {
                    const int64_t count = std::count_if(strokes.begin(), strokes.end(), [&](auto& x) { return x.second >= (float)beat - .04f && x.second < (float)beat + .96f; });
                    if (said[(size_t)beat]) sum[now].wordy += count, ++sum[now].wordBeats; else sum[now].quiet += count, ++sum[now].quietBeats;
                }
            }
        }
    });
    auto mean = [](const std::atomic<int64_t>& x, const std::atomic<int64_t>& of) { return (double)x / (double)std::max<int64_t>(1, of); };
    const double strokes[] = {mean(sum[0].strokes, sum[0].bars), mean(sum[1].strokes, sum[1].bars)}, places[] = {mean(sum[0].places, sum[0].bars), mean(sum[1].places, sum[1].bars)};
    const double under[] = {mean(sum[0].wordy, sum[0].wordBeats), mean(sum[1].wordy, sum[1].wordBeats)}, breath = mean(sum[1].quiet, sum[1].quietBeats);
    printf("  v taktu mixu je %.1f úderů (dřív %.1f) na %.1f místech (dřív %.1f), pod rapem %.2f na dobu (dřív %.2f) a mezi slovy %.2f\n", strokes[1], strokes[0], places[1], places[0], under[1], under[0], breath);
    CHECK(strokes[1] < .85 * strokes[0] && places[1] < .95 * places[0], "kapela se neposlouchá: %.1f úderů místo %.1f, na %.1f místech místo %.1f", strokes[1], strokes[0], places[1], places[0]);
    CHECK(under[1] < .75 * under[0] && under[1] < .95 * breath, "pod rapem hraje kapela %.2f úderu na dobu místo %.2f, mezi slovy %.2f", under[1], under[0], breath);
    CHECK(both * 100 > alone * 90, "jen v %d taktech z %d hrají v kapele oba žánry", both.load(), alone.load());

    // The feet of a metal drummer run in the gaps. Under a line without a breath they would run it over.
    std::atomic<int> lines{0}, over{0}, free{0};
    spread(12, [&](int i) {
        static constexpr const char* heavy[] = {"metal", "deathmetal", "metalcore"};
        Composer band(1);
        band.set(mixOf({{heavy[i % 3], .5f}, {"rap", .5f}}));
        band.replay(band.seedOf(0) + (uint64_t)i * 64, -1, FullIntro, 0, AccordGeneration);
        for (int k = 0, length = 1; k < length; ++k) {
            const BarOut o = band.next();
            length = o.info.pieceBars;
            if (std::strchr("bd", o.info.section)) continue;
            const auto said = rapped(o);
            const bool runs = (double)std::count_if(o.notes.begin(), o.notes.end(), [](auto& x) { return x.ch / 2 == CKick; }) > 3.8 * o.beats * 60 / o.bpm;
            if (said.empty()) free += runs; else if (std::all_of(said.begin(), said.end(), [](char x) { return x; })) ++lines, over += runs;
        }
    });
    CHECK(lines > 100 && over * 50 < lines && free > 0, "dvojkopák běží v %d z %d taktů plných slov, beze slov v %d", over.load(), lines.load(), free.load());
}

// What a share does: how loud somebody is, whose rhythm it is, and all of it at once under a finger.
static void sharing() {
    CHECK(tiltOf(.5f, 1) == 0 && std::fabs(tiltOf(1 / 3.f, 2)) < .01f, "stejné podíly nejsou stejně hlasité");
    for (int others = 1; others < 3; ++others) for (float x = .05f; x < .94f; x += .05f) CHECK(tiltOf(x + .05f, others) > tiltOf(x, others), "větší podíl není hlasitější");
    CHECK(tiltOf(.8f, 1) - tiltOf(.2f, 1) > 8 && tiltOf(.6f, 1) - tiltOf(.4f, 1) > 2, "podíl není slyšet");

    // The same people and the same piece, and nothing but the shares is different.
    Settings even = mixOf({{"metal", .5f}, {"rap", .5f}}), more = mixOf({{"metal", .8f}, {"rap", .2f}});
    constexpr int rate = 24000, tick = rate / 20;                  // 50 ms
    auto run = [&](const Settings* lean, const Settings* wish, int at, int ticks) {
        Engine e(reader(), rate, 5);
        e.set(even);
        std::vector<float> out((size_t)(2 * tick * ticks));
        for (int k = 0; k < ticks; ++k) {
            if (k == at && lean) e.lean(lean->styles);
            if (k == at && wish) e.set(*wish, 1);
            e.render(out.data() + 2 * tick * k, tick);
        }
        return out;
    };
    constexpr int at = 160, ticks = 340;
    std::vector<float> still, same, moved, sent, both;
    std::vector<std::pair<std::vector<float>*, std::function<std::vector<float>()>>> jobs = {
        {&still, [&] { return run(nullptr, nullptr, at, ticks); }}, {&same, [&] { return run(&even, nullptr, at, ticks); }}, {&moved, [&] { return run(&more, nullptr, at, ticks); }},
        {&sent, [&] { return run(nullptr, &more, at, ticks); }}, {&both, [&] { return run(&more, &more, at, ticks); }}};
    spread((int)jobs.size(), [&](int i) { *jobs[(size_t)i].first = jobs[(size_t)i].second(); });
    // The difference of two of them in decibels against the music.
    auto apart = [&](const std::vector<float>& x, const std::vector<float>& y, int from, int to) {
        double gap = 1e-12, all = 1e-12;
        for (size_t i = (size_t)(2 * tick * from); i < (size_t)(2 * tick * to); ++i) gap += (x[i] - y[i]) * (x[i] - y[i]), all += x[i] * x[i];
        return 10 * std::log10(gap / all);
    };
    CHECK(still == same, "podíly, které už platí, změnily zvuk");
    CHECK(std::equal(still.begin(), still.begin() + 2 * tick * at, moved.begin()), "posun podílů je slyšet dřív, než přišel");
    CHECK(apart(still, moved, at + 2, at + 6) > -16, "posun podílů není hned slyšet: %.1f dB", apart(still, moved, at + 2, at + 6));
    CHECK(apart(still, sent, at, at + 4) < -40, "nové podíly bez prstu se ozvaly uprostřed taktu");
    CHECK(apart(sent, both, ticks - 60, ticks) < -30, "po posunu prstem hraje kapela jinak hlasitě než bez něj: %.1f dB", apart(sent, both, ticks - 60, ticks));
}

static void duets() { turns(); dealing(); oneBand(); listening(); sharing(); comeAndGo(); visits(); reliefs(); }
