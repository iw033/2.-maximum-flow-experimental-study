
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
        print(f"No successful runs: {filename}")
        continue

    # Median runtime and memory per instance and algorithm
    grouped = df.groupby(["instance", "algo"])

    metrics = grouped.agg(
        runtime=("seconds", "median"),
        memory_kb=("peak_kb", "median")
    ).reset_index()

    # Aggregate across instances
    summary = metrics.groupby("algo").agg(
        runtime_seconds=("runtime", "median"),
        memory_kb=("memory_kb", "median")
    ).sort_values("runtime_seconds")

    out = Path(filename).with_suffix("")
    summary.to_csv(f"{out}_performance_memory.csv")

    # Convert KB to MB
    summary["memory_mb"] = summary["memory_kb"] / 1024

    fig, ax = plt.subplots(figsize=(9, 6))

    for algo, row in summary.iterrows():
        ax.scatter(
            row["memory_mb"],
            row["runtime_seconds"],
            s=75
        )
        ax.annotate(
            algo,
            (row["memory_mb"], row["runtime_seconds"]),
            xytext=(6, 6),
            textcoords="offset points",
            fontsize=8
        )

    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Median Peak Memory (MB)")
    ax.set_ylabel("Median Runtime (seconds)")
    ax.set_title(f"Runtime vs Memory - {out.name}")
    ax.grid(True, which="both", alpha=0.3)

    fig.tight_layout()
    fig.savefig(f"{out}_performance_memory.pdf")
    plt.close(fig)

    print(f"\n{out.name}")
    print(summary[["runtime_seconds", "memory_mb"]].round(4))
    print(f"Saved: {out}_performance_memory.pdf")
    print(f"Saved: {out}_performance_memory.csv")
