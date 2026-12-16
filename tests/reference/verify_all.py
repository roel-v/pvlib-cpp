"""Regenerate all offline fixtures and numerical tables outside the source tree."""
from pathlib import Path
import runpy
import sys
import hashlib

reference = Path(__file__).resolve().parent
repo = reference.parents[1]
source, output = map(lambda x: Path(x).resolve(), sys.argv[1:])
if repo == output or repo in output.parents:
    raise ValueError("Choose an out-of-source scratch directory")
if not (source / "tests" / "data").is_dir():
    raise ValueError("Expected the extracted pvlib-python 0.16.1 sdist")
output.mkdir()
checked = 0


def compare(original, fresh):
    global checked
    digest = lambda path: hashlib.sha256(path.read_bytes()).digest()
    if digest(original) != digest(fresh):
        raise ValueError(f"Different content in {original}")
    checked += 1


def generate(name, dest):
    script = reference / (name + ".py")
    sys.modules.pop("scalar_cases", None)
    sys.argv = [str(script), str(dest), str(source)]
    runpy.run_path(str(script), run_name="__main__")


baseline = {"vectors": "generate", "spa": "generate_spa", "utc_dc": "generate_utc_dc"}
fixtures = sorted(p.parent for p in (repo / "tests/data").glob("*/manifest.txt"))
for folder in fixtures:
    dest = output / folder.name
    generate(baseline.get(folder.name, folder.name), dest)
    if {p.name for p in folder.iterdir()} != {p.name for p in dest.iterdir()}:
        raise ValueError(f"File set changed for {folder.name}")
    for path in folder.iterdir():
        compare(path, dest / path.name)
tables = sorted((repo / "src").glob("*.inc"))
for table in tables:
    dest = output / table.name
    generate(table.stem, dest)
    compare(table, dest)
print(f"Verified {len(fixtures)} suites and {len(tables)} tables, {checked} files")
