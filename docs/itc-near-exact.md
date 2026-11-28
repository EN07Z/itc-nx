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

- Profiled Switch stack samples (`emu_prof1`, `180 s`, `switch_profile_stacks = true`, `5 ms`) + `hot_eligible_batch.py --count 250` -> initially `282` bulk localized copies.
- First Switch guard run (`emu_guard1`, `185 s`, `sasrt_hot_guard_forms=ON`) compared `8,779,915` calls (`213/282 reached`) and flagged 3 bulk copies differing by 1 ULP / QNaN sign under AArch64 `-ffp-contract=fast -freciprocal-math` plus 1 prefix warning:
  - `sub_820B6F38` (`f11` 1 ULP), `sub_820B7658` (`f7` 1 ULP), `sub_82597E58` (`r8` QNaN sign `0xffc00000` vs `0x7fc00000`), and `sub_820B5FD8` (1 ULP prefix warning).
- Removed those `4` functions from `app/src/cpu/hot/localized_bulk.txt`, leaving **`278` clean bulk localized copies** (12 shards).

---

## 3. Final Clean-Build Verification (After All Persisted Changes)

- **Static checks:** `tools/cc_entry_census.py` -> `pointer-reached functions reading v0 or v32-v63 on entry (must be none): none`; `tools/switch_check.py --image out/renut_image.bin` -> `truncated: 0`, `wrong targets: 0`, `missed: 0`; `tools/find_self_loops.py app/out/switch/renut` -> `23 self-branches, 6 in recompiled functions` (`0` new).
- **PC Final Verify (`verify_final`, `185 s`):**
  - `191 of 278` bulk copies reached/enabled, `9,582` calls compared, **`0` differences**.
  - `317,297,127` flush-mode checks (`0` switches), `59,772,440` RO constant loads, `49,709,397` promoted indirect calls, `671,010` PCR critical-section owners, `409,266,837` `r1` mirror checks, `402,151` call reload forwards, `2,185,664` stack forwards: **`0` differences**.
  - `SMAA ... 301 frames`, `30.00 fps`, **`0` runtime errors** (the 4 startup `FormsSelfCheck` `fcti*(nan)` lines occur only on x86 because `diet_ops.h` gates the `0`-on-NaN `REX_NX_FCTI_NO_NAN` shortcut behind `__aarch64__`; on AArch64 hardware/Switch `FormsSelfCheck` passes all `44,582 / 44,582`).
- **Switch Guard Final (`emu_guard2`, `switch-guard`, `185 s`, `banjo_hot_guard_calls=4000`, `banjo_hot_guard_period=64`, `banjo_cpu_verify=true`):**
  - `instruction forms self-check: 44582 of 44582 results as expected (the AArch64 forms)`
  - `209 of 278` bulk copies reached/enabled, **`9,138,488` calls compared, `0` differences**, **`0` `[error]` lines**.
- **Switch Poison-Dead Final (`emu_poison`, `switch-guard`, `185 s`, `banjo_cpu_verify=false`, `banjo_hot_poison_dead=true`):**
  - Confirmed `[hot] banjo_hot_poison_dead: the copies' dead-after-return registers get garbage from now on` active throughout C1 highway driving; `185 of 278` reached, `368,435` calls compared, **`0` differences**, `256` SMAA frames, **`0` `[error]` lines**.
- **Switch Everyday NRO (`emu_final`, `switch`, `IN_PLACE=ON`, `NVK=OFF`, `185 s`, full `emu_verify1.toml`):**
  - `44582 of 44582` AArch64 instruction forms; `0` `[error]`; `DRAWS NOT DRAWN: 0`; `shader_capture`: `0`; `uam 0 compiles` (`362` DKSH cache hits); `SMAA ... 149 frames`; `374,144` pushed-constant draws (`verify: 0 draws with a register the model got wrong`); `0` `snapshot_deltas` / `store_cards` / `fetch_cache` differences; visual parity on `captura_008_0121s.png`.
