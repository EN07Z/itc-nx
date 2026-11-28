# Import Tuner Challenge (`itc-nx`) — Rebased Port Notes

## Identity & Modules
- **Title ID:** `555307EE` (Xbox 360 / XDK `2.0.3215`)
- **Modules:** Single executable `assets/default.xex` (`RENUT_GAME_NAME = "Import Tuner Challenge"`). No title update and no DLC.
- **Player's SD Install (compatible with `2026-11-28_0632_final`):**
  - Folder: `sdmc:/switch/itc-nx/`
  - NRO: `itc-nx.nro` (`REX_SWITCH_FALLBACK_EXE="/switch/itc-nx/itc-nx.nro"`)
  - Config: `renut.toml`
  - Shader package: `deko3d_shaders.bin`

## Key Compatibility Table (Shipped `2026-11-28_0632_final` vs `base` Port 393)

| Shipped release TOML key (`renut.toml` / `renut_play.toml` / `renut_ab.toml`) | Value in `2026-11-28_0632_final` | Base port 393 equivalent | What the rebased build does with the old line |
|---|---|---|---|
| `gpu_plugin` | `""` | `gpu_plugin` (`sdk/`) | Reads as-is (emulated Xenos GPU disabled) |
| `banjo_renderer` | `"renut"` | `banjo_renderer` (`banjo_renut_select.cpp`) | Reads as-is (selects Renut renderer) |
| `renut_gpu_backend` | `"deko3d"` | `renut_gpu_backend` (`backend/backend.cpp`) | Reads as-is (selects deko3d backend on Switch) |
| `masseffect_renderer_native` | `false` | `masseffect_renderer_native` (`me/me_native_system.cpp`) | Reads as-is (PM4 renderer off) |
| `banjo_renut_smaa_after_ps` | `"60025B9099AE93EA"` | `banjo_renut_smaa_after_ps` (`banjo_renut_tuning.cpp`) | Reads as-is (SMAA composite PS hash) |
| `log_level` | `"info"` / `"warn"` | `log_level` (`sdk/src/core/logging.cpp`) | Reads as-is |
| `log_file_writer` | `true` | `log_file_writer` (`sdk/src/core/logging.cpp`) | Reads as-is (async log writer thread) |
| `banjo_renut_diag_draw_log_s` | `0` (`renut_play.toml`) | `banjo_renut_diag_draw_log_s` | Reads as-is |
| `blur_renut_diag_stage_census` | `false` (`renut_play.toml`) | `blur_renut_diag_stage_census` | Reads as-is |
| `blur_renut_diag_batch_census` | `false` (`renut_play.toml`) | `blur_renut_diag_batch_census` | Reads as-is |
| `banjo_renut_ab_target` | `1` (`renut_ab.toml`) | `banjo_renut_ab_target` (still supported alongside `banjo_renut_ab_targets`) | Reads as-is |
| `banjo_renut_ab_s` | `30` (`renut_ab.toml`) | `banjo_renut_ab_s` | Reads as-is |

## Port Decisions & Fixes During Rebase
*(Updated as each rebase step completes.)*
