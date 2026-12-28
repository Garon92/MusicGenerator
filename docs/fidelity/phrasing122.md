# Jak se mění mezi nástroji hlavní hlas

## Co má být slyšet

| Styl | Čeho si při poslechu všimnout | Hudební východisko |
|---|---|---|
| Nu metal | Kytara, basa a kopák vyslovují stejný rytmus. Tlumené úhozy střídají otevřené kvinty. První čtyři takty refrénu patří nízkému riffu, jedna kytara mu pak může dva takty odpovědět. | [Garza, rytmické vazby kytary a bicích v metalu](https://mtosmt.org/issues/mto.21.27.1/mto.21.27.1.garza.php) |
| Pop a popová balada | Krátké slabiky ve sloce využívají opakovaný tón. V odpovědi refrénu se důležitý tón může protáhnout. V baladě se vrací malý buben na druhou a čtvrtou dobu. | [Berklee, vztah rytmu melodie a kontrastu částí](https://online.berklee.edu/takenote/four-critical-listening-tips-for-songwriters/) |
| Klasicismus | Čtvrtý takt zůstává otevřený na dominantě. V sedmém se nad stejným basem vystřídají kadencový kvartsextakord a dominantní septakord. Osmý přinese tóniku. | [University of Puget Sound, perioda a síla kadencí](https://musictheory.pugetsound.edu/mt21c/PeriodForm.html) |
| Baroko | Motiv se vrací se stejným rytmem a diatonicky posunutými intervaly. Některé návraty obrátí směr melodie. V závěru fráze přijde dominantní septakord a tónika. | [Open Music Theory, pravidla sekvence](https://viva.pressbooks.pub/openmusictheory/chapter/chromatic-sequences/) |
| Fado a bachata | Ve sloce dostane horní kytara na odpověď celý takt. Ve fadu začíná později a tóny nechá doznít. V bachatě nastupuje hned a doprovodné struny se tlumí. | UNESCO popisuje nástrojové obsazení [fada](https://ich.unesco.org/en/RL/fado-urban-popular-song-of-portugal-00563) a [bachaty](https://ich.unesco.org/en/decisions/14.COM/10.B.10). |

Konkrétní rytmy, trvání a umístění odpovědí jsou autorská rozhodnutí generátoru. Zdroje vysvětlují principy. Instrumentální melodie má ve zpívaných stylech pořád zastoupit lidský hlas a chybí jí text i frázování skutečného zpěváka.

## Co kontroluje kód

- [Motiv](../../engine/src/motif.cpp) dává čtyřnásobnou váhu rytmům dopsaným pro konkrétní žánr. Při [rozvíjení melodie](../../engine/src/parts.cpp) používají tři ze čtyř voleb v hlavních částech užší zásobu rytmů daného žánru, pokud je k dispozici. Sóla zachovávají větší výběr.
- [Harmonie](../../engine/src/compose.cpp) v automatické rockové skladbě ponechá zapsanou kvintu bez přidané tercie. [Doprovod](../../engine/src/ensemble.cpp) může přesunout jednotlivý vybrnkávaný tón na sousední akordický, pokud naráží do melodie. Zachovává celý hmat a tlumené riffy.
- [Test frázování](../../engine/tests/phrasing122.h) kontroluje v každém ze šesti stylů osm skladeb ve čtyřčtvrťovém taktu, po úpravách hráčů a aranžmá. Čte skutečné noty, nástupy a harmonické změny. U nu metalu navíc kontroluje rozestupy mezi hlavním riffem a melodickou odpovědí.
