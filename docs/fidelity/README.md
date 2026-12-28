# Zvuk 150 žánrů ve verzi 1.21.0

[Aktuální měření verze 1.22.0](122-release/README.md) včetně odhadu podobnosti se skutečnými interprety.

[Vyzkoušet naslepo](https://garon.cz/musicgenerator/poslech/121/) · [Pořadí a výsledky](results.md) · [Jednotlivá měření](results.tsv) · [Spotřeba výpočetního času](cost.md)

Porovnáváme [verzi 1.20.0](https://github.com/Garon92/MusicGenerator/tree/2dac92f) a 1.21.0. Prvním krokem bylo zahrát pro každý žánr 100 skladeb a zjistit, co se skutečně objevilo v jednotlivých taktech. Sloupec `diagnosis` obsahuje původní slabá místa. K těm nejčastějším patřil doprovod překrývající hlavní part, chybějící kontrast a melodie hrající i tam, kde má vyniknout rytmus. Sloupec `remaining` označuje podobné podněty k poslechu po změnách.

## Co se podařilo a co zůstává slabé

| Kontrola | Výsledek | Kde se podívat blíž |
|---|---|---|
| Partitura všech 150 stylů | 112 lepších, 38 horších. Všech původních 38 nejslabších se posunulo nahoru, u písničkářské tvorby jen o 0,02 bodu. | Největší poklesy mají tropical house (−1,87), afrobeats (−1,55) a opera (−1,43). U prvních dvou se zmenšil náskok vůči sousednímu stylu i při stejném počtu správných přiřazení. |
| Odlišitelnost referencí | U 43 vybraných stylů vyšlo na oddělených interpretech v párovém srovnání se sousedy 65,8 % proti 49,9 % po přeházení štítků, p = 0,001. | Toto číslo popisuje schopnost metriky rozlišit skutečné interprety. Pro techno ani drum & bass nebyla dostatečně přesvědčivá už ve vývoji. |
| Zvuk těchto 43 stylů | 34 blíž k referencím, 9 dál. Největší posun má pop (+10,27). | Nejvíc se vzdálily nu metal (−1,50), popová balada (−0,98) a indie rock (−0,88). |
| Všechny čtyři složky dohromady | Ze 43 se 38 zlepšilo. | Pokles u indie rocku, new age, vaporwave, post-rocku a popové balady. |
| Doplňkové porovnání 108 přímých zvukových štítků | 91 blíž, 17 dál. Medián odchylky vyšších středů od trénovacích středů se změnil z −4,99 na −3,10 dB. U výšek z −5,03 na −2,77 dB. | V 53 stylech jsou vyšší středy pořád pod desátým percentilem referencí. Část rozdílu může způsobovat chybějící zpěv. |
| Tempo | U 147 přímých štítků se průměrná vzdálenost na kruhu změnila z 12,37 na 12,36 %. | U tempa prakticky nevidíme posun. |

Detaily k poslechu jsou v [interaktivní tabulce](https://garon.cz/musicgenerator/fidelity/). Například v technu klesl podíl taktů s hlavním melodickým hlasem v částech A, B, dropu a sólu z 99,7 % na 47,1 %. Z pohledu aranžmá je tak víc prostoru pro samotný rytmus. Přesvědčivost konkrétního zvuku si můžeš [porovnat přímo na dvojici techna](https://garon.cz/musicgenerator/poslech/121/?zanr=techno).

## Co je v nové verzi slyšet

- Původních 50 stylů už mělo vlastní formy. Dalších 100 má teď každý dvě varianty začátku a dvě možnosti pokračování. Převzatá zvuková nastavení už s sebou automaticky nepřinesou stejnou stavbu skladby.
- [Pokyny pro hráče](../../engine/src/direction.cpp) a [150 profilů](../../engine/data/direction.inc) určují, kdy nástroje umlknou, odpovědí nebo zesílí. V popové baladě se na první část ztiší doprovod a ustoupí souprava. V jazzu má prostor sólista, u funku rytmická kytara a basa. Návrat šestnáctitaktové fráze může vyplnit místo původně ponechané rytmice. Inspirací byl i rozbor [opakování s obměnami](https://www.ableton.com/fr/blog/repetition-variation-and-sampling/).
- [Techno a drum & bass](../../engine/src/club.cpp) mají vlastní sekvencer. V technu může sekvence na několik taktů zmizet, přitom pokračuje její vnitřní rytmus. U drum & bass má hlavní úder virblu víc prostoru mezi činely a tichými úhozy. V junglu se přesouvá přízvuk i konec breaku. Přístup k [dělení jednotlivých úderů](https://www.ableton.com/en/blog/make-a-classic-sounding-jungle-track-with-drum-sampler/) je převeden do vlastních rytmů a zvuků.
- U hardstylu hraje [kopák](../../engine/src/bank.cpp) v dozvuku basový tón podle akordu. V psytrance vyplní prostor mezi dvěma údery tři krátké basové tóny. V tech housu i při vypadnutí kopáku zůstává časový orientační bod. Ve druhé části mezihry se připojí synkopovaná basa.
- [Nové nástroje](bank.md) zahrnují pět modelovaných strunných nástrojů a nahrané úhozy na tabla. Úprava zvukové barvy používá tři stávající filtry. Mění se podle právě znějícího poměru žánrů.
- V [mixech](../../engine/src/fusion.cpp) má každý hráč vlastní způsob hry nad společným taktem. Vedlejší doprovod, který už má v taktu jiný nosný hlas, může na začátku fráze ustoupit. Při souběhu popu a sólového klavíru zůstává motiv popu v rukou jediného hráče. Test 11 175 dvojic při stejném zastoupení kontroluje skutečné zahrané party. Neříká, jestli posluchač obě složky rozpozná.

## Co měří body

| Složka | Váha | Zdroj |
|---|---:|---|
| Podobnost zvuku | 35 | Vzdálenost pěti skupin vlastností od nahrávek jiných interpretů. Jen u přímých a předem dostatečně rozlišitelných štítků. |
| Charakteristické prvky | 30 | Rytmus 40 %, proměna mezi částmi 35 %, prostor pro motiv nebo sólo 25 %. |
| Rozdíl od sousedního stylu | 20 | Jak blízko mají dosud neviděné skladby ke středu svého žánru ve srovnání s předem zvoleným sousedem. |
| Rušivé prvky | 15 | Dlouhé plochy proti melodii, příliš hustý doprovod, současné půltóny a příliš jednotvárné obsazení. |

**Partitura** používá poslední tři složky přepočtené ze 65 na 100 bodů. Počítá se pro každý styl stejně. **Celková kombinace** má všechny čtyři složky. Kde nelze obhájit zvukové srovnání, zůstává prázdná. Žádné body se nedosazují za chybějící měření. Jeden žánr má při průměrování vždy jeden hlas.

[Poslechové profily a zkoušky citlivosti](traits.md) vysvětlují, která pravidla jsou návrhy pro poslech a která se skutečně počítají. [Referenční měření](references.md) uvádí zdroje, počty interpretů, dělení na vývoj a kontrolu a zastupující štítky. Databáze poskytly číselné charakteristiky. Aplikace z nich nepřehrává ani neodvozuje konkrétní melodie.

Každé srovnání používá stejné počáteční hodnoty `975731 + 7919 × i` pro obě verze. Pořadí vychází z prvních 100 skladeb. Pro vzdálenost od souseda využívá [výpočet](../../tools/fidelity/measure.py) 80 skladeb k odhadu měřítek a středů a každou pátou k ověření. Používá počty, umístění a délky tónů, bez čísel nástrojů, názvu žánru a tempa. Vzdálenostní náskok se vztahuje k součtu vzdáleností. Obě strany mají stejnou váhu. Sloupec `acc` je úspěšnost této vnitřní dvoutřídní kontroly. Jde o oddělitelnost výstupů jednoho generátoru.

Registrujeme také změnu na dalších 40 zadáních na styl s indexy 100–139. Na této sadě se stejný postup opakuje s dělením 32 a 8. Původních 38 nejslabších zůstává stejných, i když se po opravách změnilo pořadí. V průběhu vývoje jsme viděli i dílčí výsledky doplňkové sady. Za samostatné závěrečné ověření vůči skutečným nahrávkám slouží oddělení interpreti.

Pro porovnání zvuku se pro každý styl analyzují dvě celé generované skladby na verzi při 48 kHz, oříznuté na celé sekundy. Dvojice se stejným zadáním se po změně formy může lišit délkou. Malý vzorek je užitečný pro hledání velkých změn a kontrolu průměru přes katalog. U jednotlivého žánru může změna záviset na jediném úvodu nebo aranžmá. Poslechové dvojice mají další počáteční hodnoty a vyrovnanou hlasitost. Metoda neumí sama potvrdit, že styl pozná člověk. Proč nestačí samotné rozpoznávání, rozebírá také [B. Sturm](https://link.springer.com/article/10.1007/s10844-013-0250-y).

## Podmínky vydání

Pracovní hranice jsou produktová volba pro toto srovnání. Samy nevyjadřují práh slyšitelnosti.

1. Průměr katalogu i původní nejslabší čtvrtiny musí v partituře stoupnout aspoň o bod. Spodní hranice 95% rozpětí změn při opakovaném výběru stylů musí být nad nulou.
2. V obou skupinách musí směr vydržet i na dalších 40 skladbách na styl. Žádný styl nesmí propadnout o více než tři body. Vedle toho se u každého stylu sleduje párová změna součtu charakteristických a rušivých prvků ze 45 bodů. I při započtení nejistoty nesmí celá oboustranná 95% mez ležet pod −2 body. Jde o orientační kontrolu jednotlivých poklesů bez korekce na počet stylů.
3. Na oddělených interpretech musí vybraná skupina rozlišit skutečné štítky lépe než náhodné přeházení v rámci rodiny při p < 0,05. Průměr zvukové složky i kombinace musí stoupnout. Propady konkrétních dvojic uvádíme i při kladném průměru.
4. [Kontrola vydání](../../.github/workflows/release.yml) počítá otisk zdrojů enginu a banky, kontroluje výsledky a spouští testy nástrojů, žánrů a mixů před podepsáním APK. Úplná sada testů běží také samostatně.

Rozpětí při výběru stylů popisuje citlivost průměru na složení katalogu. Styly mají společné hráče i některé reference a nelze je pokládat za plně nezávislé. Rozpětí nezahrnuje nejistotu posluchačů ani výběru interpretů.

## Opakování výpočtu

Po přípravě [referenčních dat](references.md) spusť z kořene repozitáře níže uvedené příkazy. První příkaz potřebuje CMake, překladač C++20 a Python s NumPy a Essentií. Předem vyber prázdnou cestu. `AUDIO_COUNT` určuje počet zvukových rozborů na styl, výchozí hodnota je 2.

```sh
PYTHON=.local/fidelity/feat/bin/python JOBS=4 tools/fidelity/compare.sh 2dac92f .local/compare
python3 tools/fidelity/references_test.py
python3 tools/fidelity/report_test.py
```

Po uzavření úprav lze jednou použít oddělené interprety. Následující příkazy přepíšou tabulku a doklad o měření. Pro pokusný výpočet zvol u posledních dvou příkazů vlastní adresář pomocí `--out`.

```sh
python3 tools/fidelity/references.py --ref .local/compare/ref --base .local/compare/base --after .local/compare/after --final
python3 tools/fidelity/report.py --root .local/compare
python3 tools/fidelity/report.py --verify
```

[Jak sestavit poslech naslepo](../../tools/fidelity/blind/README.md) · [Příprava zvuků](bank.md) · [Kontrola jednotlivých nástrojů a rytmů](../../engine/tests/direction.h)
