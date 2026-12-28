# Kontrola souhry v RC2 a RC3

Porovnáváme kompletní sestavení `.local/122d/app` (RC2) a `.local/122d/nextapp` (RC3). **Ubylo těsných nízkých intervalů. U flamenca se zlepšení ze změny souhry kytar zčásti ztratilo po zavedení nových akordových postupů do mixů.** Následující počty vycházejí z obou kompletních verzí. Dílčí test příčin uvádíme samostatně.

[Celková tabulka a sedm stylů](overview.md) · [Přesné počty](summary.tsv) · [150 stylů po 149 partnerech](styles.tsv) · [Jednotlivé dvojice](pairs-scan.tsv) · [Dvanáct opakování](pairs-repeat.tsv) · [Změny mimo sedm stylů](other-changes.tsv)

| Výběr | Skladeb | Změněných měření | Nízké intervaly RC2 → RC3 | Půltóny RC2 → RC3 | Unisona RC2 → RC3 |
|---|---:|---:|---:|---:|---:|
| Všechny dvojice | 11 175 | 361 | 23 320 → 20 988 | 23 520 → 22 268 | 758 930 → 759 462 |
| Z toho dvojice se sledovaným stylem | 1 022 | 120 | 1 696 → 1 224 | 1 715 → 1 725 | 51 748 → 51 849 |
| Z toho dvojice mimo sedm stylů | 10 153 | 241 | 21 624 → 19 764 | 21 805 → 20 543 | 707 182 → 707 613 |
| Další skladby se sledovaným stylem | 12 264 | 1 467 | 19 883 → 16 003 | 20 011 → 19 548 | 633 062 → 635 863 |
| Další skladby klavíru s popem | 12 | 0 | 0 → 0 | 0 → 0 | 0 → 0 |

- **Mimo sedm sledovaných stylů** má všech 20 ukazatelů shodných 9 912 dvojic. Zbylých 241 se liší pouze počtem překryvů nebo druhem souzvuků. Nízké intervaly přibyly ve 4 případech a ubyly v 97, půltóny přibyly ve 2 a ubyly ve 133. Největší přírůstky mají gospel s moderním hip hopem u nízkých intervalů (0 → 8) a R&B s metalcorem u půltónů (4 → 8). Skript kontroluje skutečný počet změn proti samostatnému seznamu těchto dvojic.
- **Ve 12 opakováních** se změnilo aspoň jedno měření u 160 z 1 022 dvojic. Po součtu přes 12 skladeb přibyly půltóny u 53 dvojic a ubyly u 32. Přestože celkový počet půltónů klesl, průměrný podíl na skladbu mírně stoupl z 0,17655 na 0,17730 %. Oba ukazatele se liší tím, jakou váhu mají hustě a řídce obsazené skladby. U deep housu s punkem klesl počet nízkých intervalů z 261 na 0. U herní hudby se 143 styly mimo sedmičku se změnilo 12 z 1 716 dalších skladeb, ve všech nízkých intervalů ubylo.
- **Společná hra** zůstala v každé skladbě ve stejném podílu taktů. Zachovaly se tak i pauzy bachaty s flamencem (94,79 % společných taktů v opakování) a popu s flamencem (99,07 %). Jeden styl měl pod desetinu vstupů u stejných 27 dvojic prvního průchodu a 31 dalších skladeb sledovaných stylů. U žádného z 39 248 a 36 440 společných vstupů kopáku a basy nepřesáhl odstup 30 ms.
- **Sólový klavír s popem** je jediný případ s jediným hráčem. Klavírista hraje nad popovou harmonií a formou. Všech 13 měření se shoduje. [Otisky not, akordů i stereofonního zvuku](audio.tsv) souhlasí pro prvních 300 s při 48 kHz v obou verzích i s předchozím měřením RC2. Tato ukázka pokrývá první skladbu v délce 278,7 s a začátek další. Záznamy obou průchodů RC2 jsou rovněž totožné s předchozím měřením.

## Čím se liší flamenco

Na stejných 1 788 skladbách jsem oddělil dvě konkrétní změny. První kontrolní sonda používá RC2 s jediným souborem `fusion.cpp` z RC3. Druhá používá RC3, kde pouze při sestavení sondy vrací seznam akordových postupů flamenca z RC2 v `rootsBook` do původního stavu. Jejich první a druhý výstup jsou bajt po bajtu shodné. Rozdíl mezi prostředním a posledním sloupcem lze tedy v tomto měření reprodukovat jen změnou nabídky akordových postupů. Změna nabídky může ovlivnit i náhodný výběr celé fráze.

| Ukazatel v opakování | RC2 | Obě kontrolní sondy | RC3 |
|---|---:|---:|---:|
| Půltóny u všech partnerů flamenca | 6 181 | 4 551 | 5 750 |
| Průměrný podíl půltónů na skladbu | 0,41804 % | 0,33042 % | 0,42495 % |
| Nízké intervaly | 4 154 | 4 067 | 3 980 |
| Unisona | 151 655 | 152 913 | 154 481 |
| Půltóny s EDM | 24 | 24 | 150 |
| Půltóny se socou | 14 | 14 | 87 |
| Půltóny s country popem | 12 | 12 | 74 |
| Půltóny s future bassem | 280 | 136 | 187 |

[Kontrola po partnerech](fusion-only-summary.tsv) zahrnuje i případy, kde nový postup pomohl. K poslechu doporučuji EDM s flamencem, kde půltóny přibyly v devíti z dvanácti skladeb, u zadání 80134219 z nuly na 36. U future bassu s flamencem sice v opakování půltónů ubylo, ale shodné výšky přibyly z 3 651 na 4 361 a u prvního zadání 49104292 půltónů přibylo ze 6 na 30. Vhodnost záměrného napětí má smysl posuzovat podle vedení hlasů a jeho rozvedení. Výsledky nelze vydávat za poslechovou zkoušku.

## Co měříme

V první sadě je všech 11 175 neuspořádaných dvojic ze 150 stylů. Ve druhé sadě je 12 dalších zadání pro všech 1 022 dvojic, ve kterých je aspoň jeden ze sledovaných stylů (drum & bass, UK garage, chiptune, herní hudba, punk, ragtime a flamenco), plus 12 kontrol klavíru s popem. Každá dvojice má poměr 50 ∶ 50 a automatické nastavení. Celkem jde o **23 451 párových srovnání**, tedy 46 902 celých skladeb v obou sestaveních. Stejná zadání jako v minulém srovnání umožňují sledovat návrat problémů v jednotlivých skladbách. Tyto výsledky nejsou nezávislou zkouškou na nových semenech.

Nástroj zaznamená noty po zpracování hry, u každé rozliší původ partu. V hlavních částech (sloka, refrén a drop) počítá vstupy obou hráčů, současný úhoz akordu téhož hráče ve stejné dvaatřicetině se počítá jednou. Společný takt stačí k doložení vstupu obou stran v daném taktu, o jejich hlasitosti nevypovídá. Při překryvu nejméně 125 ms s druhým hráčem se každý nástup počítá v dané kategorii nejvýše jednou. Těsný nízký souzvuk má oba tóny pod MIDI 55 a odstup jednoho až čtyř půltónů. Půltónové souzvuky sledujeme ve všech polohách, obě kategorie se tak mohou překrývat. Těsný interval i unisono mohou být záměrné. Procenta souzvuků jsou průměry podílů jednotlivých skladeb s překryvy v obou verzích.

V tabulce opakovaných dvojic uvádíme součty přes dvanáct skladeb, u podílu společných taktů průměr. Sloupec `changed` počítá skladby s rozdílem v alespoň jednom z 20 měřených údajů. Shoda těchto údajů nezaručuje stejný zvuk. Tato kontrola nedokládá rozpoznání žánrů naslepo, kvalitu ostatních poměrů ani souhru více než dvou stylů.

## Opakování měření

Z kořene projektu spusťte [skript](../../../../tools/fidelity/blend122versions.py) se dvěma sestaveními a novou výstupní složkou.

```sh
nice -n 17 python3 tools/fidelity/blend122versions.py --version 3 .local/122d/app .local/122d/nextapp .local/122d/third/mixes/novy-beh
```

Stačí Python 3.10+, překladač C++20, soubory `tools/fidelity/{blend122.cpp,blend122.py,traits.tsv}` a v obou sestaveních `engine/src`, `engine/tools/mgen.cpp`, `libengine.a`, `mgen` a `app/src/main/assets/bank`. Skript postupně spustí vlastní test obou sond, první průchod se zadáními `49007001 + 97 × i` pro i od nuly a opakování se zadáními `80133107 + 139 × i` pro i od 1 do 12. Kontroluje rozsah katalogu, počty, párování, úplnost a [otisky vstupů](versions.tsv) před měřením i po něm.

Pro zvukovou kontrolu použije knihovnu a banku příslušného sestavení s místní kopií příkazového programu `mgen`, která omezuje načtení banky na jedno pracovní vlákno místo šesti. Vygenerované WAV se při shodě otisků smažou. Pro nový výpočet tabulek z existujících dat přidejte volbu `--summarize` a zadejte původní výstupní složku.

## Jednotlivé tóny

V zadání 80134219 hraje v refrénu syntezátor cis a nylonová kytara d v sousední poloze. Všech 36 střetů zaznělo uvnitř akordu Dmaj7. Oba tóny do akordu patří. [Seznam nástupů, tónů a délek](edm-flamenco.tsv) pomáhá rozlišit záměrnou barvu harmonie a dlouhé souzvuky ve stejné poloze.

Sestavte [sondu](../../../../tools/fidelity/intervals.cpp) pomocí `c++ -std=c++20 -O2 -pthread -Iengine/src tools/fidelity/intervals.cpp libengine.a -o intervals` a spusťte `./intervals edm flamenco 80134219`. Každý řádek označuje dvojici tónů s překryvem nejméně 125 ms. Pro srovnání s celkovým počtem je třeba v prvním sloupci spočítat různé nástupy.
