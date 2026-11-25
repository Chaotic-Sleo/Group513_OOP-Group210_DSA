---
name: textbook-pdf-search
description: >-
  Use this skill whenever looking up definitions, examples, or chapter content
  in GiaoTrinhDSA.pdf (174 MB) or GiaoTrinhOOP.pdf without loading the raw PDF
  into the Context Window.
---

# Safe Textbook PDF Lookup

**CRITICAL RULE:** NEVER call `read_file` or `@`-mention `GiaoTrinhDSA.pdf` directly (174 MB, ~810 pages)—it will overflow the Context Window.

## Steps

1. **Check the Compact Chapter Index First:** Read `docs/references/dsa_chapters_index.md` (< 110 lines) or `PROJECT_REQUIREMENTS.md` to locate the relevant chapter/topic.
2. **Run Bounded Extraction Script:**
   ```bash
   python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --query "<keyword>" --max-pages 3
   ```
   Or inspect specific pages directly:
   ```bash
   python scripts/search_pdf.py --pdf GiaoTrinhDSA.pdf --pages 45-47
   ```
3. **If `pymupdf` (`fitz`) is Missing:** Install via `pip install pymupdf` (or `pip install -r requirements-dev.txt`).
4. **If `GiaoTrinhDSA.pdf` Returns Empty Text on Image/CID Pages:** Rely on `docs/references/dsa_chapters_index.md` and standard algorithm references (or Context7 for C++/Python syntax) rather than attempting raw binary PDF reads.
