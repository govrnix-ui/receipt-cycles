#!/bin/bash
# Re-run of the all-extensions-on baseline with OPENSSL_ia32cap UNSET.
# (An empty OPENSSL_ia32cap clears OpenSSL's leaf-1 capability word; those runs are kept in raw/discarded/.)
unset OPENSSL_ia32cap; N=20000
for rep in 1 2 3; do for alg in p256 ed25519; do for B in 1 16 256; do
  ./receipts $N 2048 2048 $B $alg 1000000 > raw/matrix_all_on_${alg}_B${B}_r${rep}.csv 2>/dev/null; done; done; done
for rep in 1 2 3; do for s in 256 1024 4096 16384 65536 262144; do
  ./receipts 5000 $s $s 1 p256 1000000 > raw/sweep_all_on_S${s}_r${rep}.csv 2>/dev/null; done; done
for L in 1000 100000 10000000; do ./receipts 10000 2048 2048 1 p256 $L > raw/logsize_L${L}.csv 2>/dev/null; done
