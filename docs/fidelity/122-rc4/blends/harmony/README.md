# Experiment pro RC4, oddělený od měření kompletních verzí

Výsledky obou sestavení před touto zkouškou jsou [v hlavním porovnání RC2 a RC3](../../../122-rc3/blends/README.md). Zde zkouším pouze změnu ve výběru společné harmonie nad původní knihovnou RC3. [Úprava](../../../../../engine/src/compose.cpp) přidává 11 řádků do `Composer::planHarmony`. Žádný soubor v RC3 se nezměnil.

## Kde má kytara nechat znít otevřenou strunu

V závěru flamencové kadence má vysoká otevřená struna na tónice zvláštní význam. Nad sníženým druhým stupněm tvoří velkou septimu. U sólového flamenca, společného metra 6/8 i ve 4/4 s vlastním kytarovým doprovodem bez cizí plochy ponechávám původní barvu akordu. V automatických mixech ve 4/4, kdy akordický doprovod nebo drženou plochu hraje druhý styl, se ale stejný tón zapisoval celému souboru. V souběžných polohách tak zněl půltón od základního tónu, někdy i ve dvou oktávách najednou.

Navržená varianta B vynechává ze společného zápisu velkou septimu pouze na sníženém druhém stupni v takovém obsazení. Zachovává sled základních tónů, septimy na iv7 a bIII7 a všechny ostatní postupy. Při ruční volbě modu nebo uzamčené harmonii se neuplatní. Neprovádí úpravy podle názvů dvojic ani podle naměřeného počtu půltónů.

## Srovnání variant

Všech 149 partnerů flamenca, směs půl na půl, 12 zadání na partnera. Výchozí hodnoty překryvů, nízkých intervalů, půltónů i unison se v každé z 1 788 skladeb shodují s hlavním měřením kompletní RC3.

| Varianta | Nízké intervaly | Půltóny | Unisona | Průměrný podíl půltónů |
|---|---:|---:|---:|---:|
| RC3 | 3 980 | 5 750 | 154 481 | 0,42495 % |
| [A, starší postupy v daném obsazení](summaryA.tsv) | 3 978 | 4 774 | 153 081 | 0,35545 % |
| [B, změna jediného stupně](summary.tsv) | 3 751 | 4 096 | 153 445 | 0,30169 % |
| [C, vypuštění septimy pouze v akordových úhozech a ploše hosta](summaryC.tsv) | 3 990 | 4 963 | 153 630 | 0,36545 % |

B je proti A užší zásah do harmonie. Varianta C ponechává stejnou barvu akordu v rozkladu a motivu, což v souhře s future bassem zvýšilo počet půltónů ze 187 na 228. U B klesl na 76. U EDM přechod na B snížil počet ze 150 na 7, u socy z 87 na 22. V konkrétním zadání 80134219 s EDM ubylo všech 36 půltónů, ale přibylo osm nízkých intervalů. Výsledek platí pro celou skladbu.

**Omezení B.** Po součtu dvanácti skladeb přibyly půltóny se salsou (130 → 160) a bandou (16 → 17), ve 48 dvojicích ubyly. S gangsta rapem přibylo nízkých intervalů (76 → 110). Přestože celkově ubylo unison, jejich průměrný podíl na skladbu mírně stoupl z 10,88111 na 10,90564 %. Jde o výsledky ze zápisu, vnímanou změnu zvuku je nutné ověřit poslechem.

## Rozsah a ochrana ostatních stylů

Změnil se měřený zápis 665 skladeb. Ze všech 95 340 taktů hlavních částí má 95 271 vstup obou stylů v obou verzích, žádná skladba v tomto směru nevykázala rozdíl. Beze změny zůstalo všech 134 automatických mixů v 6/8, všech 149 doplňkových mixů s vynucenými 6/8, všech 150 kontrol jednotlivých stylů a 148 kontrol jiných dvojic. Včetně 528 skladeb v 4/4, kde doprovod patří flamenkové kytaře a žádný další hráč nedrží plochu, nebyl zjištěn rozdíl ani v otisku not, jejich přednesu, nástrojů a harmonie. U ostatních dvojic jde o vzorek. Otisk není kontrolou audia.

## Druhá sada po výběru varianty

Pro hotovou B jsem použil [dalších 1 788 párových srovnání](fresh-summary.tsv) s novými zadáními `834670901 + 1673 × i` pro i od 1 do 12. Tato zadání nebyla použita pro porovnání tří variant. Kontroly mimo těchto 1 788 dvojic zůstaly stejné a znovu je nezapočítávám.

| Ukazatel | RC3 | B |
|---|---:|---:|
| Půltóny | 4 722 | 3 905 |
| Průměrný podíl půltónů | 0,31809 % | 0,26016 % |
| Nízké intervaly | 4 116 | 4 291 |
| Průměrný podíl nízkých intervalů | 0,30242 % | 0,31898 % |
| Unisona | 155 219 | 152 053 |
| Průměrný podíl unison | 10,61682 % | 10,48161 % |

**Na nových zadáních se potvrdil pokles půltónů. Výsledek pro nízké hlasy je nejistý.** V této sadě nízkých intervalů u 41 dvojic přibylo, u osmi ubylo. Největší nárůst má trip hop (129 → 157). Ze 146 automatických mixů v 6/8 se nezměnil žádný. Ve 98 352 taktech hlavních částí má 98 248 vstup obou stylů v obou verzích.

## Ověření

[Kontrola přehmatů, harmonických postupů a změn akordů](../../../../../engine/tests/register122.h) patří do nativní skupiny `data`. Vývojový pokus používá pro každý pár shodná zadání v pořadí podle katalogu. Zkouška s jinými poměry obou stylů je popsaná ve [vlastním přehledu](../ratios/README.md).
