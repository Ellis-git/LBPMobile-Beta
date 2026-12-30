"""Append files to an APK produced by aapt2 link: <apk> <src>=<entry> ..."""
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZIP_STORED

apk = Path(sys.argv[1])
pairs = []
for item in sys.argv[2:]:
    src, entry = item.split("=", 1)
    pairs.append((Path(src), entry))
with ZipFile(apk, "a") as z:
    for src, entry in pairs:
        # The linker reads native libraries straight out of a stored, aligned entry.
        method = ZIP_STORED if entry.startswith("lib/") else ZIP_DEFLATED
        z.write(src, entry, compress_type=method)
        print("added", entry, "from", src)
