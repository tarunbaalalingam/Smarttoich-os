#!/usr/bin/env python3
from pathlib import Path
import sys

target = Path(sys.argv[1])
source = target.read_text(encoding="utf-8")
old = '\t\t\tmknod "/dev/$partition" b "${majmin%:*}" "${majmin#*:}"'
new = old + ' 2>/dev/null || [ -b "/dev/$partition" ]'
if source.count(old) != 1:
    raise SystemExit(f"Expected one loop partition mknod in {target}; found {source.count(old)}")
target.write_text(source.replace(old, new), encoding="utf-8")
