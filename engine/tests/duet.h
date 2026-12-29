// One genre leads a piece with its whole band, another one visits it (duet.cpp).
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
    // Whoever has just been asked for leads the next piece, and a new largest share asks for the lead.
    Composer c(9);
    Settings alone;
    alone.styles = {{reggae, 1.f}};
    c.set(alone);
    c.next();
    c.set(two(.5f));
    c.skip();
    CHECK(c.next().info.leader == bossa, "přidaný žánr nevede");
    CHECK(!c.turnsOver(two(.45f)) && c.turnsOver(two(.55f)) && !c.turnsOver(two(.5f)), "vedení se nemění podle největšího podílu");
    const auto before = c.next().info;
    c.set(two(.4f));
    const auto after = c.next().info;
    CHECK(after.piece == before.piece && after.pieceBar == before.pieceBar + 1 && after.leader == bossa && after.guest == reggae, "drobná změna podílu přerušila skladbu");
    c.set(two(.7f));
    c.skip();
    CHECK(c.next().info.leader == reggae, "největší podíl nevede");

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
    const int n = (int)styles().size();
    const std::string ways = "-casftu";                        // rests, colours, answers, shadows, is in front, trades, plays along
    std::atomic<int> pieces{0}, bars{0}, silent{0}, sung{0}, visited{0}, wrong{0}, both{0}, seen{0}, holes{0}, varied{0}, played[7]{};
    spread(2 * n, [&](int i) {
        Rng r(500 + (uint64_t)i);
        const int a = i % n, b = (a + 1 + r.i(n - 1)) % n;
        Settings s, solo;
        s.styles = {{a, r.range(.3f, .7f)}, {b, .5f}};
        Composer duo(1), lonely(1);
        duo.set(s);
        const uint64_t seed = duo.seedOf(0);
        const Cast cast = castOf(s.styles, seed);
        solo.styles = {{cast.leader, 1.f}};
        lonely.set(solo);
        duo.replay(seed), lonely.replay(seed);
        const std::string pair = styles()[(size_t)cast.leader].id + " + " + styles()[(size_t)cast.guest].id;
        BarOut o = duo.next(), own = lonely.next();
        const bool same = o.info.metre == own.info.metre;      // the guest may not know the metre
        int guests = 0, tune = 0, silence = 0, length = o.info.pieceBars, here[7]{};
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
                    const int patch = info.patch[ch];
                    CHECK(patch >= 0, "%s: nota bez nástroje", pair.c_str());
                    if (patch >= 0 && (x.key < patches()[(size_t)patch].lo - .5f || x.key > patches()[(size_t)patch].hi + .5f)) ++wrong;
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
            const size_t way = ways.find(info.way);
            CHECK(way != std::string::npos, "%s: neznámá souhra v taktu %d", pair.c_str(), k);
            if (way != std::string::npos) ++played[way], ++here[way];
            // When the band stops for its soloist, somebody has to fill the break.
            holes += same && info.section != 'e' && covered(o) < .3f && covered(own) > .6f;
            float last = -9;
            const auto strikes = strikesOf(o);
            for (auto& x : strikes) {
                const float at = x.beat + x.ms * (float)o.bpm / 60000;
                CHECK(at >= last && x.strength > 0 && x.strength <= 1 && x.kind <= Strike::Tune, "%s: chybný úder pro kruh", pair.c_str());
                last = at;
                seen += x.guest;
            }
        }
        CHECK(guests >= 8, "%s: host zazněl jen v %d taktech z %d", pair.c_str(), guests, length);
        ++pieces, bars += length, silent += silence, sung += tune, visited += guests, both += same;
        varied += std::count_if(here + 1, here + 7, [](int x) { return x >= 4; }) >= 3;
    });
    printf("  %d skladeb, melodie v %d %% taktů, host v %d %%\n", pieces.load(), 100 * sung / bars, 100 * visited / bars);
    CHECK(silent * 200 < bars, "ticho v %d taktech z %d", silent.load(), bars.load());
    CHECK(wrong * 1000 < bars * 10, "mimo rozsah nástroje %d not", wrong.load());
    CHECK(sung * 100 > bars * 65 && visited * 100 > bars * 60 && both * 10 > pieces * 8 && seen > bars, "málo melodie nebo hosta");
    CHECK(holes == 0, "%d pauz kapely zůstalo prázdných", holes.load());
    // They neither only take turns nor only play at once: every way has its place and none takes over.
    for (size_t w = 0; w < ways.size(); ++w) CHECK(played[w] * 25 > bars && played[w] * 5 < bars * 2, "souhra %c v %d taktech z %d", ways[w], played[w].load(), bars.load());
    CHECK(varied * 5 > pieces * 4, "jen %d skladeb z %d střídá aspoň tři způsoby souhry", varied.load(), pieces.load());
}

static void duets() { turns(); visits(); }
