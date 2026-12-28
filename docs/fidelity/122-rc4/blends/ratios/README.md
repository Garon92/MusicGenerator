# Kontrola různých poměrů v RC3 a RC4

**Při 50 a 75 % flamenca ubylo půltónových souzvuků. Při 75 % ale přibylo těsných nízkých intervalů.** Osm čerstvých zadání pro každý ze 149 partnerských stylů ve třech poměrech a navíc klavír s popem dává 3 600 párových srovnání. Obě sestavení dostala stejná zadání. V rámci této kontroly se generátor neupravoval.

| Flamenco | Skladeb | Změněné zápisy | Půltóny RC3 → RC4 | Nízké intervaly RC3 → RC4 | Unisona RC3 → RC4 |
|---|---:|---:|---:|---:|---:|
| 25 % | 1 192 | 0 | 4 734 → 4 734 | 2 539 → 2 539 | 106 532 → 106 532 |
| 50 % | 1 192 | 438 | 3 440 → 2 681 | 1 798 → 1 803 | 107 066 → 105 422 |
| 75 % | 1 192 | 275 | 685 → 357 | 1 111 → 1 223 | 33 888 → 33 307 |

Při 25 % flamenco určuje harmonii jen s klavírem, všech osm těchto skladeb je v 6/8. Pravidlo RC4 se týká společné harmonie flamenca ve 4/4. Ve všech 294 skladbách v 6/8 a ve všech 24 kontrolách klavíru s popem se otisky zápisu shodují.

| Flamenco | Skladeb s překryvy v obou verzích | Průměrný podíl půltónů RC3 → RC4 | Průměrný podíl nízkých intervalů RC3 → RC4 |
|---|---:|---:|---:|
| 25 % | 1 177 | 0,44395 → 0,44395 % | 0,27841 → 0,27841 % |
| 50 % | 1 164 | 0,34116 → 0,25873 % | 0,19564 → 0,19776 % |
| 75 % | 671 | 0,22812 → 0,12972 % | 0,35244 → 0,39589 % |

Celkové počty mezi poměry nelze číst jako stupnici kvality. Při 75 % flamenca má mnoho partnerů jen rytmický part. V každém z poměrů 50 a 75 % půltónů po součtu přes partnery ubylo v sedmi zadáních z osmi, v jednom zůstal počet stejný. Nízké intervaly při 75 % přibyly ve čtyřech zadáních, ve dvou ubyly a ve dvou zůstaly stejné. Největší nárůst za dvojici má nu disco (16 → 34), v zadání 974775754 z 0 na 19.

## Partneři flamenca

| Skupina | Flamenco | Skladeb | Půltóny RC3 → RC4 | Nízké intervaly RC3 → RC4 |
|---|---:|---:|---:|---:|
| Klubové rytmy | 25 % | 72 | 52 → 52 | 19 → 19 |
| Klubové rytmy | 50 % | 72 | 25 → 5 | 34 → 35 |
| Klubové rytmy | 75 % | 72 | 29 → 11 | 12 → 21 |
| Elektronika s pravidelným kopákem | 25 % | 112 | 133 → 133 | 72 → 72 |
| Elektronika s pravidelným kopákem | 50 % | 112 | 144 → 30 | 69 → 78 |
| Elektronika s pravidelným kopákem | 75 % | 112 | 28 → 12 | 52 → 65 |
| Akustičtější styly | 25 % | 640 | 2 444 → 2 444 | 1 841 → 1 841 |
| Akustičtější styly | 50 % | 640 | 1 914 → 1 618 | 1 364 → 1 355 |
| Akustičtější styly | 75 % | 640 | 477 → 289 | 795 → 830 |

Klubové rytmy označují devět stylů podle interního příznaku `Style::club()`. Doplňkový pohled na 14 elektronických stylů se čtvrťovým kopákem zahrnuje i house a EDM, které v tomto úzkém výběru chybějí. Vychází ze sloupců `family = Elektronika` a `groove = floor` v `traits.tsv` a s klubovými rytmy se překrývá. Akustičtější skupinu tvoří 80 stylů mimo první skupinu s hodnotou `Acoustic` alespoň 0,65 v generátoru. Jde o pracovní rozdělení hudební banky.

## Co ovládá vstupní poměr

Ve všech 3 576 skladbách s flamencem hrají v hlavních částech oba hráči. V RC4 připadá na flamenco průměrně 51,71 %, 55,19 % a 59,35 % rytmických nástupů. Rozdíl ve váze je dobře vidět v tom, kdo určuje harmonii. Při 25 % ji flamenco určuje u 8 skladeb, při 50 % u 880 a při 75 % u všech 1 192. Podíl nástupů mezi krajními vahami stoupá u 141 partnerů, ve všech třech stupních neklesá jen u 97. Například s písničkářem jsou průměry 72,25 %, 74,84 % a 61,94 %. Obě verze mají shodně tři případy při 50 % a dva při 75 %, kdy má jeden hráč méně než desetinu vstupů. Všechny se týkají ambientu.

U klavíru s popem klavírista vždy hraje hlavní linku nad popovou harmonií. Při 25 % klavíru ve všech osmi skladbách doprovází popová rytmika, při 50 a 75 % hraje klavírista sám. Klavírních úhozů hlavní linky je za osm skladeb postupně 3 086, 3 034 a 2 787 v obou verzích.

## Výpočet a opakování

Sonda přebírá přímo z `blend122.cpp` kontrolní příklad i rozpoznání hráčů, hlavních částí a překryvů. Stejnému hráči započítá všechny úhozy ve stejné dvaatřicetině jako jeden nástup. V překryvu nejméně 125 ms s druhým hráčem se každý příchozí tón počítá v příslušné kategorii nejvýše jednou. Nízké intervaly mají oba tóny pod MIDI 55 a odstup jednoho až čtyř půltónů. Půltóny sledujeme ve všech polohách. Obě kategorie se překrývají. Průměry podílů jsou přes skladby, v nichž se hlasy obou hráčů překrývají v obou verzích.

Změnu zápisu zjišťujeme podle otisku not, jejich přednesu, nástrojů, formy, metra a akordů. Vstupní poměr ovlivňuje přidělení hudebních rolí. Četnost nástupů nevypovídá o hlasitosti ani rozpoznatelnosti. Test nezahrnuje render zvuku ani slepý poslech. Všech osm zadání `974720321 + 7919 × i` pro i od 1 do 8 je společných pro každý poměr i dvojici.

Z kořene projektu se dvěma sestavenými verzemi, každou s `libengine.a` a `engine/src`, lze test spustit příkazem níže. Stačí Python 3 a překladač C++20. Volba `--summarize` znovu spočítá tabulky ze souborů `rc3.tsv` a `rc4.tsv` ve stávající výstupní složce.

```sh
nice -n 17 python3 tools/fidelity/ratios122.py .local/122d/nextapp .local/122d/current .local/ratios-porovnani
```

[Skupiny](groups.tsv) · [Dvojice](partners.tsv) · [Jednotlivá zadání](seeds.tsv) · [RC3](rc3.tsv) · [RC4](rc4.tsv) · [Otisky vstupů](versions.tsv)
