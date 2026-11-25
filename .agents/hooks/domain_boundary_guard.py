#!/usr/bin/env python3
"""PreToolUse hook & CI scanner: enforce OOP Domain Core boundary rules.

Checks C++ files inside src/domain/ for forbidden direct I/O/system includes,
dynamic_cast, or raw owning new/delete.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import re
import sys

FORBIDDEN_INCLUDES = re.compile(
    r"^\s*#\s*include\s*<\s*(iostream|fstream|sstream|cstdio|chrono|random|filesystem)\s*>",
    re.MULTILINE,
)
FORBIDDEN_DYNAMIC_CAST = re.compile(r"\bdynamic_cast\s*<")
FORBIDDEN_NEW = re.compile(r"\bnew\s+[A-Za-z_:]")
FORBIDDEN_DELETE = re.compile(r"(?<!=\s)\bdelete\b(?:\s*\[\s*\])?\s+[A-Za-z_(]")


def strip_cpp_comments(code: str) -> str:
    code = re.sub(r"/\*.*?\*/", "", code, flags=re.DOTALL)
    code = re.sub(r"//.*?$", "", code, flags=re.MULTILINE)
    return code


def check_domain_code(text: str) -> list[str]:
    clean = strip_cpp_comments(text)
    violations: list[str] = []
    if m := FORBIDDEN_INCLUDES.search(clean):
        violations.append(f"Forbidden Domain I/O/system include: <{m.group(1)}>")
    if FORBIDDEN_DYNAMIC_CAST.search(clean):
        violations.append("Forbidden dynamic_cast in src/domain/ (OOP Section 6.2 & 18)")
    if FORBIDDEN_NEW.search(clean):
        violations.append("Forbidden raw `new` in src/domain/ (use std::unique_ptr or value members)")
    if FORBIDDEN_DELETE.search(clean):
        violations.append("Forbidden raw `delete` in src/domain/ (Rule of Zero required here)")
    return violations


def is_domain_cpp(path_str: str) -> bool:
    norm = path_str.replace("\\", "/").lower()
    if "/src/domain/" not in f"/{norm}":
        return False
    return norm.endswith((".hpp", ".h", ".cpp", ".cc"))


def scan_all_repo() -> int:
    repo_root = pathlib.Path(__file__).resolve().parent.parent.parent
    domain_dir = repo_root / "src" / "domain"
    if not domain_dir.exists():
        print("Domain directory not found; nothing to scan.")
        return 0

    all_errors: list[str] = []
    for path in sorted(domain_dir.rglob("*")):
        if path.is_file() and path.suffix.lower() in {".hpp", ".h", ".cpp", ".cc"}:
            text = path.read_text(encoding="utf-8", errors="replace")
            for v in check_domain_code(text):
                all_errors.append(f"{path.relative_to(repo_root)}: {v}")

    if all_errors:
        for err in all_errors:
            print(f"BOUNDARY VIOLATION: {err}", file=sys.stderr)
        return 1
    print("Domain boundary scan passed (0 violations).")
    return 0


def run_hook() -> int:
    try:
        raw = sys.stdin.read()
        payload = json.loads(raw) if raw.strip() else {}
    except Exception:
        print(json.dumps({"decision": "allow"}))
        return 0

    args = payload.get("toolCall", {}).get("args", {})
    target_path = str(args.get("Path") or args.get("path") or "")
    if not is_domain_cpp(target_path):
        print(json.dumps({"decision": "allow"}))
        return 0

    code_snippet = str(args.get("Content") or args.get("Replacement") or "")
    violations = check_domain_code(code_snippet)
    if violations:
        print(
            json.dumps(
                {
                    "decision": "deny",
                    "reason": "OOP Domain Core boundary check failed: " + "; ".join(violations),
                }
            )
        )
        return 0

    print(json.dumps({"decision": "allow"}))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Guard src/domain/ OOP boundaries.")
    parser.add_argument("--scan-all", action="store_true", help="Scan all C++ files in src/domain/")
    ns = parser.parse_args()
    if ns.scan_all:
        return scan_all_repo()
    return run_hook()


if __name__ == "__main__":
    raise SystemExit(main())
