import zipfile, os, sys

SRC = r"C:\Users\pc\Desktop\ios-toolchain\sdks-master.zip"
DST = r"C:\Users\pc\Desktop\ios-toolchain\sdks-deref.zip"

S_IFMT, S_IFLNK = 0o170000, 0o120000

def is_symlink(zi):
    return ((zi.external_attr >> 16) & S_IFMT) == S_IFLNK

print("reading %s" % SRC, flush=True)
zin = zipfile.ZipFile(SRC, 'r')
infos = zin.infolist()
print("entries: %d" % len(infos), flush=True)

files, symlinks, dirs = {}, {}, set()

for zi in infos:
    p = zi.filename.replace('\\', '/')
    if p.endswith('/'):
        dirs.add(p.rstrip('/'))
        continue
    if is_symlink(zi):
        with zin.open(zi) as f:
            symlinks[p] = f.read().decode('utf-8', 'replace').strip()
    else:
        files[p] = zi
    d = os.path.dirname(p)
    while d:
        dirs.add(d)
        d = os.path.dirname(d)

print("files=%d symlinks=%d dirs=%d" % (len(files), len(symlinks), len(dirs)), flush=True)

def resolve(p, target, depth=0):
    if depth > 24:
        return None
    if target.startswith('/'):
        cand = 'sdks-master' + target
    else:
        cand = os.path.normpath(os.path.join(os.path.dirname(p), target))
    cand = cand.replace('\\', '/').lstrip('./')
    if cand in symlinks:
        return resolve(cand, symlinks[cand], depth + 1)
    return cand

file_repl = {}   # symlink path -> source file entry path
dir_repl = {}    # symlink path -> resolved dir prefix
dangling = []

for p, t in symlinks.items():
    r = resolve(p, t)
    if r is None:
        dangling.append((p, t, 'chain-too-deep'))
    elif r in files:
        file_repl[p] = r
    else:
        pref = r + '/'
        kids = [k for k in files if k.startswith(pref)]
        if kids:
            dir_repl[p] = (r, kids)
        else:
            dangling.append((p, t, r))

print("symlink->file: %d   symlink->dir: %d   dangling: %d"
      % (len(file_repl), len(dir_repl), len(dangling)), flush=True)
for d in dangling[:15]:
    print("   DANGLING %s -> %s (%s)" % d, flush=True)

# Build the full list of (output_path, source_zinfo or raw bytes)
out_items = []   # (outpath, zinfo_or_None, data_or_None)
seen_out = set()

for zi in infos:
    p = zi.filename.replace('\\', '/')
    if p.endswith('/'):
        continue
    if is_symlink(zi):
        continue
    if p in seen_out:
        continue
    seen_out.add(p)
    out_items.append((p, zi, None))

for p, srcpath in file_repl.items():
    if p in seen_out:
        continue
    seen_out.add(p)
    out_items.append((p, files[srcpath], None))

for p, (root, kids) in dir_repl.items():
    for k in kids:
        op = p + '/' + k[len(root) + 1:]
        if op in seen_out:
            continue
        seen_out.add(op)
        out_items.append((op, files[k], None))

print("output entries: %d" % len(out_items), flush=True)

if os.path.exists(DST):
    os.remove(DST)

print("writing %s" % DST, flush=True)
zout = zipfile.ZipFile(DST, 'w', zipfile.ZIP_DEFLATED, compresslevel=6)
for outpath, zi, _ in out_items:
    new = zipfile.ZipInfo(outpath, date_time=zi.date_time)
    new.compress_type = zipfile.ZIP_DEFLATED
    new.external_attr = zi.external_attr
    with zin.open(zi) as fsrc:
        with zout.open(new, 'w') as fdst:
            while True:
                buf = fsrc.read(1 << 20)
                if not buf:
                    break
                fdst.write(buf)
zout.close()
zin.close()

sz = os.path.getsize(DST)
print("DONE %s  %.1f MB" % (DST, sz / 1048576.0), flush=True)
