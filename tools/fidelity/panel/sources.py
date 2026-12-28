"""Recompute both listener and recording averages from anonymous count rows."""
from math import fsum, isclose
import json
from statistics import fmean

def check_sources(row, group, fields, weighted):
    def item(name):
        return row[group+'_'+name]

    n, correct, rated, count = [int(item(k)) for k in ('votes','correct','rated','examples')]
    if not 0 <= correct <= n or not 0 <= rated <= n or not 0 <= count <= n:
        raise ValueError('Impossible response counts')

    raw = item('sources')
    sources = json.loads(raw) if raw else []
    if not isinstance(sources,list) or len(sources) != count:
        raise ValueError('Expected counts for each recording or artist')
    for s in sources:
        if (type(s) is not list or len(s)!=3+len(fields) or any(type(x) is not int for x in s)
                or not 1<=s[0]<=n or not 0<=s[1]<=s[0] or not 0<=s[2]<=s[0]
                or any(not 0<=x<=100*s[2] for x in s[3:])):
            raise ValueError('Invalid recording counts or marks')
    if [sum(s[i] for s in sources) for i in range(3)] != [n,correct,rated]:
        raise ValueError('Mismatched recording and listener counts')

    def check(name,value):
        given=row[name]
        if value is None:
            if given not in (None,''):
                raise ValueError('Unexpected value without votes: '+name)
        elif given in (None,'') or not isclose(float(given),value,rel_tol=0,abs_tol=1.e-11):
            raise ValueError('Inconsistent listener aggregate: '+name)

    check(group+'_recognition',correct/n if n else None)
    check(group+'_balanced_recognition',fmean(s[1]/s[0] for s in sources) if n else None)
    for prefix in ('','balanced_'):
        if prefix and group!='candidate':
            continue
        means=[]
        for i,k in enumerate(fields,3):
            value=None
            if rated:
                value=(fmean(s[i]/s[2] for s in sources if s[2]) if prefix
                       else fsum(s[i] for s in sources)/rated)
            if group=='candidate':
                check(prefix+k,value)
            means.append(value)
        check(group+'_'+prefix+'score',weighted(means) if rated else None)
