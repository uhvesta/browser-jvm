// Compiles tests/Hello.java with javac on the wasm JDK under Node, runs it
// with java, and checks what it prints: the site's build, end to end.
"use strict";

const { execFileSync } = require("child_process");
const fs = require("fs");
const path = require("path");

const [runNode, site, source] = process.argv.slice(2).map((p) => path.resolve(p));
const work = fs.mkdtempSync(path.join(process.env.TEST_TMPDIR || require("os").tmpdir(), "smoke-"));
fs.copyFileSync(source, path.join(work, "Hello.java"));

function run(tool, ...args) {
  return execFileSync(process.execPath, [runNode, site, tool, ...args], { cwd: work, encoding: "utf8" });
}

run("javac", "Hello.java");
if (!fs.existsSync(path.join(work, "Hello.class"))) throw new Error("javac wrote no Hello.class");
const out = run("java", "Hello", "wasm", "JVM");
if (out.trim() !== "Hello, wasm JVM!") throw new Error(`java printed ${JSON.stringify(out)}`);
console.log(out.trim());
