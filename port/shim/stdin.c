// Standard input fed by the host, for input that arrives over time (a user
// typing in a page). Emscripten runs every system call on its main runtime
// thread; a read that waited there for input would also hold up every other
// JVM thread's file and console calls until the user typed something. Here
// a read of fd 0 waits on the calling thread instead, for bytes the host
// pushes in from the main runtime thread.
//
// The host calls jvm_stdin_attach() before main, then copies each chunk to
// jvm_stdin_inbox() and calls jvm_stdin_push(length), or jvm_stdin_push(-1)
// at end of input. Without attach, fd 0 is the Emscripten device.
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wasi/api.h>
#include <emscripten/emscripten.h>

#define INBOX_SIZE 65536

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t arrived = PTHREAD_COND_INITIALIZER;
static int attached, ended;
static char* data;
static size_t start, length, capacity;
static char inbox[INBOX_SIZE];

EMSCRIPTEN_KEEPALIVE char* jvm_stdin_inbox(void) { return inbox; }

EMSCRIPTEN_KEEPALIVE int jvm_stdin_inbox_size(void) { return INBOX_SIZE; }

EMSCRIPTEN_KEEPALIVE void jvm_stdin_attach(void) { attached = 1; }

EMSCRIPTEN_KEEPALIVE void jvm_stdin_push(int n) {
  pthread_mutex_lock(&lock);
  if (n < 0) {
    ended = 1;
  } else if (n > 0) {
    if (start + length + n > capacity) {
      if (length) memmove(data, data + start, length);
      start = 0;
      if (length + n > capacity) {
        capacity = (length + n) * 2;
        data = realloc(data, capacity);
      }
    }
    memcpy(data + start + length, inbox, n);
    length += n;
  }
  pthread_cond_broadcast(&arrived);
  pthread_mutex_unlock(&lock);
}

// Bytes a read can return without waiting (FIONREAD).
EMSCRIPTEN_KEEPALIVE int jvm_stdin_available(void) {
  pthread_mutex_lock(&lock);
  int n = (int)length;
  pthread_mutex_unlock(&lock);
  return n;
}

// Replaces musl's read, which is fd_read and nothing more.
ssize_t read(int fd, void* buf, size_t count) {
  if (fd == 0 && attached) {
    pthread_mutex_lock(&lock);
    while (!length && !ended) pthread_cond_wait(&arrived, &lock);
    size_t n = length < count ? length : count;
    memcpy(buf, data + start, n);
    start += n;
    length -= n;
    pthread_mutex_unlock(&lock);
    return (ssize_t)n;
  }
  __wasi_iovec_t iov = {buf, count};
  __wasi_size_t n;
  __wasi_errno_t err = __wasi_fd_read(fd, &iov, 1, &n);
  if (err) {
    errno = err;
    return -1;
  }
  return (ssize_t)n;
}
