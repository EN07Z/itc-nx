# Import Tuner Challenge — Step 6 Censuses, Non-Exact Switches & Codegen Fixes

This note records every Step 6 census result and non-exact compile/codegen decision on the `ultimate` rebase (Port 504 base).

## Summary of Decisions

### Cleared and Enabled by Default on Switch (`app/CMakeLists.txt`, `REXGLUE_PLATFORM_SWITCH`)
PC (`!REXGLUE_PLATFORM_SWITCH`) keeps these OFF so PC stays bit-exact as the census and guard oracle.

| Option / Setting | Scope | Evidence / Census |
| --- | --- | --- |
| `BLUR_FPCR_ONE_MODE=ON` | Switch only (`OFF` on PC) | PC `pc_census_ta2`: `0` any-mode cold paths, `5 / 427,966` FPU-mode regions with denormal/underflow; Switch `emu_s6_final_ta` passes `155s` TA cleanly with `0` errors. Note: on PC/x86-64 `BLUR_FPCR_ONE_MODE=ON` stalls startup, so PC keeps `OFF`. |
| `BLUR_NEAR_EXACT=ON` with `BLUR_NX_ONLY` (`7` switches) | Switch only (`OFF` on PC) | `REX_NX_SNAN_PASS`, `REX_NX_FCTI_NO_NAN` (`0` hits), `REX_NX_RN_ONLY` (`0` non-nearest of `64,952` TA / `114,186` Quest FPSCR writes), `REX_NX_XER_SO_ZERO` (`0` hits), `REX_NX_DIV_NO_CHECK` (`0` hits), `REX_NX_NO_TRAPS` (`0` traps), `REX_NX_VMINMAX_FAST` (`0 / 441,636` TA and `0 / 907,236` Quest differing lanes). |
| `BANJO_GENERATED_NO_TRAPPING_MATH=ON` | Switch only (`requires BLUR_FPCR_ONE_MODE`) | Verified cleanly on Switch in `emu_s6_final_ta` (`155s` TA, `0` errors, clean cockpit renders). |
| `SSASR_NON_EXACT=ON` (`REX_SSASR_NAN_SIGN_FREE`, `REX_SSASR_FWD_LOOSE`, `REX_SSASR_LOOSE_BARRIERS`) | Switch only (`OFF` on PC) | With `app/config/loose_barriers_keep.txt` (`16` functions kept), `tools/find_self_loops.py` matches baseline (`23` total / `6` in recompiled functions, `0` new self-branches); `emu_s6_final_ta` passed cleanly (`0` stalls/errors). |
| `app/indirect_promotions.txt` (`113` sites) | Shared codegen | Verified in `pc_s6_verify_poison` (`41,913,980` promoted calls, `0` differences) and Switch `emu_s6_final_ta`. |
| `BLUR_NX_R1_ASSUME=1` (`app/CMakeLists.txt`) | Shared codegen | Verified in `pc_s6_verify_poison` (`450,333,247` r1 mirror checks, `0` differences). |
| `SSASR_CALL_RELOADS=1` (`app/CMakeLists.txt`) | Shared codegen | Verified in `pc_s6_verify_poison` (`420,583` call reload forwards, `0` differences). |
| `kernel_handle_lookup_striped = true` | `app/itc_switch_defaults.toml` | Verified in `pc_s6_r1_reload_quest` & Switch `emu_s6_final_ta`. |

### Rejected / Kept OFF (Not Cleared by ITC Censuses)
- `#41 REX_NX_FCMP_NO_UN`: `8` float compares with a NaN in `pc_census_quest` -> excluded from `BLUR_NX_ONLY`.
- `REX_SSASR_PURE_FLUSH`: `33,023` (TA) / `52,369` (Quest) denormal single values moved through float copy pairs.
- `BANJO_GEN_BC_ELIDE` / `BANJO_GEN_NV_ELIDE` (`stale frame words`): `40+` stale `0xdeadbeef` guest reads hit in `6e` census -> left OFF.
- `SSASR_RELAXED_FLOATS`: `1,953` (`TA`) / `17,282` (`Quest`) ops differed up to 1 ULP -> left OFF.

## Verification & Bug Fix Notes
- **Dead-def + Tail-call (`port 469`) interaction root cause fixed:** Re-running `tools/post_codegen.py` left `REX_MUSTTAIL return ...` statements from `tools/tail_calls.py` in place, which `tools/leaf_dead_stores.py` misparsed (`node.tail=False`, `falls=True`), causing `dead_ctx_defs.py` to mark `r3 = 0` at exit of `sub_82562E08` as `REX_DEAD_DEF` and deadlock Switch startup at `UBI_LOGO.wmv`. Fixed by adding `--restore` to `tools/tail_calls.py`, calling it at the start of `tools/post_codegen.py`, and handling `REX_MUSTTAIL return` in `tools/leaf_dead_stores.py`.
- **Switch `155s` Time Attack (`emu_s6_final_ta` vs baseline `emu_504_ta`):** Game FPS rose from `24.54–25.84 fps` (`1% low 14.90 fps`, longest `67.63 ms`) to `27.85–28.25 fps` (`1% low 19.90 fps`, longest `50.40 ms`), `0` errors, clean C1 inside cockpit renders.
- **PC Quest -> Garage with Poison ON (`pc_s6_verify_poison`, `LEAF_DEAD_POISON=ON`, `DEAD_DEFS_POISON=ON`, `--banjo_cpu_verify=true`):** `30.00 fps`, `300,427,824` flush-mode checks (`0` switched), `62,380,997` RO loads, `41,913,980` promoted calls, `772,400` PCR critsec checks, `450,333,247` r1 mirror checks, `420,583` call reload forwards, `2,156,730` stack forwards, all `0` differences and `0` errors/poison hits.
