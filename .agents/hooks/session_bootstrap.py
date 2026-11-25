#!/usr/bin/env python3
"""SessionStart hook: inject concise project & context-hygiene reminder."""

from __future__ import annotations

import json
import sys


def main() -> int:
    try:
        sys.stdin.read()
    except Exception:
        pass

    msg = (
        "Unified OOP+DSA Workspace active. Read @docs/state/PROGRESS.md first. "
        "NEVER read GiaoTrinhDSA.pdf directly (use scripts/search_pdf.py). "
        "Keep src/domain/ free of I/O & raw new/delete; src/dsa/ allows templates + Rule of Five."
    )
    print(json.dumps({"injectSteps": [{"systemMessage": {"systemMessage": msg}}]}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
