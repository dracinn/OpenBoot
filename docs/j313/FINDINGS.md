# J313 bring-up findings log

Newest first. Every entry names evidence and confidence. `Host` means source, static inspection or host-test evidence only. `Hardware` means observed on a physical machine. Do not upgrade a host finding to hardware support.


## 2026-12-11 — AIC1 backend static audit

- Host: OpenBoot's low-level AIC1 register constants mostly match the Glass T8103 contract, including event/IPI/target/software/mask bank offsets. Evidence: `AIC1-BACKEND-AUDIT.md`. Confidence: high as static source comparison; no hardware validation.
- Host: OpenBoot's production vGIC backend currently uses stub global-enable and routing callbacks, and its mask path is limited to explicitly registered forwarding rows. Evidence: `openboot/src/el2_vgic.c` and `AIC1-BACKEND-AUDIT.md`. Confidence: high. Consequence: the existing vGIC cannot simply be pointed at J313 AIC1.
- Host: the OpenBoot forwarding helpers use a newer-AIC global configuration offset `0x14`, while the Glass AIC1 contract validates `0x10`. Evidence: `openboot/src/usbpt_irq.h`, `Glass/drivers/AppleAic/aic1_platform.c` and `AIC1-BACKEND-AUDIT.md`. Confidence: high as source mismatch; hardware meaning must be validated before any write.

## 2026-12-11 — Aurora exact-target Windows-boot evidence

- Host: public Aurora-family `unified-windows` branches now contain exact J313/T8103 Windows-boot work, including native AIC1 handoff, T8103 board preparation, MSI/PCIe sequencing, USB-C handoff profiles and software Virtual-EL2. Evidence: `aura` `197514fb`, `mu` `0737ce6`, `Glass` `4b34f849` and their commit messages. Confidence: high that the code/claims exist; the validation belongs to Aurora, not OpenBoot.
- Host: Aura commit evidence reports live J313 Windows 11 Pro `26200.8037` validation with Hyper-V/WSL2 under software Virtual-EL2 and bare-metal native-AIC parity when nested EL2 is disabled. Evidence: commit `c80a9bad` in `aura`. Confidence: high as upstream evidence; not independently reproduced here.
- Host: Glass uses dynamic `ntoskrnl` resolution for AicHal because the native-AIC handoff patches kernel interrupt-registration internals. Documented resolver acceptance covers 26200-series kernels, not the newly built 28000.3779 ISO. Evidence: `Glass/docs/native-aic-kernel-resolution.md`. Confidence: high. Consequence: 28000.3779 compatibility is an explicit pre-hardware gate.
- Host: detailed comparison and revised bring-up gates are recorded in `AURORA-WINDOWS-BRINGUP.md`. Confidence: high as analysis, not hardware evidence.





## 2026-12-10 — Diagnostic profile control-channel hardening

- Host: the first diagnostic implementation still left two control-channel escape paths: the legacy uartproxy memory/call/boot interface during the hold and OBLink PUSH frames after the debug core started. Both are being closed before the diagnostic artifact is treated as a valid experiment candidate: diagnostic uartproxy requests are refused wholesale, `OB_DIAG_BOOT` removes the PUSH capability and the push window operation returns no window. Evidence: source inspection plus `tests/dbg_host/test_oblink_diag.c` and `tests/dbg_host/check_diag_boot.sh`. Confidence: high as host/source evidence.
- Host: the diagnostic profile now also requires `OB_HOLD_PLAIN=1`, `OB_HPM_ARM=0`, `OB_HPM_ROLEFIX=0`, `NATIVE_KIS=0`, `DBG_GADGET=1` and `OB_WDT_ARM=0`; incompatible combinations fail at make time. Evidence: `openboot/Makefile` dry-run refusal checks. Confidence: high.

## 2026-12-10 — Initial diagnostic profile implemented

- Host: `OB_DIAG_BOOT=1` builds a no-write diagnostic object that stops after hold/debug-core preparation and enters a restricted monitor loop. The Makefile refuses release/write-capable diagnostic profiles. Evidence: `openboot/Makefile`, `openboot/src/main.c`, `openboot/src/dbg/diag_policy.c`, `tests/dbg_host/check_diag_boot.sh`. Confidence: high as host/source evidence; not hardware-tested.
- Host: focused diagnostic policy tests passed 4/4; `check_diag_boot: ok`; the diagnostic artifact linked with `check_nvme_nowrite: PASS`, `check_image_layout: PASS` and `check_el2_xn_image: PASS`. Evidence: local build/test output. Confidence: high for host validation only.
- Host: `build/test_mon` remains blocked by pre-existing macOS `%lu`/`u64` format portability errors in `dbg_mon.c`; this is not caused by the diagnostic patch. Confidence: high.

## 2026-12-10 — Minimal diagnostic-image scope defined

- Host: the first J313 object must stop after memory/ADT/exception/watchdog/PMGR/hpm0-read/`usb-drd0`/OBLink-hold/monitor startup. NVMe/ANS, UEFI launch, boot-policy execution, HPM writes, native KIS, display power control, USB host/xHCI, PCIe/Wi-Fi, GPU, SEP, cpufreq changes, push and sideload are outside D0. Evidence: `MINIMAL-DIAGNOSTIC.md`. Confidence: high as a safety design; implementation absent.
- Host: the existing generic artifact is not suitable as the first hardware object because its broad startup path proceeds through display, firmware staging, SEP, UI, USB host and menu logic without a J313 diagnostic ordering guard. Evidence: `MINIMAL-DIAGNOSTIC.md` and `openboot/src/main.c`. Confidence: high.

## 2026-12-10 — J313 debug-transport evaluation

- Host: the reconstructed J313 fixture contains the full first OBLink chain: `hpm0` (`usbc,cd3217`), `usb-drd0` (`usb-drd,t8103`), `atc-phy0` (`atc-phy,t8103`), `dart-usb0` (`dart,t8020`) and `mapper-usb0`. Evidence: direct parsed inspection recorded in `DEBUG-TRANSPORT.md`. Confidence: high as fixture evidence; raw ADT confirmation remains pending.
- Host: public Mu/Linux device-tree evidence labels `hpm0`/`typec0` as the left-back USB-C port and Aura treats `hpm0` as the DFU/debug port. Evidence: `t8103-j313.dts`, `t8103-jxxx.dtsi` and Aura source. Confidence: high as reference evidence, not hardware proof.
- Host: plain-USB OBLink on `usb-drd0` is the selected first transport. The first experiment forbids VDM/debugusb routing, HPM arming, HPM role-fix writes, image push and sideload. Evidence: `DEBUG-TRANSPORT.md`. Confidence: high as a design decision; no hardware validation yet.
- Host: the OBLink fake-device host suite passed: 73 tests. Evidence: `python3 -m pytest -q tests/oblink_host`. Confidence: high for host protocol/tooling only.

## 2026-12-10 — macOS no-write host build repaired

- Host: the macOS no-write build failure was reproduced exactly. `llvm-nm` and `llvm-objdump` were installed under Homebrew's LLVM prefix but were not on the default `PATH`; after adding that prefix, the linked ELF was deleted because `wc -l` emitted leading whitespace and the checker compared the string `       1` with `1`. Evidence: failing build log and `tests/dbg_host/check_nvme_nowrite.sh`. Confidence: high.
- Host: the checker fix is intentionally narrow: the two exact string counts in rule 2 are evaluated as shell arithmetic before comparison. The exact-once requirement, self-tests, opcode rules, write-symbol rules, doorbell rules and write-latch rules are unchanged. Evidence: the diff to `tests/dbg_host/check_nvme_nowrite.sh`. Confidence: high.
- Host: with the documented Python virtual environment, Homebrew LLVM tools and the installed Rust stable toolchain on `PATH`, the no-write boot-object build completed. The direct gate result was `check_nvme_nowrite: PASS (13 objects, 688 sections walked)` after `self-test: 11/11 fail as expected`; image-layout and EL2 XN gates also passed. Evidence: host build log. Confidence: high.
- Host: a forced full rebuild (`make -B`) produced byte-identical outputs in the same pre-commit tree, proving that the build inputs were deterministic on this host. After the checker fix was committed as `de2143b`, the canonical committed-source rebuild embedded build tag `de2143b` and produced `openboot/build/openboot.bin` SHA-256 `0f423b5434c54ab78bb396c292fbd7fadf14ffe071cbf7c21037ae553fddcb99` and `openboot/build/openboot-raw.elf` SHA-256 `a3c11e0ae00e217aae5cc5feeafa4f737d7687f27399a6238ec141fe6573d5d1`. Evidence: consecutive `shasum -a 256` measurements and the canonical build log. Confidence: high for this host artifact.
- Host: the macOS host artifacts are generic no-write OpenBoot outputs, not a J313-specific diagnostic image and not hardware evidence. Evidence: build command and artifact inspection. Confidence: high.
- Host: the full `tests/dbg_host` suite still does not build cleanly on this macOS host for unrelated pre-existing portability reasons, including missing `MAP_FIXED_NOREPLACE`, the macOS secure `snprintf` macro conflicting with OpenBoot's declaration, and `%lu`/`u64` format-type mismatches. Evidence: host-test build log. Confidence: high; not caused by the no-write checker fix.


## 2026-12-10 — Windows 11 26H1 ARM64 media artifact

- Host: the patched winiso/ARM64 WinPE-helper pipeline completed fetch, prepare, service, finalize and ISO stages for Windows 11 26H1 build `28000.3779`, ARM64, en-US, Home/Pro. Evidence: `windows-arm64/winiso-26h1.log` and build `state.json` in the external workspace. Confidence: high for pipeline completion.
- Host: final ISO path is `'+iso+'`; observed size is about 10.0 GiB; SHA-256 is `'+sha+'`. Evidence: host filesystem and `shasum -a 256`. Confidence: high.
- Host: read-only ISO inspection found `efi/boot/bootaa64.efi`, `sources/boot.wim` and `sources/install.wim`. Evidence: mounted ISO inspection. Confidence: high.
- Host: `install.wim` contains exactly two relevant ARM64 en-US images: index 1 Windows 11 Home/Core and index 2 Windows 11 Pro/Professional, both build `28000`, service-pack build `3779`. Evidence: `wimlib-imagex info`. Confidence: high.
- Host: `boot.wim` contains ARM64 Windows PE and Windows Setup images, both build `28000`, service-pack build `3779`; boot index is 2. Evidence: `wimlib-imagex info`. Confidence: high.
- Host: the successful servicing run required an 8 GiB WinPE pagefile on the scratch volume. Without it, LCU integration failed with `0x8007000e` / error 14 after SSU and .NET integration had succeeded. Evidence: helper `run.log`, `DismLCU.log`, subsequent successful retry. Confidence: high.
- Host: a finalize-stage `ctx` parameter bug in the Python reference caused one post-servicing `NameError`; servicing was already complete, and rerunning with the fixed code completed finalize/ISO. Evidence: traceback and successful resumed log. Confidence: high.
- Host: no QEMU boot test, hardware boot test, Windows Setup run or installation has been performed with this ISO. Confidence: high.

## 2026-12-10 — read-only host and ADT evidence

- Hardware: macOS reports MacBookAir10,1, Apple M1, 8 cores (4 performance/4 efficiency), 8 GiB RAM, macOS 27.3 build 26C60, system firmware `20457.61.4`, SIP enabled. Evidence: read-only `sw_vers`, `sysctl`, `system_profiler` output. Confidence: high.
- Hardware: live IODeviceTree `/chosen` evidence gives chip id `0x8103`, board id `0x26`, DRAM base `0x800000000` and DRAM size `0x200000000` (8 GiB). Evidence: read-only `ioreg -a -l -w0 -p IODeviceTree` capture. Confidence: high for these values.
- Hardware: internal disk0 is 251.0 GB with a 524.3 MB Apple_APFS_ISC partition, a 185.0 GB main APFS physical store, about 60.1 GB unallocated, then a 5.4 GB Apple_APFS_Recovery partition. Evidence: read-only `diskutil list`. Confidence: high for decimal GB layout; exact LBA geometry still unknown.
- Hardware: the main APFS container has `49,295,327,232` bytes unallocated (49.3 GB decimal, about 45.9 GiB); root/Data report 49 GB decimal / 46 GiB available. Evidence: read-only `diskutil apfs list` and `df -H/-h`. Confidence: high point-in-time.
- Host: the mounted Recovery boot object contains a `devicetree.img4` whose IM4P tag is `dtre` and whose payload parses as an ADT-shaped tree. Evidence: local extraction using public IMG4 parsing logic; hashes retained privately. Confidence: high.
- Host: that Recovery device-tree payload is a static signed template, not sufficient live descriptor evidence: `/chosen/chip-id`, `/chosen/board-id`, DRAM sizing and per-unit fields are zeroed. Evidence: private parsed inspection; values not committed. Confidence: high.
- Host: a private proof-of-concept reconstructed an ADT-shaped semantic tree from the live IORegistry capture. It preserves byte-valued properties, omits IORegistry metadata and obvious driver-inserted leaves, and is not a byte-for-byte raw ADT. Evidence: private reconstruction script and hash log. Confidence: high about provenance, limited about completeness.
- Host: the reconstructed tree passed `tools/adtsan` sanitize, verify, check and audit after a reviewed benign-collision list. No raw tree, serial, key, MAC, nonce or per-unit value was committed. Evidence: adtsan command results. Confidence: high within the allowlist model.
- Host: OpenBoot's host analyzer accepts the sanitized reconstructed fixture: chip `0x8103`, board `0x26`, `needed blocks: OK`; summary `known 35, version-mismatch 3, no driver 180 (dropped 90)`. Evidence: `tests/dbg_host/build/devanalyze`. Confidence: high as static analysis only; no hardware works because of this.
- Host: analyzer rows confirm J313 boot-relevant hardware including `sart-ans`, `usb-drd,t8103`, SPI3 HID, BCM4378 PCIe wireless/Bluetooth, APCIE/PCIeC blocks and T8103 display/USB-C plumbing. Evidence: generated `devices/t8103/j313/analysis.txt`. Confidence: high for device-tree presence only.
- Host: `openboot/src/types.h` did not compile for host tools on macOS because its typedefs conflicted with platform `uintptr_t`, `ptrdiff_t` and `ssize_t` types. Evidence: host compiler errors; fixed with compiler platform typedefs after owner approval. Confidence: high.
- Host: OpenBoot host shell scripts currently have path-with-spaces portability problems. Evidence: `check_devanalyze.sh` fails when the repository is reached through a path containing spaces. Confidence: high; no fix yet.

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
