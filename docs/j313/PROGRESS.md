# J313 bring-up progress

Last updated: 2026-12-10.

Status legend: `not started`, `research`, `in progress`, `blocked`, `host-tested`, `hardware-tested`, `done`.

## Current machine facts

- Model: MacBook Air M1 2020, `MacBookAir10,1`.
- Board/SoC target: `j313` / `T8103`.
- Memory: 8 GiB; live IODeviceTree evidence says DRAM base `0x800000000`, size `0x200000000`.
- CPU: Apple M1, 8 cores (4 performance and 4 efficiency).
- Observed macOS: 27.3 build 26C60; system firmware version `20457.61.4`; SIP enabled.
- Measured free space: APFS container `49,295,327,232` bytes free (49.3 GB decimal, about 45.9 GiB); root/Data volume reports 49 GB decimal / 46 GiB available.
- Internal disk shape: 251.0 GB disk; 185.0 GB main APFS physical store; about 60.1 GB unallocated between that store and the 5.4 GB Apple Recovery partition. Exact LBA geometry is still not captured.
- Windows ARM64 ISO: 26H1 `28000.3779` ARM64 en-US Home/Pro ISO built and metadata-verified; SHA-256 `019acea27e705d8c075b6ef32680dbc9a370f07a38a3b8f2c2bd2c8ab18270f7`; no QEMU/hardware boot test yet.

## Current state

- No hardware changes have been made.
- No disk/NVRAM/boot-policy/Recovery actions have been performed.
- No write-capable OpenBoot object exists.
- An experimental J313 descriptor and provisional sanitized analyzer fixture exist, but they are not hardware proof.
- The fixture is a live-IORegistry semantic reconstruction, not a byte-for-byte raw runtime ADT.
- The design target is internal Windows, not external-OS Windows.

## Status dashboard

| Area | Status | Current blocker or next evidence |
|---|---|---|
| Fork-local documentation | in progress | Documentation is being kept current; common per-board rule added. |
| Device descriptor | host-tested | `devices/t8103/j313.toml` passes devgen; tier is `experimental`; no hardware support claimed. |
| Raw ADT capture | research | Provisional IORegistry reconstruction exists; true raw runtime ADT capture still needed. |
| Host machine inventory | in progress | macOS, firmware, SIP, memory, disk and APFS state captured read-only; exact paired Recovery version and LBA geometry remain. |
| Debug transport | host-tested | OBLink on `usb-drd0`/left-back USB-C selected and documented in `DEBUG-TRANSPORT.md`; hardware proof pending enrollment/first boot. |
| macOS stub installer design | research | Aurora synthesized-stub model identified; exact 26B123 staging requirement not measured. |
| EL2/CPU/AIC boot | not started | Inherited fragments exist but are not integrated support. |
| Display | not started | T8103 DCP/framebuffer validation required. |
| SPI keyboard/trackpad | not started | Analyzer confirms SPI3 HID path is present but has no OpenBoot binding yet. |
| USB/xHCI | not started | Analyzer confirms `usb-drd,t8103` nodes; no OpenBoot J313 USB validation yet. |
| UEFI handoff/ACPI | not started | M5 assumptions must be removed or parameterized. |
| ANS/NVMe read-only | not started | Analyzer sees `sart-ans`/`ans`; first storage milestone remains strictly read-only. |
| Internal write window | blocked | Depends on read-only storage and exact GPT/window evidence. |
| Windows boot drivers | research | Aurora/Glass are references; no OpenBoot J313 drivers yet. |
| Firmware extraction | research | Needs J313 SPI/BCM4378 inventory, not M5 N1 assumptions. |
| Windows ISO | host-tested | Final ISO exists and passed metadata/content verification; bootability not yet tested. |
| macOS no-write host build | host-tested | Canonical no-write `openboot.bin` at `de2143b` builds reproducibly after the narrow checker portability fix; it is not a J313 diagnostic image or hardware evidence. |
| Aurora Windows-boot evidence | research | Exact J313 Aura/Mu/Glass Windows-boot evidence exists; OpenBoot must audit native-AIC/vGIC and 28000 kernel compatibility before using it. |

## Immediate next actions

Fresh sessions must read `AI-HANDOFF.md` first. OpenBoot/installer architecture is in `OPENBOOT-FUNCTIONS.md`; UUP script/app requirements are in `UUP-BUILD-SYSTEM.md`.


1. Optionally smoke-test the verified ISO in QEMU without installing or partitioning; record the result as host evidence only.
2. Turn the private IORegistry reconstruction proof-of-concept into a reviewed, tested, reproducible host tool or document why it is not commit-worthy (`J3-068`).
3. Capture exact GPT/LBA geometry read-only and measure the macOS 27.2 `26B123` staging requirement (`J3-006`, `J3-067`).
4. Use the canonical no-write host artifact as the baseline for the J313-specific minimal diagnostic design; do not treat it as board support.
5. Finish and review the hardened narrow D0 diagnostic profile defined in `MINIMAL-DIAGNOSTIC.md` (`J3-017`): proxy and OBLink push paths are closed, the Makefile refuses unsafe flag combinations, and a clean post-commit artifact hash still must be recorded.
6. Produce the exact operator checklist and pre-register the first OBLink experiment in `EXPERIMENTS.md`; stop before enrollment/hardware use.
7. Audit the new Aurora J313 native-AIC/SW-vEL2 evidence and test 28000.3779 kernel compatibility before Windows handoff (`AURORA-WINDOWS-BRINGUP.md`).

## Decisions recorded

- The current target is Windows on internal NVMe.
- The active Windows image target is Windows 11 26H1 `28000.3779` ARM64 en-US Home/Pro, explicitly selected by the user. The older 25H2/26100 artifacts are bootstrap/template material only.
- The macOS bootstrap should follow Aurora's synthesized 6.0 GB-decimal (about 5.6 GiB) macOS 27.2 `26B123` stub model rather than `asr` replication.
- The main macOS installation's boot policy must not be weakened.
- Initial object-format hypothesis is OpenBoot's existing raw-object path; Mach-O wrapping is an open comparison, not a decision.
- Writes remain forbidden until read-only storage and window-refusal evidence exist.
- Windows Setup must use pre-created ESP/MSR/Basic Data/WinRE partitions; GPT writes remain refused.
- RecoveryOS or a minimal Linux environment may be used for research if needed, but every reboot, boot-policy, disk, NVRAM or enrollment step still needs explicit per-step approval.

## Current blockers

1. No true raw runtime J313 ADT capture method.
2. No hardware-proven debug transport.
3. No integrated J313 boot/UEFI/ANS support.
4. Windows ISO bootability not yet smoke-tested.
5. Free space is tight for a comfortable internal installation even though a 60.1 GB unallocated gap exists.
6. Exact external input/installation-media hardware not yet inventoried.
7. The full macOS `tests/dbg_host` host-test build is still blocked by unrelated portability compile failures; this does not weaken the passed image gates.
