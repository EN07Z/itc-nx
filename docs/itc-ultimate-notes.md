# Import Tuner Challenge (`itc-nx`) — Port 504 Ultimate Rebase Release Notes

**Title ID:** `555307EE` (`default.xex`, XDK `2.0.3215`, no Title Update / DLC)
**Branch:** `ultimate` (seeded from `renut_nx_ultimate_base` at **Port 504**, `c46d2de7`)
**Reference Release:** `D:\itc\builds\release_itc-nx_0.5.0\itc-nx.nro` (`shipped-0.5.0` at Port 393)

## Highlights

1. **Full Rebase onto Ultimate Base Port 504 (`c46d2de7`):**
   - Inherits all upstream fixes and optimizations from Ports 394–504 (deko3d batching/barriers/descriptor cache, MM/PMULL hashing, scheduler/core layout, PGO/LTO toolchain, and upstreamed ITC fixes at Ports 409–412, 455, 459, 469, 486).
   - Grafts ITC's XDK `2.0.3215` D3D layout & 85 hooks, `itc_keys.cpp` (with Port 496 `frame_cap = "Game"`), Quest Mode Return-to-Garage synchronization fix (`app/src/renut_engine/garage_return_fix.cpp` for `sub_82197B00`), MSYS2 UCRT64 Clang host/PC support, and Ryujinx 1.3.3 no-loader memory fallback.

2. **Cleared Non-Exact Codegen & Runtime Optimizations (`docs/itc-near-exact.md`):**
   - Switch enables `BLUR_FPCR_ONE_MODE=ON`, `BLUR_NEAR_EXACT=ON` (`REX_NX_SNAN_PASS`, `REX_NX_FCTI_NO_NAN`, `REX_NX_RN_ONLY`, `REX_NX_XER_SO_ZERO`, `REX_NX_DIV_NO_CHECK`, `REX_NX_NO_TRAPS`, `REX_NX_VMINMAX_FAST`; `#41 REX_NX_FCMP_NO_UN` stays excluded after hitting `8` NaNs in Quest census), `BANJO_GENERATED_NO_TRAPPING_MATH=ON`, `SSASR_NON_EXACT=ON` (with `app/config/loose_barriers_keep.txt`, `16` functions kept), `113` indirect call promotions, `BLUR_NX_R1_ASSUME=1`, `SSASR_CALL_RELOADS=1`, and `kernel_handle_lookup_striped = true`.
   - PC remains bit-exact (`OFF`) as the verification oracle.

3. **Hot Machine Copies & Native Ring Allocator (`app/src/cpu/hot/`):**
   - Profiled across C1 Time Attack and Quest Mode -> Garage: `61` bulk machine copies (`app/src/cpu/hot/localized_bulk.txt`) plus hand-native Genki 16-byte ring allocator `n_8258CAA0` (`app/src/cpu/hot/hand.txt`, `localized.txt`).
   - Verified on PC (`52,051,526` guard calls compared, `24,267,780` on `n_8258CAA0`, `4,194,304` merged vector load checks, `0` differences) and Switch `switch-guard` (`4,159,673` TA + `4,499,200` Quest calls compared, `100M`-lane VMX fuzz suite, `banjo_hot_poison_dead=true`, `0` differences / `0` errors).
   - Fixed `PoisonDead` (`app/src/cpu/banjo_hot_guest.cpp`) to only poison ABI-volatile registers (`skip.gpr & 0x00001FF9u`, `skip.fpr & 0x00003FFFu`), protecting `n_8258CAA0`'s cold-path non-volatiles (`r1`, `r14..r31`).

4. **External Release Shaders, Prebuilt DKSH Cache, & PGO+LTO:**
   - `528 / 528` shaders packaged cleanly into `deko3d_glsl.bin` (`904,920` B).
   - Prebuilt DKSH cache `deko3d_shaders_f77247.bin` (`1,642` variants, `9,695,504` B, `0` failed): `uam 0 compiles`, `blocking: 0` in Time Attack.
   - Merged `banjo_pgo_1.stream` (`4.87 MB` TA) + `banjo_pgo_2.stream` (`4.85 MB` Quest) into `pgo-inplace/` (`518` `.gcda` files, `0` PGO mismatches) and built `app/out/switch-pgo-use/renut.nro` (`52,385,573` B) with `-DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON -DBANJO_RENUT_RELEASE_SHADERS=ON`.

## Switch Time Attack Benchmark Comparison (Ryujinx, `emu_504_ta.toml`, 30 fps game cap)

| Build | Driving Game FPS | 1% Low FPS | Render Thread Mean | Notes |
| --- | --- | --- | --- | --- |
| Raw Port 504 baseline (`emu_504_ta`) | 24.54–25.84 fps | 14.90 fps | 28.27–32.00 ms | Embedded shaders, before Steps 6–9 |
| Port 504 + Steps 6/7/4, no PGO/LTO (`emu_s4_release_ta`) | 28.80–28.95 fps | 19.95 fps | 26.06–29.30 ms | `0 uam`, `DKSH 400 hits` |
| **Port 504 + Steps 6/7/4 + PGO+LTO (`emu_s9_pgo_ta`)** | **29.15–29.75 fps** | **20.00 fps** | **21.12–24.15 ms** | **`-5.15 ms` render thread vs non-PGO**, `0 uam`, `DKSH 499 hits` |
| Reference `release_itc-nx_0.5.0` (`emu_ref_0_5_0_ta`, Port 393 PGO+LTO) | 29.40–29.95 fps | 24.72 fps | 17.35–19.07 ms | Port 393 reference |

## Media Compression (`docs/itc-media-compression.md`)

- **`.DAT` archives (`2.59 GiB` raw):** ZXC level 7 (512 KB blocks) compresses `BUILD.DAT` (`878.91 -> 739.60 MiB`, `4.4 s`) and `BUILD_CRS.DAT` (`1,770.96 -> 1,378.94 MiB`, `9.9 s`), saving **531.33 MiB**. Verified at `30.00 fps` (`0` failed opens) with `.lz4b` ZXC stand-ins on PC.
