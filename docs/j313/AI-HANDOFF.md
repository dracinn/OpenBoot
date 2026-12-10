# AI handoff — read this first

This file is the minimum context needed for a fresh AI session to continue the J313/Windows work safely. Read `AGENTS.md`, `README.md`, `PROGRESS.md`, `TASKS.md`, `FINDINGS.md`, `EXPERIMENTS.md`, `INSTALLER.md`, `OPENBOOT-FUNCTIONS.md` and `UUP-BUILD-SYSTEM.md` before acting.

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
- `$WORKSPACE/windows-arm64/winiso-26h1.log` — active build log.

## Current project state snapshot

### Hardware/OpenBoot

- Target machine: MacBook Air M1 J313/T8103, 8 GiB RAM.
- No physical hardware boot/install test has been performed.
- No disk/boot-policy/NVRAM/Recovery mutation has been performed.
- The J313 device descriptor exists at `devices/t8103/j313.toml`.
- The current `devices/t8103/j313/adt.bin` fixture is a sanitized ADT-shaped IORegistry reconstruction, not raw runtime ADT.
- Analyzer evidence sees expected chip/board/DRAM and key hardware blocks, but that is static evidence only.
- The first hardware experiment should be a no-write diagnostic boot with OBLink logging, not storage.

### Windows ISO pipeline

Current target: Windows 11 26H1 ARM64 `28000.3779`, en-US, Home/Pro, UUP id `35a4876a-3fa8-4b99-8d7c-75d7e13ff8eb`.

The Microsoft payload is fully downloaded and verified. Native macOS PSF expansion is proven. The active build uses patched `winiso` with an ARM64 WinPE helper VM. At the time of writing it had reached actual DISM servicing inside the helper VM.

A previous full Windows ARM64 VM exists in the Windows workspace as a fallback, but it is shut down to save memory. Do not run both heavy VMs simultaneously on this 8 GiB host.

### Android/EvoX extraction

The EvoX/Android private repositories were cloned locally and mined before any possible cloud VM repurposing. The consolidated extraction is `$WORKSPACE/private/j313-android-hardware-bringup-extract.md`. The recorded cloud VM was unreachable by SSH, so uncommitted VM-only data could not be recovered.

## Immediate next actions

1. Watch `$WORKSPACE/windows-arm64/winiso-26h1.log` until the WinPE servicing VM finishes.
2. If QEMU fails, inspect the `vm/run/qemu.log`, `STARTED`, `run.log` and `EXITCODE` artifacts under the build directory.
3. Once ISO creation completes, verify architecture/editions/build/hash as specified in `UUP-BUILD-SYSTEM.md`.
4. Document the resulting ISO in `PROGRESS.md` and `FINDINGS.md` before using it.
5. Return to OpenBoot build blocker: fix/test the macOS `wc -l` whitespace bug in the no-write checker only after reviewing the safety script carefully.
6. Continue installer planning; do not perform physical mutation.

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
