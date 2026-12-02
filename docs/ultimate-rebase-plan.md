# Import Tuner Challenge (`itc-nx`) — Ultimate Base Rebase Plan (Port 504)

**Worktree:** `D:\itc\shutokou-nx` (branch `ultimate`)
**Original repo & shipped releases:** `D:\itc\itc-nx` (`8fac3d1f`, `master`), `shipped-0.5.0` (`fd37fee6`), `D:\itc\builds\release_itc-nx_0.5.0`
**Base:** `C:\Users\Aykhan\Documents\recomps\base` (unpacked snapshot of `renut_nx_ultimate_base` at **Port 504**, 2026-12-02)
**Title / XDK:** Import Tuner Challenge (`555307EE`), single executable (`default.xex`), Direct3D / XDK `2.0.3215` (no Title Update, no DLC)

## 1. Lineage
- `itc-nx` initially branched from `renut_nx_ultimate_base` at Port 333 (`master` `8fac3d1f`), then rebased onto Port 393 (`shipped-0.5.0` `fd37fee6` / release `0.5.0`). Both shipped refs are preserved untouched.
- `C:\Users\Aykhan\Documents\recomps\base` advances the ultimate base from Port 393 to **Port 504** (including upstreamed ITC fixes at Ports 409–412, 455, 459, 469, 486; XDK/shader/deko3d/threading/MM/codegen improvements across Ports 394–504).
- Commit 1 (`c46d2de7`) seeded the exact Port 504 tree (`24,395` files, verified 1:1 `git ls-files`).

## 2. Rebase Inventory (Committed One Piece at a Time)

### Katamari Layer Removed Cleanly (`f1b98091`)
- `app/katamari_switch*.toml`, `app/src/katamari_*`, `app/src/cpu/katamari_*`, `app/config/renut_funcs.toml`, `app/overrides.toml`, `app/renut_*`, `app/indirect_promotions.txt`, `app/src/cpu/hot/{hand,localized,localized_bulk}.txt`, `pgo/`, `pgo-inplace/`, `dist/switch/katamari-nx/`, `tools/{katamari_*,make_katamari_tomls.py,renut_*_katamari*,forwarder/katamari_*,switch/icon/katamari_icon.jpg,twinsel_shaders.txt}`.

### List (c) — General Infrastructure Base 504 Lacks (Grafted + Handoff in `out/handoff_base_504/`)
1. **MSYS2 UCRT64 Clang / MinGW-w64 Host & PC Vulkan Build (`bf8801d9`, `002daa91`):** No MSVC Build Tools on this machine; adds `tools/build_{host,pc}_mingw.bat`, `XenosRecomp/pch.h` `CROSS_PLATFORM_UUIDOF`, `plume/CMakeLists.txt`, `sdk/` MinGW guards + static link, `backend.cpp` `__MINGW32__`, `nfsmw_perfil_pc.cpp` SEH guard, `app/CMakeLists.txt` Clang `-gline-tables-only`, `app/thirdparty/dx12_headers/`, MSYS2 UCRT64 `PATH` in `codegen.ps1` / `run_pc.ps1`, and tool path updates in `arm_forms_check.py`, `census_sites.py`, `deko3d_build_tools.sh`, `deko3d_shader_package.py`.
2. **Ryujinx 1.3.3 No-Loader Memory Fallback (`8b5882ac`):** `sdk/src/core/{guest_memory_switch.h,guest_memory_switch.cpp,memory_switch.cpp}`, `sdk/include/rex/system/xmemory.h`, `app/src/renut_engine/gpu/guest/guest_memory.h` (`[gm] emulator no-loader fallback active`, inert on hardware).
3. **`MeshObject` descriptor-keyed 2-way 16K sets + `FastDrawLocked` `targets_changed` (`421323e2`):** Ported onto Port 504 `app/src/renut_engine/gpu/render/draw.cpp`.
4. **Tail-call restore + `REX_MUSTTAIL` leaf-dead-store fix (`f3ef50a4`):** Adds `tools/tail_calls.py --restore` invoked in `tools/post_codegen.py` and teaches `tools/leaf_dead_stores.py` to parse `REX_MUSTTAIL return ...`, preventing corrupted `live_out` / spurious `REX_DEAD_DEF` in re-runs of `post_codegen.py`.
5. **PoisonDead ABI-volatile guard mask (`6744b94a`):** Masks `skip.gpr & 0x00001FF9u` and `skip.fpr & 0x00003FFFu` in `app/src/cpu/banjo_hot_guest.cpp` so cold-path non-volatiles (`r1`, `r14..r31`) are never clobbered under `banjo_hot_poison_dead`.

### List (a) — ITC Game Layer & Censuses
1. **Identity, CMake, Keys & Player TOMLs (`14c9f1f4`):** `555307EE`, `Import Tuner Challenge`, `/switch/itc-nx/itc-nx.nro`, `itc_icon.jpg`, `itc_keys.cpp` (preserving Port 496 `frame_cap = "Game"` / `renutSetPresentationInterval`), `itc_builtin_config.h.in`, `renut_app.h` (merged with Ports 395 & 430), `itc_switch*.toml`, `dist/switch/itc-nx/*`, `dist/switch/README.txt`, `tools/{make_itc_tomls.py,make_emu_toml.py,make_test_toml.py,package_switch.ps1,run_*.ps1,rdc_run.ps1,itc_shader_files.py}`, `app/tools/dump_shaders.py`, `README.md`, `THIRD_PARTY_NOTICES.md`.
2. **Codegen Manifest & Game Config (`c0e24e91`):** `app/renut_manifest.toml`, `app/renut_config.toml`, `app/config/renut_funcs.toml`, `app/config/renut_hooks.toml`, `app/overrides.toml`, `app/config/{hot_functions.txt,hot_edges.txt,loose_barriers_keep.txt}`, `app/indirect_promotions.txt`, `app/src/cpu/hot/{banjo_hand_natives.h,hand.txt,localized.txt,localized_bulk.txt}`, `tools/{post_codegen.py,localize_native.py}`, `tools/*_shaders.txt`.
3. **XDK `2.0.3215` D3D Device Layout & 85 Hooks (`905f513c`):** Ported cleanly onto Port 504 `d3d/*`, `backend/queued.cpp`, `guest/command_buffers.cpp`, `render/draw.{h,cpp}` (`kVertexShaderContainer = 0x250`, `kDeviceOffsetCommandBuffer = 0`, `kDeviceSnapshotSize = 12324`).
4. **Quest Mode Return-to-Garage Black-Screen Fix (`74b68407`):** `app/src/renut_engine/garage_return_fix.cpp` fixes the overclock/fast-PC timing race in `sub_82197B00`.
5. **Step 6 Near-Exact Codegen & Switch Defaults (`2014c53d`, `docs/itc-near-exact.md`):** Switch-only `BLUR_FPCR_ONE_MODE`, 7 `BLUR_NX_ONLY` flags, `BANJO_GENERATED_NO_TRAPPING_MATH`, `SSASR_NON_EXACT`, `113` indirect promotions, `BLUR_NX_R1_ASSUME=1`, `SSASR_CALL_RELOADS=1`, `kernel_handle_lookup_striped = true`. (`#41 REX_NX_FCMP_NO_UN`, `REX_SSASR_PURE_FLUSH`, `BC/NV elision`, and `SSASR_RELAXED_FLOATS` rejected by censuses.)
6. **Step 7 Hot Machine Copies & Guard Verification (`6744b94a`):** `61` bulk machine copies + native `n_8258CAA0`, verified PC (`52.05M` calls, `0` diffs) & Switch guard (`4.16M` TA + `4.50M` Quest calls + `100M` VMX fuzz + `poison_dead`).
7. **Step 8 Media Compression Assessment (`be55da7d`, `docs/itc-media-compression.md`):** ZXC 7 `.lz4b` saves `531.33 MiB` on `BUILD.DAT` + `BUILD_CRS.DAT`, verified `30.00 fps` on PC.
8. **Step 9 PGO+LTO Profile & Build:** Merged `518` `.gcda` files in `pgo-inplace/`, built `app/out/switch-pgo-use/renut.nro` (`29.75 fps`, `0 uam`).

### List (b) — Work Left Behind (Already in Base Port 504 or Superseded)
- Port **409**: `XenosRecomp/shader_recompiler.cpp` (`SpliceOutlinedBranches` — already identical in 504).
- Port **410 & 486**: `rectangle_list_gs.hlsl` `ScreenPosition(float4)` and `tools/renut_shader_dump.py` `0x102A0Exx` magic (already in 504).
- Port **411, 455, 459**: `banjo_renut_tuning.{h,cpp}`, `ultimate.{h,cpp}`, `surfaces.{h,cpp}`, `banjo_renut_gpu.cmake` `SSASR_NO_THREADSAFE_STATICS_MORE` `set_property`, `banjo_hand_natives.h` `SSASR_NO_AB`, `draw.cpp` inline helpers & `SetUserClipPlane` (all in 504).
- Port **412 & 469**: `tools/post_codegen.py` `game_xex()` and `tools/tail_calls.py` (in 504).
- Port **342 / 189 / 341**: `dlc_install.cpp`, `game_menu.cpp`, `banjo_switch_default.h` indirection removal, `katamari_stage_diag.cpp`, `katamari_wmv_ffmpeg.cpp`.
