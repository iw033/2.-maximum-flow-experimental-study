"""Download vision instances (DIMACS) from Zenodo record 4905882 into data/vision."""
import pathlib, sys, urllib.request, zipfile

sets = sys.argv[1:] or ["BVZ"]
root = pathlib.Path("data/vision"); root.mkdir(parents=True, exist_ok=True)

def unpack(z, dest):
    with zipfile.ZipFile(z) as f:
        f.extractall(dest)
    for inner in dest.rglob("*.zip"):
        if inner != z:
            unpack(inner, inner.with_suffix(""))
            inner.unlink()

for name in sets:
    z = root / f"dimacs_{name}.zip"
    if not z.exists():
        print("downloading", name)
        urllib.request.urlretrieve(f"https://zenodo.org/records/4905882/files/{z.name}?download=1", z)
    unpack(z, root / name)
print("done. Keep some instances for tuning and the rest for testing.")
