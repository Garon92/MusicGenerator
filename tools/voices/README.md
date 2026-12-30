# Jak vznikly hlasy

Rappeři v aplikaci jsou vymyšlení. Jejich hlasy jsme vyrobili předem na jednom počítači a aplikace si z nich vybírá
hotové sloky a refrény. Žádná nahrávka nepatří skutečnému člověku a nic se při tom nikam neposílá.

Texty jsou napsané pro tuhle aplikaci. Úplné zadání každé použité nahrávky, tedy text, popis hlasu, tempo i počáteční
číslo, je v [takes.json](takes.json). Kdo rapuje v kterém žánru a ze kterých nahrávek se vybírá, určuje
[cast.json](cast.json).

## Postup

Modely, nahrávky a mezivýsledky jsou v `.local/vox`, který se do repozitáře neukládá.

1. [gen.py](gen.py) nahraje písničky ze seznamu modelem [ACE-Step 1.5](https://github.com/ace-step/ACE-Step-1.5).
   Program patří do `.local/vox/ace` a model do `.local/vox/models`.
2. [split.py](split.py) oddělí hlas a bicí od zbytku kapely programem [Demucs](https://github.com/adefossez/demucs)
   a najde doby.
3. [words.py](words.py) zapíše, co je slyšet a kdy, modelem [Whisper](https://github.com/SYSTRAN/faster-whisper).
4. [fit.py](fit.py) porovná slyšené s napsaným. Sloka, které není rozumět, se nepoužije.
5. [place.py](place.py) najde pod každou slokou první dobu a tempo bicích.
6. [pack.py](pack.py) vybere nejlepší pokus od každé sloky, uloží banky `vox_*.mgi` a zapíše je do
   [singers.inc](../../engine/src/singers.inc).
7. [level.py](level.py) změří, jak hlasitě hlas stojí před kapelou, a zapíše to do
   [microphones.inc](../../engine/src/microphones.inc).

Kroky 2 až 5 projede najednou [line.sh](line.sh).

Kdo ve skladbě vystoupí, kdy rapuje a jak mu kapela udělá místo, určuje [vocals.cpp](../../engine/src/vocals.cpp).
Pro kontrolu vypíše [who.cpp](who.cpp) průběh skladby a [session.cpp](session.cpp) spočítá, za kolik skladeb se sloka vrátí.
[hear.py](hear.py) zapíše, čemu je rozumět v hotové skladbě, a [timbre.py](timbre.py) porovná barvu hlasu mezi nahrávkami.
