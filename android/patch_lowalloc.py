#!/usr/bin/env python3
"""Move the host objects the guest holds pointers to onto the low allocator.

On Android bionic cannot be told to allocate under 1 TiB, and PS4 code packs host
pointers into 40 bits, so these objects come from runtime_low_arena's mappings
instead (src/runtime_lowalloc.c). Each replacement below must appear exactly once
in its file: a change that does not match is reported and nothing is written, so a
re-run is safe (the second run reports the already-made replacements as missing).

usage: python patch_lowalloc.py [--check]
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "src"

# (file, old text, new text) - order matters inside a file: the longer, more
# specific free() lines come before the short one they contain.
PATCHES = [
    # --- thread records, their TLS blocks and the DTV the TCB points at ---
    ("runtime_thread.c",
     "#define tls_block_alloc(size) aligned_alloc(64,size)",
     "#ifdef __ANDROID__\n"
     "#define tls_block_alloc(size) runtime_low_aligned_alloc(size,64)\n"
     "#else\n"
     "#define tls_block_alloc(size) aligned_alloc(64,size)\n"
     "#endif"),
    ("runtime_thread.c",
     "    GuestThread *t=calloc(1,sizeof(*t));",
     "    GuestThread *t=runtime_low_calloc(1,sizeof(*t));"),
    ("runtime_thread.c",
     "    ThreadAttr *a=calloc(1,sizeof(*a));",
     "    ThreadAttr *a=runtime_low_calloc(1,sizeof(*a));"),
    ("runtime_thread.c",
     "    free(a); *slot=NULL; return 0;",
     "    runtime_low_free(a); *slot=NULL; return 0;"),
    ("runtime_thread.c",
     "    static uint64_t dtv[3];",
     "    /* The DTV the TCB points at is host memory the guest can read too. */\n"
     "    static uint64_t *dtv;\n"
     "    if (!dtv) { dtv=runtime_low_calloc(3,sizeof(uint64_t));\n"
     "                if (!dtv) { fputs(\"Cannot allocate guest DTV\\n\",stderr); exit(1); } }"),
    # --- module TLS handed to the guest by __tls_get_addr, and the exit handlers ---
    ("runtime.c",
     "        *block=calloc(1,tls_modules[index[0]].memsz);",
     "        *block=runtime_low_calloc(1,tls_modules[index[0]].memsz);"),
    ("runtime.c",
     "capacity > 1024 * 1024 ? NULL : realloc(handlers, capacity * sizeof(*handlers))",
     "capacity > 1024 * 1024 ? NULL : runtime_low_realloc(handlers, capacity * sizeof(*handlers))"),
    # --- kernel objects: mutex attributes and conditions ---
    ("runtime_mutex.c",
     "    GuestAttr *attr = malloc(sizeof(*attr));",
     "    GuestAttr *attr = runtime_low_malloc(sizeof(*attr));"),
    ("runtime_mutex.c",
     "    free(*attr); *attr = NULL; return 0;",
     "    runtime_low_free(*attr); *attr = NULL; return 0;"),
    ("runtime_mutex.c",
     "    GuestCond *c = malloc(sizeof(*c));",
     "    GuestCond *c = runtime_low_malloc(sizeof(*c));"),
    ("runtime_mutex.c",
     "    if (e) { free(c); return orbis_error(e); }",
     "    if (e) { runtime_low_free(c); return orbis_error(e); }"),
    ("runtime_mutex.c",
     "    if (!e) { free(*cond); *cond = NULL; }",
     "    if (!e) { runtime_low_free(*cond); *cond = NULL; }"),
    # --- kernel objects: reader-writer locks and their waiters ---
    ("runtime_rwlock.c",
     "    Rwlock *r=calloc(1,sizeof(*r));",
     "    Rwlock *r=runtime_low_calloc(1,sizeof(*r));"),
    ("runtime_rwlock.c",
     "    if (e) { free(r); return e; }",
     "    if (e) { runtime_low_free(r); return e; }"),
    ("runtime_rwlock.c",
     "        h=calloc(1,sizeof(*h));",
     "        h=runtime_low_calloc(1,sizeof(*h));"),
    ("runtime_rwlock.c",
     "    *link=h->next; free(h);",
     "    *link=h->next; runtime_low_free(h);"),
    ("runtime_rwlock.c",
     "        *link=r->next; free(r); *handle=(Rwlock *)(uintptr_t)1;",
     "        *link=r->next; runtime_low_free(r); *handle=(Rwlock *)(uintptr_t)1;"),
    # --- kernel objects: semaphores and their name registry ---
    ("runtime_sema.c",
     "    Sema *s=calloc(1,sizeof(*s));",
     "    Sema *s=runtime_low_calloc(1,sizeof(*s));"),
    ("runtime_sema.c",
     "        Sema **grown=realloc(registry,size*sizeof(*grown));",
     "        Sema **grown=runtime_low_realloc(registry,size*sizeof(*grown));"),
    ("runtime_sema.c",
     "    if (next_id==UINT32_MAX) { pthread_mutex_unlock(&lock); free(s); return ERR(28); }",
     "    if (next_id==UINT32_MAX) { pthread_mutex_unlock(&lock); runtime_low_free(s); return ERR(28); }"),
    ("runtime_sema.c",
     "        if (!grown) { pthread_mutex_unlock(&lock); free(s); return ERR(12); }",
     "        if (!grown) { pthread_mutex_unlock(&lock); runtime_low_free(s); return ERR(12); }"),
    ("runtime_sema.c",
     "        if (!--s->active && s->deleted) free(s);",
     "        if (!--s->active && s->deleted) runtime_low_free(s);"),
    ("runtime_sema.c",
     "    if (!s->active) free(s);",
     "    if (!s->active) runtime_low_free(s);"),
    # --- kernel objects: event flags, named semaphores, fibers, packed images ---
    ("runtime_extra.c",
     "    EventFlag *f=calloc(1,sizeof(*f));",
     "    EventFlag *f=runtime_low_calloc(1,sizeof(*f));"),
    ("runtime_extra.c",
     "    Sem *s=calloc(1,sizeof(*s));",
     "    Sem *s=runtime_low_calloc(1,sizeof(*s));"),
    ("runtime_extra.c",
     "    free(*sem);",
     "    runtime_low_free(*sem);"),
    ("runtime_extra.c",
     "    uint8_t *packed=malloc((size_t)w*h*(size_t)components);",
     "    uint8_t *packed=runtime_low_malloc((size_t)w*h*(size_t)components);"),
    ("runtime_extra.c",
     "    free(packed);",
     "    runtime_low_free(packed);"),
    ("runtime_extra.c",
     "    HostFiber *host=calloc(1,sizeof(*host));",
     "    HostFiber *host=runtime_low_calloc(1,sizeof(*host));"),
    ("runtime_extra.c",
     "    if (!host->native) { free(host); return FIBER_RANGE; }",
     "    if (!host->native) { runtime_low_free(host); return FIBER_RANGE; }"),
    ("runtime_extra.c",
     "    free(fiber->host);",
     "    runtime_low_free(fiber->host);"),
    # --- decoder contexts the guest holds a handle to ---
    ("runtime_mp3.c",
     "    Mp3Decoder *d=calloc(1,sizeof(*d));",
     "    Mp3Decoder *d=runtime_low_calloc(1,sizeof(*d));"),
    ("runtime_mp3.c",
     "    if (!codec || !d) { free(d); return NULL; }",
     "    if (!codec || !d) { runtime_low_free(d); return NULL; }"),
    ("runtime_mp3.c",
     "    free(d);",
     "    runtime_low_free(d);"),
    ("runtime_videodec.c",
     "    Decoder *d=calloc(1,sizeof(*d));",
     "    Decoder *d=runtime_low_calloc(1,sizeof(*d));"),
    ("runtime_videodec.c",
     "    if (!codec || !d) { free(d); return ERR_API_FAIL; }",
     "    if (!codec || !d) { runtime_low_free(d); return ERR_API_FAIL; }"),
    ("runtime_videodec.c",
     "        free(d); return ERR_API_FAIL;",
     "        runtime_low_free(d); return ERR_API_FAIL;"),
    ("runtime_videodec.c",
     "    free(d);",
     "    runtime_low_free(d);"),
    ("runtime_ajm.c",
     "        contexts[i]=calloc(1,sizeof(Context));",
     "        contexts[i]=runtime_low_calloc(1,sizeof(Context));"),
    ("runtime_ajm.c",
     "    free(c); contexts[id]=NULL;",
     "    runtime_low_free(c); contexts[id]=NULL;"),
]


def main() -> int:
    check = "--check" in sys.argv
    files = {}
    for name, old, new in PATCHES:
        files.setdefault(name, []).append((old, new))
    edits = {}
    bad = 0
    for name, changes in files.items():
        path = ROOT / name
        text = path.read_text(encoding="utf-8")
        if '#include "runtime.h"' not in text:
            print("%s: does not include runtime.h" % name)
            bad += 1
        for old, new in changes:
            found = text.count(old)
            if found != 1:
                print("%s: %d matches (want 1) for: %s" % (name, found, old.strip()[:70]))
                bad += 1
                continue
            text = text.replace(old, new, 1)
        edits[name] = (path, text)
    if bad:
        print("nothing written: %d problem(s)" % bad)
        return 1
    if not check:
        for path, text in edits.values():
            path.write_text(text, encoding="utf-8")
    print("%s: %d replacements in %d files" %
          ("checked" if check else "applied", len(PATCHES), len(files)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
