// @ts-check
const { themes } = require("prism-react-renderer");

/** @type {import('@docusaurus/types').Config} */
module.exports = {
  title: "browser-jvm",
  tagline: "The real OpenJDK, compiled to WebAssembly, running in your browser.",
  url: "https://uhvesta.github.io",
  baseUrl: "/browser-jvm/",
  organizationName: "uhvesta",
  projectName: "browser-jvm",
  trailingSlash: true,
  onBrokenLinks: "throw",
  markdown: { hooks: { onBrokenMarkdownLinks: "throw" } },
  i18n: { defaultLocale: "en", locales: ["en"] },

  presets: [
    [
      "classic",
      /** @type {import('@docusaurus/preset-classic').Options} */
      ({
        docs: {
          path: "../docs",
          routeBasePath: "docs",
          sidebarPath: require.resolve("./sidebars.js"),
          editUrl: "https://github.com/uhvesta/browser-jvm/edit/main/",
        },
        blog: false,
        theme: { customCss: require.resolve("./src/css/custom.css") },
      }),
    ],
  ],

  themeConfig:
    /** @type {import('@docusaurus/preset-classic').ThemeConfig} */
    ({
      colorMode: { respectPrefersColorScheme: true },
      navbar: {
        title: "browser-jvm",
        items: [
          { type: "docSidebar", sidebarId: "docs", position: "left", label: "Docs" },
          // The playground is a separate static app; a full page load gives
          // its service worker the page.
          { href: "pathname:///playground/", label: "Playground", position: "left", target: "_self" },
          { href: "https://github.com/uhvesta/browser-jvm", label: "GitHub", position: "right" },
        ],
      },
      footer: {
        style: "dark",
        links: [
          {
            title: "Docs",
            items: [
              { label: "Introduction", to: "/docs/" },
              { label: "Using the playground", to: "/docs/playground/" },
              { label: "How it works", to: "/docs/architecture/" },
            ],
          },
          {
            title: "Project",
            items: [
              { label: "Playground", href: "pathname:///playground/", target: "_self" },
              { label: "GitHub", href: "https://github.com/uhvesta/browser-jvm" },
              { label: "OpenJDK", href: "https://openjdk.org" },
            ],
          },
        ],
      },
      prism: {
        theme: themes.github,
        darkTheme: themes.dracula,
        additionalLanguages: ["java", "bash"],
      },
    }),
};
