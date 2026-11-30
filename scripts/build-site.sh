#!/usr/bin/env bash
# Assemble the static site from a built wasm JDK.
#
#   BUILDDIR      wasm JDK build output (images/static-jdk, images/jmods)
#   HOSTBUILDDIR  host JDK build output; its jlink links the module set
#   EMSDK_PYTHON  python
#   OUT           site directory to write (default: site)
#
# The site gets java.js and java.wasm, the JDK runtime bundle
# (jdk.bundle.gz) and the files under web/.
set -euo pipefail

: "${BUILDDIR:?}" "${HOSTBUILDDIR:?}" "${EMSDK_PYTHON:?}"
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${OUT:-$REPO/site}"

# Modules in the browser JDK: everything a typical program or jar uses,
# plus the tools the site offers (javac, jar, javap, jdeps, jshell).
# java.desktop is not built (no AWT or Swing), and nothing that needs it.
MODULES=java.base,java.compiler,java.instrument,java.logging,java.management
MODULES+=,java.naming,java.net.http,java.prefs,java.scripting,java.sql
MODULES+=,java.sql.rowset,java.transaction.xa,java.xml,java.xml.crypto
MODULES+=,jdk.charsets,jdk.compiler,jdk.crypto.ec,jdk.httpserver,jdk.jartool
MODULES+=,jdk.jdeps,jdk.jshell,jdk.localedata,jdk.net,jdk.unsupported
MODULES+=,jdk.zipfs

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

"$HOSTBUILDDIR/images/jdk/bin/jlink" \
  --module-path "$BUILDDIR/images/jmods" \
  --add-modules "$MODULES" \
  --strip-debug --no-man-pages --no-header-files --include-locales=en \
  --output "$TMP/jdk"

rm -rf "$OUT"
mkdir -p "$OUT"
"$EMSDK_PYTHON" "$REPO/port/pack_jdk.py" "$TMP/jdk" "$OUT/jdk.bundle.gz"
cp "$BUILDDIR/images/static-jdk/bin/java" "$OUT/java.js"
cp "$BUILDDIR/images/static-jdk/bin/java.wasm" "$OUT/java.wasm"
cp -R "$REPO/web/." "$OUT/"
# The build id versions the JDK and the scripts that load it, which the
# service worker caches until the id changes.
BUILD="$(cd "$OUT" && cat java.js java.wasm jdk.bundle.gz runner.js jvm-host.js | "$EMSDK_PYTHON" -c 'import hashlib,sys; print(hashlib.sha256(sys.stdin.buffer.read()).hexdigest()[:16])')"
sed -i.bak "s/@BUILD@/$BUILD/" "$OUT/index.html" && rm "$OUT/index.html.bak"
# GitHub Pages: serve files as they are, without Jekyll.
touch "$OUT/.nojekyll"
echo "site: $OUT"
