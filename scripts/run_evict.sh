#!/bin/bash
# Cache-eviction runs as performed: sizes 0,1024,2048,4096,16384,32768 KiB x 8 repetitions; 32 and 256 KiB x 3.
for r in 1 2 3 4 5 6 7 8; do for ev in 0 1024 2048 4096 16384 32768; do
  ./receipts 5000 2048 2048 1 p256 1000000 $ev > raw/evict_E${ev}_r${r}.csv 2>/dev/null; done; done
for r in 1 2 3; do for ev in 32 256; do ./receipts 5000 2048 2048 1 p256 1000000 $ev > raw/evict_E${ev}_r${r}.csv 2>/dev/null; done; done
