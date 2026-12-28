# Obsazení a trojdobé takty

U **43 ze 46 žánrů bez dostatečného přímého zvukového profilu** můžeme porovnat pořadí podle obsazení s metadaty 804 interpretů. Vychází podobně pro obě verze. Výsledek se nezapočítává do hodnocení zvuku ani do rozpoznatelnosti.

| Srovnání napříč žánry | Žánrů | Interpretů | ρ 1.21 | ρ 1.22 | ρ po přeházení v kategorii u 1.22 | p u 1.22 |
|---|---:|---:|---:|---:|---:|---:|
| Obsazení u chybějících profilů | 43 | 804 | 0,7122 | 0,7125 | 0,4924 | 0,003 |
| Trojdobé takty u chybějících profilů | 43 | 804 | 0,4810 | 0,4810 | 0,3101 | 0,115 |
| Obsazení v celém dostupném vzorku | 144 | 2 761 | 0,7687 | 0,7708 | 0,5938 | 0,001 |
| Trojdobé takty v celém dostupném vzorku | 144 | 2 761 | 0,2520 | 0,2520 | 0,1364 | 0,059 |

[Tabulka 150 stylů](timbre.tsv) · [Korelace a kontroly](summary.json) · [Počty 1.21](old.tsv) · [Počty 1.22](new.tsv)

## Co se porovnávalo

- **Obsazení.** V úplné partituře jedné skladby jsme spočítali podíl tónů, pro které generátor použil banku vzorků akustického nástroje. Přesný [seznam bank](../../../../tools/fidelity/timbre122.cpp) zahrnuje například klavír, kontrabas a smyčce. Elektrická kytara, elektrické klávesy a syntéza zůstávají ve jmenovateli. Bicí a efekty jsme vynechali. Každý tón včetně jednotlivých tónů akordu má stejnou váhu bez ohledu na délku a hlasitost. Jednotlivé skladby mají také stejnou váhu. Druhou veličinou je medián hodnot `acousticness` testovacích interpretů. Ty pocházejí z metadat nahrávek. Podíl nástrojů v partituře a vlastnost hotové nahrávky mají různý význam. Z korelace nelze odvodit, že určitý nástroj věrně zní.
- **Metrum.** Průměr podílů trojdobých taktů v jednotlivých skladbách porovnáváme s podílem interpretů s mediánem `time_signature` přesně 3. Medián může mít hodnotu 3,5. Trojdobé takty se vygenerovaly jen u 5 ze 43 stylů a při přeházení uvnitř kategorií je výsledek neprůkazný. V obou verzích vyšly stejné podíly.
- **Pokrytí.** Vyžadujeme alespoň čtyři přímo přiřazené testovací interprety podle stejného pravidla jako u [tempa](../tempo/tempo.tsv). Ze 46 chybí jazzová balada, u stylů filmi a sólový klavír jsou k dispozici pouze náhradní přiřazení. Ze 104 s přímým zvukovým profilem zde navíc vypadává popová balada, UK garage a ragtime. Interpreti v testovací části jsou oddělení od trénovací části. Jde o opakované použití dřívějšího rozdělení dat.
- **Kontroly.** Počítáme Spearmanovu korelaci mezi styly s průměrnými pořadími při shodě. U 999 přeházení profilů interpretů zachováváme ve druhé kontrole kategorie aplikace. Hodnota p je jednostranná, bez korekce na více testů. Porovnává korelaci s přeházením. Rozdíl mezi verzemi ani jeho významnost netestuje.

## Opakování

Dvě sestavení sondy procházejí stejné indexy 410 až 449 u každého žánru. [Výpočet](../../../../tools/fidelity/timbre122.py) ověřuje vstupy vůči [kalibraci](../calibration.json) a u všech 12 000 partitur kontroluje počet taktů a tónů proti původnímu výpisu. Zveřejněné součty umožňují opakovat výpočet s místními vstupy kalibrace i bez nového běhu sondy.

```sh
set -eu
d=docs/fidelity/122-release
root=.local/122e/promote/d
tmp=$(mktemp -d)
for tag in old new
do
  case "$tag" in
    old) b=.local/122/base ;;
    new) b=.local/122e/touch ;;
  esac
  c++ -std=c++20 -O2 -pthread -I"$b/engine/src" tools/fidelity/timbre122.cpp "$b/libengine.a" -o "$tmp/probe"
  "$tmp/probe" > "$tmp/$tag.tsv"
  cmp "$tmp/$tag.tsv" "$d/timbre/$tag.tsv"
done
.local/venv/bin/python -B tools/fidelity/timbre122_test.py
.local/venv/bin/python -B tools/fidelity/timbre122.py --root "$root" --version app --calibration "$d" --out "$d/timbre"
```
