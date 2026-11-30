// Linux-only system calls the JDK uses that Emscripten does not provide.
// Declared by the headers in port/include; linked into the static launcher.

#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <emscripten/heap.h>
#include <emscripten/threading.h>
#include <sys/sysinfo.h>
#include <sys/xattr.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/sendfile.h>

// sendfile: copy with pread/write, honouring the offset contract.
ssize_t sendfile(int out_fd, int in_fd, off_t* offset, size_t count) {
  char buf[64 * 1024];
  size_t done = 0;
  off_t pos = offset ? *offset : 0;
  while (done < count) {
    size_t want = count - done < sizeof buf ? count - done : sizeof buf;
    ssize_t n = offset ? pread(in_fd, buf, want, pos) : read(in_fd, buf, want);
    if (n < 0) {
      if (done) break;
      return -1;
    }
    if (n == 0) break;
    ssize_t w = 0;
    while (w < n) {
      ssize_t k = write(out_fd, buf + w, (size_t)(n - w));
      if (k < 0) break;
      w += k;
    }
    done += (size_t)w;
    pos += w;
    if (w < n) {
      if (done == 0) return -1;
      break;
    }
  }
  if (offset) *offset = pos;
  return (ssize_t)done;
}

int eventfd(unsigned int initval, int flags) {
  (void)initval; (void)flags;
  errno = ENOSYS;
  return -1;
}

int eventfd_read(int fd, eventfd_t* value) {
  return read(fd, value, sizeof *value) == sizeof *value ? 0 : -1;
}

int eventfd_write(int fd, eventfd_t value) {
  return write(fd, &value, sizeof value) == sizeof value ? 0 : -1;
}

int inotify_init(void) { errno = ENOSYS; return -1; }
int inotify_init1(int flags) { (void)flags; errno = ENOSYS; return -1; }
int inotify_add_watch(int fd, const char* pathname, uint32_t mask) {
  (void)fd; (void)pathname; (void)mask;
  errno = ENOSYS;
  return -1;
}
int inotify_rm_watch(int fd, int wd) { (void)fd; (void)wd; errno = ENOSYS; return -1; }

// sysinfo: memory is the wasm heap; there is no swap.
int sysinfo(struct sysinfo* info) {
  struct timespec ts;
  size_t max = emscripten_get_heap_max(), size = emscripten_get_heap_size();
  memset(info, 0, sizeof *info);
  clock_gettime(CLOCK_MONOTONIC, &ts);
  info->uptime = ts.tv_sec;
  info->totalram = max;
  info->freeram = max - size;
  info->procs = 1;
  info->mem_unit = 1;
  return 0;
}

// The process may run on every core the host reports.
int sched_getaffinity(pid_t pid, size_t size, cpu_set_t* set) {
  (void)pid;
  int n = emscripten_num_logical_cores();
  memset(set, 0, size);
  for (int i = 0; i < n && (size_t)i < size * 8; i++) CPU_SET_S(i, size, set);
  return 0;
}

int __sched_cpucount(size_t size, const cpu_set_t* set) {
  const unsigned char* p = (const unsigned char*)set;
  int count = 0;
  for (size_t i = 0; i < size; i++) count += __builtin_popcount(p[i]);
  return count;
}

int sched_setaffinity(pid_t pid, size_t size, const cpu_set_t* set) {
  (void)pid; (void)size; (void)set;
  return 0;
}

// Signals are not delivered between wasm threads, so a suspend returns at once.
int sigsuspend(const sigset_t* mask) {
  (void)mask;
  errno = EINTR;
  return -1;
}

int dlinfo(void* handle, int request, void* info) {
  (void)handle; (void)request; (void)info;
  errno = ENOSYS;
  return -1;
}

// Extended attributes: the Emscripten filesystems have none.
ssize_t fgetxattr(int fd, const char* name, void* value, size_t size) {
  (void)fd; (void)name; (void)value; (void)size;
  errno = ENOTSUP;
  return -1;
}
int fsetxattr(int fd, const char* name, const void* value, size_t size, int flags) {
  (void)fd; (void)name; (void)value; (void)size; (void)flags;
  errno = ENOTSUP;
  return -1;
}
int fremovexattr(int fd, const char* name) {
  (void)fd; (void)name;
  errno = ENOTSUP;
  return -1;
}
ssize_t flistxattr(int fd, char* list, size_t size) {
  (void)fd; (void)list; (void)size;
  errno = ENOTSUP;
  return -1;
}

// HotSpot finds this by name and refuses to start without it. Threads are
// scheduled by the browser, so report a stable CPU.
int sched_getcpu(void) { return 0; }
