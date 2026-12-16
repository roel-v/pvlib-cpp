"""Exercise the upstream suite and compare native replay data without editing the checkout."""

import subprocess
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
pinned = here.parent / "upstream"
source, scratch = (Path(arg).resolve() for arg in sys.argv[1:])
if not (source / "tests/test_pvsystem.py").is_file() or source.name != "pvlib-0.16.1":
    raise ValueError("Supply the verified extracted pvlib-0.16.1 source directory")
if scratch.is_relative_to(here.parents[1]):
    raise ValueError("Use a new scratch directory outside the project")
scratch.mkdir()
record = scratch / "observed"
generated = scratch / "generated"
subprocess.run(
    [sys.executable, "-B", here / "observe.py", record], cwd=source, check=True
)
subprocess.run(
    [sys.executable, "-B", here / "replay.py", record, generated], check=True
)
for path in generated.iterdir():
    if path.read_bytes() != (pinned / path.name).read_bytes():
        raise ValueError(f"Different content in {path.name}")
print("Upstream node ledger and native replay data match")
