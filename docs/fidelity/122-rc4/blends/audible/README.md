# Kam se zvuk posune při změně poměru žánrů

**Největší asymetrii má UK garage s ragtimem.** I při 75 % ragtimu vychází všech pět ukázek zvukově blíž UK garage. V žádné z pěti skladeb neposunulo zvýšení ragtimu z 50 na 75 % souhrnnou polohu směrem k čistému ragtimu. U klavíru s popem a deep housu s punkem se naopak obě zvýšení podílu druhého stylu projevila očekávaným směrem u všech pěti zadání.

## Dokáže měření odlišit čisté styly?

Z původní lokální hudby RC4 jsme vybrali 150 dvacetisekundových přechodů do refrénu nebo dropu. U nového zadání se zvuk porovnává výhradně s jinými skladbami obou čistých generovaných stylů. Při výběru ze dvou stylů dané dvojice byl kombinovaný výsledek správný u 60 ze 60 čistých ukázek. Samotné spektrum dosáhlo 60 ze 60, samotný rytmus 59 ze 60. Jedinou záměnou rytmu byl čistý pop blíže čistému klavíru.

Tato kontrola dokládá rozdíl mezi krajními polohami generátoru u vybraných dvojic. **O věrohodnosti stylu v porovnání se skutečnými interprety nebo o rozpoznání žánru člověkem nevypovídá.** Například správné rozlišení obou čistých poloh ve dvojici se sólovým klavírem může vycházet už z přítomnosti bicích.

## Pět poloh

Čísla jsou mediány z pěti zadání. Záhlaví udává požadovaný podíl **druhého stylu**. V řádcích je naměřená poloha na spojnici zvukových charakteristik obou čistých stylů. Nula označuje průměr prvního, jednička průměr druhého stylu. Poslední dva sloupce počítají skladby, v nichž nastal posun k druhému stylu mezi krajními mixy a v obou vnitřních krocích zvlášť. Sloupce s mediány mohou mít odlišné pořadí než jednotlivé skladby.

| První → druhý styl | 0 % | 25 % | 50 % | 75 % | 100 % | 25 → 75 | 25 → 50 → 75 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Klavír → pop | 0,00 | 0,21 | 0,34 | 0,73 | 0,98 | 5/5 | 5/5 |
| Techno → drum & bass | 0,11 | 0,13 | 0,18 | 0,83 | 0,99 | 5/5 | 4/5 |
| EDM → flamenco | −0,05 | 0,34 | 0,23 | 0,56 | 0,99 | 5/5 | 1/5 |
| Deep house → punk | 0,01 | 0,32 | 0,49 | 0,91 | 1,01 | 5/5 | 5/5 |
| Ambient → flamenco | 0,02 | 0,10 | 0,91 | 0,99 | 1,00 | 5/5 | 2/5 |
| UK garage → ragtime | 0,02 | 0,16 | 0,29 | 0,27 | 0,97 | 3/5 | 0/5 |

## Které kombinace poslechnout

- **UK garage s ragtimem.** Všech 15 mezilehlých výřezů bylo v souhrnu i rytmem blíž UK garage. Medián párového posunu z 25 na 75 % ragtimu byl pouze +0,027 vzdálenosti mezi středy. U samotného spektra se naopak všechny skladby přiblížily ragtimu z 25 na 50 % a při dalším zvýšení se zase vzdálily. V zadání 52021605 měl celý zvuk polohy 0,411 → 0,409 → 0,392.
- **EDM s flamencem.** Ve všech 15 mezilehlých výřezech zůstal rytmus blíž EDM a spektrum blíž flamencu. Malý souhrnný posun zde může provázet čitelný charakter obou účastníků.
- **Techno s drum & bassem.** Všech pět vyrovnaných mixů bylo blíž technu. Po zvýšení podílu drum & bassu na 75 % byly všechny blíž druhému stylu. Zároveň se v tomto bodě zvuk výrazně vzdálil od obou čistých vzorů. Medián kolmé vzdálenosti od spojnice je 2,52násobek vzdálenosti mezi středy. Z hodnoty 0,83 proto nelze vyvozovat podobnost 83 %.
- **Ambient s flamencem.** Největší posun přichází už mezi 25 a 50 % flamenca. Při dalším zvýšení se jen dvě z pěti skladeb přiblížily flamencu ještě víc. Ve všech pěti vyrovnaných mixech je flamencu blíž rytmus i spektrum.

## Co vyjadřují čísla

Pro každý z šesti přechodů mezi žánry vzniklo pět dalších skladeb v pěti poměrech. Každé zadání se opakuje ve všech pěti polohách stejné dvojice. Indexy zadání jsou 6304 + 137 × číslo opakování + číslo dvojice, obojí od nuly v pořadí poslechové stránky. Generátor je převede na semena vzorcem 975731 + 7919 × index. Do měření nevstupují ukázky z poslechové stránky.

Vyříznutí úseku používá postup z `mixtures/build.py`. Od 13. sekundy se hledá první nástup refrénu nebo dropu. Analyzujeme 8 sekund před ním a 12 sekund po něm v původním stereofonním PCM při 48 kHz. K volbě úseku slouží záznam průběhu skladby. V samotných příznacích se nepoužívají BPM, názvy, metadata, banky, noty ani celková hlasitost. Předem se zruší rozdíly v celkovém zesílení.

- **Rytmus.** Kladné změny spektra normalizujeme společnou energií dvou sousedních oken. Po vyhlazení vezmeme šest maxim autokorelace v rozmezích 80–150, 150–230, 230–350, 350–520, 520–800 a 800–1 250 ms. Další dvě hodnoty jsou četnost výrazných nástupů a variační koeficient jejich rozestupů. Používáme lokální maxima nejméně 60 ms od sebe a nad průměrem o více než 0,75 směrodatné odchylky. Rychlost pulsu se může projevit ve zvuku.
- **Spektrum.** Pět relativních podílů energie v decibelech mezi hranicemi 40, 110, 320, 1 000, 4 000 a 12 000 Hz doplňuje těžiště výkonového spektra, frekvence, pod kterou je 85 % energie a spektrální plochost. Obě části používají Hannovo okno o 2 048 vzorcích s krokem 10 ms a průměr výkonů obou kanálů.
- **Srovnání.** Při hodnocení jednoho zadání vynecháme všech pět jeho poloh. Měřítko každé charakteristiky určuje směrodatná odchylka na osmi čistých ukázkách ze zbývajících čtyř zadání dané dvojice. Konstantní charakteristiky nemají váhu. Obě části mají v souhrnu stejnou váhu. Každá se vyhodnocuje i samostatně.
- **Poloha.** V tomto prostoru počítáme kolmý průmět na přímku spojující průměry obou čistých stylů v trénovací sadě. První průměr má souřadnici 0 a druhý 1. Souřadnice smí přesáhnout oba body. Není to procento přítomnosti stylu. Čistou ukázku přiřadíme bližšímu středu, při shodě dáváme půl bodu. V [jednotlivých zadáních](folds.tsv) značí `p` souřadnici, `off` kolmou vzdálenost od této přímky a `stepTo` vzdálenost od předchozí polohy ve všech charakteristikách. Obě vzdálenosti udáváme v násobcích vzdálenosti obou středů.

Každou dvojici zastupuje pouze pět zadání. Návrat k jednomu stylu v projekci může souviset i s výběrem nástroje, delší odmlkou nebo změnou formy v daném úryvku. Projekce nepozná kvalitu hry, motiv, správnost žánru vůči skutečným interpretům ani důležitost jednotlivých změn pro posluchače. Plynulý lineární posun není podmínkou zdařilého mixu. Jde o výběr případů k poslechu, bez vlivu na sedm oblastí a cíl 95.

## Technická kontrola výřezů

V samostatném běhu jsme použili původní zadání z místní poslechové stránky a její postup pro přípravu MP3. U všech 30 ukázek se výsledné soubory z jednovláknové varianty shodovaly s původními do posledního bajtu. [Kontrolní otisky](transport.tsv) nejsou součástí 150 měřených výřezů.

## Opakování

Měření potřebuje NumPy, SoundFile, zdroj příkazového programu, hlavičky, sestavenou knihovnu, program `mgen` a banku RC4. Při volbě `--single-loader` se přeloží dočasná kopie příkazového programu s jedním načítacím vláknem nad původní knihovnou. Vykreslování končí až za celým dvacetisekundovým úsekem. Klipy jsou uloženy jen v místní pracovní složce. Příkaz bez této volby spouští přímo sestavený `mgen` s jeho výchozím počtem načítacích vláken a původním pořadím pokusů.

```sh
nice -n 17 .local/venv/bin/python -B tools/fidelity/mixtures/audible122.py \
  --single-loader --build .local/122d/current \
  --cache .local/five-positions-wav --out .local/five-positions
```

Nový výpočet ze zveřejněných čísel bez nahrávek a bez generátoru používá `--summarize --out CESTA_K_TABULKÁM`. [Otisky vstupů](inputs.json) · [Číselné charakteristiky](features.tsv) · [Jednotlivá zadání](folds.tsv) · [Souhrn](summary.tsv)
