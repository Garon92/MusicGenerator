# CPU při přehrávání sedmi samostatných žánrů

Na Apple M1 Pro při srovnání 1.22.0-rc.1 a 1.22.0-rc.3 vyšel čas CPU zvukového vlákna v průměru **17,793 → 16,752 ms za sekundu zvuku (−5,85 %)**. Novější verze vyžadovala méně času u 32 ze 42 párů. Při prvním spuštění rc.1 vyšla změna −5,36 %, v opačném pořadí −6,34 %.

| Styl | rc.1 ms/s | rc.3 ms/s | Změna | Levnější rc.3 | Napřed rc.1 | Napřed rc.3 |
|---|---:|---:|---:|---:|---:|---:|
| dnb | 14,76 | 14,98 | +1,48 % | 2/6 | +2,98 % | −0,05 % |
| garage | 14,06 | 13,40 | −4,70 % | 4/6 | −0,34 % | −8,85 % |
| chiptune | 11,02 | 10,97 | −0,46 % | 3/6 | −0,93 % | −0,00 % |
| videogamemusic | 14,82 | 13,88 | −6,36 % | 6/6 | −7,00 % | −5,69 % |
| punk | 32,14 | 30,83 | −4,06 % | 5/6 | −1,14 % | −6,79 % |
| ragtime | 19,67 | 18,10 | −7,98 % | 6/6 | −5,40 % | −10,45 % |
| flamenco | 18,08 | 15,11 | −16,45 % | 6/6 | −23,25 % | −8,64 % |

Při 5 000 převzorkováních celých žánrů leželo prostředních 95 % změn průměru mezi −10,07 % a −2,27 %. Výběr je cílený. Rozsah popisuje citlivost na výběr stylů a nelze ho vztáhnout na celý katalog. Každé pořadí má u jednoho stylu jen tři různá zadání. Změny blízko nuly i změny s opačným znaménkem v různých pořadích je nutné interpretovat opatrně.

## Příprava a paměť

V každé buňce je průměr šesti párů, na posledním řádku pak všech 42 párů. Na obou stranách šipky je stejná jednotka. Příprava je čas CPU celého procesu, RSS je maximum zjištěné v daném procesu.

| Styl | Příprava v ms | Načtená banka v MiB | Nejvyšší RSS v MiB |
|---|---:|---:|---:|
| dnb | 67,1 → 68,7 (+2,35 %) | 8,3 → 8,4 (+0,63 %) | 29,2 → 28,6 (−2,06 %) |
| garage | 136,3 → 134,3 (−1,49 %) | 20,4 → 20,4 (−0,19 %) | 42,5 → 42,8 (+0,73 %) |
| chiptune | 64,6 → 68,0 (+5,27 %) | 8,3 → 8,3 (0,00 %) | 29,0 → 29,1 (+0,12 %) |
| videogamemusic | 206,3 → 227,9 (+10,43 %) | 29,8 → 32,8 (+9,84 %) | 53,0 → 56,1 (+5,95 %) |
| punk | 511,0 → 490,3 (−4,06 %) | 83,7 → 83,7 (0,00 %) | 107,6 → 107,8 (+0,20 %) |
| ragtime | 741,7 → 744,4 (+0,38 %) | 123,7 → 123,7 (0,00 %) | 153,0 → 153,2 (+0,11 %) |
| flamenco | 574,9 → 264,5 (−54,00 %) | 99,0 → 44,3 (−55,24 %) | 124,8 → 64,8 (−48,04 %) |
| Celkem | 328,9 → 285,4 (−13,20 %) | 53,3 → 45,9 (−13,86 %) | 77,0 → 68,9 (−10,51 %) |

Pro srovnání jsou mediány z jednotlivých měření přípravy 189,9 → 219,9 ms, načtené banky 27,8 → 32,2 MiB a nejvyššího RSS 51,0 → 55,4 MiB. Medián času samotného přehrávání je 15,3 → 14,8 ms/s.

Kontrola vlivu flamenca na souhrn po jeho vynechání dává pro zbývajících 36 párů změnu renderu −4,05 %, přípravy +0,38 %, velikosti banky +1,08 % a nejvyššího RSS +0,79 %. V hlavním výsledku zůstávají všechny páry.

## Postup

Pro každé sestavení jsou potřeba zdroje, nativní knihovna Release a nástroje. Proměnné OLD a NEW označují kořeny příslušných sestavení. Překladač použil stejné volby pro obě knihovny, soubory banky se shodují. [Měřicí nástroj](../../../../tools/fidelity/cost.py) kontroluje otisky před během a po něm.

```sh
nice -n 15 python3 tools/fidelity/cost.py vysledek --jobs 1 --warmup 8 --seconds 24 \
  --old "$OLD/engine" "$OLD/libengine.a" "$OLD/app/src/main/assets/bank" \
  --new "$NEW/engine" "$NEW/libengine.a" "$NEW/app/src/main/assets/bank" \
  --styles dnb garage chiptune videogamemusic punk ragtime flamenco \
  --seeds 4222521 4230440 4238359 4246278 4254197 4262116
```

[Otisky a souhrny](summary.json) · [Všechna měření](pairs.tsv) · [Průměry po stylech](styles.tsv)

Jeden pracovník spustil pro každý styl šest párů na vývojových indexech 410–415. Vždy tři v každém pořadí. Každý čerstvý proces přehrál 8 s na zahřátí a potom 24 s ve stereu při 48 kHz v půlsekundových blocích. Čas CPU přehrávání zahrnuje jen vlákno uvnitř Engine::render. Přípravu měří samostatně hodinami CPU celého procesu včetně tří vláken načítání. Procenta porovnávají průměry stejné skupiny.

Při běhu na Macu působila i další zátěž. Snížená priorita obou sestavení přes `nice -n 15` může ovlivnit přiřazení jader a absolutní časy, proto má smysl porovnávat dvojice uvnitř tohoto běhu. Zkouška nezahrnuje celé skladby, kombinace žánrů, Android ani spotřebu baterie.
