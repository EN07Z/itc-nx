# Ultimate Base Sync State (`itc-nx-ultimate`)

- **Ultimate Base Source:** `<RECOMPS>\base` (unpacked snapshot of `renut_nx_ultimate_base`)
- **Base Port Baseline:** **Port 393** (`docs/changelog.md` ends at Port 393, 2026-11-28)
- **Branch Initial Base Commit:** `0ede9f9e5c6be3dd7d98a8b770cb014b896443cc` (`"The ultimate base at port 393"`)
- **How to take later base ports:** Once synced against a git checkout of `renut_nx_ultimate_base` at port 393's commit `<base_393_sha>`, take later ports cleanly with:
  ```powershell
  python tools/ult_port_sync.py --base <BASE_GIT_CHECKOUT> --range <base_393_sha>..<new_base_sha>
  ```
  (Note: `d3d/` XDK `2.0.3215` files are listed under `--hand` default prefixes and must be carried by hand.)
