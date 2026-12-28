# Music Generator 1.22.0-rc.1

**Kandidát ke zkoušce.** Veřejná verze aplikace zůstává 1.21.0. Zatím chybí hodnocení lidí i poslechové kontroly se skutečnými interprety. Pro žádný ze 150 žánrů proto nelze potvrdit cíl 95/100.

[Poslech naslepo](https://garon.cz/musicgenerator/poslech/122/) · [Tabulka 150 žánrů](calibration.tsv) · [Sedm poslechových oblastí](listening.tsv) · [Metodika](method.md) · [Souhrn kontrol](status.json)

## Hlavní výsledky

Největší změnu naměřil rozbor zvukové barvy a poměru frekvenčních pásem. U rytmu se celkový posun neprokázal. U přesnosti identifikace žánru je potřeba oddělit výsledky zkoušky na skutečných nahrávkách od rozpoznání skladeb generátoru.

| Měření | 1.21 | Kandidát | Příznivější výsledek | 95% rozpětí změny |
|---|---:|---:|---:|---:|
| Automatické body partitury, 100 skladeb na styl | 88,85 | 89,92 | 101 ze 150 | +0,76 až +1,40 |
| Původních 38 nejslabších | 84,16 | 87,37 | 35 z 38 | +2,38 až +4,06 |
| Dalších 40 skladeb na styl | 88,82 | 89,88 | 98 ze 150 | +0,75 až +1,40 |
| Těchto 40 skladeb u původních 38 nejslabších | 84,00 | 87,24 | 35 z 38 | +2,39 až +4,15 |
| Vzdálenost zvuku od reálných interpretů, užší výběr | 1,96 | 1,78 | 52 ze 64 | −0,23 až −0,13 |
| Vzdálenost zvuku, všechna přímá porovnání | 1,95 | 1,79 | 86 ze 104 | −0,20 až −0,13 |
| Z toho spektrum | 2,04 | 1,70 | 86 ze 104 | −0,42 až −0,26 |
| Pásma a dynamika | 1,84 | 1,52 | 88 ze 104 | −0,40 až −0,24 |
| Tónové vlastnosti | 2,27 | 2,16 | 62 ze 104 | −0,17 až −0,05 |
| Rytmus a tempo | 2,38 | 2,40 | 52 ze 104 | −0,02 až +0,05 |

V partituře jsou lepší vyšší body. U zvuku je lepší menší vzdálenost. Jednička odpovídá typické vzdálenosti dvojice skutečných interpretů od kontrolní skupiny daného žánru. Rozpětí vychází z 5 000 opakovaných výběrů celých žánrů. Ukazuje citlivost průměru na složení katalogu. Každý styl má stejnou váhu. Počáteční porovnání zvuku využívá dvě celé vygenerované skladby na žánr a verzi, zatímco partitura vychází z celých skladeb bez syntézy.

- [Rozšířené podklady](../expanded.md) obsahují 11 288 rozlišených interpretů, z toho 4 305 kontrolních. Alespoň 30 interpretů s přímým štítkem má 146 stylů. Jen u 104 stylů máme dost přímých údajů o zvuku pro kontrolu se čtyřmi nebo více novými interprety. Zbývajících 46 nemá zvukové skóre.
- V užší skupině 64 žánrů vyšla na kontrolních interpretech vyvážená úspěšnost dvojic skutečných žánrů 68,87 %. Po přeházení označení vyšlo 50,00 %, p = 0,001. Při úplném vynechání zástupných štítků i ze soupeřů vyšlo 69,10 % u 66 žánrů. **Tato čísla testují rozlišovací schopnost metody.** Úspěšnost lidí v poslechu generátoru zůstává neznámá.
- Počet přímých porovnání dále než 95. percentil reálných dvojic klesl z 61 na 43 ze 104. U samotného rytmu zůstává takto vzdálených 64 stylů. Vzdálenost temp na kruhu vůči 147 přímým štítkům zůstala v průměru na 11,96 %. Tyto výsledky samy neurčují, zda je potřeba změnit rychlost, členění rytmu nebo úhozy.
- [Původní automatické podmínky](calibration.json) vyšly na nových datech příznivě. Kombinované skóre pro 64 vhodných žánrů stouplo ze 74,02 na 75,13. Aktuální kontrola sedmi poslechových oblastí vydání nepovolila. Doklad pro veřejnou 1.21 zůstává nezměněný.

## Co se zopakovalo na dalších skladbách

U všech 18 počátečních propadů a u dvou kontrolních stylů jsme přehráli [další čtyři skladby na verzi](recheck.tsv). Jde o dvě nové dvojice se stejnou sadou interpretů. Šest stylů se vzdálilo při obou opakováních, pět se při obou přiblížilo a u sedmi se směr změny střídal.

| Žánr | Vzdálenost 1.21 | Vzdálenost kandidáta | Kde hledat příčinu |
|---|---:|---:|---|
| UK garage | 1,46 | 1,57 | Největší rozdíl se ukázal ve spektru. Poměr energie pásem a dynamika se naopak přiblížily referencím. |
| Punk rock | 1,81 | 1,88 | Rytmus se přiblížil. Tónové vlastnosti se vzdálily. |
| Flamenco | 1,55 | 1,62 | Prověřit vedení kytarového hlasu společně s perkusivním úhozem. |
| Chiptune | 2,22 | 2,27 | Vzdálilo se spektrum i tónové vlastnosti. |
| Ragtime | 2,59 | 2,63 | Největší odchylka ze šestice zůstala u ragtime. Zvětšil se rozdíl tónových vlastností. |
| Herní hudba | 1,25 | 1,28 | Mírný nárůst, nejvíc v rytmických ukazatelích. |

Čísla jsou průměry dvou nových vzdáleností. Důvod konkrétní odchylky vyžaduje poslech. Užší výběr podle rozlišitelnosti má jinou vypovídací hodnotu než orientační porovnání. Kontrolní techno se na dalších skladbách přiblížilo z 1,69 na 1,22 a jungle z 2,10 na 1,68. U drum & bass se výsledek obrátil mezi dvojicemi. Jejich průměr šel z 1,67 na 1,73. U rytmu zůstalo zlepšení a u pásem s dynamikou přetrval propad. Na rocku se původní propad nezopakoval ani jednou. První nezměněný souhrn všech 104 žánrů výše je pro katalog směrodatnější než tato záměrně vybraná skupina.

## Co je slyšet a co zůstává problematické

| Žánr nebo část | Pozorování |
|---|---|
| Techno | Vzdálenost zvuku klesla z 1,94 na 1,32. Pravidelný kopák byl přítomný v obou verzích. Hlavní změna je v barvě a mixu. |
| Drum & bass | Hlavní melodický hlas uvolnil místo basové odpovědi. Podíl hlavních taktů s tímto hlasem klesl z 50 na 12,25 %. Rytmická vzdálenost klesla z 1,88 na 1,22. U pásem a dynamiky stoupla z 1,52 na 2,52. Celková vzdálenost v prvních dvou skladbách vzrostla z 1,31 na 1,48. |
| Jungle | Vzdálenost výsledného zvuku se zmenšila z 2,27 na 2,00, přesto zůstává mimo typické rozpětí. Partitura ztratila 1,79 bodu a na dalších 40 skladbách 3,34. Obtížné odlišení od DnB je vidět u původního klasifikátoru. [Samostatné měření bicích](rhythm.tsv) našlo ve 4/4 u junglu v průměru 44,26 rytmických vzorců kopáku s virblem na skladbu, u DnB 17,01. |
| Rock a popová balada | U rocku se celková zvuková vzdálenost v první dvojici zvýšila o 0,40, u popové balady o 0,24. U rocku se nová dvojice dvakrát přiblížila, u balady jednou. |
| Nu metal a metalcore | V nu metalu obměněné návraty riffu vzrostly z 55,94 na 88,97 %, u druhé kytary přitom výrazně ubylo obměn. Metalcore má výrazné údery na 2 a 4 i poloviční puls. Zvlášť je potřeba kontrolovat přebujelou vysokou kytarovou linku nad riffem. |
| Symfonický metal a folk rock | Původní metrika nezachytila druhý přízvuk u žádné z 23 skladeb v 6/8 v každé stovce. [Kontrola podle metra](method.md) ho našla ve všech sledovaných taktech obou verzí. Část nízkého skóre má tedy vysvětlení v metodě. |
| Všechny samostatné styly | [Nezávislá kontrola hry](../performance122.md) zjistila méně půltónových překryvů melodie s jiným partem, z 0,309 na 0,124 %. Zastoupení návratů melodie se celkově téměř nezměnilo. U obměněných návratů vyšel mírný pokles z 59,18 na 58,66 %. |
| Mixy | [Všech 11 175 dvojic](../blend122.md) při stejném poměru. U 27 zůstala jedna strana pod 10 % nástupů, původně jich bylo 33. Je mezi nimi i záměrný sólový klavír s popovou harmonií. Těsné intervaly v nízkém rejstříku ubyly z 0,415 na 0,282 % překryvů. |
| Spotřeba | [Zátěž při přehrávání](../cost122.md) na Macu klesla v průměru o 1,8 %, u 42 stylů vzrostla. Na šesti dodatečných skladbách se potvrdilo zvýšení u soundtracku o 4 % a u drillu o 1,3 %. Fyzický telefon jsme neměřili. |

## Co změnil další pokus s ekvalizací

V [samostatné zkoušce](refine.tsv) jsme porovnali veřejnou 1.21 (A), kandidáta 1.22 (B) a další úpravu ekvalizace (C) na čtyřech nových skladbách pro každý z pěti stylů. U UK garage klesla průměrná vzdálenost z 1,40 na 1,36 a u ragtime z 2,49 na 2,40. Jen tyto dva styly se přiblížily v obou dvojicích a zároveň v měření pásem a dynamiky. U flamenca se zlepšil celkový výsledek, ale pásma a dynamika se vzdálily. U drum & bass a chiptune se celkový výsledek zhoršil. Pro punk a herní hudbu odhad nenašel úpravu vhodnou pro všech šest vývojových skladeb.

Varianta C je dostupná jen v místním přehrávači. Veřejný test, APK a základní srovnání zůstávají u původních verzí A a B.

## Kontroly aplikace

Prošlo všech 13 skupin nativních testů, 56 jednotkových testů Androidu, kontrola Lint a 54 testů na emulátoru. Podepsaný kandidát s číslem sestavení 29 a stejným certifikátem se na emulátoru nainstaloval přes 1.21.0 a přehrávání přešlo do stavu PLAYING. Verze 1.22.0-rc.1 má kontrolní součet SHA-256 `090fab87808ddf5ac34a9814153ddc84ef393e67fc8812c4c277be718d4a546c`.

Veřejný odkaz na aplikaci po zveřejnění pilotu dál vrací 1.21.0 se sestavením 28. Kontrolní součet staženého souboru se shoduje s vydáním na GitHubu. Při kontrole veřejné stránky odpovídal obsah všech 300 nahrávek svým místním kopiím. Největší rozdíl hlasitostí v páru byl po převodu do MP3 menší než 0,021 LU. Stránka s přiřazením verzí, seznam přiřazení a soukromý klíč k vyhodnocení zůstaly mimo web. [Metodika a opakování](method.md) popisují použitá data, měření a omezení.
