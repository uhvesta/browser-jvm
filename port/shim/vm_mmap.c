// Anonymous virtual memory for HotSpot on wasm.
//
// HotSpot reserves address space with mmap(PROT_NONE), commits pieces of it
// by mapping over them with MAP_FIXED, uncommits by mapping PROT_NONE over
// them again, and trims or releases with munmap, including partial ranges.
// Emscripten's mmap hands out malloc'd blocks and supports none of that.
//
// wasm has one linear memory and no page protection, so a reservation here is
// an aligned heap block: committing zero-fills, protection changes succeed
// without effect, and the block is freed once every byte of it has been
// unmapped. File mappings still go to Emscripten's own mmap.
//
// musl defines mmap, munmap, mprotect and madvise as weak aliases, so these
// strong definitions replace them for every caller in the program.

#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

void* emscripten_builtin_mmap(void* addr, size_t len, int prot, int flags, int fd, off_t off);
int emscripten_builtin_munmap(void* addr, size_t len);

typedef struct {
  uintptr_t base;
  size_t size;
  size_t live;  // bytes not yet unmapped
} Region;

#define MAX_REGIONS 8192

static Region regions[MAX_REGIONS];
static int nregions;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static Region* find(uintptr_t addr) {
  for (int i = 0; i < nregions; i++) {
    if (addr >= regions[i].base && addr < regions[i].base + regions[i].size) return &regions[i];
  }
  return NULL;
}

static size_t page_size(void) {
  static size_t page;
  if (!page) page = (size_t)sysconf(_SC_PAGESIZE);
  return page;
}

static size_t round_up(size_t n) {
  size_t p = page_size();
  return (n + p - 1) & ~(p - 1);
}

void* mmap(void* addr, size_t len, int prot, int flags, int fd, off_t off) {
  if (!(flags & MAP_ANONYMOUS)) return emscripten_builtin_mmap(addr, len, prot, flags, fd, off);
  if (len == 0) {
    errno = EINVAL;
    return MAP_FAILED;
  }
  len = round_up(len);
  pthread_mutex_lock(&lock);
  if (flags & MAP_FIXED) {
    // Commit or uncommit inside a reservation.
    Region* r = find((uintptr_t)addr);
    pthread_mutex_unlock(&lock);
    if (r == NULL) {
      // Outside any reservation: HotSpot placing guard pages in a thread
      // stack. Linear memory is always mapped and cannot be protected, and
      // Zero checks stack depth explicitly, so there is nothing to do.
      return addr;
    }
    if ((uintptr_t)addr + len > r->base + r->size) {
      errno = EINVAL;
      return MAP_FAILED;
    }
    if (prot != PROT_NONE) memset(addr, 0, len);
    return addr;
  }
  // A new reservation. Address hints cannot be honoured; callers check.
  if (nregions == MAX_REGIONS) {
    pthread_mutex_unlock(&lock);
    errno = ENOMEM;
    return MAP_FAILED;
  }
  void* p = aligned_alloc(page_size(), len);
  if (p == NULL) {
    pthread_mutex_unlock(&lock);
    errno = ENOMEM;
    return MAP_FAILED;
  }
  regions[nregions++] = (Region){(uintptr_t)p, len, len};
  pthread_mutex_unlock(&lock);
  if (prot != PROT_NONE) memset(p, 0, len);
  return p;
}

int munmap(void* addr, size_t len) {
  uintptr_t start = (uintptr_t)addr, end = start + round_up(len);
  int found = 0;
  pthread_mutex_lock(&lock);
  for (int i = 0; i < nregions;) {
    Region* r = &regions[i];
    uintptr_t lo = start > r->base ? start : r->base;
    uintptr_t hi = end < r->base + r->size ? end : r->base + r->size;
    if (lo < hi) {
      found = 1;
      size_t n = hi - lo;
      r->live = n < r->live ? r->live - n : 0;
      if (r->live == 0) {
        free((void*)r->base);
        regions[i] = regions[--nregions];
        continue;
      }
    }
    i++;
  }
  pthread_mutex_unlock(&lock);
  return found ? 0 : emscripten_builtin_munmap(addr, len);
}

int mprotect(void* addr, size_t len, int prot) {
  (void)addr; (void)len; (void)prot;
  return 0;
}

int madvise(void* addr, size_t len, int advice) {
  (void)addr; (void)len; (void)advice;
  return 0;
}
