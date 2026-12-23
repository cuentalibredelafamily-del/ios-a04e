# AGENTS.md - iOS on the Samsung Galaxy A04e (`a04e`, SM-A042M)

Project: native XNU/iOS port to the Samsung Galaxy A04e, based on the `ios-sweet`
architecture, with MediaTek MT6765 hardware work borrowed from `ios-g510` / Open Mapple.

## Languages and code

- Rust for all new logic (drivers, tools, parsers, host utilities).
- C or C++ only for XNU/IOKit interfaces, existing C/C++ patches and vendor ABIs.
- Python only for small development scripts (image packing, DT extraction).
- Never rewrite logic that an existing library already provides; import it.

## Crate imports (do not wrap tools)

- Do not wrap `op10tool` or `oneios-tool` (no shelling out, no parsing their stdout,
  no forwarding arguments). Call the underlying crates directly.
- Cargo packages by task:
  - ADB staging / live logs: `oneios-phone`
  - Saved xnuhost sessions: `oneios-log` (`oneios_log::parse::parse`)
  - iOS unified logs: `oneios-ioslog`
  - Panics / DWARF: `oneios-ksym`
  - IPSW ranges, IM4P, APFS: `oneios-image`
  - Mach-O / TBD: `oneios-ios`; ARM64 analysis: `oneios-a64`
  - Mach-O, device tree, boot args: `xnuloader`
  - MMIO / virtio (hosted): `xh-core`; host calls: `xnuhost-abi`
  - Android HALs: `onehal`; audio/network/sensors/power: `onebridges`; display: `oneios-display`
  - Cellular: `onecell`; camera: `onecamera`; video encode: `oneencoder`
  - Android sparse images: `android-sparse`
- Within OneiOS use workspace/path dependencies; elsewhere pin a library by full
  commit SHA in Cargo.toml.
- Check `cargo check` for the target and `cargo test` with both binaries absent from PATH.

## Hardware notes

See `docs/a04e.md` (verified over adb) and `REFS.md` (reference repos with commits).
Closest tracked reference: https://hackios.appaiproxy.com/device/a03s (Galaxy A03s,
same Samsung + MT6765 + PowerVR GE8320 formula: boots to Home Screen, touch works,
CPU rendering only). GPU reference: https://hackios.appaiproxy.com/device/general-mobile-gm-21-plus
(`ervinnasiri-99/ios-g510`, PowerVR Rogue bring-up).

## iOSOnAnd tracker

The port's repo is not on GitHub yet; once it exists it is added to the tracker with
`repo-add OWNER/REPO --new-device "Galaxy A04e" --model a04e --soc "MT6765"`, which
creates the device page at https://hackios.appaiproxy.com/device/<slug>.

Follow the `iosonand-tracker` skill (`.claude/skills/iosonand-tracker/SKILL.md`;
latest at https://hackios.appaiproxy.com/SKILL.md):

- keep `cli.mjs` outside the repo (`~/.local/share/iosonand/cli.mjs`) and read/verify
  its sha256 before running (current: CF13EB73556BA6AE22FB9CF5819DB2BAA19D6EDFC72F1EE917C5465DD92934BC);
- ask the user once how tracker updates and release posts should go (`auto`, `ask`,
  `off` in `~/.config/iosonand/agent-prefs.json`) and update after a phone boot or
  release as they chose;
- always ask and show the file and caption before uploading any image or video,
  even when updates are set to `auto`;
- never include personal data (serial numbers, IMEI, accounts), vendor files or keys,
  and only claim what a log, capture or pushed doc shows. Unproven stays `unknown`.
