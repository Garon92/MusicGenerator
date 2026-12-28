# Co hráči skutečně zahráli

[Srovnání po žánrech v TSV](performance122.tsv) · [Změny frázování](phrasing122.md) · [Předem popsané záměry stylů](../../tools/fidelity/traits.tsv)

## Co se změnilo

V každé verzi jsme prošli 15 000 skladeb a v nich 918 812 taktů částí A, B a dropů. Hlavní hlas v těchto částech zahrál 2 823 814 tónů v původní verzi a 2 756 073 v kandidátovi. **Ve výsledných notách ubylo dlouhých půltónových souzvuků s melodií. Četnost návratů melodie zůstala v průměru téměř stejná.** Každý vyhodnotitelný styl má v následující tabulce stejnou váhu.

| Pozorování | Stylů | 1.21 | Kandidát 1.22 |
|---|---:|---:|---:|
| Tóny melodie překryté sousedním půltónem aspoň 125 ms | 150 | 0,309 % | 0,124 % |
| Tóny melodie zdvojené jiným partem ve stejné výšce aspoň 125 ms | 150 | 21,083 % | 20,687 % |
| Silné tóny mimo aktuální akord | 146 | 8,366 % | 8,298 % |
| Návrat melodického začátku | 145 | 70,404 % | 70,403 % |
| Návrat melodického začátku s obměnou | 145 | 59,175 % | 58,655 % |
| Návrat úvodního rytmu kopáku, basy a nízké kytary | 120 | 94,734 % | 94,766 % |
| Návrat stejného úvodního rytmu s obměnou druhé půlky taktu | 120 | 40,887 % | 41,233 % |
| Rozdíl počtu aktivních partů na takt mezi B či dropem a A | 144 | +0,831 | +0,802 |

### Co poslechnout

- **Techno a drum & bass.** V obou verzích se ani v jedné ze 100 skladeb od každého stylu neozvala flétna ani syntetická píšťala z banky. Techno mělo čtvrťový kopák ve všech 8 192 hlavních taktech. V drum & bass klesl podíl taktů s hlavním melodickým hlasem z 50,00 na 12,25 %. Ve všech 9 136 sledovaných taktech byla přítomná stejná základní vazba kopáku a virblu. Sama žánr neurčuje. Splnilo ji i 3 151 z 6 352 taktů nového nu metalu. Žádná dvojice skladeb drum & bass neměla dost srovnatelných melodických frází pro měření návratů.
- **Nu metal.** Kopák, basa a kytara měly aspoň dvě společné mezidoby v průměru v 49,37 % taktů před změnou a ve 100 % po ní. Hlavní motiv převzal nízký riff. Obměněné rytmické návraty vzrostly z 55,94 na **88,97 %**, obměněné návraty melodického hlasu přitom klesly z 63,50 na 4,50 %. Při poslechu je důležité, zda odpověď kytary i tak stačí udržet vývoj celé skladby.
- **Jungle.** Rytmická vazba sledovaná u drum & bass se objevila ve 3 256 ze 7 520 taktů oproti původním 4 700. Podíl obměněných rytmických návratů stoupl ze 49,40 na 69,25 % u 76 dvojic skladeb, kde šel měřit.
- **Grunge a hard rock.** Zdvojení melodie v unisonu vzrostlo o 9,02 a 8,27 procentního bodu. V disku naopak kleslo o 23,43 bodu. V klasické kytaře poklesly dlouhé půltóny z 2,70 na 0,15 %.
- **Baroko a lo-fi.** Obměněné návraty stouply u baroka z 68,92 na 72,46 %, u lo-fi klesly z 63,12 na 53,99 %. V popu je změna malá, z 65,55 na 65,33 %. Popová balada má častěji malý buben na 2 a 4, z 42,46 na 57,78 % taktů.

## Jak číst tabulku

Každá verze zahrála 100 celých skladeb na každý ze 150 samostatných žánrů. Stejné dvojice začínají stejným náhodným semenem z řady `73070011 + 10007 × i` pro `i = 0…99`. Tato řada se liší od vývojových skladeb v `sections.cpp`. Čteme výsledné noty po aranžmá a úpravách jednotlivých hráčů, před syntézou. Z údajů nelze ověřit zvukovou barvu, slyšitelnost v mixu ani rozpoznání žánru člověkem.

Sloupce `_121` a `_122` patří původní verzi a kandidátovi. U podílů nejdřív počítáme procenta v každé skladbě, potom průměr přes dvojice, kde obě verze mají potřebné události. Sloupce s `N` dávají jejich počet. Prázdné pole znamená chybějící měření. Nula znamená, že jev ve sledované skupině nenastal. Kromě obsazení a tvaru celé skladby bereme hlavní části A, B a drop. Výsledky slouží k hledání míst pro poslech. Úmyslné zdvojení melodie, opakování tanečního rytmu nebo průchodný tón mohou být žádoucí.

### Rytmus

Přiřazujeme úhozy o síle aspoň 0,45 na nejbližší šestnáctinu ve 4/4 po aplikaci swingu. `fourN` udává počet použitelných dvojic. `anchor` vybírá pro konkrétní žánr jeden znak podle [profilů stylů](traits.md) nebo konkrétnější varianty v [přehledu pravidel](../../tools/fidelity/ear-report.py). Každý údaj vyjadřuje procento taktů. U stylů bez vhodného jednoduchého pravidla je `anchor` prázdný.

Znak byl vybraný u 105 stylů. U 41 sledujeme druhou a čtvrtou dobu, u 19 čtvrťový kopák, u 18 lomený rytmus, u 13 nepřítomnost soupravy a u 7 perkuse na samostatném kanálu. Další dva sledují vazbu drum & bass, dva basu mimo dobu a po jednom sledujeme poloviční tempo virblu, dembow a souhru nízké kytary s rytmikou. Četnost vybraného znaku vzrostla u 10 stylů a u 95 se při přesnosti tabulky nezměnila. Zbývajících 45 žánrů vyžaduje jinou zkoušku.

| Sloupec nebo znak | Pozorování v jednom taktu |
|---|---|
| `floor` | Kopák na všech čtyřech dobách, případně i další údery. |
| `back` | Malý buben na 2 a 4. |
| `half` | Ze čtyř celých dob je malý buben jen na 3. |
| `broken` | Kopák mimo dobu, malý buben a chybějící kopák aspoň na jedné celé době. |
| `dnb` | Kopák na 1 a mezi 3 a 4, malý buben na 2 a 4, bez čtyř souvislých čtvrťových kopáků. Ověřuje jednu variantu. |
| `dembow` | Čtvrťový kopák, malý buben na 4., 7., 12. a 15. šestnáctině. |
| `lock` | Nejméně dvě společné mezidoby kopáku, basy a doprovodné kytary do MIDI 54. |
| `offbass` | Aspoň jeden basový úhoz mimo celou dobu. |
| `leadPct`, `bassPct`, `kitsPct`, `percsPct` | V libovolném metru a bez prahu síly aspoň jedna nota příslušného partu. Souprava zahrnuje kopák, malý buben, hi-hat a činely. Zvláštní perkuse mají samostatný kanál. `noKit` vyjadřuje podíl taktů bez soupravy. |

### Melodie, riff a návrat

- `unisonPct` a `semitonePct` sledují, kolik tónů hlavního hlasu se s jiným tónovým partem včetně protihlasu překrývá ve stejné výšce nebo o půltón vedle nejméně 125 ms. Počítáme i přeznění přes takt a posun nástupu hráčem. Každý tón započítáme pro daný interval nejvýše jednou. Měříme zapsanou délku bez dozvuku nástroje.
- `outsidePct` sleduje tóny mimo aktuální akord mezi notami melodie o síle aspoň 0,55 a délce aspoň 0,375 čtvrťové doby, které začínají nejvýše 0,08 doby od čtvrťové mřížky. Třeba tercii nad otevřenou kvintou může hrát sólista záměrně.
- `returnPct` sleduje dvojtaktí s nejméně čtyřmi nástupy melodie, v jejichž úvodu se mění výška. Při souzvuku na stejné šestnáctině bereme nejvyšší tón. Hledáme stejný rytmus a směr intervalů prvních čtyř nástupů v dřívějším dvojtaktí stejného typu části vzdáleném nejméně čtyři takty. `variedPct` navíc vyžaduje změnu rytmu nebo velikosti některého intervalu v celém dvojtaktí. Obě procenta jsou ze všech dvojtaktí s předchozím srovnatelným úsekem. Stejnou transpozici celého motivu za obměnu nepočítáme.
- `riffPct` sleduje návrat společného rytmu kopáku, basy a nízké doprovodné kytary v první polovině 4/4 taktu. Každý part se musí shodovat zvlášť. Ve druhé polovině se alespoň jeden musí lišit pro `riffVariedPct`. Porovnávají se takty stejného typu části s odstupem aspoň čtyř taktů, nejméně dvěma kopáky a aspoň třemi různými nástupy basy nebo nízké kytary. Samotné ticho v první polovině není návrat.
- `distinct` udává počet různých transpozičně nezávislých otisků prvního vhodného melodického dvojtaktí přes `phrasesN` skladeb. `forms` je počet různých pořadí a délek částí přes všech 100 skladeb.

### Obsazení a kontrast

- `partLift` je rozdíl průměrného počtu aktivních partů na takt v B a dropu oproti A. `attackLift` sleduje obdobný rozdíl v součtu čtverců síly úhozů násobených trváním omezeným na 0,6 čtvrťové doby a přepočteným na jednu dobu. Vyjadřuje hustotu a důraz. Hlasitost po kompresi může vyjít jinak.
- `families` počítá pro každou nástrojovou rodinu počet celých skladeb s aspoň jedním zahraným tónem. Zahrnuje hlavní hudební kanály od kopáku po akcenty, vynechává zvláštní efekty a samostatný kanál tympánů. `leadPatches` počítá nejčastější nástroj hlavního hlasu podle množství not, pomlčka značí nepřítomný hlas. `flute` a `whistle` počítají skladby s flétnou a se syntetickou píšťalou odděleně.
- `markerSongs` pro vybrané žánry uvádí počet skladeb, kde zahrál aspoň jeden z konkrétních nástrojů v `marker`. Jde o kontrolu jedné zamýšlené instrumentální varianty. Přítomnost nástroje ještě nezaručuje správnou techniku nebo dost výrazný part.

## Opakování kontroly

Každá vstupní složka obsahuje zdroj `engine/src` a k němu sestavenou `libengine.a`. [Spouštěcí skript](../../tools/fidelity/ear-compare.sh) sestaví [sondu](../../tools/fidelity/ear-probe.cpp) zvlášť pro každou verzi. Vlastní zkouška ověřuje překryvy, přesah přes takt, nehrající nástroj a rozlišení transpozice od změny intervalu. [Vyhodnocení](../../tools/fidelity/ear-report.py) odmítne neúplné žánry nebo dvojice. Používá C++20 a Python 3.10 nebo novější.

Původní verze odpovídá [revizi 7ea0941](https://github.com/Garon92/MusicGenerator/tree/7ea0941). Z kořene projektu lze připravit obě sestavení v nové pracovní složce. Druhé sestavení používá právě dostupné zdrojové soubory.

```sh
work=$(mktemp -d)
mkdir "$work/base" "$work/final"
git archive 7ea0941 engine | tar -xf - -C "$work/base"
cp -R engine "$work/final/"
for dir in "$work/base" "$work/final"; do
    cmake -S "$dir/engine" -B "$dir/build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$dir/build" --target engine
    cp "$dir/build/libengine.a" "$dir/"
done
python3 tools/fidelity/ear-test.py
tools/fidelity/ear-compare.sh "$work/base" "$work/final" "$work/ear"
```

V pracovní složce vzniknou dvě tabulky po skladbách, `performance122.tsv` po žánrech a `ear-changes.tsv` s průměrnými párovými změnami a jejich výběrovou směrodatnou chybou. Srovnává se mnoho znaků najednou, výsledky jsou popisné.
