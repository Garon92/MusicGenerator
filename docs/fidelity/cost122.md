# Náročnost přehrávání u 150 samostatných žánrů

U kandidáta 1.22.0-rc.1 průměrný čas procesoru při přehrávání oproti verzi 1.21.0 **klesl o 1,8 %**. Měření na Macu ukazuje, kolik práce potřebuje zvukový modul. Výdrž baterie na telefonu z něj určit nelze.

| Měření | Průměr 1.21.0 | Průměr kandidáta | Změna průměru | 95. percentil 1.21.0 | 95. percentil kandidáta |
| --- | ---: | ---: | ---: | ---: | ---: |
| Čas CPU zvukového vlákna za sekundu hudby v ms | 21,56 | 21,18 | −1,8 % | 36,26 | 35,90 |
| Čas CPU při přípravě v ms | 540,59 | 543,27 | +0,5 % | 1116,63 | 1103,55 |
| Načtené nástroje v MiB | 87,804 | 87,805 | +0,002 % | 184,44 | 184,44 |
| Nejvyšší rezidentní paměť procesu v MiB | 113,90 | 114,00 | +0,1 % | 217,03 | 217,31 |

Při 5 000 výběrech celých žánrů s vracením leželo prostředních 95 % změn výpočetního času v rozmezí od −2,3 % do −1,3 %. Obě verze i obě zadání zůstaly při výběru každého žánru pohromadě. Rozmezí vyjadřuje citlivost na složení katalogu. Nevystihuje změny vytížení stroje ani rozdíly mezi telefony.

Pro první zadání vyšla změna −1,7 %, pro druhé −1,8 %. Pokud běžela první starší verze, vyšla změna −1,8 %, v opačném pořadí −1,7 %. Při kontrolním měření na šesti stylech jsme dvakrát použili stejnou verzi 1.21.0. Průměry se lišily o 0,69 %.

Průměrný čas CPU u 108 stylů klesl a u 42 stoupl. U 70 žánrů čas klesl při obou zadáních, u 17 při obou stoupl. Tabulka ukazuje největší rozdíly v milisekundách. Dvě skladby na žánr dávají jen hrubý odhad.

| Žánr | CPU 1.21.0 v ms/s | CPU kandidáta v ms/s | Změna |
| --- | ---: | ---: | ---: |
| Soundtrack | 17,97 | 19,57 | +8,9 % |
| Hard rock | 31,25 | 32,75 | +4,8 % |
| Neo-soul | 20,08 | 21,35 | +6,3 % |
| Drill | 27,67 | 28,59 | +3,3 % |
| Bachata | 23,27 | 19,94 | −14,3 % |
| Merengue | 34,31 | 32,18 | −6,2 % |
| Post-rock | 43,24 | 41,12 | −4,9 % |
| Mandopop | 21,12 | 19,16 | −9,3 % |

Maximální velikost načtené banky činila 216,288 MiB ve verzi 1.21.0 a 216,291 MiB u kandidáta. Největší naměřená rezidentní paměť celého procesu se změnila z 254,19 na 253,86 MiB. Banka dočasně překračuje cíl 170 MiB, když potřebuje víc aktivních nástrojů.

## Kontrola čtyř největších nárůstů času CPU

Čtyři žánry s největším nárůstem v milisekundách jsme znovu změřili na šesti dalších skladbách pro každý žánr. Dvojice běžely postupně, pořadí verzí se střídalo. Výsledky této kontroly jsou mimo hlavní průměr.

| Žánr | CPU 1.21.0 v ms/s | CPU kandidáta v ms/s | Změna | Vyšší čas u kandidáta |
| --- | ---: | ---: | ---: | ---: |
| Soundtrack | 14,96 | 15,56 | +4,0 % | 5 z 6 |
| Hard rock | 28,10 | 27,28 | −2,9 % | 1 z 6 |
| Neo-soul | 16,96 | 16,87 | −0,5 % | 2 z 6 |
| Drill | 23,52 | 23,82 | +1,3 % | 4 z 6 |

U soundtracku vyšel vyšší čas v obou původních skladbách i v pěti ze šesti nových. Nárůst u drillu je menší. U hard rocku a neo-soulu průměr na nových skladbách naopak klesl.

## Dřívější sestavení

Na stejných 300 zadáních jsme otestovali i dvě předchozí sestavení. Před změnou rozdělování doprovodu mezi hráči vyšla průměrná změna času CPU zvukového vlákna −1,7 %, po ní −1,9 %. V hlavní tabulce je pouze poslední zkouška po opravě čtyř stylů (jungle, nu metal, norteño a keltská hudba). Následná úprava nástupů hostující melodie v kombinacích do tohoto sestavení nepatří.

## Co měří porovnání

Na stejném Macu s čipem Apple M1 Pro jsme sestavili původní verzi i kandidáta v režimu Release. Každý ze 150 žánrů dostal stejnou váhu a dvě počáteční čísla, 41865 a 78795. Obě verze pro stejné zadání běžely po sobě. U druhého čísla se pořadí obrátilo. Paralelně se zpracovávaly nejvýše dvě dvojice. V hlavní zkoušce proběhlo 600 měření, každé v novém procesu. Výběr nástrojů, členění skladby a počet tónů se mohly s novou verzí změnit.

[Měřicí program](../../tools/fidelity/cost.cpp) zapnul běžný režim přehrávání na pozadí s půlsekundovými požadavky na stereo zvuk při 48 kHz. Banku načítala tři vlákna. Čas CPU při přípravě zahrnuje všechna vlákna od vytvoření přehrávače po první načtení nástrojů. Poté zaznělo osm sekund na ustálení a dalších 24 sekund jsme ve funkci `Engine::render` sledovali čas CPU zvukového vlákna včetně kompozice, hlasů, mixu a efektů. Každý průchod zkontroloval načtení banky a konečnou nenulovou energii výstupu.

U banky se zaznamenávala nejvyšší pozorovaná velikost načtených nástrojů během měřeného úseku. Maximální rezidentní paměť procesu (RSS) zahrnuje i přípravu. Zátěž ostatními úlohami na stroji se mohla v průběhu zkoušky měnit. Měření nepokrývá celé skladby, kombinace žánrů, přepínání za chodu, výstup na reproduktor, displej ani ostatní práci Androidu. O spotřebě v mAh by rozhodl samostatný test na fyzickém telefonu.

## Opakování

Z kořene projektu na macOS nebo Linuxu lze připravit původní verzi z revize [7ea0941](https://github.com/Garon92/MusicGenerator/tree/7ea0941) a kandidáta z aktuálního pracovního adresáře. [Skript](../../tools/fidelity/cost.py) sestaví měřicí program zvlášť proti hlavičkám a knihovně každé verze. Po dokončení ověří, že se během měření nezměnily vstupy. Podrobná data zapíše do `pairs.tsv` a souhrn do `summary.json`.

```bash
work=$(mktemp -d)
git archive 7ea0941 engine app/src/main/assets/bank | tar -xf - -C "$work"
cmake -S "$work/engine" -B "$work/old" -DCMAKE_BUILD_TYPE=Release
cmake -S engine -B "$work/new" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/old" --target engine --parallel
cmake --build "$work/new" --target engine --parallel
python3 tools/fidelity/cost.py "$work/results" --jobs 2 \
  --old "$work/engine" "$work/old/libengine.a" "$work/app/src/main/assets/bank" \
  --new engine "$work/new/libengine.a" app/src/main/assets/bank
```

Krátká kontrola kolísání používá stejné cesty k původní verzi u voleb `--old` i `--new` a navíc `--styles techno piano dnb deathmetal samba house --seconds 12 --warmup 4`.

Pro kontrolu čtyř největších nárůstů použijte jiný výstupní adresář a místo `--jobs 2` zadejte `--jobs 1 --styles film hardrock neosoul drill --seeds 852163 377140 636713 520466 495836 662599`.

Otisky vstupů tohoto porovnání zahrnují sestavenou knihovnu, hlavičky a soubory banky. Jiné vydání překladače může změnit otisk knihovny.

| Verze | SHA-256 |
| --- | --- |
| 1.21.0 | `c4fcf1ae22a16631e642ad6ac72dd754dd7797a23de0b029edef1aa0e81bd193` |
| 1.22.0-rc.1 | `744a8700da419e4705c292446f9fb857f1a620878ae4465528449287ca12b9ca` |
| První sestavení | `2bd1f86ec2abd115e12382154e35e9c1b53b1c7d90b42b158424564489abd510` |
| Druhé sestavení | `441b9b4734aef02675aab84a7dcd879fe7679ad928cbda4d14ad2fa12679116c` |
