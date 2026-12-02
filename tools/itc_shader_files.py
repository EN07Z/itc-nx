#!/usr/bin/env python3
"""itc-nx (2026-11-28): where the web installer finds Import Tuner Challenge's shaders in the player's files.

Three disc sources, plus a small runtime-only fallback in the NRO:
  - default.xex (3 containers in out/renut_image.bin);
  - DATA/SHADERS/*.{xpu,xvu} (standalone uncompressed 0x102A0Exx containers, codec "raw");
  - DATA/BUILD/TXR/BUILD.DAT and BUILD_CRS.DAT (16-byte TOC entries + Oberhumer UCL NRV2B-8 le32 chunks, codec "ucl",
    or uncompressed chunks, codec "raw").

Greedy set cover picks the smallest archive chunks per uncovered shader hash so the browser only reads & decodes the
few chunks holding shaders rather than the full 3.2 GB of archives. Any container in out/renut_shader_dump that is in
none of the disc files (e.g. runtime-patched shaders) is copied into --runtime-dir for embedding in the release NRO via
tools/renut_release_shaders.py --only.

  python tools/itc_shader_files.py --image out/renut_image.bin --game <game folder> --wanted out/renut_shader_dump \
      --out out/itc_shader_files.json [--runtime-dir out/itc_runtime_shaders] [--tsv <pre-scanned tsv>]
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import sys

import xxhash


def nrv2b_le32_decompress(src: bytes, dst_len: int) -> bytes:
    bb = 0
    bc = 0
    ilen = 0
    n = len(src)

    def getbit():
        nonlocal bb, bc, ilen
        if bc == 0:
            bb = struct.unpack_from('<I', src, ilen)[0]
            ilen += 4
            bc = 32
        bc -= 1
        return (bb >> bc) & 1

    dst = bytearray()
    last_m_off = 1
    while True:
        while getbit():
            if ilen >= n or len(dst) >= dst_len:
                return bytes(dst)
            dst.append(src[ilen])
            ilen += 1
        m_off = 1
        while True:
            m_off = m_off * 2 + getbit()
            if getbit():
                break
        if m_off == 2:
            m_off = last_m_off
        else:
            m_off = (m_off - 3) * 256 + src[ilen]
            ilen += 1
            if m_off == 0xFFFFFFFF:
                break
            m_off += 1
            last_m_off = m_off
        m_len = getbit() * 2 + getbit()
        if m_len == 0:
            m_len = 1
            while True:
                m_len = m_len * 2 + getbit()
                if getbit():
                    break
            m_len += 2
        m_len += 1 + (m_off > 0xD00)
        pos = len(dst) - m_off
        for _ in range(m_len):
            dst.append(dst[pos])
            pos += 1
    return bytes(dst)


UCL_MAGIC = b'\x00\xe9UCL\xff\x01\x1a'


def unpack_ucl(data: bytes) -> bytes:
    if len(data) < 18 or data[:8] != UCL_MAGIC or data[12] != 0x2B:
        return data
    pos = 18
    out = bytearray()
    while pos + 4 <= len(data):
        ulen = struct.unpack_from('>I', data, pos)[0]
        pos += 4
        if ulen == 0:
            break
        clen = struct.unpack_from('>I', data, pos)[0]
        pos += 4
        if clen < ulen:
            out.extend(nrv2b_le32_decompress(data[pos:pos + clen], ulen))
        else:
            out.extend(data[pos:pos + ulen])
        pos += clen
    return bytes(out)


def find_all_shaders(data: bytes):
    pat = re.compile(rb'\x10\x2a[\x0e\x11]')
    for m in pat.finditer(data):
        o = m.start()
        if o + 0x18 > len(data):
            continue
        flags = struct.unpack_from('>I', data, o)[0]
        top = flags & 0xFFFFFF00
        virt, phys = struct.unpack_from('>II', data, o + 4)
        if not (0x18 <= virt < 0x10000 and 0 < phys < 0x100000 and (phys & 3) == 0 and o + virt + phys <= len(data)):
            continue
        if top == 0x102A0E00:
            defs, consts, info = struct.unpack_from('>III', data, o + 12)
            if not (defs < virt and consts < virt and 0x18 <= info < virt):
                continue
        else:
            if virt < 0x24 or o + 0x24 > len(data):
                continue
            ct, dt, so = struct.unpack_from('>III', data, o + 0x10)
            if not (ct < virt and dt < virt and 0x24 <= so < virt - 8):
                continue
            poff, psize = struct.unpack_from('>II', data, o + so)
            if poff + psize != phys:
                continue
        yield o, virt + phys, ('vs' if flags & 1 else 'ps')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--image', required=True)
    ap.add_argument('--game', required=True)
    ap.add_argument('--wanted', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--runtime-dir', default='')
    ap.add_argument('--tsv', default='', help='optional pre-scanned TSV of archive hits')
    a = ap.parse_args()

    wanted = {n[:-4].lower(): open(os.path.join(a.wanted, n), 'rb').read()
              for n in os.listdir(a.wanted) if re.fullmatch(r'(vs|ps)_[0-9a-f]{16}\.bin', n)}
    image = open(a.image, 'rb').read()
    in_image = {}
    for s, blob in wanted.items():
        if blob in image:
            in_image[s] = hashlib.sha256(blob).hexdigest()

    records = []
    covered = set(in_image)

    sh_dir = os.path.join(a.game, 'DATA', 'SHADERS')
    if os.path.isdir(sh_dir):
        for fn in sorted(os.listdir(sh_dir)):
            p = os.path.join(sh_dir, fn)
            if not os.path.isfile(p):
                continue
            d = open(p, 'rb').read()
            if len(d) < 0x18:
                continue
            k = 'vs' if struct.unpack_from('>I', d, 0)[0] & 1 else 'ps'
            nm = f'{k}_{xxhash.xxh3_64_hexdigest(d)}'
            if nm in wanted and nm not in covered and d == wanted[nm]:
                covered.add(nm)
                records.append({
                    'file': f'DATA/SHADERS/{fn}',
                    'offset': 0,
                    'stored': len(d),
                    'size': len(d),
                    'codec': 'raw',
                    'containers': [{'at': 0, 'length': len(d), 'sha256': hashlib.sha256(d).hexdigest()}],
                })

    by_chunk = {}
    if a.tsv and os.path.isfile(a.tsv):
        for l in open(a.tsv, encoding='utf-8'):
            nm, rel_dat, off, stored, blen, codec, at, slen = l.strip().split('\t')
            if nm in wanted and nm not in covered:
                key = (rel_dat, int(off), int(stored), int(blen), codec)
                by_chunk.setdefault(key, {})[nm] = (int(at), int(slen), hashlib.sha256(wanted[nm]).hexdigest())
    else:
        for base_name in ('BUILD_CRS', 'BUILD'):
            toc_p = os.path.join(a.game, 'DATA', 'BUILD', 'TXR', base_name + '.TOC')
            dat_p = os.path.join(a.game, 'DATA', 'BUILD', 'TXR', base_name + '.DAT')
            rel_dat = f'DATA/BUILD/TXR/{base_name}.DAT'
            if not (os.path.isfile(toc_p) and os.path.isfile(dat_p)):
                continue
            toc = open(toc_p, 'rb').read()
            cnt = struct.unpack_from('>I', toc, 0)[0]
            seen_off = set()
            with open(dat_p, 'rb') as df:
                for i in range(cnt):
                    sec, stored, uncomp, _ = struct.unpack_from('>4I', toc, 16 + i * 16)
                    if not stored or not uncomp:
                        continue
                    off = sec * 0x800
                    if off in seen_off:
                        continue
                    seen_off.add(off)
                    df.seek(off)
                    sbuf = df.read(stored)
                    codec = 'ucl' if sbuf[:8] == UCL_MAGIC else 'raw'
                    buf = unpack_ucl(sbuf) if codec == 'ucl' else sbuf
                    here = {}
                    for at, slen, k in find_all_shaders(buf):
                        blob = buf[at:at + slen]
                        nm = f'{k}_{xxhash.xxh3_64_hexdigest(blob)}'
                        if nm in wanted and nm not in covered and nm not in here and blob == wanted[nm]:
                            here[nm] = (at, slen, hashlib.sha256(blob).hexdigest())
                    if here:
                        by_chunk[(rel_dat, off, stored, len(buf), codec)] = here

    uncovered = set(wanted) - covered
    while uncovered and by_chunk:
        best = max(by_chunk.items(), key=lambda kv: len(set(kv[1]) & uncovered) / kv[0][2])
        k, m = best
        take = {nm: v for nm, v in m.items() if nm in uncovered}
        if not take:
            break
        uncovered -= set(take)
        rel_dat, off, stored, blen, codec = k
        records.append({
            'file': rel_dat,
            'offset': off,
            'stored': stored,
            'size': blen,
            'codec': codec,
            'containers': [{'at': c[0], 'length': c[1], 'sha256': c[2]} for c in take.values()],
        })
        del by_chunk[k]

    records.sort(key=lambda r: (r['file'], r['offset']))
    out = {'image_sha256': sorted(in_image.values()), 'files': records}
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(out, f, indent=1)

    if a.runtime_dir:
        shutil.rmtree(a.runtime_dir, ignore_errors=True)
        os.makedirs(a.runtime_dir, exist_ok=True)
        for nm in sorted(uncovered):
            open(os.path.join(a.runtime_dir, nm + '.bin'), 'wb').write(wanted[nm])

    arch_recs = [r for r in records if r['file'].startswith('DATA/BUILD/')]
    print(f'itc_shader_files: {len(wanted)} shaders: {len(in_image)} in image, '
          f'{sum(len(r["containers"]) for r in records) - sum(len(r["containers"]) for r in arch_recs)} in DATA/SHADERS, '
          f'{sum(len(r["containers"]) for r in arch_recs)} in {len(arch_recs)} archive chunks '
          f'({sum(r["stored"] for r in arch_recs) / 1e6:.2f} MB stored), {len(uncovered)} runtime-only -> {a.out}')


if __name__ == '__main__':
    main()
