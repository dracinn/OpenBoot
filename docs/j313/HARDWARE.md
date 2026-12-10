# J313/T8103 hardware bring-up inventory

This is the complete hardware-facing work list for the internal Windows goal. Items are ordered by dependency, not by expected difficulty. Do not skip observability and read-only stages.

## 1. Device evidence, ADT and descriptor

Required outputs:

```text
devices/t8103/j313.toml
devices/t8103/j313/adt.bin
devices/t8103/j313/analysis.txt
```

Required facts:

- `/chosen` chip id and board id;
- DRAM base/size for the exact 8 GiB machine;
- CPU clusters, core types and maximum CPU count;
- interrupt-controller generation and topology;
- ANS/NVMe nodes, DART/SART relationships and interrupt lines;
- SPI input controller and GPIO interrupt relationships;
- USB/DWC3/ATC/Type-C nodes;
- DCP/display nodes and panel identity;
- Wi-Fi/Bluetooth device family evidence;
- power/clock/reset domains relevant to boot-critical devices.

OpenBoot currently documents no supported raw-ADT export path for an unknown Mac. Research an entitled capture method, capture privately, then use `tools/adtsan` to sanitize, verify, check and audit before anything enters the repository. Public Mu/Asahi device trees are cross-checks, not replacements for the live ADT.

Acceptance gate: devgen and fixture checks pass, and every hardware value can be traced to evidence or is explicitly marked unknown.

## 2. Debug and observability

Required before risky EL2 or storage experiments:

- reliable boot log transport;
- exception/panic capture;
- host-side log collection;
- artifact naming and hash recording;
- a known-good macOS rollback path;
- a documented way to interrupt or re-enter the boot menu if input works.

Candidate transports must be evaluated from evidence: UART/serial, USB debug interface, OBLink-style USB path, or another target-specific mechanism. Do not assume the M5 transport works on T8103.

Acceptance gate: a deliberate test exception or early-boot failure produces a complete host-side log without losing the machine or requiring blind reset.

## 3. Memory, EL2, CPU and execution foundation

Required:

- correct memory layout and carveout handling for 8 GiB J313;
- EL2 entry/exit, exception vector and fault reporting;
- correct cache and MMU behavior;
- M1 CPU initialization and Firestorm/Icestorm differences;
- CPU cluster power-up and per-core start;
- spin-table/PSCI or OpenBoot equivalent CPU-start contract;
- timer frequency and interrupt behavior;
- watchdog shutdown or safe ownership;
- clean reboot/power-off path;
- no accidental dependency on M5 GXF/SPTM/memory assumptions.

Expected public inventory to verify: 4 Firestorm performance cores and 4 Icestorm efficiency cores. Do not hardcode until the ADT/descriptor evidence is in place.

Acceptance gate: OpenBoot reaches a logged menu/banner, enumerates the expected CPUs and memory, survives repeated entry/exit tests and reboots cleanly.

## 4. AIC, timers and guest interrupt contract

T8103 uses AIC1-generation hardware, unlike newer multi-die or AIC2/AIC3 systems. Required decisions:

- whether Windows receives native AIC exposure through an AicHal-style contract or a virtualized GIC;
- exact physical-to-guest interrupt numbering;
- timer interrupt contract;
- IPI behavior across all CPUs;
- device interrupt ownership and shutdown before guest entry;
- ACPI CSRT/MADT/GTDT consistency with the actual implementation.

Glass contains host-tested AIC1/vGIC contract cores and a HAL-extension direction. Mu contains table examples. Neither removes the need for OpenBoot/J313 hardware validation.

Acceptance gate: all CPUs receive interrupts/IPIs correctly in a test guest, timer stability is demonstrated, and the published ACPI contract matches the implemented path.

## 5. Display

Required for installation:

- safe initial framebuffer or DCP scanout;
- correct internal-panel timing;
- drawing the OpenBoot menu;
- enough UEFI display support for boot manager and Windows Setup;
- clean ownership transition into Windows display drivers.

J313 uses Apple DCP/display hardware but not the M5 generation. Aura has T8103 display/ATC-related references; Glass has DCP and display-only driver architecture, mostly validated on other targets.

Acceptance gate: the OpenBoot menu is visible on the internal panel, a UEFI test application displays output, and Windows Setup/WinPE display evidence is recorded.

## 6. Keyboard and trackpad input

J313 uses the older Apple SPI input architecture, not the M5 MTP/DockChannel architecture.

Boot/install-critical:

- SPI controller initialization;
- GPIO readiness/interrupt behavior;
- Apple SPI-HID discovery;
- keyboard report decoding;
- UEFI keyboard input;
- Windows keyboard driver contract;
- external USB keyboard fallback.

Post-install:

- trackpad motion/click;
- multitouch/Precision Touchpad reports;
- correct sensitivity and gesture behavior;
- sleep/resume input recovery.

Glass `AppleSpiHid` and `AppleSpi3Diag` are important references. Their hardware evidence is from other boards and must not be presented as J313 proof.

Acceptance gate for installation: OpenBoot menu and Windows Setup can be navigated with the built-in keyboard or a proven USB fallback. Acceptance for daily use: simultaneous built-in keyboard and Precision Touchpad operation.

## 7. USB/xHCI and installation media

Required:

- T8103 DWC3/xHCI controller discovery;
- USB PHY/ATC/Type-C orientation and power sequencing;
- DART setup/isolation;
- host-mode operation;
- USB mass-storage reads;
- USB HID keyboard;
- hotplug behavior;
- controller quiesce/ownership transfer before guest handoff.

OpenBoot already has xHCI/USB mass-storage architecture, but its validated port is M5-oriented. Glass `AppleUsbDwc3` is only a scaffold and explicitly not a working controller driver. Aura provides lower-level references but its Windows baseline often disables USB.

Acceptance gate: UEFI enumerates a USB installer disk, reads files repeatedly, boots a test UEFI executable and boots Windows installation media far enough to prove input/display/storage enumeration.

## 8. ANS/NVMe storage

T8103 uses the Apple ANS2 generation family rather than the M5 storage generation. Required:

- ANS coprocessor start/stop and RTKit messaging;
- correct ASC register variant;
- NVMe queue format and tag model;
- Apple NVMMU/TCB and DART behavior;
- SART generation and memory protection;
- namespace identity (`NGUID`, `EUI-64` or proven absence);
- flush, reset and error behavior;
- interrupt or polling completion behavior;
- clean handoff to Windows;
- crash/power-loss behavior before production use.

Strict progression:

1. controller identification only;
2. coprocessor/RTKit start and shutdown without disk access;
3. namespace and GPT reads;
4. repeated read comparison against macOS-known data;
5. UEFI read-only block device;
6. Windows storage-driver proof, still read-only;
7. disposable write-window test;
8. mediated write window for the Windows partitions.

Glass `AppleNvme` is highly relevant because it explicitly models T8103-and-later ANS2/ANS3 linear tag-indexed queues and platform-specific SART behavior. It is still a Windows-driver reference, not proof of OpenBoot's EL2 mediator.

Acceptance gate for read-only: reads match macOS byte-for-byte, no write path exists in the image, and shutdown/reset does not hang the machine. Acceptance for writes: every out-of-window write and GPT write is refused in positive and negative hardware tests.

## 9. UEFI firmware handoff

Required:

- correct J313 memory map;
- firmware-volume placement or relocation;
- no M5-only physical addresses or handoff assumptions;
- correct boot-services allocation;
- correct runtime/ExitBootServices behavior;
- OpenBoot boot-policy integration;
- internal ESP selection;
- removable-media fallback;
- NVRAM/settings policy appropriate to the measured install.

Acceptance gate: a test UEFI application runs on J313, memory-map contents are recorded, and a Windows loader can be started from the intended device.

## 10. ACPI and Windows boot contract

Minimum boot-critical ACPI work:

- CPU topology and MADT/PPTT as required;
- GTDT/timer;
- interrupt controller/CSRT or vGIC model;
- storage device resources and interrupt numbering;
- input device resources;
- display/framebuffer or basic display contract;
- power/reset devices;
- PCIe/DART relationships where exposed.

Mu's `MacBookAirMid2020Pkg` and `T810XFamilyPkg` are valuable references. Treat hardcoded values as claims to verify, not as facts. ACPI is a Windows-facing contract: do not blindly translate the ADT into AML.

Acceptance gate: Windows enumerates the expected boot-critical devices with resources matching the implementation, and storage/input/display drivers bind for the right reason.

## 11. Windows boot-critical drivers

Required for first desktop:

1. interrupt/HAL path (`AicHal` or equivalent);
2. boot-start ANS/NVMe storage driver;
3. keyboard input driver;
4. basic display path;
5. enough platform power/reset support not to destabilize the machine.

OpenBoot's own driver layout is M5/N1/G17-oriented. J313 needs either target-specific variants or a reviewed reuse of portable cores. The choice between an OpenBoot `obans`-style mediator driver and a native ANS driver must be made explicitly after the storage architecture is chosen.

Not required for first desktop:

- accelerated GPU/WDDM;
- Wi-Fi/Bluetooth;
- audio;
- camera;
- advanced power management;
- Thunderbolt.

## 12. Firmware extraction

OpenBoot's current extractor is M5-oriented. J313 needs a new inventory, probably including:

- SPI keyboard/trackpad firmware or calibration if present;
- Broadcom BCM4378-family Wi-Fi firmware and board data;
- Broadcom Bluetooth firmware/OTP or calibration data;
- display/coprocessor firmware expectations if not already loaded by the Apple boot chain.

Firmware must come from the user's own macOS or restore image at install time. Never commit firmware or proprietary calibration data.

Acceptance gate: extractor output is hashed, provenance is recorded, and missing firmware fails closed with a clear message.

## 13. Power, thermal and platform stability

Post-first-boot but required for a useful system:

- CPU frequency and idle behavior;
- thermal sensors and limits;
- SMC/battery/charge status;
- power button and lid behavior;
- watchdog ownership;
- sleep/resume or an explicit unsupported statement;
- controlled shutdown/reboot.

These affect data safety and thermals. They are not optional polish for a production install, but they are not prerequisites for the first read-only boot.

## 14. Later hardware

Later milestones:

- Broadcom Wi-Fi and Bluetooth;
- audio;
- G13 GPU acceleration;
- ISP/camera;
- keyboard backlight;
- USB-C/Thunderbolt external display and PCIe;
- SD or other peripherals if present.

Each needs its own evidence, driver contract, firmware provenance and experiment ledger entries.
