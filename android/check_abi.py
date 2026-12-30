"""Report the ELF machine of every member of every library in an Android prefix.

Static archives are scanned member by member, so a library that mixes architectures
(or is entirely the wrong one) is reported as such rather than passing a first-member
sample. Usage: check_abi.py <prefix>/lib [expected-machine]
"""
import struct
import sys
from collections import Counter
from pathlib import Path

MACHINES = {0x03: "x86", 0x3E: "x86-64", 0xB7: "aarch64", 0x28: "arm", 0xF3: "riscv"}


def machine_of(blob: bytes) -> str | None:
    if len(blob) < 20 or blob[:4] != b"\x7fELF":
        return None
    return MACHINES.get(struct.unpack_from("<H", blob, 18)[0])


def archive_members(data: bytes):
    """Yield (name, body) for each member of a System V or BSD archive."""
    if not data.startswith(b"!<arch>\n"):
        return
    off = 8
    long_names = b""
    while off + 60 <= len(data):
        header = data[off:off + 60]
        if header[58:60] != b"`\n":
            return
        name = header[0:16].decode("ascii", "replace").strip()
        try:
            size = int(header[48:58].decode("ascii", "replace").strip())
        except ValueError:
            return
        body_off = off + 60
        if body_off + size > len(data):
            return
        body = data[body_off:body_off + size]
        if name == "//":
            long_names = body
        elif name.startswith("#1/"):
            # BSD: the real name is the first N bytes stored in the body.
            try:
                namelen = int(name[3:])
            except ValueError:
                namelen = 0
            yield body[namelen:namelen + 256].split(b"\0", 1)[0].decode("ascii", "replace"), body[namelen:]
        elif name in ("/", "/SYM64/"):
            pass  # symbol table
        elif name.startswith("/") and name[1:].isdigit() and long_names:
            start = int(name[1:])
            end = long_names.find(b"\n", start)
            if end < 0:
                end = len(long_names)
            yield long_names[start:end].rstrip(b"/").decode("ascii", "replace"), body
        else:
            yield name, body
        off = body_off + size
        if off % 2:
            off += 1


def main() -> int:
    root = Path(sys.argv[1])
    expected = sys.argv[2] if len(sys.argv) > 2 else None
    bad = 0
    for path in sorted(list(root.glob("*.a")) + list(root.glob("*.so"))):
        if path.is_symlink():
            continue
        data = path.read_bytes()
        if path.suffix == ".so":
            m = machine_of(data)
            machines = Counter({m: 1}) if m else Counter()
        else:
            machines = Counter(m for _, body in archive_members(data) if (m := machine_of(body)))
        summary = ", ".join("%s x%d" % (m, n) for m, n in machines.most_common())
        wrong = expected and any(m != expected for m in machines)
        if wrong or not machines:
            bad += 1
        print("%-24s %-28s %s" % (path.name, summary or "no ELF members", "<-- WRONG" if wrong else ""))
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
