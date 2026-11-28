# Import Tuner Challenge (`itc-nx`) — Ultimate Base Rebase Plan

**Created:** 2026-11-28
**Worktree:** `D:\itc\itc-nx-ultimate` (branch `ultimate`)
**Original repo & shipped release:** `D:\itc\itc-nx` (`8fac3d1f`), `D:\itc\builds\2026-11-28_0632_final\COPY_TO_SD_switch_itc-nx\itc-nx.nro`
**Base:** `<RECOMPS>\base` (unpacked copy of `renut_nx_ultimate_base` at **port 393**)
**Title / XDK:** Import Tuner Challenge (`555307EE`), single executable (`default.xex`), Direct3D / XDK `2.0.3215` (no Title Update, no DLC)

## 1. Lineage
- `itc-nx` started from a snapshot of `renut_nx_ultimate_base` at **port 333** (`78f47764`, `docs/changelog.md` ends at port 333) and added 7 commits through `8fac3d1f`.
- `renut_nx_ultimate_base` does **not** carry anything from `itc-nx` yet (neither `README.md` credits nor `docs/ultimate-fixes.md` mention Import Tuner Challenge / `itc-nx`).
- Between port 333 and **port 393**, `base` added 60 ports (`dmc_devil-nx` 334-357, `pokersmash-nx` 358-369, `state_block_scan` 370, `xdk_sigmatch` 371, `ssasr-nx` 372-385, `asura-nx` generic clamp default / `renut_delta_layout_guard` / not-exact census prompts 386-393).
- Method: full rebase starting commit 1 (`0ede9f9e`) as the complete port-393 base tree (`git ls-files` verified byte-for-byte identical in tracked paths to `base`, including FFmpeg's generated config headers).

## 2. Inventory

### List (a) — ITC Game Layer (to graft onto `base` port 393)
1. **Identity, CMake & Player TOMLs** (`why`: keeps `555307EE` metadata, `RENUT_GAME_NAME="Import Tuner Challenge"`, `/switch/itc-nx/itc-nx.nro` fallback, `itc_icon.jpg`, `itc_keys.cpp` / `itc_builtin_config.h.in`, `itc_switch*.toml` with `banjo_renut_smaa_after_ps = "60025B9099AE93EA"`, `dist/switch/itc-nx/renut*.toml`, `dist/switch/README.txt`, `tools/package_switch.ps1`, `tools/run_*.ps1`, `tools/rdc_run.ps1`, `tools/make_itc_tomls.py`, `tools/make_emu_toml.py`). Player config stays `renut.toml` matching `D:\itc\builds\2026-11-28_0632_final`.
2. **Codegen Manifest & Config** (`why`: `default.xex` boundaries, 26 indirect callback / helper overrides, `renut_funcs.toml` / `renut_hooks.toml` / `overrides.toml` — grafted directly, then re-generated cleanly with `base` 393 `rexglue` + `post_codegen.py` + `built_ptr_scan.py`).
3. **XDK `2.0.3215` D3D Device Layout & Hooks** (`why`: `CDevice` offsets differ from Katamari's 2.0.5632; float constants at `0x400`/`0x700`, tail at `0x2700`, `kDeviceSnapshotSize` = `12324` (`0x3024`), `kDeviceOffsetCommandBuffer = 0`, 85 LTCG-aware D3D hooks, `kVertexShaderContainer = 0x250`). Grafted onto **base port 393's** `d3d/` + `command_buffers.cpp` + `render/draw.{h,cpp}` + `backend/queued.cpp` so none of ports 334-393 (N18, delta layout guard, capture pool, latched switch, stencil KEEP read-only, masked targets) are lost.
4. **Game Shader Lists & `itc_shader_files.py`** (`why`: Katamari shader hash lists cleared; UCL NRV2B-8 container extractor `tools/itc_shader_files.py`, `tools/scan_shader_containers.py`, `tools/itc_files.py`, `app/tools/dump_shaders.py`).
5. **Hot Machine Copies (`localized_bulk.txt`)** (`why`: 286 guard-verified copies from `itc-nx`; will be regenerated cleanly on the port-393 codegen tree and expanded/re-verified in Step 7).

### List (b) — Work Already Superseded / Present in `base` Port 393 (left behind)
- `katamari_dlc_unlock_packs` leaks in non-Katamari games -> superseded by port 342 `dmc_dlc_katamari_packs_title_gate` (gated on `0x4E4D07DC` in `dlc_install.cpp`).
- Missing cvars crashing/cluttering `game_menu.cpp` -> superseded by port 189 / `base` `rex::cvar::GetFlagInfo(key)` guard & `#if defined(KATAMARI_BUILTIN_CONFIG)` MSAA default gate.
- `app/src/banjo_switch_default.h` / `d3d_native_state.cpp` offset indirection -> partly covered by port 341 `d3d::kDeviceOffset*` in `base` (kept `base`'s structure with ITC offsets).
- `tools/renut_release_shaders.py` `--only` flag: evaluate against port 334-393's `--keep`; keep `base`'s `--keep` and port `--only` only if needed for Switch raw packaging (wait: check if `--only` is needed by ITC's shader pipeline).

### List (c) — General Work in `itc-nx` Absent in `base` Port 393 (graft + handoff candidate)
1. **MSYS2 UCRT64 Clang / MinGW-w64 Host Build Support** (`why`: this build machine has no Visual Studio / MSVC Build Tools; `sdk/`, `app/CMakeLists.txt`, `app/thirdparty/plume/CMakeLists.txt`, `app/thirdparty/dx12_headers/`, `backend.cpp`, `nfsmw_perfil_pc.cpp`, `tools/build_pc_mingw.bat`, `sdk/thirdparty/FFmpeg/config_windows_x86_64.h`, `tools/deko3d_shader_package.py` MSYS2 zstd, `tools/census_sites.py` LLVM path). Without this, neither `rexglue.exe` nor the PC build compiles on this host.
2. **XDK `2.0.3215` D3D Shader & Command Buffer Generalizations** (`why`: `shader.cpp` `kVertexShaderContainer == 0x250u` single-slot vertex fetch table layout; `command_buffers.cpp` `!d3d::kDeviceOffsetCommandBuffer` guard + `kLastChunkBytes == 36`).
3. **`tools/renut_shader_dump.py` XDK 2.0.3215 Shader Header Magic** (`why`: `rb"\x10\x2a[\x0e\x10\x11]"` — XDK `2.0.3215` uses minor byte `0x0e`).
4. **`rectangle_list_gs.hlsl` `uam` / SPIRV-Cross Compatibility** (`why`: `ScreenPosition(float4 pos)` avoids passing `Vertex` struct across helper boundary which `uam` rejects).
5. **Unpatched Ryujinx `1.3.3` No-Loader Code-Memory Fallback** (`why`: `<RECOMPS>\publish\Ryujinx.exe` returns `0xE401` on `svcMapProcessCodeMemory(CUR_PROCESS_HANDLE)`; `guest_memory_switch.{h,cpp}`, `memory_switch.cpp`, `xmemory.h`, `app/src/renut_engine/gpu/guest/guest_memory.h` fall back to `svcCreateCodeMemory` + per-view owner LUT on emulator while staying inert on hardware).

### Katamari Layer Removed Before Grafting
- `app/katamari_switch.toml`, `app/katamari_switch_defaults.toml`, `app/src/katamari_keys.cpp`, `app/src/katamari_builtin_config.h.in`
- `app/src/cpu/katamari_stage_diag.cpp`, `app/src/cpu/katamari_wmv_ffmpeg.cpp` (plus calls in `renut_app.h` & `CMakeLists.txt`)
- Katamari entries in `app/src/cpu/hot/{hand.txt,localized.txt,localized_bulk.txt}`, `app/src/cpu/hot/banjo_hand_natives.h` Katamari-only helpers (keeping shared/stub structure intact cleanly), `app/indirect_promotions.txt`, `app/overrides.toml`, `app/config/{renut_funcs.toml,renut_hooks.toml}`
- `pgo/`, `pgo-inplace/`, `tools/make_katamari_tomls.py`, `tools/renut_device_offsets_katamari.py`, `tools/renut_hook_map_katamari.txt`, `tools/renut_hook_remap_katamari.py`, `tools/katamari_files.py`, `tools/katamari_shader_files.py`, `tools/switch/icon/katamari_icon.jpg`, `tools/forwarder/katamari_*`, `dist/switch/katamari-nx/`
- Katamari shader hashes in `tools/{gpr32,lightbranch,nullps,skinonce,twinsel}_shaders.txt`
