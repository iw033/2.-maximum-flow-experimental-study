"""Seeded synthetic instances in DIMACS format (GENRMF family and random grids)."""
import pathlib, random

def write(path, n, s, t, arcs):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w") as f:
        f.write(f"p max {n} {len(arcs)}\nn {s} s\nn {t} t\n")
        f.writelines(f"a {u} {v} {c}\n" for u, v, c in arcs)

def genrmf(a, b, c1, c2, seed):
    """b square frames of a*a nodes; random permutation arcs between frames."""
    rng, arcs = random.Random(seed), []
    node = lambda x, y, z: z * a * a + y * a + x + 1
    for z in range(b):
        for y in range(a):
            for x in range(a):
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    if 0 <= x + dx < a and 0 <= y + dy < a:
                        arcs.append((node(x, y, z), node(x + dx, y + dy, z), c2 * a * a))
        if z + 1 < b:
            perm = list(range(a * a)); rng.shuffle(perm)
            arcs += [(z * a * a + i + 1, (z + 1) * a * a + p + 1, rng.randint(c1, c2)) for i, p in enumerate(perm)]
    return a * a * b, 1, a * a * b, arcs

def rlg(side, seed):
    """Washington-style random level graph: 3 arcs from each node into the next level."""
    rng, arcs, n = random.Random(seed), [], side * side + 2
    s, t = n - 1, n
    for x in range(side):
        for y in range(side):
            u = x * side + y + 1
            if x == 0:
                arcs.append((s, u, 30000))
            if x == side - 1:
                arcs.append((u, t, 30000))
            else:
                arcs += [(u, (x + 1) * side + v + 1, rng.randint(1, 10000)) for v in rng.sample(range(side), 3)]
    return n, s, t, arcs

def grid(side, seed):
    """Vision-like 4-connected grid with random terminal arcs."""
    rng, arcs, n = random.Random(seed), [], side * side + 2
    s, t = n - 1, n
    for y in range(side):
        for x in range(side):
            u = y * side + x + 1
            w = rng.randint(-100, 100)
            arcs.append((s, u, w) if w > 0 else (u, t, -w))
            for v in ([u + 1] if x + 1 < side else []) + ([u + side] if y + 1 < side else []):
                arcs += [(u, v, rng.randint(1, 50)), (v, u, rng.randint(1, 50))]
    return n, s, t, arcs

if __name__ == "__main__":
    root = pathlib.Path("data/synthetic")
    for split, base in (("tune", 100), ("test", 200)):
        for i in range(3):
            for a in (8, 12, 16):
                write(root / split / f"rmf-a{a}-s{base+i}.max", *genrmf(a, a, 1, 100, base + i))
            for side in (32, 64, 128):
                write(root / split / f"rlg-{side}-s{base+i}.max", *rlg(side, base + i))
                write(root / split / f"grid-{side}-s{base+i}.max", *grid(side, base + i))
    print("done:", root)
