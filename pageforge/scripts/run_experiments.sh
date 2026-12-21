#!/usr/bin/env bash
# Runs all 48 experiments of Section 6 and writes results/results.csv
# usage: scripts/run_experiments.sh [build_dir]
set -euo pipefail
cd "$(dirname "$0")/.."
B=${1:-build}
mkdir -p results
OUT=results/results.csv
echo "workload,index,frames,policy,hits,misses,evictions,writebacks,hit_ratio,accesses" > "$OUT"
POLICIES="lru clock lru2 arc"

for t in zipf_reads scan_pollution mixed; do
  for f in 32 128; do
    for p in $POLICIES; do
      IFS=, read -r _ _ h m e w r <<< "$("$B"/sim traces/$t.trace $f $p)"
      echo "$t,-,$f,$p,$h,$m,$e,$w,$r,$((h+m))" >> "$OUT"
    done
  done
done

run_idx() {  # ops index
  for f in 32 128; do
    for p in $POLICIES; do
      mapfile -t L < <("$B"/index_sim traces/$1.ops $2 $f $p)
      IFS=, read -r _ _ h m e w r <<< "${L[1]}"
      echo "$1,$2,$f,$p,$h,$m,$e,$w,$r,$((h+m))" >> "$OUT"
      echo "${L[0]}" >> results/structure_lines.txt.tmp
    done
  done
}
rm -f results/structure_lines.txt.tmp
run_idx idx_point hash
run_idx idx_point btree
run_idx idx_range btree
sort -u results/structure_lines.txt.tmp | sed "s/^/structure: /" > results/structure_lines.txt
rm results/structure_lines.txt.tmp
echo "wrote $OUT ($(($(wc -l < "$OUT") - 1)) runs)"
