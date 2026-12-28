# Jak daleko je generátor od nahrávek

Každý ze 150 stylů má alespoň deset různých interpretů. Liší se přesnost štítku i druh dostupného měření. **Zvukové porovnání má přímý štítek u 108 stylů.** U 43 z nich navíc vyšel předem zvolený filtr odlišitelnosti od příbuzných stylů. Filtr sám o sobě nedokazuje věrohodnost ani slyšitelnou změnu.

| Místní vzorek | Štítky | Vývoj | Oddělená kontrola | Co lze porovnat |
|---|---:|---:|---:|---|
| AcousticBrainz | 112 | 1 333 | 885 | 17 číselných charakteristik zvuku na nahrávku |
| Profily hlavních interpretů | 148 | 3 413 | 2 266 | Puls a rozptyl mezi interprety. Vlastní škály zdroje slouží jen k porovnání jeho štítků mezi sebou. |

Počty ve třetím a čtvrtém sloupci jsou počty interpretů. Štítky se mezi zdroji překrývají. Jazzovou baladu zastupuje průnik jazzu a popové balady, sólový klavír klasický klavír a Bollywood štítek filmi. Tyto tři volby nemají v žádném zdroji přímý podklad. U orchestru a soundtracku existují přímé údaje o interpretech. Jejich zvukové náhrady jsou symfonická hudba spolu s orchestrální filmovou hudbou, respektive filmová partitura.

## Původ dat

- [Anotace MediaEval](https://doi.org/10.5281/zenodo.2553414) z Discogs, Last.fm a Tagtraum jsou víceznačné. [Popis formátu](https://mtg.github.io/acousticbrainz-genre-dataset/data/) rozlišuje ID nahrávky a vydání. Štítek vystihuje někdy spíš celé album. Původní dělení MediaEval využíváme jako dva zdroje kandidátů. Nové dělení pro tuto úlohu probíhá až po odstranění duplicit.
- [AcousticBrainz](https://acousticbrainz.org/) poskytuje historické charakteristiky získané pomocí Essentie. Z [API](https://acousticbrainz.readthedocs.io/api.html) čteme pouze číselné rozbory a popisná data. Pro porovnání verzí stejný výběr hodnot počítá [audio.py](../../tools/fidelity/audio.py) z celých skladeb generátoru. Vliv odlišných verzí extraktoru, zpěvu a stáří nahrávek přetrvává.
- Profily využívají [600k skladeb](https://www.kaggle.com/datasets/yamaerenay/spotify-dataset-19212020-600k-tracks), [1,2 milionu skladeb](https://www.kaggle.com/datasets/rodolfofigueroa/spotify-12m-songs) a archivní žánry interpretů z [MGD+, Seufitelli a kol.](https://doi.org/10.5281/zenodo.8086643). Ve výběru je 144 315 řádků s měřením. Stejné ID skladby má jeden hlas, při překryvu má přednost první archiv. Interpretovi připadá jeden profil z mediánů vlastností. Pro tempo vybereme skutečně pozorovanou hodnotu s nejmenším součtem vzdáleností na kruhu. Odhady 87 a 174 BPM tak nemohou vyrobit smyšlenou hodnotu 130,5.
- Zdrojové databáze zůstávají mimo repozitář a aplikaci. Nahrávky interpretů se nestahují. Repozitář obsahuje [výběrová pravidla pro každý styl](../../tools/fidelity/references-labels.tsv).

## Výběr a kontrola

V obou panelech přijímáme délku 85–600 s a kladný odhad tempa. U zvukového panelu vybíráme jednu nahrávku na skupinu vydání. Přednost mají záznamy s méně souběžnými štítky. Rovnost rozhoduje deterministicky pořadí podle otisku ID. Znak `+` mezi štítky znamená společný výskyt, středník značí další možný zdroj po vyčerpání prvního. Přednost při rozdělování interpretů mají méně zastoupené štítky. Na styl vychází 11–20 nahrávek a 12–40 profilů v těch zdrojích, které ho obsahují.

Každý třetí a pátý interpret z pěti jde do oddělené kontroly. Kontrolujeme jedinečnost ID nahrávky, skupiny vydání, všech uvedených MusicBrainz ID interpretů, hlavních Spotify ID a normalizovaných jmen napříč oběma částmi. Nelze vyloučit nerozpoznané aliasy, členství ve skupinách a další hosty. V klasické hudbě může kredit označovat skladatele. Dřívější pilotní interpreti se při dostupnosti jeho soupisu vyřazují. Archivní metadata posloužila také k výběru názvů do katalogu.

### Jak se počítá zvukové skóre

1. Vývojová část určí medián a robustní měřítko každé charakteristiky. Mezikvartilové rozpětí dělíme 1,349 a standardizované hodnoty omezíme na ±5. Tempo se promítá na jednotkový kruh podle zlomkové části logaritmu o základu dvě.
2. Vzdálenost dává stejnou váhu pěti skupinám. Jsou jimi spektrální tvar, poměry čtyř pásem, rytmus, dynamika a tónové vlastnosti. K porovnání rozdělení používáme [energetickou vzdálenost](https://doi.org/10.1016/j.jspi.2013.03.018) ve tvaru `E = 2 průměr d(X,Y) − průměr d(X,X) − průměr d(Y,Y)`. Zahrnují se i diagonály. Převod na `100 / (1 + E)` zachovává pořadí a nemá význam procent správnosti.
3. Pro každý štítek se podle středů vývojových vzorků vyberou až tři nejbližší štítky stejné rodiny. Pro každou dvojici se měří, zda má jeden interpret menší energetickou vzdálenost k vlastní skupině. Ve vývojové části se daný interpret při bodování vynechá ze své skupiny. Obě třídy mají stejnou váhu, remíza půl bodu. Volba sousedů a měřítek zůstává společná celému vývojovému vzorku.
4. Vývojová úspěšnost alespoň 60 % je pracovní filtr. Zahrnutí do porovnání vyžaduje také přímý štítek, nejméně šest vývojových a čtyři nezávislé interprety. V závěrečném ověření měříme úspěšnost na dosud oddělených interpretech. Pro srovnání s náhodou 999krát přehazujeme jejich štítky uvnitř rodiny při zachování počtů. Permutační test hodnotí rozlišení skutečných referencí jako celku. O změně generátoru rozhodují jiná měření i poslech.
5. Oddělený ukazatel tempa porovnává 100 skladeb každého stylu s rozdělením pulsů interpretů. [Kruhová transportní vzdálenost](https://arxiv.org/abs/0906.5499) `W` v oktávách se převádí na `100 × (2^W − 1)`. Nižší hodnota znamená bližší rozdělení. Jde o časově vážené tempo generátoru a odhady na straně referencí, proto je ukazatel orientační.

Zvuková shoda při malém počtu celých renderů je citlivá na výběr skladeb. Medián sám neříká, který nástroj je moc hlasitý. Přiblížení ke zpívané nahrávce například zesílením všech středů může konkrétní skladbě uškodit. Ukazatele nenahrazují kontrolu souhry, rytmických přízvuků, frází ani slepý poslech.

## Opakování výpočtu

Python 3.11 a NumPy 2.3.5 postačí pro výpočty nad uloženými charakteristikami. K vytvoření číselných rozborů vlastního zvuku byl použit balíček `essentia==2.1b6.dev1389`. Příkazy se spouštějí z kořene repozitáře.

- Do `.local/fidelity/` patří rozbalená trénovací TSV z MediaEval pro Discogs a Last.fm pod názvy `discogs.tsv` a `lastfm.tsv`. Volitelný `probe.tsv` z dřívějšího pilotu obsahuje sloupce `recording_mbid`, `artist_mbid`, `artist`. Bez pilotního seznamu jde o nový výběr a absolutní výsledky nejsou přímo srovnatelné.
- Do `.local/121/ref/` patří rozbalené `tagtraum.tsv` z trénovací části a tři soubory `discogs-validation.tsv`, `lastfm-validation.tsv` a `tagtraum-validation.tsv`. Používat jen anotace ze záznamu 2553414. V `.local/fidelity/rank/` očekáváme soubory `spotify-dataset-19212020-600k-tracks.zip`, `spotify-12m-songs.zip` a `charts/MGDplus.zip`.
- Každá verze má vlastní adresář (`.local/121/base` a `.local/121/after`), v něm `probe.tsv` z [měření partů](../../tools/fidelity/sections.cpp) a samostatný podadresář `audio/` s JSON z rozboru vlastních skladeb. Při změně archivů použij nový adresář pro výstupy a mezipaměť.

```sh
python3 tools/fidelity/references_test.py
python3 tools/fidelity/references_fetch.py --fetch
python3 tools/fidelity/references_artists.py
python3 tools/fidelity/references.py
```

Po uzavření úprav spustit `python3 tools/fidelity/references.py --final`. Závěrečný režim požaduje 100 stejných počátečních čísel u každého žánru a alespoň dvě shodná zadání pro porovnání zvuku. Při opakovaném ladění podle výsledku už kontrolní data nelze považovat za nezávislá.

Výstupní `sources.json` obsahuje rozsah od 10. do 90. percentilu a medián vývojových referencí. `differences.tsv` ukazuje mediány generátoru proti tomuto rozsahu. `comparison.tsv` a `bpm.tsv` rozlišují obě části a důvod případného vyřazení. `validation.tsv` zachycuje dvojice sousedních štítků, `holdout.json` výsledek permutačního testu.
