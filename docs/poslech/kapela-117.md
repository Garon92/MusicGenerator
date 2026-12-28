# Kapela ve verzi 1.17

Ve slepém poslechu verze 1.16 dostaly oba úryvky soulu jako první tip jazzový žánr. V obou vedl saxofon. Jeden ze dvou úryvků fusion zněl jako bossa nova a u disca se jednou objevila odpověď synthwave. U sedmi stylů v této skupině bylo k dispozici jen čtrnáct ukázek. Výsledky posloužily k hledání konkrétních problémů, pro odhad úspěšnosti na celém repertoáru by tak malý vzorek nestačil.

## Co poslouchat

| Styl | Úprava a její důvod | Hudební podklad |
|---|---|---|
| Disco | Spodní tón basy zůstane déle, horní oktáva je krátká. Před změnou akordu basa vykročí ke kořeni dalšího akordu. Mezi přírazy kytary jsou slyšet střídavé důrazy otevřené hi-hat. | [Nile Rodgers o souhře s basistou Bernardem Edwardsem, Fresh Air](https://freshairarchive.org/segments/archives-record-producer-and-disco-star-nile-rodgers) |
| Funk | Na první dobu se vracejí kopák a basa. Mezi návraty se vyměňují krátké tlumené úhozy kytary, klavinet a tiché přírazy malého bubnu. Riff nechává víc místa base. | [Bootsy Collins o důrazu na první dobu, Juice](https://juicemagazine.com/home/bootsy-collins/) |
| Soul / Motown | Nad pohyblivou basou pracuje klavír nebo elektrické piano s krátkým průtahem kvarty do tercie. Tamburína a kytara zvýrazňují druhou a čtvrtou dobu. V mezerách varhan či kytary odpovídají žestě. | [Jack Ashford a role tamburíny ve studiu Motown, archiv NAMM](https://www.namm.org/library/blog/jack-ashford-tambourine) |
| Neo-soul | Činel je lehce napřed, ráfek a elektrické piano se různě opožďují za kopákem. Ve druhém taktu se mezera ještě protáhne. V prodlevách rozšířených akordů se pohne jednotlivý vnitřní hlas. | [Questlove o rozdílném posazení hráčů vůči pulzu, Red Bull Music Academy](https://www.redbullmusicacademy.com/lectures/questlove-new-york-2013/) |
| Swing | Kontrabas kráčí ve čtyřech. Sólista čtvrtky nepatrně zdrží, ale vrací se k činelu na odsazených osminách. Ztišil jsem trubku a vyhradil mezery pro přírazy klavíru. | [Friberg a Sundström, měření časování jazzové kapely, KTH](https://www.speech.kth.se/music/performance/Texts/ensemble_swing.htm) |
| Jazzová balada | Delší basové tóny a plynulý tah metliček střídají lehčí přízvuky. Klavír méně skáče v hlasitosti a v mezerách sóla dostává prostor pro odpověď. | [Technika souvislého tahu metliček a krátkého úderu, Modern Drummer](https://www.moderndrummer.com/2013/06/jazz-drummers-workshop-focus-on-brushes/) |
| Jazz fusion | Kopák, basa a činel dělí šestnáctiny do skupin 3 + 3 + 2 a 3 + 2 + 3. Ve vybraných půltaktech druhá kytara nebo klavinet přebere skutečně zahrané tóny basy ve vyšší oktávě. Zbytek fráze patří sólu. | [Elektrické obsazení kapely Chicka Corey](https://chickcorea.com/bio/1986-1999/) |

Odkazy vysvětlují přístup hráčů a volbu nástrojů. Vzorce, jejich délky, časové posuny a odpovědi v tabulce jsou návrhy pro tento generátor. Žádné cizí nahrávky, melodie ani přepisy do něj nepřibyly.

## Jak probíhala kontrola

Pro všech sedm žánrů byla stejná série poslechů s automatickým nastavením. Číslo označuje parametr `--seed` programu `mgen`, časy jsou od začátku exportu. Žádné z čísel neřídí v kódu zvláštní výjimku.

| Výchozí číslo | Úsek | Pozorování |
|---|---|---|
| 251603 | 19–33 s | Porovnání 1.16 a první úpravy. V soulu se místo dlouhého saxofonu ozvaly varhany a v kratších mezerách žestě. Ve fusion se nad basou prosadila elektrická kytara. |
| 719339 | 47–61 s | Při druhém poslechu v discu a fusion příliš vyčníval začátek tónů prstové baskytary. Ubral jsem ho na lehkých dobách. U swingu jsem ještě zvýraznil činel, v baladě ztišil saxofon. |
| 432878 | 68–82 s | Po úpravě je ve swingu slyšet střídání dominantního klavíru a druhého nástroje, v baladě jednotlivé tahy metliček. V soulu se i před refrénem prosadí pohyb basy. |
| 953281 | 29–43 s | Kontrola s jiným obsazením. U disca je i v přechodu slyšet rozdíl mezi délkami tónů basy. V neo-soulu je patrný prostor mezi kopákem a ráfkem. U vyšších tónů kytary ve fusion je pořád znát omezená nabídka artikulací. |

Samostatný test `testBand()` ověřuje rytmickou souhru, délku oktáv, tiché údery, průtahy, časování sóla a doprovodu, obměny basy, rozsahy a respektování zvoleného metra. Všechny kontroly kapely prošly. Pro automatický test jsou použita jiná čísla než pro poslech.

## Po druhém slepém kole

U obou ukázek disca byl první tip funk a druhý disco. U soulu zazněl folk rock a jazzový hip hop. V discu proto hraje měkčí basa v pravidelnějších oktávách a nad čtyřdobým kopákem vystoupají smyčce k delšímu tónu. V soulu dostaly přednost varhany, klavírní průtahy a odpovědi žesťů. Krátké kytarové přírazy v obou stylech ustoupily.

Kontrolní poslech po této opravě zahrnoval další náhodná čísla. Pro soul to byla 2990610221, 3069622527 a 2997125713, pro disco 3035723456, 1074628798 a 171477550. V obou řadách jsem poslouchal po 14 sekundách od 15., 30. a 45. sekundy, tentokrát při exportu 16 kHz a poslechu v mono. V discu méně vyčnívá lupnutí basy, v soulu se žestě občas stále schovají za malý buben. Doplněné testy kontrolují i společný nástup smyčců s tanečním pulzem a odpovědi dechů v taktech s tamburínou.

## Meze srovnání

Kontrolní poslech po úpravách byl se znalostí stylu. Odehrával se během souběžných úprav společného zvuku nástrojů a mixu. Jednotlivé změny proto nelze připsat jen aranžmá. První série poslechových kopií vznikla ze stereofonních exportů při 32 kHz převodem do mono při 16 kHz. Prostor a nejvyšší pásmo činelů tím nelze spolehlivě ověřit. Soul i neo-soul jsou instrumentální a chybí jim text i frázování skutečného zpěváka. Společné čtyřdobé odpovědi se při volbě jiného metra, omezení nástrojových rodin nebo ručním přiřazení hráčů neuplatní.
