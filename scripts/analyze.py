"""Median/IQR table, Wilcoxon tests against the fastest solver, log-log scaling plot."""
import sys, pathlib
import pandas as pd, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from scipy.stats import wilcoxon

df = pd.read_csv(sys.argv[1])
out = pathlib.Path(sys.argv[1]).with_suffix("")
print("timeouts/errors:\n", df[df.status != "ok"].groupby(["algo", "status"]).size())
# Timeouts stay in the data at the time limit; errors are dropped.
df = df[df.status != "error"]
g = df.groupby(["instance", "algo"]).seconds
table = pd.DataFrame({"median": g.median(), "iqr": g.quantile(.75) - g.quantile(.25)})
table.to_csv(f"{out}_summary.csv")
med = table["median"].unstack()
print(med.to_string())
best = med.median().idxmin()
for algo in med.columns.drop(best):
    pair = med[[best, algo]].dropna()
    if len(pair) >= 6 and (pair[best] != pair[algo]).any():
        print(f"{best} vs {algo}: n={len(pair)} p={wilcoxon(pair[best], pair[algo]).pvalue:.4g}")
size = df[df.status == "ok"].groupby("instance").arcs.first()
family = med.index.str.split("-").str[0]
fams = sorted(set(family))
fig, axes = plt.subplots(1, len(fams), figsize=(6 * len(fams), 4), squeeze=False)
for ax, fam in zip(axes[0], fams):
    rows = med[family == fam]
    x = size.reindex(rows.index)
    for algo in rows.columns:
        pts = pd.DataFrame({"x": x, "y": rows[algo]}).groupby("x").y.median()
        ax.loglog(pts.index, pts.values, marker="o", label=algo)
    ax.set(title=fam, xlabel="arcs", ylabel="time (s)")
axes[0][0].legend(fontsize=7)
fig.tight_layout()
fig.savefig(f"{out}_scaling.pdf")
