# Music Generator 1.22.0

[Tabulka všech 150 žánrů](katalog.tsv) · [Výpočet pro vydání](../../../tools/fidelity/release122.py) · [Ověřené výsledky](release.json) · [Předchozí pokusy s baladou a flamencem](../122-round5/README.md)

**U 93 ze 104 měřitelných žánrů se výsledný zvuk přiblížil vlastním interpretům.** To samo o sobě neznamená, že je člověk pozná. Když jsme u každého žánru seřadili všech 104 profilů od nejpodobnějšího, správný profil skončil první ve 13 případech. U předchozí verze to bylo devět. Drum & bass se posunul ze druhého místa na první, techno ze šestnáctého na dvanácté. U techna je nejbližším jiným stylem tech house.

## Co vychází při stejných zadáních

| Měření | 1.21.0 | 1.22.0 |
|---|---:|---:|
| Průměrná korelace charakteristik s profily interpretů | 0,502 | 0,558 |
| Medián pořadí vlastního žánru mezi 104 profily, menší je lepší | 19 | 12 |
| Průměrný podíl cizích profilů, které vlastní žánr předstihl | 74,49 % | 79,39 % |
| Totéž ve stejné kategorii aplikace | 66,84 % | 71,04 % |
| Vzdálenost od vlastních interpretů, menší je lepší | 1,822 | 1,630 |
| Žánry uvnitř referenčního rozmezí celkové vzdálenosti | 50/104 | 73/104 |
| Žánry uvnitř rozmezí aspoň ve třech ze čtyř složek | 55/104 | 66/104 |
| Partitura všech stylů, prvních 100 skladeb na styl | 88,85 | 90,04 |
| Partitura dalších 40 skladeb na styl | 88,82 | 90,00 |
| Partitura v oddělené stovce na styl | 88,87 | 90,06 |

**Korelace.** U každé z 15 veličin jsme porovnali pořadí žánrů podle mediánu u testovacích interpretů s pořadím u vygenerovaných nahrávek. Šestnáctou veličinou je tempo, u kterého mají dvě souřadnice na kruhu každá poloviční váhu. Dvojnásobné a poloviční tempo se zde považují za stejný pulz. [Průměr Spearmanových korelací](association/features.tsv) je nejvyšší u některých spektrálních znaků. Slabá zůstává dynamika s korelací 0,186. [Při 999 promícháních](association/permutations.tsv) názvů uvnitř kategorií aplikace klesá průměr na 0,314, při volném míchání na 0,001. Pro každou z těchto kontrol vyšlo p = 0,001. Jde o porovnání se záměnou štítků. Netestuje se tím významnost rozdílu mezi vydáními.

**Vzdálenost.** Po [kalibraci](calibration.tsv) má typická dvojice skutečných interpretů vůči testovacím interpretům stejného žánru vzdálenost 1. Mez p95 je 95. percentil vzdáleností dvojic skutečných interpretů z trénovací části. Vedle celé zvukové charakteristiky měříme zvlášť spektrum, produkci, rytmus a tonalitu. Ke zlepšení došlo u 87, 91, 51 a 62 žánrů. Ve 31 stylech zůstává celková vzdálenost za mezí p95. U rocku, flamenca a gangsta rapu se mezi verzemi zvětšila. [Pořadí mezi soupeři](association/styles.tsv) se může zlepšit i v případě, že se vzdálenost od vlastního žánru zvětší.

**Rozsah měření.** Na každou verzi připadá [36 000 partitur ve třech sadách](score-summary.tsv). V hlavní zvukové zkoušce jsou dvě celé skladby na žánr a verzi, indexy 410 a 411. Ve 104 přímo pokrytých žánrech máme 2 421 trénovacích a 1 489 odlišných testovacích interpretů. Škály zvukových charakteristik se odvozují z trénovací části. Testovací interpreti byli použiti i v minulých vyhodnoceních. Využíváme číselné charakteristiky nahrávek a do aplikace nepřidáváme žádné skladby interpretů. Starší varianta výpočtu započítává i nesrovnatelnou veličinu pulzu. [Obě varianty](sensitivity/summary.tsv) musí projít původní kontrolou proti regresím.

## Kam přímá data nedosáhnou

- Pro 43 ze zbývajících 46 stylů lze přímo porovnat tempo a pomocně [obsazení](timbre/README.md). Podíl skutečně zahraných tónů akustických nástrojů koreluje s údajem o akustičnosti u 804 testovacích interpretů hodnotou 0,713. Mezi verzemi se to prakticky nezměnilo. Tento vztah neříká, zda klavír nebo kytara znějí věrohodně.
- [Tempo](tempo/tempo.tsv) má přímé podklady pro celkem 147 žánrů. V kontrolní skupině 144 žánrů s dostupným soupeřem ve stejné kategorii a ve stejném zdroji vychází u 107 z nich vzdálenost tempa k vlastním interpretům menší než průměrná vzdálenost k ostatním. Do souhrnů nevstupují sólový klavír, bollywoodská hudba a jazzová balada. Mají pouze náhradní podklady.
- [Přímých profilů různých druhů](../122-rc4/coverage/README.md) je aspoň 30 u 146 žánrů. U polky je jich 20. Počet přímých interpretů v tabulce zahrnuje i profily bez úplných zvukových charakteristik.
- Žádný uvedený podíl není úspěšnost posluchačů. **Rozpoznávání lidmi a sedm poslechových známek zůstávají nezměřené.** Vydání 1.22.0 se řídí opakovatelným porovnáním s profily interpretů. [Původní postup pro dobrovolný poslech](../122-rc4/poslech.md) zůstal oddělený.

## Reprodukce

Z kořene projektu spouští `python3 tools/fidelity/release122.py` stejnou kontrolu jako sestavení APK. Při změně nástrojů, enginu nebo vstupních tabulek se zastaví. Přepočítá původní párová kritéria na obou akustických profilech a pořadové korelace z uložených mediánů. Vyžaduje posun průměru i většiny stylů ve všech třech sadách partitur, zlepšení vzdálenosti u více než poloviny celého katalogu a lepší rozlišení oproti ostatním profilům i v kategoriích aplikace. V obou případech se musí vlastní profil u většiny měřených stylů umístit v lepší polovině a souvislost musí překonat kontrolu s náhodnými názvy. Kritéria pro toto vydání jsme sestavili při vyhodnocování, takže výsledky mají popisný charakter.

Úplný přepočet mimo telefon vyžaduje [původní číselné podklady](../expanded.md), Python s NumPy a Essentia, CMake a překladač C++20. Příkaz `REF_DIR="$REF" JOBS=2 bash tools/fidelity/compare122.sh .local/nove-mereni` pracuje v nové složce. Verzi 1.21.0 bere z lokálních dějin Git. Shoda výsledku závisí i na verzi zvukového analyzátoru a překladače.

Při opakování po RC4 jsme u 296 ze 300 zadání [porovnali všechny vstupy mixéru](arrangement.tsv) včetně nástrojů, dynamiky a časování. Shodovaly se bajt po bajtu a stejná byla banka i kód zpracování signálu. U této části jsme znovu použili naměřené charakteristiky. Čtyři dotčené nahrávky popové balady a flamenca jsme přepočítali. [Podrobnosti](score-inputs.json) rozlišují převzatá a nová měření.

Ve směsích běží stejné postupy jako v [RC4](../122-rc4/blends/README.md). Automatický test obsazení prošel pro všech 11 175 dvojic při stejném podílu. [Zkouška šesti dvojic ze zvuku](../122-rc4/blends/audible/README.md) upozornila na problém s druhým zvýšením podílu u UK garage a ragtimu. Vývoj a zkoušení probíhají mimo telefon. Při přeskakování skladeb už přehrávač spojí čekající změnu se skokem, aby nenačítal další nástroje do odcházející skladby. [Čas procesoru](../122-round5/README.md) na počítači neudává výdrž telefonu.
