# UUP download/conversion system design

This file is the no-context handoff for the Windows image acquisition pipeline. It documents what exists now, what the scripts must support, and what an eventual app must expose.

## 1. Current target and evidence

Current bring-up target:

```text
Windows 11, version 26H1
build 28000.3779
architecture arm64
language en-us
editions Home/Core and Pro/Professional
UUP update id 35a4876a-3fa8-4b99-8d7c-75d7e13ff8eb
```

The downloaded Microsoft payload is 69 files, 9,260,873,057 bytes, size+SHA1 verified. Important payloads:

- `Windows11.0-KB5135564-arm64.msu` — cumulative update/LCU
- `Microsoft-Windows-Client-Desktop-Required-Package.esd` — required metadata
- `core_en-us.esd` — Home metadata/payload
- `professional_en-us.esd` — Pro metadata/payload
- `Windows11.0-KB5135567-arm64.cab` — SafeOS dynamic update
- `Windows11.0-KB5135185-arm64.cab` — Setup dynamic update
- `Windows11.0-KB5137297-arm64-NDP481.cab` — .NET/general update

## 2. UUP API surface to preserve

The local API-compatible implementation is in the workspace under `windows-arm64/uup-direct/api/` and has these endpoint families:

- `listid.php` — list/search update IDs and builds;
- `updateinfo.php` — build/update metadata;
- `listlangs.php` — languages available for an update;
- `listeditions.php` — editions available for an update/language;
- `get.php` — per-file metadata and signed Microsoft CDN URLs;
- `fetchupd.php` — fetch/update metadata support.

A future app or script must not hardcode only today’s build. It must expose the same discovery chain as the website before downloading:

1. architecture (`amd64`, `arm64`; possibly other architectures if Microsoft exposes them);
2. Windows product/channel/version/build selection;
3. exact build revision/build version where available;
4. update ID / UUID;
5. language;
6. edition set;
7. download/output method and conversion options;
8. file list, sizes, hashes and expiration time before download.

The API may return signed URLs with expiration. Scripts must support refreshing metadata rather than treating URLs as permanent.

## 3. Website-parity options required before download

The eventual UI/CLI must provide the same choices the UUP website exposes for the selected build. At minimum it must dynamically query and display:

- architecture;
- version/channel/ring/branch or build listing name as returned by the source;
- exact build number and revision;
- language;
- available editions and multi-edition combination;
- whether update integration is available/required;
- whether Store Apps/Appx provisioning metadata is available;
- download-only versus download+convert;
- ISO versus unpacked files where supported;
- compression/output format choices.

Do not show options that the selected update does not support merely because another build supports them.

## 4. Converter options observed in `ConvertConfig.ini`

These are the important conversion options the current Windows converter exposes. Preserve their semantics even if the UI uses friendlier names:

### Core conversion

- `AutoStart` — start without interactive prompt;
- `AddUpdates` — integrate downloaded updates;
- `Cleanup` — component-store cleanup;
- `ResetBase` — reset base / more aggressive cleanup;
- `NetFx3` — enable .NET 3.5;
- `StartVirtual` — create virtual editions;
- `wim2esd` — output `install.esd` rather than `install.wim`;
- `wim2swm` — split output into SWM files;
- `SkipISO` — stop before ISO creation;
- `SkipWinRE` — skip WinRE servicing;
- `LCUwinre` — integrate LCU into WinRE;
- `LCUmsuExpand` — expand combined MSU/PSF payload before servicing;
- `UpdtBootFiles` — refresh boot files from serviced image;
- `ForceDism` — force specific DISM mode/path behavior;
- `RefESD` — reference ESD compression behavior;
- `SkipLCUmsu` — skip expanded LCU handling;
- `SkipEdge` — skip Edge integration;
- `AutoExit` — exit without prompting;
- `DisableUpdatingUpgrade` — disable Home-to-Pro servicing optimization;
- `AddDrivers` and `Drv_Source` — integrate external drivers.

### Store Apps

- `SkipApps` — skip Store App integration;
- `AppsLevel` — app integration level;
- `StubAppsFull` — stub/full app behavior;
- `CustomList` — custom app list selection.

### Virtual editions

- `vUseDism` — use DISM for virtual editions;
- `vAutoStart` — automatic virtual-edition creation;
- `vDeleteSource` — delete source edition after deriving virtual editions;
- `vPreserve` — preserve source edition;
- `vwim2esd`, `vwim2swm`, `vSkipISO` — output controls;
- `vAutoEditions` — selected virtual editions;
- `vSortEditions` — image ordering.

The current intended J313 target is Home/Pro only, no virtual editions, Store Apps skipped.

## 5. Reverse-engineered conversion facts

Important facts that must not be rediscovered:

- wimlib alone cannot correctly integrate cumulative updates.
- The hard part is Microsoft CBS/DISM servicing, not compression.
- The 26H1 LCU MSU is an `MSWIM` container with inner WIM+PSF.
- The target has no MumX entries, so the expanded-loose-files path applies.
- The CIX index has 101,195 entries: 101,179 RAW and 16 PA31-magic delta payloads.
- The pure-Rust `ms-delta` implementation successfully reconstructed all PA entries on macOS; full expansion completed with zero errors.
- Therefore PSF extraction can be native on macOS, but DISM/CBS still must run in Windows or WinPE.
- Wine is not currently a production-viable CBS/DISM path.
- Best current architecture: macOS orchestration plus a tiny ARM64 WinPE helper VM running the target’s own ARM64 DISM.

## 6. Current implementation state

The active implementation is a private patched copy of `hulryung/winiso`.

Local patches already made:

- ARM64 architecture map;
- `bootaa64.efi` naming;
- `--id` and `--build` can be combined for offline/direct use;
- local payload injection through `WINISO_SOURCE_UUP` and `WINISO_MANIFEST`;
- helper ESD reuse through `WINISO_HELPER_ESD`;
- optional native PA30/PA31 expansion through `MS_DELTA`;
- short macOS-safe QEMU monitor socket path in `/tmp`.

Current build status:

- fetch, prepare, service, finalize and ISO stages completed;
- Home and Pro were serviced successfully;
- WinRE/SafeOS/boot image servicing completed;
- final ISO exists and passed independent metadata/content verification;
- SHA-256: `019acea27e705d8c075b6ef32680dbc9a370f07a38a3b8f2c2bd2c8ab18270f7`;
- no QEMU boot smoke test or hardware boot test has been performed.

Important servicing lesson: the first LCU attempt failed with `0x8007000e` because WinPE had no pagefile. Creating an 8 GiB scratch-volume pagefile with `wpeutil CreatePageFile` allowed the LCU integration to complete. A finalize-only `ctx` bug was fixed separately and did not invalidate servicing.

## 7. Operational commands

Set these before using the private winiso copy:

```sh
export WINISO_SOURCE_UUP="$WORKSPACE/windows-arm64/26h1-host/UUPs"
export WINISO_MANIFEST="$WORKSPACE/windows-arm64/26h1-host/uup-manifest.json"
export WINISO_HELPER_ESD="$WINISO_SOURCE_UUP/professional_en-us.esd"
export MS_DELTA="$WORKSPACE/private/tools/ms-delta/target/release/ms-delta"
```

The exact build invocation used was:

```sh
./winiso --work "$WORKSPACE/windows-arm64/winiso-work" build \
  --id 35a4876a-3fa8-4b99-8d7c-75d7e13ff8eb \
  --build 28000.3779 --arch arm64 --lang en-us \
  --editions core,professional --no-virtual --no-cleanup \
  --out "$WORKSPACE/windows-arm64/26h1-output" \
  --cpus 4 --mem 4 --keep-work --screenshots 60
```

Here `$WORKSPACE` means the external workspace, currently documented locally as `/Volumes/Storage/AppleSiliconWin11`. Do not hardcode that path in reusable code.

## 8. Verification performed and required for future ISOs

For the first artifact, SHA-256, boot-file presence, ARM64 architecture, edition indexes/names, language and build metadata were verified. Before using any future generated ISO, verify and record:

- SHA-256;
- exact size;
- presence of `efi/boot/bootaa64.efi`;
- presence and architecture of `sources/boot.wim`;
- presence, architecture, count and edition IDs of `sources/install.wim`;
- whether LCU KB5135564 and .NET update were actually integrated;
- whether the version/revision is actually `28000.3779`, not just the base `28000.1` payload;
- bootability in QEMU before any physical-media or internal-install use.
