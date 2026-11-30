# browser-jvm

The real OpenJDK, compiled to WebAssembly. No JVM written from scratch:
OpenJDK's own HotSpot (the Zero interpreter), class library and `javac`,
built with OpenJDK's own configure and make, targeting
`wasm32-unknown-emscripten`.

The aim is a static site where you can write Java and compile it with
`javac`, or upload a jar and run it with any arguments, all client side.

## Status

- [x] OpenJDK 27.0.1.1 (jdk27u, `jdk-27.0.1.1-ga`) builds as a static
      image: one `java.wasm` (about 5 MB) plus `lib/modules`.
- [x] Under Node: `java -version`, `javac` compiling a program and `java`
      running it, all on the wasm JVM.
- [ ] Browser runtime (in-memory filesystem, cross-origin isolation for threads).
- [ ] Web UI and GitHub Pages deploy.
- [ ] The whole build as Bazel actions; Linux arm64 testing in Lima.

## How it works

| Piece | What it does |
| --- | --- |
| `third_party/openjdk/patches/` | Changes to OpenJDK, kept minimal: build support for the target, Zero on 32-bit wasm, the `WASM32` architecture. |
| `port/build.sh` | Runs configure and make twice: a native host JDK from the same source (jlink requires a matching release), then the wasm JDK. |
| `port/gen_dlfcn.py` | wasm has no dynamic symbol table. This generates `dlopen`/`dlsym` over every JNI and JVM entry point in the static libraries, so the JDK's lookups by name work. |
| `port/shim/` | Linux calls Emscripten lacks (`sysinfo`, affinity, `sendfile`, ...), plus `mmap` that supports HotSpot's reserve and commit. |
| `port/include/` | Headers for those calls. |

Emscripten supplies pthreads (Web Workers), the filesystem and musl libc.

## Building

The toolchains are pinned in `MODULE.bazel`: emsdk, Node, Python, the boot
JDK, GNU make, m4 and autoconf. Bazel fetches the OpenJDK source and applies
the patches:

```sh
scripts/bazel fetch @openjdk_src//:all
```

Until the build is wired into Bazel actions, `port/build.sh` documents the
environment it needs and runs `host`, `configure` and `make`.
