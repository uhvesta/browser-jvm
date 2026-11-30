"""Serves a built website at http://localhost:PORT/browser-jvm/, the path
GitHub Pages serves it at, so its links work unchanged.

usage: serve.py <site dir> [port]"""

import functools
import http.server
import sys

BASE = "/browser-jvm"


class Handler(http.server.SimpleHTTPRequestHandler):
    def translate_path(self, path):
        if path.startswith(BASE + "/"):
            path = path[len(BASE):]
        return super().translate_path(path)

    def do_GET(self):
        if not self.path.startswith(BASE + "/"):
            self.send_response(302)
            self.send_header("Location", BASE + "/")
            self.end_headers()
            return
        super().do_GET()


def main():
    site = sys.argv[1]
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 8000
    handler = functools.partial(Handler, directory=site)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), handler)
    print(f"http://localhost:{port}{BASE}/", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
