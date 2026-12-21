#!/usr/bin/env python3
"""Independent re-implementation of the four policies (written straight from the brief,
simple O(n) data structures) used to cross-check the C++ results. Not part of the submission."""
import csv, os, sys
from collections import OrderedDict
os.chdir(os.path.join(os.path.dirname(__file__), ".."))

def load(path):
    out = []
    for ln in open(path):
        ln = ln.strip()
        if ln and not ln.startswith("#"):
            p, o = ln.split(); out.append((int(p), o == "W"))
    return out

def run(trace, c, pol):
    hits = misses = ev = wb = 0
    dirty = {}
    if pol == "lru":
        order = []                      # LRU first
    elif pol == "clock":
        frames = [None] * c; ref = [0] * c; hand = 0
    elif pol == "lru2":
        hist = {}                       # page -> list of access times
    else:
        T1, T2, B1, B2, p = [], [], [], [], 0.0   # index 0 = LRU end
    for t, (pg, w) in enumerate(trace):
        hit = pg in dirty
        if hit:
            hits += 1
            if w: dirty[pg] = True
            if pol == "lru": order.remove(pg); order.append(pg)
            elif pol == "clock": ref[frames.index(pg)] = 1
            elif pol == "lru2": hist[pg] = (hist[pg] + [t])[-2:]
            else:
                if pg in T1: T1.remove(pg)
                else: T2.remove(pg)
                T2.append(pg)
            continue
        misses += 1
        victim = None
        if pol == "arc":
            def replace(x_in_b2):
                nonlocal p
                if T1 and ((x_in_b2 and len(T1) == p) or len(T1) > p):
                    v = T1.pop(0); B1.append(v)
                else:
                    v = T2.pop(0); B2.append(v)
                return v
            if pg in B1:
                p = min(c, p + max(len(B2) / len(B1), 1)); B1.remove(pg)
                victim = replace(False); T2.append(pg)
            elif pg in B2:
                p = max(0, p - max(len(B1) / len(B2), 1)); B2.remove(pg)
                victim = replace(True); T2.append(pg)
            else:
                l1 = len(T1) + len(B1); l2 = len(T2) + len(B2)
                if l1 == c:
                    if len(T1) < c: B1.pop(0); victim = replace(False)
                    else: victim = T1.pop(0)
                elif l1 + l2 >= c:
                    if l1 + l2 == 2 * c: B2.pop(0)
                    victim = replace(False)
                T1.append(pg)
            if victim is not None:
                ev += 1
                if dirty.pop(victim): wb += 1
            dirty[pg] = w
            continue
        if len(dirty) >= c:
            if pol == "lru":
                victim = order.pop(0)
            elif pol == "clock":
                while ref[hand]: ref[hand] = 0; hand = (hand + 1) % c
                victim = frames[hand]
            else:
                ones = [q for q in dirty if len(hist[q]) < 2]
                victim = min(ones, key=lambda q: hist[q][0]) if ones else min(dirty, key=lambda q: hist[q][0])
                del hist[victim]
            ev += 1
            if dirty.pop(victim): wb += 1
            if pol == "clock":
                frames[hand] = pg; ref[hand] = 1; hand = (hand + 1) % c
        elif pol == "clock":
            i = frames.index(None); frames[i] = pg; ref[i] = 1
        dirty[pg] = w
        if pol == "lru": order.append(pg)
        elif pol == "lru2": hist[pg] = [t]
    return hits, misses, ev, wb

rows = list(csv.DictReader(open("results/results.csv")))
bad = 0; n = 0
for r in rows:
    if r["index"] != "-": continue
    n += 1
    want = (int(r["hits"]), int(r["misses"]), int(r["evictions"]), int(r["writebacks"]))
    got = run(load(f"traces/{r['workload']}.trace"), int(r["frames"]), r["policy"])
    if got != want:
        bad += 1; print("MISMATCH", r["workload"], r["frames"], r["policy"], "cpp", want, "py", got)
# also tiny.trace vs Table 5
tiny = {"lru": (4,20,17,4), "clock": (3,21,18,4), "lru2": (9,15,12,3), "arc": (6,18,15,4)}
for p, want in tiny.items():
    got = run(load("traces/tiny.trace"), 3, p)
    if got != want: bad += 1; print("TINY MISMATCH", p, got, want)
print(f"cross-checked {n} buffer-trace runs + 4 tiny runs: {'ALL MATCH' if not bad else str(bad)+' MISMATCHES'}")
sys.exit(1 if bad else 0)
