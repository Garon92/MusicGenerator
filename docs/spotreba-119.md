# Spotřeba při přehrávání ve verzi 1.19.0

Aplikace reaguje na úsporný režim Androidu automaticky. V tomto režimu nechá pozadí nehybné. Se zapnutým displejem za běžného provozu překresluje vizualizaci nejvýše dvacetkrát za sekundu. Při pauze, otevření panelu nebo skrytí přehrávače ji zastaví.

Přehrávač má stále krátkou zásobu zvuku pro rychlou odezvu na obrazovce a delší při poslechu na pozadí. Další zápis plánuje podle dostupného místa v zásobníku. Na pauzu nebo návrat na obrazovku může reagovat hned. Vlastní zámek proti uspání procesoru drží jen při rozběhu, nejvýš 30 sekund. Po rozběhu přenechá správu napájení zvukovému systému Androidu.

## Měření na emulátoru Androidu 16

Na stejném emulátoru a se stejnou uloženou skladbou Misty summer (60 % synthwave, 40 % deep house) jsme porovnali dvě ladicí sestavení 1.19.0 před úpravami spotřeby a po nich. Každé měření začalo přehráním skladby od začátku. Po ustálení následovalo přibližně 30 sekund na obrazovce přehrávače, 30 sekund se zhasnutým displejem a 15 sekund v pauze se zapnutým displejem. Rozběh ani přechody se nepočítají. Tabulka uvádí oba průchody každého sestavení.

| Měření | Před úpravou | Po úpravě |
| --- | ---: | ---: |
| Dobrovolná přepnutí zvukového vlákna za sekundu při zapnutém displeji | 112,35 a 112,95 | 14,30 a 14,05 |
| Totéž se zhasnutým displejem | 2,66 a 2,73 | 2,13 a 2,06 |
| Čas CPU celé aplikace za 30 s s displejem | 36,99 a 37,39 s | 32,46 a 21,24 s |
| Čas CPU celé aplikace za 30 s bez displeje | 1,01 a 1,32 s | 0,61 a 0,83 s |
| Další snímky v pauze za 15 s | 322 a 280 | 0 a 0 |
| Vlastní zámek proti uspání během poslechu | držený v obou případech | uvolněný v obou případech |

Počty přepnutí vycházejí z rozdílu čítače `voluntary_ctxt_switches` zvukového vlákna `music` v `/proc`, snímky z `dumpsys gfxinfo`, čas CPU ze součtu uživatelského a systémového času procesu. Vlastní zámek jsme ověřili v `dumpsys power`. Podle zatížení hostitelského počítače se mění i výkon emulátoru. Tyto hodnoty ukazují, kolik práce program vykonal. Změnu odběru v mAh nebo výdrže konkrétního telefonu z nich nelze určit.

## Čas procesoru pro zvuk

Filtry počítají levý i pravý kanál společně. U tichého kanálu se vynechá další zpracování až po doběhnutí filtrů a jen tehdy, když v něm nemůže znít dozvuk nebo pokračovat změna fáze či komprese. Vzorkovací frekvence, stereo, počet hlasů i kvalita nástrojů zůstaly zachované.

U každého zadání jsme třikrát vygenerovali 55 sekund zvuku na stejném Macu s čipem Apple Silicon. Použili jsme lokální sestavení Release, program `mgen`, výchozí číslo 41865 a střídali pořadí sestavení. Tabulka uvádí mediány uživatelského času procesoru v sekundách. Všech šest souborů WAV bylo před optimalizací a po ní bitově shodných.

| Zadání | Před úpravou | Po úpravě |
| --- | ---: | ---: |
| Techno | 0,892 | 0,756 |
| Metal | 3,073 | 2,650 |
| Drum & bass | 1,045 | 0,924 |
| Klavír a pop v poměru 50 ku 50 | 1,379 | 1,276 |
| Synthwave a deep house v poměru 60 ku 40 | 1,154 | 1,037 |
| Techno, filmová hudba a metal v poměru 55 ku 25 ku 20 | 2,170 | 1,952 |
| Součet mediánů | 9,713 | 8,594 |

Pro toto měření znamená rozdíl o 11,5 % méně procesorového času. Reálný odběr telefonu závisí také na displeji, výstupním zařízení, čipu a skladbě.
