# J313 OpenBoot bring-up: agent guide

This directory is the persistent handoff for porting OpenBoot to the MacBook Air M1 2020 (`MacBookAir10,1`, board `j313`, SoC `T8103`, 8 GiB RAM). It is also the reference instance of the fork's per-board `docs/<board>/` bring-up workspace structure. Read the repository-root `AGENTS.md` and `RULES.md` first; they are binding. This file is fork-local orientation for resuming work without prior chat context.

## Current goal

Install and boot Windows 11 ARM64 on the internal NVMe disk through OpenBoot on J313. OpenBoot itself is enrolled from a small internal macOS startup-policy stub. The first milestone is not installation; it is a safe, observable, read-only OpenBoot boot on real hardware.

## Document map

Read these in order at session start:

1. `README.md` — architecture, milestones and scope.
2. `PROGRESS.md` — current state, blockers and next actions.
3. `TASKS.md` — stable task IDs, dependencies and status.
4. `FINDINGS.md` — dated evidence and source references.
5. `HARDWARE.md` — subsystem-by-subsystem bring-up requirements.
6. `INSTALLER.md` — macOS stub, enrollment, disk and write-window design.
7. `EXPERIMENTS.md` — mandatory hardware-experiment ledger rules and template.
8. `DEBUG-TRANSPORT.md` — OBLink/debug-port evaluation and first-experiment boundaries.
9. `MINIMAL-DIAGNOSTIC.md` — first no-write diagnostic-image scope and host-validation gate.
10. `REFERENCES.md` — external reference map.

Update `PROGRESS.md`, `TASKS.md` and `FINDINGS.md` whenever work changes state. Update `EXPERIMENTS.md` before and after every hardware run. Update this file when the workflow itself changes.

## Hard safety rules

- Never commit or paste raw ADT dumps, serial numbers, keys, certificates, firmware blobs, private paths, host names or network addresses.
- Use `tools/adtsan` before sharing any ADT. Keep raw dumps outside the repository.
- No disk, NVRAM, boot-policy, Recovery, `bputil`, `kmutil`, partition, reboot or write-capable operation without explicit per-step owner approval.
- No write-capable OpenBoot build until read-only NVMe and write-window-refusal evidence exists.
- A host test is not hardware evidence. Record them separately.
- Do not weaken write guards, no-write checks, layout checks, thermal guards or hardware-run refusals.
- Do not copy code blindly from reference repositories. Check license, provenance, hardware generation and architecture first.

## Required work order

1. Choose and document an entitled raw-ADT capture method.
2. Capture the raw J313 ADT privately; sanitize, verify and audit it.
3. Add `devices/t8103/j313.toml`, `devices/t8103/j313/adt.bin` and `devices/t8103/j313/analysis.txt`; run devgen checks.
4. Establish a debug/log transport before risky hardware tests.
5. Minimal boot: memory, EL2, CPU, SMP, AIC, timer and clean reset. No storage writes.
6. Display and input sufficient for the menu.
7. UEFI removable-media boot.
8. ANS/NVMe read-only.
9. Only then internal Windows write-window, release-image and installation work.

## Reference repositories

Use these as evidence and reference implementations, not as drop-in code:

- `https://github.com/aurora-silicon/aurora-installer` — newer macOS stub creation, paired Recovery enrollment, journaling and firmware extraction model.
- `https://github.com/aurora-silicon/aura` — low-level Apple-silicon boot, hypervisor, power, display, interrupt and storage references.
- `https://github.com/aurora-silicon/mu` — UEFI/ACPI/device-tree facts. Important paths include `Silicon/Apple/T810XFamilyPkg/`, `Platform/MacBookAirMid2020Pkg/` and `Silicon/Apple/AppleSiliconPkg/DeviceTree/t8103-j313.dts`.
- `https://github.com/aurora-silicon/Glass` — Windows driver references including AIC/HAL, ANS/NVMe, SPI HID, DWC3 USB, DCP/display, Broadcom wireless, power and GPU work.
- `https://github.com/paulsmir/windows-on-m1` — J313-specific manual Windows installation lineage and practical hardware lessons.

## Evidence discipline

Every hardware claim needs:

- machine and configuration;
- UTC date;
- exact image/artifact hash and build command;
- command or procedure;
- observed result;
- log/artifact location;
- verdict and next causal step.

Do not call a build “working”, “stable” or “supported” without linking the hardware experiment that demonstrated it. Do not overwrite old results; append corrections.

## Commit boundary

OpenBoot requires a human submitter's sign-off. An AI tool must not add a sign-off or attribution trailer on its own. Prepare narrow commits and let the human reviewer/tester perform or explicitly approve the sign-off.

## Fresh-session order

Before making any change, read `AI-HANDOFF.md` first, then this file, then `PROGRESS.md`, `FINDINGS.md`, `TASKS.md`, `OPENBOOT-FUNCTIONS.md`, `INSTALLER.md`, `UUP-BUILD-SYSTEM.md`, `DEBUG-TRANSPORT.md` and `MINIMAL-DIAGNOSTIC.md`. Update `AI-HANDOFF.md` whenever active artifacts, pipelines or next actions change.
