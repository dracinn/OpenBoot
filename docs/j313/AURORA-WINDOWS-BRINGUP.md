# Aurora Windows-boot evidence for J313 and what it means for OpenBoot

Date: 2026-12-10/11. This file is a no-context research handoff. It compares the current OpenBoot J313 plan against the newest public Aurora-family Windows-boot work.

## 1. Reference state inspected

The local reference repositories were fetched and fast-forwarded cleanly before this analysis:

- `aura` `197514fb` — `unified-windows`, merge of T8103 software Virtual-EL2 work;
- `mu` `0737ce6` — `unified-windows`, Aurora CSM and T8103 ACPI updates;
- `Glass` `4b34f849` — `unified-windows`, Windows drivers including T8103/AIC1 and Broadcom Wi-Fi work;
- `aurora-installer` `7701cf9` — `main`, installer-side boot-hold fix.

These are reference implementations, not code to copy blindly. Licensing, provenance and architecture must be checked per file before reuse.

## 2. Central finding

Windows on the exact J313/T8103 target is no longer merely theoretical. The Aurora-family commits record live hardware validation on a MacBook Air M1 (`MacBookAir10,1`, J313/T8103):

- Windows 11 Pro ARM64 booted on J313;
- eight-core SMP worked;
- internal NVMe storage, SPI3 keyboard/trackpad, USB-C xHCI, SMC/battery/sensors, CPU frequency and Broadcom BCM4378 Wi-Fi are described as active in the current Glass support matrix;
- native AIC1 passthrough through `HalExtAppleInterruptController` is implemented for T8103;
- software Virtual-EL2 (`SW-vEL2`) was added for ARMv8.4 T8103 despite the lack of hardware `FEAT_NV2`;
- the commit evidence says Hyper-V and WSL2 ran on J313 under Windows 11 Pro `26200.8037`, with all Apple drivers running under Hyper-V and bare-metal native-AIC parity when nested EL2 was disabled.

This does not mean OpenBoot can boot Windows. It means the hardware path is possible and there is now a working oracle for exact device initialization, ACPI contracts and Windows driver behavior.

## 3. Important version mismatch

The Aurora live validation currently centers on Windows `26200.8037` and, for some resolver evidence, `26200.9168`.

The OpenBoot/UUP artifact built in this workspace is newer:

```text
Windows 11 26H1 ARM64 build 28000.3779
SHA-256 019acea27e705d8c075b6ef32680dbc9a370f07a38a3b8f2c2bd2c8ab18270f7
```

Glass/AicHal uses a dynamic `ntoskrnl` resolver because interrupt-controller handoff depends on kernel internals. The resolver is designed to be build-tolerant, but the documented acceptance evidence is for 26200-series kernels, not 28000-series kernels. Therefore:

1. do not assume the current 28000.3779 ISO is compatible with the T8103 native-AIC driver path;
2. before hardware Windows boot, run the Glass/AicHal resolver tests or equivalent inspection against the exact 28000.3779 `ntoskrnl.exe` image;
3. consider retaining a known-compatible 26200.8037 image as a hardware bring-up control while treating 28000.3779 as the forward target.

This is now a first-order compatibility gate, not a minor detail.

## 4. Architectural difference: OpenBoot vGIC versus Aurora native AIC1

OpenBoot's existing Windows interrupt architecture is a firmware-side virtual GICv3 in EL2. That design exists because stock Windows ARM64 expects a GIC-like interrupt controller and Apple silicon exposes AIC instead. OpenBoot's notes correctly say that publishing AIC MMIO as if it were a GIC is forbidden.

Aurora/Glass now demonstrates a different strategy:

- Aura initially exposes a carrier/virtual GIC environment suitable for boot;
- Windows loads `HalExtAppleInterruptController` (`AicHal`);
- the HAL extension patches/hooks Windows kernel interrupt-registration internals using pinned or dynamically resolved kernel symbols;
- ownership transitions to native Apple AIC1;
- T8103 hardware lines and MSI banks are then driven directly.

This is not a Microsoft-supported plug-in interrupt-controller model. It is a kernel-layout-dependent compatibility hack with fail-closed dynamic resolution. It nevertheless has exact-hardware evidence. OpenBoot must therefore stop treating “custom AIC driver” as impossible and instead frame the real decision accurately:

| Path | Strength | Cost/risk |
|---|---|---|
| OpenBoot virtual GICv3 in EL2 | no Windows kernel patching; architecturally cleaner; reusable across Windows builds | complex emulation, traps/performance cost, AIC1 backend/timer/IPI semantics still unproven on J313 |
| Aurora-style native AIC1 + AicHal | exact-hardware validated, lower overhead, direct MSI/device lines, existing driver ecosystem | depends on Windows kernel internals, resolver compatibility gates, driver deployment/signing, less architecturally clean |
| Hybrid | boot/install through vGIC, optionally hand off to native AIC after validation | highest implementation complexity but possibly best migration path |

No decision should be made before a focused compare against OpenBoot's existing `openboot/src/vgic.c`, `el2_vgic.c`, ACPI MADT/GTDT/CSRT design and Windows driver packaging. The first field-by-field result of that compare is in `AIC1-BACKEND-AUDIT.md`.

## 5. Exact Aura/Mu/Glass facts relevant to OpenBoot bring-up

### T8103 board preparation

Aura's `src/hv/windows/hv.c` now contains a concrete J313 board-preparation sequence. Important elements include:

- initialize CPU frequency control;
- power UART, GPIO, `nub-gpio`, SPI3, FPWM and I2C0;
- use SMC to power the BCM4378 wireless rail and then shut down the host SMC session cleanly;
- initialize the PCIe root complex for the BCM4378 bridge:
  - root-complex clock/reset;
  - REFCLK requests;
  - PERST# GPIO sequencing;
  - LTSSM start/link polling;
  - RID-to-SID mapping;
  - MSI address/base/config;
  - DART bypass/ownership decisions for the Wi-Fi/Bluetooth path;
- wake CD3217 USB-C PD controllers into an active state so ports source VBUS;
- attempt direct native 32-bit BGRA DCP scanout so Windows can use the framebuffer without a 30 bpp software shadow.

This is exactly the kind of hardware sequencing OpenBoot needs for J313, but every register write must be treated as evidence to validate, not as automatically correct for OpenBoot's ownership model.

### Native AIC1 and MSI contract

Recent Aura/Mu/Glass work establishes these J313 facts:

- T8103 AIC1 has 896 IRQs and eight CPU targets in the published contract;
- Mu publishes a 216-byte AIC1 CSRT for bare-metal native-AIC mode;
- timer ACPI uses standard architectural GTDT PPIs in that mode;
- T8103 PCIe uses an MSI bank `[704, 736)` with doorbell `0xfffff000` for native AIC mode;
- carrier sizing avoids overlap by treating the carrier as 672 lines plus MSI/high tail regions;
- AIC1 target CPUs must be resolved through MPIDR matching rather than assuming logical CPU index equals hardware target bit;
- non-FEAT_ECV T8103 timers require re-arm/reflection care on EOI.

OpenBoot's current vGIC notes were written around AIC3/M5-era assumptions such as a much larger IRQ-per-die model. They cannot be applied to AIC1 without a porting audit.

### Software Virtual-EL2

T8103 lacks hardware `FEAT_NV2`, but Aura added software Virtual-EL2. The implementation lazily shadows and rewrites sensitive instruction pages so Windows Hyper-V/WSL2 can run while preserving bare-metal native-AIC mode when nested virtualization is disabled.

This is not required for the first Windows installation boot. It is a later feature gate if OpenBoot wants Hyper-V/WSL2 parity. It is large, subtle machinery and should not be coupled to the first no-write/diagnostic boot milestone.

### Mu/ACPI contract

Mu's J313 work now includes:

- AIC1 CSRT publication in bare-metal mode;
- GICv2m MADT frame for Hyper-V/GICv3 mode;
- automatic stripping of GICv2m/CSRT depending on mode;
- standard timer PPIs;
- PMU PPI 23;
- MSI-only PCI0 rather than legacy INTx `_PRT` entries;
- firmware settings for virtualization mode.

This gives OpenBoot a concrete example of mode-dependent ACPI publication. OpenBoot should not publish one static interrupt contract if it supports both vGIC and native-AIC modes.

## 6. What this changes in the OpenBoot plan

The previous plan remains correct in order: no-write diagnostic boot, debug transport, memory/EL2/CPU evidence, display/input, read-only storage, UEFI, then Windows. The Aurora evidence changes the technical priorities inside that plan.

### New immediate research gates

1. **Interrupt-architecture decision gate.** Compare OpenBoot vGIC against Aurora native AIC1/AicHal for T8103 before writing more J313 interrupt code.
2. **Windows-kernel compatibility gate.** Test the exact 28000.3779 kernel against the Glass dynamic resolver, or choose a validated 26200 control image for first hardware boot.
3. **J313 board-power sequencing gate.** Port/validate the minimal PMU/SMC/PCIe/SPI/DCP initialization order needed for a diagnostic boot, using Aura as the oracle.
4. **Mode-dependent ACPI gate.** Decide whether OpenBoot will publish vGIC, native AIC CSRT, or a mode-dependent pair.
5. **Parallel oracle boot gate.** Consider using Aura/Mu/Glass as a controlled reference boot on the same machine before OpenBoot Windows attempts, strictly as evidence gathering and only with explicit approval because it involves boot enrollment/reboot.

### What not to do

- Do not copy Aura's board preparation blindly into OpenBoot.
- Do not assume the 28000.3779 ISO works with 26200-validated driver hooks.
- Do not implement SW-vEL2 before basic OpenBoot J313 boot evidence exists.
- Do not treat the Glass support matrix as proof OpenBoot has those capabilities.
- Do not skip the no-write/storage-safety milestones merely because Aura can boot Windows.

## 7. Recommended revised hardware bring-up sequence

1. Finish host-build correctness on macOS, including the no-write checker portability bug.
2. Produce a reproducible no-write OpenBoot artifact.
3. Establish OBLink or equivalent debug logging.
4. First diagnostic boot: memory, CPU, EL2 exceptions, timer and clean reset only.
5. Validate AIC1 read-only identity: base address, CAP/MAXNUMIRQ, per-die/IRQ sizing, CPU target mapping and timer/Fast-IPI evidence.
6. Validate PMU/SMC power sequencing needed for display/input.
7. Validate DCP framebuffer and SPI3 keyboard/trackpad.
8. Validate USB-C/CD3217/DWC3 carefully, because input and external media depend on it.
9. Validate ANS/NVMe read-only identity and GPT reads.
10. Boot UEFI and the verified Windows ISO as a diagnostic only after the previous evidence exists.
11. Decide vGIC versus native AIC1/AicHal before attempting actual Windows kernel handoff.
12. Only then consider installation/write-window work.

## 8. Immediate documentation/tasks impact

This file should be linked from the J313 handoff. The task list needs explicit new work items for:

- interrupt architecture decision;
- 28000.3779 kernel-resolver compatibility;
- T8103 board-power sequencing audit;
- Aura oracle-boot evaluation;
- SW-vEL2 deferred research.

Until those exist, later sessions may mistakenly treat the ISO completion as the next direct step toward installation. It is not. The next OpenBoot step is still controlled hardware evidence.
