#!/usr/bin/env python3
"""Reads results/results.csv and writes results/graphs/*.png and results/results_table.md."""
import csv, os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

os.chdir(os.path.join(os.path.dirname(__file__), ".."))
os.makedirs("results/graphs", exist_ok=True)
rows = list(csv.DictReader(open("results/results.csv")))
POL = ["lru", "clock", "lru2", "arc"]
LAB = {"lru": "LRU", "clock": "Clock", "lru2": "LRU-2", "arc": "ARC"}
COL = {"lru": "#4C72B0", "clock": "#8C8C8C", "lru2": "#DD8452", "arc": "#55A868"}

def get(workload, index, frames, policy, field="hit_ratio"):
    for r in rows:
        if (r["workload"], r["index"], r["frames"], r["policy"]) == (workload, index, str(frames), policy):
            return float(r[field])
    raise KeyError((workload, index, frames, policy))

def grouped(ax, groups, title, field="hit_ratio", ylabel="Hit ratio"):
    """groups: list of (label, workload, index, frames)"""
    w = 0.2
    for i, p in enumerate(POL):
        vals = [get(wl, ix, fr, p, field) for _, wl, ix, fr in groups]
        xs = [j + (i - 1.5) * w for j in range(len(groups))]
        bars = ax.bar(xs, vals, w, label=LAB[p], color=COL[p])
        if field == "hit_ratio":
            for x, v in zip(xs, vals):
                ax.text(x, v + 0.008, f"{v:.2f}", ha="center", fontsize=6.5)
    ax.set_xticks(range(len(groups)))
    ax.set_xticklabels([g[0] for g in groups], fontsize=8)
    ax.set_ylabel(ylabel); ax.set_title(title, fontsize=10)
    ax.grid(axis="y", alpha=0.3); ax.set_axisbelow(True)

# 1. buffer traces, both pool sizes
fig, ax = plt.subplots(figsize=(9, 4))
g = [(f"{t}\n{f} frames", t, "-", f) for t in ("zipf_reads", "scan_pollution", "mixed") for f in (32, 128)]
grouped(ax, g, "Hit ratio by policy on the buffer-pool traces"); ax.set_ylim(0, 0.9); ax.legend(ncol=4, fontsize=8)
fig.tight_layout(); fig.savefig("results/graphs/1_buffer_traces_hit_ratio.png", dpi=160); plt.close(fig)

# 2. hash vs B+tree on idx_point
fig, axes = plt.subplots(1, 2, figsize=(9, 3.8), sharey=True)
for ax, ix, name in zip(axes, ("hash", "btree"), ("Extendible hash", "B+tree")):
    grouped(ax, [(f"{f} frames", "idx_point", ix, f) for f in (32, 128)], name)
    ax.set_ylim(0, 0.9)
axes[0].legend(fontsize=8, ncol=2)
fig.suptitle("idx_point: hit ratio of each policy, hash vs B+tree", fontsize=10)
fig.tight_layout(); fig.savefig("results/graphs/2_idx_point_hash_vs_btree.png", dpi=160); plt.close(fig)

# 3. idx_range (B+tree)
fig, ax = plt.subplots(figsize=(6, 3.8))
grouped(ax, [(f"{f} frames", "idx_range", "btree", f) for f in (32, 128)], "idx_range (B+tree): hit ratio by policy")
ax.set_ylim(0, 0.9); ax.legend(ncol=4, fontsize=8)
fig.tight_layout(); fig.savefig("results/graphs/3_idx_range_btree.png", dpi=160); plt.close(fig)

# 4. write-backs on mixed
fig, ax = plt.subplots(figsize=(6, 3.8))
grouped(ax, [(f"{f} frames", "mixed", "-", f) for f in (32, 128)], "mixed: dirty write-backs by policy",
        field="writebacks", ylabel="Write-backs")
for i, p in enumerate(POL):
    for j, f in enumerate((32, 128)):
        v = get("mixed", "-", f, p, "writebacks")
        ax.text(j + (i - 1.5) * 0.2, v + 4, f"{int(v)}", ha="center", fontsize=7)
ax.legend(ncol=4, fontsize=8)
fig.tight_layout(); fig.savefig("results/graphs/4_mixed_writebacks.png", dpi=160); plt.close(fig)

# markdown table of all 48 runs
NAME = {"zipf_reads": "zipf_reads", "scan_pollution": "scan_pollution", "mixed": "mixed",
        "idx_point": "idx_point", "idx_range": "idx_range"}
with open("results/results_table.md", "w") as f:
    f.write("| Workload | Index | Frames | Policy | Hits | Misses | Hit ratio | Write-backs |\n|---|---|---|---|---|---|---|---|\n")
    for r in rows:
        ix = {"-": "buffer trace", "hash": "hash", "btree": "B+tree"}[r["index"]]
        f.write(f"| {r['workload']} | {ix} | {r['frames']} | {LAB[r['policy']]} | {r['hits']} | {r['misses']} | {r['hit_ratio']} | {r['writebacks']} |\n")
print("graphs and table written")
