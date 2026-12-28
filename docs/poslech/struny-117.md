# Kytary a akustické styly ve verzi 1.17

V poslechu verze 1.16 dostalo country dvakrát jako první tip reggae nebo ska. U blues zazněl dub a smooth jazz, u keltských tanců country a andský folk. U folku oba posluchači zmínili tvrdý úhoz. Dvě ukázky na styl pomohly najít slabá místa. K odhadu toho, jak často posluchači poznají žánr, by bylo třeba víc nahrávek i posluchačů.

## Jak spolu nástroje hrají

| Styl | Co sledovat u nové verze | Podklad k hráčské technice |
|---|---|---|
| Country | V běžném čtyřdobém taktu střídá kytara basový tón na první a třetí době s delším tahem přes horní struny na druhé a čtvrté. Před změnou akordu někdy místo posledního tahu zahraje krátký basový běh. Do mezer vstupuje banjo, ve vyhrávce může druhá kytara vést spodní tercii. | [Scott Nygaard o doprovodu boom-chuck](https://www.pegheadnation.com/string-school/courses/roots-and-bluegrass-rhythm-guitar/bluegrass-rhythm-basics-part-1-boom-chuck-and-g-runs/) a [Acoustic Guitar o přechodech mezi akordy](https://acousticguitar.com/bluegrass-bass-runs/) |
| Blues | Basa kráčí ve čtvrtkách. Nad ní se dlouhé a krátké osminy kytary dělí o stejný spodní tón. Na dominantě se může kvinta zvednout přes sextu k malé septimě. Sólista odpovídá na konec fráze, kytara vytahuje tón do kvinty a lehce přibarvuje malou tercii. | [Acoustic Guitar o dvojhmatech v shuffle](https://acousticguitar.com/learn-to-play-in-open-g/) |
| Keltská hudba | Melodie houslí nebo flétny spojuje přízvučné tóny v trojicích u jigu a dvojicích u reelu. Krátká horní ozdoba ubírá z délky svého tónu. Kytara drží spodní prodlevu a kvintu, takže uvolní prostřední pásmo melodii. | [Irish Traditional Music Archive o metru jigu](https://www.itma.ie/scores/pob1276_itma0290338_024/) a [McNeela o ozdobách v irské hudbě](https://blog.mcneelamusic.com/ornamentation-the-key-to-irish-musics-melodic-charm/) |
| Folk | Palec střídá basové struny. Ostatní prsty mohou hrát s ním, před další dobou nebo ji vynechat. Vršek akordu doznívá pod dalšími tóny, spodní struny se tlumí dřív. Druhá kytara ustupuje sólu. | [Prstová technika v metodice Acoustic Guitar](https://acousticguitar.com/what-is-travis-picking/) |
| Indie | Nad pohyblivými vnitřními hlasy zůstává znít společný vysoký tón, pokud to dovolují akordy. Ve čtvrtém taktu se závěr motivu zkrátí. V refrénu druhá kytara přidá široké kvinty. | [Guitar World o vybrnkávání a znějících prázdných strunách](https://www.guitarworld.com/lessons/chords/if-you-learn-one-thing-from-johnny-marr) |
| Post-rock | Tremolo čisté kytary vzejde z drženého dvojhmatu. Délka úhozů a pauz se mění se čtyřtaktovou frází, pod ní zůstává dlouhá basa. Se stupňováním přibývá druhá zkreslená kytara. | [Guitar World o souhře tremola, ozvěny a dozvuku](https://www.guitarworld.com/features/a-guide-to-ambient-guitar-channel-your-post-rock-heroes-using-delay-reverb-pedals-and-more) |
| Rock | Po sekaném riffu následuje krátká sestupná odpověď. Sólista může spojit sousední pražce levou rukou a delší tón vytáhnout z předchozího. | [Fender o příklepu a odtrhu](https://www.fender.com/articles/techniques/master-hammer-ons-and-pull-offs) |
| Punk | I na lehkou osminu jde trsátko většinou dolů. Po pauze se víc opře do struny, při opakování povolí. Konec fráze uvolní prostor bicím. | [Rozhovor s hudebníky o opakovaných úhozech dolů](https://www.guitarworld.com/artists/bands/50-years-of-the-ramones) |
| Metal | Mezi pohyblivými kvintami se vrací tlumená spodní struna. Délka úhozu i tlak dlaně se v šestnáctinových dvojicích mění a kopák sleduje útoky riffu. | [Guitar World o cvalu pravé ruky](https://www.guitarworld.com/lessons/techniques/gallop-guitar) a [tlumení dlaní](https://www.guitarworld.com/lessons/techniques/palm-muting) |

Zdroje vysvětlují techniku a stylové souvislosti. Výšky, rytmické obměny, síla, délky úhozů a volby nástrojů vznikají přímo v generátoru. Do projektu nepřibyly žádné přepisy skladeb ani cizí nahrávky.

## Kontrolní poslech a omezení

Při vývoji jsem u všech devíti stylů poslechl úseky z nových skladeb mimo původní slepý test. Následující poslech už probíhal se znalostí stylu. Časy označují polohu v exportu programu `mgen` při 44,1 kHz. K poslechu jsem použil monofonní náhledy při 22,05 kHz. Z nich nelze posoudit šířku sterea ani nejvyšší pásmo.

| Vstupní číslo skladby | Úsek | Co jsem slyšel a upravil |
|---|---|---|
| 271823 | 16–26 s ve verzi 1.16 i první úpravě | V country ustoupil krátký kovový příraz. V jigu se lépe oddělila flétna od doprovodu. V post-rocku některé řídké rozklady opakovaly stejnou strunu. Výběr další struny proto nově počítá zahrané úhozy. |
| 85329 | 51–65 s v první úpravě | V blues vyčnívala harmonika, ve folku housle a bicí. Ubral jsem jim sílu. V indie se pod zvonivou kytarou ztrácel druhý zesilovač, takže dostal v refrénu víc prostoru. |
| 45637 | 33–46 s po korekcích | Ve folku zůstala pod houslemi slyšet jednotlivá brnknutí. V punku byly patrné přerušované osminy a v metalu kratší tlumené výpady. Ostrý náběh harmoniky je v některých vyšších tónech pořád slyšet. |
| 931472 | 86–97 s po korekcích | V country jsou zřetelnější odpovědi kytar a v blues krok basy. V post-rocku v 6/8 se krátké basové tóny přetahovaly s kytarovou ozvěnou. Prodloužil jsem je přes akord a při vyvrcholení nechal druhý nástup. V dalším poslechu 106–118 s byl slyšet přechod do rychlého tremola. |

Změny tempa a obsazení mohou posunout stejný čas do odlišného místa skladby. Stejné vstupní číslo proto slouží k opakování poslechu v dané verzi. V kontrolních ukázkách jsou stále slyšet příbuzné barvy elektrických kytar, zejména při delších zkreslených tónech. Simulace příklepu potlačuje začátek vzorku, ohyb struny mění jeho výšku. Samostatnou nahrávku každého gesta generátor nemá.

Cílené testy v `engine/tests/guitars.h` a `engine/tests/picking.h` kontrolují rozsah hlasů a úhozy v pěti metrech. Ověřují například i střídání strun v post-rocku, jemné meziúdery v country, dechové či smyčcové ozdoby a odlišnou rychlost prstů a trsátka. Samotné počty not nevypovídají o věrohodnosti výsledku.

## Úpravy po druhém slepém poslechu

Oba úryvky punku dostaly v kole B první tip indie rock. U metalu zazněl punk rock a funk rock, u post-rocku dvakrát soft rock. Omezil jsem proto cvakání basy v rychlých úsecích. V metalu nyní některé kvinty zasahují pod základní tón, basa drží dvojice šestnáctin a proti rychlému kopáku může virbl přejít do polovičního tempa. Punk má vyšší výchozí tempo a víc otevřených úhozů zkreslené kytary. V post-rocku přibyla vysoká kytara s pozvolným náběhem, prodloužil se dozvuk a ztišil virbl.

U skladeb 95283 a 620415 jsem u všech tří stylů poslechl úsek 22–34 s. V metalu jdou lépe rozeznat údery kopáku od držené basy, v punku je výraznější rovný sled osmin. Post-rock působí vzdušněji, samotná klidná sloka může ještě připomínat baladu. Všechny tři styly prošly i kontrolou rozmanitosti během tří hodin generované hudby na styl.
