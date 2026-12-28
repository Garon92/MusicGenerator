# Poslech Music Generatoru 1.19.0

[Přehrávač naslepo](https://garon.cz/musicgenerator/naslepo.html) · [Odhady žánru](odhady-119.tsv) · [60 porovnání](dvojice-119.tsv) · [24 dalších zadání](kontrola-119.tsv) · [Šest rytmických ukázek](rytmus-119.tsv)

V přehrávači můžeš přepínat mezi dvěma verzemi stejného úseku. Nejdřív si zkus pojmenovat žánr a pak stiskni **Odhalit**. Přes **Vybrat žánr nebo mix** si můžeš pustit i tři poměry sólového klavíru s popem. U všech tří je stejný výchozí motiv a takt. Mění se tempo, práce levé ruky i to, jestli se přidá kapela.

## Kterou verzi by sis pustil znovu?

| Slepý poslech AI | Lepší 1.19.0 | Lepší 1.18.0 | Bez jasné preference |
| --- | ---: | ---: | ---: |
| 50 samostatných žánrů | 15 | 5 | 30 |
| 10 mixů | 5 | 1 | 4 |
| Veřejná sada celkem | 20 | 6 | 34 |
| Dalších 24 zadání | 9 | 4 | 11 |
| Šest kontrol rytmu | 3 | 1 | 2 |

U většiny veřejných dvojic chyběl jasný vítěz. U metalu a punku vynikla souhra kytary s bicími, u obou poměrů techna s industrialem se líp sledovaly rytmické obměny. Starší verze vedla v discu, blues, dubstepu, future bassu, klasice a u mixu s 20 % klavíru a 80 % popu. U dalšího samostatného techna vyšla lépe i původní verze.

Každou dvojici posoudila jednou AI. Pořadí verzí bylo zaslepené a ve veřejné sadě vyvážené. Poslech probíhal ve třech skupinách po dvaceti dvojicích, každá dostala vlastní kontext bez popisků a čísel verzí. Po úpravě hlasitosti tanga a poslední změně cumbie jsme jejich ukázky nahradili na stejných místech a nechali znovu posoudit naslepo. Sloupce A a B v tabulkách odkazují na pořadí při tomto testu. Přehrávač na webu losuje pořadí znovu.

Dalších 24 zadání vzniklo s novými výchozími čísly po druhé úpravě. Kvůli opakované záměně cumbie jsme pak porovnali i tři další cumbie, reggae, salsu a sambu. Všechny výsledky jsou uvedené zvlášť. Veřejná sada i cumbie v dalších sadách posloužily při ladění. Z počtů nelze odvodit, jak často by si stejnou verzi zvolili lidé.

Každá verze hraje 16 sekund od stejného taktu, s automatickým tempem a stejnou bankou. Na webu je stereo 48 kHz, pro poslech AI jsme použili mono 16 kHz. Po převodu webových ukázek do AAC byl rozdíl hlasitostí v každé dvojici pod 0,03 LU. Ukázky nevystihují průběh celé skladby ani všechny rozdíly v prostoru.

## Dá se žánr poznat podle zvuku?

Tři další instance AI slyšely po dvaceti náhodně seřazených úryvcích jen z nové verze. Dostaly jediný záznam každé skladby bez seznamu možných stylů. [U všech 60 ukázek uvádíme původní odhad a jeho zdůvodnění](odhady-119.tsv).

- Samostatné techno, drum & bass, UK garage, tango i punk byly ve slepém odhadu pojmenované přímo. Industrial skončil na pomezí big beatu a industriálního breakbeatu.
- U klavíru s popem byly v obou vyšších podílech klavíru slyšet hlavně znaky klavírní balady. Mix s 80 % popu dostal označení smooth jazz. Samotný pop si poslech spletl s chillhopem. U dalších zadání se přitom objevil i odhad klavírní popové balady.
- Salsa vyšla jako bossa nova, soul i fusion jako blues rock. U cumbie zazněl správný, ale nejistý tip. V porovnání dvojic se všech pět cumbií zaměnilo s reggae, přestože ve čtyřech případech vyhrála novější verze. Po prvním pokusu se příliš opakovala rychlá ozdoba akordeonu. Po úpravě se mění její zakončení, delší tóny mají víc místa a kytara hraje rozložené akordy.

Hodnocení vyjadřuje preference modelu při krátkém poslechu. U příbuzných stylů ani smíšených skladeb neurčujeme procenta úspěšnosti podle shody názvů.

## Co se změnilo po prvním kole

První pracovní verze ve slepém poslechu prohrála. V 23 případech vyšla líp 1.18.0, ve 13 pracovní verze a ve 24 chyběl jasný vítěz. Pro další kolo zůstala stejná výchozí čísla i takty. Změnilo se pořadí A a B a každou skupinu dostala nová instance AI. Obě kola se týkají téže sady, takže výsledky nesčítáme.

- V industrialu se pod hutnou basou ztrácel riff. Kytara teď odpovídá na kovové údery v jiné poloze. V UK garage má basová fráze víc pohybu, v technu jde lépe sledovat tónovou sekvenci nad kopákem.
- U punku a metalu při úderech virblu ubývá zdvojených kytar. V country doznívají struny déle, bluesová sóla hrají výšky měkčeji.
- V popu předchozí akord dozní i přes vynechaný úhoz. V hip hopu a trapu se část motivu vrací v mezihře. Po prvním poslechu šly příliš ostré odpovědi níž.
- V tangu nese důrazy basová linka s druhým doprovodem. V cumbii se mezi údery bubnů střídají rozložené akordy kytary s odpověďmi akordeonu.
- U akustických nástrojů přibyly krátké odrazy od stěn. U živých bicích se střídají nahrávky úderů tak, aby typická doba v taktu nedostávala pořád stejný vzorek. Zvuková banka zůstává stejná.

## Co kontrolují testy

Ve verzích 1.18.0 a 1.19.0 jsme se stejnými vstupy prošli 500 samostatných skladeb, 500 dvojic a 500 trojic žánrů. Po spojení partů teď skladatel znovu kontroluje doprovod vůči hlavní melodii. Měřili jsme překryv tónů v rámci taktu delší než 0,35 doby, s odstupem 1 nebo 13 půltónů a silou úhozu doprovodu nad 0,4. Každá dvojice tónů se počítá zvlášť. Záměrné napětí je v některých stylech žádoucí, takže samotný počet neříká, kolik skladeb zní lépe.

| Počet žánrů | Počet taktů | Překryvy v 1.18.0 | Překryvy v 1.19.0 |
| --- | ---: | ---: | ---: |
| Jeden | 52 602 | 2 108 | 72 |
| Dva | 54 120 | 2 166 | 120 |
| Tři | 55 868 | 2 830 | 164 |
| Celkem | 162 590 | 7 104 | 356 |

V dalších 3 700 mixech dvou až pěti stylů a 2 000 mixech s klavírem získal každý žánr aspoň jeden vlastní part. V 610 548 taktech se nenašel žádný celý prázdný takt ani tón mimo rozsah přiřazeného nástroje. Přítomnost partu ještě nezaručuje, že se žánr v mixu prosadí.

U dvanácti dalších skladeb jsme porovnali deset sekund před nástupem refrénu nebo dropu a deset sekund po něm. Rozdíl byl od +0,8 do +3,2 LU. U popu vyšel +1,4 LU, u klavíru s popem +1,1 LU a u drum & bassu +2,9 LU. Na výsledný dojem má vliv i změna frázování, rytmu a obsazení.

[Postup zopakování veřejné sady](../../README.md#jak-zopakovat-porovnání-1180-a-1190) · [Předchozí poslech 1.18.0](poslech-118.md)
