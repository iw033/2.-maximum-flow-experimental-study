
import sys
from pathlib import Path

import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

for filename in sys.argv[1:]:
    df = pd.read_csv(filename)
    df = df[df["status"] == "ok"].copy()

    if df.empty:
        print(f"No successful runs in {filename}")
        continue

    # Median memory for each instance and algorithm
    grouped = df.groupby(["instance", "algo"])["peak_kb"].median()
    memory = grouped.unstack()

    # Summary across instances
    summary = pd.DataFrame({
        "median_kb": memory.median(),
        "iqr_kb": memory.quantile(0.75) - memory.quantile(0.25)
    }).sort_values("median_kb")

    out = Path(filename).with_suffix("")

    summary.to_csv(f"{out}_memory_summary.csv")

    # Memory comparison
    fig, ax = plt.subplots(figsize=(10, 5))
    memory.boxplot(ax=ax, rot=35)
    ax.set_title(f"Peak Memory Comparison - {out.name}")
    ax.set_ylabel("Peak memory (KB)")
    ax.set_xlabel("Algorithm")
    ax.grid(axis="y", alpha=0.3)
    fig.tight_layout()
    fig.savefig(f"{out}_memory_comparison.pdf")
    plt.close(fig)

    print(f"\n{out.name} - Memory summary (KB)")
    print(summary.round(2).to_string())
    print(f"Saved: {out}_memory_summary.csv")
    print(f"Saved: {out}_memory_comparison.pdf")
