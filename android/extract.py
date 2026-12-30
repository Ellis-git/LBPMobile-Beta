#!/usr/bin/env python3
"""Extract a GitHub codeload tarball into a directory, on Windows.

Windows tar.exe aborts on the symlinks these archives contain ("Can't create
... Invalid argument"), so extract here instead: the single root component is
stripped (codeload names it <repo>-<tag>, with a leading v dropped), symlinks
and hardlinks become copies of their in-archive target when it exists (and are
skipped with a note when it does not), and a bad member never aborts the rest.
Everything lands in <dest>.part first, so <dest> is only ever complete.

usage: python extract.py <tarball> <dest>
"""
import os
import shutil
import sys
import tarfile


def extract(tarball: str, dest: str) -> None:
    part = dest + ".part"
    if os.path.isdir(part):
        shutil.rmtree(part)
    os.makedirs(part)
    members = {}
    skipped = []
    with tarfile.open(tarball, "r:*") as tf:
        for m in tf.getmembers():
            parts = m.name.split("/")
            if len(parts) < 2 or parts[0] == "" or ".." in parts:
                continue
            rel = "/".join(parts[1:])
            if not rel:
                continue
            members[rel] = m
            target = os.path.join(part, *parts[1:])
            if m.isdir():
                os.makedirs(target, exist_ok=True)
            elif m.isfile():
                os.makedirs(os.path.dirname(target), exist_ok=True)
                src = tf.extractfile(m)
                with open(target, "wb") as out:
                    shutil.copyfileobj(src, out)
            elif m.issym() or m.islnk():
                # Resolve the link inside the archive: <dir of member>/<target>.
                base = "/".join(parts[1:-1])
                tparts = (base + "/" + m.linkname).split("/")
                clean = []
                for p in tparts:
                    if p in ("", "."):
                        continue
                    if p == "..":
                        if clean:
                            clean.pop()
                        continue
                    clean.append(p)
                trel = "/".join(clean)
                tm = members.get(trel)
                if tm is not None and tm.isfile():
                    os.makedirs(os.path.dirname(target), exist_ok=True)
                    src = tf.extractfile(tm)
                    with open(target, "wb") as out:
                        shutil.copyfileobj(src, out)
                else:
                    skipped.append(m.name)
            # Devices, fifos, etc.: not needed by any build here.
    if os.path.isdir(dest):
        shutil.rmtree(dest)
    os.rename(part, dest)
    for name in skipped:
        print("note: link without in-archive target, skipped: %s" % name)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    extract(sys.argv[1], sys.argv[2])
    print("extracted %s -> %s" % (sys.argv[1], sys.argv[2]))
