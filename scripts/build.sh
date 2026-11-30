#!/usr/bin/env bash
# Build everything from a clean checkout: the toolchains, a host JDK, the
# wasm JDK and the site. Works on Apple-silicon macOS and on Linux, arm64 and x86_64.
#
# Every tool is pinned in MODULE.bazel and fetched by Bazel; GNU make, m4,
# autoconf and libffi are built here from their pinned sources. The host
# needs a C/C++ compiler (BUILD_CC, BUILD_CXX: cc and c++ by default), and
# on Linux the headers a JDK build needs (see .github/workflows/pages.yml).
#
#   OUT   work directory, kept between runs for incremental builds
#         (default: .build in the repository)
#   SITE  where to write the site (default: $OUT/site)
#
# usage: scripts/build.sh [tools|host|jdk|site|all]   (default: all)
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${OUT:-$REPO/.build}"
SITE="${SITE:-$OUT/site}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN)}"
BAZEL="$REPO/scripts/bazel"
mkdir -p "$OUT"

case "$(uname -s)/$(uname -m)" in
  Darwin/arm64) EM=mac_arm64 NODE=darwin_arm64 JDK=macos_aarch64 PY=aarch64-apple-darwin ;;
  # No Temurin 27 boot JDK is published for Intel Macs.
  Linux/aarch64 | Linux/arm64) EM=linux_arm64 NODE=linux_arm64 JDK=linux_aarch64 PY=aarch64-unknown-linux-gnu ;;
  Linux/x86_64) EM=linux NODE=linux_amd64 JDK=linux_x86_64 PY=x86_64-unknown-linux-gnu ;;
  *) echo "unsupported host: $(uname -s)/$(uname -m)" >&2; exit 1 ;;
esac

# Bazel's canonical names for the repositories this host needs.
REPOS=(
  "+http_archive+openjdk_src"
  "+http_archive+libffi_src"
  "+http_archive+gnumake"
  "+http_archive+gnum4"
  "+http_archive+autoconf"
  "+http_archive+bootjdk_$JDK"
  "emsdk++emscripten_deps+emscripten_bin_$EM"
  "rules_nodejs++node+node24_$NODE"
  "rules_python++python+python_3_14_$PY"
)

fetch() {
  local args=()
  for r in "${REPOS[@]}"; do args+=("--repo=@@$r"); done
  "$BAZEL" fetch "${args[@]}"
}

EXT="$("$BAZEL" info output_base 2>/dev/null)/external"
JDKSRC="$EXT/+http_archive+openjdk_src"
BOOTJDK="$EXT/+http_archive+bootjdk_$JDK"
EMSDK_BIN="$EXT/emsdk++emscripten_deps+emscripten_bin_$EM"
NODE_BIN="$EXT/rules_nodejs++node+node24_$NODE/bin/nodejs/bin"
EMSDK_PYTHON="$EXT/rules_python++python+python_3_14_$PY/bin/python3"
TOOLS="$OUT/tools"
LIBFFI="$OUT/libffi"

export EMSDK_PYTHON BUILD_CC="${BUILD_CC:-cc}" BUILD_CXX="${BUILD_CXX:-c++}"
export EM_CONFIG="$OUT/em/config.py" EM_CACHE="$OUT/em/cache"
export PATH="$TOOLS/bin:$EMSDK_BIN/emscripten:$NODE_BIN:$PATH"

# GNU make, m4 and autoconf for the host; Emscripten's config; libffi for wasm.
do_tools() {
  fetch
  if [[ ! -x "$TOOLS/bin/autoconf" ]]; then
    local work="$OUT/tools-src"
    rm -rf "$work" && mkdir -p "$work"
    for t in gnum4 gnumake autoconf; do
      cp -R "$EXT/+http_archive+$t" "$work/$t" && chmod -R u+w "$work/$t"
      (cd "$work/$t" && CC="$BUILD_CC" ./configure --prefix="$TOOLS" -q && make -s -j"$JOBS" && make -s install) > "$work/$t.log" 2>&1 \
        || { tail -30 "$work/$t.log"; exit 1; }
    done
  fi

  mkdir -p "$OUT/em"
  cat > "$EM_CONFIG" <<EOF
LLVM_ROOT = '$EMSDK_BIN/bin'
BINARYEN_ROOT = '$EMSDK_BIN'
NODE_JS = '$NODE_BIN/node'
CACHE = '$EM_CACHE'
EOF

  if [[ ! -f "$LIBFFI/lib/libffi.a" ]]; then
    local work="$OUT/libffi-src"
    rm -rf "$work" && cp -R "$EXT/+http_archive+libffi_src" "$work" && chmod -R u+w "$work"
    (cd "$work" &&
      emconfigure ./configure --host=wasm32-unknown-emscripten --prefix="$LIBFFI" \
        --enable-static --disable-shared --disable-dependency-tracking --disable-builddir \
        --disable-multi-os-directory --disable-raw-api --disable-docs CFLAGS="-O2 -pthread" &&
      emmake make -j"$JOBS" && make install) > "$OUT/libffi.log" 2>&1 \
      || { tail -30 "$OUT/libffi.log"; exit 1; }
  fi
}

port_build() {
  JDKSRC="$JDKSRC" BOOTJDK="$BOOTJDK" EMSDK_BIN="$EMSDK_BIN" LIBFFI="$LIBFFI" \
    BUILDDIR="$OUT/jdk" HOSTBUILDDIR="$OUT/host" JOBS="$JOBS" \
    bash "$REPO/port/build.sh" "$@"
}

# A native JDK from the same source: jlink and the build tools must match
# the wasm JDK's release exactly.
do_host() {
  [[ -x "$OUT/host/images/jdk/bin/jlink" ]] || port_build host
}

do_jdk() {
  [[ -f "$OUT/jdk/spec.gmk" ]] || port_build configure
  port_build make static-jdk-image jmods
}

do_site() {
  BUILDDIR="$OUT/jdk" HOSTBUILDDIR="$OUT/host" OUT="$SITE" bash "$REPO/scripts/build-site.sh"
}

case "${1:-all}" in
  tools) do_tools ;;
  host) do_tools; do_host ;;
  jdk) do_tools; do_host; do_jdk ;;
  site) do_site ;;
  all) do_tools; do_host; do_jdk; do_site ;;
  *) echo "usage: $0 [tools|host|jdk|site|all]" >&2; exit 2 ;;
esac
