# Raw findings for the report (notes, not the report itself)

All numbers from results/results.csv. Structure lines: hash,12,710,708,11,3620,14832 (idx_point);
btree,6,936,681,249,3620,0,36659 (idx_point); btree,6,936,681,249,2000,4112,26205 (idx_range).

## Best policy per workload (hit ratio)
| Workload | 32 frames | 128 frames |
|---|---|---|
| zipf_reads | LRU-2 .5718, ARC .5542, LRU .4700, Clock .4498 | LRU-2 .7606, ARC .7410, LRU .7232, Clock .7130 |
| scan_pollution | LRU-2 = ARC .3880; LRU = Clock .3400 | same |
| mixed | LRU-2 .4140, ARC .3955, LRU .3111, Clock .3024 | LRU-2 .5222, ARC .5040, LRU .4500, Clock .4353 |
| idx_point hash | ARC .6797, LRU .6594, Clock .6551, LRU-2 .6336 | ARC .7721, LRU .7618, Clock .7595, LRU-2 .7042 |
| idx_point B+tree | ARC .5729, LRU .4926, Clock .4733, LRU-2 .4157 | ARC .7758, LRU .7420, Clock .7319, LRU-2 .5360 |
| idx_range B+tree | ARC .5384, LRU .4654, Clock .4490, LRU-2 .4008 | ARC .7291, LRU .6843, Clock .6726, LRU-2 .5273 |

## Causes visible in the data
* scan_pollution = 5 x (200 hot reads on 30 pages + 300-page scan). LRU/Clock: 1650 misses = 5x300 scan
  misses + 30 hot misses per round (hot pages flushed every round). LRU-2/ARC: 1530 = 1500 + only the 30
  first-time hot misses, so the hot pages survive the scan (pages seen once are evicted first / ghost-list
  history keeps T2 hot pages). Same at 128 frames because the 300-page scan is larger than the pool.
* Clock is slightly below LRU everywhere except scan_pollution (identical): the reference bit only
  approximates recency.
* LRU-2 is best on the skewed buffer traces but worst on both indexes. History is dropped on eviction and
  a freshly loaded page (1 access) is the first victim, while old pages with two stale accesses are never
  aged out, so they hold frames; new pages cycle through the few frames left. B+tree at 128 frames: .5360 vs ARC .7758.
* ARC adapts p, so it is top or near-top everywhere and the best on every index workload.
* mixed (10% writes): LRU-2 has the fewest write-backs (162 / 88), LRU 326 / 205, Clock 331 / 251, ARC 208 / 173 at 32 / 128 frames.

## Indexes (idx_point, 2000 inserts + 4000 lookups)
* Page accesses per lookup: hash always 2 (directory + bucket); B+tree = height = 6 reads at the end.
  Whole idx_point run (inserts + lookups): 14,832 accesses for hash vs 36,659 for B+tree.
  (26,205 is idx_range's B+tree total, a different file.)
* Pages created: hash 710 buckets + 1 directory page (directory has 2^12 = 4096 slots, 708 splits, 11 doublings);
  B+tree 936 nodes (682 leaves + 254 internal; 681 leaf splits, 249 internal splits, height 6).
* Misses at 128 frames with ARC: hash 3,380 vs B+tree 8,218; hash needs far fewer page loads for point lookups.
* Only the B+tree keeps keys ordered and has linked leaves, so only it can answer range scans (idx_range: 4,112 keys over 20 scans).

## Cost of each policy (for the "what it costs" paragraph)
* LRU: list node + hash-map entry per resident page, O(1) per access.
* Clock: one reference bit + one slot per frame, O(1) amortised (hand sweep up to N steps in the worst case).
* LRU-2: two timestamps per resident page plus an ordered set, O(log n) per access.
* ARC: tracks up to 2c page ids (T1+T2+B1+B2, ghost lists hold ids only) plus p, O(1) per access.

## Suggested recommendations (to be argued in the report)
* Edge device (32): ARC + hash (best on idx_point, within .02 of LRU-2 on zipf_reads, small metadata).
* Fast-lookup (128): ARC + hash for index workloads (ARC best on idx_point); LRU-2 wins zipf_reads/mixed by ~.02 but collapses on indexes.
* Analytics (128): ARC + B+tree (LRU-2 ties on scan_pollution but is far worse on idx_range: .5273 vs .7291).

## Limitation
Page accesses are all treated as equal cost: no disk latency, sequential vs random I/O, prefetching, or concurrency.
