#define _GNU_SOURCE
/* The guest packs host pointers into 40 bits (runtime_memory.c), so every host object it
 * holds a pointer to - thread records and their TLS blocks, kernel objects (event flags,
 * semaphores, conditions, rwlocks), decoder contexts - has to live under 1 TiB. On Windows
 * and glibc the default heap already does (the mallopt calls in probe.c); Android's bionic
 * has no knob for that and mmaps high, so those few objects come from mappings taken here
 * between 4 GiB and 30 GiB: above the game image and its patch blocks (below 2.3 GiB),
 * below the runtime's own low mappings (runtime_low_map starts at LBPPC_LOW_BASE, or at
 * LOW_MIN 32 GiB without it). Call sites use these entry points everywhere, so they behave
 * like malloc/calloc/realloc/free/aligned_alloc on the other platforms. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"
#ifdef __ANDROID__
#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>
/* Where the arena may map: [4 GiB, 30 GiB). */
#define ARENA_FROM UINT64_C(0x100000000)
#define ARENA_TO UINT64_C(0x780000000)
#define CHUNK (64u << 10) /* one mapping, carved into blocks of one size class */
#define HDR 64 /* in front of every payload, so the payload stays 64-byte aligned */
#define CLASSES 8 /* 32, 64, ... 4096 bytes; anything larger gets its own mapping */
#define MAGIC UINT64_C(0x4c42505043303031) /* "LBPPC001" */
/* slot: the size class + 1, or 0 for a block with a mapping of its own (raw/map_bytes). */
typedef struct { uint64_t magic, payload, map_bytes, slot, raw, pad[3]; } Block;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static unsigned char *chunks[CLASSES]; /* the chunk this class is carving up now */
static size_t used[CLASSES]; /* bytes of it handed out */
static void *spare[CLASSES]; /* blocks the game gave back, waiting to be handed out again */
static uintptr_t cursor; /* where the next mapping is tried */
static uintptr_t arena_from, arena_to; /* what the arena has mapped so far */
/* A free run of bytes for the arena, or NULL. The lock is held. */
static unsigned char *arena_map(size_t bytes) {
    const size_t take = (bytes + 4095) & ~(size_t)4095;
    if (!cursor) cursor = ARENA_FROM;
    for (uintptr_t at = cursor; at + take <= ARENA_TO; at += CHUNK) {
        void *p = mmap((void *)at, take, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        if (p == MAP_FAILED) continue; /* something else is there; try the next place */
        cursor = at + take;
        if (!arena_from || (uintptr_t)p < arena_from) arena_from = (uintptr_t)p;
        if ((uintptr_t)p + take > arena_to) arena_to = (uintptr_t)p + take;
        return p;
    }
    return NULL;
}
static int mine(void *ptr, Block **out) {
    const uintptr_t at = (uintptr_t)ptr;
    if (!(at >= arena_from && at < arena_to) || at - HDR < arena_from) return 0;
    Block *b = (Block *)(at - HDR);
    if (b->magic != MAGIC) return 0;
    *out = b;
    return 1;
}
static void *small(size_t size) {
    int cls = 0;
    size_t width = 32;
    while (width < size && cls < CLASSES - 1) { width <<= 1; ++cls; }
    if (size > width) return NULL;
    const size_t stride = HDR + ((width + 63) & ~(size_t)63); /* a multiple of 64 */
    void *payload;
    pthread_mutex_lock(&lock);
    if (spare[cls]) {
        payload = spare[cls];
        spare[cls] = *(void **)payload;
    } else {
        if (!chunks[cls] || used[cls] + stride > CHUNK) {
            if (!(chunks[cls] = arena_map(CHUNK))) { pthread_mutex_unlock(&lock); return NULL; }
            used[cls] = 0;
        }
        payload = chunks[cls] + used[cls] + HDR;
        used[cls] += stride;
    }
    Block *b = (Block *)((unsigned char *)payload - HDR);
    b->magic = MAGIC;
    b->payload = size;
    b->map_bytes = 0;
    b->slot = (uint64_t)cls + 1;
    pthread_mutex_unlock(&lock);
    memset(payload, 0, width);
    return payload;
}
static void *own_mapping(size_t size, size_t alignment) {
    const size_t take = (HDR + size + alignment + 4095) & ~(size_t)4095;
    pthread_mutex_lock(&lock);
    unsigned char *p = arena_map(take);
    pthread_mutex_unlock(&lock);
    if (!p) return NULL;
    const uintptr_t raw = (uintptr_t)p;
    const uintptr_t payload = (raw + HDR + alignment - 1) & ~(uintptr_t)(alignment - 1);
    Block *b = (Block *)(payload - HDR);
    b->magic = MAGIC;
    b->payload = size;
    b->map_bytes = take;
    b->slot = 0;
    b->raw = raw;
    return (void *)payload;
}
void *runtime_low_malloc(size_t size) {
    if (!size) size = 1;
    return size <= 4096 ? small(size) : own_mapping(size, 64);
}
void *runtime_low_calloc(size_t count, size_t size) {
    if (count && size >= (size_t)-1 / count) return NULL;
    const size_t bytes = count * size;
    void *p = runtime_low_malloc(bytes);
    if (p) memset(p, 0, bytes);
    return p;
}
void *runtime_low_aligned_alloc(size_t alignment, size_t size) {
    if (!size) size = 1;
    if (alignment <= 64) return runtime_low_malloc(size); /* every block already is */
    if (alignment < sizeof(void *)) alignment = sizeof(void *);
    return own_mapping(size, alignment);
}
void runtime_low_free(void *ptr) {
    if (!ptr) return;
    Block *b;
    if (!mine(ptr, &b)) { free(ptr); return; } /* not the arena's: a plain heap block */
    const size_t cls = (size_t)b->slot;
    b->magic = 0;
    if (!cls) { munmap((void *)b->raw, (size_t)b->map_bytes); return; }
    pthread_mutex_lock(&lock);
    *(void **)ptr = spare[cls - 1];
    spare[cls - 1] = ptr;
    pthread_mutex_unlock(&lock);
}
void *runtime_low_realloc(void *ptr, size_t size) {
    Block *b;
    if (!ptr) return runtime_low_malloc(size);
    if (!size) { runtime_low_free(ptr); return NULL; }
    if (!mine(ptr, &b)) return realloc(ptr, size);
    const size_t old = (size_t)b->payload;
    if (size <= old) { b->payload = size; return ptr; }
    void *fresh = runtime_low_malloc(size);
    if (!fresh) return NULL;
    memcpy(fresh, ptr, old);
    runtime_low_free(ptr);
    return fresh;
}
void runtime_low_arena(void) {
    const char *base = getenv("LBPPC_ARENA_BASE");
    if (base) {
        const uintptr_t at = (uintptr_t)strtoull(base, NULL, 0);
        if (at >= ARENA_FROM && at < ARENA_TO) cursor = at;
    }
    printf("Arena: host objects the guest points at are mapped from %llu GiB\n",
           (unsigned long long)(cursor ? cursor : (uintptr_t)ARENA_FROM) >> 30);
}
#else /* not Android: the default heap is low enough already (mallopt, non-PIE brk) */
void *runtime_low_malloc(size_t size) { return malloc(size); }
void *runtime_low_calloc(size_t count, size_t size) { return calloc(count, size); }
void *runtime_low_realloc(void *ptr, size_t size) { return realloc(ptr, size); }
void runtime_low_free(void *ptr) { free(ptr); }
void runtime_low_arena(void) {}
#endif
