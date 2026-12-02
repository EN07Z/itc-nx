# Import Tuner Challenge (`555307EE`) — Media Compression Assessment

Assessment performed on the unpacked Title ID `555307EE` retail game assets at `C:\Users\Aykhan\Documents\recomps\itc\game\extracted`.

## Asset Inventory

| Group | Files | Uncompressed Size | Notes |
|---|---:|---:|---|
| `.DAT` archives (`BUILD.DAT`, `BUILD_CRS.DAT`) | 2 | 2,778,595,328 B (2,649.87 MiB) | `BUILD.DAT`: 921,606,144 B (878.91 MiB); `BUILD_CRS.DAT`: 1,856,989,184 B (1,770.96 MiB) |
| `.wmv` movies | 12 | 477.88 MiB | All ASF `WMV3` streams |
| `.xwb` wave banks | 102 | 67.92 MiB | Format tags: PCM/0 (`67.74 MiB`), tag 1 (`0.18 MiB`); already small |

## Archive Compression Measurements (`.lz4b` / ZXC)

Packer built from `tools/zxcb_pack.cpp` (`out/zxcb_pack.exe`). Tested directly against the full game archives:

| Archive | Uncompressed | ZXC level 7 (512 KB blocks) | Ratio | Pack Time | LZ4 HC level 9 (256 KB blocks) | Ratio | Pack Time |
|---|---:|---:|---:|---:|---:|---:|---:|
| `BUILD.DAT` | 921,606,144 B (878.91 MiB) | 775,521,887 B (739.60 MiB) | 84.15% | 4.4 s | 762.4 MB | 86.7% | 18.0 s |
| `BUILD_CRS.DAT` | 1,856,989,184 B (1,770.96 MiB) | 1,445,924,391 B (1,378.94 MiB) | 77.86% | 9.9 s | 1,404.9 MB | 79.3% | 37.4 s |
| **Total `.DAT`** | **2,778,595,328 B (2,649.87 MiB)** | **2,221,446,278 B (2,118.54 MiB)** | **79.95%** | **14.3 s** | **2,167.3 MB** | **~81.7%** | **55.4 s** |

- Net `.DAT` savings with ZXC level 7: **531.33 MiB** (~3.9x faster packing than LZ4 HC 9 and faster runtime decompression on Switch).

## Runtime Verification

- Test run `pc_s8_zxc_test` (`75s`, PC build pointed at temporary compressed copy with `BUILD.DAT.lz4b` + `BUILD_CRS.DAT.lz4b` ZXC stand-ins replacing the raw `.DAT`s):
  - **30.00 fps**, **0 failed opens**, clean Quest cutscene (`captura_005_0075s.png`).
  - Temporary `out/media_test/` removed after verification.

## Installer & Video / Audio Recommendations

- **Archives (`BUILD.DAT`, `BUILD_CRS.DAT`):** Ship ZXC level 7 (512 KB block) compression as the default preset in the web installer (no re-packing needed beyond `zxcb_pack` ZXC 7, saving ~531 MiB).
- **Movies (`12` × `.wmv`, `477.88 MiB`):** All `WMV3` ASF streams; suitable for web-installer size-tier AV1/H.264 re-encode (`installer` media profile) if smaller Switch SD footprint is desired, kept untouched in the unpacked game dir here so game data stays unmodified.
- **Wave banks (`102` × `.xwb`, `67.92 MiB`):** Predominantly uncompressed PCM (`67.74 MiB`), small enough that compression is optional (~68 MiB total).
