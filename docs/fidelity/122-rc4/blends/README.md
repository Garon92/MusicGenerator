# Když spolu hrají dva styly

[Poslech v pěti poměrech](https://garon.cz/musicgenerator/poslech/mix-122/) · [Měření ze zvuku](audible/README.md) · [Pokus s levou rukou](stride/README.md) · [Počet společných taktů](styles.tsv) · [Přehled 50/50](overview.md) · [Poměry 25/75, 50/50 a 75/25](ratios/README.md) · [Pokus s harmonií](harmony/README.md)

Změna mezi RC3 a RC4 míří na jeden problém ve společné harmonii. Když ve 4/4 doprovod nebo drženou plochu hraje druhý styl, nedostane už vysoký tón otevřené struny zapsaný do všech akordických hlasů nad sníženým druhým stupněm. Melodický postup, ostatní septimy a vlastní hra flamenca v 6/8 zůstávají. Volbu varianty popisuje [srovnání tří postupů](harmony/README.md). Stejný průběh má i konečná verze, kterou jsme ověřili samostatným překladem všech zdrojů. V obou sadách po 1 788 skladbách se shodují výpisy sond před začleněním úpravy s výpisy po začlenění do sestavení.

## Jak často se výsledek mění

- V [prvním průchodu](pairs-scan.tsv) s jedním zadáním na každou z 11 175 dvojic se změnilo 53 měření. Ve [dvanácti opakováních](pairs-repeat.tsv) s jinými zadáními pro 1 022 párů a klavír s popem se změnilo 607 z 12 276 měření. Ve všech případech bylo součástí směsi flamenco. Rozdíl ve dvaceti sledovaných hodnotách je užší kritérium než rozdíl v zápisu všech not.
- Přes všechna zadání první sady ubylo půltónů z 22 268 na 22 134 a přibylo těsných nízkých intervalů z 20 988 na 21 008. V opakování se sledovanými styly ubylo půltónů z 19 548 na 17 894 a nízkých intervalů ze 16 003 na 15 774. Ve třetí sadě samotných dvojic s flamencem počet nízkých intervalů vzrostl. **U této změny se opakuje pokles půltónů, přínos v basové poloze zůstává nejistý.** Zvlášť vhodné k poslechu jsou EDM, salsa a trip hop s flamencem.
- U klavíru s popem zůstal shodný [výstup harmonie, not i zvuku](audio.tsv) pro celé první zadání v délce 300 s při 48 kHz. Shodují se také všechna měření zbývajících dvanácti skladeb. Při polovičním a větším podílu sólového klavíru hraje jeden klavírista. Pop určuje harmonii a stavbu. Při čtvrtinovém podílu klavíru už má vlastní doprovod i pop.
- V [samostatné zkoušce 3 600 skladeb](ratios/README.md) měla všechna zadání společného 6/8 se dvěma styly shodný zápis. Při 25 % flamenca měl jeho hráč průměrně 51,71 % nástupů, při 75 % měl 59,35 %. Poměr je vstupem do rozhodování o rolích a skladbě. Počet krátkých tlesknutí neměří hlasitost ani to, který styl posluchač rozpozná.

## Jak ověřit výsledek

Přepínač na webu vybírá mezi pěti samostatně složenými skladbami, včetně obou sól. Každá dvojice má jedno společné výchozí číslo a automaticky zvolené tempo. [Sestavení ukázek](../../../../tools/fidelity/mixtures/build.py) porovnává úseky se stejnou funkcí ve skladbě, v osmé sekundě začíná refrén nebo drop. [Kontrola](../../../../tools/fidelity/mixtures/check.cjs) zkouší každou nahrávku i ovládání dotykem. Výchozí indexy jsou 4401 až 4406. Jiná výchozí čísla mohou vést k jinému obsazení. Výběr šesti dvojic nereprezentuje všechny kombinace a žádný z těchto testů nedokládá srozumitelnost směsí tří nebo více žánrů.

```sh
python3 tools/fidelity/blend122versions.py --version 4 "$RC3" "$RC4" "$WORK/rovne-vahy"
python3 tools/fidelity/ratios122.py "$RC3" "$RC4" "$WORK/pomery"
python3 tools/fidelity/mixtures/build.py --build "$RC4" --out "$WORK/mix.html"
```

[Otisky sestavení](versions.tsv) · [Výsledky včetně jmenovatelů](summary.tsv)
