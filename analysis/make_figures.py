"""Reproduce Figures 1-3 from all_stages.csv (plain matplotlib)."""
import pathlib, numpy as np, pandas as pd, matplotlib
matplotlib.use("Agg"); import matplotlib.pyplot as plt
plt.rcParams.update({"font.size": 8, "axes.labelsize": 8, "xtick.labelsize": 7, "ytick.labelsize": 7,
                     "axes.spines.top": False, "axes.spines.right": False, "savefig.bbox": "tight", "savefig.dpi": 400})
here = pathlib.Path(__file__).parent; A = pd.read_csv(here / "all_stages.csv"); G = 2.3e3
med = lambda q: A.query(q).groupby("stage").median_cycles.median()
def stages(alg, mask, B):
    """Per-receipt stage medians; with B>1 the tree-head signature is charged at 1/B of its B=1 median."""
    m = A[(A.exp == "matrix") & (A.alg == alg) & (A["mask"] == mask) & (A.B == B)].groupby("stage").median_cycles.median()
    sth1 = A[(A.exp == "matrix") & (A.alg == alg) & (A["mask"] == mask) & (A.B == 1) & (A.stage == "sth")].median_cycles.median()
    return dict(sign=m["sign"], sth=sth1 / B, hash=m[["digest", "leaf_hash", "root"]].sum(),
                json=m[["serialize", "envelope"]].sum(), total=m["total"] - m["sth"] + sth1 / B)
cfg = [("P-256", ("p256", "all_on", 1)), ("P-256, B=16", ("p256", "all_on", 16)), ("P-256, no SHA-NI", ("p256", "no_shani", 1)),
       ("No SHA-NI, B=16", ("p256", "no_shani", 16)), ("Ed25519", ("ed25519", "all_on", 1))]
parts = [("Receipt sig.", "sign", "#1f4e9e"), ("Tree-head sig.", "sth", "#7f9ccf"), ("Hashing", "hash", "#c26a1b"), ("JSON/Base64", "json", "#9a9a9a")]
fig, ax = plt.subplots(figsize=(3.5, 1.9))
for i, (lab, k) in enumerate(cfg):
    d = stages(*k); left = 0
    for pn, key, c in parts:
        v = d[key] / G; ax.barh(i, v, left=left, color=c, height=0.62, label=pn if i == 0 else None); left += v
    ax.text(left + 1.2, i, f"{d['total']/G:.0f}", va="center", fontsize=7)
ax.set_yticks(range(len(cfg))); ax.set_yticklabels([c[0] for c in cfg]); ax.invert_yaxis()
ax.set_xlabel("Time per receipt (µs at 2.3 GHz)"); ax.set_xlim(0, 88)
ax.legend(loc="lower center", bbox_to_anchor=(0.45, 1.0), ncol=4, fontsize=7, frameon=False, handlelength=0.9, columnspacing=0.8, handletextpad=0.3)
fig.savefig(here / "fig1_breakdown.pdf"); plt.close(fig)
# Figure 3: offload model (not a measurement): CPU cycles = non-signature stages + c * (1 + 1/B)
c = np.logspace(2, 5, 200)
fig, ax = plt.subplots(figsize=(3.5, 2.1))
for lab, k, col, ls in [("SHA-NI, B=1", ("p256", "all_on", 1), "#1f4e9e", "-"), ("SHA-NI, B=16", ("p256", "all_on", 16), "#1f4e9e", "--"),
                        ("No SHA-NI, B=1", ("p256", "no_shani", 1), "#c26a1b", "-"), ("No SHA-NI, B=16", ("p256", "no_shani", 16), "#c26a1b", "--")]:
    d = stages(*k); B = k[2]; rest = d["total"] - d["sign"] - d["sth"]
    ax.plot(c, 2.3e9 / (rest + c * (1 + 1 / B)) / 1e3, color=col, ls=ls, lw=1.2, label=lab)
    ax.axhline(2.3e9 / d["total"] / 1e3, color=col, ls=ls, lw=0.6, alpha=0.45)
ax.set_xscale("log"); ax.set_xlim(100, 1e5); ax.set_ylim(0, 155); ax.axvline(50000, color="#aaaaaa", lw=0.6, ls=":")
ax.set_xlabel("Offload submission cost per signature (cycles)"); ax.set_ylabel("Receipts/s per core\n(thousands)")
ax.legend(loc="upper right", ncol=2, fontsize=7, frameon=False, handlelength=1.8, borderaxespad=0.1, columnspacing=0.8)
fig.savefig(here / "fig3_offload.pdf"); plt.close(fig)
fig, (a, b) = plt.subplots(1, 2, figsize=(3.5, 1.8))
S = A[A.exp == "sweep"].groupby(["mask", "S", "stage"]).median_cycles.median().unstack("stage"); x = S.loc["all_on"].index * 2 / 1024
a.plot(x, S.loc["all_on"].digest / G, "o-", color="#c26a1b", ms=2.5); a.plot(x, S.loc["no_shani"].digest / G, "o-", color="#e0a96d", ms=2.5)
a.plot(x, S.loc["all_on"].sign / G, "s-", color="#1f4e9e", ms=2.5)
a.text(0.4, 45, "ECDSA sign", color="#1f4e9e", fontsize=7); a.text(30, 700, "Hash,\nno SHA-NI", color="#d08f45", fontsize=7, ha="right")
a.text(40, 1.0, "Hash,\nSHA-NI", color="#c26a1b", fontsize=7)
a.set_xscale("log", base=2); a.set_yscale("log"); a.set_xticks([0.5, 8, 128]); a.set_xticklabels(["0.5", "8", "128"])
a.set_xlabel("Request + response (KiB)"); a.set_ylabel("Time (µs)")
E = A[(A.exp == "evict") & A.stage.isin(["sign", "total"])].groupby(["E", "stage"]).median_cycles.agg(["median", "min", "max"]).reset_index()
for st, c, lab, ty in [("total", "#444444", "Whole receipt", 112), ("sign", "#1f4e9e", "ECDSA sign", 8)]:
    e = E[E.stage == st]; xx = np.where(e.E == 0, 16, e.E) / 1024
    b.errorbar(xx, e["median"] / G, yerr=[(e["median"] - e["min"]) / G, (e["max"] - e["median"]) / G], fmt="o-", color=c, ms=2.5, capsize=1.5, lw=1)
    b.text(1 / 64, ty, lab, color=c, fontsize=7)
b.set_xscale("log", base=2); b.set_xticks([1 / 64, 1, 4, 32]); b.set_xticklabels(["none", "1", "4", "32"])
b.axvline(4, color="#aaaaaa", lw=0.6, ls=":"); b.set_ylim(0, 125); b.set_xlabel("Streamed before\nreceipt (MiB)"); b.set_ylabel("Time (µs)")
for axx, l, dx in [(a, "a", -0.45), (b, "b", -0.42)]: axx.text(dx, 1.02, l, transform=axx.transAxes, fontweight="bold", fontsize=9)
fig.tight_layout(w_pad=0.4); fig.savefig(here / "fig2_sweeps.pdf"); plt.close(fig)
