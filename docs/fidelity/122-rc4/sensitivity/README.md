# Co se stalo s měřením rytmu

Při pravidelném kliku 123 BPM vyšla u extraktoru váha vrcholu 0. Při přímém součtu ze stejného histogramu vyšlo 0,9375. Při nepravidelnosti ±32 ms se číslo z extraktoru zvýšilo na 0,381 a součet naopak klesl na 0,413. Tato zkouška odděluje chybu měření od hry nástrojů.

Použitá verze Essentie v2.1_beta5-1389-g36ec3d92 směruje váhu a šířku do téhož výstupního pole. [Zapojení výstupů MusicExtractor](https://github.com/MTG/essentia/blob/36ec3d92/src/essentia/utils/extractor_music/MusicRhythmDescriptors.cpp#L46-L49). V kontrolním sloupci `mass` sčítáme nejsilnější přihrádku histogramu a oba její sousedy podle [výpočtu původní váhy](https://github.com/MTG/essentia/blob/36ec3d92/src/algorithms/rhythm/bpmhistogramdescriptors.cpp#L79-L86).

- [54 pokusů](clicks.tsv) pokrývá 18 temp. Při ±12 ms mělo vyšší hodnotu `peak` než při pravidelných úderech 11 z 18 temp, při ±32 ms to bylo 10 z 18. Časy útoků se odchylují od pravidelné mřížky nezávisle, časová chyba se nesčítá. [Reprodukce pokusu](../../../../tools/fidelity/pulse_control.py) vyžaduje stejnou verzi extraktoru.
- V [původních podkladech](provenance/summary.md) je 4 071 nahrávek. U 53 se dochovaly oddělené hodnoty váhy a šířky. U ostatních 4 018 známe pouze jedno číslo. Kompletní histogram nezůstal ani u jedné. Nelze zpětně určit správnou hodnotu pro celý soubor.
- V [novém výpočtu](../calibration.tsv) proto před odhadem měřítka vynecháváme tuto veličinu u všech interpretů i všech verzí aplikace. V rytmu zůstává četnost nástupů a tempo na kruhu s ekvivalencí poloviny a dvojnásobku. Pět skupin akustických charakteristik si zachovává stejnou váhu. Sedm oblastí poslechového hodnocení se nemění.
- Pořád platí i [původní porovnání](../legacy17/calibration.tsv). [Analýza citlivosti](summary.tsv) odstraňuje postupně jednotlivé veličiny a porovnává přesně stejné dvojice nahrávek. Sloupec `new_above` udává počet stylů RC4 nad 95. percentilem vzdáleností kontrolních interpretů. Změna mezi těmito řádky je důsledkem změny výpočtu. Hudba zůstává stejná.

[Podrobnosti po žánrech](styles.tsv) · [Výpočet citlivosti](../../../../tools/fidelity/rhythm_sensitivity.py)
