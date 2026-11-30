"""Replaces @BUILD@ in a page with the first 16 hex digits of the SHA-256 of
the given files. The id versions the JDK and the scripts that load it, which
the service worker caches until it changes.

usage: stamp_build.py <in.html> <out.html> <file>...
"""

import hashlib
import sys


def main():
    src, out, files = sys.argv[1], sys.argv[2], sys.argv[3:]
    digest = hashlib.sha256()
    for name in files:
        with open(name, "rb") as f:
            digest.update(f.read())
    with open(src, encoding="utf-8") as f:
        page = f.read()
    with open(out, "w", encoding="utf-8") as f:
        f.write(page.replace("@BUILD@", digest.hexdigest()[:16]))


if __name__ == "__main__":
    main()
