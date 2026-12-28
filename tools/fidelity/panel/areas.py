"""One row per genre and listening dimension. Descriptors are separate from ratings."""
from pathlib import Path
import csv
from evaluate import FIELDS, WEIGHTS

LABELS = ('Rytmus a groove', 'Zvuk nástrojů', 'Harmonie a melodie', 'Produkce a mix',
          'Obsazení a hra', 'Stavba a gradace', 'Odlišitelnost')


def rows(k, s, heard, ballot):
    # Equal-sized audio subsets. A larger gap is adverse only for distance.
    # Percentages of arrangement events have no universal desirable direction.
    def audio(key):
        return [s[key+'_'+v] for v in ('old','new')]
    def notes(key):
        return [heard[key+'_'+v] for v in ('121','122')]
    comparisons = (
        ('Rytmus a tempo', '×', audio('rhythm'), 2),
        ('Spektrum celé nahrávky', '×', audio('spectrum'), 2),
        ('Tónové vlastnosti', '×', audio('tonality'), 2),
        ('Pásma a dynamika', '×', audio('production'), 2),
        ('Takty s hlavní linkou', '%', notes('leadPct'), int(heard['bodyN'])),
        ('Rozdíl v počtu partů', '', notes('partLift'), int(heard['formN'])),
        ('Rozlišení v partituře', '%', [round(float(x)*100,2) for x in audio('acc')],40))
    if int(heard['songs'])!=100 or ballot['style']!=s['style'] or s['style']!=k:
        raise ValueError('Mismatched scores and observations')
    measured = s['audio_status'] in ('selected','exploratory')
    for i,(name,field,w,metric) in enumerate(zip(LABELS,FIELDS,WEIGHTS,comparisons,strict=True)):
        description,unit,values,n = metric
        if unit=='×' and measured!=all(x!='' for x in values):
            raise ValueError('Missing or unsupported reference comparison')
        if not int(ballot['candidate_votes']) and ballot[field]!='':
            raise ValueError('A rating without votes')
        yield dict(style=k,name=s['name'],area=field,label=name,weight=w,observation=description,
                   unit=unit,songs=n if all(x!='' for x in values) else 0,
                   v121=values[0],rc4=values[1],votes=ballot['candidate_votes'],
                   listening=ballot[field],listening_balanced=ballot['balanced_'+field])


def write(result,records):
    if len(records)!=1050 or len({(r['style'],r['area']) for r in records})!=1050:
        raise ValueError('Incomplete catalogue')
    with (Path(result)/'areas.tsv').open('w',encoding='utf-8',newline='') as f:
        out=csv.DictWriter(f, fieldnames=records[0], quoting=csv.QUOTE_ALL, delimiter='\t',lineterminator='\n')
        out.writeheader()
        out.writerows(records)
