// Service worker for the site.
//
// Threads need SharedArrayBuffer, which the browser offers only to a
// cross-origin isolated page: one served with COOP same-origin and COEP
// require-corp. GitHub Pages can't set headers, so this worker adds them
// to every response from this origin, the page's workers included.
//
// URLs with ?v=<build> (the JDK, java.wasm and the scripts that load them)
// are cached until a build with another version replaces them.
"use strict";

const CACHE = "browser-jvm";

self.addEventListener("install", () => self.skipWaiting());
self.addEventListener("activate", (event) => event.waitUntil(self.clients.claim()));

self.addEventListener("fetch", (event) => {
  const url = new URL(event.request.url);
  if (event.request.method !== "GET" || url.origin !== self.location.origin) return;
  event.respondWith(respond(event.request, url));
});

async function respond(request, url) {
  if (!url.searchParams.has("v")) return isolated(await fetch(request));
  const cache = await caches.open(CACHE);
  const hit = await cache.match(request);
  if (hit) return isolated(hit);
  const response = await fetch(request);
  if (response.ok) {
    await cache.put(request, response.clone());
    // Drop this file's copies from other builds.
    for (const old of await cache.keys()) {
      const oldUrl = new URL(old.url);
      if (oldUrl.pathname === url.pathname && oldUrl.search !== url.search) await cache.delete(old);
    }
  }
  return isolated(response);
}

function isolated(response) {
  if (response.type === "opaque" || response.type === "opaqueredirect") return response;
  const headers = new Headers(response.headers);
  headers.set("Cross-Origin-Opener-Policy", "same-origin");
  headers.set("Cross-Origin-Embedder-Policy", "require-corp");
  headers.set("Cross-Origin-Resource-Policy", "same-origin");
  return new Response(response.body, { status: response.status, statusText: response.statusText, headers });
}
