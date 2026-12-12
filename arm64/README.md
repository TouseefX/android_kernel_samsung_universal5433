# arm64 / AArch64 line for gts210ltexx

Branch `arm64-18.1`, forked from `lineage-18.1-dev` (521b480e1b54).
The arm32 tree on this branch is unchanged; everything here is additive.

## Target
LineageOS 18.1 userspace on an AArch64 kernel, booted through
bnuuyloader's CVE-2026-21155 EL2 handoff.

## Proven so far
- S-Boot `T815N0KOS2CTJ3`: allocator split at `0x0251E0`, sentinel
  `0x23ECD048`, **heap base `0x24F00000`** (same as SM-T715, not N910C).
- arm64 device tree compiles: `arch/arm64/boot/dts/gts210/` -> 129211 B,
  840 nodes, 8 CPUs (4x a57 + 4x a53), panel ana38401 2048x1536.
- `drivers/clk/samsung/clk-exynos5433.c` exists at arm64 (230565 B) and
  is wired to `CONFIG_SOC_EXYNOS5433`.
- Display driver ported to pointer-width: see `arm64/decon-arm64-port.patch`
  (21 edits, 8 files, 18 hunks).

## Build
Toolchain: `aarch64-linux-android-4.9` (AOSP prebuilt), `ARCH=arm64`,
`CROSS_COMPILE=aarch64-linux-android-`.

## Known missing at arm64
- DECON driver binding: our DTS says `samsung,exynos5-disp_driver`,
  the arm64 tree ships only `samsung,exynos5-decon_driver` (DRM).
  The port in `arm64/` makes our fbdev driver 64-bit clean so it CAN be
  built here; the compatible mismatch still has to be reconciled.
- No arm64 userspace blobs (`lib64` count in vendor tree: 0).
