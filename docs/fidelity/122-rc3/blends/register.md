# Souhra kytary a doprovodu ve směsích

**Dílčí pokus před integrací do RC3.** Výchozí knihovnu 1.22.0-rc.2 porovnáváme se stejnou knihovnou, do které byla při sestavení zkušebního programu připojena jen úprava [rozdělení partů](../../../../engine/src/fusion.cpp). V 5 376 porovnaných skladbách se počet nízkých střetů snížil z 19 146 na 14 771, počet půltónových souzvuků z 10 041 na 8 188. Naopak zdvojení ve stejné výšce přibylo. Jde o kontrolu not po zpracování hry. Z těchto počtů nelze vyvodit rozpoznatelnost žánrů ani oblibu výsledného zvuku.

## Hudební důvod

Úprava působí při spojování partů více hráčů. Rozhoduje podle nástrojů, polohy a souzvuku, bez výjimek pro konkrétní dvojice žánrů.

- **Deep house a punk.** V zadání 210181370 při změně harmonie z H na E stále znělo fis původního doprovodu. Kytara už přešla na další akord. Držený doprovod teď před změnou pustí tóny, které do dalšího akordu nepatří. Společné tóny si může ponechat. Při těsné souhře s nízkou kytarou může jeden hlas doprovodu postoupit o oktávu výš, dovolí-li to rozsah nástroje a ostatní hlasy.
- **Future bass a flamenco.** V zadání 210170501 držel syntezátor v D♭maj7 velkou septimu (MIDI 72) a nylonová kytara hrála základní tón těsně nad ní (73). Oba tóny do akordu patří. Kytarista nyní může zahrát svůj tón o jednu nebo dvě oktávy níž. Sousední tóny rozkladu se musí vejít do polohy ruky v rozpětí čtyř pražců. Přednost má poloha bez zdvojení. Když není volný prostor, původní napětí zůstane.
- **Bachata a flamenco.** V zadání 337039283 měl sólista v první půlce osmitaktí dva takty pauzu. Odpovídá to plánu `A-aB` v [partu sólisty](../../../../engine/src/parts.cpp). Druhá kytara a rytmika pokračovaly. Tyto pomlky zůstávají pro odpověď dalšího hráče.

[Regresní test](../../../../engine/tests/register122.h) používá čtyři vývojová zadání. V doprovodu riffu zůstalo všech 300 kytarových akcentů, počet držených tónů předchozího akordu po změně klesl ze 44 na nulu. U rozkladu zazněl ve 14 případech základní tón kytary 23 půltónů pod velkou septimou doprovodu. To je vývojová kontrola konkrétního chování.

## Kontrola na dalších zadáních

Každá dvojice měla v obou verzích poměr 50 ∶ 50 a 12 shodných zadání `508734113 + 5897 × i` pro `i` od 1 do 12. Tato zadání se liší od vývojových. Z katalogu 150 stylů jsme zahrnuli všech 297 různých dvojic obsahujících punk nebo flamenco. Dále jsme vybrali 150 jiných dvojic náhodně bez opakování se semenem 41712 a zvlášť zařadili klavír s popem. Přesný [seznam 448 dvojic včetně výsledků](validation-detail.tsv) zachovává pořadí obou stylů v každé dvojici.

[Měřicí program](../../../../tools/fidelity/blend122.cpp) sleduje vstupy v částech `a`, `b` a `d`. Nástup tónu s určenou výškou započítá jednou v každé příslušné kategorii při překryvu nejméně 125 ms s tónem jiného hráče. Zohledňuje časový posun úhozu i tóny z předchozího taktu. Nízký střet znamená odstup 1 až 4 půltóny při obou tónech pod MIDI 55. Půltónový souzvuk se počítá v libovolné poloze. Zdvojení vyžaduje tutéž výšku. Kategorie se překrývají, stejně jako řádky punku a flamenca u jejich společné dvojice.

| Skupina | Skladeb | Nízké střety před → po | Půltóny před → po | Zdvojení ve stejné výšce před → po |
|---|---:|---:|---:|---:|
| Punk | 1 788 | 12 475 → 8 344 | 608 → 601 | 128 642 → 128 625 |
| Flamenco | 1 788 | 3 796 → 3 714 | 5 151 → 3 930 | 147 157 → 147 960 |
| Obě skupiny bez duplicit | 3 564 | 16 148 → 11 935 | 5 759 → 4 531 | 274 717 → 275 503 |
| Ostatní náhodné dvojice | 1 800 | 2 998 → 2 836 | 4 282 → 3 657 | 126 346 → 126 639 |
| Klavír s popem | 12 | 0 → 0 | 0 → 0 | 0 → 0 |
| **Celkem** | **5 376** | **19 146 → 14 771** | **10 041 → 8 188** | **401 063 → 402 142** |

U 3 494 skladeb cílových dvojic s překryvy v obou verzích klesl průměrný podíl nízkých střetů na skladbu z 0,380 na 0,302 % a půltónů z 0,184 na 0,150 %. Podíl zdvojení vzrostl z 8,482 na 8,506 %. Průměrný podíl taktů se společnou hrou obou hráčů u všech 3 564 cílových skladeb zůstal 99,216 %. U sedmi skladeb ambientu s flamencem má jeden hráč dál pod desetinu rytmických vstupů.

U klavíru s popem hraje jediný klavírista popovou harmonii. [Všech 12 záznamů](piano-pop.tsv) se shoduje a obsahuje vstupy klavíru nad popovou harmonií (`pianoLead`). Nuly u střetů zde vyplývají z absence druhého hráče, takže podíl střetů u této dvojice nelze vyčíslit.

Deep house s punkem má po úpravě 0 nízkých střetů z původních 333. Future bass s flamencem má 94 půltónových souzvuků z původních 228 a nízkých střetů o jeden více (9 → 10). Celkem ve 4 cílových skladbách nízkých střetů přibylo, v 93 ubylo. Půltónů přibylo ve 2, ubylo ve 132. Po součtu za dvojici přibyly půltóny u filmové hudby s flamencem (36 → 39). U kontrol přibylo nízkých střetů především u vaporwave s trap latino (13 → 25).

## Kontrola příloh

- [Souhrn skupin](validation-summary.tsv) a [výsledky po dvojicích](validation-detail.tsv) obsahují počty před úpravou (`old`) a po ní (`new`). `overlap` označuje vstupy s překryvem, `low`, `edge` a `unison` označují nízké střety, půltóny a zdvojení. `matched` je počet skladeb s překryvy v obou verzích. Po [výpočtu ukazatelů](../../../../tools/fidelity/blend122.py) se v tomto pokusu procentní podíly těchto tří kategorií přepočítaly jen pro skladby s překryvy v obou verzích. Podíly jednotlivých skladeb mají v průměru stejnou váhu. Při slučování dvojic se proto průměry váží počtem `matched`. Když je nulový, uložená nula v procentním sloupci pouze zastupuje chybějící hodnotu.
- [Změněné záznamy](validation-changes.tsv) obsahují všech 305 skladeb, kde se lišil alespoň jeden sledovaný údaj. Řádky lze přiřadit podle `a`, `b` a `seed`. Odečtením příslušných sloupců a součtem rozdílů lze zkontrolovat změny v tabulce. Zbývajících 5 071 skladeb má v obou verzích shodné sledované údaje. Shoda těchto čítačů sama o sobě nezaručuje stejný zvuk.

## Opakování kontroly v aktuálním zdrojovém stromu

Před integrací do RC3 prošla v dočasné jednovláknové kopii testu skupina `data` včetně `testRegister122`. Z kořene projektu lze s CMake a překladačem C++20 spustit stejnou skupinu nad současným kódem.

```sh
cmake -S engine -B build/register-check -DCMAKE_BUILD_TYPE=Release
cmake --build build/register-check --parallel 1 --target mgtest
build/register-check/mgtest app/src/main/assets/bank data
```

Pro stejných 448 dvojic a 12 zadání lze po předchozím sestavení na macOS nebo Linuxu použít následující příkazy. Běžný režim `--repeat` používá jinou řadu zadání. Příkaz `sed` nastaví řadu tohoto pokusu pouze v pracovní kopii sondy.

```sh
out=build/register-check
sed 's/80133107+139[*]i/508734113+5897*i/' tools/fidelity/blend122.cpp > "$out/pairs.cpp"
grep -Fq '508734113+5897*i' "$out/pairs.cpp" || exit 1
c++ -std=c++20 -O3 -pthread -Iengine/src "$out/pairs.cpp" "$out/libengine.a" -o "$out/pairs"
"$out/pairs" --self-test || exit 1
awk -F '\t' 'NR > 1 {print $1}' docs/fidelity/122-rc3/blends/validation-detail.tsv > "$out/pairs.txt"
"$out/pairs" --repeat < "$out/pairs.txt" > "$out/scan.tsv"
```

Výstup obsahuje 5 376 datových řádků pro právě sestavenou verzi. V integrovaném sestavení mohou výsledek ovlivnit i další změny. Pro zopakování původního izolovaného porovnání by bylo nutné spustit sondu na obou původních variantách knihovny. Historické výsledky v přílohách se vztahují pouze k tomuto dílčímu pokusu.
