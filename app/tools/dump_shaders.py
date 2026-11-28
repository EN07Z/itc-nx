#!/usr/bin/env python3
"""itc-nx (2026-11-27): dump Import Tuner Challenge's Xenos shader containers for Renut's renderer.

The base's build calls ``app/tools/dump_shaders.py`` (Renut's dump of an asset bundle tree) when its shader directory
is missing. This game keeps its shaders in two places, and this script takes both:

  * ``DATA/SHADERS/*.xpu`` / ``*.xvu`` -- complete Xenos shader containers as shipped (flags ``0x102A0E00`` vertex,
    ``0x102A0E01`` pixel, size in the big-endian word at offset 4);
  * containers inside ``DATA/BUILD/*.DAT`` (flags ``0x102A11xx`` / ``0x102A0Exx``), found by a word scan and cut out
    with the same size field.

Every container is written as ``<name>.bin`` into ``--out`` plus a ``manifest.csv`` (name,size,source), which the build
takes as the dump's output stamp. Renut skips a draw whose shader the cache lacks, so a short list shows as invisible
objects; add more containers later by putting them in the same folder.

    python app/tools/dump_shaders.py --assets <extracted disc> --out <repo>/out/renut_shader_dump
"""
import argparse
import hashlib
import os
import struct
import sys

FLAG_VERTEX = 0x102A0E00
FLAG_PIXEL = 0x102A0E01


def container_flags(name: str) -> bool:
    return name.lower().endswith((".xpu", ".xvu", ".xsh"))


def cut(data: bytes, offset: int):
    """The container at `offset`, by the big-endian size word, or None if not a valid Xenos shader."""
    if offset + 28 > len(data):
        return None
    flags, size = struct.unpack_from(">II", data, offset)
    if not (0x102A0E00 <= flags <= 0x102A0EFF or 0x102A1100 <= flags <= 0x102A11FF):
        return None
    if size < 64 or size > 65536 or offset + size > len(data):
        return None
    w2, _w3, w4, w5, w6, _w7 = struct.unpack_from(">6I", data, offset + 8)
    if w4 != 0x18 or not (0 < w2 < size and 0 < w5 <= size and 0 < w6 <= size):
        return None
    return data[offset:offset + size]


def scan_dat(data: bytes):
    found = []
    for pat in (b"\x10\x2a\x0e\x00", b"\x10\x2a\x0e\x01", b"\x10\x2a\x11\x00", b"\x10\x2a\x11\x01"):
        idx = 0
        while True:
            idx = data.find(pat, idx)
            if idx < 0:
                break
            blob = cut(data, idx)
            if blob:
                found.append((idx, blob))
            idx += 4
    return found


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--assets", required=True, help="the extracted disc (default.xex and DATA/)")
    ap.add_argument("--out", required=True)
    ap.add_argument("--allow-problems", action="store_true", help="accepted for call compatibility")
    args = ap.parse_args()

    assets = os.path.abspath(args.assets)
    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)
    rows = []

    seen = set()
    shader_dir = os.path.join(assets, "DATA", "SHADERS")
    if os.path.isdir(shader_dir):
        for name in sorted(os.listdir(shader_dir)):
            src = os.path.join(shader_dir, name)
            if not os.path.isfile(src):
                continue
            with open(src, "rb") as f:
                data = f.read()
            blob = cut(data, 0) or data
            seen.add(hashlib.sha1(blob).hexdigest())
            # A vertex and a pixel shader can share a base name (XBM_SH_T0.xvu / .xpu), so keep the extension in the
            # dumped name; XenosRecomp identifies a container by its own header, not by the file name.
            stem = os.path.splitext(name)[0]
            ext = os.path.splitext(name)[1].lstrip(".").lower() or "bin"
            dst = os.path.join(out, "%s_%s.bin" % (stem, ext))
            with open(dst, "wb") as f:
                f.write(blob)
            rows.append((os.path.basename(dst), len(blob), "DATA/SHADERS/" + name))

    build_dir = os.path.join(assets, "DATA", "BUILD")
    if os.path.isdir(build_dir):
        for dp, _, fs in sorted(os.walk(build_dir)):
            for name in sorted(fs):
                if not name.lower().endswith(".dat"):
                    continue
                src = os.path.join(dp, name)
                rel = os.path.relpath(src, assets).replace("\\", "/")
                with open(src, "rb") as f:
                    data = f.read()
                for index, (off, blob) in enumerate(scan_dat(data)):
                    h = hashlib.sha1(blob).hexdigest()
                    if h in seen:
                        continue
                    seen.add(h)
                    dst_name = "%s_%03d.bin" % (os.path.splitext(name)[0].lower(), index)
                    with open(os.path.join(out, dst_name), "wb") as f:
                        f.write(blob)
                    rows.append((dst_name, len(blob), "%s@0x%X" % (rel, off)))

    img_path = os.path.join(os.path.dirname(out), "renut_image.bin")
    if os.path.isfile(img_path):
        with open(img_path, "rb") as f:
            data = f.read()
        for index, (off, blob) in enumerate(scan_dat(data)):
            h = hashlib.sha1(blob).hexdigest()
            if h in seen:
                continue
            seen.add(h)
            dst_name = "xex_%03d.bin" % index
            with open(os.path.join(out, dst_name), "wb") as f:
                f.write(blob)
            rows.append((dst_name, len(blob), "renut_image.bin@0x%X" % (0x82000000 + off)))

    with open(os.path.join(out, "manifest.csv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("name,size,source\n")
        for name, size, source in rows:
            f.write("%s,%d,%s\n" % (name, size, source))

    vertex = sum(1 for _, _, s in rows if s.endswith(".xvu"))
    print("dump_shaders: %d containers (%d .xvu from DATA/SHADERS), %d bytes, in %s"
          % (len(rows), vertex, sum(r[1] for r in rows), out))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
