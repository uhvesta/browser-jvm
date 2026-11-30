// Syntax highlighting for the editor: Java source turned into spans, drawn
// under the transparent text of the textarea. One pass of one regular
// expression; good enough for colors, not a parser.
"use strict";

const highlight = (() => {
  const KEYWORDS = new Set(("abstract assert break case catch class const continue default do else enum " +
    "exports extends final finally for goto if implements import instanceof interface module native new " +
    "non-sealed open opens package permits private protected provides public record requires return sealed " +
    "static strictfp super switch synchronized this throw throws to transient transitive try uses var void " +
    "volatile when while with yield").split(" "));
  const TYPES = new Set("boolean byte char double float int long short".split(" "));
  const LITERALS = new Set(["true", "false", "null"]);

  const TOKEN = new RegExp([
    /(\/\/[^\n]*|\/\*[\s\S]*?(?:\*\/|$))/, // 1 comment
    /("""[\s\S]*?(?:"""|$)|"(?:[^"\\\n]|\\.)*"?|'(?:[^'\\\n]|\\.)*'?)/, // 2 string, text block, char
    /(@\s*[A-Za-z_$][\w$]*(?:\.[A-Za-z_$][\w$]*)*)/, // 3 annotation
    /(\b(?:0[xX][\da-fA-F_]+|0[bB][01_]+|(?:\d[\d_]*\.?[\d_]*|\.\d[\d_]*)(?:[eE][+-]?\d+)?)[lLfFdD]?\b)/, // 4 number
    /([A-Za-z_$][\w$]*)/, // 5 word
  ].map((r) => r.source).join("|"), "g");

  const escape = (s) => s.replace(/[&<>]/g, (c) => (c === "&" ? "&amp;" : c === "<" ? "&lt;" : "&gt;"));
  const span = (cls, s) => '<span class="' + cls + '">' + escape(s) + "</span>";

  function java(text) {
    let html = "", last = 0, m;
    TOKEN.lastIndex = 0;
    while ((m = TOKEN.exec(text))) {
      html += escape(text.slice(last, m.index));
      last = TOKEN.lastIndex;
      const [s, comment, string, annotation, number, word] = m;
      if (comment) html += span("t-comment", s);
      else if (string) html += span("t-string", s);
      else if (annotation) html += span("t-annotation", s);
      else if (number) html += span("t-number", s);
      else if (KEYWORDS.has(word)) html += span("t-keyword", s);
      else if (TYPES.has(word) || /^[A-Z][\w$]*[a-z][\w$]*$/.test(word)) html += span("t-type", s);
      else if (LITERALS.has(word)) html += span("t-number", s);
      else if (text[last] === "(") html += span("t-call", s);
      else html += escape(s);
    }
    return html + escape(text.slice(last));
  }

  // HTML for the text of a file named path.
  return (path, text) => (/\.(java|jsh)$/.test(path || "") ? java(text) : escape(text));
})();
