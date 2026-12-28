# Co má být v žánru slyšet

[Tabulka 150 poslechových profilů](../../tools/fidelity/traits.tsv) vymezuje pro každé tlačítko jednu instrumentální podobu. Sloupce popisují zamýšlený výsledek a návrh, jak ho zpochybnit. **Neobsahují výsledky poslechového testu.** V tabulce například porovnáváme určitou podobu irského reelu s jigem. Oba tance patří i do irské tradice.

## Jak číst řádek

| Pole | Otázka |
| --- | --- |
| `style`, `name`, `family` | Který žánr a český název se hodnotí? |
| `core`, `development` | Co určuje zvuk a jak se má proměňovat v čase? |
| `avoid` | Co může tento znak přehlušit? |
| `neighbor`, `contrast` | S jakou druhou volbou má smysl srovnání a kde předpokládáme rozdíl? |
| `probe`, `metric` | Co záměrně změnit a kterou veličinu při tom sledovat? |
| `scope` | Je hlavním vodítkem rytmus (`groove`), stavba (`arrangement`), barva (`timbre`), nebo je potřeba další kontext (`context`)? |

U 28 řádků s `context` je zvlášť důležité připustit překryv. Rap bez hlasu nemá text ani původní frázování slabik. Mariachi může doprovázet rancheru. Z klavírní balady nelze spolehlivě určit jazyk zpěváka. Volba souseda je pracovní hypotéza. Sama o sobě neudává, s čím posluchači žánr skutečně zaměňují.

### Co počítá automatická kontrola

[Vyhodnocení zápisu](../../tools/fidelity/measure.py) používá pro každý styl také čtyři obecnější kategorie.

| Pole | Význam hodnot |
| --- | --- |
| `lead` | Úsporné vstupy (`sparse`), krátký motiv či riff (`motif`), písňová fráze (`song`), odhalená sólová hra (`solo`). |
| `pad` | Dlouhá plocha může překážet (`avoid`), je volitelná (`possible`), nebo tvoří součást zamýšleného podkladu (`bed`). |
| `groove` | Bez potřeby soupravy (`none`), pravidelný puls (`pulse`), lomený rytmus (`broken`), čtvrťový kopák (`floor`), akcenty virblu (`backbeat`) nebo vlastní cyklus (`other`). |
| `arc` | Postupná gradace (`build`), návrat refrénu (`chorus`), rozvoj sóla (`soloist`), průběžná proměna (`continuous`) nebo kontrast oddílů (`movement`). |

Tyto kategorie slouží k hledání slabin. Samotný počet nástupů neříká, zda úder v nahrávce opravdu vynikne. Přítomnost pulsu v kategorii `other` například nedokládá správnou souhru v salse. Silnější vrchol může prospět jak festivalové skladbě, tak písni, ale nerozliší instrumentální drop od návratu zpěvného refrénu. [Nobile rozebírá i refrény s úbytkem energie](https://mtosmt.org/issues/mto.22.28.3/mto.22.28.3.nobile.html). Specifické zkoušky ve sloupcích `probe` a `metric` proto posuzujeme odděleně od automatického skóre.

### Jak citlivé jsou dílčí ukazatele

Pro každou verzi jsme použili 100 shodných počátečních čísel na styl. [Kontrolní skript](../../tools/fidelity/traits_test.py) upraví vždy jen vybraná pole souhrnu oddílu a přepočítá odpovídající dílčí ukazatel. Čísla udávají počet skladeb, kde ukazatel klesl, ze všech skladeb, na které se zkouška vztahuje. Jde o kontrolu vzorce. Žádné pozměněné nahrávky při ní nevznikají.

| Záměrná změna souhrnu | 1.20.0 | 1.21.0 |
| --- | ---: | ---: |
| Hlavní part zabere každý takt zklidnění u úsporných profilů | 1 632 / 1 723 | 1 940 / 1 940 |
| Všechny hlavní takty s lomeným rytmem dostanou čtvrťový kopák | 2 300 / 2 300 | 2 300 / 2 300 |
| Odebrání čtvrťového kopáku u profilů, kde jej čekáme | 1 800 / 1 900 | 1 900 / 1 900 |
| Plocha pod celou melodií u profilů, kde může překážet | 7 675 / 8 100 | 7 887 / 8 100 |
| Stejná úprava tam, kde plocha tvoří podklad | 0 / 1 000 | 0 / 1 000 |
| Stejná průměrná aktivita všech oddílů u písní a gradací | 7 900 / 7 900 | 7 900 / 7 900 |
| Zdvojnásobení číselného údaje BPM | 0 / 15 000 | 0 / 15 000 |
| Obrácení pořadí oddílů při zachování jejich názvů a obsahu | 0 / 15 000 | 0 / 15 000 |

První řádek zahrnuje jen skladby s oddílem zklidnění. U původního techna nepřineslo zaplnění těchto taktů v 91 ze 100 případů žádný postih navíc. Všechna tato místa už obsazoval hlavní part. U nového techna kontrola snížila hodnocení ve všech 100 případech. U původního phonku nebylo ani v jedné skladbě co odebrat z čtvrťového kopáku. Tento požadavek vychází z volby taneční podoby drift phonk.

**Pořadí částí původní ukazatel tvaru nerozlišuje.** Proto zvlášť sledujeme polohu těžiště aktivity uvnitř skladby. Po vynechání úvodu a závěru vážíme střed každého oddílu v taktech součtem čtverců síly úhozů násobených délkou tónu do 0,6 doby. Při obrácení pořadí musí odchylka od středu změnit znaménko. Tato podmínka prošla u všech 30 000 zápisů. U profilů s gradací připadlo těžiště v průměru na 54,0 % délky v původní verzi a na 54,1 % v nové verzi. U refrénových profilů se posunulo z 53,3 % na 53,8 %. Posun je malý. Pozdější těžiště samo o sobě nezaručuje lepší gradaci ani vyšší slyšitelnou hlasitost.

Pro opakování stačí dva soubory z [rozboru sekcí](../../tools/fidelity/sections.cpp). Výstup obsahuje souhrn, výsledky po žánrech a polohu těžiště podle zvoleného typu skladby.

```bash
python3 tools/fidelity/traits_test.py stara/probe.tsv nova/probe.tsv vysledky
```

## Jak vyzkoušet rozdíl naslepo

1. Vybrat různé skladby na dosud nepoužitých počátečních číslech. Vedle dvojice verzí připravit kontrolu s úpravou z `probe`. U techna třeba ponechat stejný kopák a basu, ale na osm taktů odebrat hlavní linku. Zkoušet i pasáž, kde by tato změna měla být téměř neslyšitelná.
2. Vyrovnat vnímanou hlasitost jedním zesílením pro celou skladbu. Pro barvu porovnávat stejnou část skladby. Pro gradaci pustit i přechod a návrat, případně celý kus. Samostatnou stopu použít až k hledání příčiny.
3. Promíchat verze a skrýt názvy, BPM, barvy i pořadí vydání. Nejdřív nechat posluchače popsat, co slyší. Poté nabídnout cílový žánr, souseda, oba, žádný a možnost nevím. Zvlášť zapsat přirozenost hry a preferovanou verzi. Výsledky posluchačů se zkušeností s danou hudbou uvést odděleně.
4. Zopakovat srovnání na nezávislých referencích při dostupnosti oprávněných nahrávek. Samotný číselný profil k poslechu nestačí. Když ukazatel nerozezná záměrné porušení znaku nebo reaguje hlavně na zesílení, nepoužívat ho jako doklad věrohodnosti. [Sturm ukazuje omezení přesnosti klasifikátoru](https://link.springer.com/article/10.1007/s10844-013-0250-y).

## Podklady k poslechovým hypotézám

Studie, rozhovory a ukázky výrobních postupů níže dokládají jednotlivé hudební principy. Konkrétní volba souseda, záměrné změny a váhy aplikace jsou návrhy pro tento projekt. Zdroje neudávají univerzální prahy pro všechny styly.

| Oblast | Co porovnávat a proč |
| --- | --- |
| Elektronika | Oddělit konstrukci úderu od uspořádání smyčky. [Jamaica Suk popisuje vrstvy techna](https://www.ableton.com/en/blog/download-the-live-set-of-jamaica-suks-new-track-dream-delusions/), [Toneshifterz stavbu kopáku pro hardstyle](https://www.youtube.com/watch?v=sqQ8KHHR0Zg) a [Ned Rush práci s rytmem junglu](https://www.ableton.com/en/blog/making-jungle-in-session-view-and-push/). U melodického trance sledovat také [harmonickou stavbu](https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2016.01999/full). |
| Funk a R&B | Posoudit návrat souhry na první dobu a střídání rytmických vrstev. [Bootsy Collins o první době](https://www.guitarworld.com/artists/bassists/bootsy-collins-album-of-the-year-funkateer) a [Teddy Riley o new jack swingu](https://www.songwriteruniverse.com/teddy-riley-songwriter-producer-michael-jackson-guy/). |
| Hip-hop | Odlišit [obálku a ladění basy 808](https://www.ableton.com/en/blog/808-bass-tutorials-creation-mix/) od [frázování přednesu vůči rytmu](https://mtosmt.org/issues/mto.09.15.5/mto.09.15.5.adams.php). Ověřit i [barvu a způsob vrstvení lo-fi produkce](https://www.cambridge.org/core/journals/organised-sound/article/lofi-today/73B4DDB240C2B2DC0A0E64249AB44325). |
| Afrika a Karibik | Porovnat [nezávislost rytmických hlasů u Tonyho Allena](https://www.moderndrummer.com/2011/10/tony-allen-afrobeat-innovator/) s jinými způsoby stavby rytmu. U dubu sledovat [zásahy do jednotlivých stop a jejich ozvěn](https://www.soundonsound.com/techniques/dub-mixing). |
| Jazz a blues | Měřit [souhru sólisty a kapely na době i mimo ni](https://www.nature.com/articles/s42005-022-00995-z) a [rozdíly frázování při zachování harmonické formy](https://mtosmt.org/issues/mto.12.18.3/mto.12.18.3.love.php). |
| Rock a metal | Oddělit skutečnou změnu tempa od [proměny vnímaného pulsu souhrou riffu, kopáku a činelů](https://www.mtosmt.org/issues/mto.21.27.1/mto.21.27.1.garza.php). V celku sledovat [vývoj formy v různých odnožích metalu](https://www.mtosmt.org/issues/mto.21.27.1/mto.21.27.1.hudson.php). |
| Folk a country | Při výměně sólistů kontrolovat [role hráčů bluegrassu](https://www.loc.gov/collections/songs-of-america/articles-and-essays/musical-styles/popular-songs-of-the-day/bluegrass/). U irské hudby oddělit [rytmus tance a ozdoby jednotlivého hráče](https://doi.org/10.1007/s00799-019-00267-2). |
| Latinská Amerika | Zohlednit [zkušenost se salsou při rozpoznávání clave](https://pubmed.ncbi.nlm.nih.gov/25113127/) a [souhru perkusí v sambě](https://www.frontiersin.org/journals/neuroscience/articles/10.3389/fnins.2022.779964/full). Pro odlišné role nástrojů srovnat podklady komunit k [bachatě](https://ich.unesco.org/en/decisions/14.COM/10.B.10), [merengue](https://ich.unesco.org/en/RL/bon-01162) a [mariachi](https://ich.unesco.org/en/RL/mariachi-string-music-song-and-trumpet-00575). |
| Klavír, klasika a film | Rozlišit [časování hlasů klavíru](https://pubmed.ncbi.nlm.nih.gov/8969489/), [puls a proměnlivou délku frází v minimalismu](https://stevereich.com/composition/music-for-18-musicians/), [stavbu filmového tématu](https://mtosmt.org/issues/mto.16.22.1/mto.16.22.1.richards.html) a [návaznost herních úseků](https://www.mtosmt.org/ojs/index.php/mto/article/view/492). |
| Pop | Při přechodu mezi oddíly porovnat změnu obsazení i bez změny harmonie. [Schwitzgebel o proměnách textury v popu](https://www.mtosmt.org/issues/mto.25.31.1/mto.25.31.1.schwitzgebel.html) a [studie formy tanečního K-popu](https://scholar.kyobobook.co.kr/article/detail/4040051329361). |
| Asie a další tradice | Odlišit [indickou filmovou píseň s instrumentálními mezihrami](https://mtosmt.org/issues/mto.26.32.4/mto.26.32.4.kulothparan_temperley.html) od [klasické severoindické hry](https://mtosmt.org/issues/mto.17.23.3/mto.17.23.3.clarke.html). Sledovat i [souhru rytmu a ozdob v arabské hudbě](https://www.maqamworld.com/en/iqaa.php), [turecké rytmické cykly](https://dergipark.org.tr/tr/pub/ahenk/article/516636), [hru na gendang v dangdutu](https://jurnal.isi-ska.ac.id/index.php/dewaruci/article/download/2533/2340) a [portugalskou kytaru ve fadu](https://ich.unesco.org/en/RL/fado-urban-popular-song-of-portugal-00563). |
