# J313 bring-up progress

Last updated: 2026-12-09.

Status legend: `not started`, `research`, `in progress`, `blocked`, `host-tested`, `hardware-tested`, `done`.

## Current machine facts

- Model: MacBook Air M1 2020, `MacBookAir10,1`.
- Board/SoC target: `j313` / `T8103`.
- Memory: 8 GiB.
- Observed macOS: 27.3 build 26C60.
- Initially observed free space: about 53 GB, with the exact unit and measurement source uncertain; currently treated as insufficient until remeasured.
- Windows ARM64 ISO: not yet supplied/verified in this workflow.

## Current state

- No hardware changes have been made.
- No disk/NVRAM/boot-policy/Recovery actions have been performed.
- No OpenBoot J313 code exists yet.
- Fork-local documentation exists under `docs/j313/`.
- The design target is internal Windows, not external-OS Windows.

## Status dashboard

| Area | Status | Current blocker or next evidence |
|---|---|---|
| Fork-local documentation | in progress | Initial documentation set written; needs review, commit and continuous updates. |
| Device descriptor | not started | Needs sanitized ADT and board/chip evidence. |
| Raw ADT capture | blocked | OpenBoot has no supported unknown-Mac export path yet. |
| Host machine inventory | research | macOS version known; boot/Recovery versions and disk state still need exact capture. |
| Debug transport | research | Must be solved before risky EL2/storage tests. |
| macOS stub installer design | research | Aurora synthesized-stub model identified; not implemented here. |
| EL2/CPU/AIC boot | not started | Inherited fragments exist but are not integrated support. |
| Display | not started | T8103 DCP/framebuffer validation required. |
| SPI keyboard/trackpad | not started | M5 input model is not applicable. |
| USB/xHCI | not started | Needed for installation media and fallback input. |
| UEFI handoff/ACPI | not started | M5 assumptions must be removed or parameterized. |
| ANS/NVMe read-only | not started | First storage milestone; strictly no writes. |
| Internal write window | blocked | Depends on read-only storage and exact GPT/window evidence. |
| Windows boot drivers | research | Aurora/Glass are references; no OpenBoot J313 drivers yet. |
| Firmware extraction | research | Needs J313 SPI/BCM4378 inventory, not M5 N1 assumptions. |

## Immediate next actions

1. Research candidate raw-ADT capture methods and record the evidence needed for each (`J3-001`).
2. Capture exact host boot firmware, Recovery and disk inventory without mutating anything (`J3-006`).
3. Measure the exact macOS 27.2 `26B123` staging requirement without mutating the disk (`J3-067`).
4. Decide the first debug-transport experiment (`J3-010`).
5. Design the smallest no-write diagnostic boot image (`J3-017`).

## Decisions recorded

- The current target is Windows on internal NVMe.
- The macOS bootstrap should follow Aurora's synthesized 6.0 GB-decimal (about 5.6 GiB) macOS 27.2 `26B123` stub model rather than `asr` replication.
- The main macOS installation's boot policy must not be weakened.
- Initial object-format hypothesis is OpenBoot's existing raw-object path; Mach-O wrapping is an open comparison, not a decision.
- Writes remain forbidden until read-only storage and window-refusal evidence exist.
- Windows Setup must use pre-created ESP/MSR/Basic Data/WinRE partitions; GPT writes remain refused.

## Current blockers

1. No raw J313 ADT capture method.
2. No debug transport.
3. No integrated J313 boot/UEFI/ANS support.
4. Windows ARM64 ISO not yet supplied.
5. Free space likely insufficient for internal installation.
6. Exact external input/installation-media hardware not yet inventoried.
