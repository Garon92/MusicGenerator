# Příprava zvukové banky při změně žánru a přeskočení skladby

**Dílčí pokus před integrací do RC3.** Porovnává sestavení 1.22.0-rc.2 s izolovanou úpravou povelu k přeskočení skladby. Při deseti připravených přechodech se výsledný zvuk shodoval. U přechodu z chiptune do herní hudby se otevřely dva soubory místo čtyř. U dalších tří přechodů se zmenšila připravená banka při stejném počtu otevření. Pokus neměřil spotřebu baterie ani dobu čekání na zařízení.

## Co se změnilo

Při volbě jednoho žánru čeká v [přehrávači](../../../../app/src/main/java/cz/garon/musicgenerator/engine/Playback.kt) obvykle změna s prodlevou 120 ms. Původní funkce `queueNext` odeslala změnu nejprve do odcházející skladby. Hned poté požádala o přeskočení na další skladbu. Výběr nástrojů závisí i na náhodném zadání každé skladby. Mezikrok tak mohl vyžádat nástroje, které už hráč neuslyšel.

Při čekající úpravě nebo hledání pozice nyní přehrávač spojí oba kroky voláním `Native.setAndSkip`. Obyčejné přeskočení dál používá `Native.skip`. [Nativní přehrávač](../../../../engine/src/engine.cpp) provede oba kroky pod jedním zámkem a požádá o přípravu banky jen jednou. Čítač příkazů se posune o dvě hodnoty a dříve přidělený požadavek na skok přestane platit. Dříve zařazené požadavky na načítání se nemažou.

## Porovnání deseti přechodů

Měřicí sonda volala v první verzi `set` a `skip` bez mezilehlého hraní. V upravené verzi použila `setAndSkip`. Každý přechod začínal s novou instancí, jedním vláknem načítání, režimem živého přehrávání a cílovou velikostí mezipaměti 60 MiB. Po přípravě původní banky sonda přehrála 0,5 s, počkala na dokončení načítání a vynulovala záznam otevření. U varianty `startup` úvodních 0,5 s vynechala. Po příkazu počkala na připravenou banku, zaznamenala její velikost a přehrála 6 s zvuku.

Počáteční zadání bylo `975731 + 7919 × index`. Přechod do chiptune používá index 410, ostatní index 412. Výchozí žánr byl chiptune kromě opačného přechodu z DnB. `mix` kombinuje 60 % punku a 40 % UK garage. U `jump` čekal před změnou skok na takt s indexem 3 při číslování od nuly.

**Všech deset dvojic záznamů se shodovalo bajt po bajtu.** Každý obsahoval stereofonní PCM při 48 kHz, počty aktivních hlasů po 64 snímcích, nástroje kanálů, polohy taktů, sekce, tempo a vybrané vlastnosti not včetně posunů nástupu. Na jednu verzi připadlo 45 000 bloků. Sonda porovnala záznamy přímo a zvlášť jejich [kontrolní součty SHA-256](trace-digests.tsv). Součty zahrnují zvuk i uvedené události. Původní binární záznamy nejsou součástí tohoto přehledu.

Čísla před šipkou jsou z [RC2](rc2.tsv), za šipkou z [izolované úpravy](atomic.tsv). Řádky se párují podle `target` a `index`.

| Přechod | Otevření souborů .mgi | Bajty v bance před dalším blokem |
|---|---:|---:|
| Chiptune → DnB | 0 → 0 | 11 754 662 → 10 236 670 |
| Chiptune → UK garage | 1 → 1 | 24 232 642 → 22 789 242 |
| Chiptune → punk | 3 → 3 | 89 164 502 → 89 164 502 |
| Chiptune → flamenco | 2 → 2 | 47 897 894 → 47 897 894 |
| Chiptune → ragtime | 2 → 2 | 131 147 314 → 131 147 314 |
| Chiptune → herní hudba | 4 → 2 | 47 486 416 → 34 316 810 |
| DnB → chiptune | 0 → 0 | 11 646 540 → 10 244 184 |
| Chiptune → punk s UK garage | 3 → 3 | 89 164 502 → 89 164 502 |
| Zrušený skok → UK garage | 1 → 1 | 24 222 026 → 24 222 026 |
| Před prvním přehráním → DnB | 0 → 0 | 10 214 774 → 10 214 774 |

U herní hudby odpadla otevření `brass_stab.mgi` a `violin.mgi`. Obě verze četly `harp.mgi` a `strings_spic.mgi`. Syntetické bicí se generují bez otevření souboru. Čítač zahrnuje otevření při změně i v následujících šesti sekundách. `bytes_ready` znamená velikost banky podle `BankStore::bytes()` po přípravě před dalším zvukovým blokem. Tato hodnota může překročit cílovou velikost mezipaměti a nezahrnuje ostatní paměť procesu. Otevření souboru samo neříká, zda nástroj ve výsledku zahrál.

## Kolikrát mezikrok žádal další banku

Při šesti zadáních s indexy 410 až 415 se pro každý styl porovnaly seznamy `Composer::banks`. Ze seznamu nového žánru pro `seedOf(0)` se vyřadily banky původního chiptune pro `seedOf(0)` a banky cílového žánru pro `seedOf(1)`. V [seznamu požadavků](requests.tsv) je všech 150 žánrů včetně šesti kontrolních řádků samotného chiptune. Po jejich odečtení zbývá 149 × 6 přechodů.

U **712 z 894** přechodů zbyla alespoň jedna banka navíc. V součtu šlo o 877 souborových a 344 syntetických voleb. Počítají se různé banky v každém přechodu zvlášť. Skutečné čtení závisí i na obsahu mezipaměti. U herní hudby vyžádal index 410 navíc pouze syntetickou sadu. Pro kontrolu čtení souborů jsme proto cíleně zvolili index 412. Výsledek jediného přechodu nelze zobecnit na průměrnou úsporu.

Z kořene projektu lze součty zkontrolovat bez generování hudby.

```sh
awk -F '\t' 'NR > 1 && $1 != "chiptune" {
    n++
    extra += ($4 > 0)
    files += $6
    synth += $5
} END {print n, extra, files, synth}' docs/fidelity/122-rc3/transitions/requests.tsv
```

Očekávaný výstup je `894 712 877 344`.

## Opakovatelná kontrola v aktuálním zdrojovém stromu

[Regresní test](../../../../engine/tests/atomic_skip.h) porovná rozdělené a společné volání uvnitř **stejného sestavení**. Z chiptune přechází do herní hudby a DnB při indexu 412 s cílovou velikostí 170 MiB. Ověří také zrušení rádiové změny, odmítnutí opožděného skoku, revizi a časovou osu. Z kořene projektu na systému s CMake a překladačem C++20 lze spustit tento test.

```sh
cmake -S engine -B build/transition-check -DCMAKE_BUILD_TYPE=Release
cmake --build build/transition-check --parallel 1 --target mgtest
build/transition-check/mgtest app/src/main/assets/bank atomicSkip
```

Tento test nepřehrává všech deset historických dvojic ani neobnovuje původní kontrolní součty. Před integrací do RC3 prošel samostatný test `atomicSkip`, kontrola syntaxe JNI pro Android arm64/API 26 a dílčí kompilace změn Kotlinu s kontrolou podpisu JNI. Součástí pokusu nebylo sestavení celé aplikace ani test na zařízení. Sonda vyloučila souběžné přehrání mezi oběma starými příkazy. Za živého provozu mezi nimi mohla nastat hranice taktu.
