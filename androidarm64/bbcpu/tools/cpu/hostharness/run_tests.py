#!/usr/bin/env python3
"""Execution check for the bbcpu arm64 JIT's cmp->branch fold, dead cmp/test elimination and
per-flag gating. There is no native arm64 on this machine, so the host harness emits the blocks
and this runs them under Unicorn, comparing every result with x86-64 semantics.

  python run_tests.py <harness-out-dir>

Exit status 0 = every structural and execution check passed."""
import json
import os
import random
import sys

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UcError, UC_ERR_FETCH_UNMAPPED
from unicorn.arm64_const import (UC_ARM64_REG_X6, UC_ARM64_REG_X7, UC_ARM64_REG_X8,
                                 UC_ARM64_REG_X20, UC_ARM64_REG_X21, UC_ARM64_REG_X28)

BASE = 0x10000000       # where the block bytes are mapped
CPUP = 0x20000000       # the BbCpu page x28 points at
X6S, X7S, X8S = 0x6666666666666666, 0x7777777777777777, 0x123456780A5A5A5A
MASK64 = (1 << 64) - 1

CC_INDEX = {"jo": 0, "jno": 1, "jb": 2, "jnb": 3, "jz": 4, "jnz": 5, "jbe": 6, "jnbe": 7,
            "js": 8, "jns": 9, "jp": 10, "jnp": 11, "jl": 12, "jnl": 13, "jle": 14, "jnle": 15}
MAIN_CCS = [c for c in CC_INDEX if c != "jp" and c != "jnp"]

failures = []


def check(ok, msg):
    if not ok:
        failures.append(msg)


# ---- x86-64 semantics ---------------------------------------------------------------

def cmp_flags(a, b, size):
    bits = size * 8
    mask = (1 << bits) - 1
    a &= mask
    b &= mask
    res = (a - b) & mask
    cf = int(a < b)
    zf = int(res == 0)
    sf = (res >> (bits - 1)) & 1
    of = (((a ^ b) & (a ^ res)) >> (bits - 1)) & 1
    pf = int(bin(res & 0xFF).count("1") % 2 == 0)
    return res, cf, pf, zf, sf, of


def taken(cc, cf, pf, zf, sf, of):
    table = [of, 1 - of, cf, 1 - cf, zf, 1 - zf, cf | zf, 1 - (cf | zf),
             sf, 1 - sf, pf, 1 - pf, sf ^ of, 1 - (sf ^ of),
             zf | (sf ^ of), 1 - (zf | (sf ^ of))]
    return bool(table[cc])


def nibble(cf, zf, sf, of):
    """x8's bits 31:28 after save_nzcv: N=SF, Z=ZF, C=!CF, V=OF."""
    return (sf << 3) | (zf << 2) | ((1 - cf) << 1) | of


def test_pairs(size):
    bits = size * 8
    mask = (1 << bits) - 1
    msb = 1 << (bits - 1)
    edge = [(0, 0), (0, 1), (1, 0), (1, 1), (mask, 0), (0, mask), (mask, 1), (1, mask),
            (mask, mask), (msb, 0), (0, msb), (msb, 1), (1, msb), (msb, msb),
            (msb, msb - 1), (msb - 1, msb), (msb, mask), (mask, msb),
            (msb >> 1, msb), (msb, msb >> 1), (0x55, 0xAA), (0xAA, 0x55),
            (0x80, 0x7F), (0x7F, 0x80)]
    rnd = random.Random(1000 + size)
    edge += [tuple(rnd.randrange(1 << bits) for _ in range(2)) for _ in range(40)]
    return edge


# ---- structural checks (capstone + raw encodings) -----------------------------------

md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
md.detail = True


def nzcv_ops(code):
    """(mrs nzcv, msr nzcv) counts from the raw encodings."""
    mrs = msr = 0
    for i in range(0, len(code), 4):
        w = int.from_bytes(code[i:i + 4], "little")
        if w & 0xFFFFFFE0 == 0xD53B4200:
            mrs += 1
        if w & 0xFFFFFFE0 == 0xD51B4200:
            msr += 1
    return mrs, msr


def written_regs(code):
    """Architectural registers the block writes, among x6/x7/x8."""
    out = set()
    for insn in md.disasm(code, BASE):
        try:
            _, writes = insn.regs_access()
        except Exception:
            continue
        for r in writes:
            name = (md.reg_name(r) or "").upper()
            if name in ("X6", "W6", "X7", "W7", "X8", "W8"):
                out.add(name[-1])
    return out


def structural(blocks, codes):
    # The fold drops the cmp's save of NZCV and the branch's reload of it: 4 instructions.
    for size in (1, 2, 4, 8):
        for cc in MAIN_CCS:
            fold = codes[f"cmp{size}_{cc}_fold"]
            nofold = codes[f"cmp{size}_{cc}_nofold"]
            check(len(nofold) - len(fold) == 16,
                  f"cmp{size}_{cc}: nofold-fold = {len(nofold) - len(fold)}, want 16")
            check(nzcv_ops(fold) == (0, 0), f"cmp{size}_{cc}_fold: {nzcv_ops(fold)} mrs/msr, want 0/0")
            check(nzcv_ops(nofold) == (1, 1), f"cmp{size}_{cc}_nofold: {nzcv_ops(nofold)}, want 1/1")
            check(written_regs(fold) == set(), f"cmp{size}_{cc}_fold writes {written_regs(fold)}")
            check(written_regs(nofold) == {"8"}, f"cmp{size}_{cc}_nofold writes {written_regs(nofold)}")

    # A successor that reads CF forbids the fold.
    for tag in ("jz", "jb"):
        code = codes[f"cmp8_{tag}_cflive"]
        check(nzcv_ops(code) == (1, 1), f"cmp8_{tag}_cflive: {nzcv_ops(code)}, want 1/1")
        check(written_regs(code) == {"8"}, f"cmp8_{tag}_cflive writes {written_regs(code)}")

    # A dead compare emits nothing at all: the block is the unconditional jump either way.
    # Only the last instruction differs: `b exit_stub` is PC-relative to where the block sits
    # in the JIT buffer, so its displacement alone changes.
    def body_words(code):
        return code[:-4]

    check(body_words(codes["dead_cmp8_jmp"]) == body_words(codes["nop_jmp"]),
          "dead_cmp8_jmp differs from nop_jmp")
    check(body_words(codes["dead_test8_jmp"]) == body_words(codes["nop_jmp"]),
          "dead_test8_jmp differs from nop_jmp")
    for name in ("dead_cmp8_jmp", "dead_test8_jmp", "nop_jmp"):
        check(nzcv_ops(codes[name]) == (0, 0) and written_regs(codes[name]) == set(),
              f"{name}: NZCV ops {nzcv_ops(codes[name])}, writes {written_regs(codes[name])}")
    check(len(codes["live_cmp8_jmp"]) - len(codes["dead_cmp8_jmp"]) == 16,
          "live_cmp8_jmp is not dead_cmp8_jmp + 16")

    # Per-flag gating: which of x8/x7 (FRES) an add has to update.
    check(nzcv_ops(codes["add8_jz"]) == (1, 1), f"add8_jz: {nzcv_ops(codes['add8_jz'])}")
    check(written_regs(codes["add8_jz"]) == {"8"},
          f"add8_jz writes {written_regs(codes['add8_jz'])}, want only x8")
    check(nzcv_ops(codes["add8_jp"]) == (0, 0), f"add8_jp: {nzcv_ops(codes['add8_jp'])}")
    check(written_regs(codes["add8_jp"]) == {"7"},
          f"add8_jp writes {written_regs(codes['add8_jp'])}, want only x7")
    check(written_regs(codes["add8_jz_cflive2"]) == {"8"},
          f"add8_jz_cflive2 writes {written_regs(codes['add8_jz_cflive2'])}, want only x8")

    # setz reloads x8 (it has no fold), the parity branch reads FRES instead.
    check(nzcv_ops(codes["cmp8_setz"]) == (1, 1), f"cmp8_setz: {nzcv_ops(codes['cmp8_setz'])}")
    check(nzcv_ops(codes["cmp8_jp"]) == (0, 0), f"cmp8_jp: {nzcv_ops(codes['cmp8_jp'])}")
    check(written_regs(codes["cmp8_jp"]) == {"7"},
          f"cmp8_jp writes {written_regs(codes['cmp8_jp'])}, want only x7")


# ---- execution under Unicorn --------------------------------------------------------

def main(outdir):
    with open(os.path.join(outdir, "manifest.json")) as f:
        man = json.load(f)
    off_rip = man["off_rip"]
    codes = {}
    for b in man["blocks"]:
        with open(os.path.join(outdir, b["file"]), "rb") as f:
            codes[b["name"]] = f.read()
    blocks = {b["name"]: b for b in man["blocks"]}

    structural(blocks, codes)

    def run(uc, code, a, b):
        """Run one block with r1=a, r2=b; return (faulted, rip, {reg: value})."""
        uc.mem_write(BASE, code)
        uc.mem_write(CPUP + off_rip, b"\0" * 8)
        uc.reg_write(UC_ARM64_REG_X20, a & MASK64)
        uc.reg_write(UC_ARM64_REG_X21, b & MASK64)
        uc.reg_write(UC_ARM64_REG_X6, X6S)
        uc.reg_write(UC_ARM64_REG_X7, X7S)
        uc.reg_write(UC_ARM64_REG_X8, X8S)
        uc.reg_write(UC_ARM64_REG_X28, CPUP)
        err = None
        try:
            uc.emu_start(BASE, 0, count=20000)
        except UcError as e:
            err = e.errno
        rip = int.from_bytes(uc.mem_read(CPUP + off_rip, 8), "little")
        regs = {6: uc.reg_read(UC_ARM64_REG_X6) & MASK64,
                7: uc.reg_read(UC_ARM64_REG_X7) & MASK64,
                8: uc.reg_read(UC_ARM64_REG_X8) & MASK64,
                20: uc.reg_read(UC_ARM64_REG_X20) & MASK64,
                21: uc.reg_read(UC_ARM64_REG_X21) & MASK64}
        return err, rip, regs

    def expect_run(name, pairs, body):
        code = codes[name]
        # A fresh emulator per block: Unicorn does not invalidate its translation blocks on
        # mem_write, so a reused instance would keep executing the previous block's code.
        uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        uc.mem_map(BASE, 0x20000)
        uc.mem_map(CPUP, 0x10000)
        for (a, b) in pairs:
            err, rip, regs = run(uc, code, a, b)
            where = f"{name} r1={a:#x} r2={b:#x}"
            check(err == UC_ERR_FETCH_UNMAPPED,
                  f"{where}: stopped with err={err}, want the exit fetch fault")
            body(where, a, b, rip, regs)

    # cmp r1, r2; jcc (with and without a nop in between: fold vs. reload of x8).
    for size in (1, 2, 4, 8):
        mask = (1 << (size * 8)) - 1
        for cc in MAIN_CCS:
            idx = CC_INDEX[cc]
            for variant in ("fold", "nofold"):
                name = f"cmp{size}_{cc}_{variant}"
                blk = blocks[name]

                def body(where, a, b, rip, regs, idx=idx, mask=mask, variant=variant):
                    res, cf, pf, zf, sf, of = cmp_flags(a, b, 4 if size == 4 else size)
                    want = blk["target"] if taken(idx, cf, pf, zf, sf, of) else blk["next"]
                    check(rip == want, f"{where}: rip={rip:#x}, want {want:#x}")
                    check(regs[21] == b, f"{where}: r2 clobbered -> {regs[21]:#x}")
                    check(regs[20] == a, f"{where}: cmp wrote r1 -> {regs[20]:#x}")
                    if variant == "nofold":
                        want_x8 = X8S | (nibble(cf, zf, sf, of) << 28)
                        check(regs[8] == want_x8,
                              f"{where}: x8={regs[8]:#x}, want {want_x8:#x}")
                    else:
                        check(regs[8] == X8S,
                              f"{where}: fold still wrote x8 -> {regs[8]:#x}")
                    check(regs[7] == X7S, f"{where}: x7 written -> {regs[7]:#x}")
                    check(regs[6] == X6S, f"{where}: x6 written -> {regs[6]:#x}")

                expect_run(name, test_pairs(size), body)

    # The same branch with a successor that reads CF: no fold, x8 must hold the flags.
    for cc in ("jz", "jb"):
        name = f"cmp8_{cc}_cflive"
        blk = blocks[name]

        def body(where, a, b, rip, regs, cc=cc, blk=blk):
            res, cf, pf, zf, sf, of = cmp_flags(a, b, 8)
            want = blk["target"] if taken(CC_INDEX[cc], cf, pf, zf, sf, of) else blk["next"]
            check(rip == want, f"{where}: rip={rip:#x}, want {want:#x}")
            want_x8 = X8S | (nibble(cf, zf, sf, of) << 28)
            check(regs[8] == want_x8, f"{where}: x8={regs[8]:#x}, want {want_x8:#x}")

        expect_run(name, test_pairs(8), body)

    # Dead compare / test / nop in front of an unconditional jump: always the target.
    for name in ("dead_cmp8_jmp", "dead_test8_jmp", "nop_jmp", "live_cmp8_jmp"):
        blk = blocks[name]

        def body(where, a, b, rip, regs, name=name, blk=blk):
            check(rip == blk["target"], f"{where}: rip={rip:#x}, want {blk['target']:#x}")
            check(regs[20] == a and regs[21] == b, f"{where}: registers changed")
            if name == "live_cmp8_jmp":
                res, cf, pf, zf, sf, of = cmp_flags(a, b, 8)
                want_x8 = X8S | (nibble(cf, zf, sf, of) << 28)
                check(regs[8] == want_x8, f"{where}: x8={regs[8]:#x}, want {want_x8:#x}")
            else:
                check(regs[8] == X8S, f"{where}: x8 written -> {regs[8]:#x}")
            check(regs[7] == X7S, f"{where}: x7 written -> {regs[7]:#x}")
            check(regs[6] == X6S, f"{where}: x6 written -> {regs[6]:#x}")

        expect_run(name, test_pairs(8), body)

    # add r1, r2; jz/jp: only the flags the branch reads may be materialised.
    for name, cc in (("add8_jz", "jz"), ("add8_jz_cflive", "jz"),
                     ("add8_jz_cflive2", "jz"), ("add8_jp", "jp")):
        blk = blocks[name]

        def body(where, a, b, rip, regs, cc=cc, blk=blk):
            res = (a + b) & MASK64
            cf = int((a + b) > MASK64)
            zf = int(res == 0)
            sf = (res >> 63) & 1
            of = ((~(a ^ b) & (a ^ res)) >> 63) & 1
            pf = int(bin(res & 0xFF).count("1") % 2 == 0)
            want = blk["target"] if taken(CC_INDEX[cc], cf, pf, zf, sf, of) else blk["next"]
            check(rip == want, f"{where}: rip={rip:#x}, want {want:#x}")
            check(regs[20] == res, f"{where}: r1={regs[20]:#x}, want {res:#x}")
            check(regs[21] == b, f"{where}: r2 clobbered -> {regs[21]:#x}")
            if cc == "jp":
                check(regs[7] == res, f"{where}: x7={regs[7]:#x}, want result {res:#x}")
                check(regs[8] == X8S, f"{where}: x8 written -> {regs[8]:#x}")
            else:
                check(regs[7] == X7S, f"{where}: x7 written -> {regs[7]:#x}")
                want_x8 = X8S | (nibble(cf, zf, sf, of) << 28)
                check(regs[8] == want_x8, f"{where}: x8={regs[8]:#x}, want {want_x8:#x}")
            check(regs[6] == X6S, f"{where}: x6 written -> {regs[6]:#x}")

        expect_run(name, test_pairs(8), body)

    # cmp; setz r1b: reads x8 (not the hardware flags) and writes only the low byte of r1.
    blk = blocks["cmp8_setz"]

    def body(where, a, b, rip, regs):
        res, cf, pf, zf, sf, of = cmp_flags(a, b, 8)
        check(rip == blk["next"], f"{where}: rip={rip:#x}, want {blk['next']:#x}")
        want_r1 = (a & ~0xFF) | zf
        check(regs[20] == want_r1, f"{where}: r1={regs[20]:#x}, want {want_r1:#x}")
        want_x8 = X8S | (nibble(cf, zf, sf, of) << 28)
        check(regs[8] == want_x8, f"{where}: x8={regs[8]:#x}, want {want_x8:#x}")
        check(regs[7] == X7S and regs[6] == X6S, f"{where}: x7/x6 written")

    expect_run("cmp8_setz", test_pairs(8), body)

    # cmp; jp: the parity branch reads FRES, so x8 is never touched.
    blk = blocks["cmp8_jp"]

    def body(where, a, b, rip, regs):
        res, cf, pf, zf, sf, of = cmp_flags(a, b, 8)
        want = blk["target"] if pf else blk["next"]
        check(rip == want, f"{where}: rip={rip:#x}, want {want:#x}")
        check(regs[7] == res, f"{where}: x7={regs[7]:#x}, want result {res:#x}")
        check(regs[8] == X8S, f"{where}: x8 written -> {regs[8]:#x}")
        check(regs[6] == X6S, f"{where}: x6 written -> {regs[6]:#x}")

    expect_run("cmp8_jp", test_pairs(8), body)

    # ---- report ----
    total = len(codes)
    if failures:
        print(f"FAIL: {len(failures)} problem(s) across {total} blocks")
        for m in failures[:60]:
            print("  -", m)
        if len(failures) > 60:
            print(f"  ... and {len(failures) - 60} more")
        return 1
    print(f"OK: {total} blocks: structural checks and all execution runs passed")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: run_tests.py <harness-out-dir>")
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
