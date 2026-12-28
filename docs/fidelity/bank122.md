# Co se změnilo v nahrávkách a syntéze nástrojů

Při těchto úpravách zůstávají soubory banky stejné. Mění se výběr a zpracování nahraných úhozů, přechody mezi nimi a tvorba elektronických bicích při načítání. Testy níže sledují konkrétní zvukové projevy. Samy neměří věrohodnost celého žánru.

## Smyčce a dechy

Jediný čas nástupu pro celý nástroj byl příliš hrubý. U jednotlivých nahrávek spiccata ležel 10. a 90. percentil nástupu na 35 a 90 ms. U flétny to bylo 36 a 114 ms po zaokrouhlení. Vstupní rozbor hledal první úsek o délce přibližně 5 ms, jehož efektivní amplituda přesáhla polovinu nejsilnějšího takového úseku během prvních 300 ms. U velmi krátkých not tak někdy zanikl i samotný začátek tónu.

[Načítání banky](../../engine/src/bank.cpp) nově porovnává u pomalejších nástupů dvě sousední okna. První musí mít nejméně 20 % a druhé 12 % maximálního výkonu. To snižuje citlivost na jediné krátké lupnutí. [Přehrávač](../../engine/src/voice.cpp) zohlední změnu rychlosti při přeladění a přeskočí maximálně 68 ms přebytečného úvodu původní nahrávky. Čas předepsaného konce tónu se nemění. Detaily přirozeného nasazení mají své místo i při stejné dynamice, jak popisuje [Knut Guettler ve studii o nástupu smyčce](https://knutsacoustics.com/files/Starting-transients-Guettler.pdf).

U dlouhého zesílení nebo zeslabení sekce smyčců a žesťů může tón plynule přejít mezi dvěma skutečně nahranými dynamikami. Druhá nahrávka běží od stejného okamžiku i během tiché části, takže během tónu nevznikne další nasazení. U sólistů se tento nový přechod nepoužívá, aby sólový part nezačal připomínat dvojici hráčů.

## Kytary a basa

Tlak dlaně na strunu nyní mění rychlost útlumu i barvu elektrické kytary. Po krátkém kontaktu trsátka rychle zmizí vyšší harmonické. Délka klesá s přítlakem a při velmi silném úhozu se výška nejprve mírně zvedne. Vycházíme z [měření pravé ruky kytaristy](https://www.nime.org/proceedings/2012/nime2012_213.pdf) a [rozboru úbytku vyšších složek](https://nime.org/proceedings/2008/nime2008_053.pdf). Přesná nastavení filtrů a obálek jsme zvolili pro naši banku. Rytmické kytary pro metal mají také silnější buzení zesilovače, menší zdvih spodních středů u těžšího aparátu a více výšek za simulací reproboxu.

Basa hraná trsátkem stále vychází z nahrávky prstové hry. Krátké zvýraznění vyšších složek prvních 50 ms zohledňuje sílu úhozu a vazbu. V dalších fázích tónu tento efekt odezní. Volba časového úseku souvisí s [výzkumem rozdílů mezi basovými technikami](https://www.idmt.fraunhofer.de/content/dam/idmt/documents/IL/Personal%20Websites/Schuller/publications/2010_ICASSP_PluckingStyles_05495945.pdf). U nylonové kytary a cembala se mění barva úhozu i v rámci jejich jediné nahrané dynamiky.

## Bicí

U rockové soupravy se samostatně tvaruje krátký nástup kopáku, paličky a tomů, podobně jako při [úpravě začátku úderů v mixu](https://www.ableton.com/en/live-manual/11/live-audio-effect-reference/). Po prvotním nárazu vystoupí tělo virblu a otevřené činely. Sešlápnutí pedálu může stále přerušit jejich dozvuk. U elektronického kopáku přibyla krátká rezonance navázaná na pohyb blány. U drum & bass se posílilo pásmo úhozu paličky a zeslabil šum struníku. Tyto elektronické úhozy se připraví předem při načítání soupravy.

Pro každou sadu jsme v obou verzích připravili 12 variant a porovnali prvních 20 ms samostatného úderu. V poměru k celkové energii téže části úhozu se pásmo 900–2 000 Hz posunulo u kopáku techna o +2,98 dB a u kopáku drum & bass o +3,07 dB. U virblu drum & bass jsme naměřili +1,98 dB. Podíl pásma 25–400 Hz se u žádného z těchto tří úderů nezmenšil o víc než 0,18 dB. V celém mixu záleží i na tom, které nástroje ve stejné chvíli hrají.

Při této zkoušce funkce `renderKit` vytvořila sady `warehouse` a `breaks` s počátečními čísly 1 až 12. Pro každý zvuk jsme použili první úhoz při dynamice 115, čísla tónů 36 a 38. Z prvních 882 vzorků při 44,1 kHz jsme bez váhování spočítali jednostranné Fourierovo spektrum. Sečetli jsme druhé mocniny amplitud od dolní hranice pásma včetně až po horní hranici bez ní a výsledek vydělili součtem přes celé spektrum. Průměrovali jsme hodnoty po převodu na dB. Srovnáváme kandidáta 1.22.0-rc.1 s verzí 1.21.0.

## Jak úpravy ověřit

[Test skutečných vzorků](../../engine/tests/bank122.h) pracuje při 44,1 i 48 kHz. Porovnává stejné nahrávky při různých nastaveních. Při zkoušce spiccata všech sedm opožděných nástupů v běžném rozsahu zesílilo během prvních 75 ms alespoň o čtvrtinu v efektivní amplitudě. U sekce smyčců test ztlumí slabší nahranou vrstvu a ověří rozdíl na začátku i shodný konec crescenda. U basy a kopáku sleduje poměr efektivní amplitudy první diference signálu k efektivní amplitudě původního signálu. Tato jednoduchá míra je citlivá na rychlé změny ve zvuku.

```sh
cmake -S engine -B build-engine -DCMAKE_BUILD_TYPE=Release
cmake --build build-engine --parallel
build-engine/mgtest app/src/main/assets/bank data
build-engine/mgtest app/src/main/assets/bank sound
```

U monofonních nahrávek se interpolace, filtrování a obálka počítají jen jednou. Rozdělení do levého a pravého kanálu včetně panoramy přichází až nakonec. Stereofonní nahrávky nadále používají samostatný signál každého mikrofonu. O spotřebě celého generátoru musí rozhodnout měření kompletních skladeb.
