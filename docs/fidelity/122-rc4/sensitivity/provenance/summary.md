# Kontrola původu pole `pulse`

**Původní histogram BPM se pro žádnou ze 4 071 nahrávek nepodařilo najít.** U 53 nahrávek (1,30 %) jsou uložené polohy dob a samostatné hodnoty váhy a šířky prvního vrcholu. U všech 53 odpovídá `pulse` položce `bpm_histogram_first_peak_weight.mean` po zaokrouhlení na sedm desetinných míst. Ani jednou neodpovídá položce `bpm_histogram_first_peak_spread.mean`. To ověřuje převod uloženého pole do tabulky. Původní výpočet samotné váhy z histogramu tím ověřit nelze.

## Jaké podklady jsou k dispozici

Kontrola vyšla z 4 071 různých `recording_mbid` v `.local/122/ref/acoustic.tsv`. Každé ID mělo záznam právě v jednom ze tří primárních adresářů. Sloupce trénink a kontrola odpovídají současnému rozdělení v této tabulce.

| Primární adresář pod `.local` | Trénink | Kontrola | Celkem | Podoba údaje o prvním vrcholu |
|---|---:|---:|---:|---|
| `fidelity/data` | 48 | 5 | 53 | Oddělené slovníky váhy a šířky, navíc polohy dob |
| `121/ref/data` | 2 167 | 80 | 2 247 | Jen číselné `pulse` |
| `122/ref/data` | 344 | 1 427 | 1 771 | Jen číselné `pulse` |
| Celkem | 2 559 | 1 512 | 4 071 | Z toho 4 018 pouze se skalárem |

U každého z 53 původních záznamů mají obě pole devět souhrnných statistik. Minimum, medián, průměr i maximum mají v rámci každého pole stejnou hodnotu a položka `var` je nulová. Tyto slovníky tedy neobsahují jednotlivé přihrádky histogramu. Časy v `rhythm.beats_position` tvoří vždy rostoucí řadu 255 až 1 241 položek s délkou rovnou `beats_count`. Bylo by možné prozkoumat alternativní výpočet z časů dob, nikoli převzít původní histogram. Medián váhy v této podmnožině je 0,57353 a medián šířky vrcholu 0,30105.

U všech 4 018 zkrácených záznamů se uložené číslo `pulse` přesně shoduje s tabulkou. Ze samotného čísla nelze zjistit, jakou podobu mělo pole před převodem. Původní typ nelze odvodit ani z dalších kopií tabulky. Soubory `122/ref/acoustic.frozen` a `122/ref/regenerated/acoustic.tsv` obsahují pro všechna příslušná ID totožné skaláry. V `121/ref/acoustic.tsv` a v jeho kopii `baseline-check` je po 2 215 shodných ID se stejnou hodnotou. Soubor `fidelity/probe.tsv` s aktuální sadou nesdílí žádnou nahrávku.

## Kde lze doložit verzi

- V 53 rozšířených záznamech přímo u polí uvádí `metadata.version.essentia` třikrát `2.1-beta1` a padesátkrát `2.1-beta2`. Všech pět kontrolních záznamů s takovým dokladem je z druhé skupiny.
- Pro dalších 198 trénovacích řádků z `121/ref/data` existuje souběžný záznam ve složce `121/ref/partial`. Shodují se identifikátor nahrávky odvozený z názvu souboru, délka, BPM, četnost nástupů, dynamická složitost i četnost změn akordů po zaokrouhlení používaném v tabulce. Vedlejší záznam uvádí 37krát `2.1-beta1` a 161krát `2.1-beta2`. Z rytmu v něm zůstaly pouze BPM a počty nástupů za sekundu. Nelze doložit konkrétní zpracování chybějícího pole.
- U ostatních 3 820 řádků nemáme údaj o verzi. Verze nástroje se neodvozuje z čísla složky, žánrové databáze ani rozdělení hodnot. Přehled přebírá jen dostupná [metadata verzí](version-evidence.tsv).

## Rozdíly podle původu

U dvou větších sad jsou celkové mediány blízké (0,52890 a 0,52703). Po omezení na stejné žánry v tomtéž oddílu s minimálně třemi záznamy v každé sadě byl v tréninku medián rozdílů žánrových mediánů 0,01963 ve směru `122/ref` minus `121/ref`. Větší hodnota vyšla ve 32 z 57 žánrů. V kontrolním oddílu vyšel rozdíl 0,04585 se stejným směrem u 7 z 10 žánrů.

Malá sada s původními poli pokrývá jen 16 ze 112 zde zastoupených žánrů. V tréninku má proti `121/ref` vyšší medián ve všech sedmi takto srovnatelných žánrech, medián rozdílů činí 0,06308. V kontrolním oddílu nezůstal pro tuto dvojici při stejném minimu žádný srovnatelný žánr. Původ štítků také souvisí se složením vzorku. Například všech 11 záznamů se štítkem MusicBrainz patří k jedinému žánru.

[Skupinové statistiky](pulse-groups.tsv) používají kvartily s lineární interpolací včetně krajních hodnot. [Srovnání v rámci žánrů](style-contrasts.tsv) váží každý dostupný žánr stejně. V jednotlivých sadách jde vždy o jiné nahrávky. Rozdíly mohou vycházet z výběru interpretů a repertoáru. Neprokazují chybu či shodu konkrétních verzí extraktoru. Tato kontrola nepřepočítávala známky, nečetla zvuk a neměnila zdrojové podklady.
