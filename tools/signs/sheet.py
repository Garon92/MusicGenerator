"""Draws all signs on one page to check them by eye: python3 tools/signs/sheet.py OUT.html [ids…]"""

import re
import sys
from pathlib import Path

from genres import SIGNS
from pen import bounds, clean

ROOT = Path(__file__).resolve().parents[2]
catalog = (ROOT / "app/src/main/java/cz/garon/musicgenerator/engine/Catalog.kt").read_text(encoding="utf-8")
color = {k: "#" + c for k, c in re.findall(r'"(\w+)"\s+to\s+Look\(.*?0xFF([0-9A-Fa-f]{6})\)', catalog)}
missing = set(color) - set(SIGNS)
extra = set(SIGNS) - set(color)
if missing or extra:
    print("missing", sorted(missing), "unknown", sorted(extra))
wanted = sys.argv[2:] or list(SIGNS)
size = 84 if len(wanted) > 60 else 150
cells = ""
for name in wanted:
    d = clean(SIGNS[name])
    box = bounds(d)
    if min(box) < .3 or max(box) > 23.7:
        print(f"{name}: sticks out {[round(v, 1) for v in box]}")
    c = color.get(name, "#fff")
    def sign(px):
        return (f'<svg width="{px}" height="{px}" viewBox="0 0 24 24" fill="none" stroke-linecap="round" stroke-linejoin="round" stroke="{c}">'
                f'<path d="{d}" stroke-width="4.5" opacity=".13"/><path d="{d}" stroke-width="2.6" opacity=".3"/>'
                f'<path d="{d}" stroke-width="1.35" stroke="color-mix(in srgb,{c},#fff 45%)"/></svg>')
    cells += f'<div>{sign(size)}{sign(26)}<span>{name}</span></div>'
Path(sys.argv[1]).write_text(f"""<!doctype html><meta charset="utf-8"><style>
body{{margin:0;padding:10px;background:#0c0d15;color:#aab;font:11px system-ui;display:flex;flex-wrap:wrap;gap:4px;width:1180px}}
div{{width:{size + 34}px;position:relative;text-align:center}} div svg:nth-child(2){{position:absolute;right:0;bottom:14px}} span{{display:block}}
</style>{cells}""", encoding="utf-8")
