# Music Generator 1.22.0-rc.3

**Nezveřejněné sestavení 31.** [Při slepém srovnání sedmi stylů](https://garon.cz/musicgenerator/poslech/srovnani-122/) lze přepnout mezi 1.21, rc.1 a rc.3. U každého žánru je stejné výchozí číslo, v čase 0:08 nastupuje refrén nebo drop. Pořadí verzí je skryté, názvy stylů jsou předem známé. Jde o porovnání zvuku. Rozpoznatelnost žánru tím nelze ověřit.

[150 žánrů](calibration.tsv) · [Sedm oblastí](areas.tsv) · [Stav měření](status.json) · [Kritéria poslechu](listening.tsv) · [Hra a vývoj motivů](performance.tsv) · [Metrum](rhythm.tsv) · [Směsi](blends/README.md)

## Co se podařilo zopakovat

Po úpravách [rc.2](../122-rc2/README.md) jsme změnili hru dvou kytar, úhoz nehtem a palcem, rytmické odpovědi a tlumení v [instrumentálním flamencu](flamenco.md). Chiptune střídá odpovědi trojúhelníkové basy s pauzami. U herní hudby se změnilo rozložení tématu, odpovědí a basových nástrojů mezi částmi skladby.

Na [dalších 100 skladbách pro každý styl](replication/scores.tsv) vyšel průměr bodů partitury 88,87 pro 1.21, 89,93 pro rc.1 a 90,06 pro rc.3. Automatická čísla neobsahují hlasy. Následující tabulka uvádí průměr relativní vzdálenosti zvuku dvanácti dalších skladeb od kontrolních interpretů. Menší je blíž. V posledním sloupci je počet dvojic, kde se výsledek zlepšil proti rc.1. Každý řádek využívá stejných 12 zadání ve všech sestaveních. Stejné sady už posloužily k hodnocení rc.2, proto u tří dále upravovaných stylů přikládáme ještě jiná zadání.

| Styl | 1.21 | RC1 | RC2 | RC3 | Blíž oproti RC1 |
|---|---:|---:|---:|---:|---:|
| Drum & bass | 1,53 | 1,60 | 1,40 | 1,40 | 6/6 |
| UK garage | 1,33 | 1,40 | 1,28 | 1,28 | 5/6 |
| Punk rock | 1,65 | 1,63 | 1,43 | 1,43 | 6/6 |
| Ragtime | 2,50 | 2,47 | 2,36 | 2,36 | 6/6 |
| Chiptune | 2,28 | 2,31 | 2,26 | 2,26 | 3/6 |
| Herní hudba | 1,34 | 1,35 | 1,35 | 1,17 | 4/6 |
| Flamenco | 1,27 | 1,30 | 2,26 | 1,62 | 1/6 |

[RC2](../122-rc2/replication/audio.tsv) · [RC3 po oblastech](replication/audio.tsv) · [Jednotlivé dvojice](replication/pairs.tsv) · [Výchozí soubory](replication/inputs.json)

Na [nové sadě dvanácti skladeb](follow/audio.tsv) se herní hudba přiblížila z 1,389 na 1,200 a flamenco z 2,248 na 1,606, v obou případech u všech šesti dvojic oproti rc.2. Chiptune vyšlo 2,186 proti 2,185, lépe jen u tří dvojic. Srovnáváme [stejná zadání](follow/pairs.tsv) s jinými skladbami, ale stejnými kontrolními interprety. **Flamenco v hlavním opakování pořád vychází hůře než v 1.21.** Zvlášť vzdálené jsou tónové charakteristiky. Ragtime má průzkumnou kalibraci a výrazně vzdálené spektrum. Ani u něj nelze z šesti příznivějších porovnání vyvodit věrohodnost.

## Souhra a náročnost

- [Oprava držení tónů a polohy kytary](blends/register.md) měla v izolované zkoušce příznivý účinek. V [celém sestavení](blends/README.md) se současně promítly nové akordy flamenca. Vedlo to k nové kontrole v následující verzi. Výsledky [po partnerech](blends/styles.tsv) se týkají směsí se stejnou váhou obou stylů.
- [Přepínání při čekající změně žánru](transitions/method.md) vynechá přípravu nástrojů odcházející skladby. V izolované zkoušce načetly čtyři z deseti přechodů méně dat. [Sedm předělaných stylů](cost/method.md) vykázalo o 5,85 % nižší průměrný čas zvukového vlákna oproti rc.1. U drum & bass naopak stoupl o 1,48 %.
- Na [všech 150 stylech](cost/catalog/summary.json) proti vydané verzi 1.21 vyšel čas procesoru 21,398 → 21,015 ms na sekundu hudby, pokles o 1,79 %. Při převzorkování celých žánrů vyšlo prostředních 95 % změn mezi −2,50 a −1,10 %. Průměrná příprava byla delší o 0,08 %. [300 dvojic](cost/catalog/pairs.tsv) měřil jediný pracovník na Macu, každou po osmi sekundách zahřátí dalších 24 sekund. Výdrž baterie telefonu z toho neznáme.
- Na 56 stylech s refrénem mělo 5 595 z 5 600 dalších skladeb vyšší aktivitu ve vrcholu než v předchozí sloce. U [přechodů v pilotu](trajectory.tsv) vyšla hlasitost po nástupu výš u 55 z 56 ukázek těchto žánrů. Srovnána jsou šestisekundová okna s vynechanou čtvrtsekundou u nástupu. Pilotní zkouška obsahuje jen jedno zadání na styl. Předchozí úsek může být příprava refrénu.
- Prošlo 14 skupin nativních testů, 56 jednotkových testů a 54 testů v emulátoru Androidu. Lint vrátil 11 upozornění a žádnou chybu. Podepsaný APK byl nainstalovaný přes rc.2 a spuštěný. SHA-256 je `a194f384c8c0073e23bccbbf124b0a89f8b750ba83f3a39f09dc6ed93d8f8507`. Lokální pilot měl 300 ukázek s maximálním rozdílem hlasitosti 0,032 LU v páru. Při další kontrole metodiky jsme odhalili ztrátu tipů v neúplných exportech a nedostatečnou vazbu na verzi při vzniku klipů. Pilot nepoužíváme jako podklad pro schválení.
