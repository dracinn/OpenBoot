# J313 bring-up findings log

Newest first. Every entry names evidence and confidence. `Host` means source, static inspection or host-test evidence only. `Hardware` means observed on a physical machine. Do not upgrade a host finding to hardware support.

## 2026-12-09 — initial research baseline

### OpenBoot state

- Host: OpenBoot currently has supported-device evidence only for MacBook Pro M5 Pro (`J716s`/`T6050`). J313 has no descriptor, fixture or integrated support. Evidence: `devices/`, `docs-src/devices/add-a-device.md`, `docs-src/developers/repo-layout.md`. Confidence: high.
- Host: OpenBoot contains inherited or partial T8103 references in low-level files, including CPU/chicken-bit, SMP, cpufreq, NVMe, PCIe, PMGR, display and Rust GPU hardware data, but these are fragments rather than board support. Evidence: source search in `openboot/src` and `openboot/rust`. Confidence: high.
- Host: `openboot/src/soc/README.md` says files outside `soc/` are not automatically common; numerous flat sources still mention T6050/J716 and are M5-specific. Evidence: that README. Confidence: high.
- Host: OpenBoot currently documents no supported way to read a raw ADT from an unknown Mac. Evidence: `docs-src/devices/add-a-device.md`. Confidence: high.
- Host: raw ADT material is sensitive and must be sanitized with the allowlisting `tools/adtsan` flow before sharing. Evidence: `docs-src/devices/add-a-device.md`. Confidence: high.

### Install-slot and Windows-area facts

- Host: `tools/slot/mkslot.py` builds mode 1/2 install slots from a GPT dump, VGID, namespace identity and an inclusive LBA area. Apple entries are used entries that do not touch the area. Evidence: `tools/slot/mkslot.py`. Confidence: high.
- Host: `tools/slot/derive.py` refuses the window on VGID, geometry, namespace, disk-GUID, Apple-entry, straddling-partition, foreign-type, duplicate-GUID and duplicate-ESP mismatches. Evidence: `tools/slot/derive.py`. Confidence: high.
- Host: the Windows partition types recognized inside the window are ESP, MSR, Basic Data and WinRE. Evidence: `openboot/src/nvme_gpt_policy.c` and `tools/slot/derive.py`. Confidence: high.
- Host: OpenBoot's intended Setup model pre-creates all four Windows partitions because the release GPT policy refuses partition-table writes. Evidence: `docs-src/users/windows-setup.md`. Confidence: high.
- Host: the synthetic tripwire layout uses ESP 260 MiB, MSR 16 MiB, Windows 40 GiB and WinRE 1 GiB. These are test values only, not production sizing. Evidence: `tools/vmtest/setup-tripwire/mkdisk.py`. Confidence: high.
- Host: WinRE attribute bits are not currently known to the tree and must come from a capture before final layout. Evidence: `docs-src/users/windows-setup.md` and `tools/vmtest/setup-tripwire/mkdisk.py`. Confidence: high.

### Aurora installer and newer macOS

- Host: Aurora explicitly supports `apple,j313` in its supported-model data. Evidence: `aurora-installer/macOS/scripts/supported-models.json`. Confidence: high.
- Host: for J313 on macOS 27.2 or later, Aurora selects macOS 27.2 build `26B123`, `UniversalMac_27.2_26B123_Restore.ipsw`, source size `25,595,669,503` bytes (25.6 GB decimal, about 23.8 GiB), manifest SHA-256 `0fbfae04175cde81ef36d273aa280d39ffe5a54eacba8494b45a59daca462510`, and stub allocation `5,999,951,872` bytes (6.0 GB decimal, about 5.6 GiB). Evidence: `NativeInspectionPolicySource.swift` and `NativeStartupFirmwareTests.swift`. Confidence: high.
- Host: the restore-image source size is not permanent storage use and does not imply a whole-image local download. Aurora uses bounded/authenticated range reads, but it still requires temporary macOS staging for cache windows, encrypted-member decoding and headroom. Evidence: `aurora-installer` `NativeStubStagingSpace.swift` and `macOS/docs/native-stub-files.md`. Confidence: high.
- Host: the exact temporary staging requirement for the pinned 27.2 `26B123` image is not yet measured. Aurora documents roughly 10.2 GB for some macOS 26.6/26.6.2 images, but that is not evidence for 27.2. Evidence: `macOS/docs/native-stub-files.md`; confidence high that measurement is required, unknown for the value itself.
- Host: Microsoft states a Windows 11 requirement of a 64 GB-or-larger storage device. That is not identical to a mandatory 64 GB Windows partition. Smaller internal partitions may be possible experimentally but are update-fragile. Evidence: Microsoft Windows 11 requirements documentation. Confidence: high.
- Host: Aurora constructs a real APFS startup group with System/Data sharing a volume-group UUID plus Preboot/Recovery roles, rather than using a hollow partition. Evidence: `NativeStubVolumes.swift`. Confidence: high.
- Host: Aurora populates the stub from pinned Apple restore-image contents rather than cloning the running macOS with `asr`. Evidence: `NativeStubFilePlan.swift`, `NativeStubFiles.swift`, `macOS/docs/native-stub-files.md`. Confidence: high.
- Host: Aurora copies owner recovery metadata into the stub so Recovery authentication belongs to the machine owner. Evidence: `NativeStubFiles.swift` and related docs. Confidence: high.
- Host: paired 1TR is mandatory. A one-shot or non-default startup selection can still open the default volume group's 1TR, causing pairing failure. Aurora therefore temporarily makes the target the default for enrollment and restores/records the prior default. Evidence: `macOS/Recovery/README.md` and `RecoveryActions.swift`. Confidence: high.
- Host: Aurora's recovery flow treats pairing error 17 as wrong/non-default Recovery, blesses the target, retries once and restores the old default on failure. Evidence: `macOS/Recovery/Sources/RecoveryActions.swift`. Confidence: high.
- Host: for M1-M3 Aurora uses an unpadded boot object without compression; M4+ uses a padded/compressed path. This is comparison evidence, not a decision for OpenBoot. Evidence: `macOS/Recovery/Sources/BootSelection.swift` and `aura/docs/macho-boot-object.md`. Confidence: high.

### Mu/Aura/Glass references

- Host: Mu contains a `MacBookAirMid2020Pkg` J313 platform package and `t8103-j313.dts`, but `Platform/Features.py` says M1-era packages build while Windows feature work is off. Evidence: `mu/Platform/MacBookAirMid2020Pkg/`, `mu/Silicon/Apple/AppleSiliconPkg/DeviceTree/t8103-j313.dts`, `mu/Platform/Features.py`. Confidence: high.
- Host: Mu's J313 build includes T810X ACPI/memory/platform pieces and J313-specific tables, but hardcoded values must be verified rather than inherited as facts. Evidence: `mu/Platform/MacBookAirMid2020Pkg/MacBookAirMid2020.dsc` and `mu/Docs/PLATFORMS.md`. Confidence: high.
- Host: Aura contains low-level T8103 references in CPU, power, display, interrupt, PCIe/NVMe, DART and GPU code. Evidence: `aura/src` and `aura/rust/src/gpu/hw/t8103.rs`. Confidence: high.
- Host: Aura's Windows path is an experimental profile-driven launcher, not a consumer installer, and its baseline often disables USB pending validated ownership handoff. Evidence: `aura/docs/windows-boot.md`, `aura/docs/windows-launcher.md`, `mu/Docs/windows-no-usb.md`. Confidence: high.
- Host: Glass `AppleNvme` explicitly models T8103-and-later ANS2/ANS3 linear tag-indexed queues, Apple NVMMU TCBs and platform-specific SART behavior; physical crash/write qualification remains a separate boundary. Evidence: `Glass/drivers/AppleNvme/README.md`. Confidence: high.
- Host: Glass `AppleAic` has AIC1/vGIC contract cores and describes AIC1 as the T8103 register/target/event/Fast-IPI/EOI model. Evidence: `Glass/drivers/AppleAic/README.md`. Confidence: high.
- Host: Glass `AppleSpiHid`/`AppleSpi3Diag` implement Apple SPI keyboard/trackpad architecture, but documented hardware proof is from other boards, not J313. Evidence: those READMEs. Confidence: high.
- Host: Glass `AppleUsbDwc3` is explicitly a scaffold, not a working USB controller driver. Evidence: `Glass/drivers/AppleUsbDwc3/README.md`. Confidence: high.
- Host: Glass `AppleDcp`/`AppleDisplay` provide useful display architecture, but target evidence is primarily for other boards. Evidence: those READMEs. Confidence: high.

### Target machine and project state

- Hardware: the target machine reports `MacBookAir10,1`, Apple M1, 8 GiB RAM. Confidence: high, but exact board/chip values still need ADT evidence.
- Hardware: the target machine reports macOS 27.3 build 26C60. Confidence: high.
- Hardware: initial free-space observation was about 53 GB, but the exact unit and measurement source are uncertain. Confidence: low; it was point-in-time and must be remeasured with one unit convention.
- Host: no Windows ARM64 ISO has been verified in this workflow. Confidence: high.
- Host: no OpenBoot J313 code, descriptor, installer, disk mutation, boot-policy change or hardware run exists yet. Confidence: high.

## Evidence still needed

- Private raw J313 ADT and sanitized derivative.
- Exact `/chosen` chip id, board id and memory-layout values.
- Exact boot firmware and paired Recovery versions.
- Current GPT/APFS inventory and free extents.
- Debug-transport evidence.
- T8103 display/input/USB/ANS behavior on this machine.
- Windows ARM64 ISO hash and content inventory.
- Exact WinRE GPT attribute bits.
- Read-only and write-refusal hardware evidence.
