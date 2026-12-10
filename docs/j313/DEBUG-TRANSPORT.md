# J313 debug-transport evaluation

Status: host/source analysis only. No J313 hardware boot, cable test, enrollment, reboot or port-controller experiment has been run.

## Decision

Use OpenBoot's plain-USB OBLink CDC-ACM gadget as the first J313 debug transport, on `usb-drd0` behind `hpm0`, which the public J313 device tree labels as the left-back USB-C port.

Do not use Apple `debugusb`, VDM routing, native KIS, HPM arming or HPM role-fix writes in the first experiment. Do not treat internal UART as the first transport. Do not attempt an OBLink image push until basic enumeration, handshake, console replay and monitor replies are proven.

## Static J313 evidence

The sanitized reconstructed fixture contains the complete first candidate chain:

| Role | Path | Evidence |
|---|---|---|
| USB-C port controller | `/arm-io/i2c0/hpmBusManager/hpm0` | compatible `usbc,cd3217` |
| USB device/host controller | `/arm-io/usb-drd0` | compatible `usb-drd,t8103` |
| USB PHY block | `/arm-io/atc-phy0` | compatible `atc-phy,t8103` |
| USB DART | `/arm-io/dart-usb0` | compatible `dart,t8020` |
| USB DART mapper | `/arm-io/dart-usb0/mapper-usb0` | `reg` value 1 |

The same fixture gives these `usb-drd0` register windows:

- `reg[0]`: base `0x382280000`, length `0x11800`;
- `reg[3]`: base `0x382a84000`, length `0x4000`, which is the pipe-handler window used by the existing OpenBoot code;
- interrupt list `777, 778, 779, 780, 736`.

It gives `atc-phy0` `reg[0]` base `0x382a90000`, length `0x4000`, and `dart-usb0` windows at `0x382f00000` and `0x382f80000`.

The second port chain also exists (`hpm1`, `usb-drd1`, `atc-phy1`, `dart-usb1`), but it is not the first debug candidate.

Public Mu/Linux device-tree evidence maps `hpm0`/`typec0` to `usb-drd0` and labels it `USB-C Left-back`; `hpm1`/`typec1` is `USB-C Left-front`. Aura also treats `hpm0` as the DFU/debug port. These are strong static references, not yet J313 hardware proof.

## Why OBLink is the best first candidate

- OpenBoot's supported debug transport is OBLink. It is a plain CDC-ACM device (`1209:316d`) plus a framed monitor/push protocol; it does not require Apple `debugusb` or a proprietary KIS host.
- The OBLink engine is hardware-independent and host-tested through the fake-device host suite.
- OpenBoot's USB device path is derived from m1n1, whose original target family includes T8103. The code resolves `/arm-io/usb-drd0`, `/arm-io/atc-phy0`, `/arm-io/dart-usb0` and the mapper from the ADT instead of hardcoding the J313 addresses.
- The fixture's `dart-usb0` is `dart,t8020`, matching OpenBoot's older T8020-style DART backend rather than the newer T8110 layout.
- The debug DWC3 path is polled and already carries recovery/diagnostic logic. It does not depend on first validating the AIC interrupt path.
- `DBG_GADGET=1` and `OBLINK` are the normal default shape when native KIS is not explicitly enabled.

## Why not the alternatives first

### Native Apple debugusb/KIS

Aura demonstrates that Apple debug routing is useful on Apple Silicon, and OpenBoot retains experimental native-KIS pieces. But that path requires CD3217 debug-mux routing, VDM state, dockchannel behavior and a different host workflow. It adds port-controller writes and Apple-protocol dependencies before the basic AP USB device path is proven. It is a fallback research path, not the first experiment.

### UART

The fixture contains Samsung UART nodes, but a useful UART connection is internal or otherwise not a practical owner-safe cable path. UART may become a low-level forensic reference later; it is not the first transport.

### Screen-only logging

The menu/log screen is important as a fallback, but it cannot reliably capture early exceptions or automate evidence. It is supplementary, not sufficient for risky EL2 or storage work.

## Open hardware questions

These must be answered by evidence, not assumed:

1. Whether OpenBoot's PMGR power sequence correctly powers `atc-phy0`, `dart-usb0` and `usb-drd0` on J313.
2. Whether the inherited six-write USB2 PHY sequence is correct for T8103 in OpenBoot's ownership state.
3. Whether the pipe-handler dummy/mux values used by the existing code are correct for T8103 device mode.
4. Whether the T8020-style DART setup is sufficient for the DWC3 DMA window on J313.
5. Whether the CD3217 leaves the port in a data role/mux state that exposes the AP USB2 controller without extra 4CC writes.
6. Whether the first host enumeration produces a bus reset and DTR inside the hold window.
7. Whether the left-back port is the correct physical port on this exact machine.
8. Whether the reconstructed fixture matches raw runtime ADT for these nodes.

## First experiment shape

This is a pre-registration draft, not approval to run it.

### Host build

Build a no-write development object with the plain-USB hold explicitly selected and port-controller write paths off:

```sh
PATH="$HOME/venv-openboot/bin:/opt/homebrew/opt/llvm/bin:$HOME/.rustup/toolchains/stable-aarch64-apple-darwin/bin:$PATH" \
make -C openboot -j"$(sysctl -n hw.ncpu)" \
  USE_CLANG=1 MTFW_NONE=1 \
  OB_HOLD=1 OB_HOLD_PLAIN=1 OB_HPM_ARM=0 OB_HPM_ROLEFIX=0 OB_HOLD_WIN_MS=10000 \
  build/openboot.bin
```

Record the exact command, build tag and SHA-256 in `EXPERIMENTS.md` before any hardware use.

### Host setup

1. Use a data-capable USB-C cable on the left-back USB-C port of the J313 machine.
2. Start `oblinkd` before booting the test object:

```sh
~/oblink-venv/bin/python tools/oblink/oblinkd.py -v
```

3. In another shell, wait for arrival and inspect status:

```sh
python3 -m oblink ctl wait-arrival since=-1 timeout=120
python3 -m oblink ctl status
```

The host commands are examples only; the exact host, virtual environment and port-forwarding arrangement must be recorded in the experiment entry.

### Hardware prerequisite

There is no installed OpenBoot on J313 yet, so the first OBLink test cannot use the documented push/sideload workflow. That workflow assumes an already installed and holding OpenBoot. The first test must therefore be the first boot of an explicitly approved, pre-registered, no-write enrolled object or another explicitly approved chainload path. Enrollment remains a boot-policy operation and requires separate owner approval.

### Ordered success criteria

1. A USB device with VID:PID `1209:316d` enumerates on the host.
2. OBLink HELLO receives a HELLO_REPLY with the expected build id.
3. Console replay includes the hold configuration, gadget-up evidence and `verdict=debug`.
4. `python3 -m oblink ctl info` or `send-monitor cmd=ms` returns a coherent monitor response.
5. A pre-approved reset/rollback path returns the machine to macOS without disk, NVRAM or boot-policy mutation beyond the already approved enrollment.

Do not proceed to image push, sideload, EL2 guest work or storage probing until steps 1-4 are captured.

### Failure classification

Capture evidence once, then stop and classify rather than trying random variations:

| Observation | Likely layer | Next analysis |
|---|---|---|
| No USB device at all | power/PMGR, USB2 PHY, pipe handler, CD3217 routing, wrong physical port, or boot did not reach the hold | Compare screen/log evidence and read-only HPM status; audit power and PHY sequence before retrying |
| Device enumerates but no HELLO reply | DWC3 endpoint/DART/OBLink glue issue | Inspect console replay, USB event counters and host framing logs |
| HELLO works but verdict is dark | hold timing or DTR detection issue | Inspect `why=` in the hold line; adjust window or host start order deliberately |
| Boot never reaches any USB evidence | earlier memory/CPU/EL2 foundation problem | Do not iterate USB; return to minimal diagnostic logging |
| HPM reads fail | I2C power/ownership or fixture inaccuracy | Do not write HPM commands; audit I2C/HPM path first |

## First-experiment prohibitions

- No disk, GPT, NVMe, NVRAM, Recovery or boot-policy writes beyond the separately approved enrollment needed to boot the object.
- No `macvdmtool`, VDM injection or Apple debugusb routing.
- No HPM arming (`OB_HPM_ARM=1`) or role-fix writes (`OB_HPM_ROLEFIX=1`) in the first run.
- No write-capable OpenBoot build.
- No push-image or sideload handoff.
- No second-port swap, cable swap matrix or random retry loop in the same experiment; each variation needs its own recorded decision.

## Follow-up ladder after basic OBLink works

1. Repeated reboot/link stability and console replay completeness.
2. Monitor command latency and `ms` milestones.
3. Deliberate non-fatal diagnostic exception capture.
4. Push a small inert image into memory without executing it and verify CRC.
5. Only then consider sideload handoff or later debug-mux/native-KIS comparison experiments.

## Current verdict

OBLink on `usb-drd0`/left-back USB-C is the correct first J313 transport to design around. The static device chain is present and generation-compatible enough to justify a carefully bounded hardware experiment after the no-write diagnostic image and enrollment prerequisites exist. It is not yet hardware-proven, and the first experiment must distinguish early boot failure from USB power/PHY/routing failure before any risky EL2 or storage work.
