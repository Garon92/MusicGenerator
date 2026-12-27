// Names for the pieces, so that a favourite can be found again.
#include <cstring>

#include "compose.h"

namespace mg {
namespace {
struct Noun { const char* cs; int g; const char* en; };          // 0 masculine, 1 feminine, 2 neuter
struct Adj { const char* cs; bool soft; const char* en; };       // soft ones have the same ending in every gender
const Noun kNouns[] = {
    {"déšť", 0, "rain"}, {"vlak", 0, "train"}, {"kompas", 0, "compass"}, {"ostrov", 0, "island"}, {"horizont", 0, "horizon"}, {"signál", 0, "signal"}, {"stín", 0, "shadow"}, {"oheň", 0, "fire"}, {"kruh", 0, "circle"},
    {"přístav", 0, "harbour"}, {"příběh", 0, "story"}, {"pohyb", 0, "motion"}, {"motýl", 0, "butterfly"}, {"dopis", 0, "letter"}, {"let", 0, "flight"}, {"kout", 0, "corner"}, {"maják", 0, "lighthouse"}, {"oblak", 0, "cloud"},
    {"tramvaj", 1, "tram"}, {"ulice", 1, "street"}, {"vlna", 1, "wave"}, {"zahrada", 1, "garden"}, {"řeka", 1, "river"}, {"hvězda", 1, "star"}, {"cesta", 1, "road"}, {"mlha", 1, "mist"}, {"obloha", 1, "sky"}, {"střecha", 1, "rooftop"},
    {"noc", 1, "night"}, {"galerie", 1, "gallery"}, {"stanice", 1, "station"}, {"vzpomínka", 1, "memory"}, {"křižovatka", 1, "crossroads"}, {"laguna", 1, "lagoon"}, {"kometa", 1, "comet"}, {"půlnoc", 1, "midnight"},
    {"ráno", 2, "morning"}, {"město", 2, "city"}, {"světlo", 2, "light"}, {"okno", 2, "window"}, {"moře", 2, "sea"}, {"ticho", 2, "silence"}, {"údolí", 2, "valley"}, {"zrcadlo", 2, "mirror"}, {"léto", 2, "summer"}, {"nebe", 2, "heaven"},
    {"pouto", 2, "bond"}, {"nábřeží", 2, "riverside"}, {"tajemství", 2, "secret"}, {"jezero", 2, "lake"}};
const Adj kBright[] = {{"slunečn", false, "Sunny"}, {"zlat", false, "Golden"}, {"modr", false, "Blue"}, {"jasn", false, "Bright"}, {"tepl", false, "Warm"}, {"medov", false, "Honey"}, {"zelen", false, "Green"}, {"voln", false, "Open"}, {"bíl", false, "White"}, {"průzračn", false, "Clear"}, {"barevn", false, "Colourful"}, {"hrav", false, "Playful"}};
const Adj kCalm[] = {{"tich", false, "Quiet"}, {"vzdálen", false, "Distant"}, {"pomal", false, "Slow"}, {"měkk", false, "Soft"}, {"skleněn", false, "Glass"}, {"stříbrn", false, "Silver"}, {"mlžn", false, "Misty"}, {"zasněn", false, "Dreamy"}, {"vlah", false, "Mild"}, {"ranní", true, "Early"}, {"podzimní", true, "Autumn"}, {"večerní", true, "Evening"}};
const Adj kDark[] = {{"noční", true, "Night"}, {"temn", false, "Dark"}, {"čern", false, "Black"}, {"ocelov", false, "Steel"}, {"ztracen", false, "Lost"}, {"opuštěn", false, "Abandoned"}, {"ledov", false, "Icy"}, {"hlubok", false, "Deep"}, {"neznám", false, "Unknown"}, {"zimní", true, "Winter"}, {"půlnoční", true, "Midnight"}, {"prázdn", false, "Empty"}};
const Adj kWild[] = {{"neonov", false, "Neon"}, {"elektrick", false, "Electric"}, {"divok", false, "Wild"}, {"rychl", false, "Fast"}, {"žhav", false, "Burning"}, {"rozjet", false, "Runaway"}, {"nekonečn", false, "Endless"}, {"magnetick", false, "Magnetic"}, {"ohniv", false, "Fiery"}, {"rubínov", false, "Ruby"}, {"zběsil", false, "Frantic"}, {"kosmick", false, "Cosmic"}};
}  // namespace

std::string makeTitle(uint64_t seed, float valence, float energy, bool english) {
    Rng r(combine(seed, 77));
    const Adj* set = valence < 0.38f ? kDark : (energy > 0.66f && r.chance(0.6f) ? kWild : (valence > 0.6f ? kBright : kCalm));
    if (r.chance(0.2f)) set = kCalm;
    int noun = r.i((int)std::size(kNouns));
    const Adj& a = set[r.i(12)];
    // No "night night", and no name of a well-known song.
    auto clumsy = [&](const Noun& n) { bool night = std::strstr(n.cs, "noc"); return std::strncmp(a.cs, n.cs, 2) == 0 || (night && (std::strncmp(a.cs, "tich", 4) == 0 || a.soft)); };
    while (clumsy(kNouns[noun])) noun = r.i((int)std::size(kNouns));
    const Noun& n = kNouns[noun];
    if (english) return std::string(a.en) + " " + n.en;
    std::string s = a.cs;
    if (!a.soft) s += n.g == 0 ? "ý" : (n.g == 1 ? "á" : "é");
    static const std::pair<const char*, const char*> up[] = {{"č", "Č"}, {"ž", "Ž"}, {"š", "Š"}, {"ř", "Ř"}};
    for (auto& [lo, hi] : up) if (s.rfind(lo, 0) == 0) return hi + s.substr(2) + " " + n.cs;
    if (s[0] >= 'a' && s[0] <= 'z') s[0] = (char)(s[0] - 32);
    return s + " " + n.cs;
}
}  // namespace mg
