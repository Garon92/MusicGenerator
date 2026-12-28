# Výpočetní náklady přehrávání 150 žánrů

**Při přehrávání klesl průměrný čas procesoru zvukového vlákna o 6,8 %.** Na stejném Macu jsme přehráli 300 dvojic skladeb. Průměr špiček paměti procesu vzrostl o 0,7 %. Z těchto výsledků nelze odvodit výdrž baterie telefonu.

| Měření | Průměr 1.20.0 | Průměr 1.21.0 | Změna průměru | 95. percentil 1.20.0 | 95. percentil 1.21.0 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Čas CPU zvukového vlákna za sekundu hudby v ms | 23,58 | 21,98 | −6,8 % | 40,00 | 36,29 |
| Čas CPU při přípravě v ms | 547,86 | 551,68 | +0,7 % | 1 122,04 | 1 125,56 |
| Načtené nástroje v MiB | 87,19 | 87,80 | +0,7 % | 183,21 | 184,44 |
| Nejvyšší rezidentní paměť procesu v MiB | 113,05 | 113,86 | +0,7 % | 216,19 | 218,25 |

Při 5 000 opakovaných výběrech celých žánrů s vracením leželo prostředních 95 % změn času CPU při přehrávání mezi −8,7 % a −5,0 %. U každého žánru zůstaly pohromadě obě verze i obě skladby. Rozmezí ukazuje citlivost průměru na složení katalogu. Nezachycuje kolísání rychlosti procesoru ani rozdíly mezi telefony.

Na každé ze dvou sad po 150 skladbách vyšel pokles po zaokrouhlení 6,8 %. V krátké kontrole na šesti žánrech jsme porovnali verzi 1.20.0 se sebou samou. Průměry se lišily o 1,43 %.

U 115 žánrů průměrný čas CPU při přehrávání klesl, u 35 stoupl. V obou skladbách současně klesl u 73 žánrů a stoupl u 18. Největší nárůst v milisekundách nastal u ska z 20,78 na 24,46 ms za sekundu hudby a u Motownu z 20,29 na 23,60 ms. Dvě skladby na žánr dávají jen hrubý odhad. U obou stylů má smysl měřit dál.

[Zvuková banka](../../engine/src/bank.h) drží právě potřebné nástroje v paměti i při překročení cílové velikosti 170 MiB. Největší naměřená velikost načtených nástrojů vzrostla z 215,06 na 216,29 MiB. Nejvyšší paměť celého procesu vzrostla z 252,03 na 253,73 MiB.

## Co se měřilo

Hlavní srovnání proběhlo s kandidátem na verzi 1.21.0. V konečné verzi se ještě upravila dynamika frází u žánru Afrobeats. Pozdější změny metalcoru a hry na tabla se týkaly jen kombinací. Obě skladby Afrobeats jsme proto přeměřili postupně bez souběžných dvojic. Vyšlo 13,29 ms času CPU na sekundu u verze 1.20.0 a 13,77 ms u konečné verze 1.21.0 (+3,6 %). Tento dodatečný test je mimo tabulku.

Obě sestavení Release běžela na stejném Macu s čipem Apple M1 Pro. Každý ze 150 samostatných žánrů dostal stejnou váhu a dvě počáteční čísla, 41865 a 78795. U každé dvojice následovala jedna verze hned za druhou. Pro druhé číslo se pořadí obrátilo. Současně běžely nejvýše tři dvojice.

- Každá skladba začala v novém procesu. [Měřicí program](../../tools/fidelity/cost.cpp) zapnul běžný režim přehrávání ve stereu při 48 kHz. Použil tři pracovníky pro načítání nástrojů, cíl 170 MiB pro zvukovou banku a půlsekundové požadavky jako při [přehrávání na pozadí](../../app/src/main/java/cz/garon/musicgenerator/engine/Speaker.kt).
- Nejprve se načetly nástroje a přehrálo se osm sekund na ustálení. Následujících 24 sekund se měřil pouze čas procesoru zvukového vlákna ve funkci `Engine::render`. Ten zahrnuje skládání, přehrávání hlasů, mix a efekty. Program neposílal data do reproduktoru ani nezapisoval WAV. Verze se mohou lišit délkou úvodu, obsazením i počtem úhozů. Srovnává se práce při stejném zadání.
- Zvlášť se měřil součet času procesoru všech vláken od vytvoření přehrávače po načtení nástrojů před prvním úhozem. Jde o výpočetní náklady přípravy. Čas čekání při spuštění v telefonu závisí i na velikosti zásobníku a rychlosti úložiště.
- Velikost načtených nástrojů je největší pozorovaná hodnota v paměti dekódované banky během měřeného úseku. Maximální rezidentní paměť procesu (RSS) zahrnuje i přípravu. Obě veličiny jsou v MiB. U každého průchodu se kontrolovalo, že se všechny vyžádané nástroje načetly a výstup měl konečnou nenulovou energii.

Telefon navíc obsluhuje systémový výstup, displej a další části aplikace. Měření nepokrývá přepínání žánrů, mixy, celé dlouhé skladby ani skutečnou spotřebu baterie v mAh. Starší [měření na emulátoru Androidu](../spotreba-119.md) se týká verze 1.19.0.

## Opakování

Z kořene nové verze na macOS nebo Linuxu lze připravit dočasný adresář a sestavit oba zvukové moduly. Nová verze se vezme z pracovního adresáře včetně pozdějších oprav, původní z revize 2dac92f.

```bash
work=$(mktemp -d)
git archive 2dac92f engine app/src/main/assets/bank | tar -xf - -C "$work"
cmake -S "$work/engine" -B "$work/old" -DCMAKE_BUILD_TYPE=Release
cmake -S engine -B "$work/new" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/old" --target engine --parallel
cmake --build "$work/new" --target engine --parallel
python3 tools/fidelity/cost.py "$work/results" \
  --old "$work/engine" "$work/old/libengine.a" "$work/app/src/main/assets/bank" \
  --new engine "$work/new/libengine.a" app/src/main/assets/bank
```

[Skript pro porovnání](../../tools/fidelity/cost.py) připraví `pairs.tsv` s jednotlivými měřeními a `summary.json` se souhrnem, rozmezím při opakovaném výběru žánrů a kontrolními součty vstupů. Samostatná kontrola Afrobeats používá volby `--styles afrobeats --jobs 1`. Krátkou kontrolu náhodného kolísání lze udělat uvedením stejných tří cest v obou verzích a přidáním `--styles techno piano dnb deathmetal samba house --seconds 12 --warmup 4 --jobs 2`.
