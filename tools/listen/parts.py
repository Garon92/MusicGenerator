"""What the genre recogniser hears in each file: parts.py files..."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import style as S, numpy as np
for f in sys.argv[1:]:
    a = S.listen(f); print(f"{os.path.basename(f):22s}", ", ".join(f"{S.CLASSES[i].split('---')[1]} {a[i]:.2f}" for i in np.argsort(-a)[:7]))
