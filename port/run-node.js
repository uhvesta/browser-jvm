#!/usr/bin/env node
// Runs the browser build of the wasm JDK under Node, the way the site does:
// JDK from the bundle on an in-memory filesystem, one instance per run. The
// current directory is mounted at /work, and that is where it runs.
//
// usage: run-node.js <site dir> <tool> [args...]
//   tool is java, or one of the JDK tools run as java -m (javac, jar, ...)
"use strict";

const fs = require("fs");
const path = require("path");
const { runJava, parseBundle, toolArgs, WORK } = require("../web/jvm-host.js");

async function main() {
  const [site, tool, ...rest] = process.argv.slice(2);
  const args = toolArgs(tool, rest);
  if (!site || !args) {
    console.error("usage: run-node.js <site dir> <java|javac|jar|javap|jdeps|jshell> [args...]");
    process.exit(2);
  }
  const zlib = require("zlib");
  const bundle = zlib.gunzipSync(fs.readFileSync(path.join(site, "jdk.bundle.gz")));
  const jdk = parseBundle(bundle.buffer.slice(bundle.byteOffset, bundle.byteOffset + bundle.byteLength));
  const factory = require(path.resolve(site, "java.js"));

  function stdin(input) {
    process.stdin.on("data", (b) => input.write(b));
    process.stdin.on("end", () => input.end());
  }

  const { code } = await runJava({
    factory,
    jdk,
    args,
    stdin,
    stdout: (b) => fs.writeSync(1, b),
    stderr: (b) => fs.writeSync(2, b),
    setup(Module) {
      Module.FS.mkdir(WORK + "/host");
      Module.FS.mount(Module.NODEFS, { root: process.cwd() }, WORK + "/host");
    },
    cwd: WORK + "/host",
  });
  process.exit(code);
}

main().catch((e) => {
  console.error(e);
  process.exit(1);
});
