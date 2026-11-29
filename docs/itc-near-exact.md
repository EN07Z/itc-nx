# Import Tuner Challenge (`itc-nx-ultimate`) — Step 6 Censuses, Near-Exact Verdict & Step 7 Machine Copies

Every census below was measured on **Import Tuner Challenge** (`555307EE`, XDK `2.0.3215`, `default.xex`) across the Title -> Mode Select -> Car Shop -> Time Attack C1 Inside highway driving run (`185 s`, `294–301` driving frames).

---

## 1. Census Summary Table

| Item / Step | Switch / Option | Measurement in ITC | Verdict |
|---|---|---|---|
| **6a CG-13** | `BLUR_FPCR_ONE_MODE` (`ON` Switch / `OFF` PC) | `849,165` switches/s (`803k–871k/s` driving), `425,808` FPU regions/s; **0 denormal regions & 0 any-mode cold paths during driving** (`14,855` startup/load switches: `84.0%` `FormsSelfCheck`, 6 VMX-transition sites) | **Keep `ON` (Switch)** |
| **6a Indirect** | `app/indirect_promotions.txt` | `148,303,334` indirect calls (`1,093,066/s`), `1,887` sites, `40.2%` mono-target -> `82` sites promoted (`12` multi-target, `34.1%` of calls); `49,709,397` runtime checks in `verify_final`: **`0` diffs** | **Active (`ON`)** |
| **Audio Stereo** | `audio_speaker_config` | Default `0x00010001`: `FL 1876 FR 1876 C 1876 LFE 0 RL 1876 RR 1876`. `= 1`: menus suppress `C/RL/RR`, driving reverts to `FL 1877 FR 1877 C 1877 LFE 0 RL 1877 RR 1877` (2-ch already downmixed at `audout`) | **Keep default `0x00010001`** |
| **6b #1** | `REX_NX_SNAN_PASS` | `83` signalling NaNs at float copy stores (startup/init) | **Kept `OFF`** (`BLUR_NX_SKIP`) |
| **6b #2** | `REX_NX_FCTI_NO_NAN` | `0` NaNs into float-to-integer conversions (`emu_guard2` AArch64 `FormsSelfCheck`: `44,582 / 44,582`) | **Cleared (`ON`)** (`BLUR_NX_ONLY`) |
| **6b #3** | `REX_NX_RN_ONLY` | `148,784` FPSCR writes (`148,784` to nearest, **`0` mode changes, `0` non-nearest**) | **Cleared (`ON`)** (`BLUR_NX_ONLY` + `app/CMakeLists.txt`) |
| **6b #5** | `REX_NX_XER_SO_ZERO` | `0` integer compares copying `XER[SO] = 1` | **Cleared (`ON`)** |
| **6b #17** | `REX_NX_DIV_NO_CHECK` | `0` signed div by zero, `0` `INT_MIN / -1`, `0` unsigned div by zero | **Cleared (`ON`)** |
| **6b #19** | `REX_NX_NO_TRAPS` | `630` trap sites guarded with `REX_NX_TRAPS_ON`, **`0` traps fired** | **Cleared (`ON`)** |
| **6b #41** | `REX_NX_FCMP_NO_UN` | `4` float compares with a NaN (`7` in `itc-nx`) during driving | **Kept `OFF`** (`BLUR_NX_SKIP`) |
| **6b #42** | `REX_NX_VMINMAX_FAST` | `0 of 441,636` vector max/min lanes differed | **Cleared (`ON`)** (`BLUR_NX_ONLY`) |
| **6c `r1`** | `BLUR_NX_R1_ASSUME=1` | `16,043` / `16,418` functions preserve `r1` (`+8,971` over strict `7,072`); `566,812,122` runtime `REX_R1_CHECK` calls: **`0` diffs** | **Cleared (`ON` default)** |
| **6c call reloads** | `SSASR_CALL_RELOADS=1` | `449` forwarded reloads across `85` files; `402,151` runtime `REX_CALL_FWD_*` checks (`verify_final`): **`0` diffs** | **Cleared (`ON` default)** |
| **6d ABI trust** | `BLUR_LOCALIZE_ABI_TRUST=1` | `18,933` non-volatile reloads omitted across `1,864` calls in localized copies; PC & Switch guard runs: **`0` diffs** | **Cleared (`ON` default)** |
| **6e frame elision** | `BANJO_GEN_BACK_CHAIN_ELIDE` | `0` `REX_DEAD_SAVE`, `0` `REX_DEAD_LR_SAVE`, `11,245` `REX_CHAIN_STORE`. `SSASR_STALE_CENSUS`: `257,551,258` poisoned stores, **`6,832` stale 32-bit reads across `64` sites** (e.g. `sub_820F5740 x2905`, `sub_82101760 x2700`) | **REJECTED (Keep `OFF`)** |
| **6e dead defs/leaf** | `BANJO_GEN_DEAD_DEFS` / `LEAF_DEAD` | `DEAD_DEFS_POISON=ON` & `LEAF_DEAD_POISON=ON` -> **`0` poison hits** | **Stay `ON`** |
| **6f fp-env** | `BANJO_GENERATED_NO_TRAPPING_MATH` | `tools/fp_env_files.py` keeps `-ftrapping-math` on `19` FPSCR writers; rest `-fno-trapping-math` (with `BLUR_FPCR_ONE_MODE=ON`); PC/Switch verified **`0` diffs** | **Cleared (`ON` default)** |
| **6g loose barriers** | `SSASR_NON_EXACT=ON` | `8,052` loop barriers rewritten to `REX_LOOP_BARRIER_W` (`172` files); initial Switch ELF gained `16` new `b .` self-loops (`22` vs `6` baseline). Added all `16` polls (`8249B308..825C2D90`) to `app/config/loose_barriers_keep.txt` -> back to **`6` baseline self-branches (`0` new)** | **Cleared (`ON` default, with keep list)** |
| **6h ARM forms** | `tools/arm_forms_check.py` | Verified on `app/out/switch`: **`all claims hold`** | **Verified** |
| **6i relaxed floats** | `SSASR_RELAXED_FLOATS=ON` | `704,301` of `40,763,597` single ops had non-single inputs -> `13,551` `<= 1 ulp`, **`0` >1 ulp, `0` NaN/inf mismatches**; `SSASR_GUARD_RELAXED_FLAGS=ON` (`0` errors); `sasrt_test_vmx_fuzz=100` (`45.068%` `vrsqrtefp <=61 ulp`, `86.898%` `vrefp <=41 ulp`, `2.420%` `vmaddfp`, `2.804%` `vnmsubfp`, `50.914%` `vlogefp <=8 ulp`) | **Cleared (`ON` default)** |
| **6j pure flush** | `REX_SSASR_PURE_FLUSH` | **`33,023` denormal singles** flowed through float copy pairs (`FormsSelfCheck::FloatCopies` + init) | **REJECTED (Keep `OFF`)** |

---

## 2. Step 7 Machine Copies & Guard Results

- Initial Step 7 batch (`emu_prof1`, `180 s`): `282` bulk localized copies -> `emu_guard1` flagged `sub_820B6F38`, `sub_820B7658`, `sub_82597E58`, `sub_820B5FD8` -> trimmed to `278`.
- **Round 2 Final Hot State (`67ed0e10`):**
  - `app/src/cpu/hot/localized_bulk.txt`: **`369`** bulk localized copies (dropped `82109560` and `82597E58`).
  - `app/src/cpu/hot/hand.txt`: **`5`** hand-native entries (`825A7410`, `825A71D0`, `825A7830`, `825A7EF8`, and `8258CAA0` -> `banjo::hand::n_8258CAA0::Native`, `itc_hand_ring_alloc = true`).

---

## 3. Final Clean-Build Verification (After All Persisted Changes at `67ed0e10`)

- **Static checks (`app/out/switch-pgo-use/renut`):**
  - `tools/cc_entry_census.py` -> `16,418` functions, `pointer-reached functions reading v0 or v32-v63 on entry (must be none): none`.
  - `tools/switch_check.py --image out/renut_image.bin --gen app/generated --toml dist/switch/itc-nx/renut.toml` -> `332 switches, 227 indirect`, `truncated: 0`, `wrong targets: 0`, `missed: 0`, `extra cases: 0`, `table jumps with no generated code: 0`.
  - `tools/arm_forms_check.py` -> **`all claims hold`**.
  - `tools/arm_cost_census.py app/out/switch-pgo-use/renut` -> `outline: 0 in 0 functions`; `llsc: 3722 in 1230`; `tls: 3526 in 1247 (261 in 175 game)`.
  - `tools/find_self_loops.py app/out/switch-pgo-use/renut` -> `30 self-branches, 7 in recompiled functions` (`0` added in Round 2).
- **PC Final Verify (`verify_final_quest` & `verify_final_ta`):**
  - Both runs (`SMAA` peaking at `279` and `283` frames/10s): `native copies: 308 reached, 308 on (0 direct, no guard); bulk copies (banjo_cpu_native_bulk on): 256 of 369 reached, 256 on`; `40,597` (`quest`) and `40,779` (`ta`) bulk calls compared (`26,777` and `26,781` on `sub_8258CAA0`), **`0` differences**.
  - `flush-mode flow`: `360,814,606` / `359,686,412` checks (`0` switches); `RO constants`: `77,160,982` / `77,023,212`; `promoted indirect calls`: `42,247,613` / `42,195,634`; `PCR critsec owners`: `735,814` / `737,155`; `r1 mirror`: `117,704,207` / `117,595,531` calls; `call reload forwards`: `319,142` / `319,824`; `stack forwards`: `3,639,812` / `3,604,312` -> **`0` differences**, **`0` runtime errors** (only the 4 expected x86 startup `FormsSelfCheck` `fcti*(nan)` lines).
- **Switch Guard Final (`emu_guard_final`, `app/out/switch-guard/renut.nro`, `145 s`, `banjo_cpu_verify=true`, `banjo_renut_snapshot_deltas_verify=true`):**
  - `44,582 of 44,582` AArch64 instruction forms; `native copies: 338 reached, 338 on`; `bulk copies: 280 of 369 reached, 280 on`; **`7,363,897` calls compared, `0` differences** (`sub_8258CAA0 ON`: `3,485,303` compared, **`0` differences**).
  - `banjo_renut_snapshot_deltas_verify`: `23,160` + `16,394` draws checked, **`0` differ**.
- **Switch PGO+LTO Release (`app/out/switch-pgo-use/renut.nro`):**
  - `emu_pgo_use_ta_dock` (`1080p`): W12 `27.95 fps`, W13 `29.60 fps`, W14 `29.95 fps` (`1% low 24.77`, `rt 18.26 ms`).
  - `emu_pgo_use_ta_hh` (`1280x720`): W12 `28.55 fps`, W13 `29.65 fps`, W14 `30.00 fps` (`1% low 28.88`, `rt 18.25 ms`).
  - `emu_pgo_use_quest_dock2` (`1080p` Multi-Car): W12 `29.10 fps`, W13 `28.91 fps` (`rt 17.89 ms`), W14 `29.95 fps` (`1% low 25.50`, `rt 20.18 ms`).
  - `emu_pgo_use_quest_hh` (`1280x720` Multi-Car): W12 `28.95 fps`, W13 `26.35 fps`, W14 `27.81 fps` (`1% low 14.95`, `rt 20.46 ms`).
  - **`0` `[error]` lines** across all `switch-pgo-use` runs and **`0` PGO mismatches**.
