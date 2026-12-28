# Soukromá příprava nahrávek pro slepý poslech

Použij jen vlastní nebo výslovně povolené nahrávky. Oprávnění musí zahrnovat přípravu ukázky, převod a přehrání účastníkům soukromého testu. Doklady si uschovej mimo projekt. Kontrola ověřuje vyplněné potvrzení, původ a správnost žánru musí posoudit člověk. Nástroj pracuje místně. Manifest, zvuk, kódy a záznamy o přípravě nepatří na web ani do repozitáře.

## Seznam

Do soukromé složky se zdroji ulož `manifest.tsv` v UTF-8. Pole odděl skutečnými tabulátory. Příklad pro jeden styl lze spustit s `--pilot`.

```tsv
style	round	artist_id	path	offset_s	authorized
pop	0	a017	zvuk/01.flac	36.5	yes
pop	1	b025	zvuk/02.aiff	0	yes
```

- Pro každý [kód stylu](../traits.tsv) vyber dva různé interprety, jednoho pro kolo 0 a druhého pro kolo 1. Úplná sada má 300 řádků bez hlavičky. Tentýž interpret má vždy stejný anonymní kód tvořený malými písmeny bez diakritiky, číslicemi, tečkou, pomlčkou či podtržítkem. Kód začíná číslicí nebo písmenem a má nejvýše 64 znaků.
- Cestu zadej vůči složce manifestu, bez symbolických odkazů a bez `..`. Podporované jsou FLAC a nekomprimované PCM či plovoucí desetinné vzorky ve WAV, AIFF nebo CAF, mono či stereo při 8 až 384 kHz. Potřebuješ Python s NumPy, SciPy, SoundFile a pyloudnorm.
- V `offset_s` uveď začátek v sekundách s desetinnou tečkou. Od něj musí zbývat alespoň 56 s. Vyber srovnatelnou, reprezentativní část skladby před zahájením sběru. Příprava převede 56 s na stereo 48 kHz, u mona zkopíruje jediný kanál do obou. Hlasitost následně srovná `clips.py`.
- `authorized` vyplň přesně `yes` jen při ověřeném oprávnění k danému použití. Projektové číselné profily samy žádnou nahrávku ani souhlas neposkytují.

## Spuštění z kořene projektu

```sh
umask 077
P=tools/fidelity/panel
M="$HOME/soukrome/manifest.tsv"
REF="$HOME/soukrome/kontroly"
python "$P/prepare_references.py" "$M"
python "$P/prepare_references.py" "$M" --out "$REF"
```

První příkaz načte a ověří všechna vybraná místa bez zápisu zvuku. Druhý zopakuje kontrolu a uloží soubory do nové složky. Připrav si asi 6,5 GB volného prostoru. Existující složku nástroj odmítne. Pro malý pokus přidej k oběma příkazům `--pilot`. I v pilotu musí každý zařazený styl začínat kolem 0.

Pokračuj až po úspěšném dokončení. V kořeni výstupu musí být `PREPARED.json` s počty 150 a 150, u pokusu `PILOT.json`. Soukromý záznam obsahuje otisk seznamu, zdrojů a převedených vzorků. Neobsahuje názvy souborů ani kódy interpretů. V podsložkách stylů jsou dvojice `0.wav` a `0.artist`, případně `1.wav` a `1.artist`. Obsah po přípravě neměň.

Kontrola odmítne opakované zdrojové soubory i přesnou shodu připravených zvukových vzorků napříč seznamem. Jiné vydání, změnu hlasitosti, různé výřezy z odlišně uložených kopií nebo dva kódy téhož interpreta nemusí poznat. Před poslechem ověř nezávislost výběru a přehraj kontrolní úryvky.

S úplnou sadou pokračuj podle [postupu pro obě kola slepého poslechu](../../../docs/fidelity/122-rc4/poslech.md). Program `full_study.py` dostane složku `$REF` a nejdřív s volbou `--check-only` prověří všech 300 kontrol. Pilot odmítne. Pro úplnou studii připrav z celého seznamu novou složku bez volby `--pilot`. Následné vytvoření dvou dotazníků a 900 ukázek vyžaduje další prostor pro zvuk a mezipaměť. Obě kola zůstanou soukromá.
