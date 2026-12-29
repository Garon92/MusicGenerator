# Music Generator 1.24.1

[Tabulka 150 žánrů](genres.tsv) · [Předchozí měření](../123/README.md) · [Kontrola vydání](release.json)

Ve verzi 1.23 zněla řada žánrů podobně. Často je hrály stejné nástroje se stejnou souhrou a lišil se hlavně název. Nejhůř na tom byly žánry, ke kterým tehdy chyběly nahrávky pro srovnání. Ve verzi 1.24 má **92 žánrů** partituru napsanou přímo pro ně a zvuk všech 150 je vyvážený podle vydaných nahrávek.

Verze **1.24.1** upravila dalších devatenáct žánrů: pop punk, black metal, electro, dixieland, phonk, city pop, psychedelický rock, folk, folk rock, operu, orchestr, gospel, metalcore, bollywoodskou filmovou hudbu, disco, metal, reggaeton, big beat a sambu. Tabulka i všechna čísla níže patří k ní.

## Co se změnilo

| Oblast | Co je nové |
|---|---|
| [Partitury](../../../engine/src/scenes.cpp) | Každý z 92 žánrů má vlastní rytmus, basu, doprovod, akordy, stavbu skladby i způsob, jak zachází s melodií. V hip-hopu, lo-fi, rapu nebo trip-hopu běží krátká smyčka. V klubových žánrech ustupuje melodie rytmu. |
| [Hostující nástroje](../../../engine/src/scenes_guests.inc) | K základnímu obsazení si občas přisedne jiný nástroj nebo se změní souprava bicích. Zkoušeli jsme 1 743 kombinací žánru a nástroje a nechali 1 390, které žánru neškodí. |
| [Častější a vzácnější volby](../../../engine/src/scenes_worth.inc) | Nástroje, soupravy a stupnice, které u měřených skladeb vedly k jinému žánru, hrají méně. Ty, které k němu patří, hrají víc. |
| Den nahrávání | Každá skladba má trochu jiné basy, výšky, prostor, hlasitost hráčů a ladění bicích. |
| [Hlasitost hráčů](../../../engine/src/scenes_levels.inc) | Nástroje na stejném místě kapely hrají podobně nahlas. Rozdíly dřív dosahovaly až 14 dB. |
| Bicí | Přibyly dvě nahrané soupravy, hlasitá rocková a studiová. |

## Srovnání s nahrávkami

Číslo říká, na kolikátém místě ze 150 žánrů skončí ten správný, když rozpoznávač poslouchá čtyři naše skladby. Jednička znamená, že žánr poznal napoprvé. Všechny skladby jsou nové, při ladění se nepoužily.

| | 1.23 | 1.24.1 |
|---|---:|---:|
| Medián pořadí | 12,5 | **1** |
| Průměrné pořadí | 29,3 | **2,5** |
| Správný žánr na prvním místě | 29 | **87** |
| V první trojce | 49 | **124** |
| V první desítce | 71 | **146** |
| Dál než na 40. místě | 35 | **0** |
| Průměrná odchylka zvukového spektra | 2,3 dB | **1,8 dB** |
| Jednotlivé skladby v první trojce | 30 % | **73 %** |

Ke svému žánru se přiblížilo 114 žánrů a 29 zůstalo na stejném místě. Sedm se o jedno nebo dvě místa vzdálilo: bedroom pop (1 → 3), písničkářská tvorba (2 → 3), electro house (2 → 3), filmová hudba, minimalismus, jungle a big room (1 → 2).

**Pořád zaostávají** čtyři žánry, které skončily za desátým místem: big beat (24), folk rock (23), folk (19) a phonk (11). Nahrávky folku a folk rocku mají většinou zpěv, který aplikace nehraje. Jak velkou část rozdílu to dělá, jsme neměřili.

### Co přinesla verze 1.24.1

Upravené žánry jsme pustili ve verzi 1.24.0 i 1.24.1 se stejnými počátečními čísly. Dvanáct se jich k nahrávkám přiblížilo: phonk (34 → 11), orchestr (20 → 7), Bollywood (12 → 4), folk rock (30 → 23), pop punk (14 → 8), big beat (29 → 24), opera (10 → 6), metalcore (5 → 2), gospel (3 → 1), reggaeton (6 → 4), psychedelický rock (11 → 10) a metal (9 → 8). Folk (16 → 19) a dixieland (1 → 2) si pohoršily, ostatní zůstaly na svém místě. Čtyři skladby na žánr jsou malý vzorek, takže rozdíl jednoho nebo dvou míst nic neznamená.

## Rozmanitost

Vzdálenost mezi dvěma našimi skladbami téhož žánru porovnáváme se vzdáleností mezi nahrávkami dvou různých interpretů. Ve verzi 1.23 to bylo v průměru **29 %**, nově **47 %**. Dvě skladby jednoho skutečného interpreta mají kolem 67 %. Skladby se tedy liší víc než dřív, pestrosti skutečných nahrávek ale nedosahují. Nejméně se od sebe liší garage, dubstep, dixieland, industrial a drum & bass.

Rozmanitost jsme měřili na třech skladbách každého žánru ještě před posledním doladěním temp a hlasitostí u třinácti žánrů a před úpravami ve verzi 1.24.1. Ta přidala pop punku a black metalu víc začátků, doprovodů a akordů, protože za tři hodiny hraní u nich 18 a 9 skladeb začalo stejně jako některá předchozí. Dixieland teď víc střídá nástroje. Při kontrole tří hodin od každého žánru už se nezopakovala žádná.

## Jak číst výsledky

- Rozpoznávač vychází ze zvukových otisků modelu Discogs-EffNet. Učil se na 2 302 úryvcích vydaných nahrávek. Do aplikace ani do repozitáře žádná z nich nepatří a melodie jsme z nich nepřepisovali. Používáme jen souhrnné vlastnosti zvuku.
- Ani skutečné nahrávky interpretů, které rozpoznávač neslyšel, nekončí vždy na prvním místě. U 46 žánrů s větším množstvím nahrávek je medián 1 a do první trojky se vejde 73 % úryvků. U zbylých 104 je medián 2 a v první trojce skončí 58 %.
- Stejný rozpoznávač pomáhal při ladění. Skladby v tabulce jsou nové, ale výsledek je tím pádem spíš optimistický.
- Hrajeme bez zpěvu. U žánrů, které stojí na hlase, jako je opera, rap nebo gospel, to srovnání zhoršuje.
- **Rozpoznání žánru posluchačem jsme neměřili.**

## Ověření

Z kořene projektu spustí `python3 tools/fidelity/release124.py` stejnou kontrolu jako sestavení APK. Ověří, že tabulka patří k současnému enginu a zvukové bance, znovu spočítá souhrn a odmítne verzi, která by se od nahrávek vzdálila. Sloupce `before` a `after` jsou pořadí ve verzích 1.23 a 1.24.1, `heard` je žánr na prvním místě. `spectrum_before` a `spectrum_after` udávají průměrnou odchylku sedmi zvukových pásem od nahrávek v decibelech. `written` označuje žánr s vlastní partiturou.

Skladby mají počáteční čísla 301 až 304. Rozpoznávač slyší prvních padesát sekund, spektrum se počítá od osmé sekundy.
