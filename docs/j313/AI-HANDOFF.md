# AI handoff — read this first

This file is the minimum context needed for a fresh AI session to continue the J313/Windows work safely. Read `AGENTS.md`, `README.md`, `PROGRESS.md`, `TASKS.md`, `FINDINGS.md`, `EXPERIMENTS.md`, `INSTALLER.md`, `OPENBOOT-FUNCTIONS.md`, `UUP-BUILD-SYSTEM.md`, `AURORA-WINDOWS-BRINGUP.md`, `AIC1-BACKEND-AUDIT.md`, `DEBUG-TRANSPORT.md` and `MINIMAL-DIAGNOSTIC.md` before acting.

## Non-negotiable safety constraints

- Do not write to internal disk, partitions, NVRAM, Recovery or boot policy without explicit user approval.
- Do not reboot the host or enroll a boot object without a pre-registered experiment and rollback plan.
- Do not weaken SIP/AMFI/debug protections.
- Do not commit proprietary Apple firmware, raw ADT, Microsoft binaries or secrets.
- Do not claim hardware support from host tests, QEMU or static device-tree evidence.

## Workspace model

The active external workspace is referred to as `$WORKSPACE`. On the current machine it is `/Volumes/Storage/AppleSiliconWin11`, but reusable scripts must not hardcode that path.

Important local artifacts:

- `$WORKSPACE/OpenBoot` — public fork/repo for OpenBoot and these docs;
- `$WORKSPACE/windows-arm64/REVERSE-ENGINEERING.md` — UUP/CBS/PSF reverse-engineering notes;
- `$WORKSPACE/private/j313-android-hardware-bringup-extract.md` — Android/EvoX hardware facts extraction;
- `$WORKSPACE/private/tools/winiso` — private patched winiso research copy;
- `$WORKSPACE/private/tools/ms-delta` — Rust delta implementation used for PSF;
- `$WORKSPACE/private/tools/evox-*` — private Android bring-up repository clones;
- `$WORKSPACE/windows-arm64/winiso-26h1.log` — completed build log;
- `$WORKSPACE/uup-media-creation-tool` — public UUP media-tool repository and implementation handoff;
- `$WORKSPACE/OpenBoot-Installer` — public OpenBoot installer repository scaffold.

## Current project state snapshot

### Hardware/OpenBoot

- Target machine: MacBook Air M1 J313/T8103, 8 GiB RAM.
- No physical hardware boot/install test has been performed.
- No disk/boot-policy/NVRAM/Recovery mutation has been performed.
- The J313 device descriptor exists at `devices/t8103/j313.toml`.
- The current `devices/t8103/j313/adt.bin` fixture is a sanitized ADT-shaped IORegistry reconstruction, not raw runtime ADT.
- Analyzer evidence sees expected chip/board/DRAM and key hardware blocks, but that is static evidence only.
- A generic macOS host no-write `openboot.bin` now builds reproducibly after a narrow checker whitespace fix. It is not a J313-specific diagnostic image and not hardware evidence. The canonical committed-source artifact at `de2143b` has SHA-256 `0f423b5434c54ab78bb396c292fbd7fadf14ffe071cbf7c21037ae553fddcb99` for `openboot.bin`.
- The first hardware experiment should be a no-write diagnostic boot with OBLink logging, not storage. The host/source evaluation selects plain-USB OBLink on `usb-drd0`/left-back USB-C; see `DEBUG-TRANSPORT.md`.

### Windows ISO pipeline

Current target: Windows 11 26H1 ARM64 `28000.3779`, en-US, Home/Pro, UUP id `35a4876a-3fa8-4b99-8d7c-75d7e13ff8eb`.

The Microsoft payload was fully downloaded and verified. Native macOS PSF expansion was proven. The patched `winiso` ARM64 WinPE-helper pipeline completed servicing, finalization and ISO creation. The resulting ISO was independently metadata-verified as ARM64 en-US Home/Pro build `28000.3779`. It has not yet been boot-tested in QEMU or on hardware.

Final ISO:

```text
/Volumes/Storage/AppleSiliconWin11/windows-arm64/26h1-output/28000.3779.261205-1037.BR_RELEASE_SVC_PROD1_CLIENTMULTI_ARM64FRE_EN-US.ISO
```

SHA-256:

```text
019acea27e705d8c075b6ef32680dbc9a370f07a38a3b8f2c2bd2c8ab18270f7
```

A previous full Windows ARM64 VM exists in the Windows workspace as a fallback, but it is shut down to save memory. Do not run both heavy VMs simultaneously on this 8 GiB host.

### Android/EvoX extraction

The EvoX/Android private repositories were cloned locally and mined before any possible cloud VM repurposing. The consolidated extraction is `$WORKSPACE/private/j313-android-hardware-bringup-extract.md`. The recorded cloud VM was unreachable by SSH, so uncommitted VM-only data could not be recovered.

## Immediate next actions

1. Treat the ISO as media-ready for controlled QEMU smoke testing only; do not install, partition or boot hardware with it yet.
2. Use the canonical no-write artifact only as a host-build baseline; do not use it for enrollment or hardware boot without a pre-registered experiment.
3. Design the J313-specific minimal diagnostic image (`J3-017`) rather than treating the generic artifact as board support.
4. Choose and document an entitled raw runtime ADT capture method; the current fixture is only a sanitized IORegistry reconstruction.
5. Implement only the narrow diagnostic profile defined in `MINIMAL-DIAGNOSTIC.md`; then stop for review before enrollment or hardware use.
6. Continue installer planning in `OpenBoot-Installer`; do not perform physical mutation.
7. Keep the UUP production implementation in `uup-media-creation-tool`, especially `docs/BUILD-28000.3779-HANDOFF.md` and `docs/IMPLEMENTATION-PLAN.md`.
8. Resolve the new interrupt-architecture and Windows-kernel compatibility gates documented in `AURORA-WINDOWS-BRINGUP.md` before any Windows kernel handoff.

## Useful commands

Check ISO build state:

```sh
tail -n 80 "$WORKSPACE/windows-arm64/winiso-26h1.log"
cat "$WORKSPACE/windows-arm64/winiso-work/builds/28000.3779_arm64_en-us/state.json"
pgrep -fl 'winiso|qemu-system-aarch64|wimlib-imagex'
```

Run the safest existing host checks in OpenBoot:

```sh
python3 -I tools/devgen/devgen.py --devices devices --check
python3 -I -m unittest discover -s tools/devgen/tests -q
python3 -I -m unittest discover -s tools/adtsan/tests -q
bash tests/dbg_host/check_device_fixtures.sh --devices devices
```

## Documentation maintenance rule

Whenever work is done, update the same day:

- `PROGRESS.md` for current state;
- `FINDINGS.md` for evidence and confidence;
- `TASKS.md` for task status;
- `EXPERIMENTS.md` before/after any hardware run;
- this `AI-HANDOFF.md` when the active pipeline, artifact paths or next actions change.

If the documentation is not updated, the next session should treat the repository state as untrusted and re-verify it.
