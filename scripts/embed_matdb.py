#!/usr/bin/env python3
"""
Build material database artifacts from JSON:
  - gzip blob for LittleFS / examples (material_database.json.gz bytes)
  - optional C header with PROGMEM array for firmware

Default: example/json/material_database.json -> examples/matdb.gz
"""

from __future__ import annotations

import argparse
import gzip
import io
import sys
from pathlib import Path

BYTES_PER_LINE = 32


def repo_root() -> Path:
    return Path(__file__).resolve().parent.parent


def gzip_json_bytes(raw: bytes, original_name: str = "material_database.json") -> bytes:
    """Gzip with original filename in header (FNAME), like material_database.json.gz."""
    buf = io.BytesIO()
    with gzip.GzipFile(
        filename=original_name.encode("utf-8"),
        mode="wb",
        fileobj=buf,
        mtime=0,
    ) as gz:
        gz.write(raw)
    return buf.getvalue()


def write_c_header(out_path: Path, gz_data: bytes) -> None:
    body: list[str] = []
    n = len(gz_data)
    for i in range(0, n, BYTES_PER_LINE):
        chunk = gz_data[i : i + BYTES_PER_LINE]
        nums = ", ".join(str(b) for b in chunk)
        is_last = i + len(chunk) >= n
        if is_last:
            body.append(f"    {nums}")
        else:
            body.append(f"    {nums},")
    out_lines = [
        "//material_database.json.gz",
        "",
        "static const char material_database[] PROGMEM = {",
        *body,
        "};",
        "",
    ]
    out_path.write_text("\n".join(out_lines), encoding="utf-8")


def main() -> int:
    root = repo_root()
    ap = argparse.ArgumentParser(description="Build matdb.gz / matdb.h from material_database.json")
    ap.add_argument(
        "--input",
        type=Path,
        default=root / "example" / "json" / "material_database.json",
        help="Source JSON path",
    )
    ap.add_argument(
        "--gzip-out",
        type=Path,
        default=root / "examples" / "matdb.gz",
        help="Output .gz path",
    )
    ap.add_argument(
        "--header",
        type=Path,
        default=None,
        help="If set, write C header with PROGMEM array (e.g. lib/SpoolRfid/spool/DB/matdb.h)",
    )
    args = ap.parse_args()

    if not args.input.is_file():
        print(f"Input not found: {args.input}", file=sys.stderr)
        return 1

    raw = args.input.read_bytes()
    gz_data = gzip_json_bytes(raw)

    args.gzip_out.parent.mkdir(parents=True, exist_ok=True)
    args.gzip_out.write_bytes(gz_data)
    print(f"Wrote {len(gz_data)} bytes -> {args.gzip_out}")

    if args.header:
        args.header.parent.mkdir(parents=True, exist_ok=True)
        write_c_header(args.header, gz_data)
        print(f"Wrote header -> {args.header}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
