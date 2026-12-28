# Poslech naslepo na počítači

Připrav dvě lokální sestavení `mgen` a odpovídající složky se zvukovými bankami. Skript volá jen místní generátor. Vyžaduje Python s NumPy, SoundFile včetně zápisu MP3 a pyloudnorm. Ověřeno na NumPy 2.5.5, SoundFile 0.14.0 a pyloudnorm 0.2.0.

```sh
OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1 python3 tools/fidelity/blind/build.py \
  --base .local/121/base/mgen --bank .local/121/base/bank \
  --candidate .local/engine121/mgen --candidate-bank app/src/main/assets/bank \
  --labels 1.20.0 1.21.0 --jobs 2 --out .local/121/listen
```

- Otevři `.local/121/listen/index.html` v prohlížeči. Celou složku můžeš přenést i na druhý počítač. K poslechu stačí HTML a jeho podsložka `zvuk`. Žádný server ani přístup na internet.
- Použitím `--base-only` bez přepínače `--candidate` předem uložíš původní úryvky do sousední složky `listen-cache`. Jiný program nebo jiná banka vyvolají nový výpočet. Pro kontrolní vzorek lze přidat `--styles techno dnb jungle` a zvolit jinou výstupní složku. Každé sestavení stránky má nové pořadí a vlastní místo pro odpovědi.
- Z každého stylu vznikne jedna dvojice. Počáteční číslo i začátek úryvku jsou odvozené od ID žánru nezávisle na skladbě. Oba generátory hrají od začátku a až poté se vystřihne 16 s od 13., 17. nebo 21. taktu. Po úpravě formy nebo tempa tak mohou zaznít různé části. V každém úryvku je jeden konstantní zisk pro shodu hlasitostí. Skript po dekódování MP3 kontroluje délku, špičku a rozdíl hlasitostí do 0,2 LU.
- Žánr a příslušnost k verzi jsou v přehrávači skryté. Odemknou se po třech sekundách přehrané délky na obou stranách. Přepnutím za hry zachováš časovou pozici. Samostatné tipy na oba žánry i společný hlas můžeš vynechat. Odhalením se odpověď uzavře. Správný tip vychází z českého názvu bez ohledu na mezery, interpunkci a diakritiku. Přípustné jsou i běžné zkratky DnB, RnB a UKG. Do celkových výsledků se započítají jen odhalené dvojice.
- Tlačítko **Uložit výsledky** exportuje odpovědi jako JSON. Pokud prohlížeč pro místní soubory nepovolí úložiště, stránka na to upozorní a odpovědi zůstanou v paměti do jejího zavření. Kód stránky obsahuje také klíč k odpovědím. Jde o osobní test, u kterého jde zaslepení obejít. Výsledky nelze vydávat za nezávislou posluchačskou studii.

Při opakovaném sestavení použij prázdnou cílovou složku, aby v ní nezůstaly starší zvukové soubory.
