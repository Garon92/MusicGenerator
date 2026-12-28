# Music Generator 1.22.0-rc.2

Toto je archiv nezveřejněné verze 30. [Výsledky všech 150 žánrů](calibration.tsv) · [Sedm oblastí po žánrech](areas.tsv) · [Poslech](listening.tsv) · [Kritéria vydání](status.json) · [Souhra dvojic](blends/README.md)

**Žádné poslechové hlasy.** Procenta úspěšnosti posluchačů i jejich známky zůstávají prázdné. Průměr bodů partitury se na 100 skladbách na styl oproti 1.21 posunul z 88,85 na 90,03, na dalších 40 z 88,82 na 90,00. U jungle přetrval na druhé sadě pokles přes tři body. Ve [třetí sadě po 100 skladbách](replication/scores.tsv) vyšlo 88,87 pro 1.21, 89,93 pro rc.1 a 90,05 pro rc.2. Jde o výpočet ze zápisu hudby. Kalibrace pracuje se stejnými interpretovými štítky a zvukovými charakteristikami jako [první kandidát](../122/README.md).

## Změny v hudbě

U drum & bass se změnil začátek a dozvuk virblu i skládání basových vrstev. UK garage má vlastní bicí, odpovědi basy a krátké syntetické hlasové střihy. Punk používá tlumení power akordů, přerušované kopáky a basové odpovědi. Ragtime má úspornější přehmaty levé ruky. Chiptune a herní hudba mají samostatné rozdělení hlasů a přízvuků. U flamenca jsme nahradili dosavadní doprovod instrumentální buleríou včetně tlesků a hry na nylonové struny.

Při vývoji jsme vycházeli také z popisů [rytmiky UK garage](https://www.attackmagazine.com/technique/beat-dissected/uk-garage/), [tvorby UK garage](https://www.musicradar.com/how-to/uk-garage-tutorial) a [práce producenta drum & bass s bicími a basou](https://www.ableton.com/en/blog/made-in-ableton-live-stranjah/). Konkrétní skladby vytváří místní generátor.

V [opakovaném měření zvuku](replication/audio.tsv) používáme 12 dalších celých skladeb pro každý ze sedmi stylů. Sloupce base, rc a trial označují 1.21, rc.1 a rc.2. Porovnáváme vždy šest dvojic [se stejným zadáním](replication/pairs.tsv). Menší vzdálenost je příznivější. Dvojice vůči rc.1 dopadly lépe v 6/6 u drum & bass, punku i ragtime, 5/6 u UK garage, 3/6 u chiptune a herní hudby a 0/6 u flamenca. U ragtime je měření průzkumné. Zhoršení flamenca z 1,295 na 2,261 vedlo k další úpravě. Porovnávání verzí opakovaně využívá stejnou sadu skutečných interpretů.

- [Hra a forma](performance.tsv) a [metrum](rhythm.tsv) vycházejí ze zahraných partů. V testu pestrosti ragtime, UK garage a flamenca kontrolujeme úzkou paletu nástrojů a požadujeme odlišný rytmický otisk hlavních partů nejméně v polovině zkoušených skladeb. Pouhá výměna nástroje tento požadavek nesplní. Starší zkouška požadovala větší počet různých obsazení i u těchto tří stylů.
- [Náročnost přehrávání](cost/method.md) na 42 dvojicích proti rc.1 klesla na Macu v průměru o 8,41 %. Chiptune vyšlo přibližně o 6 % dráž. Skutečná výdrž telefonu není změřená.
- Poslechový pilot obsahuje 150 dvojic generovaných skladeb. Z 29 skupin po čtyřech až šesti příbuzných stylech se každému posluchači losuje jedna otázka na skupinu. V náhodně vybrané čtveřici názvů má každý stejnou pravděpodobnost být cílem. Čtyři bloky mají 8, 8, 8 a 5 otázek. Nejbližší soused z jiné skupiny může mezi odpověďmi chybět. Starší [experiment se čtveřicemi](../122/quartets/README.md) hodnotí strojové rozlišování reálných popisů zvuku a skladeb rc.1, nikoli odezvu posluchačů.
- Prošlo 13 skupin nativních testů, 56 jednotkových testů, 54 testů na emulátoru Androidu, kontrola všech 300 nahrávek v prohlížeči a zkouška zamítnutí vydání bez hlasů. Lint hlásil 11 upozornění a žádnou chybu. Otisk SHA-256 podepsaného APK je `5bc3737d194f39209c5a0bf5522f2ed6b6096ccdd067f9f94151cf7f8f4ebf48`.
