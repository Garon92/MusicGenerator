# Jak se skládají žánry

## Od verze 1.33: kapela, která se poslouchá

Ve verzi 1.32 hráli všichni spolu, ale každý svůj part od začátku do konce a slov si nikdo nevšímal. Teď na sebe reagují.
Řídí to soubor [accord.cpp](../../engine/src/accord.cpp).

- **Rytmus mají společný.** Osm taktů ho udává jeden žánr a ostatní ho hrají svým zvukem. Potom ho převezme jiný a kdo má větší podíl, udává ho déle.
- **Bubeník hraje rytmus toho, kdo ho zrovna udává,** na vlastní soupravu. Taneční žánry drží svůj beat celou skladbu.
- **Pod slovy kapela ubere.** Hraje méně a tišeji a dvojkopák metalového bubeníka se chytí kytar.
- **Když se rapper nadechne,** odpoví mu druhý žánr. Poslední slovo čtyř taktů zdůrazní všichni najednou a někdy se kapela na konci verše na chvíli zastaví.
- **Rapper s malým podílem** má méně slok, první z nich ale dostane vždycky.
- **Podíly** mění hlasitost žánrů hned pod prstem. Jakmile se prst zastaví, přeskupí se od dalšího taktu i kapela.

[Test souhry](../../engine/tests/duet.h) porovnává stejné mixy s verzí 1.32: v taktu je o šestinu méně úderů a pod rapem o třetinu méně, a přitom v téměř každém taktu hrají všechny žánry.

## Od verze 1.32: jedna kapela

Žánry z mixu tvoří jednu kapelu a hrají spolu od prvního taktu do konce, najednou až tři. Nikdo nečeká, až na něj přijde řada.
Řídí to soubor [together.cpp](../../engine/src/together.cpp).

- **Skladbu píše jeden žánr.** Určí stavbu, tóninu, tempo a akordy. Po skladbách se v tom střídají podle podílů.
- **Bubeník je jeden** a celou skladbu stejný. Ostatní se chytí jeho rytmu. Basu hraje také jen jeden, často ten, kdo nemá bicí ani zpěv.
- **Každý žánr přinese to, podle čeho ho poznáš:** riff metalu, kytaru na lehké doby v reggae, klavír ve valčíku. Pro každý ze 150 žánrů je to [vybrané zvlášť](../../engine/src/manners.inc).
- **Dva hráči nedělají totéž ve stejné poloze.** Než část začne, každý si ji nanečisto zahraje. Kdo by se jen motal do cesty, vynechá nebo hraje o oktávu výš či níž.
- **Rap a zpěv jdou přes celou kapelu.** Když v mixu jeden žánr rapuje a druhý zpívá, má rapper sloky a zpěvák refrény. Beze slov si melodii předávají sólisté a ostatní hrají dál.
- **Hlasitost** se počítá z [měření jednotlivých hráčů](../../tools/balance/README.md), takže stěna kytar nepřehluší klavír.

Podíly určují, jak často žánr skladbu píše nebo v ní bubnuje, kolik má v kapele hráčů a jak jsou slyšet.

[Test souhry](../../engine/tests/duet.h) na 450 mixech dvou a tří žánrů hlídá, že všichni hrají téměř v každém taktu (99 %), že tóny různých hráčů proti sobě neskřípou
a že každý tón jde na daný nástroj zahrát. [Test hlasů](../../engine/tests/vocals.h) kontroluje, že se rapuje i do metalu, techna, jazzu nebo klasiky a kapela při tom nepřestane hrát.

## Verze 1.26 až 1.31: jeden vedl, druhý hostoval

Tak hrají skladby uložené v těchto verzích. Žánry se v nich střídají a z poslechu bylo jasné, že to působí spíš jako souboj než jako jedna kapela.

Do verze 1.25 hrály v mixu všechny žánry najednou. Každý nástroj měl part podle jiného z nich a tempo se průměrovalo.
Výsledek často nezněl jako žádný z vybraných žánrů. Od verze 1.26 měla každá skladba jednoho **vedoucího** a jednoho **hosta**.
Řídí to soubor [duet.cpp](../../engine/src/duet.cpp).

### Kdo co hraje

- **Vedoucí žánr** hraje s celou svou kapelou, ve svém tempu, se svými akordy, stavbou skladby a zvukem. Bez hosta by zněl stejně jako samotný.
- **Host** má svůj sólový nástroj, své melodie a frázování. Přidá i to, podle čeho ho poznáš, třeba rytmickou kytaru, varhany nebo perkuse. Pro každý ze 150 žánrů je to [vybrané zvlášť](../../engine/src/manners.inc).
- **Akordy** píše vedoucí. Host si na ně svou melodii přeloží. Kde by dva tóny proti sobě skřípaly, ustoupí ten, kdo zrovna nehraje melodii.
- **Tempo** drží vedoucí. Když je host zvyklý hrát dvakrát rychleji nebo pomaleji, hraje ve dvojnásobném nebo polovičním čase.

### Co spolu dělají

| Souhra | Co uslyšíš | Kde se hodí |
|---|---|---|
| Odpověď | Host vstoupí tam, kde se melodie nadechne, a doplní ji koncem svého tématu | Sloky a refrény, hlavně na začátku skladby |
| Druhý hlas | Pomalá linka, která se pohne, když melodie stojí | Návraty slok a refrénů |
| Host v popředí | Host hraje svou melodii a kapela ho doprovází | Sólo, střední část, druhá sloka |
| Střídání | Čtyři takty jeden, čtyři druhý, ke konci po dvou | Sólo |
| Společně | Oba hrají stejnou melodii, někdy ve dvojhlasu | Poslední refrén a závěr |
| Barva | Jen charakteristický doprovod hosta | Úvod, zklidnění, stupňování |

Nic z toho není napevno. O každých osmi taktech se rozhoduje podle toho, kolik místa melodie nechává, jak hustě oba hrají, kdo byl
naposledy v popředí a kolikrát se část vrací. Při každém návratu jde host o krok dál. Skladba má navíc vlastní sklon víc si povídat, splývat nebo si melodii předávat.
Žádná z těch tří možností ale nikdy úplně nezmizí. Když kapela na chvíli schválně zmlkne, vyplní pauzu sólista nebo host. Ostatní nástroje hosta zmlknou s ní.

Vychází to z aranžérské praxe: [doprovod se hýbe, když melodie stojí](https://www.evanrogersmusic.com/blog-contents/big-band-arranging/solos-and-backgrounds),
[vyplňují se mezery mezi frázemi](https://guitarworld.com/acoustic-nation/fill-er-creating-guitar-melodies-between-vocal-lines),
[na výzvu přijde odpověď](https://uen.pressbooks.pub/auralskills/chapter/call-and-response/)
a při [spojení dvou žánrů](https://www.gamedeveloper.com/disciplines/simultaneous-genres-in-dynamic-game-music) drží jeden základ a druhý přidává to nejvýraznější.

### Procenta

Podíl určuje, jak často žánr vede. Ve zkoušce s poměrem 60 ku 40 vedl větší žánr 12 skladeb z 20, při poměru 50, 30 a 20 vedly žánry 10, 6 a 4 skladby.
Podle podílu se řídí i to, kolik místa host ve skladbě dostane.

### Měření

Rozpoznávač žánrů naučený na vydaných nahrávkách poslouchal 34 mixů, 18 nálad a 16 dvojic. Od každého hrály dvě skladby se stejnými počátečními čísly
725 a 726, která se při ladění nepoužila.

| | 1.25.2 | 1.26.0 |
|---|---:|---:|
| Nejsilnější žánr mezi prvními třemi ze 150 | 22 % | **85 %** |
| Medián jeho pořadí | 15 | **1** |
| Žádný z vybraných žánrů mezi prvními deseti | 32 % | **1 %** |
| Medián pořadí druhého žánru | **24** | 52 |

Druhý žánr je v jedné skladbě znatelný méně než dřív, protože v ní jen hostuje. Vlastní prostor dostane ve skladbách, které vede.
Měření říká, jestli je žánr poznat. Jestli je souhra hezká, z něj poznat nejde.

[Test souhry](../../engine/tests/duet.h) na 300 skladbách kontroluje, že kapela drží svoje tempo, akordy a noty, že každý tón jde na daný nástroj zahrát,
že pauzy pro sólistu nezůstanou prázdné a že se střídají všechny způsoby souhry. Žádný z nich nesmí převládnout. V těch 300 skladbách byl host v popředí ve 26 % taktů, odpovídal v 19 %,
držel druhý hlas v 11 %, hrál spolu s vedoucím v 10 % a střídal se s ním v 7 %. V 16 % přidával jen barvu a v 10 % mlčel.

## Generace 11, verze 1.16

Tahle část popisuje starší způsob míchání. Skladby uložené ve verzích do 1.25 ho používají dál.

[Deset ukázek v přehrávači](https://garon.cz/musicgenerator/#mixy) pochází ze stejného generátoru jako přehrávání na telefonu. Každý úryvek trvá 16 sekund. Počáteční čísla skladeb a čísla taktů jsou ve [skriptu pro opakování poslechu](../../tools/listen/genres.py). Při výběru jsem porovnával pracovní verze ve zvuku staženém do jednoho kanálu. V přehrávači jsou stereonahrávky s vyrovnanou hlasitostí.

### Co se změnilo po poslechu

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

### Jak číst výsledky

- [Rozdělení rolí](../../engine/src/arrangement.cpp) vybírá hráče pro jednu skladbu. [Zpracování partů](../../engine/src/fusion.cpp) nechává různé nástroje reagovat na stejné akordy, přechody a pauzy. Například u orchestru s drum & bass můžou harmonii psát smyčce a délku přípravy před dropem určovat bicí.
- U všech 1 225 dvojic při stejných podílech test kontroluje začátek skladby včetně zahraných not. Vedle toho se u každé dvojice zkouší rozdělení rolí v krocích po pěti procentech a stabilita okolo poloviny. [Konkrétní příklady](../../engine/tests/fusion.h) ověřují i polohy úderů, tempo, nástupy orchestru a tlumení kytary.
- Při další kontrole 3 700 skladeb se dvěma až pěti žánry někdy zůstal part vedlejšího hráče prázdný až do konce skladby. Nyní se hráči při rozdělování rolí můžou vystřídat. Pokud doprovod nemá vlastní nástup, dostane krátkou odpověď v rámci čtyřtaktí. Po úpravě se při opakování stejných zadání v celkem 415 084 taktech uplatnily všechny zvolené styly a tóny zůstaly v rozsahu příslušných nástrojů. Jde o kontrolu zápisu skladeb. Prvních 300 z nich prochází i pravidelnými testy.
- Dalších 2 000 skladeb s vyšším podílem klavíru a dvěma až čtyřmi spoluhráči odhalilo, že klavír s popem mohl hrát sám i při 22 % drum & bass. Při poslechu skladby číslo 926 (43/35/22) zůstaly zpočátku jen dvě ruce. První oprava přidala break, ale zněl pomalu ve 103 BPM. Když rytmická sekce začala udávat i tempo, skladba se zrychlila na 166 BPM. Od 0:29 je slyšet klavírní fráze i break s basou. U stejné dvojice s trochou filmu a metalu (43/35/11/11, číslo 21) se teď v závěru fráze ozve kytara. Při 5 % funku naopak zůstává u klavíru jen změna přízvuků. Po opravě prošlo všech 195 466 taktů opakovanou automatickou kontrolou.
- Z pěti dalších poslechů po opravě nejvíc vyniklo střídání zkreslené kytary a orchestru nad synkopovaným rytmem ve směsi funku, metalu, filmu, garage a hip-hopu (20/25/15/20/20, číslo 3, od 0:15). U balady s future bassem a cumbií (poměr 75/64/99, číslo 941) v témže místě vedl dechový nástroj, latinský rytmus byl méně nápadný.
- Poslech pokrývá vybrané kombinace, včetně pokusu s pěti styly. U něj byly nejčitelnější synkopy garage, smyčce a kytara. Při více žánrech se část vlivů projeví ve frázování, rytmu doprovodu či barvě zvuku. Nelze očekávat pět stále stejně výrazných sólistů. Poslech všech poměrů a všech možných skladeb není součástí tohoto měření.
