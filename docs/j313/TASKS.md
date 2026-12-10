# J313/T8103 task breakdown

Stable IDs for cross-referencing in commits, findings and experiment entries. Status values: `not started`, `research`, `in progress`, `blocked`, `host-tested`, `hardware-tested`, `done`.

Do not silently change the meaning of an ID. If a task is replaced, mark it superseded and add a new row.

## M0 — evidence and inventory

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-001 | Research an entitled raw-ADT capture method for J313 | — | research | OpenBoot has no supported unknown-Mac export path. |
| J3-002 | Capture private raw J313 ADT | J3-001, owner approval | not started | Raw output must stay outside git. |
| J3-003 | Sanitize, verify, check and audit ADT | J3-002 | research | Provisional IORegistry reconstruction passed adtsan; true raw ADT still pending. |
| J3-004 | Write initial `devices/t8103/j313.toml` | J3-003 | host-tested | Experimental descriptor exists using live chip `0x8103` and board `0x26`; no hardware support claimed. |
| J3-005 | Produce analyzer fixture `analysis.txt` | J3-003, J3-004 | host-tested | Fixture exists and passes fixture check; provenance is IORegistry reconstruction, not raw ADT. |
| J3-006 | Inventory host macOS/boot/Recovery/disk state | owner approval for commands | in progress | macOS/firmware/SIP/memory/APFS captured read-only; paired Recovery version and exact LBA geometry remain. |

## M1 — debuggable minimal OpenBoot boot

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-010 | Evaluate J313 debug transports | J3-005 | host-tested | `DEBUG-TRANSPORT.md` selects plain-USB OBLink on `usb-drd0`/left-back USB-C and forbids VDM/HPM writes in the first run; hardware proof pending. |
| J3-011 | Implement or adapt host log capture | J3-010 | research | OBLink host tooling exists and passed its fake-device suite; J313-specific capture/runbook still needed. |
| J3-012 | Implement/verify 8 GiB memory-layout derivation | J3-005 | not started | No hardcoded M5 layout. |
| J3-013 | Validate EL2 exception/MMU/cache foundation | J3-012 | not started | First hardware target is diagnostic logging. |
| J3-014 | Validate Firestorm/Icestorm CPU initialization | J3-013 | not started | Use ADT topology and existing T8103 fragments as references. |
| J3-015 | Validate SMP/CPU-start path | J3-014 | not started | All expected cores, clean shutdown. |
| J3-016 | Validate AIC1/timer/interrupt foundation | J3-013 | not started | Guest contract decision comes later. |
| J3-017 | Build no-write minimal diagnostic image | J3-012 through J3-016 host work | in progress | `OB_DIAG_BOOT` is implemented and host-built, with proxy/push paths closed; final clean post-commit artifact and experiment registration remain. |
| J3-080 | Restore macOS no-write host boot-object build | — | done | Canonical no-write `openboot.bin` at `de2143b` builds reproducibly, SHA-256 `0f423b5434c54ab78bb396c292fbd7fadf14ffe071cbf7c21037ae553fddcb99`; not a J313 diagnostic image and not hardware-tested. |
| J3-018 | Hardware boot experiment to menu/banner | J3-011, J3-017, explicit approval | not started | Must be pre-registered in `EXPERIMENTS.md`. |

## M2 — display and input

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-020 | Bring up internal display/framebuffer path | J3-018 | not started | DCP or safe boot framebuffer. |
| J3-021 | Bring up built-in SPI keyboard input | J3-018 | not started | Use Apple SPI-HID references; no MTP assumptions. |
| J3-022 | Bring up USB keyboard fallback | J3-025 | not started | Needed if SPI is not ready. |
| J3-023 | Hardware-verify menu navigation | J3-020 and J3-021 or J3-022 | not started | Record input path used. |
| J3-024 | Bring up trackpad as post-install task | J3-023 | not started | First relative proof, then Precision Touchpad. |

## M3 — USB and UEFI removable boot

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-025 | Port/validate T8103 DWC3/xHCI host path | J3-018 | not started | Includes PHY/ATC/Type-C/DART ownership. |
| J3-026 | Validate USB mass-storage reads | J3-025 | not started | Repeated reads and error behavior. |
| J3-027 | Correct UEFI memory/handoff for J313 | J3-018 | not started | Remove/parameterize M5 assumptions. |
| J3-028 | Boot a test UEFI application | J3-027 and J3-020/J3-022 | not started | Record memory map and device paths. |
| J3-029 | Boot Windows installation media far enough for evidence | J3-026, J3-028, ISO supplied | not started | Success means diagnostic evidence, not installation. |

## M4 — internal storage read-only

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-030 | Probe T8103 ANS controller/coprocessor identity | J3-018 | not started | Identification only, no disk writes. |
| J3-031 | Implement/readvalidate ANS2 read path | J3-030 | not started | Namespace/GPT reads match macOS. |
| J3-032 | Decide mediated versus native Windows storage architecture | J3-031 | research | Compare OpenBoot slot mediation with Glass `AppleNvme` model. |
| J3-033 | Expose read-only internal block device to UEFI | J3-031, J3-027 | not started | No write path in image. |
| J3-034 | Prove Windows storage driver in read-only configuration | J3-032, J3-033 | not started | Driver binding and read evidence only. |

## M5 — installer bootstrap and macOS stub

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-035 | Build host machine/disk/ISO inspector | — | research | Read-only; validates model, macOS, disk, ISO and free space. |
| J3-036 | Implement Windows ARM64 ISO verification | J3-035 | in progress | First 26H1 `28000.3779` ISO was manually metadata-verified, SHA-256 `019acea27e705d8c075b6ef32680dbc9a370f07a38a3b8f2c2bd2c8ab18270f7`; reusable verifier implementation and QEMU boot smoke test remain. |
| J3-070 | Document UUP website-parity options and downloader/app requirements | J3-036 | host-tested | Initial documentation in `UUP-BUILD-SYSTEM.md`; implementation not started. |
| J3-037 | Implement dry-run internal disk planner | J3-035 | not started | Emits exact plan and refusals; no mutation. |
| J3-038 | Implement Aurora-style 27.2 stub planner | J3-037 | research | Pinned 26B123 restore image; validate boot/Recovery floors. |
| J3-039 | Implement stub population/validation | J3-038 | not started | System/Data/Preboot/Recovery and owner metadata. |
| J3-040 | Document and rehearse paired-1TR enrollment procedure | J3-039 | not started | Includes rollback/default restoration. |
| J3-041 | Hardware-test no-write object enrollment | J3-017, J3-040, explicit approval | not started | Boot-policy operation; pre-register experiment. |
| J3-067 | Measure exact 27.2 `26B123` temporary staging requirement | J3-035 | research | Must be planner-derived; do not hardcode examples from other macOS versions. |
| J3-068 | Implement/test reproducible IORegistry-to-ADT evidence exporter | J3-006 | research | Current converter is a private proof-of-concept; output is semantic evidence, not raw ADT. |
| J3-069 | Replace provisional reconstructed fixture with raw runtime ADT | J3-002, J3-003 | not started | Preserve provenance and rerun analyzer/fixture checks. |

## M6 — write window and release object

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-042 | Implement exact GPT/Windows-area planner | J3-037 | not started | ESP/MSR/Basic Data/WinRE contiguous span. |
| J3-043 | Extend/validate `mkslot` workflow for J313 | J3-042 | not started | Host tests first; no compiled-in disk constants. |
| J3-044 | Hardware-prove out-of-window write refusal | J3-034, J3-043, explicit approval | not started | Positive and negative tests. |
| J3-045 | Build/fill release write-capable object | J3-044, explicit approval | blocked | Forbidden until read-only and refusal evidence exists. |
| J3-046 | Enroll release object in paired 1TR | J3-045, explicit approval | blocked | Requires owner authorization. |

## M7 — Windows installation

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-047 | Run QEMU Setup tripwire with supplied ISO | ISO supplied | not started | Host evidence only; tests no-GPT-write premise. |
| J3-048 | Prepare Windows installation media/driver kit | J3-032, ISO supplied | not started | Stock Setup plus reviewed drivers. |
| J3-049 | Perform internal Windows installation | J3-046, J3-047, J3-048, explicit approval | blocked | Only pre-created measured partitions. |
| J3-050 | Reach first Windows desktop | J3-049 | blocked | Requires interrupt, storage, keyboard and basic display. |
| J3-051 | Document first-boot driver installation and rollback | J3-050 | blocked | Include exact hashes and hardware evidence. |

## M8 — removal and recovery

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-055 | Design dry-run removal inventory | J3-037 | not started | Match recorded identifiers only. |
| J3-056 | Implement removal validation | J3-055 | not started | No name-based deletion. |
| J3-057 | Test rollback to macOS-only boot after enrollment | J3-041, explicit approval | not started | Must precede write-capable release use. |

## M9 — post-install hardware

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-060 | Precision Touchpad | J3-024, J3-050 | not started | Geometry, multitouch, sensitivity and feature reports. |
| J3-061 | CPU frequency/thermal/power stability | J3-050 | not started | Includes battery/SMC and thermal behavior. |
| J3-062 | Broadcom Wi-Fi firmware extraction and driver | J3-050 | not started | BCM4378-family; not M5 N1. |
| J3-063 | Broadcom Bluetooth firmware extraction and driver | J3-050 | not started | Separate firmware/provenance inventory. |
| J3-064 | Audio | J3-050 | not started | Large post-install subsystem. |
| J3-065 | G13 GPU acceleration | J3-050 | not started | New generation-specific Windows driver work. |
| J3-066 | Sleep/resume and power-button/lid behavior | J3-061 | not started | Must not compromise storage safety. |

## M10 — Aurora Windows parity gates

These tasks are research/design gates, not permission to bypass the required no-write hardware order.

| ID | Task | Depends on | Status | Evidence/notes |
|---|---|---|---|---|
| J3-071 | Audit exact J313 Aurora/Mu/Glass Windows-boot evidence | — | research | Initial audit documented in `AURORA-WINDOWS-BRINGUP.md`; upstream evidence is not independently reproduced. |
| J3-072 | Decide vGIC, native AIC1/AicHal, or hybrid Windows interrupt architecture | J3-016, J3-071 | research | Must precede further J313 interrupt-contract implementation; first backend audit is `AIC1-BACKEND-AUDIT.md`. |
| J3-073 | Validate Glass dynamic kernel resolver against exact `28000.3779` `ntoskrnl.exe` | ISO supplied, J3-071 | not started | 26200-series evidence does not establish 26H1 compatibility. |
| J3-074 | Audit T8103 board power/PCIe/SPI/DCP sequencing against OpenBoot ownership | J3-005, J3-071 | not started | Aura is an oracle; do not copy register writes blindly. |
| J3-075 | Evaluate controlled Aura/Mu/Glass oracle boot for comparison evidence | explicit owner approval | not started | Separate evidence experiment; not an OpenBoot install shortcut. |
| J3-076 | Design mode-dependent ACPI publication for vGIC/native-AIC modes | J3-027, J3-072 | not started | Mu demonstrates conditional CSRT/GICv2m/MADT behavior. |
