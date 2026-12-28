# Mixy půl na půl

[Tabulka 150 žánrů a jejich 149 partnerů](blend122.tsv) · [Měření stejných žánrů samostatně](performance122.md)

## Výsledky zápisu

V každé verzi jsme zkontrolovali 700 256 taktů hlavních částí. U **11 174 z 11 175 dvojic** oba žánry skutečně spustily vlastní noty. U klavíru s popem hraje sólový klavírista. V obou verzích pop určil harmonii a klavír zahrál hlavní linku, původně 406, nyní 404 úhozů. Tuto dvojici vykazujeme zvlášť. Přítomnost obou stylů v poslechu zatím potvrzená není.

| Pozorování | 1.21 | Kandidát 1.22 |
|---|---:|---:|
| Průměrný podíl hlavních taktů s nástupem obou stylů | 98,938 % | 99,122 % |
| Dvojice s jedním stylem pod 10 % rytmických nástupů, včetně klavíru s popem | 33 | 27 |
| Překryvy tónů různých stylů trvající aspoň 125 ms | 7 028 985 | 6 993 286 |
| Průměrný podíl těsných nízkých intervalů v překryvech | 0,415 % | 0,282 % |
| Průměrný podíl půltónových souzvuků v překryvech | 0,263 % | 0,254 % |
| Průměrný podíl souzvuků ve stejné výšce v překryvech | 9,144 % | 9,195 % |
| Odchylka kopáku a basy nad 30 ms při shodném zapsaném nástupu | 0 z 39 194 | 0 z 39 192 |

Průměry podílů překryvů zahrnují 10 765 dvojic s takovým překryvem v obou verzích. Každá dvojice má stejnou váhu. Společný nástup basy a kopáku různých žánrů jsme mohli přímo srovnávat jen u 349 dvojic. Počet těsných nízkých souzvuků klesl u 1 145 dvojic a vzrostl u 422. Počet společných taktů vzrostl u 107 dvojic a klesl u dvou.

### Co poslechnout

| Dvojice | Semeno | Pozorování |
|---|---:|---|
| Lo-fi a amapiano | 49156381 | Lo-fi se zapojilo ve 36 místo 10 z 64 hlavních taktů. Jeho podíl na nástupech stoupl z 3,41 na 9,67 %. Nejdelší mezera uvnitř hlavních částí se zkrátila ze 16 na 2 takty. Zároveň přibylo devět těsných nízkých intervalů. |
| Baroko a pop rock | 49559901 | Těsných intervalů v nízké poloze ubylo z 266 při 2 117 překryvech na 7 při 1 487. |
| Pop punk a arabský pop | 49917152 | V nízké poloze přibylo těsných intervalů z 5 při 1 293 překryvech na 33 při 1 220. |
| Blues a filmová hudba | 49352709 | V nové verzi zůstává 323 těsných intervalů při 1 552 překryvech. |
| Ambient a bluegrass | 49128639 | Půltónové souzvuky stouply ze 70 při 1 051 překryvech na 88 při 1 057. |

### Proč někdy chyběl host

V kombinaci lo-fi s amapianem určovalo amapiano rytmiku i doprovod. Lo-fi připadl jen melodický hlas. V některých slokách jej společné aranžmá pouštělo hlavně do prvních dvou taktů, které hráč lo-fi ponechával volné pro rytmus. Na odpověď pak nezbyl prostor. [Úprava vedení hlasů](../../engine/src/dynamics.cpp) vrací existující odpověď do druhé poloviny čtyřtaktí ve sloce a v refrénu dává hostovi první slovo. Týká se automatického melodického partu, pokud je jediným partem daného žánru a jeho podíl v zadání činí aspoň 35 %. Sólové styly ani klavír s popem se tím nemění. [Regresní test](../../engine/tests/guestcalls122.h) hlídá odpovědi i zachování místa pro rytmus na dalších dvanácti skladbách.

### Opakování u slabě zastoupených hráčů

Z původní verze jsme vzali 32 dvojic s jednou stranou pod 10 % nástupů, po vyjmutí sólového klavíru s popem. Každou jsme zopakovali na obou verzích s dalšími dvanácti semeny `80133107 + 139 × i` pro `i = 1…12`. Těchto 384 srovnání jsme využili už při vývoji úpravy. Výsledek proto vztahujeme jen na tuto vybranou skupinu.

V průměru rostl podíl hlavních taktů se vstupy obou stran z 87,95 na 90,99 %. Pod hranicí 10 % nástupů zůstalo 211 ze 384 skladeb oproti 218 původně. U amapiana s lo-fi se průměrná účast lo-fi rozšířila z 50,78 na 69,27 % taktů. U death metalu s lo-fi naopak podíl lo-fi na rytmických nástupech mírně klesl z 9,48 na 9,16 %. Rozložení hlasů vyžaduje další poslech i tam, kde oba hráči vstupují pravidelně.

## Co se měří

Pro každou z 11 175 neuspořádaných dvojic jsme sestavili jednu celou skladbu na každé verzi. Vstupy měly stejné váhy 50:50 a všechna ostatní nastavení byla automatická. Každá dvojice dostala vlastní semeno `49007001 + 97 × i` podle indexu dvojice v pořadí enginu. Obě verze použily stejné semeno. Výběr je nezávislý na testu `mgtest blends`.

[Sonda](../../tools/fidelity/blend122.cpp) přiřadí zaznělé noty podle původu konkrétního partu po dokončení aranžmá a hry. Záměrně vynechá celkové efekty, zvláštní tympány a společný kanál činelů, který může patřit k jiné sadě. Každá zúčastněná strana musí mít zahranou notu. Samotné přiřazení nástroje, harmonie či formy nestačí. Jediná skladba na dvojici stačí na vyhledání příkladu k poslechu, neodhadne pravděpodobnost potíží u dalších skladeb. Ze zápisu neznáme skutečnou hlasitost nástroje v reprosoustavě ani míru rozpoznání žánru.

| Pole tabulky | Význam pro příslušný žánr |
|---|---|
| `missing`, `missingBody` | V kolika dvojicích nemá vlastní úhoz v celé skladbě, respektive v hlavních částech A, B a dropu. Další údaje se týkají jen těchto částí. |
| `ownBarsPct`, `sharedBarsPct` | Procento taktů s vlastním nástupem, respektive s nástupy obou stran. Jde o průměry přes 149 partnerů. |
| `ownHitsPct` | Průměrný podíl na všech rytmických nástupech. Úhozy jednoho žánru ve stejné dvaatřicetině se počítají jen jednou, včetně akordů. |
| `sparse`, `small` | Počet dvojic s vlastním nástupem v méně než čtvrtině hlavních taktů, respektive s méně než 10 % rytmických nástupů. Jde o pomůcku při výběru k poslechu. Například držené smyčce mohou být důležité i při několika úhozech. |
| `overlap` | Počet přicházejících tónů překrývajících alespoň 125 ms tón druhého žánru. Čas zahrnuje posun hráče a dříve zahájený tón může přesáhnout takt. Při přesně shodném čase se nejdřív zpracuje první člen dvojice. |
| `edge`, `unison`, `low` | Z těchto překryvů počet půltónových sousedů, shodných výšek a nízkých souzvuků vzdálených 1 až 4 půltóny s oběma výškami pod MIDI 55. Každou kategorii počítáme nejvýše jednou na přicházející tón. Kategoriím se mohou přiřadit stejné úhozy. |
| `kickBass`, `late` | Počet nástupů kopáku s basou druhého žánru na téměř totožné zapsané pozici do 0,01 doby při síle obou nástupů aspoň 0,55. Z toho počet časových rozdílů nad 30 ms po započtení přednesu. Synkopy a mezidoby do této kontroly nespadají. |

Každá dvojice se promítá do obou řádků svých žánrů. Celkový počet kolizí lze získat součtem příslušného sloupce a vydělením dvěma. Podíly v celé sadě počítáme na každé dvojici jednou. Unisono, těsný interval i pozdější příchod basy mohou být záměrné. Rozhodnout má poslech.

## Opakování

Po [přípravě sestavení](performance122.md#opakování) lze v témže terminálu spustit měření obou verzí.

```sh
tools/fidelity/blend122.sh "$work/base" "$work/final" "$work/blends"
```

[Spuštění](../../tools/fidelity/blend122.sh) vyžaduje dvě složky se zdroji `engine/src` a odpovídajícími sestavenými knihovnami `libengine.a`. Kontrolní příklad u každé verze ověřuje mlčící přiřazený nástroj, společný úhoz akordu, krátký průchod proti drženému půltónu a časově roztažený nástup. [Vyhodnocení](../../tools/fidelity/blend122.py) kontroluje úplnost a shodné párování. V pracovní složce ponechá vstupní soubory, detailní `pairs.tsv` po dvojicích, souhrnnou tabulku `blend122.tsv` a soubory `repeat-base.tsv` a `repeat-final.tsv` s dalšími dvanácti skladbami každé vybrané dvojice.
