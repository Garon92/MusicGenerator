# Rytmika deseti stylů ve verzi 1.17

Ve slepém hodnocení verze 1.16 dostala bossa A017 jako první tip folk. Posluchač slyšel hlavně rolničky. Ve stopě perkusí byl triangl s dlouhým dozvukem. U samby A007 přitahoval pozornost pravidelný zvonec vedle flétny, v cumbii A011 se v mezerách opakoval stejný tah škrabky. U obou ukázek afrobeatu padl jako první tip funk. Na styl připadly jen dvě ukázky, proto tyto postřehy slouží jako vodítko k úpravám.

## Souhra a zdroje

Odkazy popisují techniku hráčů, časování a obsazení. Konkrétní rytmické varianty, hlasitosti a posuny v milisekundách jsou autorská rozhodnutí pro tento generátor. Melodie vznikají z harmonie a nastavení skladby. Žádné cizí skladby ani zvukové ukázky se nepřebírají.

| Styl | Co se změnilo | Hudební vodítko |
|---|---|---|
| Samba | Poslední šestnáctina lehce předbíhá puls. Otevřený hluboký buben dosedne později, uprostřed doby jsou tiché údery. Agogô hraje slaběji pod sólistou. | [Rozhovory s hráči o časování samby, Popular Music](https://www.cambridge.org/core/journals/popular-music/article/shaping-rhythm-timing-and-sound-in-five-groovebased-genres/BBC410F9849DB982AEBFACEA14D38F32) |
| Bossa nova | Palec drží svůj puls. Tři prsty hrají synkopované horní hlasy s různě dlouhým dozvukem, včetně tercií a septim. Místo trianglu zůstaly dva směry pohybu chřestidla. | [Analýza kytarového doprovodu, ABRAPEM](https://abrapem.org/wp-content/uploads/2024/09/209.-Padroes-de-acompanhamento-ao-violao-de-Joao-Gilberto-em-quatro-faixas-de-LPs-1958-e-1960.pdf#page=5) |
| Cumbia | Vyšší buben udržuje protidoby, druhý odpovídá volněji. Dlouhý tah güira střídá místo, krátké tahy jsou tišší. V pauze melodie se může ozvat akordeon. | [Kolumbijská studie o rolích bubnů, UNAD](https://repository.unad.edu.co/bitstream/handle/10596/60167/naosorioo.pdf?isAllowed=y&sequence=1#page=43) |
| Polka | V každé dvojici dob je druhý bas kratší a lehčí. Přiznávky se před obratem zkrátí, dechy odpovídají přes odmlku. | [Studie o basu a přiznávkách v polce, IBEW](https://www.ibew.org.uk/dvarch/DV02511.pdf#page=51) |
| Reggae | Kopák a ráfek se potkají na třetí době. Kytara zřetelněji odsekává protidoby a varhany hrají krátké odpovědi po stranách každého přírazu. | [Slovník hráčských technik, Art of Reggae](https://artofreggae.com/wp-content/uploads/2021/12/Vocabulary-and-Definitions.pdf) |
| Dub | Na konci fráze je prostor pro jediný tom s ozvěnou. V průběhu osmi taktů se mění množství ozvěny kytary, varhan a ráfku. | [Rozhovor se zvukařem Scientist o ozvěnách](https://www.reggae-vibes.com/articles/2019/10/interview-with-scientist-part-3/) |
| Salsa | Klavír zdůrazní vybrané body dvoutaktové clave 2–3. Basa předjímá další harmonii. Zvonec ustoupil, otevřené údery na konga mají různou délku. | [Výzkum klavírní hry v latinskoamerickém jazzu, University of Pittsburgh](https://d-scholarship.pitt.edu/36743/7/William%20D.%20Scott-FINAL%20COPY%20%2823%20May%202019%29-Final%20Dissertation%20Defense%20Copy-Hybridity%20and%20Identity%20in%20the%20Pan-American%20Jazz%20Piano%20Tradition%20v.1.pdf#page=164) |
| Reggaeton | Druhý úder virblu v každé dvojici je tišší, kratší a mírně později. Tlesknutí zdůrazní začátek fráze, v prázdné mezihře může odpovědět krátká melodická figura. | [Rozbor produkce a rytmu dembow, Universidad Complutense de Madrid](https://produccioncientifica.ucm.es/documentos/61dfc2aa1614d23558cce635?lang=en) |
| Afrobeat | Jednotónová kytara a druhý doprovod si rozdělují šestnáctiny. Údery virblu se přesouvají mezi takty, po nízké žesťové výzvě následuje dvojhlas. | [Výzkum rytmických vrstev afrobeatu, University of Pittsburgh](https://d-scholarship.pitt.edu/downloads/52c3698b-a4c5-4a49-837f-fecfce990bd5?locale=en#page=114) |
| Tango | Klavír má krátký dřívější úhoz, akordeon podrží některé synkopy přes puls. Basa před návratem fráze sklouzne do první doby. | [Faces of Tango, Emory University](https://music.emory.edu/home/documents/Faces%20of%20Tango.pdf#page=4) |

## Kontrolní poslech

Ve všech třech sériích hrál každý styl samostatně na automatiku. Časy jsou od začátku exportu programu `mgen`, čísla odpovídají volbě `--seed`. Kontrolní poslech probíhal se znalostí stylu, souběžně s úpravami společného zvuku a mixu. Výsledek proto nelze připsat pouze aranžmá.

| Zrno | Úseky | Co bylo slyšet |
|---|---|---|
| 76937 | Samba až polka 26–38 s, reggae až salsa 28–40 s, zbývající styly 23–35 s v pořadí tabulky | Při porovnání 1.16 a první úpravy už přes kytaru v bosse nezvonil triangl. V reggae a dubu zmizel nápadný přechod bicích a v tangu se rozlišily délky doprovodů. V salse zanikaly některé odpovědi perkusí. |
| 925461 | První čtyři styly 51–66 s, další tři 54–69 s, poslední tři 50–65 s | V sambě se držela flétna nad pružnějším rytmem. V cumbii bylo ještě slyšet škrabku víc než chřestidlo. V reggaetonu zůstala část před refrénem velmi prázdná. Po poslechu jsem doladil poměr perkusí v salse a cumbii a přidal odpověď v mezihře reggaetonu. |
| 2118147 | Všechny styly 17–32 s | V salse je zřetelnější dialog klavíru a perkusí, cumbii nese akordeon. V reggae vystupují krátké akordy, v dubu jsou mezi nimi mnohem větší mezery. V afrobeatu stále vystupuje ostrý začátek basových tónů a úryvek se může plést s funkem. |

Test `testRoots()` prošel samostatně nad bankou aplikace. Ověřuje mimo jiné obě strany clave, dostupnost perkusí, časování samby, počet hlasů nad palcem, rytmické obměny melodie, souhru kytar, rozsahy a uživatelem nastavená metra. V kódu nejsou výjimky pro poslechová zrna.

## Korekce po druhém slepém kole

U cumbie padly první tipy tango a reggae. V úryvcích B058 a B076 bylo v mezerách slyšet hlavně kytarové protidoby. Akord teď častěji připadne na druhou dobu každého dvoudobého celku a po něm přijde kratší odpověď. Dlouhý tah güira střídá cabasa, po obou následují dva krátké tahy. U afrobeatu padl jeden správný tip a jednou jazzový funk. Ponechal jsem basu s hlazenými strunami, posílil konga a přidal častější dvoutaktové odpovědi žesťů.

V dalších posleších obou stylů se zrny 52745993 a 24430704 v úseku 24–40 s už v cumbii nezmizel pohyb perkusí a v afrobeatu se lépe oddělily kytary od basy. Kvůli malému počtu různých obsazení jsem ještě rozšířil výběr kytar, varhan a dechů. Tříhodinová simulace afrobeatu pak našla 23 obsazení. Ve stejném úseku se zrnem 66562616 zůstala dobře slyšitelná odpověď žesťů, doprovod se ale pořád dost pravidelně opakuje. Kontrola proběhla se znalostí žánru.

## Omezení

Poslechové kopie vznikly ze stereofonních exportů při 48 kHz převodem do mono při 16 kHz. Prostor a nejvyšší pásmo činelů tak nelze spolehlivě posoudit. Akordeon zastupuje bandoneon, tom a kopák zastupují surda, konga přebírají úlohy kolumbijských bubnů. Dlouhé güiro má v použité bance jedinou nahranou variantu. Delší tóny dechů místy pořád znějí příliš rovně. Dodatečná souhra ve čtyřdobém taktu se při ručním přiřazení hráčů, omezení nástrojových rodin nebo jiném metru neuplatní.
