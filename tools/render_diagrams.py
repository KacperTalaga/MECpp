#!/usr/bin/env python3
"""Collect every ```mermaid block from docs/analysis/*.md into one HTML page.

Usage:
    python tools/render_diagrams.py            # writes docs/analysis/diagrams.html
    python tools/render_diagrams.py -o out.html

Open the generated file in a browser (needs internet: Mermaid is loaded from a CDN).
Diagrams that fail to parse are shown in red with the error message, and listed
in window.diagramErrors (handy for automated checks).
"""

from __future__ import annotations

import argparse
import html
import re
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DOCS_DIR = REPO_ROOT / "docs" / "analysis"
DEFAULT_OUTPUT = DOCS_DIR / "diagrams.html"

FENCE_RE = re.compile(r"^```mermaid\s*\n(.*?)^```\s*$", re.MULTILINE | re.DOTALL)
HEADING_RE = re.compile(r"^(#{1,6})\s+(.*)$", re.MULTILINE)

PAGE_TEMPLATE = """<!DOCTYPE html>
<html lang="pl">
<head>
<meta charset="utf-8">
<title>EuroSim — diagramy</title>
<style>
  body {{ font-family: system-ui, sans-serif; margin: 0; background: #f8fafc; color: #0f172a; }}
  header {{ background: #0f172a; color: #f8fafc; padding: 16px 32px; }}
  header p {{ margin: 4px 0 0; color: #cbd5e1; font-size: 14px; }}
  nav {{ padding: 12px 32px; background: #e2e8f0; font-size: 14px; }}
  nav a {{ margin-right: 16px; }}
  main {{ padding: 16px 32px 64px; }}
  h2 {{ margin-top: 40px; border-bottom: 2px solid #cbd5e1; padding-bottom: 4px; }}
  figure {{ background: #fff; border: 1px solid #e2e8f0; border-radius: 8px; margin: 16px 0; padding: 16px; overflow-x: auto; }}
  figcaption {{ font-weight: 600; margin-bottom: 8px; color: #334155; }}
  .error {{ border-color: #dc2626; background: #fef2f2; }}
  .error pre {{ color: #991b1b; white-space: pre-wrap; }}
</style>
</head>
<body>
<header>
  <h1>EuroSim — diagramy dokumentacji analitycznej</h1>
  <p>Wygenerowane przez tools/render_diagrams.py z docs/analysis/*.md — nie edytuj ręcznie.</p>
</header>
<nav>{nav}</nav>
<main>
{sections}
</main>
<script type="module">
  import mermaid from "https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.esm.min.mjs";
  mermaid.initialize({{ startOnLoad: false, securityLevel: "loose", theme: "default" }});
  window.diagramErrors = [];
  const blocks = document.querySelectorAll("pre.mermaid");
  for (const [index, block] of blocks.entries()) {{
    const source = block.textContent;
    try {{
      const {{ svg }} = await mermaid.render(`diagram-${{index}}`, source);
      block.outerHTML = svg;
    }} catch (error) {{
      const figure = block.closest("figure");
      figure.classList.add("error");
      block.textContent = `Błąd parsowania: ${{error.message}}\\n\\n${{source}}`;
      window.diagramErrors.push({{ index, caption: figure.querySelector("figcaption").textContent, message: error.message }});
    }}
  }}
  window.diagramsDone = true;
</script>
</body>
</html>
"""


def nearest_heading(text: str, position: int) -> str:
    """Return the last Markdown heading that appears before `position`."""
    headings = [m for m in HEADING_RE.finditer(text) if m.start() < position]
    return headings[-1].group(2).strip() if headings else ""


def collect(doc: Path) -> list[tuple[str, str]]:
    text = doc.read_text(encoding="utf-8")
    return [(nearest_heading(text, m.start()), m.group(1)) for m in FENCE_RE.finditer(text)]


def build_page(docs: list[Path]) -> tuple[str, int]:
    nav_items, sections, total = [], [], 0
    for doc in docs:
        diagrams = collect(doc)
        if not diagrams:
            continue
        anchor = doc.stem
        nav_items.append(f'<a href="#{anchor}">{html.escape(doc.name)}</a>')
        figures = "\n".join(
            f"<figure><figcaption>{html.escape(caption)}</figcaption>"
            f'<pre class="mermaid">{html.escape(source)}</pre></figure>'
            for caption, source in diagrams
        )
        sections.append(f'<h2 id="{anchor}">{html.escape(doc.name)}</h2>\n{figures}')
        total += len(diagrams)
    page = PAGE_TEMPLATE.format(nav="".join(nav_items), sections="\n".join(sections))
    return page, total


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-o", "--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    order = ["README.md", "architecture.md", "flows.md", "tournament-format.md", "work-plan.md"]
    docs = sorted(DOCS_DIR.glob("*.md"), key=lambda p: (order.index(p.name) if p.name in order else len(order), p.name))
    page, total = build_page(docs)
    args.output.write_text(page, encoding="utf-8")
    print(f"{total} diagram(s) -> {args.output}")


if __name__ == "__main__":
    main()
