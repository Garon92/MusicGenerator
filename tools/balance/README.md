# Vyvážení kapely z několika žánrů

V mixu sedí v jedné kapele hráči, kteří jsou doma každý v jinak hlasité hudbě. Aby kytary z metalu nepřehlušily klavír,
[skladatel](../../engine/src/together.cpp) potřebuje dopředu vědět, jak bude kdo slyšet.

- [`balance.inc`](../../engine/src/balance.inc): jak hlasitá je v každém žánru celá kapela, její bicí, basa, doprovod, melodie a zpěv.
- [`instruments.inc`](../../engine/src/instruments.inc): jak hlasitý je který nástroj, když se odečte, jak silně, jak často a jak dlouho hraje.

Obojí je změřené na našich vlastních skladbách, dvou od každého ze 150 žánrů, v LUFS podle ITU-R BS.1770 a před automatickým vyrovnáním hlasitosti.
Bicí a basa hrají v mixu tak silně jako doma. Doprovod všech žánrů se dohromady srovná na ten, kterému na něm nejvíc záleží, a každý v něm dostane místo podle svého podílu.

## Jak to zopakovat

Potřebuješ překladač C++20, CMake a Python s NumPy. Po změně nástrojů nebo hlasitosti žánrů spusť z kořene repozitáře:

```bash
tools/balance/build.sh .local/balance
```

```bash
TABLE=1 .local/balance/stem app/src/main/assets/bank 24 5-6 $(tail -n +2 tools/fidelity/traits.tsv | cut -f1) > .local/balance/songs.tsv
```

```bash
python3 tools/balance/tables.py .local/balance/songs.tsv
```

Bez `TABLE=1` vypíše `stem` pro každou skladbu, jak hlasité jsou v ní bicí, basa, doprovod, melodie a hlas jednotlivých žánrů.
Písmeno `a` je žánr, který skladbu napsal, `b` a `c` jsou ti, kdo s ním hrají. Hvězdička znamená, že hráč zní míň než v polovině skladby.

```bash
.local/balance/stem app/src/main/assets/bank 60 1-3 metal:55,rap:45
```
