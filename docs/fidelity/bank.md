# Zvuk a způsob hry v sedmi stylech

Ve verzi 1.20 hrály v hindustánské klasice například kontrabas, harfa a ocelová kytara. V nové verzi jsme změnili obsazení, party i způsob hry. Níže popsané volby platí pro samostatné styly. Ve směsi může danou roli převzít jiný styl.

| Styl | Co se změnilo |
|---|---|
| Hindustánská klasika | Tanpúra střídá kvintu, dva souhlasné tóny a spodní tóniku. Sitár může vytáhnout strunu z předchozího tónu. V úvodu mlčí tabla. V šestnáctidobém cyklu vynechá levá ruka třetí skupinu čtyř dob. |
| Bollywood | Údery na oba bubny tabla se střídají s filmovým doprovodem. Sitár má melodické i doprovodné vstupy. |
| Arabský pop | Darbuka rozlišuje hluboký střed a ostrý okraj. Arabská loutna odpovídá krátkými běhy s přechody mezi sousedními tóny. |
| Turecký pop | Darbuka má vlastní rozložení přízvuků. V rozkladech se podle skladby střídají loutna a kytara. |
| Fado | Portugalská kytara hraje melodické odpovědi nad kytarovým doprovodem. V nižší poloze se v páru ozve i oktáva. |
| Pagode | Cavaquinho rozloží úhoz přes struny podle směru trsátka. Mezi synkopami utlumí akord. |
| Flamenco | Cajón má oddělené basové úhozy a údery u hrany. Hraje z nahrávek, které už v bance byly. |

## Podklady a hranice modelu

U sitáru vytváří charakteristický bzukot [kontakt struny se zakřivenou kobylkou](https://difusion.ulb.ac.be/vufind/Record/ULB-DIPOT%3Aoai%3Adipot.ulb.ac.be%3A2013/336687/TOC). Na barvě se podílejí i [rezonanční struny](https://folkways-media.si.edu/docs/lesson_plans/FLP10104_Music_of_North_India.pdf#page=4). Vlastní zjednodušený model počítá proměnlivou délku kontaktu a opožděné doznívání vybraných frekvencí. U tanpúry jsme vycházeli z [popisu kmitání struny](https://pure.qub.ac.uk/en/publications/a-real-time-synthesis-oriented-tanpura-model/) a jedné z [běžných variant čtyřstrunného ladění](https://mtg.upf.edu/system/files/publications/Proceedings-2nd-CompMusic-Workshop-2012_0.pdf#page=11).

Pro tabla používáme 17 jednotlivých nahraných úderů od dio_333 ze [Sonic Pi pod CC0 1.0](https://github.com/sonic-pi-net/sonic-pi/blob/308b0d89a9dfd7d02c2af66319b744ef3b310a7b/etc/samples/README.md). U dvou znělých úhozů pravé ruky měříme rezonanci každé nahrávky a při přehrávání ji ladíme k tónice skladby. Změnu výšky hlubokého bubnu vyvolanou [tlakem dlaně](https://soundlab.cs.princeton.edu/research/controllers/etabla/Petthesis.pdf) už obsahují nahrávky. Rozložení akcentů vychází z [tálu tín tál](https://sites.math.washington.edu/~gangolli/Music428Thekas.html). Generátor nadále používá temperované půltóny a přechody mezi nimi. Nezachycuje celou intonaci ani vývoj konkrétní rágy.

Model loutny počítá se [sdruženými strunami a rezonancemi korpusu](https://pub.dega-akustik.de/DAGA_2018/data/articles/000581.pdf). U [portugalské kytary](https://fenix.tecnico.ulisboa.pt/downloadFile/3779579582619/posterICEM.pdf) se druhá struna páru ozve s mírným zpožděním. U [cavaquinha v sambě](https://portal.iphan.gov.br/uploads/ckfinder/arquivos/Dossi-%20Matrizes%20do%20Samba.pdf) jsme zdůraznili rytmickou úlohu doprovodu. Doby útlumu, rezonance i délky hráčských gest jsou odhady. Těchto pět strunných nástrojů vzniká syntézou. Rozdíly mezi jednotlivými nástroji, školami hry a hudebníky tím zůstávají omezené.

## Reprodukce a ověření

[Příprava vzorků](../../tools/samples/world.py) vytváří 260 samostatných tónů při 32 kHz. Na každý základní tón připadnou dvě dynamiky a dva odlišné úhozy. Čtyřnásobné převzorkování kontaktu s kobylkou proběhne při sestavení banky. Telefon přehrává běžné vzorky. Soubory banky se zvětšily o 4 433 171 bajtů včetně rozšíření perkusí. Po dekódování zabere samotný zvuk sitáru 9,76 MB a tanpúry 14,94 MB. Z těchto údajů nelze odvodit výdrž baterie.

Příkazy spouštějte z kořene projektu po sestavení nástrojů v adresáři `build` a instalaci balíčků `numpy`, `scipy`, `soundfile` a `soxr`. Vygenerované soubory se ukládají do oddělené složky. Pro sestavení samotných strun bez sítě vynechte `perc`. Následné testy pracují s bankou dodávanou v aplikaci. Při opakovaném sestavení všech šesti souborů se tabulky zón a dekódovaný zvuk shodovaly se soubory v aplikaci.

```sh
python3 tools/samples/build_bank.py --cache .local/cache --out .local/struny perc sitar tanpura oud guitarra_pt cavaquinho
build/mgtest app/src/main/assets/bank data
build/mgen --tune 1
build/mgen --calibrate 1
```

[Test banky](../../engine/tests/world_bank.h) ověřuje různé úhozy a hlasitosti, výšku znělých úhozů tabla proti sousedním půltónům při 44,1 i 48 kHz a obsazení i hráčská pravidla ve dvanácti tóninách. Kontrola ladění pěti nástrojů po třech půltónech ukázala odchylku nejvýše čtyři centy při rozlišení čtyř centů. Tyto kontroly umějí odhalit vadné vzorky a chybné noty. Samotnou věrohodnost barvy musí posoudit posluchači.
