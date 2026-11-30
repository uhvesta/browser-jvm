/* The part of Linux <linux/fs.h> the JDK uses. Emscripten has no block devices. */
#ifndef PORT_LINUX_FS_H
#define PORT_LINUX_FS_H
#include <stddef.h>
#include <sys/ioctl.h>
#define BLKGETSIZE64 _IOR(0x12, 114, size_t)
#endif
