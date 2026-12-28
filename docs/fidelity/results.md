# Porovnání verzí 1.20.0 a 1.21.0

Jeden hlas na žánr. Jednotkou jsou body příslušného ukazatele. Výsledky nejsou procentem věrohodnosti ani úspěšností lidského rozpoznání. Rozpětí ukazuje citlivost průměrné změny na výběr žánrů při 5 000 opakovaných výběrech s vracením.

| Ukazatel | Žánrů | 1.20 | 1.21 | Změna | 95% rozpětí změny |
|---|---:|---:|---:|---:|---:|
| Partitura, celý katalog | 150 | 86,26 | 88,85 | +2,59 | +1,98 až +3,28 |
| Původních 38 nejslabších | 38 | 79,13 | 85,92 | +6,79 | +5,18 až +8,53 |
| Dalších 40 skladeb na styl | 150 | 86,27 | 88,92 | +2,65 | +2,03 až +3,34 |
| Dalších 40, původní spodní čtvrtina | 38 | 79,16 | 86,07 | +6,91 | +5,29 až +8,62 |
| Zvuk, výběr podle odlišitelnosti | 43 | 40,68 | 43,80 | +3,12 | +2,30 až +3,95 |
| Kombinace všech čtyř složek | 43 | 71,14 | 73,74 | +2,60 | +1,92 až +3,33 |
| Zvuk, všechny přímé štítky | 108 | 40,66 | 43,97 | +3,31 | +2,79 až +3,83 |

## Všech 150 stylů od nejslabších v původní verzi

První dvě hodnoty vycházejí ze 100 skladeb na styl. Sloupec „Dalších 40“ je změna na jiných zadáních. Zvuk je rozdíl při porovnání dvou celých skladeb v každé verzi s oddělenými interprety. Pomlčka označuje chybějící přímá data nebo nedostatečnou odlišitelnost. Poslední sloupec vybírá podněty pro poslech z nové partitury. Například souběžné půltóny mohou být i záměrný průchod.

[Jak číst výsledky](README.md) · [Podrobná data](results.tsv) · [Poslech naslepo](https://garon.cz/musicgenerator/poslech/121/)

| Žánr | 1.20 | 1.21 | Změna | Dalších 40 | Zvuk | Co zkontrolovat |
|---|---:|---:|---:|---:|---:|---|
| Orchestr | 66,26 | 87,85 | +21,60 | +21,74 | — | rytmická opora, přeplněný doprovod |
| Folk | 70,09 | 86,44 | +16,35 | +16,08 | — | kontrast částí, prostor pro hlavní part |
| Phonk | 73,18 | 91,16 | +17,98 | +17,48 | — | rytmická opora |
| Klasika | 73,46 | 81,28 | +7,81 | +8,83 | — | kontrast částí, záměna se sousedem |
| Punk rock | 73,95 | 83,61 | +9,67 | +9,36 | — | rytmická opora, prostor pro hlavní part |
| Ranchera | 75,01 | 84,09 | +9,08 | +9,06 | — | kontrast částí, souběžné půltóny |
| Mariachi | 75,34 | 84,90 | +9,56 | +10,44 | — | souběžné půltóny, záměna se sousedem |
| Jazz fusion | 76,08 | 90,01 | +13,93 | +13,84 | — | prověřit poslechem |
| Baroko | 76,89 | 79,98 | +3,09 | +3,23 | — | kontrast částí, záměna se sousedem |
| Metal | 77,20 | 81,06 | +3,86 | +4,10 | — | rytmická opora, kontrast částí |
| Indie folk | 77,68 | 89,76 | +12,07 | +12,74 | +1,37 | souběžné půltóny, přeplněný doprovod |
| Trap | 78,75 | 88,16 | +9,42 | +8,90 | — | prostor pro hlavní part |
| Mandopop | 78,77 | 85,01 | +6,23 | +7,49 | — | přeplněný doprovod, neměnné obsazení |
| Latinský trap | 78,79 | 90,36 | +11,57 | +10,94 | — | souběžné půltóny |
| Pop rock | 78,82 | 85,30 | +6,49 | +6,49 | +3,28 | kontrast částí, souběžné půltóny |
| Fado | 79,28 | 80,90 | +1,62 | +1,73 | -0,64 | souběžné půltóny, záměna se sousedem |
| J-pop | 79,75 | 82,60 | +2,85 | +3,59 | +5,15 | záměna se sousedem, kontrast částí |
| Jazz rap | 80,08 | 89,03 | +8,95 | +7,43 | — | záměna se sousedem |
| Turecký pop | 80,15 | 84,47 | +4,31 | +4,80 | — | přeplněný doprovod, souběžné půltóny |
| Chiptune | 80,78 | 86,77 | +5,99 | +6,75 | — | kontrast částí, prostor pro hlavní part |
| New wave | 80,95 | 81,84 | +0,89 | +0,59 | — | přeplněný doprovod, záměna se sousedem |
| Herní hudba | 80,97 | 90,33 | +9,36 | +9,97 | +0,17 | prověřit poslechem |
| Techno | 81,43 | 92,63 | +11,21 | +11,55 | — | prostor pro hlavní part |
| Nu metal | 81,66 | 88,20 | +6,54 | +5,94 | -1,50 | prostor pro hlavní part |
| Folk rock | 81,90 | 82,43 | +0,53 | +0,49 | — | rytmická opora, kontrast částí |
| Funk | 81,93 | 93,71 | +11,78 | +12,58 | +7,26 | souběžné půltóny |
| Pop punk | 81,98 | 84,95 | +2,97 | +3,59 | — | rytmická opora, kontrast částí |
| Rock | 82,00 | 87,28 | +5,28 | +5,14 | — | záměna se sousedem |
| Metalcore | 82,00 | 83,32 | +1,32 | +1,38 | — | rytmická opora, záměna se sousedem |
| K-pop | 82,01 | 83,25 | +1,23 | +1,20 | — | rytmická opora |
| Popová balada | 82,10 | 82,43 | +0,34 | +1,06 | -0,98 | rytmická opora, prostor pro hlavní part |
| Nu disco | 82,38 | 85,86 | +3,48 | +3,37 | — | přeplněný doprovod, souběžné půltóny |
| Psychedelický rock | 82,39 | 85,38 | +2,99 | +3,38 | — | souběžné půltóny, přeplněný doprovod |
| Bollywood | 82,52 | 86,31 | +3,79 | +4,35 | — | přeplněný doprovod |
| Písničkářská tvorba | 82,55 | 82,57 | +0,02 | -0,32 | — | kontrast částí, neměnné obsazení |
| Alternativní rock | 82,58 | 84,21 | +1,63 | +0,90 | — | souběžné půltóny, záměna se sousedem |
| Tango | 82,61 | 94,01 | +11,40 | +11,36 | +1,99 | kontrast částí |
| Klasická kytara | 82,68 | 83,32 | +0,64 | +1,10 | — | souběžné půltóny, kontrast částí |
| Symfonický metal | 82,72 | 83,39 | +0,67 | +0,87 | — | rytmická opora, záměna se sousedem |
| Bachata | 82,77 | 82,49 | -0,28 | +0,23 | — | souběžné půltóny, neměnné obsazení |
| Disco | 82,87 | 84,85 | +1,98 | +1,86 | +6,86 | přeplněný doprovod, souběžné půltóny |
| Progresivní rock | 82,96 | 87,11 | +4,15 | +3,52 | — | přeplněný doprovod, souběžné půltóny |
| Drill | 83,00 | 90,75 | +7,74 | +7,27 | — | prověřit poslechem |
| Keltská hudba | 83,09 | 84,32 | +1,23 | +1,28 | — | kontrast částí, prostor pro hlavní part |
| Arabský pop | 83,37 | 84,99 | +1,63 | +1,90 | — | přeplněný doprovod, souběžné půltóny |
| Psytrance | 83,66 | 90,25 | +6,60 | +7,22 | +3,90 | kontrast částí, prostor pro hlavní part |
| Deep house | 83,91 | 89,20 | +5,29 | +6,37 | — | záměna se sousedem |
| Soul | 83,95 | 86,39 | +2,44 | +2,76 | — | přeplněný doprovod, rytmická opora |
| Alternativní metal | 84,02 | 89,17 | +5,15 | +4,37 | — | kontrast částí |
| Indie pop | 84,17 | 86,86 | +2,69 | +3,46 | -0,11 | souběžné půltóny, prostor pro hlavní part |
| Reggaeton | 84,30 | 85,73 | +1,43 | +1,66 | +4,13 | plocha přes melodii, přeplněný doprovod |
| UK garage | 84,38 | 84,37 | -0,01 | +0,12 | +4,07 | kontrast částí, prostor pro hlavní part |
| Ragtime | 84,38 | 86,17 | +1,79 | +1,51 | — | kontrast částí, prostor pro hlavní part |
| Country | 84,52 | 91,36 | +6,85 | +7,21 | — | přeplněný doprovod, plocha přes melodii |
| Reggae | 84,56 | 92,50 | +7,93 | +7,86 | +3,06 | přeplněný doprovod |
| Bossa nova | 84,59 | 90,27 | +5,69 | +5,82 | — | přeplněný doprovod, plocha přes melodii |
| Sertanejo | 84,79 | 85,98 | +1,19 | +1,22 | — | kontrast částí, souběžné půltóny |
| Flamenco | 84,87 | 88,35 | +3,48 | +2,79 | +0,76 | kontrast částí, souběžné půltóny |
| Kizomba | 85,12 | 86,26 | +1,14 | +1,26 | — | kontrast částí, záměna se sousedem |
| Gangsta rap | 85,19 | 88,18 | +2,99 | +1,87 | — | záměna se sousedem |
| Irský folk | 85,21 | 85,23 | +0,02 | -0,14 | — | souběžné půltóny, kontrast částí |
| Soundtrack | 85,22 | 87,16 | +1,94 | +1,87 | — | přeplněný doprovod |
| Pop rap | 85,42 | 87,47 | +2,04 | +2,60 | — | přeplněný doprovod, souběžné půltóny |
| Drum & bass | 85,55 | 86,30 | +0,75 | +1,12 | — | prostor pro hlavní part, kontrast částí |
| Hyperpop | 85,61 | 88,72 | +3,11 | +4,81 | — | kontrast částí |
| Black metal | 85,80 | 87,91 | +2,11 | +1,54 | +3,11 | souběžné půltóny, záměna se sousedem |
| Afro house | 85,82 | 92,57 | +6,75 | +7,47 | — | přeplněný doprovod |
| Country pop | 85,87 | 91,23 | +5,36 | +5,46 | — | kontrast částí, přeplněný doprovod |
| West Coast rap | 86,08 | 87,32 | +1,24 | +0,57 | +6,90 | záměna se sousedem, kontrast částí |
| Hard rock | 86,24 | 86,84 | +0,60 | +0,55 | — | záměna se sousedem, kontrast částí |
| Grime | 86,28 | 86,36 | +0,08 | +0,21 | — | záměna se sousedem, prostor pro hlavní part |
| Akustický pop | 86,31 | 88,57 | +2,25 | +2,27 | — | neměnné obsazení, souběžné půltóny |
| Hip-hop | 86,34 | 88,01 | +1,68 | +1,18 | — | přeplněný doprovod, prostor pro hlavní part |
| Elektropop | 86,48 | 87,68 | +1,20 | +1,15 | — | přeplněný doprovod |
| Synth-pop | 86,66 | 86,55 | -0,11 | -0,12 | — | přeplněný doprovod |
| Jungle | 86,76 | 89,38 | +2,62 | +3,34 | +0,98 | záměna se sousedem |
| Boom bap | 86,88 | 90,73 | +3,85 | +3,77 | — | prověřit poslechem |
| Bluegrass | 86,92 | 90,43 | +3,52 | +3,76 | — | souběžné půltóny, kontrast částí |
| Trance | 87,17 | 86,32 | -0,85 | -0,79 | — | záměna se sousedem, souběžné půltóny |
| Bebop | 87,28 | 87,19 | -0,09 | +0,37 | — | záměna se sousedem |
| Corridos | 87,57 | 89,89 | +2,32 | +2,60 | — | souběžné půltóny, kontrast částí |
| Neo-soul | 87,61 | 88,42 | +0,81 | +0,26 | +5,55 | přeplněný doprovod |
| Lo-fi beaty | 87,61 | 89,37 | +1,76 | +0,57 | — | záměna se sousedem |
| Progressive house | 87,65 | 87,07 | -0,57 | -0,51 | — | záměna se sousedem |
| Amapiano | 87,83 | 92,29 | +4,46 | +5,13 | — | prověřit poslechem |
| Big beat | 88,07 | 89,47 | +1,40 | +1,63 | -0,02 | prostor pro hlavní part |
| House | 88,11 | 89,33 | +1,22 | +1,79 | — | záměna se sousedem |
| Death metal | 88,19 | 88,67 | +0,48 | +0,23 | +6,68 | souběžné půltóny, záměna se sousedem |
| Rap | 88,19 | 87,15 | -1,04 | -2,12 | — | záměna se sousedem, kontrast částí |
| Polka | 88,55 | 90,88 | +2,34 | +2,69 | — | souběžné půltóny, kontrast částí |
| Dixieland | 88,74 | 89,54 | +0,79 | +0,60 | — | souběžné půltóny |
| Dangdut | 88,78 | 89,00 | +0,22 | +0,46 | — | souběžné půltóny |
| Industrial | 88,81 | 87,74 | -1,07 | -0,39 | — | kontrast částí, záměna se sousedem |
| Trip hop | 89,18 | 90,29 | +1,12 | +1,70 | — | prověřit poslechem |
| Gospel | 89,18 | 90,57 | +1,38 | +1,20 | — | přeplněný doprovod |
| Latin pop | 89,22 | 88,30 | -0,92 | -0,87 | — | přeplněný doprovod |
| Dubstep | 89,22 | 89,82 | +0,60 | -1,04 | — | prověřit poslechem |
| Grunge | 89,30 | 88,99 | -0,31 | -1,02 | — | záměna se sousedem, souběžné půltóny |
| Big band | 89,32 | 89,70 | +0,38 | +0,91 | +5,46 | prověřit poslechem |
| EDM | 89,37 | 89,55 | +0,18 | +0,81 | — | přeplněný doprovod |
| Indie rock | 89,47 | 88,54 | -0,93 | -1,43 | -0,88 | záměna se sousedem, prostor pro hlavní part |
| Jazzová balada | 89,60 | 90,83 | +1,23 | +1,95 | — | přeplněný doprovod |
| Acid jazz | 89,61 | 90,44 | +0,83 | +0,12 | +1,13 | prověřit poslechem |
| Swing | 89,61 | 90,37 | +0,75 | +1,23 | — | prověřit poslechem |
| Tech house | 89,66 | 92,61 | +2,95 | +3,30 | +3,29 | prověřit poslechem |
| R&B | 89,80 | 89,85 | +0,06 | -0,51 | — | přeplněný doprovod |
| Downtempo | 89,81 | 90,30 | +0,49 | +1,17 | — | prověřit poslechem |
| Bedroom pop | 89,94 | 91,99 | +2,06 | +2,37 | — | prověřit poslechem |
| Dancehall | 90,24 | 91,92 | +1,67 | +1,57 | +2,84 | prostor pro hlavní part |
| Synthwave | 90,33 | 89,53 | -0,81 | -0,66 | — | prověřit poslechem |
| Motown | 90,55 | 90,55 | -0,00 | -0,04 | +6,37 | kontrast částí, souběžné půltóny |
| Post-rock | 90,63 | 90,32 | -0,31 | -0,01 | -0,11 | přeplněný doprovod, prostor pro hlavní part |
| Afrobeat | 90,63 | 89,90 | -0,74 | -0,66 | +3,92 | přeplněný doprovod, souběžné půltóny |
| Dance-pop | 90,66 | 90,52 | -0,14 | -0,35 | — | přeplněný doprovod |
| Opera | 90,75 | 89,32 | -1,43 | -1,86 | — | přeplněný doprovod |
| Future bass | 90,76 | 92,22 | +1,45 | +0,17 | — | prověřit poslechem |
| Norteño | 90,77 | 90,88 | +0,11 | +0,00 | — | souběžné půltóny, kontrast částí |
| Banda | 90,78 | 90,58 | -0,20 | +0,02 | — | kontrast částí, souběžné půltóny |
| Jazz | 90,82 | 90,66 | -0,16 | -0,05 | +3,50 | prověřit poslechem |
| Minimalismus | 90,91 | 91,18 | +0,27 | +0,41 | — | kontrast částí |
| Baile funk | 91,11 | 94,16 | +3,04 | +3,58 | — | prověřit poslechem |
| Sólový klavír | 91,21 | 91,04 | -0,17 | -0,14 | — | prostor pro hlavní part, kontrast částí |
| New jack swing | 91,29 | 90,50 | -0,79 | -1,77 | — | souběžné půltóny |
| Blues | 91,39 | 91,38 | -0,02 | -0,05 | — | prostor pro hlavní part |
| Highlife | 91,44 | 91,00 | -0,45 | -0,66 | — | souběžné půltóny |
| Tropical house | 91,46 | 89,59 | -1,87 | -1,26 | — | prověřit poslechem |
| Big room | 91,47 | 91,31 | -0,15 | +0,37 | — | prověřit poslechem |
| Liquid funk | 91,74 | 91,28 | -0,46 | -0,35 | — | prověřit poslechem |
| Latinský rock | 91,79 | 92,24 | +0,45 | +0,60 | +5,37 | prověřit poslechem |
| Electro swing | 91,82 | 91,37 | -0,45 | -0,23 | +7,81 | souběžné půltóny |
| Vaporwave | 91,99 | 90,83 | -1,16 | -0,62 | +1,06 | prostor pro hlavní part |
| Cumbia | 92,31 | 90,94 | -1,37 | -1,14 | — | souběžné půltóny, kontrast částí |
| Hardstyle | 92,52 | 94,73 | +2,22 | +2,90 | +2,33 | prověřit poslechem |
| Pagode | 92,74 | 92,67 | -0,07 | -0,91 | — | souběžné půltóny |
| Salsa | 92,85 | 93,60 | +0,75 | +0,35 | +6,52 | kontrast částí |
| Afrobeats | 93,07 | 91,52 | -1,55 | -1,85 | — | prověřit poslechem |
| Smooth jazz | 93,14 | 93,47 | +0,34 | +1,15 | — | prověřit poslechem |
| Samba | 93,37 | 94,02 | +0,65 | +0,50 | +4,56 | souběžné půltóny |
| Hindustánská klasika | 93,37 | 92,63 | -0,74 | -0,98 | +3,14 | kontrast částí, prostor pro hlavní part |
| New age | 93,49 | 93,11 | -0,38 | -0,11 | -0,70 | prostor pro hlavní part |
| Electro | 93,51 | 94,29 | +0,78 | +1,30 | — | prověřit poslechem |
| Dub | 93,71 | 94,79 | +1,08 | +1,14 | -0,15 | prověřit poslechem |
| City pop | 93,83 | 93,35 | -0,48 | -0,43 | — | kontrast částí |
| Ska | 93,98 | 93,66 | -0,32 | -0,21 | +2,97 | prověřit poslechem |
| Ambient | 94,08 | 93,57 | -0,51 | -0,16 | +3,44 | kontrast částí |
| Pop | 94,23 | 93,59 | -0,63 | -0,78 | +10,27 | přeplněný doprovod |
| Merengue | 94,31 | 94,45 | +0,14 | +0,20 | — | prověřit poslechem |
| Electro house | 94,56 | 94,43 | -0,13 | -0,20 | — | prověřit poslechem |
| Latin jazz | 94,76 | 94,97 | +0,21 | -0,14 | — | prověřit poslechem |
| Soca | 95,01 | 95,42 | +0,42 | +0,54 | — | prověřit poslechem |
