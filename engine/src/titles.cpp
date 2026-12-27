// Names for the pieces, so that a favourite can be found again.
#include "compose.h"

namespace mg {
std::string makeTitle(uint64_t seed, float valence, float energy) {
    Rng r(combine(seed, 77));
    struct Noun { const char* w; int g; };  // 0 masculine, 1 feminine, 2 neuter
    static const Noun nouns[] = {{"déšť", 0}, {"vlak", 0}, {"kompas", 0}, {"ostrov", 0}, {"horizont", 0}, {"signál", 0}, {"stín", 0}, {"oheň", 0}, {"kruh", 0}, {"přístav", 0}, {"příběh", 0}, {"pohyb", 0}, {"motýl", 0}, {"dopis", 0}, {"let", 0}, {"kout", 0}, {"maják", 0}, {"oblak", 0},
                                 {"tramvaj", 1}, {"ulice", 1}, {"vlna", 1}, {"zahrada", 1}, {"řeka", 1}, {"hvězda", 1}, {"cesta", 1}, {"mlha", 1}, {"obloha", 1}, {"střecha", 1}, {"noc", 1}, {"galerie", 1}, {"stanice", 1}, {"vzpomínka", 1}, {"křižovatka", 1}, {"laguna", 1}, {"kometa", 1}, {"půlnoc", 1},
                                 {"ráno", 2}, {"město", 2}, {"světlo", 2}, {"okno", 2}, {"moře", 2}, {"ticho", 2}, {"údolí", 2}, {"zrcadlo", 2}, {"léto", 2}, {"nebe", 2}, {"pouto", 2}, {"nábřeží", 2}, {"tajemství", 2}, {"jezero", 2}};
    static const char* bright[] = {"slunečn", "zlat", "modr", "jasn", "tepl", "medov", "zelen", "voln", "bíl", "průzračn", "barevn", "hrav"};
    static const char* calm[] = {"tich", "vzdálen", "pomal", "měkk", "skleněn", "stříbrn", "mlžn", "zasněn", "vlahé", "ranní", "podzimní", "večerní"};
    static const char* dark[] = {"noční", "temn", "čern", "ocelov", "ztracen", "opuštěn", "ledov", "hlubok", "neznám", "zimní", "půlnoční", "prázdn"};
    static const char* wild[] = {"neonov", "elektrick", "divok", "rychl", "žhav", "rozjet", "nekonečn", "magnetick", "ohniv", "rubínov", "zběsil", "kosmick"};
    const char* const* set = valence < 0.38f ? dark : (energy > 0.66f && r.chance(0.6f) ? wild : (valence > 0.6f ? bright : calm));
    if (r.chance(0.2f)) set = calm;
    const Noun& n = nouns[r.i((int)std::size(nouns))];
    std::string a = set[r.i(12)];
    auto ends = [&](const char* s) { std::string t = s; return a.size() >= t.size() && a.compare(a.size() - t.size(), t.size(), t) == 0; };
    if (!ends("ní") || ends("hlubok")) {
        if (ends("é")) a = a.substr(0, a.size() - 2);
        a += n.g == 0 ? "ý" : (n.g == 1 ? "á" : "é");
    }
    static const std::pair<const char*, const char*> up[] = {{"č", "Č"}, {"ž", "Ž"}, {"š", "Š"}, {"ř", "Ř"}};
    for (auto& [lo, hi] : up) if (a.rfind(lo, 0) == 0) return hi + a.substr(2) + " " + n.w;
    if (a[0] >= 'a' && a[0] <= 'z') a[0] = (char)(a[0] - 32);
    return a + " " + n.w;
}
}  // namespace mg
