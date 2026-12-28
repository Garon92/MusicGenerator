# Ověření kandidáta 1.22.0-rc.1

[Slepý poslech](https://garon.cz/musicgenerator/poslech/122/) · [Porovnání po žánrech](calibration.tsv) · [Dostupnost referencí](../expanded.md) · [Výsledky poslechu](listening.tsv)

## Co musí potvrdit posluchači

Za každý žánr zvlášť požadujeme aspoň 95 ze 100 ve váženém průměru, nejméně 85 v každé oblasti a aspoň 95 % správných voleb tam, kde posluchači poznávají odpovídající skutečné ukázky. Posluchač hodnotí všechny položky od 0 do 100. Žádné políčko nemá předvolenou známku. Nejdřív se průměrují jednotlivé oblasti přes posluchače dané verze a žánru, potom se použijí váhy.

| Oblast | Váha | Čeho si všimnout při poslechu |
|---|---:|---|
| Rytmus a groove | 20 | Který úhoz drží puls a který ho posouvá, kde se potkává basa s bubeníkem. |
| Zvuk nástrojů | 20 | Nástup, rezonance, doznívání a rozdíly mezi jednotlivými úhozy. |
| Harmonie a melodie | 15 | Charakteristické intervaly, návrat motivu a odpověď na jeho první uvedení. |
| Produkce a mix | 15 | Poměr basů, středu a výšek, prostor a čitelnost jednotlivých partů. |
| Obsazení a způsob hry | 10 | Komu patří hlavní role, jak nástroj frázuje a kdy přenechá prostor jinému. |
| Stavba a gradace | 10 | Přechod mezi částmi, změna hustoty, dynamiky a výrazu. |
| Odlišitelnost | 10 | Co zůstává charakteristické vůči nejbližšímu sousednímu stylu. |

### Veřejný pilot

Pro každý styl vznikl jeden pár 56sekundových úryvků se stejným počátečním číslem z další nezávislé řady. Výběr se řídí stavbou skladby. Přednost má místo 22 sekund před dropem nebo refrénem, podle dostupné délky. Převod na stereo MP3 při 48 kHz zachová vnitřní dynamiku. [Skript](../../../tools/fidelity/panel/clips.py) ověřuje délku, špičku a rozdíl hlasitostí nejvýš 0,2 LU i po dekódování.

Každý prohlížeč náhodně vybere jednu verzi z páru a pořadí žánrů bez opakování. V jedné sadě posluchač tipuje osm žánrů, v poslední šest. Před potvrzením musí zaznít alespoň 80 % různých časových úseků dané nahrávky. U každé otázky je výběr ze čtyř blízkých žánrů a možnost „Nedokážu určit“. Náhodné hádání mezi čtyřmi názvy má očekávanou úspěšnost 25 %. Tato zkouška měří rozpoznání s nabídkou názvů. Výsledek nelze vydávat za volné pojmenování žánru ze 150 možností. „Nedokážu určit“ se počítá jako nerozpoznaný žánr.

Po uzamčení všech tipů v sadě se odkryjí zamýšlené žánry. Při hodnocení jde úryvek přehrát znovu. Verze zůstává skrytá. Zveřejněná stránka neobsahuje přiřazení verzí. Obsahuje správné žánry potřebné pro druhý krok, takže nejde o dohledovaný experiment. Zkušenost z dřívějších sad může ovlivnit tipy. Volba `--first-block` omezuje analýzu na prvních osm dokončených odpovědí na posluchače. Neúplné sady mohou výběr zkreslit.

Odpovědi se ukládají do prohlížeče, odkud je lze exportovat do JSON. Web je sám neodesílá. [Vyhodnocení](../../../tools/fidelity/panel/evaluate.py) spojuje opakované exporty a odmítne rozdílné odpovědi téhož kódu pro stejný styl. Kód identifikuje prohlížeč v jednom kole. Při skutečném šetření je potřeba ohlídat, aby se stejný člověk neúčastnil opakovaně pod různými kódy. Další kola potřebují jiné skladby, jiné interprety kontrolních ukázek a nezávislé posluchače.

Veřejná sada obsahuje výhradně původní hudbu generátoru. Jediná ukázka na verzi dokáže odhalit problém, k potvrzení žánru nestačí. V soukromých kolech lze přidat místní, oprávněně poskytnuté kontrolní WAV soubory. Hodnotíme i jejich rozpoznání. Pokud neuspějí, hlásí se potřeba prověřit štítky. I při pozorovaných 95 % ukazujeme nejistotu, když spodní mez 95% Wilsonova intervalu nedosahuje 95 % u některé ze dvou skupin. Jde o orientační interval pro samostatné volby. Není současným intervalem pro 150 žánrů a nezohledňuje opakované hodnocení téže ukázky. Ani vysoký počet hodnocení jediného úryvku nedokazuje kvalitu dalších skladeb nebo celé formy.

### Nerovnoměrné počty odpovědí

Vedle průměru přes lidi počítáme výsledek se stejnou váhou každé skladby. Nejprve zprůměrujeme známky a správné tipy v rámci daného zadání. U kontrolních ukázek slučujeme nahrávky podle interpreta. Teprve potom dáme každému zadání nebo interpretovi stejnou váhu. Pokud cíl vyjde pouze při prostém sečtení všech hlasů, výsledek je neprůkazný (`unbalanced_examples`). Jedna velmi často hodnocená a povedená nahrávka by jinak mohla zastřít nepovedenou. Malý počet různých skladeb je i tak omezením.

Sady čtyř odpovědí jsou pro každý žánr pevné. Posluchač, který už viděl přiřazení žánrů v přehrávači, se může naučit tipovat podle nabídky. Pro nezávislé ověření je potřeba použít nové posluchače, kteří tento klíč neznají. Zvlášť vyhodnocujeme jejich první sadu pomocí `panel/evaluate.py --first-block`.

## Co ověřuje počítač

| Vrstva | Rozsah pro každou verzi | Co z ní vyčteme |
|---|---|---|
| [Partitura](../../../tools/fidelity/measure.py) | 100 skladeb na styl a dalších 40 s jiným zadáním | Srovnatelný ukazatel z verze 1.21. Charakteristické prvky, prostor pro jednotlivé party a oddělitelnost od souseda. |
| [Hra jednotlivých nástrojů](../performance122.md) | Dalších 100 celých skladeb na styl | Skutečné nástupy, souzvuky, frázování, rytmické vazby a návraty. Pracuje se s notami před syntézou. |
| [Referenční porovnání](../../../tools/fidelity/calibration.py) | Dvě celé nahrávky na styl, první dvě ze 40 kontrolních skladeb | 17 zvukových charakteristik vůči odděleným interpretům, délka oříznutá na celé sekundy. Tak malý vzorek je u jednoho stylu pouze orientační. |
| [Kombinace](../blend122.md) | Všech 11 175 dvojic při stejném poměru a dalších 12 zadání pro 32 ohrožených dvojic | Přítomnost partů, překryvy a souhra. Výsledek se nevztahuje na všechny poměry ani na trojice. |
| [Výpočetní náročnost](../cost122.md) | 300 dvojic přehrání, kontrolní opakování a další zadání pro čtyři styly | Čas procesoru a paměť. Pro skutečnou výdrž je potřeba měřit energii na fyzickém telefonu. |

Partitura používá `975731 + 7919 × i` pro i od 0 do 99, kontrolní sada i od 410 do 449. Druhá nezávislá sonda používá `73070011 + 10007 × i`. Dílčí výsledky partitury a hry byly během vývoje viditelné a některé vedly k dalším opravám. Kontrolní skladby proto slouží také ke kontrole regresí. Srovnání finálního zvuku s novými interprety proběhlo až po uzavření úprav. Kontrolní interpreti nemění nastavení nástrojů ani ekvalizéru.

[Starší podmínky vydání](../README.md) se znovu počítají stejnou funkcí nad novými podklady. Popisují průměr a vybrané propady automatických ukazatelů. Poslechový cíl pro každý žánr se sleduje samostatně. Pole `fresh_decline_over_3` navíc zveřejňuje jednotlivé propady kontrolní sady, i když původní funkce sleduje tříbodovou hranici jen u základní stovky. Automatický výsledek nemá převod na známku od posluchačů.

Před podpisem spouští [postup vydání APK](../../../.github/workflows/release.yml) skript [verify122.py](../../../tools/fidelity/verify122.py). Příkaz `python3 tools/fidelity/verify122.py` lze spustit i bez nahrávek a osobních dat. V adresáři `docs/fidelity/122` očekává výsledky kalibrace a poslechu. Ověří, že odpovídají současnému generátoru, bance, dotazníku a způsobu vyhodnocení. Přepočítá původní srovnání, vážené známky, intervaly úspěšnosti a rozhodnutí pro všech 150 žánrů. Při chybějících hlasech vydání nepovolí. Z agregovaných výsledků nelze ověřit identitu posluchačů nebo původ jejich odpovědí. Kontrola původních odpovědí proti seznamu ukázek patří k místnímu vyhodnocení před zveřejněním souhrnů.

### Když přízvuk vychází jinam

[Kontrola rytmu](rhythm.tsv) se vrací k téže stovce skladeb pro každý ze 42 stylů s očekávaným přízvukem na druhé a čtvrté době, dále pro metalcore, jungle a drum & bass. [Sonda](../../../tools/fidelity/rhythm122.cpp) ve všech 45 případech nejdřív reprodukovala původní hodnoty. Potom sledovala zvlášť 4/4 a 6/8, sílu nad 0,36 a toleranci 0,085 čtvrťové doby. Zahrnuje hlavní části A, B, drop a sólo. Hodnotíme podíl v každé skladbě a pak průměr přes skladby ve stejném metru.

- U folk rocku a symfonického metalu bylo v každé stovce 23 skladeb v 6/8. Původní ukazatel hledal přítomnost virblu nebo tlesknutí na druhé nebo čtvrté čtvrťové době. V 6/8 proto vyšel nulový u obou verzí. Na čtvrté osmině byl přízvuk ve všech sledovaných taktech obou verzí. V 4/4 vyšly u kandidáta současně obě očekávané doby v 96,65 % taktů folk rocku a 93,79 % symfonického metalu.
- U metalcoru byl v obou verzích malý buben na 2 a 4 v 49,62 % taktů. V dalších 44,52 % hrál ze sledovaných dob 2, 3 a 4 jen na třetí. Běžný poloviční puls tak mohl snížit původní výsledek. Z toho neplyne, že je zvuk kytar nebo frázování v pořádku.
- Sloupec `patterns` měří počet různých dvojic rytmů kopáku a virblu na šestnáctinové mřížce v jedné skladbě ve 4/4, bez prázdných taktů. U junglu se změnil z 43,49 na 44,26 a u DnB z 13,09 na 17,01. Délka skladby i přírazy do výsledku promlouvají. Častější změny mohou znamenat i menší soudržnost. Kontrola nemění skóre.

### Kalibrace zvuku

1. [Trénovací data](../expanded.md) určují medián a měřítko jednotlivých vlastností. Měřítko vychází z mezikvartilového rozpětí. Tempo je na kruhu s periodou oktávy, aby se dvojí počítání pulsu promítlo co nejméně. Základní vzdálenost dává stejnou váhu pěti skupinám vlastností. V tabulce rozepisujeme spektrum, tempo a rytmus, tonalitu a společně energii pásem s dynamikou. Dílčí vzdálenosti se nesčítají.
2. Pro přímé porovnání požadujeme nejméně šest trénovacích a čtyři kontrolní interprety, každý zastoupený jedním rozborem. Do užší skupiny patří přímé štítky s průměrnou vyváženou úspěšností aspoň 60 % na trénovacích sousedech. Každý trénovací bod je při svém hodnocení vynechán. Vybraná skupina se ověřuje na nových interpretech proti 999 přeházením štítků uvnitř rodin. Původní postup připouští zástupné štítky jako soupeře. V `without_proxies` se zkouška opakuje i bez nich. Ani jedna zkouška neposlouchá generátor.
3. Pro daný žánr porovnáváme dvě skladby s kontrolními interprety pomocí energetické vzdálenosti. Stejně porovnáme všechny dvojice trénovacích interpretů s týmiž kontrolními interprety. Vydělením mediánem skutečných dvojic získáme sloupce `relative`. Číslo 1 odpovídá obvyklé vzdálenosti skutečné dvojice. Nižší hodnota je bližší. Sloupce `p95` označují 95. percentil překrývajících se dvojic. Tento percentil neposkytuje pravděpodobnost úspěchu.
4. Výsledky `audio` pro srovnání se starší metodou používají 100 / (1 + vzdálenost). Čím vyšší, tím blíže. Ani tyto body neměří rozpoznatelnost. Údaj o pulsu z [histogramu BPM](https://essentia.upf.edu/reference/std_BpmHistogramDescriptors.html) vyjadřuje soustředění odhadů tempa. Sílu kopáku musí ověřit jiný test.

### Opakování zvukových propadů

U všech 18 žánrů s horší první dvojicí a u dvou kontrolních stylů, techna a junglu, přibyly čtyři skladby na verzi. Po sobě jdoucí zadání s indexy 412 a 413 tvoří jednu dvojici, 414 a 415 druhou. [Výsledky](recheck.tsv) uvádějí obě zvlášť, jejich průměr a počet dvojic, které se přiblížily referencím. Původních 104 porovnání zůstává beze změny. Výběr této dvacítky závisel na prvních výsledcích. Slouží ke kontrole stability konkrétních propadů, nelze z něj odhadovat průměr celého katalogu. Zůstávají stejné verze generátoru, měřítka i kontrolní interpreti.

### Změny v generátoru

- V technu nese motiv opakování, práce s filtrem a napětí mezi úderem a dozvukem. U drum & bass se častěji střídá samotný zlomený rytmus s basovou odpovědí. U junglu se při změně virblu přestřihne i pohyb činelů. Koncepci ovlivnil [rozbor kopáku v elektronické hudbě](https://www.ableton.com/en/blog/drop-it-kick-electronic-music/) a [postup producenta Stranjah](https://www.ableton.com/en/blog/made-in-ableton-live-stranjah/).
- [Frázování a harmonie](../phrasing122.md) mění způsob, jak spolu nástroje mluví. Krátký riff a odpověď kytary mají v nu metalu jiný prostor než hlavní linka v popu. U ragtime nechává krátký doprovod místo pro synkopy v horním hlasu. Viz také [popis ragtime v knihovně Kongresu](https://blogs.loc.gov/nls-music-notes/2019/03/american-composers-and-musicians-from-a-to-z-j-part-1-joplin-scott/).
- [Přehrávání nástrojů](../bank122.md) pracuje s délkou nástupu konkrétního vzorku, dynamikou, tlumením, dozvukem a přechodem mezi tóny. Soubory banky zůstaly stejné.
- [Ladění produkce](../../../tools/fidelity/studio.py) vyhodnocuje mimo telefon 448 kombinací nastavení tří filtrů. Vychází ze dvou vývojových skladeb verze 1.21 a trénovacích interpretů. Odhad odezvy v [pásmech extraktoru](https://github.com/MTG/essentia/blob/master/src/essentia/utils/extractor_music/MusicLowlevelDescriptors.cpp) zvýhodňuje malé změny a odmítá změnu, která by zhoršila odhad u některé z obou skladeb. Skutečný výsledek se ověřuje novým přehráním jiných skladeb. Do telefonu vstupuje jen [tabulka nastavení](../../../engine/data/studio.inc).

### Samostatná zkouška dalšího mixu

[Další pokus](refine.tsv) používá šest žánrů s opakovaným zhoršením a DnB, kde přetrval velký rozdíl v pásmech a dynamice. Rozhodnutí, které styly zkusit, vycházelo z dosavadních výsledků. Pro odhad ekvalizéru použil [nový výpočet](../../../tools/fidelity/refine122.py) trénovací interprety a šest dosud přehrávaných skladeb kandidáta. Ponechal jen návrhy, které podle modelu nezhoršily žádnou z šesti skladeb. Pro punk a herní hudbu proto ponechal původní korekce.

U pěti změněných stylů se ve všech třech verzích znovu zahrála čtyři další zadání s indexy 416 až 419. Do průměru vstupují dvě po sobě jdoucí dvojice se stejnou definicí vzdálenosti jako výše. Interpreti se nezměnili. Štítek `listen` označuje podnět k poslechu, pokud obě dvojice dopadly lépe než u kandidáta a současně klesla průměrná vzdálenost v pásmech s dynamikou. Ostatní změny mají štítek `hold`. Úpravy C zůstávají mimo aktuální APK, primární výsledky i veřejnou studii. V místním přehrávači mají stejné zadání a místo přechodu jako B, s rozdílem hlasitosti nejvýše 0,08 LU.

## Jak měření zopakovat

Rozšířené podklady připrav podle [postupu k datům](../expanded.md). Srovnání potřebuje CMake, C++20, NumPy a Essentii. Pro poslech přidej SoundFile s podporou MP3 a pyloudnorm. Příkazy se spouštějí v kořeni projektu. Pracovní složka nesmí existovat před prvním voláním.

```sh
work=.local/overeni122
REF_DIR=.local/122/ref PYTHON=.local/fidelity/feat/bin/python JOBS=3 bash tools/fidelity/compare122.sh "$work"
PYTHON=.local/fidelity/feat/bin/python JOBS=3 bash tools/fidelity/recheck122.sh "$work" "$work/results"
.local/venv/bin/python tools/fidelity/panel/clips.py --base "$work/base/mgen" --bank "$work/base/app/src/main/assets/bank" --cache "$work/cache" --candidate "$work/rc/mgen" --candidate-bank "$work/rc/app/src/main/assets/bank" --out "$work/pilot"
python3 tools/fidelity/panel/seal.py --dir "$work/pilot" --base "$work/base" --candidate "$work/rc"
PYTHON=.local/fidelity/feat/bin/python JOBS=3 bash tools/fidelity/refine122.sh "$work" "$work/results"
.local/venv/bin/python tools/fidelity/panel/trial.py "$work" "$work/pilot"
python3 tools/fidelity/panel/compare.py "$work/pilot" --results "$work/results"
python3 tools/fidelity/audit122.py --root "$work" --measurements "$work/results" --clips "$work/pilot/private.json" --out "$work/results" --require
```

Poslední příkaz má bez hlasů skončit neúspěchem. Pro vyhodnocení přidej `--answers` a cesty k souborům odpovědí z příslušných kol. Další kolo používá novou výstupní složku a jinou hodnotu `--round`. Pro soukromé kontroly přidej stejnou volbu `--references` a stejné číslo kola při výrobě i zapečetění. Ve složce pod ID žánru se vybírá podle názvu z místních stereo souborů WAV o délce alespoň 56 s při 48 kHz. Vedle každého WAV je soubor se shodným základem jména a příponou `.artist` se stálým kódem interpreta. Rozhraní pro zveřejnění takovou sadu odmítne. Originály, identifikátory verzí, hlasy a soukromé tabulky zůstávají lokální.
