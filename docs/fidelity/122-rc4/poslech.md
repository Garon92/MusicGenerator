# Poslechová zkouška

Tento postup se týká sestavení 1.22.0-rc.4. [Rychlé srovnání sedmi stylů](https://garon.cz/musicgenerator/poslech/srovnani-122/) pracuje s verzemi 1.21, rc.1 a rc.3. Známky z této ukázky nelze přičíst nové verzi. Samostatně lze [přepínat dvě sóla a tři poměry](https://garon.cz/musicgenerator/poslech/mix-122/). V tomto přehrávači jsou názvy vidět.

## Co se musí ověřit

1. Posluchač slyší ukázku bez názvu a volí ze čtyř odpovědí. Může také odpovědět „Nedokážu určit“. Takovou odpověď počítáme do jmenovatele. V rámci jednoho bloku se nejdřív uzamknou všechny tipy. Až pak se ukáže žánr a posluchač hodnotí sedm oblastí. Verze zůstává skrytá.
2. Ze [skupin stylů](../../../tools/fidelity/panel/groups.txt) se předem losuje jedna otázka na skupinu a účastníka. Každá skupina má 4 až 6 názvů. Vybírá se náhodná čtveřice a v ní jeden cíl se stejnou pravděpodobností jako ostatní. Pořadí otázek a možností se míchá. Rozpis 29 otázek tvoří bloky po 8, 8, 8 a 5. Z pouhého seznamu odpovědí je naděje na správný tip 25 %. Nejbližší soused uvedený v tabulce stylů nemusí být mezi odpověďmi. Ve skupině obsahující oba styly je pravděpodobnost nabídky konkrétního souseda 3 děleno počtem zbývajících možností ve skupině. Ve 22 případech ze 150 má soused jinou skupinu.
3. Známky na stupnici 0 až 100 mají váhy 20 % za rytmus, 20 % za zvuk nástrojů, 15 % za harmonii a melodii, 15 % za produkci, 10 % za obsazení a hru, 10 % za stavbu a gradaci a 10 % za odlišitelnost. Cíl musí splnit každý žánr zvlášť, v celkovém průměru hlasů i při stejné váze skladeb. Hranice je 95 bodů a žádná oblast pod 85.
4. Žánr potřebuje nejméně dvě různé skladby kandidáta a dva různé kontrolní interprety. Pro obě skupiny musí rozpoznání dosáhnout alespoň 95 % i při stejné váze skladeb nebo interpretů. Dolní mez oboustranného 95% Wilsonova intervalu musí dosáhnout 95 %. I při samých správných tipech to vyžaduje minimálně 73 odpovědí **v každé z obou skupin na žánr**. To je teoretická dolní hranice. Skladby sdílené mnoha lidmi mohou odpovědi statisticky svázat. Vhodné je střídat co nejvíce nezávislých skladeb a interpretů a hlídat opakované účastníky mimo formulář.
5. [Kontrola vydání](../../../tools/fidelity/verify122.py) navíc vyžaduje stávající automatické párové porovnání a shodu otisků. Dokud některá skupina obsahuje tip s nedokončeným bodováním, vydání neprojde. Bez skutečných referencí nelze odlišit slabé rozpoznání stylu od nevhodných možností odpovědi.

## Ochrana dat a kontrola výsledků

Údaje zůstávají na zařízení, dokud účastník nepředá export. Uzamčené tipy zůstávají v exportu i před dokončením bodování. Úplný a částečný export stejného účastníka lze načíst v libovolném pořadí. Stejná odpověď se počítá jednou, rozpor se odmítne. Tipy, které nikdo nepředá, zůstanou mimo souhrn. Identifikátor prohlížeče nezaručuje identitu člověka. Offline přehrávač nemůže zabránit cílenému zkoumání stránky, obnovení účasti v novém prohlížeči ani výběru jen povedených exportů.

V agregátu pro každý zdroj zůstává počet tipů, správných odpovědí, vyplněných hodnocení a sedm celočíselných součtů známek. [Nezávislý přepočet](../../../tools/fidelity/panel/sources.py) kontroluje obě varianty průměrů a skóre. Při nulovém počtu hodnocení je známka prázdná. Záznamy neobsahují identifikátory posluchačů. Otisk sám o sobě nepotvrzuje původ známek od nezávislých lidí.

## Příprava dvou soukromých kol

Nejdřív [připrav 300 povolených kontrolních nahrávek](../../../tools/fidelity/panel/priprava-referenci.md). Na každý styl připadají dva různí interpreti, jeden v každém kole. Číselné profily použité při kalibraci k poslechu nestačí. Příkazy spouštěj z kořene projektu v prostředí Pythonu s NumPy, SciPy, SoundFile a pyloudnorm.

V místním archivu `ROOT` jsou sestavení `base` (1.21) a `app` (1.22.0-rc.4). Každé musí obsahovat původní `mgen`, `probe` a banku v `app/src/main/assets/bank` odpovídající [kalibraci](calibration.json). Pro výstup studie zvol novou složku. Mezipaměť ponech mimo ni.

```sh
umask 077
P=tools/fidelity/panel
ROOT=.local/122d/fourth
REF="$HOME/soukrome/kontroly"
WORK="$HOME/soukrome/poslech-122-rc4"
STUDY="$WORK/studie"
EXPORTS="$WORK/odpovedi"
python "$P/full_study.py" --references "$REF" --check-only
```

Po hlášení o 300 kontrolách spusť následující příkazy. První kontrola ověří pokrytí, formát, odlišnost souborů a kódy interpretů. Odmítne i sadu označenou `PILOT.json`. Sama nevytvoří žádné ukázky ani odpovědi.

```sh
python "$P/full_study.py" --references "$REF" --base "$ROOT/base" \
  --candidate "$ROOT/app" --cache "$WORK/cache" --out "$STUDY" --jobs 1
mkdir -p "$EXPORTS"
```

V `round-0` i `round-1` vznikne po 450 ukázkách. Každý styl má v každém kole starší verzi, kandidáta a reálnou kontrolu. Obě verze generátoru používají pro daný styl v jednom kole stejné výchozí číslo, ve druhém kole jiné. Hlasitost trojice se po dekódování smí lišit nejvýše o 0,2 LU. Příprava obou kol ověří i otisky a jedinečnost všech 900 ukázek.

## Poslech a vyhodnocení

Každého člověka předem přiřaď jen k jednomu kolu. Zajisti mu soukromý přístup pouze k `index.html` a složce `zvuk/` daného kola v rozsahu oprávnění k přehrání. Nic z těchto kol nepatří na veřejný web ani do repozitáře. U pořadatele ponech celý původní adresář včetně `private.json`, `render.json` a `clips.json`. Při načtení se dostupné soubory znovu ověřují proti otiskům.

Do `$EXPORTS` ukládej pouze exporty JSON z obou těchto kol, včetně nedokončených. Každý soubor uchovej zvlášť. Exporty obsahují náhodné identifikátory účastníků a zůstávají soukromé. Až budou k dispozici skutečné odpovědi, ve stejném terminálu spusť

```sh
python tools/fidelity/audit122.py --root "$ROOT" --version app \
  --measurements docs/fidelity/122-rc4 \
  --clips "$STUDY/round-0/private.json" "$STUDY/round-1/private.json" \
  --answers "$EXPORTS"/*.json --out "$WORK/souhrn" --require
```

Audit uloží výsledky jednotlivých stylů do `listening.tsv` a souhrn do `status.json`. Při nesplnění kritérií vrátí s volbou `--require` chybu. Stav `no_votes` znamená chybějící odpovědi ke kandidátovi. Známka v takovém případě zůstává prázdná. Výstup se automaticky nezveřejňuje.
