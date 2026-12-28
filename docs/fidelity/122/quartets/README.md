# Které žánry si plete automatické měření

**Průzkumná kontrola pro 1.21.0 a 1.22.0-rc.1.** Při výběru ze stejných čtyř možností přiřadil algoritmus správnou značku u 41,75 % případů starší verze a 47,00 % u kandidáta. U skutečných interpretů dosáhl 47,36 %. Takto slabé rozlišení skutečných nahrávek omezuje využití testu. Podobný průměr kandidáta nedokládá srovnatelnou kvalitu zvuku. Test nepoužívá odpovědi lidí, nepřidává body do sedmi poslechových oblastí a nerozhoduje o vydání.

[Žánry a dostupnost](styles.tsv) · [Čtveřice](quartets.tsv) · [Všechny záměny](confusion.tsv) · [Souhrn a otisky vstupů](summary.json)

| Stejnou váhu má | Kontrolní interpreti | 1.21 | RC1 | Změna v procentních bodech | Nejlepší tip pouze z nabídky |
|---|---:|---:|---:|---:|---:|
| Každá z 50 čtveřic | 47,36 % | 41,75 % | 47,00 % | +5,25 | 25,00 % |
| Každý z 80 žánrů | 46,13 % | 40,75 % | 46,30 % | +5,55 | 34,79 % |

Na úrovni jednotlivých žánrů přibylo zásahů u 22, ubylo u 9 a 49 mělo stejný výsledek. Každý žánr zastupují jen dvě vygenerované skladby na verzi. V hlavním srovnání po čtveřicích vyšla změna pro první zadání +4,50 a pro druhé +6,00 procentního bodu. Dvě zadání nestačí pro přesvědčivý odhad změny u dalších skladeb.

## Kam se zaměřit při poslechu

| Nabídka | Pozorování |
|---|---|
| Q21, herní hudba a chiptune | Algoritmus označil jako chiptune obě skladby herní hudby v obou verzích. U 11 skutečných interpretů herní hudby takto nezaměnil ani jednoho a správně zařadil 7. V RC1 tipoval chiptune celkem sedmkrát z osmi, takže i dvě správně zařazené skladby chiptune říkají o jejich věrohodnosti velmi málo. |
| Q26 až Q29 a Q45, techno | Při změně nabídky zůstávají skladby stejné. Obě verze v Q26 skončily jako jungle, ve třech dalších nabídkách jako tech house. Pouze v Q28 vyšlo techno. U skutečných interpretů byl průměr správných zásahů přes těchto pět nabídek 65,56 %. |
| Q06, Q40 a Q43, punk rock | V Q06 si kandidát polepšil z nuly na dva zásahy. Z osmnácti skutečných interpretů punku tu algoritmus poznal jediného. V obou nabídkách s pop punkem zařadil obě skladby punku v obou verzích právě tam. |
| Q03 a Q14, ragtime | U RC1 přibyla záměna s fusion a druhá záměna s jazzem. V Q14 algoritmus trefil v průměru jen 23,72 % skutečných interpretů při stejné váze všech čtyř tříd. Tato nabídka sama o sobě nemůže spolehlivě rozhodnout, jak změnit klavír. |

## Proč jsme změnili způsob počítání

Ze [zveřejněného pilotu](../../../poslech/122/index.html) bereme pouze názvy a nabídky. Mezi 150 otázkami je 130 různých čtveřic bez ohledu na pořadí názvů. U 116 otázek se stejná čtveřice nikde jinde nevyskytuje. Kdo zná přiřazení a vidí stejně často každý cíl, mohl by podle samotné nabídky uspět ve 130 ze 150 případů. Jde o teoretickou možnost, chování posluchačů neznáme.

Pro výpočet jsme vynechali 4 zástupné štítky a 42 žánrů s nedostatkem zvukových dat. Pro 24 dalších žánrů včetně popu a drum & bass chybí kompletní čtveřice. Zbývá 53 otázek a po sloučení duplicit **50 nabídek zahrnujících 80 žánrů**. Každou nabídku zkoušíme postupně se všemi čtyřmi cíli. Výběr proto zahrnuje i názvy, které původně sloužily pouze jako alternativy ve způsobilých otázkách.

Hlavní výpočet nejprve zprůměruje zásahy uvnitř každé cílové třídy, potom přes čtyři cíle a nakonec přes čtveřice. V jedné nabídce má každý cíl váhu čtvrtiny. Podle jejího složení samotného tím nelze získat víc než 25 %. Žánry z více nabídek ale přispívají častěji.

Druhý výpočet zprůměruje výsledky každého žánru přes všechny jeho nabídky a poté přes žánry. Vzácnější cíl tak v jednotlivé nabídce má větší váhu. Nejlepší tip bez zvuku vybere ze čtyř možností tu s nejmenším počtem výskytů. Jeho celkový výsledek vychází jako součet největších vah v jednotlivých nabídkách, kde váha cíle je 1 děleno součinem 80 a počtu jeho nabídek.

## Postup a omezení

- Použili jsme [původní kalibrační data](../method.md) a ověřili jejich otisky proti [záznamu RC1](../calibration.json). Pracujeme s číselným rozborem celých skladeb pro zadání 4222521 a 4230440. Krátké úryvky z poslechového pilotu se neanalyzují. Výsledky nad dříve vyhodnocenými daty jsou průzkumné.
- Měřítka 17 charakteristik jsou odvozena jen z trénovacích interpretů 104 přímo označených žánrů s nejméně šesti trénovacími a čtyřmi kontrolními interprety. Nikdo z kontrolní skupiny neurčuje měřítka. Každá z pěti skupin vlastností má stejnou váhu. Tempo používá kruhový převod, při kterém dvojnásobný puls leží na stejném místě.
- Zařazujeme 1 178 kontrolních interpretů a 160 skladeb z každé verze. [Výpočet vzdálenosti](../../../../tools/fidelity/references.py) porovná každou skladbu se všemi čtyřmi trénovacími skupinami. Vyhrává nejnižší energetická vzdálenost, při shodě si vítězové dělí bod. Algoritmus musí zvolit, přeskočení otázky neumožňuje.
- Pro hlavní průměr kontrolních interpretů vyšel rozsah 44,83 až 49,85 % mezi 2,5. a 97,5. percentilem z 5 000 výběrů s vracením uvnitř žánrů. Při opakovaném výběru interpreta se společně přenášejí všechny jeho výsledky. Rozsah zachycuje citlivost na výběr kontrolních interpretů při pevné trénovací sadě a pevných nabídkách. Nevztahuje se na rozdíl mezi verzemi generátoru.
- Čísla v TSV vyjadřují podíly od 0 do 1. V tabulce záměn má každá kombinace nabídky a cíle čtyři řádky podle zvolené značky. Prázdné pole v přehledu stylů značí chybějící nebo nezpůsobilé měření. Nula v měřeném sloupci značí žádný zásah.

Výpočet lze zopakovat z kořene projektu s místní kalibrační sadou. [Testy](../../../../tools/fidelity/quartet122_test.py) potřebují jen veřejné tabulky a umělé číselné příklady.

```sh
.local/fidelity/feat/bin/python tools/fidelity/quartet122.py --root .local/122
.local/fidelity/feat/bin/python tools/fidelity/quartet122_test.py
```
