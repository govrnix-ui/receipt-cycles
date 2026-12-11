# Times the Python reference pipeline (govrnix-receipts e4c62ad) per governed decision.
import sys, time, statistics, os
sys.path.insert(0, sys.argv[1])
from receipts.dsse import Signer
from receipts.merkle import MerkleLog
from receipts.pipeline import GovernedEngine
eng = GovernedEngine(Signer(), MerkleLog(), tau=0.8)
req, resp = os.urandom(1024).hex(), os.urandom(1024).hex()   # 2 KiB each
scores = {"accuracy": 0.91, "fairness": 0.88, "privacy": 0.95, "safety": 0.93}
for _ in range(200): eng.govern(req, resp, scores)
runs = []
for r in range(3):
    t = []
    for _ in range(3000):
        a = time.perf_counter_ns(); eng.govern(req, resp, scores); t.append(time.perf_counter_ns() - a)
    runs.append(statistics.median(t))
print("python_reference_median_us_per_run", [round(x/1000, 1) for x in runs], "log_size", eng.log.size)
