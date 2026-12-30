# Licence zvuků, písem a knihoven

Zdrojový kód aplikace je pod licencí [MIT](../LICENSE). Webový přehrávač používá stejné nahrávky a písma jako aplikace pro Android. Soubory v `docs/player/bank/` jsou kopií odpovídajících nástrojů v APK.

## Nahrané nástroje

Nahrané zvuky v `app/src/main/assets/bank/*.mgi` vycházejí z níže uvedených sad. Při přípravě jsme vybrané tóny
sestříhali, doladili, hlasitostně vyrovnali a uložili ve formátu Ogg Vorbis. U držených tónů jsme vytvořili
smyčky. U klavíru jsme časově srovnali různě silné úhozy, spojili zvuk návratu kláves s dozněním strun
a zvlášť uložili jejich rezonanci. U kytar, baskytary a akordeonu jsme oddělili zvuky uvolnění tónu.
U vybraných bubnů jsme smíchali nahrávky z několika mikrofonů.

Výběr nahrávek popisuje [seznam zdrojů](../tools/samples/manifest.py). Úpravy provádějí
[příprava banky](../tools/samples/build_bank.py), [zpracování strun](../tools/samples/plucked.py)
a [doladění tónů](../tools/samples/tune_bank.py).

| Sada | Autor | Licence |
| --- | --- | --- |
| [Salamander Grand Piano V3](https://github.com/sfzinstruments/SalamanderGrandPiano) | Alexander Holm | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) |
| [jRhodes3c / jRhodes3d](https://github.com/sfzinstruments/jlearman.jRhodes3d) | Jeffrey Learman | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [E-Pianos (Wurlitzer EP200)](https://github.com/sfzinstruments/GregSullivan.E-Pianos) | Greg Sullivan | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) |
| [MTG Solo Saxophones](https://github.com/sfzinstruments/MTG.SoloSax) | Music Technology Group, Universitat Pompeu Fabra; SFZ kinwie | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [Emilyguitar](https://github.com/sfzinstruments/karoryfer.emilyguitar), [Shinyguitar](https://github.com/sfzinstruments/karoryfer.shinyguitar), [Meatbass](https://github.com/sfzinstruments/karoryfer.meatbass), [Growlybass](https://github.com/sfzinstruments/karoryfer.growlybass), [Big Rusty Drums](https://github.com/sfzinstruments/karoryfer.big-rusty-drums), [Swirly Drums](https://github.com/sfzinstruments/karoryfer.swirly-drums), [Ganjo](https://github.com/sfzinstruments/ganjo) | Karoryfer Samples | CC0 1.0 |
| [Pastabass](https://github.com/sfzinstruments/karoryfer.pastabass) | Karoryfer Samples, spacecoyote | CC0 1.0 |
| [Bigcat Cello](https://github.com/sfzinstruments/karoryfer-bigcat.cello) | Karoryfer Samples, bigcat Instruments | CC0 1.0 |
| [Virtuosity Drums](https://github.com/sfzinstruments/virtuosity_drums) | Versilian Studios, Karoryfer Samples | CC0 1.0 |
| [Versilian Community Sample Library](https://github.com/sgossner/VCSL) | Versilian Studios a přispěvatelé | CC0 1.0 |
| [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) | Versilian Studios | CC0 1.0 |
| [Spanish Classical Guitar](https://freepats.zenvoid.org/Guitar/acoustic-guitar.html), [Button Accordion HN](https://freepats.zenvoid.org/Organ/accordion.html) | FreePats project | CC0 1.0 |
| [Steel Drum](https://github.com/sfzinstruments/jlearman.SteelDrum) | Jeffrey Learman | Unlicense |
| [Jednotlivé údery na tabla](https://github.com/sonic-pi-net/sonic-pi/blob/308b0d89a9dfd7d02c2af66319b744ef3b310a7b/etc/samples/README.md) | dio_333 přes Sonic Pi | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |

## Modelované nástroje

Tóny sitáru, tanpúry, údu, portugalské kytary a cavaquinha v bance vytváří náš
[model strun](../tools/samples/world.py) bez cizích nahrávek.

Bicí automaty, syntezátory, syntetické basy a plochy, hlasy a ruchy počítá aplikace sama.

## Hlasy

Hlasy rapperů a zpěváků v `app/src/main/assets/bank/vox_*.mgi` nepatří žádnému skutečnému člověku. Texty jsme napsali pro tuhle
aplikaci a hlasy k nim vyrobil na našem počítači model [ACE-Step 1.5](https://github.com/ace-step/ACE-Step-1.5)
(ACE Studio a StepFun, licence [MIT](https://github.com/ace-step/ACE-Step-1.5/blob/main/LICENSE)). Vybrané sloky a refrény
jsme oddělili od doprovodu, sestříhali a srovnali s dobami.

## Písma

- [Unbounded](https://github.com/googlefonts/unbounded), The Unbounded Project Authors, [SIL OFL 1.1](Unbounded-OFL.txt) (zmenšená sada znaků)
- [Manrope](https://github.com/googlefonts/manrope), The Manrope Project Authors, [SIL OFL 1.1](Manrope-OFL.txt) (zmenšená sada znaků)

## Knihovny

- [stb_vorbis](https://github.com/nothings/stb), Sean Barrett, volné dílo (public domain) nebo MIT
- [AndroidX, Jetpack Compose, Media3](https://github.com/androidx), [Kotlin](https://github.com/JetBrains/kotlin), [Guava](https://github.com/google/guava): Apache License 2.0

## Hudba

Skladby vznikají výpočtem z náhodného čísla a nastavení. V aplikaci nejsou žádné cizí melodie, smyčky ani nahrávky
skladeb. Autorům aplikace na hudbu, kterou si v ní uložíš, žádný nárok nevzniká; používej ji, jak chceš.
Prosba autorů nástrojů s licencí CC BY: když hudbu zveřejníš, uveď je.
