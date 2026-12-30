import sys, tarfile
with tarfile.open(sys.argv[1], "r:*") as t:
    for m in t.getmembers():
        if m.issym() or m.islnk():
            print(m.name, "->", m.linkname)
