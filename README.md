# ios-a04e

Porting iOS (XNU + iOS userland) to the **Samsung Galaxy A04e** (`a04e`, SM-A042F / SM-A042M,
MediaTek MT6765 Helio P35, PowerVR GE8320).

Status: research and bring-up. No iOS boot yet.

- Tracker: https://hackios.appaiproxy.com/device/a04e
- Device profile (verified over adb/TWRP): [docs/a04e.md](docs/a04e.md)
- References and pinned commits: [REFS.md](REFS.md)

## Bases and credits

- Boot shim / XNU patch architecture from [dipa-studio/ios-sweet](https://github.com/dipa-studio/ios-sweet) (MIT, Redmi Note 10 Pro).
- MediaTek hardware work (MT6765, PowerVR GE8320, boot log) referenced from [ervinnasiri-99/ios-g510](https://github.com/ervinnasiri-99/ios-g510) and the Open Mapple project.
- NEGRONI boot log / panic-over-USB patches from [akshaynexus/iOSPlus10](https://github.com/akshaynexus/iOSPlus10).
- TWRP for a04e from [twrp.me](https://twrp.me/samsung/samsunga04e.html); flashing steps from [Draxter32/samsung-a04e-lineageos-gsi](https://github.com/Draxter32/samsung-a04e-lineageos-gsi).

## Build

XNU builds on GitHub Actions (`.github/workflows/xnu.yml`, macOS runner) with the patch
series in `xnu/patches/`.

## Tracker

This port is tracked at https://hackios.appaiproxy.com/device/a04e; see AGENTS.md for the rules.
