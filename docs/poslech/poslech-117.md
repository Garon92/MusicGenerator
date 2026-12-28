# Co se dá poznat po šestnácti sekundách

[Zkusit poslech naslepo](https://garon.cz/musicgenerator/naslepo.html?archiv=117) · [První tipy u všech 50 stylů](tipy-117.md) · [Úplný záznam v TSV](odhady-117.tsv)

## Co bylo slyšet

Ve verzi 1.16 obě ukázky country vyvolaly tip reggae nebo ska. Krátký doprovod na protidoby přebíjel pohyb basy.
Obě ukázky industrialu připomínaly brazilský funk. Údery do kovu měly v mixu navíc 7 dB a spolu se synkopovaným kopákem určovaly skoro celý rytmus. Oba afrobeaty dostaly první tip funk. U samby se dalo poznat, co hraje, ale některé perkuse zněly jako metronom.

Upravené country se v dalších třech pokusech dostalo do prvního tipu pokaždé. U blues přišly místo dubu a smooth jazzu dva tipy blues rock a jeden elektrické blues. Oba nové úryvky keltského folku i trip hopu v kole B vyšly do první volby. Naopak u cumbie vyšly oba první tipy v A a žádný v B. Vrátil jsem se proto k odpovědím perkusí a k místu, kde nastupuje akord.

Po druhém kole jsem dál odděloval punk od metalu, disco od funku, soul od jazzové kapely a barokní continuo od společných akcentů orchestru. V kole C dostaly metal, punk, disco, soul, cumbia a baroko odpovídající první tip. Vždy šlo o jeden další úryvek. Klidné části post-rocku byly potřetí za sebou označené za soft rock. Afrobeat v C dostal první tip jazz funk a až druhý afrobeat. Jazzová balada vyvolala dojem filmové hudby. Samba byla zaměněná za salsu.

## Jak vznikly odhady

- A obsahuje 100 úryvků z verze 1.16.0, revize `d79a204`. B má 100 úryvků z prvního přepracování. V obou kolech jsou dvě různé skladby na žánr. První střih začíná mezi 16. a 35. sekundou, druhý mezi 54. a 88. sekundou.
- C má 50 dalších skladeb po druhé úpravě. D je dodatečná kontrola 25 nových skladeb po opravách klubových přechodů, kytary, popu a synchronizace bicích. V C a D začátek padl mezi 16. a 88. sekundu. D zahrnuje elektronické styly, pop a synth-pop. Industrial, drum & bass a pop se v D vyskytují třikrát, techno a UK garage dvakrát. Cílem bylo prověřit místa, kde se měnil kód.
- Každá skladba dostala čerstvé náhodné počáteční číslo. Výběr se zamíchal a dostal anonymní kódy. Hrálo vždy 16 sekund zvuku bez obrazu, názvu, nabídky možností nebo výpisu nástrojů. Tiché místo, mezihra i gradace zůstaly v losu. Všechny odhady, jistota a poznámky byly uložené před otevřením klíče pro dané kolo.
- Poslouchaly **instance modelu se zvukovým vstupem**. V A a B jsem jednu čtvrtinu posuzoval se znalostí katalogu a v B také provedených změn. Další tři čtvrtiny v každém z těchto kol a celé C i D posuzovaly nové instance bez předchozí konverzace. Stejná architektura modelu může opakovat stejné omyly. Lidský poslechový panel neproběhl.
- Testovací WAV vznikl převodem výstupu stejného skladatele jako na telefonu ze sterea 48 kHz do mona 16 kHz, s vyrovnáním špiček, krátkým náběhem a dozněním. Zejména prostor, výšky a nejnižší basy je lepší ověřit ve stereu. Poznámky popisují dojem z poslechu. Například odhad nástroje se může lišit od skutečné stopy.
- Jistota tipu je od 1 do 3. Přesvědčivost produkce je od 1 do 5, kde 3 znamená slyšitelnou imitaci a 5 dojem skutečné nahrávky. V A vyšlo průměrně 3,14, v B 3,55 a v C 3,44. Každé kolo používá jiné skladby, jde o orientační hodnocení. Druhé zlepšení se v průměru nepotvrdilo. Úspěšnost v procentech by závisela na tom, zda uznat například acid house za techno nebo jazz funk za fusion, proto jsou dostupné všechny původní tipy.
- B a C jsou pracovní mezistavy. Jejich čísla skladeb označují použitý los, přesný zvuk se v konečné verzi může lišit. Před publikací jsem navíc porovnal páry ze starého a nového generátoru se znalostí verzí.

## Proč se změnily party

- V industrialu drží kopák čtyři doby a zkreslená pulzní basa hraje rozvíjenou šestnáctinovou figuru. Přibyly pauzy, odpovědi v jiné poloze, výdech ventilu, kovová doznívání a elektrická kytara schopná zahrát dvojhmat. Směr je blíž EBM. Opřel jsem se o [stavbu rytmu EBM](https://www.studiobrootle.com/ebm-drum-pattern/), [tvarování basy](https://www.studiobrootle.com/ebm-bassline-tutorial-ableton/) a [práci s kovovým zvukem](https://www.attackmagazine.com/technique/beat-dissected/industrial-techno/).
- U drum & bass se v C uprostřed náběhu objevil tip trance. Zkrátil jsem víření, odstranil stoupající šum při sólovém náběhu a nechal zaznít fragment breaku i pohyb basy. V bicích se střídají čtyři hlavní úhozy virblu a dva tišší. U UK garage, electro a housu se v náběhu vrací vlastní rytmus a na konci se uvolní místo pro návrat kopáku. Podkladem byl [rozhovor o stříhání breaků](https://www.ableton.com/fr/blog/paradox-breakbeat-mastery/), [rytmus UK garage](https://www.attackmagazine.com/technique/beat-dissected/uk-garage/) a [electro](https://www.attackmagazine.com/technique/beat-dissected/lo-fi-electro/).
- Pop má zpěvnou klávesovou linku nad tišším doprovodem a vlastní rytmus otázky a odpovědi v refrénu. Při větším podílu sólového klavíru si zachová sazbu pro dvě ruce. U boom bapu se rytmicky vrací střižený akord, v lo-fi se jemně mění ladění společného úhozu, trip hop používá pomalejší temnější harmonii a úsečný zpomalený break. Zdroje k [melodickým frázím](https://online.berklee.edu/takenote/simple-tools-for-better-melodies/), [boom bapu](https://www.attackmagazine.com/technique/beat-dissected/90s-boom-bap-hip-hop/) a [trip hopu](https://www.musicradar.com/tutorials/the-core-thing-to-remember-is-that-your-beats-are-slow-90-bpm-maximum-and-they-are-filthy-unpacking-the-dark-sample-based-sound-of-trip-hop).
- U dlouhého tahu nebo výdechu se před koncem mírně zavře barva zvuku. Nástroje v orchestru končí v různých okamžicích. V baroku má bas samostatný pohyb a pravá ruka rozkládá souzvuky. U ambientu do sebe déle přecházejí horní tóny a zmizela nápadná sólová linka violoncella. Vycházel jsem z [popisu barokní sazby](https://philharmonia.org/program-notes-philharmonic-fire/) a [vrstvení táhlých zvuků](https://www.ableton.com/en/packs/drone-lab/).
- Další popisy, zdroje a kontrolní poslechy jsou zvlášť pro [kytary a akustické styly](struny-117.md), [kapelu, jazz a disco](kapela-117.md) a [latinské rytmy, reggae a afrobeat](rytmy-117.md). Nahrávky nástrojů jsou stejné jako v 1.16. Mění se jejich výběr, hra, obálky, poměr hlasů a zvuky vznikající přímo v syntéze. Hudba pochází z generátoru, do aplikace nepřibyly žádné pasáže cizích skladeb.

## Kontrola verze 1.17.0 a slabá místa

V kole D dostaly tři nové ukázky drum & bass třikrát stejný správný první tip. U popu vyšly popová balada, pop a klavírní pop. U techna oba první tipy obsahovaly techno. Současně u všech tří ukázek popu zazněla výhrada ke strojovým úhozům. Ve dvou ze tří ukázek drum & bass působil virbl moc výrazně nebo jednotvárně.

Industrial se po úpravách posunul od brazilského funku k hard a acid technu. Ze tří ukázek se industrial techno dostalo jen dvakrát do druhého tipu. Posluchač slyšel kovové údery a tvrdou basu, ale hranice s technem je slabá. V obou případech UK garage v posledním kole vyšel některý druh housu. V pomalejších místech se také zaměňují trip hop a lo-fi. Těchto 25 ukázek pochází jen z části katalogu. Jejich hodnocení proto nepočítám do společného průměru s celokatalogovými koly.

## Dalších 37 delších úryvků a verze 1.17.1

Po vydání 1.17.0 jsem zkusil, jestli u problematických stylů pomůže slyšet čtyřicet sekund v kuse. V kole E z deseti vybraných skladeb vyšel přesně jen funk. Obě UK garage pořád zněly jako house, oba industrialy jako techno a oba post-rocky jako balady. Proto jsem vrátil do práce pět často zaměňovaných stylů. [Tipy a poznámky ke všem 37 skladbám z kol E, F a G](delsi-117.md) zahrnují i nepovedené pokusy. V součtu s koly A až D šlo o 312 různých skladeb.

- V post-rocku ustoupila pravidelná vybrnkávaná melodie. Čistá kytara nasazuje tremolo už v klidné části, do dozvuku se postupně přidává druhá zkreslená kytara. Jednotlivé skladby se liší i tvarem čtyřtaktového motivu a rozložením pauz.
- Industrial jsem posunul blíž k industriálnímu rocku. Má pomalejší krok, pod virblem je kopák slabší a na ocelové dozvuky odpovídají tlumené kytarové dvojhmaty. Zůstala pulzní šestnáctinová basa.
- V UK garage a electru přestala v mezihře přebírat vedení společná klávesová plocha. Garage má rozhoupané šestnáctiny, druhý kopák mimo dobu, kratší odpovědi a skluzy basy. V electru je dělení rovné, výrazný je oktávový příraz basy a opakované krátké slabiky syntezátoru.
- V afrobeatu si kytary rozdělují šestnáctiny nad delší basou. Přibyl dvoutónový zvonec, čtyřtaktové odpovědi kong a střídání nízkých žesťů s dvojhlasem.

V pracovním kole F se oba post-rocky dostaly do první volby. U afrobeatu padl afrobeat a afrojazz. UK garage ale zněla jako dancehall a tropical house. Po poslechu jsem vysoký táhlý hlas v garage vyměnil za krátké klávesové přírazy. Tříhodinová zkouška odhalila opakování začátků skladeb v electru a post-rocku i příliš podobné obsazení industrialu. Po rozšíření obměn motivů a výběru nástrojů prošla se stejnými kritérii.

V závěrečném kole G dostaly oba post-rocky první tip post-rock. Ze dvou industrialů jeden vyvolal dojem industriálního rocku a druhý big beatu, s industriálním rockem ve druhé volbě. Dvě UK garage vyšly jako UK garage a tech house. Electro se rozdělilo mezi electro-funk a acid house. Jediný afrobeat dostal tip latin jazz, techno acid house a jako druhý tip acid techno. V kytarách zůstávají příliš stejné úhozy, u afrobeatu je slyšet klávesový nástup saxofonu. V části klubových skladeb se mění hlavně barva basy a pořád je slyšet opakování smyčky. Z několika ukázek nelze vyvozovat spolehlivost žánru v celém katalogu.

V dodatečné technické kontrole 5 700 mixů měl každý zvolený žánr v průběhu skladby svůj part a žádný celý takt nebyl prázdný. Kontrola sleduje noty. Samotná přítomnost partu ještě nic neříká o jeho slyšitelnosti v celkovém zvuku.

## Veřejné dvojice

[Webový přehrávač](https://garon.cz/musicgenerator/naslepo.html?archiv=117) porovnává verze 1.16.0 a 1.17.1 na další sadě původních nahrávek. Při opravách po 1.17.0 zůstaly losy i takty stejné. Znovu vzniklo osm dotčených nahrávek včetně tří mixů. Padesát zadání pokrývá celý katalog a dalších deset jsou směsi. Přesná zadání, počáteční čísla, takt, skutečná tempa a pozice střihů jsou v [seznamu pro přehrávač](../ukazky/117/index.json). Stažení nebo otevření seznamu předem prozradí řešení.

[Program pro tvorbu dvojic](../../tools/listen/blind.py) losuje místo střihu od devátého do třiatřicátého taktu. U každé dvojice dá oběma verzím stejné počáteční číslo i takt. Stejná čísla mají i různé poměry v rámci jedné kombinace. Podle verze a poměru se může změnit tempo, délka úvodu i forma. Porovnává se výstup obou generátorů pro stejné zadání. Přepnutí podrží čas v úryvku, při rozdílném tempu se tedy doby mohou rozcházet.

V každé dvojici mají oba úryvky stejnou cílovou integrovanou hlasitost podle měření před kódováním. Potom se oba stejně ztlumí, pokud je potřeba místo pro špičky. Výsledkem je stereo AAC 48 kHz, dvakrát 16 sekund. Přidán je jen krátký náběh a doběh na střihu. Žádné přehrání nástroje ve studiu ani výběr nejpovedenějších úryvků. Los může zachytit i část, která se mezi verzemi skoro nezměnila, jako je slyšet u techna a sólového klavíru.

Při poslechu směsí jsem porovnal různé podíly klavíru a popu, industrialu a techna, dál swing s hip-hopem, drum & bass s orchestrem a techno s orchestrem a metalem. U klavíru v polovičním poměru se celá popová skladba vejde do dvou rukou. Když převládne pop, nastoupí kapela. U filmové hudby s drum & bass lze v pauze slyšet samotný orchestr. Ve směsi s metalem se může zkreslená kytara vrátit jen v krátké odpovědi. Procenta ovlivňují přidělení partů, tempo i míru účasti, nezaručují shodný podíl hlasitosti v každé vteřině.

Po opětovném dekódování všech 60 souborů byl největší rozdíl integrované hlasitosti mezi verzemi v jedné dvojici 0,040 LU. Žádné počáteční číslo z webových dvojic se nevyskytlo v 312 anonymních pokusech. Při poslechu webového páru country je dobře slyšet posun od krátkých akordů na protidoby ke kytaře, která odpovídá na střídavý bas. V poměru 75 % industrialu a 25 % techna je v nové verzi slyšet pomalejší kopák a kovový virbl. V obráceném poměru zůstává tempo prakticky shodné s verzí 1.16.0 a vpředu je rychlá pulzující basa. V mixu afrobeatu s funkem stále dominuje slapová basa. V pomalejším místě metalu je změna méně nápadná.

Aplikace nadále používá 11. generaci skladatele. Oblíbené položky lze přehrát i exportovat, nová úprava nástrojů a partů se ale může projevit i ve starších skladbách stejné generace. Už vyexportované nahrávky se nezmění.
