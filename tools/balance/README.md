# Vyvážení kapely z několika žánrů

V mixu sedí v jedné kapele hráči, kteří jsou doma každý v jinak hlasité hudbě. Aby kytary z metalu nepřehlušily klavír,
[skladatel](../../engine/src/together.cpp) potřebuje dopředu vědět, jak bude kdo slyšet.

- [`balance.inc`](../../engine/src/balance.inc): jak hlasitá je v každém žánru celá kapela, její bicí, basa, doprovod, melodie a zpěv.
  Poslední číslo říká, jak silné měly bicí ve verzi 1.32. Podle něj se v mixu vybírá bubeník, proto se už nemění: uložené skladby si tak nechají toho svého.
- [`instruments.inc`](../../engine/src/instruments.inc): jak hlasitý je který nástroj, když se odečte, jak silně, jak často a jak dlouho hraje.
- [`hits.inc`](../../engine/src/hits.inc): jak silně a jak často se v každém žánru buší do bicích. Když bubeník hraje rytmus jiného žánru,
  může mít v taktu místo dvou úderů čtyři. Podle tohoto seznamu ho skladatel ztiší nebo zesílí, aby v mixu zůstal tak hlasitý jako doma.

První dva seznamy jsou změřené na našich vlastních skladbách, čtyřech od každého ze 150 žánrů, v LUFS podle ITU-R BS.1770 a před automatickým vyrovnáním hlasitosti.
Každý hráč se měří s barvou zvuku, kterou mu dává jeho žánr. Tu si v mixu nechá: mixpult má jednu pro všechny a hráč dostane rozdíl.
Bicí hrají v mixu tak silně jako doma. Když nad nimi hraje víc kapel než jedna, velký buben a basa zesílí s nimi, aby pod nimi nezůstaly tenké. Doprovod všech žánrů se dohromady srovná na ten, kterému na něm nejvíc záleží, a každý v něm dostane místo podle svého podílu.

## Jak to zopakovat

Potřebuješ překladač C++20, CMake a Python s NumPy. Po změně nástrojů nebo hlasitosti žánrů spusť z kořene repozitáře:

```bash
tools/balance/build.sh .local/balance
```

```bash
TABLE=1 .local/balance/stem app/src/main/assets/bank 24 5-8 $(tail -n +2 tools/fidelity/traits.tsv | cut -f1) > .local/balance/songs.tsv
```

```bash
python3 tools/balance/tables.py .local/balance/songs.tsv
```

Seznam `hits.inc` stačí spočítat z not:

```bash
c++ -std=c++20 -O2 -I engine/src tools/balance/hits.cpp .local/balance/engine/libengine.a -o .local/balance/hits
```

```bash
.local/balance/hits $(tail -n +2 tools/fidelity/traits.tsv | cut -f1) > engine/src/hits.inc
```

Bez `TABLE=1` vypíše `stem` pro každou skladbu, jak hlasité jsou v ní bicí, basa, doprovod, melodie a hlas jednotlivých žánrů.
Písmeno `a` je žánr, který skladbu napsal, `b` a `c` jsou ti, kdo s ním hrají. Hvězdička znamená, že hráč zní míň než v polovině skladby.

```bash
.local/balance/stem app/src/main/assets/bank 60 1-3 metal:55,rap:45
```
