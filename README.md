
# Maximum Flow in Practice: An Experimental Study

**Team ISIS**

An experimental study comparing maximum-flow algorithms on synthetic and computer-vision benchmark graphs.

## Project Overview

This project evaluates the practical performance of maximum-flow algorithms using running time, peak memory usage, and correctness.

The study compares classical algorithms, optimized Push–Relabel variants, and implementations from the Boost Graph Library.

## Team Members

- Marwa Al-Amer Mohammed
- Nada Ali Ibrahem
- Magda Raafat

## Algorithms

- Edmonds–Karp
- Dinic
- Highest-label Push–Relabel
- Boost Push–Relabel
- Boost Boykov–Kolmogorov

### Push–Relabel Variants

- `pr`: Gap heuristic and global relabeling.
- `pr-nogap`: Without the gap heuristic.
- `pr-noglobal`: Without global relabeling.
- `pr-plain`: Without both heuristics.

## Repository Structure

```text
.
├── src/             C++ source code
├── scripts/         Benchmarking and analysis scripts
├── data/
│   └── synthetic/   Synthetic tuning and test instances
├── results/         CSV results and plots
├── Makefile
├── requirements.txt
└── README.md
```

## Requirements

- Ubuntu Linux
- C++17 compiler
- GNU Make
- Boost Graph Library
- Python 3

Install system dependencies:

```bash
sudo apt update
sudo apt install -y g++ make libboost-graph-dev python3 python3-pandas python3-scipy python3-matplotlib
```

## Build

```bash
make
```

## Correctness Tests

```bash
make test
```

The test script compares solver outputs against brute-force minimum-cut solutions on small random graphs.

## Synthetic Experiments

Generate synthetic instances:

```bash
python3 scripts/generate.py
```

Run the benchmark:

```bash
make bench
```

## Vision Benchmark

The large BVZ benchmark data is not included in this repository.

Download the dataset using:

```bash
python3 scripts/download.py BVZ
```

The dataset source is Zenodo record 4905882:

https://zenodo.org/records/4905882

Run the vision benchmark:

```bash
python3 scripts/bench.py data/vision --out results/vision.csv
python3 scripts/analyze.py results/vision.csv
```

## Experimental Methodology

- Synthetic instances are divided into tuning and test sets.
- Run 0 is discarded as a warm-up.
- Runtime and peak memory are recorded.
- Maximum-flow values are checked for consistency.
- Push–Relabel heuristic variants are compared through ablation experiments.

## Results

The `results/` directory contains:

- Synthetic benchmark measurements.
- Vision benchmark measurements.
- Push–Relabel tuning experiments.
- Summary CSV files.
- Scaling plots.

## Reproducibility

The source code, scripts, synthetic instances, and experimental result files are provided to support reproducibility.

The vision benchmark must be downloaded separately before running the corresponding experiments.

## Academic Project

This repository was developed as part of an academic study of maximum-flow algorithms.

Please acknowledge the original benchmark source when reusing its data.
