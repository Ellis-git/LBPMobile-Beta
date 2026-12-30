/* Host shim for <sys/mman.h>: the JIT only maps its code buffer, and the harness never
 * executes host code from it, so a plain malloc stands in for mmap. */
#ifndef BB_HOST_MMAN_H
#define BB_HOST_MMAN_H
#include <stddef.h>
#define PROT_READ  0x1
#define PROT_WRITE 0x2
#define PROT_EXEC  0x4
#define MAP_PRIVATE 0x02
#define MAP_ANON    0x20
#define MAP_ANONYMOUS MAP_ANON
#define MAP_FAILED ((void *)-1)
void *mmap(void *addr, size_t length, int prot, int flags, int fd, long offset);
int munmap(void *addr, size_t length);
#endif
