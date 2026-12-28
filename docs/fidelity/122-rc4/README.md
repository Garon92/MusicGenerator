# Music Generator 1.22.0-rc.4

**K vydání zatím neprošlo.** Doložený poslechový výsledek má 0 ze 150 stylů. Chybí nahrávky kontrolních interpretů pro slepou zkoušku a hlasy lidí. Automatické měření umí odhalit konkrétní odchylky, nemůže nahradit známku od posluchačů. Veřejná aplikace zůstává na verzi 1.21.0.

[Porovnat šest směsí v pěti poměrech](https://garon.cz/musicgenerator/poslech/mix-122/) · [Porovnat sedm samostatných stylů ve třech verzích](https://garon.cz/musicgenerator/poslech/srovnani-122/) · [Výsledky všech 150 žánrů](calibration.tsv) · [Sedm oblastí](areas.tsv) · [Pravidla poslechu](poslech.md) · [Stav schválení](status.json)

První přehrávač pracuje s RC4, druhý s 1.21, RC1 a RC3. Ve druhém jsou verze skryté a žánry známé předem. Změny mezi RC3 a RC4 míří na společné akordy při míchání stylů. U sól se shoduje kompletní výpis sledovaných hodnot ve všech třech sadách po 100, 40 a 100 skladbách na styl.

## Jak se změnila hudba proti 1.21

[RC1](../122/README.md) upravila obsazení, přednes a zvuk pro celý katalog. [RC2](../122-rc2/README.md) a [RC3](../122-rc3/README.md) dál změnily práci basy a bicích v tanečních stylech, střídání rukou v ragtimu, kytary, herní hudbu a chiptune. U RC4 jsme opravili rozložení tónů při společném hraní s flamencem. Při srovnání verzí používáme vždy stejná výchozí čísla. Sloupec vpravo počítá žánry s příznivější hodnotou.

| Měření | 1.21 | RC4 | Zlepšení |
|---|---:|---:|---:|
| Automatické body partitury, 100 skladeb na styl | 88,85 | 90,04 | 108/150 |
| Z toho původně nejslabších 38 | 84,16 | 87,54 | 35/38 |
| Partitura, dalších 40 skladeb na styl | 88,82 | 90,00 | 102/150 |
| Vzdálenost zvuku od interpretů, menší je blíž | 1,822 | 1,634 | 92/104 |
| Frekvenční pásma a barva | 2,044 | 1,719 | 86/104 |
| Produkce | 1,837 | 1,493 | 91/104 |
| Rytmus | 1,790 | 1,750 | 51/104 |
| Tonalita | 2,272 | 2,173 | 61/104 |

Na [oddělených 100 skladbách na styl](replication/scores.tsv) vyšel průměr bodů partitury 88,87 u 1.21, 89,93 u RC1 a 90,06 u RC4. Tři sady dohromady obsahují 36 000 partitur na verzi. V hlavním akustickém testu jsou pouze dvě celé zvukové nahrávky na styl a verzi. Pro sedm stylů máme ještě [dvanáct dalších skladeb na styl](replication/audio.tsv). Sady používané opakovaně při vývoji už nemohou sloužit jako nová nezávislá poslechová kontrola.

- **Techno a drum & bass.** V hlavním měření klesla vzdálenost zvuku od kontrolních interpretů u techna z 1,838 na 1,190 a u drum & bass z 1,329 na 1,117. U obou stylů v [první stovce](performance.tsv) nula výskytů flétny a píšťaly. U drum & bass vyšlo na dalších 12 skladbách 1,353 proti 1,154.
- **Flamenco, rock a popová balada.** V hlavní sadě se zvuk všech tří vzdálil. U flamenca se zhoršení opakuje i v dalších 12 skladbách z 1,273 na 1,695. U ragtimu a UK garage se naopak závěr podle výběru skladeb obrací. [Jednotlivé dvojice](replication/pairs.tsv) umožňují odlišit výkyv od stálého problému.
- **Jungle.** Na 40 skladbách je pokles 3,03 bodu a na dalších 100 pokles 1,78. [Rozklad bodů](controls/jungle.tsv) ukazuje stejnou rytmickou oporu a čistotu, menší odstup od drum & bass. Po omezení hlavní linky v drum & bass jsou si žánry v tomto znaku bližší. Zároveň [silný virbl současně na druhé a čtvrté době](rhythm.tsv) klesl u jungle z 69,93 % na 55,21 % taktů a u drum & bass zůstal na 100 %. Podle tohoto detailu se od sebe naopak vzdálily.

### Opakování všech zjištěných propadů zvuku

U 12 stylů s horší vzdáleností v hlavním testu a dvou předem zvolených kontrol jsme znovu vygenerovali čtyři celé skladby pro každou verzi. Vzniklo [112 dalších měření](recheck.tsv) při indexech 13 180 až 13 183. V obou nových dvojicích zůstaly dál od kontrolních interpretů **flamenco** (průměr 1,421 → 1,696) a **popová balada** (1,582 → 1,792). U flamenca se nejvíce zvětšila vzdálenost spektra (1,123 → 2,335), zatímco rytmus se přiblížil (0,763 → 0,748). Popová balada měla horší průměr ve všech čtyřech zvukových složkách.

U gangsta rapu, post-rocku, ragtimu, rocku a trancu vyšly obě nové dvojice lépe. U keltské hudby, klasiky, UK garage, pop rocku a tanga vyšly nově jedna lépe a jedna hůře. Techno i jungle jako kontroly měly obě dvojice blíž. Toto je dodatečné ověření vybrané skupiny na jiných skladbách se stejnými interprety. Nezvyšuje počet zlepšených stylů v hlavní tabulce.

[Kontrolní součet vstupů](recheck.sha256) · [Výpočet](../../../tools/fidelity/recheck122.py) · [Spuštění](../../../tools/fidelity/recheck122.sh) s parametry kořene měření, složky výsledků, názvu sestavení a počátečního indexu.

## Co měříme a co stále chybí

Pro 146 stylů je dostupných alespoň 30 přímých profilů interpretů různých druhů. Chybí [přímé pokrytí čtyř stylů](coverage/README.md). Podrobné akustické srovnání má 104 stylů, z toho 56 v užším výběru podle schopnosti rozlišovat interprety při kalibraci. [Změna měření rytmu](sensitivity/README.md) odstraňuje nesrovnatelnou veličinu u všech verzí i referencí. U [původního výpočtu](legacy17/calibration.json) vyšlo zlepšení u 89 ze 104. Kontrola vydání vyžaduje průchod oběma výpočty.

[Zkouška čtyř odpovědí](alternatives/overview.md) pokrývá 83 žánrů a 32,18 % pravděpodobnosti losovaných otázek. Algoritmus uhodl 37,68 % u 1.21, 41,61 % u RC4 a jen 46,28 % u skutečných kontrolních interpretů. Ani úspěšnost poslední skupiny nedovoluje vyvozovat, zda by správně odpovědělo 95 % lidí. [Poslechové výsledky](listening.tsv) zůstávají bez známek, dokud nepřijdou skutečná hodnocení. Vydání vyžaduje 95 bodů u každého žánru, nejméně 85 v každé ze sedmi oblastí a doložené rozpoznání kandidáta i kontrolních nahrávek.

[Záměrné porušení pravidel](controls/controls.tsv) ukázalo, že původní metrika přehlédne obrácení částí i zdvojení tempa. Nová [kontrola průběhu](trajectory.tsv) zohledňuje pořadí částí. U 5 595 z 5 600 skladeb s refrénem je aktivita v refrénech průměrně vyšší než v předcházejících slokách. Poslední refrén překonal první u 5 593 skladeb. V pilotní nahrávce byl úsek po nástupu hlasitější u 55 z 56 těchto stylů. Jedna ukázka na styl a dvě šestisekundová okna nedokládají zapamatovatelnost motivu.

## Směsi, spotřeba a zkoušky

- [Společná hra](blends/README.md) zahrnuje všech 11 175 dvojic při stejném podílu, 12 276 opakování a 3 600 dalších směsí při různém podílu flamenca. [Test ze zvuku](blends/audible/README.md) porovnal 150 nových úryvků. U klavíru s popem se obě zvýšení podílu popu projevila očekávaným směrem u všech pěti zadání. U UK garage s ragtimem druhé zvýšení nezafungovalo ani jednou. [Pokus s levou rukou](blends/stride/README.md) popisuje pozdější prototyp a jeho omezení.
- [Zátěž procesoru](cost/README.md) klesla v průměru o 1,79 % na Macu. Fyzický telefon a výdrž baterie jsme nezměřili.
- Prošlo 14 skupin nativních testů, kontrola harmonie, 56 jednotkových testů a 54 testů na emulátoru Androidu. Android Lint ohlásil 11 upozornění a žádnou chybu. Podepsaný APK byl nainstalovaný přes RC3 a spuštěný. V místním přehrávači jsme ověřili všech 300 nahrávek a v obou veřejných přehrávačích celkem 51 ukázek. Kontrola vydání správně odmítla chybějící poslechové doklady.
- APK 1.22.0-rc.4, sestavení 32, SHA-256 `7c8bfb039a8d47c233a9d141ba40ad71ecdd3a854f29f7f9997845b60f6949d8`.
