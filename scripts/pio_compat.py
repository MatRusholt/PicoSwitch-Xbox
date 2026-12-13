"""Strip the SDK 2.x-only struct member when using a recent external pioasm."""
from pathlib import Path
import sys

path = Path(sys.argv[1])
raw = path.read_bytes()
lines = raw.splitlines(keepends=True)
compatible = b"".join(line for line in lines if not line.lstrip().startswith(b".pio_version ="))
if compatible != raw:
    path.write_bytes(compatible)
