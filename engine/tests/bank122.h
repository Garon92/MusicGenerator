// Compare the rendered attacks and tails, not just the velocity metadata.
static void testBank122() {
    using namespace sampleTests;
    auto load = [](const char* name) {
        auto b = decodeBank(name, reader()(std::string(name) + ".mgi"));
        CHECK(b, "nelze načíst %s", name);
        return b;
    };
    auto spic = load("strings_spic"), strings = load("strings"), guitar = load("gtr_di");
    auto nylon = load("gtr_nylon");
    auto bass = load("bass_finger"), kit = load("kit_rock");
    if (!spic || !strings || !guitar || !bass || !kit) return;
    auto edge = [](const Audio& x) {
        double e = 0;
        for (size_t i = 1; i < x.size()/2; ++i) {
            double diff = x[i] - x[i-1];
            e += diff*diff;
        }
        return std::sqrt(e / (x.size()/2)) / std::max(1e-8, rms(x));
    };
    for (int sr : {44100, 48000}) {
        // A late spiccato recording should speak during a short gesture.
        Player shortBow{spic, patches()[patchIndex("strings_spic")], sr};
        int slow = 0, helped = 0;
        for (auto& z : spic->zones) {
            if (z.onset < spic->sr * .080f || z.root < 40 || z.root > 84) continue;
            auto hit = [&]() {
                Voice v = shortBow.note((int)std::lround(z.root), (z.velLo+z.velHi)/2, z.rr, 0, 90);
                return rms(shortBow.render(v, 75));
            };
            const auto aligned = hit();
            const auto offset = z.onset;
            z.onset = 0;
            const auto raw = hit();
            z.onset = offset;
            helped += aligned > raw * 1.25;
            ++slow;
        }
        CHECK(slow >= 3 && helped * 4 >= slow * 3, "spiccato %d Hz, jen %d z %d opožděných nástupů opraveno", sr, helped, slow);

        // A held crescendo ending in the hard layer should start in the
        // soft one, even when velocity alone would only play a hard take.
        Player section{strings, patches()[patchIndex("strings")], sr};
        auto swell = [&]() {
            Note note;
            note.key = 62;
            note.vel = 88/127.f;
            note.swell = .5f;
            note.gate = sr;
            Voice v;
            v.start(note, section.patch, strings, 0, 0, (float)sr, 123);
            auto first = section.render(v, 230);
            section.render(v, 570);
            return std::pair{first, section.render(v, 190)};
        };
        auto normal = swell();
        auto zones = strings->zones;
        for (auto& z : strings->zones) if (z.velHi < 88) z.gain = 0;
        auto solo = swell();
        strings->zones.swap(zones);
        CHECK(rms(normal.first, solo.first) > .3 * rms(normal.first) && normal.second == solo.second,
              "smyčce %d Hz, chybí proměna barvy během tahu", sr);

        Player amp{guitar, patches()[patchIndex("gtr_dist")], sr};
        auto palm = [&](float amount) {
            auto v = amp.note(43, 89, 0, amount);
            auto attack = amp.render(v, 20);
            amp.render(v, 110);
            return std::pair{rms(attack), rms(amp.render(v, 50))};
        };
        auto light = palm(.3f), tight = palm(.9f);
        CHECK(tight.first > .6 * light.first && tight.second < .25 * light.second,
              "kytara %d Hz, ruka ztratila úhoz nebo nezastavila strunu", sr);

        // Play the same recorded string with the pad of the thumb
        // and with a nail. Measure the attack at equal velocity.
        if (nylon) {
            Player flamenco{nylon, patches()[patchIndex("gtr_nylon")], sr};
            auto pluck = [&](float amount) {
                Note n;
                n.key = 64;
                n.vel = .74f;
                n.gate = sr;
                n.nail = amount;
                Voice v;
                v.start(n, flamenco.patch, nylon, 0, 0, (float)sr, 123);
                return flamenco.render(v, 42);
            };
            CHECK(edge(pluck(.8f)) > edge(pluck(.2f)) * 1.1,
                  "nylon %d Hz, nevýrazný rozdíl mezi palcem a nehtem", sr);
        }

        Player finger{bass, patches()[patchIndex("bass_finger")], sr};
        Player pick{bass, patches()[patchIndex("bass_pick")], sr};
        for (int key : {32, 38, 42}) {
            auto a = finger.note(key, 85), b = pick.note(key, 85);
            const auto plucked = finger.render(a, 22), picked = pick.render(b, 22);
            CHECK(edge(picked) > edge(plucked) * 1.12, "basa %d Hz, tón %d, nevýrazný začátek trsátka", sr, key);
            auto body = pick.render(b, 120);
            CHECK(std::equal(body.begin(), body.begin()+body.size()/2, body.begin()+body.size()/2),
                  "basa %d Hz, mono stopa se mezi kanály liší", sr);
        }

        // Keep the exact same PCM, changing only the kit treatment.
        Player rock{kit, patches()[patchIndex("drums")], sr};
        auto kick = [&](int turn) {
            auto v = rock.note(36, 84, turn);
            auto attack = rock.render(v, 20);
            rock.render(v, 20);
            return std::pair{edge(attack), rock.render(v, 110)};
        };
        double attack = 0, unprocessed = 0;
        for (int turn = 0; turn < 4; ++turn) {
            auto punch = kick(turn);
            kit->name = "kit_jazz";
            auto dry = kick(turn);
            kit->name = "kit_rock";
            attack += punch.first;
            unprocessed += dry.first;
            CHECK(punch.second == dry.second, "kopák %d Hz, změna dozvuku", sr);
        }
        CHECK(attack > unprocessed * 1.08, "kopák %d Hz, slabý nástup", sr);
    }
}
