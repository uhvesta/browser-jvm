---
title: Running under Node
---

# Running under Node

The same build runs under Node. `port/run-node.js` runs one tool in the current directory:

```bash
node port/run-node.js bazel-bin/site javac Hello.java
node port/run-node.js bazel-bin/site java Hello
node port/run-node.js bazel-bin/site jshell
```

| Argument | Meaning |
| :--- | :--- |
| 1 | A built site directory (see [Building](building.md)) |
| 2 | `java`, `javac`, `jar`, `javap`, `jdeps` or `jshell` |
| Rest | Arguments for the tool |

The current directory is mounted into the JVM, so the tool reads and writes your files in place. Standard input, standard output and the exit code pass through.

## Embedding

`web/jvm-host.js` is the host library behind both the playground and `run-node.js`. `runJava` starts a fresh JVM for each call and resolves when it exits:

```js
const { readFileSync } = require("fs");
const { gunzipSync } = require("zlib");
const { parseBundle, runJava, toolArgs } = require("./jvm-host.js");

const gz = gunzipSync(readFileSync("jdk.bundle.gz"));
const jdk = parseBundle(gz.buffer.slice(gz.byteOffset, gz.byteOffset + gz.byteLength));
const { code, workspace } = await runJava({
  factory: require("./java.js"),
  jdk,
  args: toolArgs("javac", ["Hello.java"]),
  workspace: [["Hello.java", readFileSync("Hello.java")]],
  stdout: (b) => process.stdout.write(b),
  stderr: (b) => process.stderr.write(b),
});
```

| Option | Meaning |
| :--- | :--- |
| `args` | Arguments for `java`, without the program name: `["-version"]`. `toolArgs(name, args)` builds them for `javac`, `jar`, `javap`, `jdeps` and `jshell`. |
| `workspace` | `[path, bytes]` pairs placed under `/work`, the working directory. The result's `workspace` holds every file there after the run. |
| `stdin` | Called with `{ write(bytes), end() }` to feed standard input. Without it, standard input is empty. |
| `stdout`, `stderr` | Receive output as `Uint8Array` chunks. |
