# REFS - gathered references

Gathered 2026-12-23 for the Samsung Galaxy A04e (`a04e`, SM-A042M) port.
Local clones live in `refs/` (git-ignored). Pin a branch + commit when copying code.

| Repo | Branch | Commit | Why | Notes |
| --- | --- | --- | --- | --- |
| dipa-studio/ios-sweet | main | 45263bee51df4a0f55cdf9c649af886399488ddb | Base project architecture: bare-metal boot shim (Android boot.img v2), XNU patch series, HFS+ iOS root in userdata, ADT device-tree builder | Qualcomm SM7150 target (Redmi Note 10 Pro). Boots iOS 16.7.16 to Home Screen, CPU rendering, touch works. |
| ervinnasiri-99/ios-g510 | main | f767a25e6ef5c4921aad8020ee585636875497b0 | Closest hardware family: MT6765G, PowerVR GE8320, MT6370 charger, MT6357 PMIC/codec, MediaTek CONNSYS Wi-Fi/BT, Novatek in-cell touch, NEGRBLOG boot log, mtkloader/SplitBoot | General Mobile GM 21 Plus. Open Mapple MediaTek kernel + mtkloader. GPU bring-up commit 94cf8063ce554f40e25ab552d78a770eb7f4b918 (tracker-recorded). |
| akshaynexus/iOSPlus10 | main | 146e889430bab755329dde7104cc0fa002f44bfb | NEGRONI persistent boot log (`patches/xnu/0367-negroni-bootlog.patch`) and panic-over-USB (`patches/xnu/0360-negroni-panic-usb.patch`), op10tool docs | op10tool itself is binary-only and must not be wrapped. |
| samsung-mt6765/android_kernel_samsung_a04e_osrc | A042FXXSGEZE1 | bd30103461b3b3615889d15f8750f6d6525942cc | Samsung OSRC kernel source for the A04e (includes this firmware's DTS). Sparse clone (only `arch/arm64/boot/dts` + `configs`). | Device tree: `mt6765_a04e_eur_open_00.dts` -> `hs04.dts` + `hs04/*.dtsi`. Touch: chipone-tddi on SPI1. |
| Draxter32/samsung-a04e-lineageos-gsi | main | (see repo) | Proven guide for this exact model: TWRP 3.7.1_12 + Heimdall flashing, partition names, GSI install. TWRP tar SHA-256 `97d74e36f89d2c24575ccb7d816242df5b07f63691604c4804b4ece08c95c1ce` (verified locally). | The official TWRP page is https://twrp.me/samsung/samsunga04e.html (download from https://dl.twrp.me/a04e/). |
| wyruzz/ios-SM-A037F | - | - | Galaxy A03s port (closest tracked device: same Samsung+MT6765+GE8320 formula, boots to Home Screen, touch works, CPU rendering, based on ios-sweet) | **Could not be cloned: "Repository not found"** on 2026-12-23 (private or deleted). Tracker page: https://hackios.appaiproxy.com/device/a03s |

## Tracker references (https://hackios.appaiproxy.com)

- `a04e` is not tracked yet (`catalog "Galaxy A04e"` -> codename `a04e`, models SM-A042F / SM-A042M).
- No porting records for codename `a04e` (`porting --codename a04e` -> empty).
- Same chip (`MT6765`): General Mobile GM 21 Plus, Rabbit r1, Galaxy A03s, Moto G Play 2023, OPPO A15s, Redmi 9A, Redmi 9C.
- Same GPU (`PowerVR GE8320`, family PowerVR Rogue, driver "Mesa powervr (partial Rogue support)"): the same list.
- Metal/GLES/GPU acceleration on PowerVR: none recorded as working; GM 21 Plus is the furthest (PowerVR Rogue clocks + `rgx.fw` + RGXStart soft-reset verified, commit 94cf8063).

## Hardware/spec sources

- https://en.wikipedia.org/wiki/Samsung_Galaxy_A04 (Helio P35, Cortex-A53 x8, PowerVR GE8320, 3/4 GB, eMMC 5.1, 720x1600 PLS LCD)
- https://www.gsmarena.com/samsung_galaxy_a04e-11945.php
- Live device (adb, 2026-12-23): see `docs/a04e.md`.

## Licenses

Check each repo's LICENSE before copying code. Linux/MediaTek kernel drivers are GPL-2.0
(reference unless the port's license allows it). Credit every reused file or commit.
