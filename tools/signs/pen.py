"""A small pen for 24 × 24 line icons: helpers return SVG path data, clean() makes it absolute and short."""

import math
import re


def num(x):
    text = f"{x:.2f}".rstrip("0").rstrip(".")
    return "0" if text in ("-0", "") else text


def circle(x, y, r):
    return ellipse(x, y, r, r)


def ellipse(x, y, rx, ry):
    return f"M{num(x - rx)} {num(y)}a{num(rx)} {num(ry)} 0 1 0 {num(2 * rx)} 0a{num(rx)} {num(ry)} 0 1 0 {num(-2 * rx)} 0"


def dot(x, y):
    return f"M{num(x)} {num(y)}h.01"


def rect(x, y, w, h, r=0.0):
    if not r:
        return f"M{num(x)} {num(y)}h{num(w)}v{num(h)}h{num(-w)}z"
    arc = f"a{num(r)} {num(r)} 0 0 1 "
    return (f"M{num(x + r)} {num(y)}h{num(w - 2 * r)}{arc}{num(r)} {num(r)}v{num(h - 2 * r)}{arc}{num(-r)} {num(r)}"
            f"h{num(2 * r - w)}{arc}{num(-r)} {num(-r)}v{num(2 * r - h)}{arc}{num(r)} {num(-r)}z")


def poly(points, closed=True):
    return "M" + "L".join(f"{num(x)} {num(y)}" for x, y in points) + ("z" if closed else "")


def star(x, y, big, small, n=5, turn=0.0):
    return poly([(x + (big if i % 2 == 0 else small) * math.sin(math.radians(turn) + i * math.pi / n),
                  y - (big if i % 2 == 0 else small) * math.cos(math.radians(turn) + i * math.pi / n)) for i in range(2 * n)])


def spokes(x, y, near, far, n, turn=0.0):
    out = ""
    for i in range(n):
        a = math.radians(turn) + 2 * math.pi * i / n
        out += poly([(x + near * math.sin(a), y - near * math.cos(a)), (x + far * math.sin(a), y - far * math.cos(a))], closed=False)
    return out


def curve(f, a, b, steps):
    """A smooth line through f(t) for t from a to b."""
    p = [f(a + (b - a) * i / steps) for i in range(steps + 1)]
    out = f"M{num(p[0][0])} {num(p[0][1])}"
    for i in range(steps):
        before, now, after, later = p[max(i - 1, 0)], p[i], p[i + 1], p[min(i + 2, steps)]
        one = [now[k] + (after[k] - before[k]) / 6 for k in (0, 1)]
        two = [after[k] - (later[k] - now[k]) / 6 for k in (0, 1)]
        out += "C" + " ".join(num(v) for v in (*one, *two, *after))
    return out


def spiral(x, y, near, far, turns, start=0.0):
    def at(t):
        a = math.radians(start) + t * turns * 2 * math.pi
        r = near + (far - near) * t
        return x + r * math.cos(a), y + r * math.sin(a)
    return curve(at, 0, 1, max(8, int(turns * 8)))


def pixels(rows, x, y, size):
    """The outline of a bitmap, X marks a pixel."""
    on = {(i, j) for j, row in enumerate(rows) for i, c in enumerate(row) if c == "X"}
    edges = {}
    for i, j in on:
        for a, b, other in (((i, j), (i + 1, j), (i, j - 1)), ((i + 1, j), (i + 1, j + 1), (i + 1, j)),
                            ((i + 1, j + 1), (i, j + 1), (i, j + 1)), ((i, j + 1), (i, j), (i - 1, j))):
            if other not in on:
                edges.setdefault(a, []).append(b)
    out = ""
    while edges:
        start = min(edges)
        path, here = [start], edges[start].pop()
        if not edges[start]:
            del edges[start]
        while here != start:
            path.append(here)
            ways = edges[here]
            if len(ways) > 1:                    # at a corner shared by two pixels turn right
                dx, dy = here[0] - path[-2][0], here[1] - path[-2][1]
                ways.sort(key=lambda b: (b[0] - here[0], b[1] - here[1]) != (-dy, dx), reverse=True)
            follow = ways.pop()
            if not ways:
                del edges[here]
            here = follow
        n = len(path)
        corners = [p for k, p in enumerate(path) if (path[k - 1][0] == p[0]) != (p[0] == path[(k + 1) % n][0])]
        out += poly([(x + size * i, y + size * j) for i, j in corners])
    return out


def parse(d):
    """Absolute segments: (command, numbers)."""
    tokens = re.findall(r"[a-zA-Z]|[-+]?(?:\d*\.\d+|\d+)(?:e[-+]?\d+)?", d)
    count = dict(m=2, l=2, h=1, v=1, c=6, s=4, q=4, t=2, a=7, z=0)
    out, k, x, y, x0, y0, cmd, control = [], 0, 0.0, 0.0, 0.0, 0.0, "", None
    while k < len(tokens):
        if tokens[k].isalpha():
            cmd = tokens[k]
            k += 1
        low, rel = cmd.lower(), cmd.islower()
        if low == "z":
            out.append(("Z", []))
            x, y, control = x0, y0, None
            cmd = ""
            continue
        n = count[low]
        if low == "a":                           # flags may be glued to the next number: a1 1 0 012 3
            v = []
            while len(v) < 7:
                text = tokens[k]
                if len(v) in (3, 4) and len(text) > 1:
                    v.append(float(text[0]))
                    tokens[k] = text[1:]
                    continue
                v.append(float(text))
                k += 1
        else:
            v = [float(t) for t in tokens[k:k + n]]
            k += n
        if len(v) != n:
            raise ValueError(f"Incomplete path: {d}")
        bx, by = (x, y) if rel else (0.0, 0.0)
        if low == "h":
            x = v[0] + bx
            out.append(("L", [x, y]))
        elif low == "v":
            y = v[0] + by
            out.append(("L", [x, y]))
        elif low in "ml":
            x, y = v[0] + bx, v[1] + by
            out.append((low.upper(), [x, y]))
            if low == "m":
                x0, y0 = x, y
                cmd = "l" if rel else "L"
        elif low == "a":
            x, y = v[5] + bx, v[6] + by
            out.append(("A", [abs(v[0]), abs(v[1]), v[2], v[3], v[4], x, y]))
        else:
            p = [v[i] + (bx if i % 2 == 0 else by) for i in range(n)]
            if low == "s":
                p = ([2 * x - control[1], 2 * y - control[2]] if control and control[0] == "C" else [x, y]) + p
            if low == "t":
                p = ([2 * x - control[1], 2 * y - control[2]] if control and control[0] == "Q" else [x, y]) + p
            kind = "C" if low in "cs" else "Q"
            control = (kind, p[-4], p[-3])
            x, y = p[-2:]
            out.append((kind, p))
            continue
        control = None
    return out


def move(d, dx=0.0, dy=0.0, turn=0.0, scale=1.0, flip=False, about=(12, 12)):
    """Turns (degrees, clockwise), scales and mirrors about a point, then shifts."""
    cos, sin = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    out = []
    for cmd, v in parse(d):
        v = list(v)
        first = 5 if cmd == "A" else 0
        for i in range(first, len(v), 2):
            x, y = (v[i] - about[0]) * scale, (v[i + 1] - about[1]) * scale
            if flip:
                x = -x
            v[i], v[i + 1] = about[0] + x * cos - y * sin + dx, about[1] + x * sin + y * cos + dy
        if cmd == "A":
            v[0] *= scale
            v[1] *= scale
            v[2] = (-v[2] if flip else v[2]) + turn
            if flip:
                v[4] = 1 - v[4]
        out.append((cmd, v))
    return "".join(cmd + " ".join(num(x) for x in v) for cmd, v in out)


def both(d, about=12):
    """The path and its mirror image."""
    return d + move(d, flip=True, about=(about, 12))


def ring(d, n, about=(12, 12), turn=0.0):
    return "".join(move(d, turn=turn + 360 * i / n, about=about) for i in range(n))


def clean(d):
    return move(d)


def bounds(d):
    """A box around the points and control points; enough to see what sticks out."""
    xs, ys = [], []
    for cmd, v in parse(d):
        v = v[5:] if cmd == "A" else v
        xs += v[0::2]
        ys += v[1::2]
    return min(xs), min(ys), max(xs), max(ys)
