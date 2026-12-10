# J313 hardware experiment ledger

No hardware experiments have been run for this OpenBoot J313 effort.

This file is mandatory once hardware work begins. Chat history is not evidence. Record each run twice: before the run with the intended experiment, and after the run with the observed result. Never overwrite or silently reinterpret an old result; append corrections referencing the experiment ID.

## Hardware hypothesis gate

Before every hardware experiment, write `WHY THIS HYPOTHESIS:` followed by one to three concrete evidence items. Each item must explain why this cause is more likely than alternatives. If the hypothesis cannot be tied to evidence, do not run hardware.

Every run must change or test one meaningful variable unless a bundled run is explicitly justified. Do not rerun hardware without new evidence or a sharper falsifiable question.

## Pre-run template

```text
EXPERIMENT: J3X-0000
UTC:
STATUS: planned
HYPOTHESIS:
WHY THIS HYPOTHESIS:
  1.
  2.
VARIABLE:
MACHINE: MacBookAir10,1 / J313 / T8103 / 8 GiB / macOS build <record>
REPOSITORY STATE:
  branch:
  commit:
  dirty diff hash:
ARTIFACTS:
  path or name:
  sha256:
  build command:
  profile/write authority:
RECOVERY ARTIFACT:
EXPLICIT OWNER APPROVAL:
EXPECTED CHECKPOINT:
FAILURE CRITERION:
EVIDENCE TO COLLECT:
ROLLBACK PLAN:
```

## Post-run template

```text
EXPERIMENT: J3X-0000
UTC COMPLETED:
STATUS: completed / failed / inconclusive / aborted
OBSERVED:
  boot phases:
  display:
  input:
  storage:
  network/control plane:
  reset/shutdown:
LOGS/ARTIFACTS:
VERDICT: confirmed / rejected / inconclusive / superseded
NEXT EXPERIMENT:
WHY:
```

## Required artifact rules

- Record artifact SHA-256 before use.
- Record whether the artifact is no-write, read-only, write-window-capable or release-profile.
- Never use a write-capable artifact unless this ledger already links read-only and refusal evidence.
- Preserve console/debug logs before reset when possible.
- A host test or QEMU result is not a hardware result.
- Do not call a build working/stable/supported without linking the experiment that demonstrated the claim.

## Current experiment queue

No experiment is approved or scheduled.

The first candidate experiment should be a no-write diagnostic boot only after:

1. a raw-ADT/evidence path exists or is consciously not needed for the first banner test;
2. a debug/log transport plan exists;
3. rollback is documented;
4. the owner explicitly approves that exact boot-policy/hardware step.
