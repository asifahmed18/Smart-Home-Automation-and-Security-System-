#!/usr/bin/env python3
"""
md_to_docx.py — Convert the project's Markdown documents to Word (.docx).

Usage:
    python tools/md_to_docx.py input.md output.docx

Supports headings, paragraphs, bold/inline-code, bullet/numbered lists,
pipe tables and fenced code blocks. Sets the document author to Asif Ahmed.
"""
import re
import sys
from pathlib import Path

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Pt, RGBColor

INLINE_RE = re.compile(r"(\*\*.*?\*\*|`[^`]+`)")


def add_rich(paragraph, text: str) -> None:
    """Add text with **bold** and `code` inline formatting."""
    for token in INLINE_RE.split(text):
        if not token:
            continue
        if token.startswith("**") and token.endswith("**"):
            run = paragraph.add_run(token[2:-2])
            run.bold = True
        elif token.startswith("`") and token.endswith("`"):
            run = paragraph.add_run(token[1:-1])
            run.font.name = "Consolas"
            run.font.size = Pt(9)
        else:
            paragraph.add_run(token)


def shade(cell, fill: str) -> None:
    tc_pr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), fill)
    tc_pr.append(shd)


def add_code_block(doc, lines) -> None:
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(6)
    for i, line in enumerate(lines):
        if i:
            p.add_run().add_break()
        run = p.add_run(line)
        run.font.name = "Consolas"
        run.font.size = Pt(8.5)
        run.font.color.rgb = RGBColor(0x33, 0x33, 0x33)


def split_row(line: str):
    return [c.strip() for c in line.strip().strip("|").split("|")]


def is_separator(line: str) -> bool:
    cells = split_row(line)
    return bool(cells) and all(re.fullmatch(r":?-{2,}:?", c) for c in cells)


def convert(md_path: Path, docx_path: Path) -> None:
    text = md_path.read_text(encoding="utf-8")
    lines = text.splitlines()

    doc = Document()
    doc.core_properties.author = "Asif Ahmed"
    doc.core_properties.title = "CSE 331 — Smart Home Automation Project"
    normal = doc.styles["Normal"]
    normal.font.name = "Calibri"
    normal.font.size = Pt(10.5)

    i = 0
    while i < len(lines):
        line = lines[i]
        stripped = line.strip()

        # Fenced code block
        if stripped.startswith("```"):
            i += 1
            block = []
            while i < len(lines) and not lines[i].strip().startswith("```"):
                block.append(lines[i])
                i += 1
            i += 1
            add_code_block(doc, block)
            continue

        # Pipe table
        if stripped.startswith("|") and i + 1 < len(lines) and is_separator(lines[i + 1]):
            header = split_row(lines[i])
            i += 2
            rows = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                rows.append(split_row(lines[i]))
                i += 1
            table = doc.add_table(rows=1, cols=len(header))
            table.style = "Table Grid"
            table.alignment = WD_TABLE_ALIGNMENT.CENTER
            for c, value in enumerate(header):
                cell = table.rows[0].cells[c]
                cell.text = ""
                add_rich(cell.paragraphs[0], value)
                for run in cell.paragraphs[0].runs:
                    run.bold = True
                shade(cell, "DCE6F1")
            for row in rows:
                cells = table.add_row().cells
                for c in range(len(header)):
                    value = row[c] if c < len(row) else ""
                    cells[c].text = ""
                    add_rich(cells[c].paragraphs[0], value)
            doc.add_paragraph()
            continue

        # Headings
        m = re.match(r"^(#{1,6})\s+(.*)$", stripped)
        if m:
            level = len(m.group(1))
            p = doc.add_heading(level=min(level, 4))
            add_rich(p, m.group(2))
            i += 1
            continue

        # Horizontal rule
        if re.fullmatch(r"-{3,}|\*{3,}", stripped):
            i += 1
            continue

        # Lists
        m = re.match(r"^[-*]\s+(.*)$", stripped)
        if m:
            p = doc.add_paragraph(style="List Bullet")
            add_rich(p, m.group(1))
            i += 1
            continue
        m = re.match(r"^\d+\.\s+(.*)$", stripped)
        if m:
            p = doc.add_paragraph(style="List Number")
            add_rich(p, m.group(1))
            i += 1
            continue

        # Blank line
        if not stripped:
            i += 1
            continue

        # Plain paragraph: join markdown's soft-wrapped lines into one paragraph.
        parts = [stripped]
        i += 1
        while i < len(lines):
            nxt = lines[i].strip()
            if (not nxt or nxt.startswith(("|", "```", "#", "- ", "* ", "---"))
                    or re.match(r"^\d+\.\s", nxt)
                    or re.fullmatch(r"-{3,}|\*{3,}", nxt)):
                break
            parts.append(nxt)
            i += 1
        joined = " ".join(parts)
        p = doc.add_paragraph()
        if len(joined) < 60 and (joined.endswith("**") or joined.startswith("__")):
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        add_rich(p, joined)

    doc.save(docx_path)
    print(f"Wrote {docx_path}")


def main() -> None:
    if len(sys.argv) != 3:
        sys.exit("Usage: python md_to_docx.py input.md output.docx")
    convert(Path(sys.argv[1]), Path(sys.argv[2]))


if __name__ == "__main__":
    main()
