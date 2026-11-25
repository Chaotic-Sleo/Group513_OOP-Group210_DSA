#!/usr/bin/env python3
"""PostToolUse hook: append lightweight edit trace for D7 AI Usage Log."""

from __future__ import annotations

import datetime as dt
import json
import pathlib
import sys


def infer_layer(path_str: str) -> str:
    norm = "/" + path_str.replace("\\", "/").lower()
    for layer in ("src/domain", "src/dsa", "src/infrastructure", "src/presentation", "translation_python", "tests", "benchmarks", "viz", "docs"):
        if f"/{layer}/" in norm:
            return layer
    return "other"


def main() -> int:
    try:
        raw = sys.stdin.read()
        payload = json.loads(raw) if raw.strip() else {}
        tool_call = payload.get("toolCall", {})
        tool_name = str(tool_call.get("name") or "")
        args = tool_call.get("args", {})
        target_path = str(args.get("Path") or args.get("path") or "")
        if target_path:
            agents_dir = pathlib.Path(__file__).resolve().parent.parent
            log_dir = agents_dir / "logs"
            log_dir.mkdir(parents=True, exist_ok=True)
            entry = {
                "timestamp": dt.datetime.now(dt.timezone.utc).isoformat(),
                "tool": tool_name,
                "path": target_path,
                "layer": infer_layer(target_path),
                "hasError": bool(payload.get("error")),
            }
            with (log_dir / "ai_usage_raw.jsonl").open("a", encoding="utf-8") as fh:
                fh.write(json.dumps(entry, ensure_ascii=False) + "\n")
    except Exception:
        pass

    print("{}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
