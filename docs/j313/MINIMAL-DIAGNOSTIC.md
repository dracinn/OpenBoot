# J313 minimal no-write diagnostic image

Status: initial `OB_DIAG_BOOT=1` implementation built and host-checked; not run on hardware. This document defines the smallest useful first hardware object and the host evidence required before asking for enrollment approval.

## Why the current generic artifact is not enough

The canonical macOS host build proves that the no-write build pipeline works. It is still a generic OpenBoot object shaped by the existing M5-focused startup path. On boot it proceeds through broad device initialization, firmware staging, display, SEP, UI, USB host and menu logic before any J313-specific validation exists. That is too much unknown hardware contact for a first T8103 boot.

A first J313 object must therefore be deliberately narrower. Its purpose is not to boot Windows or even present the full menu. Its purpose is to prove, with OBLink evidence, that the boot object can enter `main`, establish memory/exception/timebase state, reach the USB debug hold and stop under host control.

## Milestone ladder

### D0 — controlled hold and monitor link

Required:

- early boot memory setup, ADT parsing, board/chip identification and bounded heap;
- exception capture and the existing EL2 diagnostic markers;
- watchdog disabled or explicitly reported, never experimentally armed;
- PMGR initialization sufficient for the debug USB chain;
- read-only hpm0 status sampling;
- `usb-drd0` plain-USB OBLink gadget and hold detection;
- debug core/monitor startup after a debug verdict;
- console replay, `info`, `ms` and a controlled reset path;
- build-time NVMe no-write guard and no settings writes.

Forbidden in D0:

- NVMe/ANS probing or command submission;
- UEFI launch, payload launch, autoboot or boot-policy execution;
- NVRAM/settings writes;
- HPM arming, role-fix writes, VDM/debugusb routing or native KIS; the Makefile refuses those combinations with `OB_DIAG_BOOT=1`;
- display/DCP power sequencing beyond passive use of any already valid boot framebuffer;
- USB host/xHCI pass-through, PCIe/Wi-Fi, GPU, SEP, cpufreq changes or guest/EL2 virtualization tests;
- image push, sideload or chainload, including the legacy uartproxy memory/call/boot channel and OBLink PUSH frames.

D0 success is a repeatable OBLink monitor session, not a menu.

### D1 — foundation proofs under monitor control

After D0 is stable, add explicitly commanded read-only/volatile proofs only:

- timer tick measurement;
- exception capture of a deliberate non-fatal diagnostic fault;
- CPU-online inventory and controlled SMP startup evidence;
- AIC probe/read-only geometry evidence;
- memory-layout and reserved-region reporting;
- controlled reset after evidence capture.

D1 still forbids storage, HPM writes, display power control and guest launch.

### D2 — operator-visible fallback

Only after D0/D1, evaluate the simplest safe framebuffer/menu path. The internal display pipeline is a separate J313 subsystem and must not be a hidden dependency of the debug link.

## Required startup ordering

The diagnostic image must reach the debug hold before any optional subsystem that is not needed for the hold. In particular:

1. memory, ADT, exceptions, logging and watchdog handling;
2. PMGR;
3. read-only hpm0 sampling;
4. `usb-drd0` PHY/DART/DWC3 gadget;
5. OBLink hold decision;
6. debug core/monitor;
7. stop.

No later startup step may run automatically in D0. If the existing full startup sequence cannot be split cleanly, the correct change is a small explicit diagnostic profile and ordering guard, not a collection of ad hoc `if j313` statements.

## Host-validation requirements before hardware approval

The artifact is not ready for enrollment merely because it links. Minimum host evidence:

1. Build succeeds with `MTFW_NONE=1` and the normal no-write checks.
2. `check_image_layout` and `check_el2_xn_image` pass.
3. `check_nvme_nowrite` passes with the existing exact-once banner/guard rules.
4. A diagnostic-profile object-order check proves the hold runs before storage/display/menu/launch paths.
5. A diagnostic-profile content check proves excluded subsystems are absent or unreachable, as applicable.
6. `python3 -m pytest -q tests/oblink_host` passes.
7. Relevant `tests/dbg_host` groups pass: hold, hpm-arm read-only logic, USB PHY/core logic, OBLink USB, memory/layout and exception/lifeline coverage as they exist.
8. `python3 -I tools/devgen/devgen.py --devices devices --check` and `check_device_fixtures` pass.
9. The exact build command, build tag and SHA-256 are recorded in `docs/j313/EXPERIMENTS.md` before hardware use.
10. A rollback path and operator instructions are written before enrollment approval is requested.

Existing host evidence already available:

- the generic no-write build reached `check_nvme_nowrite: PASS`, `check_image_layout: PASS` and `check_el2_xn_image: PASS`;
- the OBLink fake-device host suite passed 73 tests;
- devgen and device-fixture checks pass.

That evidence does not validate a J313 diagnostic profile because that profile does not exist yet.

## Expected first artifact shape

The first artifact should be a development no-write object with explicit flags similar in intent to:

```text
MTFW_NONE=1
OB_HOLD=1
OB_HOLD_PLAIN=1
OB_HPM_ARM=0
OB_HPM_ROLEFIX=0
OB_HOLD_WIN_MS=10000
```

The exact final profile must be expressed as a reviewed make/config profile, not copied as a one-off command whose object inventory is unknown. `OB_STANDALONE` must remain off. `OB_SETTINGS_WRITE` must remain off. `NATIVE_KIS` must remain off. Release/lab/write flags must not be used.

## Implementation boundaries for the future profile

The profile should prefer compile-time object exclusion plus a small ordering guard. It should not weaken existing checks or remove safety symbols. If exclusion is not practical for an object, the profile may leave it linked only when it is provably never called before the controlled stop; that distinction must be visible in the artifact evidence.

The initial implementation is present:

1. `OB_DIAG_BOOT` defaults to 0 and is refused in release/write-capable profiles;
2. a diagnostic build stops after the hold/debug-core preparation and enters a restricted monitor loop;
3. monitor commands are whitelisted by `openboot/src/dbg/diag_policy.c`;
4. the old uartproxy memory/call/boot channel is refused wholesale in diagnostic builds, and the OBLink push window/capability is disabled;
5. `tests/dbg_host/check_diag_boot.sh` checks the ordering and profile rules;
6. artifact hashes are commit-specific because the build tag is embedded; record the post-commit hash in the experiment ledger immediately before any hardware use, not as a durable property of the source tree.

## Relationship to the transport experiment

D0 uses the transport selected in `DEBUG-TRANSPORT.md`: plain-USB OBLink on `usb-drd0`/left-back USB-C. The first hardware experiment is the combination of this diagnostic profile and that transport. Without D0, the OBLink experiment has no safe image to boot; without OBLink, D0 is blind.

## Open implementation questions

- Which current startup objects can be excluded cleanly without breaking layout, Rust linkage or debug-core assumptions?
- Can the hold be reached before SMP/AIC initialization on T8103, or is the existing dependency required? This must be answered from source and experiment design, not assumed.
- Is passive boot-framebuffer use safe enough as a fallback, and can it be separated from DCP/display power control?
- Which monitor commands must be masked in D0 so an operator cannot accidentally invoke storage, launch or write-capable paths?
- Does the debug core require any firmware/FD staging that is unnecessary for a pure monitor session?

These questions are part of the profile design. They are not permission to broaden the first hardware test.
