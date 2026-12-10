# AIC1 backend audit: OpenBoot versus Glass/Aura

Date: 2026-12-11. Scope: static source comparison only. No hardware was run. This is the field-by-field audit recommended before choosing OpenBoot's J313 interrupt architecture.

Sources compared:

- OpenBoot `openboot/src/aic.c`, `aic_regs.h`, `vgic.c`, `vgic.h` and `el2_vgic.c`;
- Aura `src/aic.c`, `aic_regs.h`, `src/hv/windows/hv.c` and `src/hv/windows/hv_vgic.c`;
- Glass `drivers/AppleAic/aic1_*`, `aic_native*`, `drivers/AicHal/HalExtAppleInterruptController.c` and `docs/native-aic-kernel-resolution.md`.

## 1. Executive result

OpenBoot's low-level AIC1 register constants mostly match the Glass T8103 contract. The basic layout is not the main problem.

The large gaps are semantic and architectural:

1. OpenBoot's production vGIC backend currently uses stub routing and stub global-enable callbacks.
2. Its hardware mask path only handles vectors belonging to registered device-forwarding tables; it is not a generic AIC backend.
3. OpenBoot's global enable helper is hardcoded to the AIC3/T6050-era offset `0x14`; the Glass AIC1 contract uses `0x10`.
4. OpenBoot has no AIC1 explicit-target implementation, no target bitmap policy and no MPIDR-to-target validation.
5. OpenBoot does not model AIC1 hardware-state banks or ownership/deferral/replay lifecycle.
6. OpenBoot's timer/IPI design is virtual-first; Glass/AicHal has a native ownership transition with reflection and re-arm rules.
7. OpenBoot has no J313 PCIe MSI map; Aura/Glass use native AIC1 lines `[704, 736)` in bare-metal mode.

Therefore the correct next implementation step is not “wire the existing vGIC to AIC1”. The correct next step is a generation-specific AIC backend contract with explicit ownership semantics, host-tested before hardware use.

## 2. Field-by-field register comparison

| Field | OpenBoot AIC1/low-level | Glass/Aura T8103 contract | Verdict |
|---|---:|---:|---|
| controller base | read from ADT | `0x23b100000` fixture | compatible if raw ADT agrees; must validate |
| controller size | `0x8000` | `0x8000` | match |
| info register | `0x0004` | `0x0004` | match |
| global config | no AIC1 field in `aic_regs.h`; USB/vGIC helpers use `0x14` | `0x0010` | conflict; generation-specific abstraction required |
| WHOAMI | `0x2000` | not part of CSRT contract | harmless diagnostic only |
| EVENT/IACK | `0x2004` | `0x2004` | match |
| IPI send | `0x2008` | `0x2008` | match |
| IPI ack | `0x200c` | `0x200c` | match |
| IPI mask set | `0x2024` | `0x2024` | match |
| IPI mask clear | `0x2028` | `0x2028` | match |
| target CPU base | `0x3000` | `0x3000` | register offset match, implementation missing |
| software set | `0x4000` | `0x4000` | match |
| software clear | `0x4080` | `0x4080` | match |
| mask set | `0x4100` | `0x4100` | match |
| mask clear | `0x4180` | `0x4180` | match |
| hardware state | not modeled | `0x4200` | gap |
| max IRQ space | `AIC1_MAX_IRQ = 0x400` | `max_irq = 1024` | match |
| real IRQ count | read from `AIC_INFO[15:0]` | `nr_irq = 896` | compatible; runtime read must equal 896 |
| die count | fixed one die for AIC1 | one die fixture/contract | match in practice |
| event decode | die `[31:24]`, type `[23:16]`, irq `[15:0]` | same | match |
| flat IRQ decode | divides/mods by `max_irq` | identity for AIC1 | same result on one die, but OpenBoot should not use AIC2/3 die logic as an AIC1 contract |
| bank stride | not represented for AIC1 | `0x1280` | mostly irrelevant on one die, but contract omits it |

## 3. Backend implementation comparison

### 3.1 Global enable

OpenBoot's low-level AIC1 path does not expose a generation-correct global enable operation. The EL2 forwarding helpers currently use `USBPT_AIC_CONFIG_OFF 0x14`, which belongs to the newer AIC/T6050-oriented work. Glass's AIC1 contract says the global configuration register is at `0x10` and validates that offset.

Impact: using `0x14` on J313 would be an unproven write to the wrong contract. Any J313 implementation must make the global-enable operation generation-specific and must validate it by hardware evidence before relying on it.

### 3.2 Mask and unmask

OpenBoot's `aic_mask_irq()` and `aic_unmask_irq()` use the same bank layout as Glass and should compute the same addresses for valid AIC1 vectors on a single die.

However, the production vGIC callback `hw_mask()` only acts when the vector belongs to a registered USB/Thunderbolt/GPU forwarding row. Unknown vectors are ignored. That is correct for the current tightly-scoped forwarding design, but it means the vGIC backend is not a general-purpose interrupt backend.

Impact: enabling Windows SPIs does not automatically mean physical AIC lines will be managed correctly. Every device line needs an explicit ownership/forwarding row and a validated map from virtual INTID to physical AIC vector.

### 3.3 Routing

This is the largest concrete implementation gap.

OpenBoot's vGIC model calls a backend `route()` callback when the guest writes GICD IROUTER, but the production backend currently uses `stub_route`, which intentionally does nothing. The low-level `aic1` structure knows the target register base `0x3000`, but no J313 routing implementation uses it.

Glass treats AIC1 as having an explicit CPU target bitmap/indexing model, resolves targets through MPIDR topology, and validates target CPUs against present processors. AicHal additionally handles deferral when an interrupt arrives while its target CPU is at an inadmissible IRQL.

Impact: even if OpenBoot can mask/unmask AIC1 lines, correct SMP routing is not implemented. This must be solved before any meaningful Windows SMP test.

### 3.4 Hardware state and lifecycle

Glass models `HW_STATE` at `0x4200` and implements a detailed ownership lifecycle: active-event ownership, deferral, stale-token retirement, carrier/native crossing, replay and IRQL-dependent forwarding.

OpenBoot does not model AIC1 hardware state and uses simpler line/mask state in the vGIC/forwarding layer. OpenBoot's current model may be enough for controlled diagnostic forwarding, but it is not equivalent to the mature native handoff lifecycle.

Impact: interrupt loss, duplicate delivery or permanent masking are plausible if OpenBoot treats MaskClr as a complete EOI policy without validating AIC1 semantics.

### 3.5 IPIs and SMP

OpenBoot has Fast-IPI system-register support and uses it to wake virtual CPUs. That is useful for vGIC delivery, but it is not the same as a complete Windows IPI ownership model.

Aura/Glass distinguishes carrier-originated and native Fast-IPI transport, tags ownership and handles events crossing the controller handoff. Glass also documents MPIDR-sensitive target resolution.

Impact: OpenBoot can probably use Fast-IPI for internal EL2 wakeup, but Windows-visible SMP/IPI semantics require a separate design decision. Do not equate internal vCPU wakeups with correctness of Windows IPI delivery.

### 3.6 Timers

OpenBoot's vGIC samples guest timer state and injects virtual PPI lines into the guest model. This is consistent with a persistent virtual-GIC design.

Aura/Glass must additionally deal with native FIQ/timer ownership after handoff. T8103 lacks newer timer behavior available on later chips, so re-arm/reflection details matter.

Impact: timer correctness is architecture-dependent. The vGIC design and native-AIC design cannot share one simple timer policy.

### 3.7 MSI

OpenBoot has no validated J313 PCIe MSI contract.

Aura/Glass now establish these T8103 facts for bare-metal native mode:

```text
apcie0 hardware MSI bank: AIC1 lines [704, 736)
MSI doorbell:             0xfffff000
vector base programming:  PORT_MSIBASE 0, 32 vectors
```

Under Hyper-V/GICv3 mode, a GICv2m compatibility frame is used instead.

Impact: MSI is a first-class architecture input, not a later device detail. The interrupt decision affects whether Windows sees native MSI lines or synthetic GICv2m SPIs.

## 4. What OpenBoot already has versus what it does not

Already present:

- AIC1 register constants that largely match the Glass contract;
- dynamic controller base discovery from ADT;
- runtime IRQ-count read;
- basic acknowledge/mask/unmask operations;
- Fast-IPI primitives;
- a host-testable virtual-GIC state model;
- EL2 list-register and device-forwarding infrastructure from newer-board work.

Not present or not sufficient for J313 Windows:

- generation-correct global enable;
- generic AIC backend rather than row-specific forwarding;
- physical routing implementation;
- MPIDR-to-AIC1-target validation;
- hardware-state/ownership/deferral lifecycle;
- J313 physical-vector inventory;
- T8103 timer contract proof;
- T8103 MSI integration;
- mode-dependent ACPI publication;
- hardware evidence for any of the above on J313.

## 5. Recommended design before implementation

Define a small generation-specific backend boundary before writing J313 interrupt behavior. It should separate:

```text
controller identity/geometry
mask/unmask
acknowledge/event decode
route/target
global enable
software IRQ/IPI
EOI/re-arm policy
hardware-state query
```

For pure logic, write host tests first for:

- fixed AIC1 layout validation;
- IRQ range rejection at 896 and above;
- bank address calculation;
- event decoding;
- target bitmap encoding/decoding;
- malformed CSRT/geometry rejection;
- virtual INTID to physical vector mapping;
- refusal when a vector has no explicit owner.

The hardware validation sequence should then be read-only first:

1. read controller base/size from the raw ADT;
2. read `AIC_INFO` and require low 16 bits `896`;
3. read WHOAMI/event/config/state registers without writing;
4. record target register values for quiescent lines;
5. compare against the sanitized fixture and macOS/aura evidence;
6. only then propose a single controlled enable/mask experiment.

## 6. Architecture implication

This audit strengthens the hybrid recommendation:

- A persistent vGIC is the cleanest fallback and installation carrier, but OpenBoot's current backend is too incomplete to port casually.
- Native AIC1/AicHal has the strongest exact-target evidence and performance, but depends on fragile Windows kernel internals.
- A hybrid design should use vGIC as the safe carrier and treat native AIC1 as an explicitly validated post-boot handoff, not as the first experiment.

The immediate decision is therefore not “vGIC or native”. It is:

1. build a correct AIC1 hardware contract;
2. decide which virtual INTID/physical-vector ownership map OpenBoot will publish;
3. test the exact Windows kernel against native resolver constraints;
4. only then choose whether native handoff is worth implementing for J313.
