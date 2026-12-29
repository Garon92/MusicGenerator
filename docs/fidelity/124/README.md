# Music Generator 1.25.1

[Tabulka 150 žánrů](genres.tsv) · [Předchozí měření](../123/README.md) · [Kontrola vydání](release.json)

Ve verzi 1.23 zněla řada žánrů podobně. Často je hrály stejné nástroje se stejnou souhrou a lišil se hlavně název. Nejhůř na tom byly žánry, ke kterým tehdy chyběly nahrávky pro srovnání. Ve verzi 1.24 má **92 žánrů** partituru napsanou přímo pro ně a zvuk všech 150 je vyvážený podle vydaných nahrávek.

Verze **1.24.1** upravila dalších devatenáct žánrů: pop punk, black metal, electro, dixieland, phonk, city pop, psychedelický rock, folk, folk rock, operu, orchestr, gospel, metalcore, bollywoodskou filmovou hudbu, disco, metal, reggaeton, big beat a sambu.

Verze **1.25.1** přepracovala čtyři žánry, které pořád zůstávaly nejdál: phonk, big beat, folk rock a folk. Tabulka i čísla ve srovnání s nahrávkami patří k ní.

Verze **1.26** změnila [míchání žánrů](../../poslech/mixy.md). Samotné žánry hrají dál stejně. Na 600 skladbách, čtyřech od každého žánru, jsme ověřili, že se zvuk proti verzi 1.25.2 neliší ani o jediný vzorek. Tabulka proto platí i pro ni.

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

| | 1.23 | 1.25.1 |
|---|---:|---:|
| Medián pořadí | 13 | **1** |
| Průměrné pořadí | 27,9 | **2,1** |
| Správný žánr na prvním místě | 28 | **94** |
| V první trojce | 50 | **128** |
| V první desítce | 68 | **149** |
| Dál než na 40. místě | 33 | **0** |
| Průměrná odchylka zvukového spektra | 2,3 dB | **1,9 dB** |
| Jednotlivé skladby v první trojce | 32 % | **75 %** |

Ke svému žánru se přiblížilo 115 žánrů a 31 zůstalo na stejném místě. Čtyři se vzdálily: písničkářská tvorba (3 → 6), filmová hudba (1 → 4), mandopop (1 → 3) a bedroom pop (4 → 6).

Za desátým místem skončil jen **metal** (18). Na dalších 24 metalových skladbách byl medián pořadí 2, takže čtyři skladby v tabulce spíš nevyšly.

### Co přinesla verze 1.25.1

Nahrávky těch čtyř žánrů jsme rozdělili na bicí, basu a zbytek kapely a sílu každé části porovnali v devíti pásmech s našimi skladbami. Nejvíc se lišil phonk. Všechno kromě bicích a basy v něm bylo mezi 500 Hz a 8 kHz o 9 až 22 dB silnější než v nahrávkách, hlavně kvůli čistému a hlasitému cowbellu. Base chyběly zkreslené středy. V big beatu hrála basa pod 120 Hz o 6 až 10 dB slaběji.

| Žánr | Co se změnilo | 1.25.0 | 1.25.1 |
|---|---|---:|---:|
| Phonk | Silnější kopák, který ostatní přitlumí, zkreslená basa, tmavší a tišší cowbell s delším dozvukem | 7 | **2** |
| Big beat | Zaprášená sada bicích jako ze samplu, basa se spodkem | 6 | **1** |
| Folk rock | Rychlejší tempo, zřetelné bubny, mírné kolísání staré pásky | 8 | **2** |
| Folk | Zvuk staré pásky, méně výšek | 6 | **1** |

Čísla jsou mediány pořadí jednotlivých skladeb. Každá verze hrála 24 skladeb se stejnými počátečními čísly 669 až 692, které se při ladění nepoužily.

## Rozmanitost

Vzdálenost mezi dvěma našimi skladbami téhož žánru porovnáváme se vzdáleností mezi nahrávkami dvou různých interpretů. Ve verzi 1.23 to bylo v průměru **29 %**, nově **47 %**. Dvě skladby jednoho skutečného interpreta mají kolem 67 %. Skladby se tedy liší víc než dřív, pestrosti skutečných nahrávek ale nedosahují. Nejméně se od sebe liší garage, dubstep, dixieland, industrial a drum & bass.

Rozmanitost jsme měřili na třech skladbách každého žánru ještě před posledním doladěním temp a hlasitostí u třinácti žánrů a před úpravami ve verzích 1.24.1 a 1.25.1. Verze 1.24.1 přidala pop punku a black metalu víc začátků, doprovodů a akordů, protože za tři hodiny hraní u nich 18 a 9 skladeb začalo stejně jako některá předchozí. Dixieland teď víc střídá nástroje. Při kontrole tří hodin od každého žánru už se nezopakovala žádná.

## Jak číst výsledky

- Rozpoznávač vychází ze zvukových otisků modelu Discogs-EffNet. Učil se na 2 302 úryvcích vydaných nahrávek. Do aplikace ani do repozitáře žádná z nich nepatří a melodie jsme z nich nepřepisovali. Používáme jen souhrnné vlastnosti zvuku.
- Ani skutečné nahrávky interpretů, které rozpoznávač neslyšel, nekončí vždy na prvním místě. U 46 žánrů s větším množstvím nahrávek je medián 1 a do první trojky se vejde 73 % úryvků. U zbylých 104 je medián 2 a v první trojce skončí 58 %.
- Stejný rozpoznávač pomáhal při ladění. Skladby v tabulce jsou nové, ale výsledek je tím pádem spíš optimistický.
- Hrajeme bez zpěvu. U žánrů, které stojí na hlase, jako je opera, rap nebo gospel, to srovnání zhoršuje.
- **Rozpoznání žánru posluchačem jsme neměřili.**

## Ověření

Z kořene projektu spustí `python3 tools/fidelity/release124.py` stejnou kontrolu jako sestavení APK. Ověří, že tabulka patří k současnému enginu a zvukové bance, znovu spočítá souhrn a odmítne verzi, která by se od nahrávek vzdálila. Sloupce `before` a `after` jsou pořadí ve verzích 1.23 a 1.25.1, `heard` je žánr na prvním místě. `spectrum_before` a `spectrum_after` udávají průměrnou odchylku sedmi zvukových pásem od nahrávek v decibelech. `written` označuje žánr s vlastní partiturou.

Skladby v tabulce mají počáteční čísla 641 až 644. Rozpoznávač slyší prvních padesát sekund, spektrum se počítá od osmé sekundy.
