"""Point a fresh AVD at the settings the working LBPPC x86_64 AVD uses.

Usage: configure_arm64_avd.py <path-to-config.ini>
"""
import sys
from pathlib import Path

# The working LBPPC_x86_64 AVD runs with host GPU passthrough (Vulkan through the RTX 3070)
# and enough RAM for the 191 MB libmain.so; its data partition holds the 14.47 GB dump.
SETTINGS = {
    "disk.dataPartition.size": "32G",   # fresh AVD default is 800M: far too small for the dump
    "hw.ramSize": "4096",
    "hw.gpu.enabled": "yes",
    "hw.gpu.mode": "host",              # Vulkan comes from the host driver, not a guest GL ES
}


def main() -> int:
    path = Path(sys.argv[1])
    text = path.read_text(encoding="utf-8")
    out = []
    seen = set()
    for line in text.splitlines(keepends=True):
        body = line.rstrip("\r\n")
        eol = line[len(body):]
        if "=" in body:
            key = body.split("=", 1)[0].strip()
            if key in SETTINGS:
                out.append(f"{key}={SETTINGS[key]}{eol}")
                seen.add(key)
                continue
        out.append(line)
    missing = set(SETTINGS) - seen
    if missing:
        print("not present in config (appended):", ", ".join(sorted(missing)))
        for key in sorted(missing):
            out.append(f"{key}={SETTINGS[key]}\n")
    path.write_text("".join(out), encoding="utf-8")
    for key in SETTINGS:
        print(f"  {key}={SETTINGS[key]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
