# Poslech komorní, orchestrální a klavírní hudby

U každého stylu jsem porovnal seedy **7 a 28** v generacích 10 a 11. V nástroji `mgen` jsem vyrenderoval prvních 44 sekund při 48 kHz s výchozím nastavením. Poslouchal jsem výřezy ze začátku tématu a podle délky i z jeho návratu. Po úpravě hlasů jsem srovnání zopakoval. Poslechové výřezy mají vyrovnanou špičku, takže z nich lze posoudit hlavně poměry nástrojů uvnitř skladby.

| Styl | Poslech a úprava |
| --- | --- |
| Klasická hudba | U 7 hrály dlouhé smyčce pod každým krátkým tahem. U 28 zakrývaly klavír. Zmenšil jsem obsazení, přidal odpovědi v pauzách a po prvním poslechu ubral ostrost houslové melodie změnou síly tahu. Ve třídobém taktu je slyšet lehký akord na druhou a třetí dobu, ve čtyřdobém se rozkládá zdola přes nejvyšší tón k prostřednímu. |
| Filmová hudba | U 7 nastupovalo příliš mnoho skupin současně. U 28 o pozornost soupeřil sólový a hluboký rejstřík. Krátké tóny smyčců teď přibývají po vrstvách. Žestě často odpovídají až za začátkem tématu. V návratu se připojí horní oktáva a výraznější bicí. |
| Sólový klavír | Původní verze už měla dvě čitelné ruce, zejména v 6/8 u 7. Při dlouhých tónech v návratu u 28 zůstávala mezi rukama mezera. Přidal jsem pod melodii občasný tišší tón, který zaznívá také v levé ruce v jiné oktávě. Hráč ho pustí před další harmonií. Tíha fráze vrcholí uprostřed čtyřtaktí. |
| Baroko | U 7 byla ostrá souhra cembala a houslí, u 28 přes ně ještě držely varhany. Bas teď vede violoncello nebo fagot společně s klávesami. Po prvním pokusu jsem pravidelné akordy cembala vystřídal s pohyblivějším horním hlasem. Na delší tón před závěrem fráze může přijít krátká ozdoba. |
| Minimalismus | U 7 původně překrývalo ostinato violoncello, u 28 ho přebíjela zvonkohra. V popředí je nyní opakovaný motiv klavíru nebo marimby. Po dvou taktech přibude v motivu jeden úhoz. Druhý hráč může pokračovat v původním cyklu mezi útoky prvního. V sedmiosminovém taktu u 7 je posouvání důrazu zvlášť slyšet. |

Samostatný test `testRecital()` prošel 3 500 takty v metrech 3/4, 4/4, 5/4, 6/8 a 7/8. Hlídá mimo jiné rozsahy obou rukou, souhru basu a kláves i prokládání opakovaných motivů. Test neměří historickou věrnost. U komorních smyčců je při častých výměnách směru smyku stále znát opakování nahraných nástupů.

## Hudební podklady

Pro klasickou sazbu jsem vyšel z [výkladu melodie, rozloženého doprovodu a frází na UC Berkeley](https://atdpsites.berkeley.edu/wlau/classic.html). K rozdělení rukou u klavíru jsem použil [výklad Open University](https://www.open.edu/openlearn/history-the-arts/music/an-introduction-music-theory/content-section-8.3). Výběr vnitřních tónů a jejich síla jsou vlastní řešení pro zdejší generátor.

Princip společného basu a klávesového doprovodu popisuje [Columbia University](https://ccnmtl.columbia.edu/projects/sonicg/terms/basso_continuo.html). Způsob nasazení krátkého trylku vychází z [výkladu Rosse W. Duffina na Case Western Reserve University](https://casfaculty.case.edu/ross-duffin/muhi-ornamentation-i-agrements/muhi-3441-baroque-ornamentation-cadences-trills/).

Pro orchestrální barvy jsem použil [výklad rejstříků a instrumentace z Berklee](https://online.berklee.edu/takenote/orchestration-how-to-write-for-an-orchestra/). Postupné prodlužování motivu vychází z [výkladu aditivního minimalismu na University of Puget Sound](https://musictheory.pugetsound.edu/mt21c/AdditiveMinimalism.html). Použil jsem principy, konkrétní rytmy a tóny vytváří aplikace.
