/* Emscripten's musl <sys/procfs.h> needs ELF register types wasm lacks.
   There is no /proc process tracing on wasm, so it is empty. */
#ifndef PORT_SYS_PROCFS_H
#define PORT_SYS_PROCFS_H
#endif
