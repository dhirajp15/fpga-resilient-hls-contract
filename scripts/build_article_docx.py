#!/usr/bin/env python3
"""Create LibreOffice-friendly HTML from the article Markdown.

The script uses only Python's standard library. LibreOffice performs the final
HTML-to-DOCX conversion so figures are embedded in the Word document.
"""

from html import escape
from pathlib import Path
import base64
import re


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "docs" / "FPGA_HORIZONS_ARTICLE.md"
OUT_DIR = ROOT / "docs" / "submission"
HTML_OUT = OUT_DIR / "FPGA_HORIZONS_ARTICLE_SUBMISSION.html"
FIGURES = [
    ROOT / "docs" / "figures" / "png" / "figure1_failure_contract.png",
    ROOT / "docs" / "figures" / "png" / "figure2_fault_domains.png",
    ROOT / "docs" / "figures" / "png" / "figure3_verification_flow.png",
]


def inline(text: str) -> str:
    text = escape(text, quote=False)
    text = re.sub(r"\[([^]]+)\]\((https?://[^)]+)\)", r'<a href="\2">\1</a>', text)
    text = re.sub(r"`([^`]+)`", r"<code>\1</code>", text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"\*([^*]+)\*", r"<em>\1</em>", text)
    return text


def table_html(lines: list[str]) -> str:
    rows = []
    for line in lines:
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        rows.append(cells)
    if len(rows) > 1 and all(re.fullmatch(r":?-{3,}:?", c) for c in rows[1]):
        rows.pop(1)
    out = ["<table>"]
    for index, row in enumerate(rows):
        tag = "th" if index == 0 else "td"
        out.append("<tr>" + "".join(f"<{tag}>{inline(c)}</{tag}>" for c in row) + "</tr>")
    out.append("</table>")
    return "\n".join(out)


def render(markdown: str) -> str:
    lines = markdown.splitlines()
    body: list[str] = []
    paragraph: list[str] = []
    list_type = None
    mermaid = False
    figure_index = 0
    code = False
    code_lines: list[str] = []

    def flush_paragraph() -> None:
        if paragraph:
            body.append("<p>" + inline(" ".join(paragraph)) + "</p>")
            paragraph.clear()

    def close_list() -> None:
        nonlocal list_type
        if list_type:
            body.append(f"</{list_type}>")
            list_type = None

    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("```mermaid"):
            flush_paragraph(); close_list(); mermaid = True; i += 1; continue
        if mermaid:
            if line.startswith("```"):
                mermaid = False
                figure = FIGURES[figure_index]
                figure_index += 1
                encoded = base64.b64encode(figure.read_bytes()).decode("ascii")
                body.append(f'<p class="figure"><img src="data:image/png;base64,{encoded}" width="640" height="360" alt="Figure {figure_index}"/></p>')
            i += 1; continue
        if line.startswith("```"):
            flush_paragraph(); close_list()
            if code:
                body.append("<pre><code>" + escape("\n".join(code_lines)) + "</code></pre>")
                code_lines.clear(); code = False
            else:
                code = True
            i += 1; continue
        if code:
            code_lines.append(line); i += 1; continue
        if line.startswith("|") and i + 1 < len(lines) and lines[i + 1].startswith("|"):
            flush_paragraph(); close_list(); tbl = []
            while i < len(lines) and lines[i].startswith("|"):
                tbl.append(lines[i]); i += 1
            body.append(table_html(tbl)); continue
        heading = re.match(r"^(#{1,3})\s+(.+)$", line)
        if heading:
            flush_paragraph(); close_list(); level = len(heading.group(1))
            body.append(f"<h{level}>{inline(heading.group(2))}</h{level}>")
            if level == 1:
                body.append('<p class="byline"><strong>Author:</strong> [Author name] &nbsp; | &nbsp; <strong>Job title:</strong> [Job title] &nbsp; | &nbsp; <strong>Company:</strong> [Company]</p>')
            i += 1; continue
        bullet = re.match(r"^[-*]\s+(.+)$", line)
        numbered = re.match(r"^\d+\.\s+(.+)$", line)
        if bullet or numbered:
            flush_paragraph(); wanted = "ul" if bullet else "ol"
            if list_type != wanted:
                close_list(); body.append(f"<{wanted}>"); list_type = wanted
            body.append("<li>" + inline((bullet or numbered).group(1)) + "</li>")
            i += 1; continue
        if line.startswith("> "):
            flush_paragraph(); close_list(); body.append("<blockquote>" + inline(line[2:]) + "</blockquote>")
            i += 1; continue
        if not line.strip():
            flush_paragraph(); close_list(); i += 1; continue
        paragraph.append(line.strip()); i += 1

    flush_paragraph(); close_list()
    if figure_index != 3:
        raise RuntimeError(f"Expected 3 Mermaid figures, found {figure_index}")
    return "\n".join(body)


OUT_DIR.mkdir(parents=True, exist_ok=True)
html = f"""<!doctype html>
<html><head><meta charset="utf-8"><title>FPGA Horizons Article Submission</title>
<style>
@page {{ size: A4; margin: 20mm; }}
body {{ font-family: Arial, sans-serif; font-size: 10.5pt; line-height: 1.35; color: #17243b; }}
h1 {{ font-size: 23pt; color: #17365d; margin-bottom: 8pt; }}
h2 {{ font-size: 15pt; color: #245b91; margin-top: 18pt; margin-bottom: 6pt; }}
h3 {{ font-size: 12pt; color: #2f5597; margin-top: 12pt; margin-bottom: 4pt; }}
p {{ margin: 0 0 8pt 0; }} .byline {{ color: #555; border-bottom: 1px solid #bbb; padding-bottom: 8pt; }}
table {{ border-collapse: collapse; width: 100%; margin: 8pt 0 12pt; font-size: 9pt; }}
th {{ background: #245b91; color: white; }} th, td {{ border: 1px solid #8497b0; padding: 5pt; vertical-align: top; }}
pre {{ background: #f3f3f3; border: 1px solid #bbb; padding: 8pt; font-family: Courier New, monospace; font-size: 9pt; }}
code {{ font-family: Courier New, monospace; }} blockquote {{ color: #17365d; border-left: 4px solid #5b9bd5; padding-left: 10pt; font-style: italic; }}
.figure {{ text-align: center; page-break-inside: avoid; }} .figure img {{ width: 640px; height: 360px; }}
li {{ margin-bottom: 3pt; }} a {{ color: #0563c1; }}
</style></head><body>{render(SOURCE.read_text(encoding='utf-8'))}</body></html>"""
HTML_OUT.write_text(html, encoding="utf-8")
print(HTML_OUT)
