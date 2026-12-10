# J313 reference map

This file records which external trees are useful, what to take from them and what not to assume. Use source as evidence under OpenBoot's provenance and licensing rules.

## OpenBoot itself

Important local references:

- `docs-src/developers/installer-findings.md` — current installer problems and the older proposed direction. Aurora's newer synthesized-stub work supersedes parts of this research.
- `docs-src/boot/overview.md` — boot chain and EL2/UEFI architecture.
- `tools/install/build-install-object.sh` — release-object build model.
- `tools/install/install-object.sh` — manual paired-1TR enrollment wrapper.
- `tools/slot/mkslot.py`, `tools/slot/derive.py` and `openboot/src/obslot.h` — measured install slot and write-window rules.
- `docs-src/users/windows-setup.md` and `tools/vmtest/setup-tripwire/` — design premise that all four Windows partitions are pre-created and stock Setup must not rewrite the GPT.
- `docs-src/developers/repo-layout.md` and `docs-src/devices/add-a-device.md` — descriptor/ADT/device-porting requirements.

## aurora-installer

Repository: `https://github.com/aurora-silicon/aurora-installer`

Use for:

- newer macOS startup-stub construction;
- APFS volume-group validation;
- restore-image member selection and verification;
- owner metadata propagation;
- paired Recovery enrollment and rollback;
- journaling/unsafe-interruption handling.

Key files:

- `macOS/Sources/AuroraAppleInstaller/NativeAPFSPreparation.swift`
- `macOS/Sources/AuroraAppleInstaller/NativeStubVolumes.swift`
- `macOS/Sources/AuroraAppleInstaller/NativeStubFiles.swift`
- `macOS/Sources/AuroraAppleInstaller/NativeInspectionPolicySource.swift`
- `macOS/Recovery/Sources/RecoveryActions.swift`
- `macOS/Recovery/Sources/BootSelection.swift`
- `macOS/docs/native-apfs.md`
- `macOS/docs/native-stub-files.md`
- `macOS/Recovery/README.md`

Do not assume:

- that its Linux partitions or ESP layout are needed for OpenBoot;
- that every documented design is shipping-proven;
- that license or architecture permits direct copying without review.

## mu

Repository: `https://github.com/aurora-silicon/mu`

Use for:

- public T8103/J313 device-tree facts;
- ACPI table structure and Windows-facing contracts;
- memory-map and platform-package examples;
- ANS, AIC, CPU topology and storage publication examples.

Key files:

- `Silicon/Apple/AppleSiliconPkg/DeviceTree/t8103-j313.dts`
- `Silicon/Apple/AppleSiliconPkg/DeviceTree/t8103.dtsi`
- `Silicon/Apple/T810XFamilyPkg/`
- `Platform/MacBookAirMid2020Pkg/`
- `Platform/Features.py`
- `Docs/PLATFORMS.md`
- `Docs/FORK.md`

Important interpretation: `Platform/Features.py` says the M1-era packages build but the Windows feature work is off. This is a useful reference, not proof that Windows works on J313.

## aura

Repository: `https://github.com/aurora-silicon/aura`

Use for:

- inherited m1n1-style low-level T8103 sequences;
- CPU chicken bits, SMP, PMGR, AIC, PCIe, NVMe, DART, display and ATC/USB references;
- Windows hypervisor/interrupt design ideas;
- boot-object format comparisons.

Useful files include:

- `src/chickens.c`, `src/smp.c`, `src/pmgr.c`, `src/dart.c`, `src/nvme.c`, `src/pcie.c`, `src/display.c`
- `src/hv/windows/`
- `src/dcp/atc_phy_t8103.c`
- `rust/src/gpu/hw/t8103.rs`
- `docs/macho-boot-object.md`
- `docs/windows-boot.md`
- `docs/windows-launcher.md`

Do not assume:

- that Aura's experimental Windows launcher is an installer;
- that hardware evidence on another board proves J313;
- that Aura's USB-disabled baseline is acceptable for an OpenBoot installation flow.

## Glass

Repository: `https://github.com/aurora-silicon/Glass`

Use for Windows driver architecture and portable core references:

- `drivers/AicHal` and `drivers/AppleAic` — AIC1/AIC2/AIC3 and vGIC contracts.
- `drivers/AppleNvme` — ANS/NVMe StorPort architecture. Its README explicitly describes T8103-and-later linear tag-indexed queues, Apple NVMMU TCBs and generation-specific platform data.
- `drivers/AppleRtkit` — ASC/RTKit coprocessor transport.
- `drivers/AppleSpiHid` and `drivers/AppleSpi3Diag` — Apple SPI keyboard/trackpad protocol and Windows HID/VHF design.
- `drivers/AppleUsbDwc3` — DWC3 register-contract scaffold; explicitly not a working controller driver.
- `drivers/AppleDcp` and `drivers/AppleDisplay` — DCP/display-only driver architecture.
- `drivers/AppleBcmWifi` and `drivers/AppleBcmBluetooth` — Broadcom wireless direction relevant to M1, unlike OpenBoot's M5 N1 path.
- `drivers/AppleCpuFreq*`, `AppleSmc*`, `ApplePmgr`, `AppleClk` — post-install power/platform references.

Do not assume hardware readiness. Some components are host-tested cores, scaffolds, or validated only on other boards.

## paulsmir/windows-on-m1

Repository: `https://github.com/paulsmir/windows-on-m1`

Use for:

- exact J313 manual-install lineage;
- practical partitioning/WinPE/DISM/bcdboot lessons;
- evidence that the J313 target is distinct from newer Apple silicon assumptions.

Important file:

- `documentation/INSTALL.md`

Do not treat it as an OpenBoot installer. It uses a different boot chain, has different build constraints and requires destructive manual partitioning.

## Evidence priority

For hardware facts, prefer:

1. reproducible observation on the target machine;
2. the target machine's sanitized ADT and measured registers/logs;
3. current public source that names T8103/J313;
4. Linux/Asahi device trees and driver implementations;
5. official Microsoft/WDK documentation for Windows contracts;
6. explicitly labelled hypotheses.

Never invert that order because a value is convenient.
