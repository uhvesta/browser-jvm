#!/usr/bin/env python3
"""Generate a static libdl for a fully statically linked wasm JDK.

A static JDK finds JNI entry points (JNI_OnLoad_<lib>, Java_*) with
dlopen(NULL) + dlsym. Emscripten has no symbol lookup without dynamic
linking, so this reads the wasm objects in the given static archives and
emits C that defines dlopen/dlsym/dlclose/dladdr over a table of
every exported JNI-relevant symbol.

wasm-ld rejects mismatched function signatures, so each symbol is declared
with its exact wasm signature, read from the object's type section.

usage: gen_dlfcn.py out.c lib1.a lib2.a ... [shim.o ...]
"""

import re
import sys

# Symbols the JDK looks up by name at run time.
WANTED = re.compile(
    r"^(Java_|JNI_OnLoad|JNI_OnUnload|Agent_OnLoad|Agent_OnUnload|Agent_OnAttach|"
    r"jdwpTransport_OnLoad|JVM_|JNI_|JDK_|jio_|ZIP_|JLI_|JIMAGE_|JNU_|"
    r"VerifyClass|GetStringPlatformChars|jvmLauncher)"
)

# libc functions the JDK resolves by name, mapped to the musl function that
# implements them. musl's off_t is 64-bit, so the LFS64 names are the same
# calls; a static libc does not keep those aliases.
LIBC = {
    "fdopendir": "fdopendir",
    "fstatat64": "fstatat",
    "openat64": "openat",
    "renameat": "renameat",
    "unlinkat": "unlinkat",
}
LIBC_HEADERS = ["dirent.h", "fcntl.h", "stdio.h", "sys/stat.h", "unistd.h"]

C_TYPES = {0x7F: "int", 0x7E: "long long", 0x7D: "float", 0x7C: "double"}


def leb(buf, pos):
    result = shift = 0
    while True:
        b = buf[pos]
        pos += 1
        result |= (b & 0x7F) << shift
        shift += 7
        if not b & 0x80:
            return result, pos


def name_at(buf, pos):
    n, pos = leb(buf, pos)
    return buf[pos : pos + n].decode(), pos + n


def parse_object(buf):
    """Yield (name, kind, signature) for defined global symbols in a wasm object."""
    if buf[:4] != b"\0asm":
        return
    types, func_types, imported_funcs = [], [], 0
    symtab = None
    pos = 8
    while pos < len(buf):
        sid = buf[pos]
        size, pos = leb(buf, pos + 1)
        end = pos + size
        if sid == 1:  # type
            count, p = leb(buf, pos)
            for _ in range(count):
                p += 1  # 0x60
                np, p = leb(buf, p)
                params = list(buf[p : p + np])
                p += np
                nr, p = leb(buf, p)
                results = list(buf[p : p + nr])
                p += nr
                types.append((params, results))
        elif sid == 2:  # import
            count, p = leb(buf, pos)
            for _ in range(count):
                _, p = name_at(buf, p)
                _, p = name_at(buf, p)
                kind = buf[p]
                p += 1
                if kind == 0:
                    t, p = leb(buf, p)
                    func_types.append(t)
                    imported_funcs += 1
                elif kind == 1:  # table
                    p += 1
                    flags, p = leb(buf, p)
                    _, p = leb(buf, p)
                    if flags & 1:
                        _, p = leb(buf, p)
                elif kind == 2:  # memory
                    flags, p = leb(buf, p)
                    _, p = leb(buf, p)
                    if flags & 1:
                        _, p = leb(buf, p)
                elif kind == 3:  # global
                    p += 2
                elif kind == 4:  # tag
                    p += 1
                    _, p = leb(buf, p)
        elif sid == 3:  # function
            count, p = leb(buf, pos)
            for _ in range(count):
                t, p = leb(buf, p)
                func_types.append(t)
        elif sid == 0:
            cname, p = name_at(buf, pos)
            if cname == "linking":
                symtab = (p, end)
        pos = end
    if symtab is None:
        return
    p, end = symtab
    _, p = leb(buf, p)  # version
    while p < end:
        sub = buf[p]
        size, p = leb(buf, p + 1)
        sub_end = p + size
        if sub == 8:  # WASM_SYMBOL_TABLE
            count, q = leb(buf, p)
            for _ in range(count):
                kind = buf[q]
                flags, q = leb(buf, q + 1)
                undefined = flags & 0x10
                local = flags & 0x02
                explicit_name = flags & 0x40
                name = None
                if kind in (0, 2, 4, 5):  # function, global, tag, table
                    index, q = leb(buf, q)
                    if not undefined or explicit_name:
                        name, q = name_at(buf, q)
                    if kind == 0 and name and not undefined and not local:
                        params, results = types[func_types[index]]
                        yield name, "func", (params, results)
                elif kind == 1:  # data
                    name, q = name_at(buf, q)
                    if not undefined:
                        _, q = leb(buf, q)
                        _, q = leb(buf, q)
                        _, q = leb(buf, q)
                        if not local:
                            yield name, "data", None
                elif kind == 3:  # section
                    _, q = leb(buf, q)
        p = sub_end


def archive_members(path):
    """Yield (member bytes, export_all). Plain objects export every global:
    they are the port's shims, providing libc calls looked up by name."""
    data = open(path, "rb").read()
    if data[:8] != b"!<arch>\n":
        yield data, True
        return
    pos = 8
    while pos + 60 <= len(data):
        hdr = data[pos : pos + 60]
        size = int(hdr[48:58].decode().strip())
        body = data[pos + 60 : pos + 60 + size]
        name = hdr[:16].decode().strip()
        if name.startswith("#1/"):  # BSD long name
            n = int(name[3:])
            body = body[n:]
        yield body, False
        pos += 60 + size + (size & 1)


def c_decl(i, name, kind, sig):
    # A private C name bound to the real symbol by an asm label, so the
    # declaration cannot clash with a system header's prototype.
    if kind == "data":
        return 'extern char s%d __asm__("%s");' % (i, name)
    params, results = sig
    ret = C_TYPES[results[0]] if results else "void"
    args = ", ".join(C_TYPES[t] for t in params) or "void"
    return 'extern %s s%d(%s) __asm__("%s");' % (ret, i, args, name)


def main():
    out, archives = sys.argv[1], sys.argv[2:]
    syms = {}
    for a in archives:
        for member, export_all in archive_members(a):
            for name, kind, sig in parse_object(member):
                if export_all or WANTED.match(name):
                    syms[name] = (kind, sig)
    for alias in LIBC:
        syms.setdefault(alias, ("libc", None))
    names = sorted(syms)
    with open(out, "w") as f:
        f.write("// Generated by port/gen_dlfcn.py. Do not edit.\n")
        f.write("#define _GNU_SOURCE\n#include <stddef.h>\n#include <string.h>\n#include <dlfcn.h>\n#include <emscripten/em_asm.h>\n")
        for h in LIBC_HEADERS:
            f.write("#include <%s>\n" % h)
        f.write("\n")
        for i, n in enumerate(names):
            if syms[n][0] != "libc":
                f.write(c_decl(i, n, *syms[n]) + "\n")
        f.write("\nstatic const struct { const char* name; void* addr; } SYMS[] = {\n")
        for i, n in enumerate(names):
            target = LIBC[n] if syms[n][0] == "libc" else "s%d" % i
            f.write('  {"%s", (void*)&%s},\n' % (n, target))
        f.write("};\n\n")
        f.write(DLFCN_IMPL)
    print("%s: %d symbols" % (out, len(names)))


DLFCN_IMPL = r"""
#define NSYMS (sizeof(SYMS) / sizeof(SYMS[0]))
static void* const SELF = (void*)&SYMS;
// musl owns dlerror() and its per-thread state (pthread_exit frees it).
void __dl_seterr(const char*, ...);

void* dlopen(const char* file, int mode) {
  (void)mode;
  if (file == NULL) return SELF;
  __dl_seterr("%s: dynamic libraries are not supported: everything is linked statically", file);
  return NULL;
}

int dlclose(void* handle) { (void)handle; return 0; }

void* dlsym(void* restrict handle, const char* restrict name) {
  (void)handle;
  size_t lo = 0, hi = NSYMS;
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    int c = strcmp(SYMS[mid].name, name);
    if (c == 0) return SYMS[mid].addr;
    if (c < 0) lo = mid + 1; else hi = mid;
  }
  __dl_seterr("%s: symbol not found", name);
  return NULL;
}

// Everything lives in the one executable, so every address maps to it.
// HotSpot derives java.home from this path (<java.home>/bin/java). The
// host sets it as Module.thisProgram, which only the main JS thread has.
int dladdr(const void* addr, Dl_info* info) {
  static char* path;
  if (path == NULL) path = (char*)MAIN_THREAD_EM_ASM_PTR({ return stringToNewUTF8(thisProgram); });
  info->dli_fname = path;
  info->dli_fbase = NULL;
  info->dli_sname = NULL;
  info->dli_saddr = NULL;
  (void)addr;
  return 1;
}
"""

if __name__ == "__main__":
    main()
