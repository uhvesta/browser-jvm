import React from "react";
import Layout from "@theme/Layout";
import Link from "@docusaurus/Link";

const FEATURES = [
  {
    title: "The real OpenJDK",
    body: "HotSpot's Zero interpreter, the class library and javac, built with OpenJDK's own configure and make. A few patches; no JVM written from scratch.",
  },
  {
    title: "Runs in the tab",
    body: "Compile with javac, run classes and jars with arguments and standard input, or open jshell. Your files stay in the browser. Nothing runs on a server.",
  },
  {
    title: "Hermetic build",
    body: "Bazel pins every source and toolchain. One command builds the JDK and the site on Apple-silicon macOS or on Linux, arm64 or x86_64.",
  },
];

export default function Home() {
  return (
    <Layout description="The real OpenJDK, compiled to WebAssembly, running in your browser.">
      <header className="hero hero--jvm">
        <div className="container">
          <h1>browser-jvm</h1>
          <p>The real OpenJDK, compiled to WebAssembly, running in your browser.</p>
          <div className="hero__buttons">
            <Link className="button button--primary button--lg" href="pathname:///playground/" target="_self">
              Open the playground
            </Link>
            <Link className="button button--secondary button--lg" to="/docs/">
              Read the docs
            </Link>
          </div>
          <div className="terminal" aria-label="An example session">
            <span className="cmd">$ java -version</span>{"\n"}
            openjdk version "27.0.1.1" 2026-11-17{"\n"}
            OpenJDK Runtime Environment (build 27.0.1.1){"\n"}
            OpenJDK Zero VM (build 27.0.1.1, interpreted mode, static){"\n"}
            <span className="cmd">$ javac -d . Main.java &amp;&amp; java Main Ada</span>{"\n"}
            Hello from OpenJDK Zero VM 27.0.1.1 on wasm32{"\n"}
            args: [Ada]{"\n"}
            <span className="cmd">$ jshell</span>{"\n"}
            jshell&gt; IntStream.rangeClosed(1, 5).sum(){"\n"}
            $1 ==&gt; 15
          </div>
        </div>
      </header>
      <main className="container features">
        <div className="row">
          {FEATURES.map((f) => (
            <div key={f.title} className="col col--4">
              <h3>{f.title}</h3>
              <p>{f.body}</p>
            </div>
          ))}
        </div>
      </main>
    </Layout>
  );
}
