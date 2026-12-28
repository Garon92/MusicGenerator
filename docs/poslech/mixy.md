# Jak se skládají žánry v generaci 11

[Deset ukázek v přehrávači](https://garon.cz/musicgenerator/#mixy) pochází ze stejného generátoru jako přehrávání na telefonu. Každý úryvek trvá 16 sekund. Počáteční čísla skladeb a čísla taktů jsou ve [skriptu pro opakování poslechu](../../tools/listen/genres.py). Při výběru jsem porovnával pracovní verze ve zvuku staženém do jednoho kanálu. V přehrávači jsou stereonahrávky s vyrovnanou hlasitostí.

## Co se změnilo po poslechu

| Začátek | Poměry v procentech | Co sledovat |
|---|---|---|
| 0:00 | Klavír 50, pop 50 | Pop dodává melodii, akordy a formu. Levá ruka střídá oporu v basu a tóny akordu, pravá se vrací ke stejné frázi. Uslyšíš jen klavír. Při větším podílu popu může po úvodu přijít kapela. |
| 0:16 | Klavír 50, swing 50 | Proti první skladbě je levá ruka úspornější. Pod klavírem jde kontrabas po čtvrťových dobách a frázování pravé ruky se opírá o činel. Ověřeno stejně jako pop i po prohození výchozích čísel 7 a 15. |
| 0:32 | Drum & bass 60, film 40 | Při prvním pokusu se tempo průměrováním propadlo ke 140 BPM. Teď je v obou kontrolních skladbách 3 a 21 kolem 173 BPM. Krátké smyčce běží s breakem, dlouhé linky se mění pomaleji. Přidal jsem jim hlasitost, protože zanikaly za virblem. |
| 0:48 | Metal 60, klasika 40 | V prvním průchodu se nad dvěma kytarami ozývaly jen sólové housle. Teď se ve vrcholu pod jejich melodii vrací smyčcová skupina. Kopák se řídí rytmem tlumené kytary. Vyzkoušel jsem i filmovou variantu s žesti. |
| 1:04 | Swing 45, hip-hop 55 | Původních 113 BPM se posunulo na 91. Virbl a šestnáctinové zhoupnutí určuje boom bap, přes ně jde jazzová fráze v žestích. |
| 1:20 | Folk 55, house 45 | Basu a kopák drží house. Zvýraznil jsem akustickou kytaru, aby byla slyšet pod houslemi. U čísla 5 se o melodii a doprovod dělí dvě kytary, u čísla 18 hrají housle. |
| 1:36 | Techno 60, film 25, metal 15 | Při prvním poslechu se potichu hrající kytara ztrácela pod basou. Teď v závěru fráze zahraje krátký, výraznější riff a zase ustoupí. Slyšel jsem i variantu 24 s violoncellem. |
| 1:52 | Techno 20, drum & bass 80 | Vede rychlý break s basou, techno přidává otevřenou hi-hat v mezerách mezi dobami. |
| 2:08 | Techno 80, drum & bass 20 | Stejné výchozí číslo 3. Při obrácení poměru se změní tempo, kopák hraje na každou dobu a odpovídá mu virbl s drobnými údery z breaku. |
| 2:24 | Techno 55, industrial 45 | Kopák a pohyb basy zůstávají z techna. Těžký virbl doplňují krátké údery na kov s různě dlouhým dozvukem. |

## Jak číst výsledky

- [Rozdělení rolí](../../engine/src/arrangement.cpp) vybírá hráče pro jednu skladbu. [Zpracování partů](../../engine/src/fusion.cpp) nechává různé nástroje reagovat na stejné akordy, přechody a pauzy. Například u orchestru s drum & bass můžou harmonii psát smyčce a délku přípravy před dropem určovat bicí.
- U všech 1 225 dvojic při stejných podílech test kontroluje začátek skladby včetně zahraných not. Vedle toho se u každé dvojice zkouší rozdělení rolí v krocích po pěti procentech a stabilita okolo poloviny. [Konkrétní příklady](../../engine/tests/fusion.h) ověřují i polohy úderů, tempo, nástupy orchestru a tlumení kytary.
- Při další kontrole 3 700 skladeb se dvěma až pěti žánry někdy zůstal part vedlejšího hráče prázdný až do konce skladby. Nyní se hráči při rozdělování rolí můžou vystřídat. Pokud doprovod nemá vlastní nástup, dostane krátkou odpověď v rámci čtyřtaktí. Po úpravě se při opakování stejných zadání v celkem 415 084 taktech uplatnily všechny zvolené styly a tóny zůstaly v rozsahu příslušných nástrojů. Jde o kontrolu zápisu skladeb. Prvních 300 z nich prochází i pravidelnými testy.
- Dalších 2 000 skladeb s vyšším podílem klavíru a dvěma až čtyřmi spoluhráči odhalilo, že klavír s popem mohl hrát sám i při 22 % drum & bass. Při poslechu skladby číslo 926 (43/35/22) zůstaly zpočátku jen dvě ruce. První oprava přidala break, ale zněl pomalu ve 103 BPM. Když rytmická sekce začala udávat i tempo, skladba se zrychlila na 166 BPM. Od 0:29 je slyšet klavírní fráze i break s basou. U stejné dvojice s trochou filmu a metalu (43/35/11/11, číslo 21) se teď v závěru fráze ozve kytara. Při 5 % funku naopak zůstává u klavíru jen změna přízvuků. Po opravě prošlo všech 195 466 taktů opakovanou automatickou kontrolou.
- Z pěti dalších poslechů po opravě nejvíc vyniklo střídání zkreslené kytary a orchestru nad synkopovaným rytmem ve směsi funku, metalu, filmu, garage a hip-hopu (20/25/15/20/20, číslo 3, od 0:15). U balady s future bassem a cumbií (poměr 75/64/99, číslo 941) v témže místě vedl dechový nástroj, latinský rytmus byl méně nápadný.
- Poslech pokrývá vybrané kombinace, včetně pokusu s pěti styly. U něj byly nejčitelnější synkopy garage, smyčce a kytara. Při více žánrech se část vlivů projeví ve frázování, rytmu doprovodu či barvě zvuku. Nelze očekávat pět stále stejně výrazných sólistů. Poslech všech poměrů a všech možných skladeb není součástí tohoto měření.
