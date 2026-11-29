<h1 align=center>shutokou-nx</h1>

<p align=center>Nintendo Switch &amp; PC static recompilation of <strong>Import Tuner Challenge</strong> (<em>Shutokou Battle X</em>), built with ReXGlue and reNut on deko3d from <a href="https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base">renut_nx_ultimate_base</a>.</p>

> [!NOTE]
> **Live Web Installer:** Use [**shutokou-nx-installer**](https://en07z.github.io/shutokou-nx-installer/) ([GitHub repo](https://github.com/EN07Z/shutokou-nx-installer)) to build the Switch SD card package directly in your browser from your own Xbox 360 disc (`.iso`) or extracted game files.  
> This repository contains **no game files and no game-generated code**. You must supply your own legally obtained copy of *Import Tuner Challenge* (`555307EE`).

## Overview

- **Target game:** *Import Tuner Challenge* (Title ID `555307EE`, XDK `2.0.3215`, single executable `default.xex`; no Title Update or DLC)
- **Switch release:** Version `0.5.0`, author `EN07Z` (`sdmc:/switch/itc-nx/itc-nx.nro`)
- **Targets:** Nintendo Switch (`deko3d` via plume, built with `BANJO_PGO=use`, `BANJO_SWITCH_LTO=ON`, `BANJO_RENUT_RELEASE_SHADERS=ON`) and PC (Vulkan via MSYS2 UCRT64 Clang, used for code generation, censuses, and guard verification)
- **Minimum Switch resolution:** `1280x720` handheld / `1920x1080` docked (`banjo_renut_dynamic_resolution_handheld` disabled), with SMAA (`banjo_renut_smaa_after_ps = "60025B9099AE93EA"`)

## Port & Optimization Highlights

- **XDK `2.0.3215` Rendering Layer:** Implemented `kVertexShaderContainer = 0x250`, XDK `2.0.3215` D3D device offsets & command-buffer hooks, `0x102A0E0x` shader headers, and SMAA composite detection.
- **`XenosRecomp` Switch Shader Fix:** Added `SpliceOutlinedBranches` in [app/thirdparty/reblue-XenosRecomp/XenosRecomp/shader_recompiler.cpp](app/thirdparty/reblue-XenosRecomp/XenosRecomp/shader_recompiler.cpp) to eliminate `switch(pc)` state machines (`10,990–14,008` instructions, `255` GPRs, `32–36 KB` local scratch -> `606–630` instructions, `35–36` GPRs, `0` scratch on Car Select and Interior Camera pixel shaders).
- **`deko3d` & Draw-Path Tuning:** Enabled `banjo_deko3d_uam_pressure` (`UAM_BANJO_FLAGS=77247`, shipped prebuilt DKSH cache `deko3d_shaders_f77247.bin` + `.idx`), `asura_renut_clear_binds_cleared_only`, `deadpool_drop_unused_depth`, `banjo_renut_deferred_chain`, `asura_deko3d_vtx_state_dedupe`, MeshObject descriptor-keyed 2-way cache, and inlined hot draw helpers in [draw.cpp](app/src/renut_engine/gpu/render/draw.cpp).
- **CPU Hot Natives & Verified Codegen ([docs/itc-near-exact.md](docs/itc-near-exact.md)):**
  - Hand-written native Genki 16-byte ring allocator `banjo::hand::n_8258CAA0::Native` (`itc_hand_ring_alloc`) + `4` CRT/helper entries in [app/src/cpu/hot/hand.txt](app/src/cpu/hot/hand.txt).
  - `369` guard-verified localized bulk copies in [app/src/cpu/hot/localized_bulk.txt](app/src/cpu/hot/localized_bulk.txt) (`0` differences across `7,363,897` compared Switch guard calls and PC verify runs).
  - Census-cleared near-exact codegen (`BLUR_FPCR_ONE_MODE`, `BLUR_NEAR_EXACT`, `BLUR_NX_R1_ASSUME`, `SSASR_CALL_RELOADS`, `BLUR_LOCALIZE_ABI_TRUST`, `BANJO_GENERATED_NO_TRAPPING_MATH`, `SSASR_RELAXED_FLOATS`, and `SSASR_NON_EXACT` with `16` poll functions preserved in [app/config/loose_barriers_keep.txt](app/config/loose_barriers_keep.txt)).
  - Merged PGO+LTO profile counts checked into `pgo-inplace/` (`499` `.gcda` count files, no game code or data).
- **Audio & Core Pinning:** `banjo_renut_core_layout`, `asura_guest_main_priority_30`, `sasrt_gpu_vs_input_mask`, `audio_xma_kick_without_lock`, `audio_xma_kick_wake_idle_only`, `audio_switch_pump_pairs`, and `switch_thread_cores`.

## Installing on Nintendo Switch

For players, the easiest path is the [**shutokou-nx web installer**](https://en07z.github.io/shutokou-nx-installer/):

1. Open https://en07z.github.io/shutokou-nx-installer/ in Chrome or Edge.
2. Select your legally obtained *Import Tuner Challenge* Xbox 360 `.iso` or extracted game folder (`default.xex`, `DATA/`).
3. Click **Create itc-nx.zip** — the browser extracts & compiles all `515` disc shaders (`+ 13` runtime shaders in the NRO = `528` total), builds `deko3d_glsl.bin` and the `f77247` DKSH cache (`deko3d_shaders_f77247.bin` + `.idx`), LZ4/ZXC packs game archives (`3,199 MB -> 2,706 MB`), and streams `itc-nx.zip`.
4. Extract `itc-nx.zip` to the root of your Switch SD card (`sdmc:/switch/itc-nx/`). If updating from an older unpacked install, delete `sdmc:/switch/itc-nx/game_root/` first.
5. In **Sphaira**, select *Import Tuner Challenge*, press **X** -> **Install Forwarder**, set **Address Space** to **39-bit**, and launch from the Home Screen.

Configuration is read from `sdmc:/switch/itc-nx/renut.toml` (defaults compiled in via `app/itc_switch_defaults.toml`; `renut_play.toml` disables render-thread diagnostics).

## Building from Source

Requires Windows with MSYS2 UCRT64 Clang, Python 3.13, CMake + Ninja, [devkitPro](https://devkitpro.org) (`devkitA64`, `libnx`, `deko3d`, NVK SDK), and your own extracted *Import Tuner Challenge* game files linked or pointed at `app/assets`.

1. **Host tools (`rexglue.exe`, `glslangValidator.exe`):** `tools\build_host_mingw.bat`
2. **Code generation & PC build (generates `app/generated/`, `XenosRecomp.exe`, PC `renut.exe`):** Run `tools\codegen.ps1` / `tools\build_pc_mingw.bat` (see [docs/building.md](docs/building.md))
3. **Shader translation & release shader package (`deko3d_glsl.bin`):** `tools\switch_shaders.ps1` and `python tools\renut_release_shaders.py --keep out\itc_runtime_shaders.json`
4. **Switch NRO build:**
   - Guard build (verifies hot native/bulk copies): `tools\build_switch_guard.bat`
   - PGO+LTO release build (`pgo-inplace/`): configure `tools\build_switch.bat` with `-DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON -DSSASR_NO_AB=ON -DSSASR_NO_THREADSAFE_STATICS_MORE=ON -DBANJO_SWITCH_RENUT_DEBUG_INFO=OFF -DBANJO_SWITCH_DIAG_CENSUS=OFF -DBANJO_RENUT_RELEASE_SHADERS=ON`
5. **Package SD layout:** `powershell -NoProfile -ExecutionPolicy Bypass -File tools\package_switch.ps1 -Name final -Build app\out\switch-pgo-use -Guard app\out\switch-guard`

## Repository Layout & Documentation

<div align="center">

| Folder / Doc | Contents |
| --- | --- |
| `app/` | Game layer (`app/src/itc_*`, hooks, `renut_manifest.toml`), `reNut` renderer (`app/src/renut_engine/gpu`), `XenosRecomp`, `uam`, `plume` |
| `sdk/` | ReXGlue SDK with Switch/Horizon backend, codegen passes, LZ4/ZXC VFS readers |
| `tools/` | Build scripts, shader/DKSH cache pipeline, `itc_shader_files.py`, static censuses, Ryujinx/PC test runners, RenderDoc capture scripts |
| `dist/switch/itc-nx/` | Shipped Switch `renut.toml`, `renut_play.toml`, `renut_ab.toml`, `README.txt` |
| `pgo-inplace/` | Merged Switch PGO+LTO profile counts (`.gcda`) for `switch-pgo-use` |
| [docs/itc-ultimate-notes.md](docs/itc-ultimate-notes.md) | Port decisions, GPU/CPU optimizations, shader caches, media review, and benchmark results |
| [docs/itc-near-exact.md](docs/itc-near-exact.md) | Complete Step 6 census table, Step 7 hot copies, and static/PC/Switch guard verification |
| [docs/building.md](docs/building.md) | Base build, codegen, PGO, and Switch packaging instructions |
| [docs/ultimate-fixes.md](docs/ultimate-fixes.md) & [docs/off-by-default.md](docs/off-by-default.md) | Base universal fixes, switches, and measured defaults |

</div>

## Credits

- **[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest)** — [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) and the ports/fixes it carries (`renut-nx`, `katamari-nx`, `kameo-nx`, `rr6-nx`, `sasrt-nx`, `sa2-nx`, `blur-nx`, `vivapinata-nx`, `bangaio-nx`, `pacman-nx`, `keflings-nx`, `futari-nx`, `feedingfrenzy-nx`, `bejeweled3-nx`, etc.).
- **[Tom Clay](https://github.com/rexglue/rexglue-sdk)** & the **[Xenia](https://xenia.jp)** team — ReXGlue SDK.
- **reNut and [masterspike52](https://github.com/masterspike52/reNut)** — Direct3D-level renderer (reused with its author's permission; contributors credited in [app/README.md](app/README.md)).
- **[StevensND](https://github.com/StevensND/nfsmw-nx)** — `nfsmw-nx` Horizon SDK layer and profiling/PGO workflow.
- **[nebadasSwifty](https://github.com/nebadasSwifty/masseffect-nx)** — `masseffect-nx`.
- **[hedge-dev](https://github.com/hedge-dev/XenosRecomp)** — `XenosRecomp` shader translator.
- **[renderbag](https://github.com/renderbag/plume)** (`plume`), **fincs** (`deko3d`, `uam` + SwitchWakerHD patches), **[devkitPro](https://devkitpro.org)**, **[switchbrew](https://github.com/switchbrew/libnx)**, **[KhronosGroup](https://github.com/KhronosGroup/SPIRV-Cross)** (`SPIRV-Cross`), and contributors ([dishonored-nx](https://github.com/cznn999/dishonored-nx), `mk9-nx`, `ds3-nx`, `LostOdysseyRecomp`).
- Third-party libraries are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Legal

No affiliation with Genki, Ubisoft, Microsoft, or Nintendo. This repository contains no game files and no game-derived assets. Users must provide their own legally obtained copy of *Import Tuner Challenge*.

Source code is licensed under GPL-3.0 ([LICENSE](LICENSE)); SDK components remain under BSD-3-Clause and `XenosRecomp` under MIT (see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).
