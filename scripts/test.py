"""All solvers must match a brute-force minimum cut on small random graphs."""
import pathlib, random, subprocess, tempfile
from generate import write

ALGOS = "ek dinic pr pr-nogap pr-noglobal pr-plain bgl-pr bgl-bk".split()
tmp = pathlib.Path(tempfile.mkdtemp())
rng = random.Random(1)
for case in range(300):
    n = rng.randint(2, 9)
    arcs = []
    for _ in range(rng.randint(0, 25)):
        u, v = rng.sample(range(1, n + 1), 2)
        arcs.append((u, v, rng.randint(0, 20)))
    best = min(
        sum(c for u, v, c in arcs if u in S and v not in S)
        for mask in range(1 << n)
        for S in [{i + 1 for i in range(n) if mask >> i & 1}]
        if 1 in S and n not in S)
    write(tmp / "g.max", n, 1, n, arcs)
    for algo in ALGOS:
        out = subprocess.run(["./maxflow", algo, str(tmp / "g.max"), "--runs", "1"],
                             capture_output=True, text=True, timeout=10)
        assert out.returncode == 0, (case, algo, out.stderr)
        got = int(out.stdout.split(",")[2])
        assert got == best, (case, algo, got, best, arcs)
print(f"OK: 300 graphs x {len(ALGOS)} solvers")
