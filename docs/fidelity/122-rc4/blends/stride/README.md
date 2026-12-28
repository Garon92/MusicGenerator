# Ragtime v doprovodu bicích

**Oddělený pokus po sestavení RC4.** Ukázky na webu a APK RC4 mají původní rozdělení partů. Při 75 % ragtimu s UK garage v něm všech 424 sledovaných hlavních taktů přiděluje basu tanečnímu stylu. Na klavír zbývají zejména akordy mezi těžkými dobami a melodie. V pokusu se basový úhoz střídá s akordem v téže levé ruce v 390 z 392 taktů, současně hraje melodie. Bicí zůstaly ve všech taktech. Délka se změnila, protože pianista řídí také formu.

Při přesile hráče bez vlastních bicích se kontroluje, zda basu, akordy i melodii hraje na klavír. Hostující elektronický rytmus přebírá jen bicí a podle svého podílu ovlivňuje frázování. Do výběru nevstupují názvy stylů. Původní širší pokus také měnil devět kytarových kombinací. Kytara si později vzala akordy zpět, počet možných půltónových kolizí vzrostl z 24 na 115. Užší podmínka je všechny zachová beze změny.

## Ověření mimo prvních pět skladeb

Každá dvojice měla pět nových zadání a pět poměrů od sóla po sólo. Při výpočtu polohy vynecháváme celé hodnocené zadání podle [stejného postupu](../audible/README.md). V tabulce je medián polohy při 75 % ragtimu a počet nahrávek blíž čistému ragtimu. Hodnota 1 je průměr čistého ragtimu v tréninku. Výběr ze dvou generovaných krajních zvuků neměří rozpoznání žánru.

| Partner | RC4 | Pokus | Blíž ragtimu v RC4 | Blíž ragtimu v pokusu |
|---|---:|---:|---:|---:|
| UK garage | 0,293 | 0,686 | 0/5 | 5/5 |
| Techno | 0,240 | 0,654 | 1/5 | 5/5 |
| Drum & bass | 0,412 | 0,716 | 0/5 | 5/5 |
| Punk rock | 0,375 | beze změny | 0/5 | 0/5 |

Překlad s užší podmínkou jsme ověřili na všech 20 pozicích s podílem ragtimu 75 %. Výstup zvuku i otisk not se shodují v patnácti případech s širším pokusem a u punku s RC4. U drum & bass vyšla samotná rytmická poloha 0,429, všech pět ukázek si tak rytmicky zachovalo blízkost druhému žánru. V první ukázce ale tempo kleslo ze 171,2 na 133,5 BPM. To je důvod k poslechové kontrole, zvlášť kvůli možné ztrátě tahu bicích.

## Vedlejší změny

Při prohlídce 11 175 dvojic s podíly 25, 50 a 75 % se změnil rozpis, tempo či mix u 44 dvojic, vždy při 75 % ragtimu. O mezilehlých poměrech tento průchod nevypovídá. Na dalších 24 zadáních pro každou takto změněnou dvojici dostal každý styl prostor v každém hlavním taktu. Ubylo potenciálních střetů na tisíc taktů z 10,96 na 9,78. Absolutně jich bylo 771 na 70 368 a 795 na 81 296 taktů. Osm ze 44 dvojic mělo vyšší četnost než před změnou. Počítají se dvojice různých melodických kanálů se začátky blíž než 0,04 doby a intervalem 0,75 až 1,25 půltónu. Více dvojic může zaznít v jednom taktu.

[Zvukové údaje a otisky](features.tsv) · [Poloha podle složek](summary.tsv) · [Možné střety po dvojicích](collisions.tsv)

## Dva takty bicích na takt klavíru

Druhý prototyp nechává při rychlém breakbeatu jeden pomalejší takt klavíru proběhnout současně se dvěma takty bicích. První pokus nastavil poměr temp, ale producent pak přepsal bicí zpět na jediný takt. V dalším pokusu dostala přednost dvojice skutečně zahraných taktů. Zároveň při téměř stejných vahách stylů zůstává stejné rozdělení hráčů, aby při pohybu posuvníku kolem středu nepřeskakovali.

- Na [24 dalších zadáních](double-time.tsv) pro každou kombinaci šesti partnerů a sedmi podílů ragtimu vyšel u drum & bass s 75 % ragtimu průměr 86,82 BPM pro klavír a dvojnásobek pro bicí. Čtyři výrazné úhozy virblu mezi dobami se potkaly v 1 671 z 1 776 hlavních taktů. Při testu je minimální síla 0,36 a tolerance polohy 0,065 doby. [RC4](original.tsv) měla v této kombinaci průměr 169,48 BPM pro všechny. V ní hrál basu taneční styl.
- Ve [stejných pěti zvukových zkouškách](dnb.tsv) se změnila poloha z 0,412 v RC4 přes 0,716 s pomalejšími bicími na 0,557 s dvojitým tempem. U všech pěti nových ukázek měl zvuk blíž k ragtimu a samotný rytmus blíž k drum & bass. [Hodnoty a otisky](dnb-features.tsv).
- V dřívějším prototypu při přechodu přes polovinu přeskakovalo obsazení. Po opravě prošly čtyři skupiny nativních testů včetně 11 175 dvojic při přechodu z 49/51 na 51/49. Největší rozdíl BPM na tomto konkrétním přechodu byl 2,01 %. U 20 znovu vytvořených úseků s 75 % ragtimu sedí otisky zvuku i not s příslušnou variantou. Mimo střed se forma a rozdělení partů stále mění skokem. U 80 % ragtimu v testu ztrácí všech šest partnerů bicí a klavír nemá plný doprovod levé ruky.
- [Orientační náročnost před úpravou přechodu přes střed](power.tsv) byla na 20 dvojicích při 75 % ragtimu 20,64 ms CPU za sekundu u RC4 a 17,70 u pokusu. Změnilo se tempo i místo, do kterého se přehrávač za 24 sekund dostane. Výsledek proto nelze přenést na ostatní směsi nebo na baterii telefonu.
