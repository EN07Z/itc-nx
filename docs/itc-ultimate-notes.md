# Import Tuner Challenge (`itc-nx-ultimate`) — Rebased Port Notes

## Identity & Modules
- **Title ID:** `555307EE` (Xbox 360 / XDK `2.0.3215`)
- **Modules:** Single executable `assets/default.xex` (`RENUT_GAME_NAME = "Import Tuner Challenge"`). No title update and no DLC.
- **Player's SD Install (compatible with `D:\itc\builds\2026-11-28_0632_final`):**
  - Folder: `sdmc:/switch/itc-nx/`
  - NRO: `itc-nx.nro` (`REX_SWITCH_FALLBACK_EXE="/switch/itc-nx/itc-nx.nro"`)
  - Config: `renut.toml`
  - Shader package: `deko3d_shaders.bin` (`1,082` variants, `15,705 KB`, `0 failed`)

## Key Compatibility Table (`2026-11-28_0632_final` vs `base` Port 393)

| Shipped release TOML key (`renut.toml` / `renut_play.toml` / `renut_ab.toml`) | Value in `2026-11-28_0632_final` | Base port 393 equivalent | What the rebased build does |
|---|---|---|---|
| `gpu_plugin` | `""` | `gpu_plugin` (`sdk/`) | Reads as-is (emulated Xenos GPU disabled) |
| `banjo_renderer` | `"renut"` | `banjo_renderer` (`banjo_renut_select.cpp`) | Reads as-is (selects Renut renderer) |
| `renut_gpu_backend` | `"deko3d"` | `renut_gpu_backend` (`backend/backend.cpp`) | Reads as-is (deko3d backend on Switch) |
| `masseffect_renderer_native` | `false` | `masseffect_renderer_native` | Reads as-is (PM4 renderer off) |
| `banjo_renut_smaa_after_ps` | `"60025B9099AE93EA"` | `banjo_renut_smaa_after_ps` | Reads as-is (SMAA composite PS hash) |
| `log_level` / `log_file_writer` | `"info"` / `"warn"`, `true` | `sdk/src/core/logging.cpp` | Reads as-is |
| `banjo_renut_diag_draw_log_s`, `blur_renut_diag_*` | `0`, `false` (`renut_play.toml`) | `banjo_renut_tuning.cpp` | Reads as-is |
| `banjo_renut_ab_target` / `banjo_renut_ab_s` | `1`, `30` (`renut_ab.toml`) | `banjo_renut_tuning.cpp` | Reads as-is |

## Port Decisions & Rebase Findings
- **Full rebase on port `393`:** Kept the base's `334–393` improvements (`N18`, `renut_delta_layout_guard`, `capture_pool` `63.1–63.9 MB`, `host50` `100.0%` plain pushes, `setter_log` `0` overflows, `submit_worker` `0` full waits) and ported ITC's game layer + XDK `2.0.3215` D3D/shader/cmdbuf layout (`kVertexShaderContainer = 0x250`, `kDeviceOffsetCommandBuffer = 0`, `kDeviceSnapshotSize = 12324`) onto the port-393 tree.
- **MinGW/UCRT64 Clang Host Fix (`5baa228f`):** Added `CROSS_PLATFORM_UUIDOF` via `__CRT_UUID_DECL` in `app/thirdparty/reblue-XenosRecomp/XenosRecomp/pch.h` so `XenosRecomp.exe` links under MSYS2 UCRT64 Clang without Visual Studio / MSVC.
- **Censuses & Near-Exact Forms (`docs/itc-near-exact.md`):**
  - Persisted defaults ON in `app/CMakeLists.txt` & `tools/{post_codegen,localize_native}.py`: `BLUR_FPCR_ONE_MODE=ON` (Switch), `BLUR_NEAR_EXACT=ON` (`REX_NX_DIV_NO_CHECK`, `REX_NX_XER_SO_ZERO`, `REX_NX_NO_TRAPS`, `REX_NX_FCTI_NO_NAN`, `REX_NX_VMINMAX_FAST`, `REX_NX_RN_ONLY`; kept `REX_NX_SNAN_PASS` and `REX_NX_FCMP_NO_UN` OFF via `BLUR_NX_SKIP`), `BLUR_NX_R1_ASSUME=1`, `SSASR_CALL_RELOADS=1`, `BLUR_LOCALIZE_ABI_TRUST=1`, `BANJO_GENERATED_NO_TRAPPING_MATH=ON`, `SSASR_RELAXED_FLOATS=ON`, `SSASR_NON_EXACT=ON` (with `app/config/loose_barriers_keep.txt` preserving `16` poll functions).
  - Kept OFF after census: `BANJO_GEN_BACK_CHAIN_ELIDE` (`6,832` stale 32-bit reads across `64` sites under `SSASR_STALE_CENSUS`) and `REX_SSASR_PURE_FLUSH` (`33,023` denormal singles in float copy pairs).
  - Hot bulk list: `278` verified copies in `app/src/cpu/hot/localized_bulk.txt` (removed `4` functions differing by 1 ULP / QNaN sign on ARM64 under relaxed float contraction: `82597E58`, `820B5FD8`, `820B6F38`, `820B7658`).
- **HUD colour note (PC vs Switch):** Both this rebased Switch build (`emu_verify1` / `emu_final`) and the reference `D:\itc\builds\2026-11-28_0632_final\COPY_TO_SD_switch_itc-nx\itc-nx.nro` (`emu5_warm`) render identical highway/car scenes with cyan HUD speed digits and blue tach needle on `deko3d`, while PC Vulkan renders yellow-green digits and red tach needle. Parity with the reference Switch NRO is 100%; left untouched (pre-existing `deko3d` color-mask/blend difference in ITC's HUD shader).

## Step 8 — Media Review & Web Installer Compatibility
Measured sizes of `<RECOMPS>\itc\game\extracted\DATA`:
- **Total extracted disc:** `221` files, `3,364,116,477 B` (`3,208 MiB`, or `~3,199 MB` excluding `$SystemUpdate/`).
- **`DATA/BUILD/TXR/BUILD.DAT` (`878.91 MiB`) & `BUILD_CRS.DAT` (`1,770.96 MiB`):** Packed internally with Genki UCL NRV2B-8 chunks alongside uncompressed tables/headers (`16 MiB` sample `zlib -1`: `93.8%` and `94.2%`).
- **`DATA/AUDIO/*.xwb` (`102` files, `67.92 MiB`), `.xsb` (`19` files, `0.01 MiB`), `.xgs` (`1` file):** XMA streams (`BGM_SYSTEM.xwb` `5.21 MiB` -> `zlib -1` `99.3%`). Re-encoding `.xwb` to `.xmop` (`RXXMAPK1`) would save ~`25–40 MiB` if added to `installer`.
- **`DATA/TXR/MOVIE/*.wmv` (`12` ASF/WMV3 files, `477.88 MiB`):** Already video-compressed (`OPENING.wmv` -> `zlib -1` `99.1%`). The NRO builds `RENUT_NXVIDEO=ON` (`switch-ffmpeg` NVDEC), so rewriting the 12 ASF movies to H.265 in `installer` (per `docs/media-compression.md`, ~`34–39%` of original) would shrink movies to ~`165–186 MiB` (saving ~`290–310 MiB`), dropping packaged SD size from the current `installer` (`<RECOMPS>\itc\installer`, read-only, untouched: ZXC on `.wmv` + LZ4 on `.*` = `3,199 MB -> 2,706 MB`) down to ~`2.35–2.39 GB`.
- **Switch Release Shader Layout (`tools/renut_release_shaders.py --keep out/itc_runtime_shaders.json`):** Verified clean split between `13` runtime-only shaders embedded raw inside the release NRO (`app/out/renut_switch_release/`) and all `528` shaders packaged externally into `deko3d_glsl.bin` (`~1.56 MB`), matching `installer` expectations.

## Step 9 — PGO & LTO Readiness
- `app/CMakeLists.txt` (`BANJO_PGO=generate|use`, `BANJO_PGO_DIR`, `BANJO_PGO_DIR_IN_PLACE`, `BANJO_SWITCH_LTO`, `BANJO_SWITCH_SDK_OPT`, `BANJO_SWITCH_SDK_OBJECT_OPT`) and `tools/{pgo_merge.py,pgo_summary.py,build_switch_release.bat}` are wired from `base` port `393` (`0` stale Katamari `pgo/` counts shipped).
- Per policy (no real Switch hardware execution without user permission), PGO training was not run; verified `BANJO_SWITCH_LTO=ON` + `BANJO_RENUT_RELEASE_SHADERS=ON` links cleanly in `app/out/switch-release`.


## Switch GPU Optimisations & Release Cache (`2026-11-28`, night)

- **Root cause of Car Select (0 FPS) and Interior Cam (1-2 FPS) on hardware:** `XenosRecomp` outlined-loop structuring (`SpliceOutlinedBranches` in `app/thirdparty/reblue-XenosRecomp/XenosRecomp/shader_recompiler.cpp`, commit `3f5ea8e1`) previously left `198` pixel shaders with `switch(pc)` state machines (`10,990-14,008` instructions, `255` GPRs, `31,744-36,864` bytes of local scratch per pixel on Tegra X1). Eliminating those lowered Car Select (`ps_A5CE5D71CB4B428B`), Interior/Car (`ps_ED5CCB1870261A04`, `ps_1AE5416F24AC64BE`), and `ps_AD8BE49CB90BB3E6` to `606-630` instructions, `35-36` GPRs, and `0` scratch under `UAM_BANJO_FLAGS=77247`.
- **Switch GPU & deko3d switches enabled in `app/itc_switch_defaults.toml`, `dist/switch/itc-nx/{renut,renut_play,renut_ab}.toml`:**
  - `banjo_deko3d_uam_pressure = true` (`UAM_BANJO_FLAGS=77247`, `deko3d_shaders_f77247.bin`): exact rematerialisation and high-register recompile (`D5E2476E`: `55 -> 46` GPRs, `CF962264`: `56 -> 46`, `A49D6349`: `54 -> 47`, `CA20F097` VS: `16 -> 8`, `0` scratch).
  - `asura_renut_clear_binds_cleared_only = true`: whole-target clears bind only cleared attachments (removes spurious MRT1 clear bindings and unnecessary depth handover/decompresses on colour clears).
  - `deadpool_drop_unused_depth = true`: draws with depth test and stencil disabled bind colour targets only (`3` unused depth attachments dropped per frame cleanly, `0` lost handovers).
  - Left off (`false`): `dmc_renut_handover_fullscreen_take` (tested in Handheld `emu_diag_hh_opt_hh`: turns Handheld 7-step bloom ping-pong passes solid white background). Dynamic resolution (`banjo_renut_dynamic_resolution_handheld`) stays off so resolution never drops below `1280x720`.
- **Tested and rejected shader passes:** custom GLSL constant-select folding (already folded by `uam` with `+2` or identical instructions on active PS) and `pass_lightbranch` (`911=1`, adds `+4..+21` instructions around already-branched HLSL light loops with `0` GPR win).
- **DKSH & Release shader packaging:** Built `out/deko3d_shaders/deko3d_shaders_f77247.bin` (`2,642` variants, `13,746 KB`, `0` failed) from `out/pipeline_list_merged.bin` (`1,128` records) + `15` runtime logs (`0` UAM misses / `0` blocking compiles in both `emu_verify_hh` and `emu_verify_dock`). Updated `tools/package_switch.ps1` to package `deko3d_glsl.bin` (`528` shaders, `855 KB` compressed) for `BANJO_RENUT_RELEASE_SHADERS=ON` alongside `deko3d_shaders_f77247.bin`.
