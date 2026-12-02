# Ultimate Base Sync State (`itc-nx`)

- **Ultimate Base Source:** `C:\Users\Aykhan\Documents\recomps\base` (unpacked snapshot of `renut_nx_ultimate_base`, branch `ultimate`)
- **Base Port Baseline:** **Port 504** (`docs/changelog.md` ends at Ports 484–504, 2026-12-02)
- **Branch Initial Base Commit:** `c46d2de7` (`"The ultimate base at port 504 (2026-12-02)"`)
- **Base Handoff Patches Exported:** `out/handoff_base_504/` (general infra & bug-fix patches candidates for upstream `renut_nx_ultimate_base` + installer media summary)
- **Shipped Predecessor Refs (preserved, untouched):**
  - `master` (`8fac3d1f`, Port 333 origin)
  - `shipped-0.5.0` (`fd37fee6`, Port 393 release `D:\itc\builds\release_itc-nx_0.5.0`)
- **How to take later base ports:** Once synced against a git checkout of `renut_nx_ultimate_base` at Port 504's commit `<base_504_sha>`, take later ports cleanly with:
  ```powershell
  python tools/ult_port_sync.py --base <BASE_GIT_CHECKOUT> --range <base_504_sha>..<new_base_sha>
  ```
  (Per-XDK `d3d/` files are skipped by default `--hand` prefixes and carried by hand.)
