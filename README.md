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
- [x] In the browser: the JDK in an in-memory filesystem, threads as Web
      Workers (a service worker makes the page cross-origin isolated),
      interactive standard input, `jshell`.
- [x] Web UI: editor, jar upload, arguments, a terminal with a small shell;
      the workspace is kept in IndexedDB.
- [x] GitHub Pages deploy (`.github/workflows/pages.yml`).
- [ ] The whole build as Bazel actions; Linux arm64 testing in Lima.

## Using the site

Edit a `.java` file and press Run (Ctrl+Enter): it compiles with `javac`
and runs with `java`, with the arguments from the box above the editor.
Upload a jar and Run gives `java -jar app.jar <args>`. The terminal takes
any command:

```sh
javac -d . Main.java && java Main one 'two words'
java -jar app.jar --help
jar cfe app.jar Main *.class
javap -c Main
jshell
ls; cat out.txt; rm -r build; echo hi > note.txt
```

Ctrl+C stops the running JVM, Ctrl+D ends its input. Each command runs
in a fresh wasm instance with the workspace mounted at `/work`.

## How it works

| Piece | What it does |
| --- | --- |
| `third_party/openjdk/patches/` | Changes to OpenJDK, kept minimal: build support for the target, Zero on 32-bit wasm, the `WASM32` architecture. |
| `port/build.sh` | Runs configure and make twice: a native host JDK from the same source (jlink requires a matching release), then the wasm JDK. |
| `port/gen_dlfcn.py` | wasm has no dynamic symbol table. This generates `dlopen`/`dlsym` over every JNI and JVM entry point in the static libraries, so the JDK's lookups by name work. |
| `port/shim/` | Linux calls Emscripten lacks (`sysinfo`, affinity, `sendfile`, ...), plus `mmap` that supports HotSpot's reserve and commit. |
| `port/shim/stdin.c` | Standard input pushed in by the page, so a thread waiting to read doesn't hold up the others. |
| `port/include/` | Headers for those calls. |
| `scripts/build-site.sh` | jlinks the browser's module set and packs it with `java.wasm` and `web/` into the site. |
| `web/` | The site: page, host worker (`runner.js`), service worker, and `jvm-host.js`, which runs the JVM in a browser or Node. |
| `port/run-node.js` | Runs the built site's JDK under Node with a host directory mounted: `node port/run-node.js .build/site javac Hello.java`. |

Emscripten supplies pthreads (Web Workers), the filesystem and musl libc.

## Building

The toolchains are pinned in `MODULE.bazel` and fetched by Bazel: emsdk,
Node, Python, the boot JDK, and the sources of OpenJDK (patched), GNU make,
m4, autoconf and libffi. One script builds everything into `.build/`:

```sh
scripts/build.sh            # tools, host JDK, wasm JDK, site
scripts/build.sh site       # just reassemble the site after editing web/
```

It needs a host C/C++ compiler, and on Linux the headers listed in the
Pages workflow. Hosts: Apple-silicon macOS, Linux arm64 and x86_64. The
first build takes a while (OpenJDK twice); later ones are incremental.

To try the site locally, serve `.build/site` over HTTP, for example
`python3 -m http.server -d .build/site`, and open it in a browser.
