from pathlib import Path
for name in ("push.ps1", "push-data.ps1"):
    p = Path(__file__).resolve().parent.parent / "android" / name
    t = p.read_text(encoding="utf-8")
    old = '& $adb push (Join-Path $root \'out\') "$prefix/out"'
    new = '& $adb push ((Join-Path $root \'out\') + [IO.Path]::DirectorySeparatorChar + \'.\') "$prefix/out"'
    if t.count(old) != 1:
        raise SystemExit("%s anchor: %d" % (name, t.count(old)))
    p.write_text(t.replace(old, new, 1), encoding="utf-8")
    print("fixed", name)
