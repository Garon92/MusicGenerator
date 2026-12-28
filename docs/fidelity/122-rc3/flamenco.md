# Flamenco, druhý pokus po variantě D

Základem byla kopie `.local/122d/app/engine`. Předmětem je instrumentální bulería hraná na nylonové kytary s palmas a cajónem. Záměrně držím jeden konkrétní compás místo náhodného střídání různých palos. Toto aranžmá nepokrývá zpívané flamenco ani celý rozsah současných nahrávek.

## Co se změnilo

- Dva takty po šesti osminách nadále tvoří dvanáctidobý cyklus. Tlesky nesou akcenty 12, 3, 6, 8 a 10. Druhý hráč odpovídá mezi nimi, v závěru fráze se přidá k desáté době. Má vlastní umístění a dřívější kontakt. Pod sólem se první pár dlaní přivře a cajón se stáhne.
- Palec střídá základní tón a kvintu, mezery v melodii mohou vyplnit krátké běhy picado ve třech obměnách. Delší tóny v sóle dostávají střídavě příraz se sestupným legatem nebo čtyři opakované úhozy po palci, tedy p–i–a–m–i. Hráč po odpovědi nechá prostor pro rasgueado.
- Při akordu o půltón výš než tónika může levá ruka ponechat nejvyšší struny na kapodastru. Například nad F zazní i H a E. Hmaty používají jiný tvar při hře z E a z A. Horní hlas druhé kytary nechá tón doznívat před závěrem na I.
- Úhoz nehtem krátce zvýrazní vysoké složky původní nahrávky nylonové struny. Palec a levá ruka je zvýrazní méně. Počáteční deformaci struny vyjadřuje krátké povolení výšky. Vějíř akcentů doplňuje ztlumené škrtnutí přes dvě struny. Zvukovou banku jsem nerozšiřoval a nezaváděl oscilátor ani globální ekvalizaci. Změny samotného úhozu jsou omezené na samostatné flamenco v 6/8. Společný profil flamenca obsahuje i nové harmonické postupy a upravený výchozí dozvuk, což se může promítnout do směsí.
- Regrese sledují nejen zachované akcenty a směr úhozu, ale i opakování jednoho tónu po palci, tlumené struny a odpovědi dlaní. Test zvukové banky měří při stejné dynamice na témže vzorku rozdíl začátků úhozu nehtem a palcem při 44,1 a 48 kHz.

## Způsob měření

Použil jsem pouze akustické příznaky příslušného trénovacího oddílu z `.local/122/ref/acoustic.tsv`. Škálování ze všech přípustných trénovacích stylů, pět skupin znaků, kruhové tempo a energetická vzdálenost jsou přímo z `tools/fidelity/references.py`. Přípustnost určuje stávající filtr velikostí skupin podle `counts.tsv`. Pro flamenco je v tréninku 20 interpretů. Výsledek porovnává přímo dvě vygenerované skladby s trénovacím rozdělením. Menší je lepší. Nemá stupnici 0–100 a číselně ho nelze porovnávat s relativním skóre vůči odděleným referencím.

K vývoji sloužila první dvojice indexů 410 a 411. Dva další vývojové indexy 412 a 413 doplňují kontrolu hotové varianty. Místní `dev.sh` spouští jedno vlákno kompilace, sondu délek a `tools/fidelity/audio.py` s jedním pracovníkem. Každá skladba se analyzuje v celé délce. `train.py` používá uložené příznaky a oddělené trénovací reference. Nehodnotil jsem zkušební interprety, žádný index 2000 ani vyšší ani rozpoznatelnost lidmi.

## Výsledek

Při stejných indexech 410 a 411 vyšlo pro 1.22-rc.1 celkem 1,097 a pro dřívější aranžmá D celkem 1,271. S novými úhozy, tlesky a doplňovanou melodií vyšlo 1,095. Po přidání odpovědi vyšších strun vyšlo 1,029, po změnách dozvuku a přírazů 1,021, po otevřených hmatech a tlumených úhozech 0,935. Konečná verze upravuje rozsah hmatů v tóninách se sníženou druhou na E nebo A a dopřává sólistovi více pauz.

Délky oddílů i celé skladby jsou mezi oběma verzemi totožné podle porovnání obou sond. Závěrečná kontrola používá dvojice uložené v adresářích DA, a5, DB a b5.

| Vývojové indexy | Vzdálenost D | Vzdálenost po úpravě | Relativní snížení |
|---|---:|---:|---:|
| 410–411 | 1,271 | 0,934 | 26,5 % |
| 412–413 | 1,200 | 0,878 | 26,8 % |

| Medián příznaku | 20 referencí | D 410–411 | Nová 410–411 | Nová 412–413 |
|---|---:|---:|---:|---:|
| Nástupy za sekundu | 4,81 | 3,77 | 4,93 | 4,70 |
| Spektrální složitost | 10,86 | 8,02 | 9,97 | 10,18 |
| Entropie tónových tříd | 1,65 | 1,00 | 1,18 | 1,17 |
| Spektrální těžiště v Hz | 778 | 622 | 673 | 651 |
| Dynamická složitost | 4,93 | 5,10 | 4,23 | 4,04 |
| Energie ve vysokém pásmu v dB | −19,12 | −19,70 | −17,74 | −17,91 |

V obou případech zůstává reprodukce méně pestrá v tónových třídách a má nižší spektrální těžiště než reference. Dynamika i energie nejvyššího pásma se na první dvojici od referencí vzdálily. V poslechu jsou stále nápadné opakované krátké úhozy a omezená barevnost jedné banky strun. Vyhodnocení nad malou vývojovou sadou samo o sobě neověřuje přenos do dalších skladeb ani rozpoznatelnost.

Samostatný běh `testHands122` a `testBank122` prošel včetně nových podmínek. Úplná sada testů, spotřeba na telefonu i hodnocení na oddělených datech patří do následné kontroly po spojení změn.
