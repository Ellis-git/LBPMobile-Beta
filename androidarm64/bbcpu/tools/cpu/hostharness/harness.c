/* SPDX-License-Identifier: MPL-2.0 */
/* Host harness for bbcpu's arm64 JIT: builds jit_arm64.c for the host (the command line sets
 * __aarch64__ and __ANDROID__, so the translation body compiles) and emits hand-built guest
 * blocks as raw arm64 for run_tests.py to execute under Unicorn.
 *
 * The decoder and the interpreter are stubbed: blocks are built here by hand, so Zydis is only
 * needed for its headers and for one string function. Nothing this emits runs on the host.
 *
 *   harness <outdir>  ->  <outdir>/manifest.json and <outdir>/<name>.bin per block
 *
 * The guest blocks are laid out so that a comparison of the emitted byte counts is exact:
 * every address they load is a single nonzero 16-bit chunk, so a64_mov_imm is always one
 * instruction (a64.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jit_arm64.c"

/* ---- host mmap shim (shim/sys/mman.h) ---- */
void *mmap(void *addr, size_t length, int prot, int flags, int fd, long offset) {
    (void)addr; (void)prot; (void)flags; (void)fd; (void)offset;
    void *p = malloc(length);
    return p ? p : MAP_FAILED;
}
int munmap(void *addr, size_t length) { (void)length; free(addr); return 0; }

/* ---- stubs: the harness translates, it never runs the interpreter or the dispatcher ---- */
static BbBlock *g_succ; /* the block a branch's target resolves to (it shapes flag liveness) */

const BbBlock *bbcpu_block(uint64_t rip) { (void)rip; return g_succ; }
int bbcpu_is_guest_code(uint64_t address) { (void)address; return 1; }
uint64_t bbcpu_step(BbCpu *cpu, const BbInsn *in) { (void)cpu; (void)in; abort(); }
uint64_t bbcpu_step_insn(BbCpu *cpu, const BbInsn *in) { (void)cpu; (void)in; abort(); }
void bbcpu_call_host_at_rip(BbCpu *cpu) { (void)cpu; abort(); }
void bbcpu_run(BbCpu *cpu, uint64_t stop) { (void)cpu; (void)stop; abort(); }
void bbcpu_guard_return(BbCpu *cpu) { (void)cpu; abort(); }
void bbcpu_run_probe(BbCpu *cpu) { (void)cpu; abort(); }
void bbcpu_call_native(BbCpu *cpu, const void *fn) { (void)cpu; (void)fn; abort(); }
void bbcpu_watch_dump(void) {}
int bbcpu_record_armed;
int bbcpu_record_target(uint64_t rip) { (void)rip; return 0; }
int bbcpu_native_count;
const void *bbcpu_native_at(uint64_t address) { (void)address; return NULL; }
int bbcpu_recomp_count;
RcFn bbcpu_recomp_at(uint64_t address) { (void)address; return NULL; }
uint64_t bbcpu_recomp_calls;
int bbcpu_recomp_threads_filtered;
int bbcpu_recomp_thread_named(void) { return 0; }
int bbcpu_probe_count;
int bbcpu_probe_at(uint64_t address) { (void)address; return 0; }
void (*bbcpu_return_hook)(BbCpu *cpu);
const char *ZydisMnemonicGetString(ZydisMnemonic mnemonic) { (void)mnemonic; return "?"; }
uint64_t bb_image_base;
void bbcpu_tsc_scale(uint64_t *num, uint64_t *den) { *num = 1; *den = 1; }

/* ---- hand-built guest instructions ---- */

static void op_reg(BbOp *o, int size, int reg) {
    o->type = OP_REG; o->size = (uint8_t)size; o->kind = RK_GPR; o->reg = (uint8_t)reg;
}
static void op_imm(BbOp *o, int size, int64_t v) {
    o->type = OP_IMM; o->size = (uint8_t)size; o->kind = RK_GPR; o->disp = v;
}
/* cmp/test/add r1, r2: reads no flags, writes all of them. */
static void i_alu2(BbInsn *in, ZydisMnemonic m, int size) {
    in->mnemonic = m;
    in->length = 4; in->count = 2; in->opsize = (uint8_t)size;
    in->fwrites = (uint16_t)FLAGS_ALL;
    op_reg(&in->op[0], size, 1);
    op_reg(&in->op[1], size, 2);
}
static void i_nop(BbInsn *in) { in->mnemonic = ZYDIS_MNEMONIC_NOP; in->length = 1; }
static void i_jmp(BbInsn *in, int64_t disp) {
    in->mnemonic = ZYDIS_MNEMONIC_JMP;
    in->length = 5; in->count = 1; in->branch = 1;
    op_imm(&in->op[0], 8, disp);
}
static void i_jcc(BbInsn *in, ZydisMnemonic m, int64_t disp, uint16_t freads) {
    in->mnemonic = m;
    in->length = 6; in->count = 1; in->branch = 1;
    in->freads = freads;
    op_imm(&in->op[0], 8, disp);
}
/* setz r1b: reads ZF, writes the low byte of r1. */
static void i_setcc(BbInsn *in, ZydisMnemonic m, uint16_t freads) {
    in->mnemonic = m;
    in->length = 3; in->count = 1;
    in->freads = freads;
    op_reg(&in->op[0], 1, 1);
}
/* A successor block: reads `freads` before writing every flag (so flags_in stops there). */
static void i_succ(BbInsn *in, uint16_t freads) {
    in->mnemonic = ZYDIS_MNEMONIC_MOV;
    in->length = 3; in->count = 2;
    in->freads = freads;
    in->fwrites = (uint16_t)FLAGS_ALL;
    op_reg(&in->op[0], 8, 1);
    op_reg(&in->op[1], 8, 2);
}

static BbBlock *block_new(uint64_t start, int count) {
    BbBlock *b = calloc(1, sizeof(BbBlock) + (size_t)count * sizeof(BbInsn));
    if (!b) abort();
    b->start = start;
    b->count = (uint32_t)count;
    return b;
}

/* ---- emitting ---- */

enum { START = 0x1000, TARGET = 0x400000, SUCC = 0x500000, MAX_OUT = 256 };
static const char *g_dir;
static struct { char name[64]; uint64_t start, target, next; size_t len; } g_out[MAX_OUT];
static int g_nout;

static void emit(const char *name, BbBlock *b, uint64_t target, uint64_t next) {
    void *code = translate(b);
    if (!code) { fprintf(stderr, "harness: translation failed for %s\n", name); exit(2); }
    const size_t len = (size_t)(code_next - (uint32_t *)code) * 4;
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.bin", g_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    if (fwrite(code, 1, len, f) != len) { perror(path); exit(2); }
    fclose(f);
    if (g_nout >= MAX_OUT) { fprintf(stderr, "harness: too many blocks\n"); exit(2); }
    snprintf(g_out[g_nout].name, sizeof g_out[0].name, "%s", name);
    g_out[g_nout].start = b->start;
    g_out[g_nout].target = target;
    g_out[g_nout].next = next;
    g_out[g_nout].len = len;
    ++g_nout;
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: harness <outdir>\n"); return 1; }
    g_dir = argv[1];
    if (!jit_init()) { fprintf(stderr, "harness: JIT unavailable\n"); return 1; }
    init_cc();

    /* Successors: what the branches' targets read before writing flags. */
    BbBlock *succ_none = block_new(SUCC, 1);
    i_succ(&succ_none->insn[0], 0);
    BbBlock *succ_cf = block_new(SUCC, 1);
    i_succ(&succ_cf->insn[0], F_CF);

    /* cmp r1, r2; jcc  (and with a nop in between: the same block without the fold). */
    static const struct { const char *tag; ZydisMnemonic m; uint16_t freads; } ccs[] = {
        {"jo",   ZYDIS_MNEMONIC_JO,   F_OF},
        {"jno",  ZYDIS_MNEMONIC_JNO,  F_OF},
        {"jb",   ZYDIS_MNEMONIC_JB,   F_CF},
        {"jnb",  ZYDIS_MNEMONIC_JNB,  F_CF},
        {"jz",   ZYDIS_MNEMONIC_JZ,   F_ZF},
        {"jnz",  ZYDIS_MNEMONIC_JNZ,  F_ZF},
        {"jbe",  ZYDIS_MNEMONIC_JBE,  F_CF | F_ZF},
        {"jnbe", ZYDIS_MNEMONIC_JNBE, F_CF | F_ZF},
        {"js",   ZYDIS_MNEMONIC_JS,   F_SF},
        {"jns",  ZYDIS_MNEMONIC_JNS,  F_SF},
        {"jl",   ZYDIS_MNEMONIC_JL,   F_SF | F_OF},
        {"jnl",  ZYDIS_MNEMONIC_JNL,  F_SF | F_OF},
        {"jle",  ZYDIS_MNEMONIC_JLE,  F_CF | F_SF | F_OF},
        {"jnle", ZYDIS_MNEMONIC_JNLE, F_CF | F_SF | F_OF},
    };
    static const int sizes[] = {1, 2, 4, 8};
    g_succ = succ_none;
    for (int s = 0; s < 4; ++s)
        for (size_t c = 0; c < sizeof ccs / sizeof *ccs; ++c)
            for (int nf = 0; nf < 2; ++nf) {
                BbBlock *b = block_new(START, nf ? 3 : 2);
                i_alu2(&b->insn[0], ZYDIS_MNEMONIC_CMP, sizes[s]);
                int i = 1;
                if (nf) i_nop(&b->insn[i++]);
                const uint64_t jrip = START + (uint64_t)(nf ? 5 : 4);
                i_jcc(&b->insn[i], ccs[c].m, (int64_t)(TARGET - jrip), ccs[c].freads);
                char name[64];
                snprintf(name, sizeof name, "cmp%d_%s_%s", sizes[s], ccs[c].tag,
                         nf ? "nofold" : "fold");
                emit(name, b, TARGET, jrip + 6);
            }

    /* The same blocks with a successor that reads CF: the fold is not allowed there. */
    g_succ = succ_cf;
    for (size_t c = 0; c < sizeof ccs / sizeof *ccs; ++c) {
        if (strcmp(ccs[c].tag, "jz") && strcmp(ccs[c].tag, "jb")) continue;
        BbBlock *b = block_new(START, 2);
        i_alu2(&b->insn[0], ZYDIS_MNEMONIC_CMP, 8);
        i_jcc(&b->insn[1], ccs[c].m, (int64_t)(TARGET - (START + 4)), ccs[c].freads);
        char name[64];
        snprintf(name, sizeof name, "cmp8_%s_cflive", ccs[c].tag);
        emit(name, b, TARGET, START + 10);
    }

    /* A dead compare against a nop, and a live one: what the elimination may remove. */
    g_succ = succ_none;
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_CMP, 8);
      i_jmp(&b->insn[1], (int64_t)(TARGET - (START + 4)));
      emit("dead_cmp8_jmp", b, TARGET, 0); }
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_TEST, 8);
      i_jmp(&b->insn[1], (int64_t)(TARGET - (START + 4)));
      emit("dead_test8_jmp", b, TARGET, 0); }
    { BbBlock *b = block_new(START, 2);
      i_nop(&b->insn[0]);
      i_jmp(&b->insn[1], (int64_t)(TARGET - (START + 1)));
      emit("nop_jmp", b, TARGET, 0); }
    g_succ = succ_cf;
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_CMP, 8);
      i_jmp(&b->insn[1], (int64_t)(TARGET - (START + 4)));
      emit("live_cmp8_jmp", b, TARGET, 0); }

    /* Flag gating: which of x8, x7 (FRES) and x6 (FAB) an add has to update. */
    g_succ = succ_none;
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_ADD, 8);
      i_jcc(&b->insn[1], ZYDIS_MNEMONIC_JZ, (int64_t)(TARGET - (START + 4)), F_ZF);
      emit("add8_jz", b, TARGET, START + 10); }
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_ADD, 8);
      i_jcc(&b->insn[1], ZYDIS_MNEMONIC_JP, (int64_t)(TARGET - (START + 4)), F_PF);
      emit("add8_jp", b, TARGET, START + 10); }
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_ADD, 8);
      i_jcc(&b->insn[1], ZYDIS_MNEMONIC_JZ, (int64_t)(TARGET - (START + 4)), F_ZF);
      emit("add8_jz_cflive", b, TARGET, START + 10); }
    g_succ = succ_cf; /* the add's flags are read by the successor: x8 has to hold them */
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_ADD, 8);
      i_jcc(&b->insn[1], ZYDIS_MNEMONIC_JZ, (int64_t)(TARGET - (START + 4)), F_ZF);
      emit("add8_jz_cflive2", b, TARGET, START + 10); }

    /* setcc (reads x8, not the hardware flags) and the parity branch (reads x7). */
    g_succ = succ_none;
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_CMP, 8);
      i_setcc(&b->insn[1], ZYDIS_MNEMONIC_SETZ, F_ZF);
      emit("cmp8_setz", b, 0, START + 7); }
    { BbBlock *b = block_new(START, 2);
      i_alu2(&b->insn[0], ZYDIS_MNEMONIC_CMP, 8);
      i_jcc(&b->insn[1], ZYDIS_MNEMONIC_JP, (int64_t)(TARGET - (START + 4)), F_PF);
      emit("cmp8_jp", b, TARGET, START + 10); }

    char path[1024];
    snprintf(path, sizeof path, "%s/manifest.json", g_dir);
    FILE *mf = fopen(path, "w");
    if (!mf) { perror(path); return 2; }
    fprintf(mf, "{\"off_rip\":%u,\"off_jit_link\":%u,\"blocks\":[",
            (unsigned)OFF(rip), (unsigned)OFF(jit_link));
    for (int i = 0; i < g_nout; ++i)
        fprintf(mf, "%s{\"name\":\"%s\",\"file\":\"%s.bin\",\"start\":%llu,\"target\":%llu,"
                    "\"next\":%llu,\"len\":%zu}",
                i ? "," : "", g_out[i].name, g_out[i].name,
                (unsigned long long)g_out[i].start, (unsigned long long)g_out[i].target,
                (unsigned long long)g_out[i].next, g_out[i].len);
    fprintf(mf, "]}\n");
    fclose(mf);
    printf("harness: %d blocks -> %s\n", g_nout, g_dir);
    return 0;
}
