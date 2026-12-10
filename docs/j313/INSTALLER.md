# J313 internal Windows installer design

This document describes the intended installer architecture. It is not permission to mutate the machine. Every destructive or boot-policy step requires explicit owner approval at the time it is run.

## Goals and non-goals

Goals:

- internal OpenBoot boot-policy installation;
- internal Windows 11 ARM64 installation on NVMe;
- no weakening of the main macOS installation's boot policy;
- measured, minimal write authority;
- rollback and removal by recorded identifiers.

Non-goals for this design:

- external USB Windows installation;
- Asahi Linux installation;
- weakening SIP or the owner's normal macOS security model;
- letting stock Windows Setup rewrite the GPT.

## Host prerequisites

Before planning mutation:

1. complete backup;
2. Windows 11 ARM64 ISO, not x64;
3. enough free space for temporary macOS staging, the 6.0 GB-decimal (about 5.6 GiB) startup stub, and the chosen Windows area;
4. installation USB media and preferably external input fallback;
5. exact live disk/APFS inventory;
6. recorded macOS, boot firmware and Recovery versions;
7. explicit approval for each mutation/enrollment step.

The ISO must be verified before use. Minimum expected contents include ARM64 boot firmware such as `EFI/BOOT/BOOTAA64.EFI` and install images such as `sources/boot.wim` and `sources/install.wim`. Do not guess from the file name.

The initial host inspection found only about 53 GB free, with the exact unit and measurement source still to be rechecked. That is not enough for a comfortable internal Windows installation once temporary staging and the startup stub are included. Treat free space as a current blocker until remeasured with one unit convention.

## Why the macOS stub exists

Apple custom boot objects are enrolled against an APFS volume group. The permissive boot policy is per volume group, and `bputil`/`kmutil configure-boot` must run in the 1TR paired to that same group. Running in another Recovery produces pairing failure.

The main macOS installation must not be weakened. Therefore the design creates a small separate macOS startup-policy container whose sole purpose is to own the OpenBoot boot object.

## Aurora-style synthesized stub

Aurora's newer macOS flow is the correct reference. It does not clone the running macOS with `asr` and does not use a hollow partition.

For J313 on macOS 27.2 or later, Aurora selects:

- restore version: macOS 27.2;
- build: `26B123`;
- image: `UniversalMac_27.2_26B123_Restore.ipsw`;
- restore-image source size: `25,595,669,503` bytes (25.6 GB decimal, about 23.8 GiB);
- manifest SHA-256: `0fbfae04175cde81ef36d273aa280d39ffe5a54eacba8494b45a59daca462510`;
- synthesized stub allocation: `5,999,951,872` bytes (6.0 GB decimal, about 5.6 GiB).

The restore-image source size is neither permanent storage use nor proof that the whole image must be downloaded. Aurora reads selected members with authenticated range reads. Temporary staging space is still required on the macOS volume for cached ranges, encrypted-member decoding and headroom. The exact requirement for the 27.2 `26B123` image must be calculated by the planner before any disk mutation; examples in Aurora documentation for other macOS versions are not evidence for this image.

The host was reported as macOS 27.3 build 26C60, so it is expected to use this newer path, subject to boot-firmware and Recovery-version verification.

The stub must have a real APFS structure:

```text
OpenBoot              System role, grouped with Data
OpenBoot - Data       Data role, same nonzero volume-group UUID
Preboot               Preboot role
Recovery              Recovery role
VM/Update             only if macOS creates/roles them and validation allows them
```

Population comes from the pinned Apple restore image: boot caches, platform support, restore manifests, tickets/firmware-related files, system version metadata, recovery image and owner metadata. Aurora also propagates owner recovery information so authentication corresponds to the machine owner rather than an anonymous hollow container.

## Disk-layout invariants

The planner must derive everything from the live GPT/APFS state immediately before mutation. No whole-disk assumptions.

Required invariants:

- unrelated GPT entries byte-identical before/after;
- existing macOS and Recovery structures preserved;
- the new stub is exactly one new Apple APFS physical store;
- the Windows area is one contiguous LBA span;
- the only partition types inside that span are ESP, MSR, Basic Data and WinRE;
- the span starts no later than the ESP's first LBA and ends no earlier than WinRE's last LBA in the final layout;
- all Apple partitions outside the span are recorded in table order;
- no duplicate partition UUIDs or overlapping entries;
- namespace size and logical block size match the slot;
- the disk GUID and namespace identity match the slot.

Conceptual Windows partitions:

| Partition | Purpose | Planning note |
|---|---|---|
| ESP | Windows Boot Manager and UEFI boot files | FAT32; inside measured write window. |
| MSR | Windows reserved partition | Required by normal Windows GPT layout. |
| Basic Data | Windows OS NTFS | User-selected size. Microsoft requires a 64 GB-or-larger storage device, which is not the same as a mandatory 64 GB partition; 64 GB or more is the practical recommendation, while smaller sizes are experimental and update-fragile. |
| WinRE | Windows Recovery Environment | Correct GPT type/attributes still need capture/evidence. |

OpenBoot's host tripwire uses synthetic sizes of ESP 260 MiB, MSR 16 MiB, Windows 40 GiB and WinRE 1 GiB. Those are test numbers, not a production sizing recommendation. A 40 GiB Windows partition may be useful only as a constrained bring-up experiment; it is not evidence that updates, drivers, page/hibernation files or normal applications will fit.

## Install slot and write-window model

For internal Windows, use a mode 1 or mode 2 measured install slot, not the external-OS read-only design.

The slot binds:

- installation id;
- APFS volume-group UUID;
- disk GUID;
- namespace `NGUID`/`EUI-64` where available;
- namespace size and logical-block size;
- exact first/last LBA of the Windows area;
- Apple GPT entries outside the area;
- optional OpenBoot log partition for mode 2;
- firmware-pin metadata as needed.

The derivation rules refuse the window when:

- slot, VGID, geometry, namespace or disk GUID mismatch;
- the area overlaps unusable or GPT-reserved space;
- any Apple entry changed;
- a partition straddles the area edge;
- a foreign partition type appears inside the area;
- duplicate partition UUIDs exist;
- more than one ESP appears inside the area;
- log-window rules are violated.

The release GPT policy is intended to refuse partition-table writes. Therefore the installer, not Windows Setup, creates the four partitions. Stock Setup should only select/format/use the prepared Basic Data partition.

## Boot-object enrollment flow

High-level flow:

1. Build and inspect the OpenBoot object.
2. Fill its install slot with the measured slot for the exact target.
3. Verify object hash and slot digest.
4. Select/bless the new stub as the temporary startup default.
5. Shut down fully.
6. Hold the power button and enter Startup Options/1TR belonging to that default stub.
7. Verify pairing with `bputil` for the target volume group.
8. Run the required owner-authorized policy command, represented in Aurora's flow as `bputil -nc -v <vgid>`. Verify exact semantics before use; do not treat the flag as understood merely because Aurora uses it.
9. Enroll the object with `kmutil configure-boot`.
10. Record object hash, volume-group UUID, Recovery version and output.
11. Restore or choose the desired default startup disk according to the owner's boot preference.

OpenBoot's current raw enrollment shape is:

```sh
kmutil configure-boot -c <object> \
  --raw \
  --entry-point 2048 \
  --lowest-virtual-address 0 \
  -v <target-volume>
```

Keep this as the initial J313 working hypothesis because raw m1n1-style objects are established on M1-generation machines. Aura's unpadded Mach-O path is evidence to compare, not proof that OpenBoot must change. If raw enrollment or boot fails, investigate object format as a hypothesis with evidence.

Every enrollment, including a no-write test object, is a boot-policy change and requires explicit approval.

## Hardware-validation ordering

Do not jump directly to a release write-capable installation.

Required order:

1. host-only build and static checks;
2. no-write OpenBoot object enrolled with explicit approval;
3. hardware evidence for menu/debug/display/input;
4. UEFI removable boot evidence;
5. ANS/NVMe read-only evidence;
6. Windows storage driver/read-only evidence;
7. host GPT/slot positive and negative tests;
8. hardware write-refusal tests using disposable data;
9. only then release write-capable object enrollment;
10. internal Windows installation.

## Windows Setup model

The installer should:

1. pre-create ESP, MSR, Basic Data and WinRE inside the measured span;
2. format/place required boot assets as designed;
3. prepare installation media with stock Windows 11 ARM64 Setup plus the reviewed driver package;
4. boot the media through OpenBoot UEFI;
5. let stock Setup select the pre-created Basic Data partition;
6. block or fail if Setup attempts GPT mutation;
7. install boot files to the internal ESP;
8. boot Windows from internal NVMe;
9. install/boot proof drivers for interrupt, storage, input and display.

Before release, run the existing QEMU Setup tripwire with a real supplied ISO to test the premise that pre-created partitions avoid GPT writes. A green QEMU run is host evidence only.

## Rollback and removal

The installer must record enough evidence to reverse itself:

- original startup default;
- original GPT/APFS layout and free extents;
- new stub volume-group UUID and disk identifiers;
- new partition UUIDs and LBA spans;
- object hash and enrollment outputs;
- install-id and slot digest.

Rollback requirements:

- macOS remains bootable at every stage;
- an enrolled bad object can be avoided through Startup Options or removed/replaced from the correct paired Recovery;
- removal deletes only recorded OpenBoot/Windows identifiers;
- removal never guesses partitions by name;
- the main macOS boot policy is never downgraded.

## Open design questions

1. Exact raw-ADT capture method.
2. Correct debug transport.
3. Whether OpenBoot remains a mediated-write architecture on T8103 or uses a different native-ownership split.
4. Whether the Windows storage driver should be an OpenBoot-specific `obans` variant or an adaptation of Aurora's native ANS StorPort driver.
5. Exact WinRE GPT attribute bits from a valid capture.
6. Whether raw or Mach-O object wrapping is correct on macOS 27-era J313 boot policy.
7. Exact production sizes for ESP/Windows/WinRE based on the supplied ISO and user-selected Windows capacity.
