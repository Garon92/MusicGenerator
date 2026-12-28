# Rozšířené reference pro 150 žánrů

**U 149 žánrů máme aspoň 30 interpretů v jednom ze dvou zdrojů.** U polky jich zbývá 20. Po vyřazení zástupných štítků má nejméně 30 interpretů 146 žánrů. Číselné rozbory zvuku od aspoň 30 interpretů s přímým štítkem mají 97 žánrů.

| Typ podkladu | Vývoj | Nová kontrola | Celkem | Žánrů s přímým štítkem | Z nich se 4 a více novými interprety |
|---|---:|---:|---:|---:|---:|
| Zvukové vlastnosti z AcousticBrainz | 2 559 | 1 512 | 4 071 | 108 | 104 |
| Profily interpretů | 4 424 | 2 793 | 7 217 | 146 | 144 |
| Rozlišené identity napříč oběma zdroji | 6 983 | 4 305 | 11 288 | 147 | 147 |

Pro zvuk slouží 17 charakteristik jedné nahrávky od každého interpreta. Profily interpretů lze využít pro porovnání tempa. Jejich ostatní hodnoty nejsou na stejné škále jako výstup zvukového analyzátoru. **Přímý štítek znamená shodu názvu nebo zvoleného podžánru.** Způsobilost k měření zvuku vyžaduje ještě kontrolu rozlišitelnosti mezi příbuznými styly. Samotné počty nedokládají věrohodnost ani hodnocení posluchači.

## Jak vznikla nová kontrolní skupina

Každý interpret z [původního srovnání](references.md) včetně tehdejší kontroly se smí objevit pouze ve vývojové části. Pro kontrolu jsme vyřadili také známé identity pilotních měření. Přednost mají vzácné žánry. U každého zdroje a žánru je cílem 30 interpretů pro vývoj a 20 pro kontrolu. Pokud je nových interpretů málo, kontrola zůstane menší nebo prázdná. Počty se řídí dostupností a identitami bez přihlédnutí k výsledkům generátoru.

Kontrolujeme ID nahrávky, skupiny vydání, všech uvedených interpretů v MusicBrainz, hlavního interpreta ve Spotify, skladby vybrané pro puls a normalizovaná jména. Navíc slučujeme např. jméno kapelníka s označením „and his Orchestra“. U 279 profilů známe jen jméno interpreta. Stejnojmenní interpreti mohou splynout a nezjištěné pseudonymy, členové kapel i hosté se mohou překrývat. U klasiky se někdy uvádí skladatel. Noví jsou jednotliví interpreti podle dostupných kreditů. Zdroje, žánrové štítky a dřívější výběr katalogu se částečně překrývají.

## Zdroje a úpravy

- Použili jsme [předchozí výběr](references.md) z [MediaEval](https://doi.org/10.5281/zenodo.2553414) a rozšířili počet číselných rozborů z [AcousticBrainz](https://acousticbrainz.org/). Nejprve jsme ověřili až 75 kandidátů na styl. Při méně než deseti nových kontrolních interpretech jsme prošli zbývající kandidáty ze stejného seznamu.
- Pro synthwave, polku, highlife a drill jsme ověřili také přesné kladné štítky u oficiálně vydaných nahrávek v [MusicBrainz](https://musicbrainz.org/doc/About/Data_License). Jen u synthwave tento krok dodal dost použitelných záznamů, celkem 11 nových interpretů. ID a štítky zůstávají lokální.
- K historickým profilům z archivů [600 tisíc skladeb](https://www.kaggle.com/datasets/yamaerenay/spotify-dataset-19212020-600k-tracks) a [1,2 milionu skladeb](https://www.kaggle.com/datasets/rodolfofigueroa/spotify-12m-songs) jsme přidali předpočítané charakteristiky z [MGD+, Seufitelli a kol., 2023](https://doi.org/10.5281/zenodo.8086643) a [Almost a million Spotify tracks, Oleg Fostenko, 2024](https://doi.org/10.5281/zenodo.11453410). Obě rozšíření jsou pod [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Vytváříme mediánové profily a z pozorovaných temp vybíráme hodnotu s nejmenším součtem vzdáleností na kruhu. Délku omezujeme na 85 až 600 sekund, u profilů s neuvedenou délkou tento filtr nelze použít. Neúplný nebo chybějící číselný rozbor vyřazujeme.
- U prvních 40 chybějících kreditů highlife a 60 polky jsme zkusili doplnit z veřejné stránky dané skladby pouze ID a jméno interpreta. Vyžadujeme shodné ID skladby a jediný kredit. U drillu obsahuje 34 z 50 profilů konkrétní regionální variantu, např. UK drill nebo Brooklyn drill. Označení drill and bass se vyřazuje.
- [Mapování štítků](../../tools/fidelity/references-labels.tsv) zůstává stejné. Pro sólový klavír zastupuje přímé měření klasický klavír, pro jazzovou baladu souběh jazzu a popové balady, pro Bollywood štítek filmi. U filmové hudby a orchestru jsou přímé profily interpretů, zatímco zvukové štítky jsou zástupné.

Skript nevkládá do generátoru žádnou nahrávku ani melodii. Výpočet používá pouze metadata a předpočítaná čísla.

## Opakování

Výchozí [lokální soubory pro 1.21](references.md) musí zůstat zachované včetně původních seznamů kandidátů a interpretů. Soubor `tracks.csv` z [archivu na Zenodu](https://zenodo.org/records/11453410) patří do `.local/122/ref/`. Níže uvedené příkazy se spouštějí v prostředí s NumPy. Volba `--fetch` povoluje načíst chybějící popisná data. Dotaz na štítky se při první přípravě provádí přímo přes MusicBrainz. Pro přesné opakování je třeba uchovat původní lokální odpovědi. Nový výběr vyžaduje čistý výstupní adresář.

```sh
python3 tools/fidelity/expand_test.py
python3 tools/fidelity/expand_tags.py polka drill highlife synthwave
python3 tools/fidelity/expand_credits.py .local/122/ref/tracks.csv --fetch
python3 tools/fidelity/expand.py --fostenko .local/122/ref/tracks.csv \
  --credits .local/122/ref/credits.json --tags polka drill highlife synthwave --fetch
```

Druhá příprava v samostatném adresáři se stejnými odpověďmi a původními archivy dala shodné tři soubory. Otisky SHA-256 umožňují odhalit změnu podkladů.

```
419689179e4fee81390f9fde0fa928e3c1cea5305b26bbfe49fc44e98400f532  acoustic.tsv
fd8fd05d1377f98bbed8d0debfd1a2716cb6046b69b7989beda1f891bea5d695  artists.tsv
f6170f420ed8969e426eb3689719101c41b0c09f7f31789345d5538eee367991  counts.tsv
```

## Pokrytí jednotlivých stylů

Ve sloupcích se dvěma čísly je první počet interpretů pro vývoj a druhý počet nových interpretů pro kontrolu. Poslední sloupec vyřazuje zástupné štítky z obou zdrojů.

| Styl | Zvuk | Profily interpretů | Celkem | Přímo |
|---|---:|---:|---:|---:|
| House | 28 / 18 | 30 / 20 | 96 | 96 |
| Deep house | 20 / 11 | 30 / 20 | 81 | 81 |
| Techno | 28 / 18 | 30 / 20 | 96 | 96 |
| Trance | 29 / 18 | 30 / 20 | 97 | 97 |
| Drum & bass | 21 / 13 | 30 / 20 | 84 | 84 |
| Dubstep | 24 / 15 | 30 / 20 | 89 | 89 |
| Future bass | 0 / 0 | 30 / 20 | 50 | 50 |
| Synthwave | 20 / 13 | 30 / 20 | 83 | 83 |
| Ambient | 25 / 16 | 30 / 20 | 91 | 91 |
| Downtempo | 25 / 16 | 30 / 20 | 91 | 91 |
| Lo-fi beaty | 0 / 0 | 30 / 20 | 50 | 50 |
| Electro | 24 / 16 | 30 / 20 | 90 | 90 |
| UK garage | 20 / 13 | 40 / 3 | 76 | 76 |
| Chiptune | 26 / 16 | 31 / 8 | 81 | 81 |
| Industrial | 27 / 18 | 30 / 20 | 95 | 95 |
| EDM | 20 / 10 | 30 / 20 | 80 | 80 |
| Tech house | 26 / 17 | 30 / 20 | 93 | 93 |
| Electro house | 22 / 14 | 30 / 20 | 86 | 86 |
| Progressive house | 30 / 19 | 30 / 20 | 99 | 99 |
| Tropical house | 0 / 0 | 30 / 20 | 50 | 50 |
| Hardstyle | 29 / 19 | 34 / 16 | 98 | 98 |
| Psytrance | 28 / 18 | 30 / 20 | 96 | 96 |
| Big room | 0 / 0 | 30 / 20 | 50 | 50 |
| Trip hop | 21 / 14 | 30 / 20 | 85 | 85 |
| Jungle | 27 / 18 | 30 / 20 | 95 | 95 |
| Vaporwave | 20 / 9 | 30 / 20 | 79 | 79 |
| Liquid funk | 0 / 0 | 30 / 20 | 50 | 50 |
| Phonk | 0 / 0 | 33 / 15 | 48 | 48 |
| Electro swing | 15 / 0 | 30 / 20 | 65 | 65 |
| Big beat | 21 / 13 | 30 / 20 | 84 | 84 |
| Disco | 23 / 14 | 30 / 20 | 87 | 87 |
| Funk | 24 / 16 | 30 / 20 | 90 | 90 |
| Soul | 24 / 16 | 30 / 20 | 90 | 90 |
| Neo-soul | 21 / 14 | 30 / 20 | 85 | 85 |
| R&B | 20 / 12 | 30 / 20 | 82 | 82 |
| Gospel | 27 / 17 | 30 / 20 | 94 | 94 |
| Motown | 23 / 14 | 30 / 20 | 87 | 87 |
| New jack swing | 20 / 7 | 30 / 20 | 77 | 77 |
| Nu disco | 0 / 0 | 30 / 20 | 50 | 50 |
| Boom bap | 17 / 0 | 30 / 20 | 67 | 67 |
| Trap | 23 / 14 | 30 / 20 | 87 | 87 |
| Hip-hop | 23 / 15 | 30 / 20 | 88 | 88 |
| Rap | 30 / 19 | 30 / 20 | 99 | 99 |
| Drill | 0 / 0 | 30 / 20 | 50 | 50 |
| Grime | 25 / 16 | 30 / 20 | 91 | 91 |
| Pop rap | 20 / 12 | 30 / 20 | 82 | 82 |
| Jazz rap | 23 / 14 | 38 / 12 | 87 | 87 |
| Gangsta rap | 20 / 10 | 30 / 20 | 80 | 80 |
| West Coast rap | 20 / 12 | 30 / 20 | 82 | 82 |
| Reggae | 24 / 16 | 30 / 20 | 90 | 90 |
| Dub | 21 / 13 | 30 / 20 | 84 | 84 |
| Afrobeat | 20 / 10 | 34 / 16 | 80 | 80 |
| Afrobeats | 0 / 0 | 30 / 20 | 50 | 50 |
| Amapiano | 0 / 0 | 30 / 20 | 50 | 50 |
| Afro house | 0 / 0 | 27 / 18 | 45 | 45 |
| Dancehall | 24 / 15 | 30 / 20 | 89 | 89 |
| Ska | 21 / 13 | 30 / 20 | 84 | 84 |
| Soca | 0 / 0 | 30 / 20 | 50 | 50 |
| Highlife | 0 / 0 | 27 / 7 | 34 | 34 |
| Kizomba | 0 / 0 | 30 / 20 | 50 | 50 |
| Swing | 20 / 13 | 30 / 20 | 83 | 83 |
| Jazzová balada | 20 / 11 | 0 / 0 | 31 | 0 |
| Bossa nova | 20 / 8 | 30 / 20 | 78 | 78 |
| Blues | 30 / 20 | 30 / 20 | 100 | 100 |
| Jazz fusion | 27 / 17 | 30 / 20 | 94 | 94 |
| Jazz | 20 / 12 | 30 / 20 | 82 | 82 |
| Smooth jazz | 21 / 13 | 30 / 20 | 84 | 84 |
| Latin jazz | 23 / 15 | 30 / 20 | 88 | 88 |
| Bebop | 20 / 6 | 30 / 20 | 76 | 76 |
| Ragtime | 20 / 12 | 21 / 2 | 55 | 55 |
| Acid jazz | 24 / 15 | 19 / 6 | 64 | 64 |
| Big band | 21 / 13 | 30 / 20 | 84 | 84 |
| Dixieland | 20 / 12 | 27 / 7 | 66 | 66 |
| Rock | 24 / 15 | 30 / 20 | 89 | 89 |
| Indie rock | 30 / 19 | 30 / 20 | 99 | 99 |
| Metal | 30 / 20 | 30 / 20 | 100 | 100 |
| Punk rock | 27 / 18 | 30 / 20 | 95 | 95 |
| Post-rock | 26 / 17 | 30 / 20 | 93 | 93 |
| Hard rock | 21 / 14 | 30 / 20 | 85 | 85 |
| Alternativní rock | 29 / 19 | 30 / 20 | 98 | 98 |
| Grunge | 29 / 19 | 30 / 20 | 98 | 98 |
| Pop punk | 26 / 17 | 30 / 20 | 93 | 93 |
| Progresivní rock | 24 / 16 | 30 / 20 | 90 | 90 |
| Psychedelický rock | 26 / 17 | 30 / 20 | 93 | 93 |
| New wave | 24 / 16 | 30 / 20 | 90 | 90 |
| Alternativní metal | 20 / 13 | 30 / 20 | 83 | 83 |
| Metalcore | 20 / 13 | 30 / 20 | 83 | 83 |
| Nu metal | 20 / 11 | 30 / 20 | 81 | 81 |
| Death metal | 30 / 20 | 30 / 20 | 100 | 100 |
| Black metal | 30 / 19 | 30 / 20 | 99 | 99 |
| Symfonický metal | 20 / 12 | 30 / 20 | 82 | 82 |
| Country | 20 / 13 | 30 / 20 | 83 | 83 |
| Folk | 25 / 16 | 30 / 20 | 91 | 91 |
| Keltská hudba | 23 / 15 | 30 / 20 | 88 | 88 |
| Polka | 0 / 0 | 12 / 8 | 20 | 20 |
| Bluegrass | 24 / 15 | 30 / 20 | 89 | 89 |
| Folk rock | 23 / 15 | 30 / 20 | 88 | 88 |
| Indie folk | 23 / 15 | 30 / 20 | 88 | 88 |
| Country pop | 23 / 15 | 30 / 20 | 88 | 88 |
| Písničkářská tvorba | 24 / 16 | 30 / 20 | 90 | 90 |
| Irský folk | 22 / 14 | 30 / 20 | 86 | 86 |
| Salsa | 25 / 16 | 30 / 20 | 91 | 91 |
| Samba | 21 / 13 | 30 / 20 | 84 | 84 |
| Reggaeton | 20 / 5 | 30 / 20 | 75 | 75 |
| Tango | 23 / 14 | 30 / 20 | 87 | 87 |
| Cumbia | 20 / 6 | 30 / 20 | 76 | 76 |
| Latin pop | 23 / 15 | 30 / 20 | 88 | 88 |
| Latinský rock | 22 / 14 | 30 / 20 | 86 | 86 |
| Baile funk | 0 / 0 | 30 / 20 | 50 | 50 |
| Latinský trap | 0 / 0 | 30 / 20 | 50 | 50 |
| Bachata | 0 / 0 | 30 / 20 | 50 | 50 |
| Merengue | 0 / 0 | 30 / 20 | 50 | 50 |
| Corridos | 0 / 0 | 30 / 20 | 50 | 50 |
| Norteño | 0 / 0 | 30 / 20 | 50 | 50 |
| Banda | 0 / 0 | 30 / 20 | 50 | 50 |
| Ranchera | 0 / 0 | 30 / 20 | 50 | 50 |
| Mariachi | 0 / 0 | 30 / 20 | 50 | 50 |
| Sertanejo | 0 / 0 | 30 / 20 | 50 | 50 |
| Pagode | 0 / 0 | 30 / 20 | 50 | 50 |
| Soundtrack | 20 / 2 | 30 / 20 | 72 | 50 |
| Klasika | 25 / 16 | 30 / 20 | 91 | 91 |
| Baroko | 20 / 8 | 30 / 20 | 78 | 78 |
| Minimalismus | 0 / 0 | 38 / 12 | 50 | 50 |
| Sólový klavír | 20 / 10 | 35 / 7 | 72 | 0 |
| Opera | 21 / 14 | 21 / 12 | 68 | 68 |
| Orchestr | 11 / 0 | 30 / 20 | 61 | 50 |
| Herní hudba | 20 / 11 | 30 / 20 | 81 | 81 |
| New age | 26 / 16 | 30 / 20 | 92 | 92 |
| Klasická kytara | 0 / 0 | 30 / 20 | 50 | 50 |
| Pop | 21 / 14 | 30 / 20 | 85 | 85 |
| Synth-pop | 23 / 14 | 30 / 20 | 87 | 87 |
| Popová balada | 20 / 12 | 0 / 0 | 32 | 32 |
| Dance-pop | 21 / 14 | 30 / 20 | 85 | 85 |
| Pop rock | 24 / 15 | 30 / 20 | 89 | 89 |
| Indie pop | 20 / 11 | 30 / 20 | 81 | 81 |
| Hyperpop | 0 / 0 | 30 / 20 | 50 | 50 |
| Elektropop | 20 / 13 | 30 / 20 | 83 | 83 |
| Akustický pop | 0 / 0 | 30 / 20 | 50 | 50 |
| Bedroom pop | 0 / 0 | 30 / 20 | 50 | 50 |
| K-pop | 0 / 0 | 30 / 20 | 50 | 50 |
| J-pop | 20 / 12 | 30 / 20 | 82 | 82 |
| Mandopop | 0 / 0 | 30 / 20 | 50 | 50 |
| City pop | 0 / 0 | 19 / 12 | 31 | 31 |
| Bollywood | 0 / 0 | 30 / 20 | 50 | 0 |
| Hindustánská klasika | 18 / 0 | 38 / 12 | 68 | 68 |
| Arabský pop | 0 / 0 | 30 / 20 | 50 | 50 |
| Turecký pop | 0 / 0 | 30 / 20 | 50 | 50 |
| Dangdut | 0 / 0 | 30 / 20 | 50 | 50 |
| Flamenco | 20 / 10 | 30 / 20 | 80 | 80 |
| Fado | 17 / 0 | 30 / 20 | 67 | 67 |
