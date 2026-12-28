# Popová balada a flamenco po RC4

Ve [dvou dodatečných dvojicích skladeb](../122-rc4/recheck.tsv) zněly oba styly při srovnání číselných charakteristik dál od skladeb interpretů než u 1.21.0. Proto jsme se jim věnovali ještě samostatně. V 1.22.0 je **varianta D**. V tabulkách znamená `base` RC4, `trial` A, `second` B, `final` C a `touch` D. Proti původní 1.21.0 srovnává až [měření vydané verze](../122-release/README.md).

## Které změny zůstaly

- **Balada.** V první sloce se basa i bicí přidají teprve po dvou taktech. Klavír odpovídá ve vyšším rejstříku, pokud nepřekryje zpěvnou linku. Držené tóny před návratem motivu uvolňují místo dalšímu nástupu. Malý buben a kopák jsme ztišili, zavřená hi-hat v refrénu vede osminy.
- **Flamenco.** Druhá kytara nechává spodní strunu doznít a odpovídá pohybem na vyšší struně. Když sólista míří o půltón vedle, doprovod tón zkrátí nebo vynechá. Změnily se i přízvuky tleskání a odpovědi v mezerách.
- **Směsi.** Úpravy cílí jen na samostatné styly s automatickým rytmem. Ve [čtyřech směsích](mix-d.tsv) se RC4, C a D shodovaly po jednotlivých bajtech výpisu not i výsledných 52 sekund stereo zvuku. Tato zkouška o dalších poměrech nic neříká.

## Dva experimenty s osmi skladbami každého stylu

Měřili jsme vždy dvě po sobě jdoucí celé skladby proti stejným interpretům a pak vzali průměr čtyř takových vzdáleností. Menší je blíž. Indexy 14 840 až 14 847 platí pro A a B. Dalších osm od 15 760 platí pro C a D. Mezi experimenty se liší výchozí skladby i hodnoty RC4. Výběr je vývojový a používá opakovaně stejné testovací interprety.

| Styl | RC4 | A | B | RC4 na dalších skladbách | C | D |
|---|---:|---:|---:|---:|---:|---:|
| Popová balada | 1,654 | 2,101 | 2,100 | 1,796 | 1,502 | 1,540 |
| Flamenco | 1,720 | 1,660 | 1,666 | 1,668 | 1,629 | 1,635 |

U balady jsme v A a B omezili paletu nástrojů. Partitura vypadala lépe, ale ve třech ze čtyř dvojic se výsledný zvuk vzdálil. V C se vrátilo původní obsazení. C má z obou novějších variant nižší průměrnou vzdálenost v hlavním profilu. U D se u balady proti RC4 přiblížily všechny čtyři složky ve všech čtyřech dvojicích, včetně rytmu. U flamenca se ve třech dvojicích přiblížil celek. Rytmická složka se naopak ve všech čtyřech vzdálila. Zůstává to slabé místo i při lepší tonalitě.

[A a B](ab/distance.tsv) · [Jednotlivé dvojice](ab/pairs.tsv) · [C a D](cd/distance.tsv) · [Jednotlivé dvojice](cd/pairs.tsv) · [Postup výpočtu](../../../tools/fidelity/contrast122.py)

## Kontrola vůči verzi 1.21.0

Aby se zlepšení proti RC4 nezaměnilo s pokrokem proti 1.21.0, zahráli jsme osm skladeb od indexu 15 760 také v původní verzi. V této [tabulce](against-121/distance.tsv) znamená `old` verzi 1.21.0 a `touch` vydávanou 1.22.0. Sloupce s příponou `_closer` stále porovnávají oba výsledky s RC4. Z [jednotlivých dvojic](against-121/pairs.tsv) vychází u balady příznivější výsledek 1.22.0 ve čtyřech ze čtyř dvojic, v průměru 1,609 → 1,540. U flamenca vychází ve všech čtyřech lépe 1.21.0. Vzdálenost roste z 1,364 na 1,635, u spektra z 0,943 na 2,300. To je opakovaně pozorované zhoršení.

## Další kontroly

[Kontrola všech 150 stylů](notes/summary.tsv) pokrývá 100 + 40 + 100 partitur na styl a variantu. [Výpisy sekcí](notes/scores.tsv) se u 148 ostatních stylů shodují s RC4. Skóre závislé na ostatních stylech se může přesto změnit. U flamenca bylo u RC4 v 21 144 taktech celkem devět taktů s téměř souběžnými půltónovými nástupy melodie a doprovodu. U A jich bylo 126, u B 134, u C a D opět devět. [Podrobně po sadách](notes/detail.tsv).

Na [dalších 100 skladbách každého stylu](answers.tsv) jsme [samostatně](../../../tools/fidelity/answers122.cpp) sledovali delší překrytí hlavní linky a vybrnkávání o půltón vedle. Při překrytí přes desetinu doby v témže taktu jsme u flamenca napočítali 24 případů u RC4, 356 u A, 375 u B a nulu u C i D. Zkouška se týká pouze těchto dvou partů. U balady mělo 2 435 z 2 792 taktů refrénu oba údery na druhou a čtvrtou dobu v RC4 i D.

[První měření CPU](cost.tsv) na Macu ukázalo u C proti RC4 nárůst o 2,43 % na čtyřech zadáních na styl po 24 s. V [delším opakování](repeated.tsv) šest nových zadání na styl vystřídalo všechna pořadí verzí. Po osmi sekundách zahřátí jsme měřili 64 s přehrávání. Průměrná zátěž RC4, C a D byla 14,87, 14,66 a 14,74 ms procesoru za sekundu zvuku. Rozdíly jsou malé a první dva výsledky pro C mají opačný směr. Výdrž telefonu jsme neměřili.
