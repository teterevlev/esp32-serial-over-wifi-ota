#!/usr/bin/env python3
"""Generate PROGMEM headers from web/*.html|css|js → web/generated/*.html.h etc."""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB = ROOT / "web"
OUT = WEB / "generated"

ASSETS = [
    ("portal.html", "PORTAL_HTML"),
    ("portal.css", "PORTAL_CSS"),
    ("portal.js", "PORTAL_JS"),
    ("app.html", "APP_HTML"),
    ("app.css", "APP_CSS"),
    ("app.js", "APP_JS"),
]


def pick_delim(text: str) -> str:
    delim = "webasset"
    while f"){delim}\"" in text or f"){delim}(" in text or f"){delim}\n" in text:
        delim += "x"
    return delim


def embed_file(src: Path, var_name: str, out: Path) -> None:
    data = src.read_text(encoding="utf-8")
    if not data.endswith("\n"):
        data += "\n"
    delim = pick_delim(data)
    out.write_text(
        "\n".join(
            [
                "#pragma once",
                "#include <Arduino.h>",
                f"// Generated from web/{src.name} — do not edit by hand",
                f'// Re-run: scripts/embed-web.sh  (or scripts\\embed-web.bat)',
                f"static const char {var_name}[] PROGMEM = R\"{delim}(",
                data.rstrip("\n"),
                f"){delim}\";",
                "",
            ]
        ),
        encoding="utf-8",
    )
    print(f"  {src.name} → {out.relative_to(ROOT)}")


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    print(f"==> embed-web → {OUT.relative_to(ROOT)}/")
    for name, var in ASSETS:
        src = WEB / name
        if not src.is_file():
            print(f"missing {src}", file=sys.stderr)
            return 1
        # portal.html → portal.html.h
        out = OUT / f"{name}.h"
        embed_file(src, var, out)
    print("==> done")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
