# Přímé štítky pro čtyři nedostatečně pokryté styly

Jde o oddělený průzkum místních profilů. Žádné původní reference ani rozdělení tréninku a testu jsem neměnil. Nepoužil jsem hudbu, síť ani výsledky generátoru.

| Styl | Zmrazená sada přímo | Nové ověřené profily interpretů | Další kandidáti z akustických dat | Celkem při dodržení minima pro akustickou skupinu |
|---|---:|---:|---:|---:|
| Sólový klavír | 0 | 0 | 0 | 0 |
| Bollywood | 0 | 0 | 0 | 0 |
| Polka | 20 | 1 | 6 | 21 |
| Jazzová balada | 0 | 0 | 0 | 0 |

## Výběr

Platí pravidla `expand.py` a jeho tabulka `references-labels.tsv`. Štítky `classical piano`, `classical---piano`, `filmi` i průnik `jazz+pop---ballad` zůstávají zástupné. Přesné řetězce `solo piano` a `bollywood` sloužily jen k průzkumu možností dalšího sběru. U jazzové balady byl přípustný přímý štítek `jazz ballad`. V prohledaných fondech nevznikl žádný nový přímý profil těchto tří stylů. Počty výskytů v `labels.tsv` zahrnují i opakované zdroje, skladby bez přiřazeného interpreta a interprety bez skladeb. Nejsou součtem dostupných profilů.

U polky proti sobě stojí dva oddělené druhy dokladů.

- V místním archivu je nový profil Eddie Blazonczyk's Versatones z jedné skladby. Přesné ID skladby v `sparse.tsv` spojuje štítek `polka` a osm číselných charakteristik s jedinečným kreditem v `credits.full.json`. Původních 100 položek `credits.json` zůstalo v rozšířené sadě shodných. Záznam má prázdnou délku, kterou `additional_profiles` při prázdném poli povoluje. Nejde o samostatné měření z audia.
- `mb-review.tsv` zachycuje všech 26 záznamů, které splnily `expand_tags.matching` pro přesnou kladnou značku `polka`. U 16 chyběl použitelný číselný profil, jeden interpret již v sadách je a dva záznamy opakovaly identitu. U jednoho dalšího profilu uvádí archiv skladatele Johanna Strausse II, zatímco záznam MusicBrainz uvádí jiné účinkující. Proto jsem oproti prostému součtu podle `expand.py` vyžadoval navíc shodu identifikátorů interpretů. Šest záznamů v místním archivu je pouze k posouzení. Původní pravidla pro zařazení akustické skupiny vyžadují nejméně deset. Každý z šesti štítků pochází z jediného hlasu u dané značky, což není poslechová kontrola. Obzvlášť vhodné je ověřit sporné zařazení The Gravy Waltz. Název nerozhodoval o výběru.

Bez kontroly minimální velikosti akustické skupiny by šlo u polky nejvýše o 27 různých identit. Žádný ze čtyř stylů nedosahuje cíle 30. Kandidáty nelze vydávat za nový nezávislý test. Vyřazoval jsem identity z pilotu i všech referencí 1.21 a 1.22 podle `expand.identities`, včetně shod vydání, skladeb, jmen a vedoucích souborů.

[Počty a použitelnost](coverage.tsv) · [Přímé štítky](labels.tsv) · [Rozhodnutí o záznamech](mb-review.tsv) · [Kontrola kreditů](credit-search.tsv)

Výsledný archiv přikládá počty a identifikátory rozhodnutí. Jména a číselné profily kandidátů zůstaly v místních podkladech.
