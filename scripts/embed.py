"""Convert the self-contained phone page to a C string."""
import json
from pathlib import Path
import sys

html = Path(sys.argv[1]).read_text(encoding="utf-8")
Path(sys.argv[2]).write_text(json.dumps(html, ensure_ascii=False), encoding="utf-8")
