# Rozlišitelnost profilů při losování čtyř odpovědí

**Průzkumná kontrola.** Algoritmus vybírá podle číselných charakteristik skladeb. Výpočet nečte hlasy posluchačů, nezjišťuje lidskou rozpoznatelnost a nemění hudební skóre ani podmínky vydání.

Přímá data má v potřebném počtu 104 ze 150 stylů. Úplná čtveřice existuje pro **83 stylů ve 18 z 29 skupin**. Ze 219 možných nabídek jich můžeme posoudit 74. Při skutečném losování jde o **32,18 % otázek** (28/87). O zbývajících otázkách tento odhad nic neříká.

| Výběr | Čtveřic | Stylů | Kontrolní interpreti | 1.21 | Kandidát | Změna v p. b. |
|---|---:|---:|---:|---:|---:|---:|
| Přímá data | 74 | 83 | 46,28 % | 37,68 % | 41,61 % | +3,93 |

Hlavní srovnání zahrnuje 1220 kontrolních interpretů a 166 skladeb na verzi. Pro každou úplnou nabídku mají čtyři cíle stejnou pravděpodobnost. Samotné názvy tedy umožní v průměru 25 % zásahů. Původní příznak výběru stylů `selected` zde nepoužíváme.

| Zadání | 1.21 | Kandidát | Změna v p. b. |
|---|---:|---:|---:|
| 4222521 | 38,93 % | 45,18 % | +6,25 |
| 4230440 | 36,43 % | 38,04 % | +1,61 |

## Sousední styl z katalogu

Žánr uvedený ve sloupci `neighbor` v `traits.tsv` může být v nabídce u 128 ze 150 cílů. Figuruje v 497 z 876 kombinací nabídky a cíle. Po zohlednění losování ho obsahuje 62,93 % otázek. Mezi úplnými nabídkami je dostupný u 68 z 83 cílů (63,04 % vyhodnotitelných otázek).

Mezi styly, jejichž soused je v jiné skupině, patří Tropical house, Techno, Dubstep, Hyperpop, Indie pop, Dancehall, Afro house, Jazz, Grunge, Metal, Folk rock, Latinský rock, Pop rock, Indie folk, Merengue, Reggaeton, Klasická kytara, Fado, Hindustánská klasika, Dance-pop, J-pop, Bollywood.

## Výpočet

Každá skupina přispívá jednou otázkou. Ve skupině o čtyřech, pěti nebo šesti stylech se losuje z jedné, pěti nebo patnácti čtveřic. Proto se jejich váhy liší. Po omezení na úplné nabídky dělíme původní váhu jejich součtem. Uvnitř nabídky průměrujeme přes čtyři možné cíle. Každý interpret i každé zadání mají v rámci daného cíle stejnou váhu.

Používáme přímé profily AcousticBrainz s nejméně šesti trénovacími a čtyřmi kontrolními interprety. **Počítáme s 16 charakteristikami.** Z profilů interpretů i obou verzí generátoru jsme před výpočtem vyřadili `pulse`. Knihovna Essentia (36ec3d92) ukládá u prvního vrcholu rytmického histogramu jeho váhu a šířku do stejné položky. Hodnoty proto nelze spolehlivě porovnat. Měřítka vycházejí pouze z trénovacích interpretů. Pět skupin má po 20 % váhy. V rytmické skupině mají tempo a četnost nástupů po 10 %. Dvě souřadnice kruhového tempa se dělí o váhu jediné charakteristiky.

Algoritmus vybere nejnižší energetickou vzdálenost, při shodě rozdělí bod. Nabídky se opakují nad stejnými interpretacemi, nevytvářejí další nezávislé skladby. Dvě zadání a deskriptory celých skladeb nestačí k závěru o rozpoznání krátkých úryvků.

## Doplňková kontrola podle původního výběru stylů

Původní kalibrace se 17 charakteristikami označila 64 stylů jako `selected`. Tento starší výběr jsme nepřepočítali. Používáme ho pouze pro kontrolu citlivosti. Po omezení na čtveřice složené výhradně z těchto stylů zbývá 9 nabídek pro 21 stylů, což odpovídá 3,45 % otázek.

I zde počítáme se 16 charakteristikami bez `pulse`. Výsledek u kontrolních interpretů je 45,44 %, u 1.21 42,50 % a u kandidáta 45,83 %.

[Skupiny](groups.tsv) · [Všech 150 stylů](styles.tsv) · [Nabídky](quartets.tsv) · [Záměny](confusion.tsv) · [Výsledky a otisky](summary.json)
