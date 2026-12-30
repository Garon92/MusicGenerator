# Jak vznikly hlasy

Rappeři a zpěváci v aplikaci jsou vymyšlení. Jejich hlasy jsme vyrobili předem na jednom počítači a aplikace si z nich vybírá
hotové sloky a refrény. Žádná nahrávka nepatří skutečnému člověku a nic se při tom nikam neposílá.

Texty jsou napsané pro tuhle aplikaci. Úplné zadání každé použité nahrávky, tedy text, popis hlasu, tempo i počáteční
číslo, je v [takes.json](takes.json). Kdo rapuje nebo zpívá v kterém žánru a ze kterých nahrávek se vybírá,
určuje [cast.json](cast.json).

Koho už vydaná verze zná, ten se nemění, aby uložená skladba měla pořád stejná slova. Když se někdo naučí něco nového,
jeho starý záznam v [singers.inc](../../engine/src/singers.inc) skončí generací skladatele, ve které vyšel, a nový začne
stejnými slokami a pokračuje novými. Odkud je která sloka vystřižená, si pamatuje [blocks.json](blocks.json).

## Postup

Modely, nahrávky a mezivýsledky jsou v `.local/vox`, který se do repozitáře neukládá.

1. [gen.py](gen.py) nahraje písničky ze seznamu modelem [ACE-Step 1.5](https://github.com/ace-step/ACE-Step-1.5).
   Program patří do `.local/vox/ace` a model do `.local/vox/models`.
2. [split.py](split.py) oddělí hlas a bicí od zbytku kapely programem [Demucs](https://github.com/adefossez/demucs)
   a najde doby.
3. [words.py](words.py) zapíše, co je slyšet a kdy, modelem [Whisper](https://github.com/SYSTRAN/faster-whisper).
4. [fit.py](fit.py) porovná slyšené s napsaným. Sloka, které není rozumět, se nepoužije.
5. [place.py](place.py) najde pod každou slokou první dobu a tempo bicích. U zpívaných nahrávek pak [tune.py](tune.py)
   s pomocí [chords.py](chords.py) zapíše tóninu, akordy pod zpěvem a noty, které se zpívají. Když zpěvák v pomalé písničce
   zpomalí nebo se opozdí, srovná ho zpátky na doby.
6. [pack.py](pack.py) vybere nejlepší pokus od každé sloky, uloží banky `vox_*.mgi` a zapíše je do
   [singers.inc](../../engine/src/singers.inc). Jedna písnička se může složit z několika pokusů téhož hlasu. Sloka, které by
   se useklo poslední slovo, se zkrátí na první dva verše nebo se nepoužije. Vyřadí se i ta, ve které je slyšet sprosté slovo,
   které nikdo nenapsal.
7. [level.py](level.py) změří, jak hlasitě hlas stojí před kapelou, porovná to s nahrávkami žánru a zapíše to do
   [microphones.inc](../../engine/src/microphones.inc). Zbytek dolaďuje společně s barvou hlasu
   [scenes_voice.inc](../../engine/src/scenes_voice.inc). Po větší změně basů nebo bicích je potřeba to změřit znovu.

Kroky 2 až 5 projede najednou [line.sh](line.sh).

Kdo ve skladbě vystoupí, kdy rapuje a jak mu kapela udělá místo, určuje [vocals.cpp](../../engine/src/vocals.cpp).
Kdo si vybere žánr, začne písničkou. Kolikátá skladba poslechu to je, stojí v posledních pěti bitech jejího čísla, a web
si proto po každém sestavení zapíše pořadí písniček do [songs.js](../../docs/player/songs.js).
Zpívaná píseň s sebou nese tóninu, akordy i tempo a kapela se jí drží. Akordy ale hraje po svém: v punku jako holé kvinty,
v neo-soulu s nónami. V mixu může zpěvák přijít i jako host doprostřed skladby, když mu sedí tónina a tempo.

Když se zpěvák nadechne, kapela mu odpoví. Kdo a jak, určuje [replies.cpp](../../engine/src/replies.cpp): v blues kytara, v salse
trubky, v bachatě rozložený akord, v popu ozvěna konce verše. V refrénu se k němu přidají druhé hlasy. Jsou to tytéž nahrávky
posunuté na nejbližší tón akordu nad melodií a pod ní, takže se kvůli nim nic navíc nestahuje. Kde který žánr sbor chce a jak hlasitý,
je v [singers.cpp](../../engine/src/singers.cpp).

Pro kontrolu vypíše [who.cpp](who.cpp) průběh skladby a [session.cpp](session.cpp) spočítá, za kolik skladeb se sloka vrátí.
[hear.py](hear.py) zapíše, čemu je rozumět v hotové skladbě, [agree.py](agree.py) ověří, že zpěvák ladí s kapelou,
a [timbre.py](timbre.py) porovná barvu hlasu mezi nahrávkami.
