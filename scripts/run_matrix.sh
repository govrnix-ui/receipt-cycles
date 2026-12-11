#!/bin/bash
# masks: none | SHA-NI off | ADX+BMI2 off | all leaf-7 extensions (SHA,ADX,BMI1/2,AVX2) off
# NOTE: all_on rows were re-run by run_baseline.sh with the variable unset.
declare -A M=([all_on]="" [no_shani]=":~0x20000000" [no_adx_bmi2]=":~0x80100" [no_ext]=":~0x200a0128")
mkdir -p raw; N=20000
for rep in 1 2 3; do for m in all_on no_shani no_adx_bmi2 no_ext; do for alg in p256 ed25519; do for B in 1 16 256; do
  f=raw/matrix_${m}_${alg}_B${B}_r${rep}.csv
  OPENSSL_ia32cap="${M[$m]}" ./receipts $N 2048 2048 $B $alg 1000000 > $f 2>/dev/null
done; done; done; done
for rep in 1 2 3; do for m in all_on no_shani; do for s in 256 1024 4096 16384 65536 262144; do
  OPENSSL_ia32cap="${M[$m]}" ./receipts 5000 $s $s 1 p256 1000000 > raw/sweep_${m}_S${s}_r${rep}.csv 2>/dev/null
done; done; done
for L in 1000 100000 10000000; do OPENSSL_ia32cap="" ./receipts 10000 2048 2048 1 p256 $L > raw/logsize_L${L}.csv 2>/dev/null; done
echo done
