# Jak znějí žánry v Music Generatoru 1.18.0

[Přehrávač A/B](https://garon.cz/musicgenerator/naslepo.html?archiv=118) · [Všech 60 porovnání](dvojice-118.tsv) · [150 tipů z vývoje](odhady-118.tsv) · [Další kontroly](kontrola-118.tsv)

Přehrávač nabízí všech 50 samostatných žánrů a deset mixů. Pokud si chceš nejdřív udělat vlastní názor, pusť si A i B před čtením výsledků. Tlačítko **Odhalit** ukáže žánr, verzi a tempo. V nabídce **Vybrat žánr nebo mix** najdeš také tři různé poměry sólového klavíru a popu a dva poměry techna a industrialu.

## Která verze zněla přesvědčivěji

| Slepý poslech AI | Lepší 1.18.0 | Lepší 1.17.1 | Bez jasné preference |
| --- | ---: | ---: | ---: |
| Samostatné žánry | 22 | 18 | 10 |
| Mixy | 6 | 2 | 2 |
| Celkem | 28 | 20 | 12 |

Každý řádek v [záznamu](dvojice-118.tsv) popisuje jediný úryvek. Náskok se nedá zobecnit na celý žánr. Při dalších úpravách jsme navíc znali předchozí výsledky těchto 60 dvojic. Proto jsou níže uvedené i kontroly na nově vylosovaných skladbách.

V popu a drum & bass vyšla nová verze lépe a tip odpovídal zadání. V metalu, country a swingu byla přesvědčivější stará verze. Úryvky techna a UK garage se líbily víc v nové verzi, ale dostaly tipy progresivní trance a acid house nebo electro. Příbuzné styly se pořád můžou zaměnit. U klavíru s popem vedla při 80 % klavíru starší verze, při 20 % nová. Poměr 50/50 vyšel nerozhodně.

## Co se při poslechu opakovalo

- V dlouhé mezihře trapu H038 zůstaly klávesy, harfa a smyčce bez basy a bicích. První tip byl filmová hudba. V nové verzi zůstává řidší rytmus s tlesknutím, krátkým vířením hi-hat a odpověďmi hluboké basy. Oba další tipy už byly trap.
- V popu H018 a I005 vyvolala sloka dojem chillhopu nebo lo-fi hip hopu. Změnil se výběr basy a doprovodné kytary, harmonie i přízvuky. Ve sloce basa nechává delší tóny, ve vrcholu se přidává ke kopáku. Třetí ukázka J027 zněla jako popová balada.
- U tanga se po první záměně s valčíkem podařilo zvýraznit rytmus. Druhá i třetí ukázka dostaly za zvuk jen dva body z pěti. Akordeon opakoval příliš silné akordy. Po třetím kole se mění délka, nasazení a průběh síly společně pro tóny hrané na jeden pohyb měchu.
- V metalu a punku zanikaly rychlé úhozy ve zkreslení. Kytarový aparát teď sleduje sílu struny ještě před zkreslením. Při tlumení dřív klesne hlasitost a mezi úhozy vznikne mezera. Po třetím kole se také změnil poměr doprovodné kytary a soupravy.
- Ve všech třech sadách připomínalo UK garage jiný klubový styl. U drum & bass se dvakrát objevil tip dubstep. V poslední úpravě zůstal rychlý break slyšitelný i v tišších místech, UK garage dostalo přírazy ráfku a krátké odpovědi na synkopy. V mixu s filmovou hudbou ustupují údery tympánů a krátké smyčce, když už bicí hrají hustý rytmus.
- Některé nástupy dechů a smyčců končily příliš brzy. Přehrávač nyní započítává předstih pomalejšího nástupu do délky přehrávání. Tam, kde chybí druhý záznam stejného tónu, může při opakování vybrat sousední nahrávku do vzdálenosti dvou půltónů a přeladit ji na požadovaný tón. Počet bank v telefonu zůstal stejný.

## Jak vznikly odhady

Poslech provedly oddělené instance AI se zvukovým vstupem. Dostaly anonymní zvuk bez seznamu žánrů, bez metadat o skladbě a bez nápovědy, kde byly problémy v předchozích kolech. Tipy a hodnocení se zapsaly před přiřazením skutečných názvů. Výsledek závisí na konkrétním úryvku i na hodnocení AI. Závěry nelze zobecnit na lidské posluchače.

V každé sadě byl jeden náhodně vylosovaný úryvek od každého z 50 stylů. Pokaždé šlo o jinou skladbu a jiný začátek mezi 22. a 110. sekundou. Ukázky trvaly 19 sekund, byly převedené do mona při 16 kHz a měly srovnané špičky. Hodnocení 1 označovalo zvuk připomínající MIDI hračku, 3 rozpoznatelnou imitaci, 5 uvěřitelnou vydanou produkci.

| Sada | Stav během vývoje | 1 | 2 | 3 | 4 | 5 | Průměr |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| H | Vydaná verze 1.17.1 | 0 | 10 | 25 | 15 | 0 | 3,10 |
| I | Po prvních změnách rytmů a hry | 1 | 8 | 27 | 14 | 0 | 3,08 |
| J | Po úpravě souhry, kytarového aparátu a frázování | 0 | 8 | 26 | 16 | 0 | 3,16 |

Sady I a J zachycují pracovní verze. Malý rozdíl průměrů mezi různými skladbami nemůže prokázat zlepšení. Pro přímé porovnání jsme proto vylosovali další skladby.

## Stejné zadání ve verzích 1.17.1 a 1.18.0

[Veřejný los](../ukazky/118/index.json) obsahuje každé zadání, počáteční číslo, takt a tempo obou verzí. [Skript](../../tools/listen/blind.py) sestavil dvojice ze stejného taktu a vyrovnal vnímanou hlasitost. U různých poměrů jedné kombinace zůstalo číslo i místo v partituře stejné. Výsledný zvuk se může lišit i v harmonii a obsazení. Každá verze hraje 16 sekund. Vzniklo 60 dvojic bez ručního výběru lepší skladby.

Při prvním porovnání dostala každá ze tří instancí AI dvacet dvojic po převodu do mona při 16 kHz. První verzi v dvojici určil los. Ve výchozí sadě hrála nová verze třicetkrát první a třicetkrát druhá. Při nerozlišitelném přínosu šlo zvolit remízu, v tabulkách označenou „shoda“. Každou dvojici hodnotila jedna instance. Písmena v [záznamu volby](dvojice-118.tsv) platí pro tento test. Web zamíchá pořadí při načtení stránky a při dalším losování.

## Co se ještě měnilo během porovnávání

Po každé další úpravě se znovu vyrenderovaly všechny dvojice z dotčené skupiny se stejným zadáním jako poprvé. Další tři instance dostaly tyto dvojice promíchané s novými skladbami, opět bez názvů a s nově vylosovanou stranou A. Do průběžného výsledku se vždy započítal poslední poslech dané dvojice, i když vyšel hůř. [Záznam předchozích voleb](prubeh-118.tsv) umožňuje dohledat i starší verdikty.

Vedle veřejné sady vzniklo celkem [56 dalších kontrolních dvojic](kontrola-118.tsv). Každá porovnává 1.17.1 se stavem 1.18.0 v daném kole. Kontroly mají vlastní počáteční čísla, do výsledku veřejné sady se nezapočítávají.

- **K** zahrnuje úpravu hlasitosti barokního tria, tlumení kytary, UK garage a přechodů v technu. Znovu se hodnotilo sedm dvojic z webu. Ze 17 nových vyhrála pracovní verze desetkrát a stará sedmkrát. Ve třech ze čtyř samostatných techno skladeb vedla stará.
- **L** vrací během nástupu kopáku ozvěnu a delší náběh filtru. Ve čtyřech veřejných ukázkách s technem proběhl další poslech. V osmi nově vylosovaných techno skladbách vyhrála upravená verze šestkrát. Dvakrát hrálo ve prospěch starší verze pravidelnější tlesknutí.
- **N** upravuje souhru tlumené kytary s basou, dynamiku klavíru a rytmus levé ruky v klavírním popu. Znovu se hodnotilo šest veřejných dvojic. Na dvanácti nových se ukázala slabina této úpravy. Všechny čtyři metalové skladby i tři ze čtyř klavírních popových skladeb dopadly lépe ve starší verzi. Samotný klavír vyšel čtyřikrát nerozhodně.
- **Q** prodlužuje doznívání zkresleného akordu a omezuje sled několika velkých skoků v melodické odpovědi klavíru. Znovu se hodnotilo čtrnáct veřejných dvojic. V pěti z nich zůstal zvuk při této úpravě stejný. U blues se i tak preference otočila. Z deseti dodatečných dvojic vyšla nová verze lépe třikrát. Metal skončil dva ku dvěma, ve všech čtyřech klavírních popech vedla stará verze.
- **R** zjemňuje nejtvrdší úhozy vysoko na klavíru, tlumí přízvuky uprostřed klaviatury a dává spodnímu tónu čas doznít. Znovu se hodnotily tři veřejné poměry klavíru s popem. U devíti dalších skladeb v poměru 50/50 zvítězila nová verze šestkrát a stará dvakrát, jednou bez preference. Častým tipem byla klavírní balada.

| Stav veřejné sady | Lepší nová | Lepší stará | Bez jasné preference |
| --- | ---: | ---: | ---: |
| Výchozí | 25 | 24 | 11 |
| K | 27 | 22 | 11 |
| L | 28 | 21 | 11 |
| N | 29 | 19 | 12 |
| Q | 29 | 20 | 11 |
| R, zveřejněná verze | 28 | 20 | 12 |

Po dekódování všech 60 zveřejněných souborů byl největší rozdíl v integrované hlasitosti mezi verzemi v jedné dvojici 0,042 LU. Ve výsledné sadě hrála nová verze při slepém testu 31krát první a 29krát druhá.

## Přechody mezi částmi skladby

U [dalších dvanácti skladeb](prechody-118.tsv) jsme porovnali deset sekund před nástupem refrénu nebo hlavní části a deset sekund po něm. V nahrávce dlouhé 155 sekund se použil první nástup části označené v partituře písmenem `b` nebo `d` po 11. sekundě. Měření proběhlo ve stereu při 48 kHz před vyrovnáním hlasitosti. Rozdíly jsou zaokrouhlené až po odečtení.

Hlasitost stoupla o 0,6 až 3,5 LU. U popu se o přírůstek 1 LU opírá aktivnější basa, u klavíru s popem přebírá rytmus levá ruka. U punku jsem i přes výrazný nástup slyšel příliš pravidelné údery virblu. Změna hlasitosti sama o sobě neříká, jestli refrén hudebně funguje.
