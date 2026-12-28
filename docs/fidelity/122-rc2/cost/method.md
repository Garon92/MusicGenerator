# CPU při přehrávání sedmi samostatných žánrů

Na Apple M1 Pro při srovnání 1.22.0-rc.1 a 1.22.0-rc.2 vyšel čas CPU zvukového vlákna v průměru **18,199 → 16,668 ms za sekundu zvuku (−8,41 %)**. Novější verze vyžadovala méně času u 32 ze 42 párů. Při prvním spuštění rc.1 vyšla změna −8,92 %, v opačném pořadí −7,90 %.

| Styl | rc.1 ms/s | rc.2 ms/s | Změna | Levnější rc.2 | Napřed rc.1 | Napřed rc.2 |
|---|---:|---:|---:|---:|---:|---:|
| dnb | 15,31 | 15,41 | +0,67 % | 3/6 | +4,93 % | −3,48 % |
| garage | 14,60 | 13,44 | −7,89 % | 6/6 | −5,97 % | −9,66 % |
| chiptune | 11,30 | 11,97 | +5,91 % | 1/6 | +7,83 % | +3,96 % |
| videogamemusic | 15,29 | 13,64 | −10,83 % | 5/6 | −12,81 % | −8,71 % |
| punk | 31,69 | 30,99 | −2,19 % | 5/6 | −3,38 % | −1,07 % |
| ragtime | 20,21 | 18,69 | −7,56 % | 6/6 | −7,02 % | −8,10 % |
| flamenco | 18,99 | 12,54 | −34,00 % | 6/6 | −37,85 % | −29,55 % |

Při 5 000 převzorkováních celých žánrů leželo prostředních 95 % změn průměru mezi −18,73 % a −1,26 %. Výběr je cílený. Rozsah popisuje citlivost na výběr stylů a nelze ho vztáhnout na celý katalog. Každé pořadí má u jednoho stylu jen tři různá zadání. Změny blízko nuly i změny s opačným znaménkem v různých pořadích je nutné interpretovat opatrně.

## Příprava a paměť

V každé buňce je průměr šesti párů, na posledním řádku pak všech 42 párů. Na obou stranách šipky je stejná jednotka. Příprava je čas CPU celého procesu, RSS je maximum zjištěné v daném procesu.

| Styl | Příprava v ms | Načtená banka v MiB | Nejvyšší RSS v MiB |
|---|---:|---:|---:|
| dnb | 72,1 → 72,7 (+0,82 %) | 8,3 → 8,4 (+0,63 %) | 28,7 → 28,4 (−1,12 %) |
| garage | 147,7 → 138,9 (−5,99 %) | 20,4 → 20,4 (−0,19 %) | 43,2 → 42,9 (−0,84 %) |
| chiptune | 68,9 → 68,6 (−0,46 %) | 8,3 → 8,3 (0,00 %) | 28,8 → 29,2 (+1,19 %) |
| videogamemusic | 209,1 → 206,2 (−1,42 %) | 29,8 → 29,6 (−0,66 %) | 53,3 → 52,7 (−1,04 %) |
| punk | 509,9 → 512,5 (+0,52 %) | 83,7 → 83,7 (0,00 %) | 107,7 → 107,8 (+0,15 %) |
| ragtime | 795,1 → 780,0 (−1,90 %) | 123,7 → 123,7 (0,00 %) | 153,0 → 153,2 (+0,13 %) |
| flamenco | 623,2 → 265,7 (−57,37 %) | 99,0 → 44,3 (−55,24 %) | 124,9 → 64,8 (−48,09 %) |
| Celkem | 346,6 → 292,1 (−15,72 %) | 53,3 → 45,5 (−14,70 %) | 77,1 → 68,4 (−11,23 %) |

Pro srovnání jsou mediány z jednotlivých měření přípravy 195,1 → 222,8 ms, načtené banky 27,8 → 32,2 MiB a nejvyššího RSS 50,7 → 55,7 MiB. Medián času samotného přehrávání je 15,9 → 13,9 ms/s.

Kontrola vlivu flamenca na souhrn po jeho vynechání dává pro zbývajících 36 párů změnu renderu −3,93 %, přípravy −1,33 %, velikosti banky −0,07 % a nejvyššího RSS −0,13 %. V hlavním výsledku zůstávají všechny páry.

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
