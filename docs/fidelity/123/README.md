# Music Generator 1.23.0

[Tabulka 150 žánrů](katalog.tsv) · [Předchozí měření](../122-release/README.md) · [Kontrola vydání](release.json)

Upravili jsme **18 samostatných žánrů**. Do výběru se promítla vzdálenost od vlastních interpretů, záměny s jinými žánry i konkrétní problémy v hraných partech. V 1.22 byly například dancehall a reggaeton podle měřených vlastností nejblíž new age. Vysoký melodický hlas často překrýval doprovod a rozdíly v rytmu se ve zvuku ztrácely. Nejde o žebříček 18 nejhorších možností. Ve vývoji jsme prověřovali i flamenco. Obě vyzkoušené úpravy jeho vzdálenost zvětšily, takže ho vydání ponechává jako kontrolu.

## Co se změnilo oproti 1.22

| Žánry | Hra kapely |
|---|---|
| Dancehall, reggaeton | Dancehall střídá přírazy kopáku s basou, reggaeton drží čtyři doby proti synkopám virblu. Melodii a rytmické odpovědi hrají jiné nástroje. |
| Reggae, dub | Kratší akcenty na protidobu, méně vrstev přes basu. V dubu mají odrazy virblu a doprovodu vyhrazené pauzy. |
| Rap, gangsta rap, hip-hop, pop rap | Odlišné délky basy, umístění akcentů a práce s úryvky akordů. V hip-hopu se objevují triolové náběhy hi-hat. V pop rapu ustupuje hlavní melodie ve sloce a vrací se v refrénu. |
| Rock, alternativní rock, nu metal, metalcore | Riff dostává prostor ve sloce. Druhá kytara odpovídá v oktávách. V nu metalu se posune hmat společně s basou, v metalcoru se otevřené kvinty střídají s tlumením. |
| Salsa, cumbia | V salse přibývají synkopované odpovědi pravé ruky klavíru. V cumbii se krátký zpětný tah güira vejde mezi dlouhé tahy. |
| Gospel, soul, swing | V gospelu vedou frázi klávesy a sbor odpovídá. Soul uvolňuje konce frází žesťům a swing střídá krátkou odpověď s drženou. |
| Chiptune | Kratší kroky rozkladu akordu ve druhém hlase, změny oktáv a rychlé výškové nájezdy na některých akcentech. |

[Celé party po 128 skladbách](paired.tsv) ukazují, co hráči skutečně zahráli. V pop rapu vedoucí nástroj původně zabíral 84 % času sloky a 86 % refrénu. Nově je to 8 % a 66 %. Klávesy drží jeden hlas přes rytmické střihy. Ukazatel souběhu akcentů a alespoň dvou velmi krátkých tónů doprovodu tím klesl z 90 % na 2 % taktů. Samostatný [test virblu](../../../engine/tests/rap123.h) kontroluje obě hlavní doby bez podmínky krátkých tónů. V rocku se podíl času hry hlavního doprovodu bez sóla, protihlasu, plochy a rozkladu ve sloce zvýšil z 36 % na 91 %. V gospelu se čas souběhu plochy s hlavním hlasem zkrátil z 66 % na 39 % času sóla. [Obsazení](instruments.tsv) počítá pouze skutečně rozezněné nástroje. Čas not nezahrnuje doznění vzorků a efektů.

## Srovnání s interprety

| Hlavní dvojice skladeb | 1.22 | 1.23 |
|---|---:|---:|
| Průměrná vzdálenost k vlastním interpretům u 18 změněných stylů | 2,417 | 1,905 |
| Změněné styly nad 95. percentilem vzdálenosti dvojic skutečných interpretů | 18 | 15 |
| Průměrná pořadová korelace charakteristik u 104 stylů | 0,558 | 0,581 |
| Vlastní profil v lepší polovině ze 104 | 93 | 97 |
| Vlastní profil nejblíž ze 104 | 13 | 13 |
| Průměrné skóre partitury upravených stylů, 100 skladeb na styl | 90,18 | 91,90 |

V hlavní dvojici se vzdálenost snížila u všech 18 stylů. Největší pokles měl dancehall (4,09 → 2,50) a reggaeton (3,58 → 2,28). Do pásma vymezeného 95. percentilem se dostaly rock, alternativní rock a metalcore. V [pořadí mezi všemi profily](association/styles.tsv) se zlepšilo 13 stylů, například metalcore z 52. na 8. místo a salsa z 36. na 11. Dva zůstaly na místě. U gospelu (44 → 52), rapu (62 → 64) a pop rapu (82 → 83) byly některé cizí profily ještě bližší. Chiptune zůstává na 77. místě a nu metal na 74. i po zlepšení o 16 míst.

### Další skladby se stejnými profily interpretů

| Sada pro 18 změněných stylů | Průměrná vzdálenost 1.22 → 1.23 | Průměrné pořadí vlastního profilu | Blíž v průměru | Blíž v obou dvojicích |
|---|---:|---:|---:|---:|
| [Čtyři další skladby](pairs.tsv), indexy 21600–21603 | 2,243 → 1,828 | 52,3 → 39,4 | 18 z 18 | 15 z 18 |
| [Čtyři vyhrazené skladby](check.tsv), indexy 27400–27403 | 2,245 → 1,814 | 53,2 → 40,9 | 17 z 18 | 15 z 18 |

Část výsledků první čtveřice jsme viděli během vývoje. Druhá čtveřice přišla na řadu až po uzavření hudebních úprav. V ní se od vlastního profilu vzdálil **gospel** (1,871 → 1,947). Obě sady ověřují jiné skladby se stejnými referenčními interprety. U nezměněného flamenca vyšly všechny dvojice v obou verzích stejně.

## Jak číst výsledky

- Vzdálenost 1 odpovídá mediánu vzdáleností dvojic trénovacích interpretů téhož žánru od oddělené testovací skupiny. Nižší hodnota je lepší. Nejde o pravděpodobnost. Vzdálenost k vlastnímu profilu může klesnout a přesto se vlastní profil v pořadí propadnout. Pro pořadí v hlavní dvojici používáme stejnou transformaci jako v 1.22. V doplňkových čtveřicích se pořadí počítá z transformace kalibračního testu, proto srovnáváme pořadí vždy jen uvnitř jedné sady.
- U 104 žánrů máme přímé zvukové údaje 2 421 trénovacích a 1 489 testovacích interpretů. U 18 upravených jde o 247 testovacích interpretů. Sedm z těchto profilů splnilo i původní práh odlišitelnosti od souseda, u zbylých jedenácti je porovnání orientační. Dalších 43 žánrů katalogu má přímé údaje o tempu a pomocné údaje pro srovnání obsazení. U tří zbývajících jsou jen nepřímá data. [Tempo](tempo/tempo.tsv) ani banka vzorků se v této verzi nemění.
- [Spearmanovy korelace](association/features.tsv) srovnávají pořadí žánrů podle 15 zvukových charakteristik a tempa. Dvě souřadnice tempa mají každá poloviční váhu. Pulz z různých verzí měřicího nástroje se do hlavního testu nezapočítává. Při [999 permutacích](association/permutations.tsv) názvů jsou skutečná přiřazení lepší než náhodná, a to i uvnitř skupin aplikace. Tento test neurčuje významnost změny mezi verzemi.
- Používáme číselné charakteristiky, žádné nahrávky interpretů nejsou součástí výpočtu na telefonu. Testovací interpreti jsou stejní jako v předchozí verzi. Výběr stylů a návrh kontrol ovlivnily dřívější výsledky. Intervaly z opakovaného výběru žánrů popisují citlivost průměru na jejich složení. **Rozpoznání žánru člověkem jsme neměřili.** Zvlášť u rapu a gospelu chybí proti mnoha referencím zpívaný nebo mluvený hlas.

## Ověření

Z kořene projektu spustí `python3 tools/fidelity/release123.py` tutéž kontrolu jako sestavení APK. Ověří kontrolní součty, znovu spočítá korelace z uložených mediánů a prověří soulad tabulek. [Původní kalibrace](calibration.tsv) a [starší profil](legacy17/calibration.tsv) oba nadále srovnávají verze **1.21 a 1.23**. Pro porovnání s **1.22** používáme sloupec `relative_new` z obou vydání. Přímé rozdíly najdeš v [katalogu](katalog.tsv).

- [Partitury](scores.tsv) pokrývají 100 + 40 + 100 celých skladeb pro každý styl, celkem 36 000 na verzi. Začínají indexy 0, 410 a 2000. Platí `seed = 975731 + 7919 × index`. U 132 ostatních stylů se přesně shodují řádky všech sekcí. Skóre se může změnit i u stejné partitury, protože obsahuje vzdálenost k sousednímu stylu a škálování napříč katalogem.
- [Vstupy do mixéru](arrangement.tsv) se u 264 z 300 skladeb hlavní dvojice shodovaly včetně automatizace, výběru vzorků, časování i následujícího taktu. U těchto případů jsme při nezměněném zpracování signálu a shodné bance použili původní zvukové charakteristiky. Zbývajících 36 skladeb se přehrálo znovu. Měření zvuku končí na poslední celé sekundě skladby.
- [Hra jednotlivých nástrojů](../../../tools/fidelity/identity123.py) je kontrolovaná na dalších 128 skladbách pro každý z 19 stylů, od indexu 23101. Každá skladba má stejnou váhu. Měříme dobu od nástupu do uvolnění tónu včetně hráčských odchylek. Chybějící typ sekce má prázdné hodnoty, například swing nemá sloku typu `a`.
- U všech 11 175 dvojic žánrů kontroluje test obsazení obě strany mixu. V [osmi dvojicích](mixes.tsv) jsme navíc porovnali vždy 52 sekund výstupu obou verzí. Soubory WAV i záznamy událostí se shodují bajt po bajtu. Ostatní mixy takto ověřené nejsou.

### Přepínání při přehrávání

Kostka, návrat k minulému mixu a výběr žánrů přejdou rovnou na začátek nové skladby. Dříve se u vícesložkového mixu podíly měnily postupně po 4 až 12 taktů. Tento přechod zůstal pro posuvníky. Při nové volbě si přehrávač zkusí první takt a dá jeho nástrojům přednost ve frontě. Jakmile jsou připravené, ukončí původní part a začne nový. Zní jen krátké dozvuky a zvuk již odeslaný Androidu. Další nástroje se dočtou během hraní. Při extrémně pomalém načítání se může ztratit tón, jehož vzorek ještě není k dispozici.

- [Test enginu](../../../engine/tests/prompt.h) přepíná 300 ms po začátku čtyřsekundového taktu a 350 ms před jeho koncem při 44,1 i 48 kHz. Když už jsou nástroje v paměti, první doba nového mixu následuje za 120 až 520 ms podle polohy ve starém taktu, bez zvukové fronty Androidu. U 150 samostatných žánrů, všech 11 175 dvojic s rovnými podíly a 150 pětic kontrolujeme také shodu předpovědi s nástroji skutečně hrajícími v prvním taktu. V post-rocku záměrně zadržíme smyčce do doby, kdy už běží první takt. Celých prvních 12 sekund se musí vzorek po vzorku shodovat s přehráním, kde se načetlo vše předem.
- [Test Androidu](../../../app/src/androidTest/java/cz/garon/musicgenerator/PlayerTest.kt) sleduje čas od volby žánrů po novou skladbu na výstupní pozici AudioTrack. Kontroluje i to, že při dvou rychlých změnách nakonec hraje správná kombinace. Měří po 50 ms při aktivní obrazovce. Při [čtyřech změnách](switch.tsv) jsme na emulátoru naměřili **568, 799, 796 a 808 ms**. Z techna se přecházelo na house s drum & bassem, k nim se přidal klavír a obě volby se zopakovaly. Test volá stejnou funkci jako kostka. Neměří čas dotyku, fyzický reproduktor ani Bluetooth.

### Zátěž při hraní

Ve [36 párových bězích](cost.tsv) na počítači Mac s procesorem Apple Silicon se průměrný čas zvukového vlákna za 64 s hudby snížil z 1,238 na 1,181 s (−4,6 %). Průměrná špička paměti procesu klesla ze 124,6 na 114,4 MB. U sedmi žánrů čas stoupl, nejvíc u rapu (+8,6 %) a dancehallu (+8,4 %). [Měření](../../../tools/fidelity/cost.cpp) začíná po osmi sekundách hraní a používá 48 kHz. Druhý ze dvou běhů na žánr obrací pořadí verzí. Časy ovlivňuje souběh úloh. Výdrž baterie telefonu jsme neměřili.

### Zopakování

[compare123.sh](../../../tools/fidelity/compare123.sh) sestaví 1.22 z revize `796af71` a druhou verzi z pracovního stromu (při vydání `d8f9617`). Vyžaduje místní číselné tabulky `acoustic.tsv`, `artists.tsv` a `counts.tsv` stejné jako při měření 1.22. Nahrávky interpretů nepotřebuje. Spouští se z kořene projektu s novým adresářem pro výstup. Proměnnou `PYTHON` lze vybrat Python s NumPy, `AUDIO_PYTHON` slouží pro Python s Essentií.

```sh
REF_DIR=/cesta/k/tabulkam bash tools/fidelity/compare123.sh .local/opakovani123
```

Skript přehraje i všech 264 nezměněných skladeb. V jeho tabulce `results/calibration.tsv` už starší sloupec znamená přímo 1.22. Při samostatném přepočtu ze stejných vstupů jsme ověřili shodu obou sloupců s příslušnou vydanou verzí u všech 150 žánrů. Přesná binární shoda předpokládá stejnou platformu, překladač a zvukovou banku.

### Kolísání měření

Před úpravou přepínání a po ní jsme znovu spočítali zvukové charakteristiky 188 skladeb (36 + 76 + 76). U 166 se shodla všechna čísla. U [22 odchylek](pcm.tsv) jsme oběma verzemi enginu znovu vytvořili celé soubory WAV a ověřili shodu SHA-256. Stejný WAV může v Essentii vrátit trochu jinou hodnotu. Extraktor ve výchozím nastavení přidává k tichým oknům šum. Tři analýzy téhož souboru nu metalu s počátečním číslem 4222521 například naměřily spektrální těžiště 1 676,99, 1 677,47 a 1 677,32 Hz. Kvůli srovnatelnosti s 1.22 zůstalo nastavení extraktoru stejné.

V [54 opakovaných porovnáních](repeat.tsv) se vzdálenost k vlastnímu profilu lišila nejvýše o 0,00004. Pořadí i směr změny vůči 1.22 zůstaly ve všech případech stejné. Kontrola vydání odmítne změnu směru mezi oběma měřeními. Přepočet z uložených hodnot je deterministický.
