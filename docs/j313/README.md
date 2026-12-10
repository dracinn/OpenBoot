# OpenBoot on MacBook Air M1 (J313/T8103)

Target machine: MacBook Air M1 2020, `MacBookAir10,1`, board `j313`, SoC `T8103`, 8 GiB RAM.

Goal: install and boot Windows 11 ARM64 on the internal NVMe disk through OpenBoot. OpenBoot is enrolled from a small internal macOS startup-policy stub. Windows uses internal ESP/MSR/Basic Data/WinRE partitions inside a measured write window.

This is a fork-local working plan. It does not change OpenBoot's support status: J313 remains unsupported and experimental until hardware-verified.

## Intended final architecture

```text
Apple iBoot
  -> custom boot object enrolled in a small macOS startup-policy stub
  -> OpenBoot EL2 menu/policy layer
  -> embedded OpenBoot UEFI firmware
  -> Windows Boot Manager on the internal ESP
  -> Windows 11 ARM64 on the internal NVMe Basic Data partition
```

The small macOS stub is not a Windows partition and not a full cloned macOS installation. It exists because Apple boot policy is per APFS volume group and custom boot objects must be enrolled from the paired 1TR of that volume group.

## Conceptual internal disk shape

Final geometry must be derived from the live GPT; this is conceptual only:

```text
existing Apple iBootSystemContainer / Recovery structures
existing macOS APFS physical store, shrunk
new OpenBoot startup stub APFS physical store, 6.0 GB decimal (about 5.6 GiB)
contiguous Windows area:
  EFI System Partition
  Microsoft Reserved Partition
  Windows Basic Data partition
  Windows Recovery Environment partition
```

Every Apple entry outside the Windows area is measured into the install slot. Inside the area, only the four Windows partition types are accepted. The release GPT policy is intended to refuse partition-table writes, so the installer must pre-create all four partitions before Windows Setup runs.

## Document map

- `HARDWARE.md` — full hardware bring-up inventory and acceptance gates.
- `INSTALLER.md` — macOS stub, enrollment, partitioning, slot and installation design.
- `TASKS.md` — stable work breakdown with task IDs and dependencies.
- `PROGRESS.md` — current status dashboard.
- `FINDINGS.md` — dated evidence log.
- `EXPERIMENTS.md` — hardware experiment ledger rules and template.
- `REFERENCES.md` — external source map.
- `AGENTS.md` — fresh-session instructions.

## Milestones and exit gates

| Milestone | Result required before moving on |
|---|---|
| M0 evidence | Sanitized J313 ADT, descriptor, analyzer fixture and memory/CPU facts. |
| M1 debuggable boot | OpenBoot reaches a logged menu/banner on J313; clean reboot; no disk writes. |
| M2 menu input/display | Built-in or USB keyboard can navigate the boot menu; display evidence captured. |
| M3 UEFI removable boot | UEFI starts a test application or Windows installation media from USB. |
| M4 ANS read-only | Internal NVMe reads are correct, repeatable and impossible to write in test images. |
| M5 installer bootstrap | Aurora-style macOS 27.2 stub can be planned and staged; paired-1TR procedure documented. |
| M6 write window | Mode 1/2 slot derivation and write refusals proven on host and hardware. |
| M7 Windows Setup | Pre-created partitions install through stock Setup without GPT writes. |
| M8 first desktop | Windows reaches desktop with interrupt, storage, keyboard and basic display support. |
| M9 daily use | Trackpad, power, battery, wireless, audio, graphics and sleep work in later phases. |

## Boot-critical versus post-install hardware

Boot-critical:

1. memory/CPU/EL2/exception foundation;
2. AIC/timer/interrupt virtualization or native contract;
3. debug/logging path;
4. display sufficient for menu and Setup;
5. keyboard input;
6. USB mass storage for installation media;
7. ANS/NVMe storage;
8. UEFI memory map and ACPI boot contract;
9. Windows boot-start storage driver.

Post-install:

- precision trackpad;
- CPU frequency, thermal, battery and power management;
- USB-C/Thunderbolt;
- Wi-Fi/Bluetooth;
- audio;
- GPU acceleration;
- camera/ISP;
- sleep/resume.

## Major current constraints

- OpenBoot upstream supports only the M5 Pro machine today. J313 has no descriptor or integrated support.
- OpenBoot currently documents no supported way to export a raw ADT from an unknown Mac. Solving this safely is the first blocker.
- Mu has a J313 platform package and device tree, but its feature table explicitly has all Windows feature work off for J313; building is the floor, not hardware support.
- Aurora's Windows path is an experimental launcher, not a consumer installer, and its baseline often disables USB.
- Internal Windows needs a write-capable release object eventually, but only after read-only storage and window-refusal evidence.
- The host initially had only about 53 GB free, with the exact unit and measurement source still to be rechecked. Temporary staging, the startup stub and a Windows installation together require more free space; do not plan mutation until space is confirmed.

## Definition of “supported” for this fork

J313 may be called supported only when all of these are true:

1. descriptor and sanitized ADT are committed and pass devgen;
2. boot, input, display, storage and UEFI behavior are hardware-verified;
3. write-window positive and negative tests are recorded;
4. Windows installs and reaches desktop using documented steps;
5. rollback/removal is documented and tested;
6. evidence is linked in `EXPERIMENTS.md` and `FINDINGS.md`.

## No-context handoff

Start with `AI-HANDOFF.md` if you are a fresh AI or human session. `OPENBOOT-FUNCTIONS.md` explains the boot/installer architecture. `UUP-BUILD-SYSTEM.md` documents Windows image acquisition/conversion and the required website-parity options.
