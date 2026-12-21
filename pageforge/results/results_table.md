| Workload | Index | Frames | Policy | Hits | Misses | Hit ratio | Write-backs |
|---|---|---|---|---|---|---|---|
| zipf_reads | buffer trace | 32 | LRU | 2350 | 2650 | 0.4700 | 0 |
| zipf_reads | buffer trace | 32 | Clock | 2249 | 2751 | 0.4498 | 0 |
| zipf_reads | buffer trace | 32 | LRU-2 | 2859 | 2141 | 0.5718 | 0 |
| zipf_reads | buffer trace | 32 | ARC | 2771 | 2229 | 0.5542 | 0 |
| zipf_reads | buffer trace | 128 | LRU | 3616 | 1384 | 0.7232 | 0 |
| zipf_reads | buffer trace | 128 | Clock | 3565 | 1435 | 0.7130 | 0 |
| zipf_reads | buffer trace | 128 | LRU-2 | 3803 | 1197 | 0.7606 | 0 |
| zipf_reads | buffer trace | 128 | ARC | 3705 | 1295 | 0.7410 | 0 |
| scan_pollution | buffer trace | 32 | LRU | 850 | 1650 | 0.3400 | 0 |
| scan_pollution | buffer trace | 32 | Clock | 850 | 1650 | 0.3400 | 0 |
| scan_pollution | buffer trace | 32 | LRU-2 | 970 | 1530 | 0.3880 | 0 |
| scan_pollution | buffer trace | 32 | ARC | 970 | 1530 | 0.3880 | 0 |
| scan_pollution | buffer trace | 128 | LRU | 850 | 1650 | 0.3400 | 0 |
| scan_pollution | buffer trace | 128 | Clock | 850 | 1650 | 0.3400 | 0 |
| scan_pollution | buffer trace | 128 | LRU-2 | 970 | 1530 | 0.3880 | 0 |
| scan_pollution | buffer trace | 128 | ARC | 970 | 1530 | 0.3880 | 0 |
| mixed | buffer trace | 32 | LRU | 1711 | 3789 | 0.3111 | 326 |
| mixed | buffer trace | 32 | Clock | 1663 | 3837 | 0.3024 | 331 |
| mixed | buffer trace | 32 | LRU-2 | 2277 | 3223 | 0.4140 | 162 |
| mixed | buffer trace | 32 | ARC | 2175 | 3325 | 0.3955 | 208 |
| mixed | buffer trace | 128 | LRU | 2475 | 3025 | 0.4500 | 205 |
| mixed | buffer trace | 128 | Clock | 2394 | 3106 | 0.4353 | 251 |
| mixed | buffer trace | 128 | LRU-2 | 2872 | 2628 | 0.5222 | 88 |
| mixed | buffer trace | 128 | ARC | 2772 | 2728 | 0.5040 | 173 |
| idx_point | hash | 32 | LRU | 9780 | 5052 | 0.6594 | 2347 |
| idx_point | hash | 32 | Clock | 9717 | 5115 | 0.6551 | 2347 |
| idx_point | hash | 32 | LRU-2 | 9398 | 5434 | 0.6336 | 2653 |
| idx_point | hash | 32 | ARC | 10082 | 4750 | 0.6797 | 2342 |
| idx_point | hash | 128 | LRU | 11299 | 3533 | 0.7618 | 1753 |
| idx_point | hash | 128 | Clock | 11265 | 3567 | 0.7595 | 1753 |
| idx_point | hash | 128 | LRU-2 | 10445 | 4387 | 0.7042 | 1883 |
| idx_point | hash | 128 | ARC | 11452 | 3380 | 0.7721 | 1734 |
| idx_point | B+tree | 32 | LRU | 18057 | 18602 | 0.4926 | 3541 |
| idx_point | B+tree | 32 | Clock | 17351 | 19308 | 0.4733 | 3550 |
| idx_point | B+tree | 32 | LRU-2 | 15240 | 21419 | 0.4157 | 3316 |
| idx_point | B+tree | 32 | ARC | 21002 | 15657 | 0.5729 | 3487 |
| idx_point | B+tree | 128 | LRU | 27202 | 9457 | 0.7420 | 2769 |
| idx_point | B+tree | 128 | Clock | 26831 | 9828 | 0.7319 | 2797 |
| idx_point | B+tree | 128 | LRU-2 | 19650 | 17009 | 0.5360 | 2437 |
| idx_point | B+tree | 128 | ARC | 28441 | 8218 | 0.7758 | 2700 |
| idx_range | B+tree | 32 | LRU | 12196 | 14009 | 0.4654 | 3542 |
| idx_range | B+tree | 32 | Clock | 11766 | 14439 | 0.4490 | 3551 |
| idx_range | B+tree | 32 | LRU-2 | 10503 | 15702 | 0.4008 | 3316 |
| idx_range | B+tree | 32 | ARC | 14109 | 12096 | 0.5384 | 3487 |
| idx_range | B+tree | 128 | LRU | 17933 | 8272 | 0.6843 | 2771 |
| idx_range | B+tree | 128 | Clock | 17626 | 8579 | 0.6726 | 2801 |
| idx_range | B+tree | 128 | LRU-2 | 13819 | 12386 | 0.5273 | 2435 |
| idx_range | B+tree | 128 | ARC | 19106 | 7099 | 0.7291 | 2702 |
