#!/usr/bin/env python3
"""Safe keyword and page-range extractor for large PDF textbooks.

Prevents Context Window overflow by extracting only matching pages
(capped by --max-pages and --max-chars) instead of loading entire PDFs.
"""

from __future__ import annotations

import argparse
import pathlib
import sys


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Search or extract bounded pages from local textbook PDFs."
    )
    parser.add_argument(
        "--pdf",
        default="GiaoTrinhDSA.pdf",
        help="Path to the PDF file (default: GiaoTrinhDSA.pdf)",
    )
    parser.add_argument(
        "--query",
        default=None,
        help="Case-insensitive keyword/phrase to search across pages",
    )
    parser.add_argument(
        "--pages",
        default=None,
        help="1-based page range to read directly, e.g. '12-14' or '25'",
    )
    parser.add_argument(
        "--max-pages",
        type=int,
        default=3,
        help="Maximum number of matching pages to print (default: 3)",
    )
    parser.add_argument(
        "--max-chars",
        type=int,
        default=2500,
        help="Maximum characters printed per page (default: 2500)",
    )
    parser.add_argument(
        "--toc",
        action="store_true",
        help="Print embedded PDF table of contents (outlines) if present",
    )
    return parser.parse_args()


def parse_page_range(spec: str, total_pages: int) -> list[int]:
    if "-" in spec:
        start_s, end_s = spec.split("-", 1)
        start, end = int(start_s), int(end_s)
    else:
        start = end = int(spec)
    start = max(1, start)
    end = min(total_pages, end)
    if start > end:
        return []
    return list(range(start - 1, end))


def main() -> int:
    args = parse_args()
    pdf_path = pathlib.Path(args.pdf)
    if not pdf_path.exists():
        print(f"Error: PDF not found: {pdf_path}", file=sys.stderr)
        return 2

    try:
        import fitz  # PyMuPDF
    except ImportError:
        print(
            "Error: PyMuPDF ('fitz') is not installed. Run: pip install pymupdf",
            file=sys.stderr,
        )
        return 3

    doc = fitz.open(str(pdf_path))
    total = len(doc)
    print(f"[PDF] {pdf_path.name} ({total} pages)")

    if args.toc:
        toc = doc.get_toc()
        if not toc:
            print("No embedded PDF outline/TOC found.")
        else:
            for level, title, page in toc[:120]:
                indent = "  " * max(0, level - 1)
                print(f"{indent}- {title} (p.{page})")
        return 0

    if args.pages:
        indices = parse_page_range(args.pages, total)[: args.max_pages]
        for idx in indices:
            text = doc[idx].get_text("text").strip()
            print(f"\n--- Page {idx + 1} ---")
            print(text[: args.max_chars] if text else "[No extractable text / image page]")
        return 0

    if args.query:
        q = args.query.lower()
        hits = 0
        for idx in range(total):
            text = doc[idx].get_text("text")
            if q in text.lower():
                hits += 1
                print(f"\n=== Match #{hits} — Page {idx + 1} ===")
                print(text.strip()[: args.max_chars])
                if hits >= args.max_pages:
                    break
        if hits == 0:
            print(f"No text matches for '{args.query}'. (Note: some PDFs use image/CID encoding.)")
        return 0

    print("Specify --toc, --pages <range>, or --query <text>. Run --help for usage.")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
