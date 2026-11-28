# Import Tuner Challenge (`itc-nx`) — Ultimate Base Rebase Plan

**Created:** 2026-11-28
**Worktree:** `D:\itc\itc-nx-ultimate` (branch `ultimate`)
**Original repo & shipped release:** `D:\itc\itc-nx` (`8fac3d1f`), `D:\itc\builds\2026-11-28_0632_final\COPY_TO_SD_switch_itc-nx\itc-nx.nro`
**Base:** `<RECOMPS>\base` (unpacked copy of `renut_nx_ultimate_base` at **port 393**)
**Title / XDK:** Import Tuner Challenge (`555307EE`), single executable (`default.xex`), Direct3D / XDK `2.0.3215` (no Title Update, no DLC)

## 1. Lineage
- `itc-nx` started from `renut_nx_ultimate_base` at **port 333** (`78f47764`) and added 7 commits through `8fac3d1f`.
- `renut_nx_ultimate_base` carried nothing from `itc-nx` yet; port `393` added 60 ports (`dmc_devil-nx` 334–357, `pokersmash-nx` 358–369, `state_block_scan` 370, `xdk_sigmatch` 371, `ssasr-nx` 372–385, `asura-nx` / `renut_delta_layout_guard` / not-exact census prompts 386–393).
- Rebase seeded commit 1 (`0ede9f9e`) as the complete port-393 tree (`git ls-files` verified identical to `base`, including FFmpeg's configure-made headers).

## 2. Inventory & Final Status

### List (a) — ITC Game Layer (grafted onto `base` port 393 — DONE)
1. **Identity, CMake & Player TOMLs:** `555307EE`, `RENUT_GAME_NAME="Import Tuner Challenge"`, `/switch/itc-nx/itc-nx.nro`, `itc_icon.jpg`, `itc_keys.cpp` / `itc_builtin_config.h.in`, `itc_switch*.toml` (`banjo_renut_smaa_after_ps="60025B9099AE93EA"`), `dist/switch/itc-nx/renut*.toml`, `dist/switch/README.txt`, `tools/package_switch.ps1`, `tools/run_*.ps1`, `tools/rdc_run.ps1`, `tools/make_itc_tomls.py`, `tools/make_emu_toml.py`.
2. **Codegen Manifest & Config:** `default.xex` boundaries, 26 overrides, `renut_funcs.toml`, `renut_hooks.toml`, `overrides.toml`; regenerated with `base` 393 `rexglue.exe` + `post_codegen.py`, `82` indirect promotions (`app/indirect_promotions.txt`), `16` poll keep-list entries (`app/config/loose_barriers_keep.txt`).
3. **XDK `2.0.3215` D3D Device Layout & Hooks:** Grafted onto port-393 `d3d/` + `command_buffers.cpp` + `render/draw.{h,cpp}` + `backend/queued.cpp` without losing ports `334–393`.
4. **Game Shader Lists & `itc_shader_files.py`:** `528` total shaders compiled (`0` failed), `1,082` DKSH variants prebuilt (`0` failed), `out/itc_runtime_shaders.json` (`13` runtime shaders) for `--keep`.
5. **Hot Machine Copies & Cleared Near-Exact Forms:** `278` verified bulk copies (`app/src/cpu/hot/localized_bulk.txt`), cleared near-exact defaults persisted in `app/CMakeLists.txt` & `tools/{post_codegen,localize_native}.py` (details in `docs/itc-near-exact.md`).

### List (b) — Work Left Behind (superseded / better in `base` Port 393)
- `katamari_dlc_unlock_packs` leak fix -> superseded by port 342 `dmc_dlc_katamari_packs_title_gate` in `dlc_install.cpp`.
- Missing cvars / MSAA gate in `game_menu.cpp` -> superseded by port 189 / `base` `rex::cvar::GetFlagInfo(key)` & `KATAMARI_BUILTIN_CONFIG` gate.
- Old `banjo_switch_default.h` indirection -> superseded by port 341 `d3d::kDeviceOffset*` in `base`.
- `itc-nx`'s `tools/renut_release_shaders.py --only` flag -> superseded by `base`'s `--keep <json>` flag using `out/itc_runtime_shaders.json`.

### List (c) — General Work Grafted + Handoff Patches in `out/universal_fixes/`
1. `01-uam-rectangle-list-gs-registers.patch` (`rectangle_list_gs.hlsl`)
2. `02-xdk-2.0.3215-d3d-shader-and-cmdbuf.patch` (`shader.cpp`, `command_buffers.cpp`)
3. `03-shader-dump-magic-0e.patch` (`tools/renut_shader_dump.py`)
4. `04-tool-paths-msys2-llvm-and-arm-check.patch` (`tools/deko3d_shader_package.py`, `tools/census_sites.py`, `tools/arm_forms_check.py`)
5. `05-switch-ryujinx-no-loader-fallback.patch` (`guest_memory_switch.{h,cpp}`, `memory_switch.cpp`, `xmemory.h`, `guest_memory.h`)
6. `06-mingw-clang-host-sdk-and-xenosrecomp.patch` (`sdk/*`, `plume/CMakeLists.txt`, `XenosRecomp/pch.h` `CROSS_PLATFORM_UUIDOF`, `tools/build_{host,pc}_mingw.bat`)

### Katamari Layer Removed Cleanly Before Grafting
- All Katamari keys, hooks, `katamari_stage_diag.cpp`, `katamari_wmv_ffmpeg.cpp`, `pgo/`, `pgo-inplace/`, `tools/make_katamari_tomls.py`, `tools/renut_*_katamari*`, `tools/forwarder/katamari_*`, `dist/switch/katamari-nx/`, and Katamari shader hash lists removed.
