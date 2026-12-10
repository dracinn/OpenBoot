# OpenBoot functions and installer model for J313

This file is written for a fresh AI or human session with no prior context. It explains what OpenBoot is supposed to do, how the installer is supposed to put it in place, and what is not yet proven on J313.

## 1. What OpenBoot is

OpenBoot is three related things:

1. a bare-metal Apple silicon boot object containing the early machine init, exception-level runtime, monitor/debug surfaces, user interface and storage policy;
2. a UEFI/EDK II firmware layer used to boot standard operating-system loaders;
3. Windows 11 ARM64 driver packages and test logic for Apple hardware.

Important directories:

| Path | Function |
|---|---|
| `openboot/` | early boot object, EL2 supervisor, UI, monitor, NVMe mediation/policy |
| `efi/` | UEFI application/file-system/USB reader logic and host tests |
| `uefi/` | EDK II firmware build (`OpenBootPkg`) |
| `win/` | Windows driver source grouped by subsystem |
| `devices/` | SoC/board descriptors and sanitized device fixtures |
| `tools/` | build, imaging, hardware-run, debug-link and documentation tooling |
| `tests/` | host-test suites; hardware claims must not be made from these alone |

## 2. Required boot/installer chain for J313

The intended end state is:

```text
Apple boot ROM / iBoot
  -> small macOS 27.2-compatible startup-policy stub on internal disk
  -> paired recovery/1TR enrollment
  -> OpenBoot read-only/no-write diagnostic object first
  -> UEFI firmware and Windows boot path
  -> Windows 11 ARM64 on pre-created internal partitions
```

The installer must not treat OpenBoot as a normal file copy. It is installing a boot-policy object. The correct order is evidence-first:

1. inspect the host read-only;
2. verify the exact machine/SoC/OS/disk/ISO;
3. plan the APFS/GPT changes and print exact refusal conditions;
4. build/populate the small macOS startup stub;
5. enroll a no-write OpenBoot object;
6. prove rollback to normal macOS boot;
7. only after read-only hardware evidence, create a release/write-capable object inside a measured Windows write window.

No physical enrollment, partition, NVRAM, Recovery or reboot step has been performed for J313 yet.

## 3. Current installer design constraints

The current design borrows from `aurora-installer` but must be adapted rather than copied blindly.

Key constraints already documented in `INSTALLER.md`:

- macOS 27.2 `26B123` is the pinned restore source being studied.
- The startup stub allocation currently discussed is `5,999,951,872` bytes = 6.0 GB decimal / about 5.6 GiB, not a fundamental Apple constant.
- The remote IPSW size is not the installed size; it is the remote source image.
- Temporary staging space is separate and must be calculated for `26B123`; do not reuse numbers from other macOS releases.
- Microsoft’s 64 GB requirement is a device-size support requirement, not proof every experimental Windows partition must be exactly 64 GB.
- A 40 GiB Windows partition is only an experimental/test size, not a production recommendation.

Installer components still needed:

- read-only host machine/disk/ISO inspector;
- exact dry-run internal disk planner;
- macOS stub planner and staging-space calculator;
- stub validator;
- paired-1TR enrollment procedure;
- rollback/removal inventory;
- Windows ISO verifier;
- driver-kit installer documentation.

## 4. Safety model

Do not violate these rules:

- never commit proprietary Apple firmware, raw ADT, Microsoft binaries, signing keys or machine secrets;
- never treat host/QEMU results as hardware results;
- never claim hardware success without a pre-registered experiment and preserved artifact;
- never perform disk writes, boot-policy changes or reboots without explicit user approval;
- do not weaken SIP/AMFI or boot security for convenience;
- do not use the write-capable object until read-only evidence and refusal tests exist.

## 5. Bring-up order

The correct hardware bring-up order is:

1. static device evidence and descriptor;
2. host-buildable no-write OpenBoot artifact;
3. OBLink/USB debug transport plan;
4. first read-only diagnostic boot;
5. CPU/AIC/timer/uart/log evidence;
6. display/framebuffer evidence;
7. SPI keyboard/trackpad evidence;
8. USB-C/DWC3 external input/storage evidence;
9. read-only ANS/NVMe identity and GPT reads;
10. UEFI memory/handoff corrections;
11. Windows installation-media diagnostic boot;
12. only then write-window and installation work.

## 6. Current J313 blockers

The major current blockers are:

- no raw runtime ADT capture; current fixture is a sanitized IORegistry reconstruction, not byte-for-byte ADT;
- OpenBoot host build reaches C/Rust compilation but is blocked by a macOS portability bug in `tests/dbg_host/check_nvme_nowrite.sh` involving whitespace from `wc -l`;
- no OBLink hardware test has been designed or run;
- no hardware boot experiment has been performed;
- no tested installer planner exists;
- Windows ARM64 ISO build is still being validated.
