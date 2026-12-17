"""Run every solver on every .max file under a folder; write one CSV row per run."""
import argparse, csv, pathlib, platform, subprocess

p = argparse.ArgumentParser()
p.add_argument("folder")
p.add_argument("--out", required=True)
p.add_argument("--runs", type=int, default=5)
p.add_argument("--timeout", type=int, default=300, help="seconds per solver and instance")
p.add_argument("--freq", default="1.0", help="global relabel frequency (tune on the tuning set)")
p.add_argument("--algos", default="ek,dinic,pr,pr-nogap,pr-noglobal,pr-plain,bgl-pr,bgl-bk")
a = p.parse_args()

pathlib.Path(a.out).parent.mkdir(parents=True, exist_ok=True)
files = sorted(pathlib.Path(a.folder).rglob("*.max"))
assert files, "no .max files found"
with open(a.out, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow("instance algo run seconds flow nodes arcs peak_kb status".split())
    for path in files:
        flows = set()
        for algo in a.algos.split(","):
            try:
                out = subprocess.run(["./maxflow", algo, str(path), "--runs", str(a.runs), "--freq", a.freq],
                                     capture_output=True, text=True, timeout=a.timeout)
            except subprocess.TimeoutExpired:
                w.writerow([path.name, algo, 0, a.timeout, "", "", "", "", "timeout"]); f.flush(); print(path.name, algo, "TIMEOUT"); continue
            if out.returncode:
                w.writerow([path.name, algo, 0, "", "", "", "", "", "error"]); print("ERROR", path.name, algo, out.stderr); continue
            for line in out.stdout.split():
                run, sec, flow, n, m, kb = line.split(",")
                flows.add(flow)
                w.writerow([path.name, algo, run, sec, flow, n, m, kb, "ok"])
            f.flush()
            print(path.name, algo, "done")
        assert len(flows) <= 1, f"solvers disagree on {path.name}: {flows}"
pathlib.Path(a.out + ".machine.txt").write_text(f"{platform.platform()}\n{platform.processor()}\n" +
    subprocess.run(["g++", "--version"], capture_output=True, text=True).stdout)
