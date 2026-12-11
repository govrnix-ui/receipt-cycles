# receipt-cycles

Microbenchmark and data for "Where the Cycles Go: The CPU Cost of Per-Decision Cryptographic Receipts for AI Agents".

- `src/receipts.c` — C/OpenSSL re-implementation of the govrnix-receipts pipeline (commit e4c62ad), stages timed with rdtsc.
  Build: `gcc -O2 -march=native -o receipts src/receipts.c -lcrypto -Wno-deprecated-declarations`
  Run: `./receipts <n> <req_bytes> <resp_bytes> <sth_batch> <p256|ed25519> <log_prefill> [evict_kb]`
- `scripts/` — the run scripts used (run from the repository root after building `./receipts`) (`run_matrix.sh`, `run_baseline.sh`, `run_evict.sh`). ISA extensions are masked with `OPENSSL_ia32cap`.
  Note: an *empty* `OPENSSL_ia32cap` clears OpenSSL's leaf-1 capability word; the baseline was therefore re-run with the variable unset (`run_baseline.sh`). The affected first runs are kept in `raw/discarded/` and are not used.
- `src/py_ref.py` — times the Python reference implementation per decision.
- `raw/` — one CSV per run (per-stage median, p10, p90, mean cycles). `analysis/all_stages.csv` — all runs combined.
- `analysis/make_figures.py` — reproduces Figures 1 and 2 from `analysis/all_stages.csv`.

Platform: Intel Xeon @ 2.30 GHz (cloud VM, invariant TSC), OpenSSL 3.0.13, gcc -O2 -march=native, Linux.
