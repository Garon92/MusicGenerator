# Kontrola finálních mixů 50:50

Srovnáváme `.local/122/rc` (rc.1) a `.local/122d/app` (rc.2, v tabulkách app). První průchod pokrývá všech 11 175 neuspořádaných dvojic ze 150 stylů. Ve druhém průchodu má každá z 1 022 dvojic obsahujících aspoň jeden ze sedmi upravených stylů dalších 12 skladeb. Stejně opakujeme sólový klavír s popem. Dohromady jde o **23 451 párových srovnání**, tedy 46 902 celých skladeb v obou sestaveních.

[Souhrnná tabulka](overview.md) · [Přesné počty](summary.tsv) · [150 stylů po 149 partnerech](styles.tsv) · [Dvojice v prvním průchodu](pairs-scan.tsv) · [Dvojice při opakování](pairs-repeat.tsv)

## Výsledky

- Všech **10 153 dvojic bez sedmi upravených stylů** má všech 20 sledovaných údajů beze změny. Ze zbývajících 1 022 dvojic se změnilo 643 při prvním zadání a 780 aspoň v jednom z dalších dvanácti. V obou verzích mělo v prvním průchodu vlastní vstupy obou stran 11 174 skladeb. Stejných 27 dvojic mělo jeden styl pod 10 % nástupů, v dalších 12 264 skladbách se počet takových případů snížil z 33 na 31.
- V kombinacích **herní hudby se 143 původními styly** vyšly shodně všechny první skladby i dalších 1 716 zadání. Změny u herní hudby nastaly pouze ve spojení s některým z dalších šesti upravených stylů.
- **Sólový klavír s popem** je jediná dvojice bez vlastního hráče pro každý styl. Pop určuje harmonii a formu, klavírista hraje oba party. Všech třináct srovnání má shodné výsledky, v hlavních částech celkem 5 007 klavírních úhozů melodie v každé verzi. V zadání 49571444 se navíc shodují [otisky not, akordů i 300 sekund stereofonního zvuku](audio.tsv) při 48 kHz. Úsek zahrnuje první skladbu v délce 278,7 s i začátek další.
- Celkový průměrný podíl těsných nízkých intervalů a půltónů klesl v obou průchodech. Průměrný podíl shodných výšek v překryvech mírně stoupl. Ve finální verzi nepřesáhl žádný z 39 248 společných vstupů kopáku a basy v prvním průchodu ani z dalších 36 440 v opakování hranici 30 ms.

## Případy k poslechu

| Dvojice | Dvanáct dalších skladeb | Konkrétní zadání |
|---|---|---|
| Future bass a flamenco | Půltónové souzvuky vzrostly z 0 při 7 127 překryvech na 280 při 12 691. Nárůst nastal ve všech dvanácti skladbách. | 80134775, z 0 na 61 půltónů |
| Deep house a punk | Těsné nízké souzvuky stouply ze 106 při 15 330 překryvech na 261 při 15 106. Nárůst nastal v osmi z dvanácti skladeb. | 80133246, z 8 na 50 |
| Bachata a flamenco | Podíl společných taktů klesl v průměru ze 100 na 94,79 %. Úbytek nastal v pěti skladbách. | 80133246, ze 48 společných taktů na 42 |
| Pop a flamenco | Jediný úbytek společných taktů v prvním průchodu. Při opakování klesl jejich průměrný podíl ze 100 na 99,07 %. | 49589486, ze 72 společných taktů na 68 |

## Co výsledky znamenají

Sonda počítá zaznělé noty podle původu jednotlivých partů po zpracování hry. Hlavní části zahrnují sloku, refrén a drop. Současný úhoz akordu jednoho stylu ve stejné dvaatřicetině se počítá jednou. Společný takt stačí k doložení vstupu obou stran v daném taktu, o jejich hlasitosti nevypovídá. Těsný nízký souzvuk má oba tóny pod MIDI 55 a odstup jednoho až čtyř půltónů. Půltónové souzvuky sledujeme ve všech polohách. Obě kategorie se tak mohou překrývat. Podíly souzvuků jsou průměry podílů jednotlivých skladeb s překryvy v obou verzích. Hráči si mohou těsný interval i unisono zvolit záměrně.

V tabulce opakovaných dvojic uvádíme součty přes dvanáct skladeb, u podílu společných taktů průměr. Sloupec `changed` počítá skladby s rozdílem v alespoň jednom z 20 měřených údajů. Vstupy měly stejnou váhu a ostatní nastavení byla automatická. Tato kontrola nedokládá rozpoznání žánrů naslepo, kvalitu ostatních poměrů ani souhru více než dvou stylů.

## Opakování měření

Z kořene projektu spusťte [skript](../../../../tools/fidelity/blend122repeat.py) se dvěma sestaveními a novou výstupní složkou.

```sh
python3 tools/fidelity/blend122repeat.py .local/122/rc .local/122d/app .local/122d/appmix/novy-beh
```

Stačí Python 3, překladač C++20, soubory `tools/fidelity/{blend122.cpp,blend122.py,traits.tsv}` a v obou sestaveních `engine/src`, `libengine.a`, `mgen` a `app/src/main/assets/bank`. Skript postupně spustí vlastní test obou sond, první průchod se zadáními `49007001 + 97 × i` pro i od nuly a opakování se zadáními `80133107 + 139 × i` pro i od 1 do 12. Kontroluje rozsah katalogu, počty, párování, úplnost a [otisky vstupů](versions.tsv) před měřením i po něm. Vygenerované WAV se při shodě otisků smažou. Pro nový výpočet tabulek z existujících dat přidejte volbu `--summarize` a zadejte původní výstupní složku.
