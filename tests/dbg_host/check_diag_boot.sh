#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# SPDX-FileCopyrightText: 2026 Sasha Kot
# OB_DIAG_BOOT's static ordering and reachability rules: the restricted stop is before firmware, display, storage,
# menu and launch setup, and the diagnostic monitor is gated before normal command dispatch.
set -u
src=openboot/src
[ -d "$src" ] || src=../../openboot/src
mk=openboot/Makefile
[ -f "$mk" ] || mk=../../openboot/Makefile
fail=0
bad() { echo "check_diag_boot: $1" >&2; fail=1; }
line() { grep -nF "$1" "$src/main.c" | head -n1 | cut -d: -f1; }

diag=$(line 'diag_main_loop();')
[ -n "$diag" ] || bad 'main.c does not enter diag_main_loop'
for later in 'fd_embed_stage(0);' 'display_init();' 'cpufreq_fixup();' 'sep_init();' 'ui_boot_start(&cur_boot_args'; do
    l=$(line "$later")
    if [ -n "$diag" ] && [ -n "$l" ] && [ "$l" -lt "$diag" ]; then
        bad "main.c: '$later' (line $l) runs before the diagnostic stop (line $diag)"
    fi
done

start=$(grep -n 'static void __attribute__((noreturn)) diag_main_loop' "$src/main.c" | cut -d: -f1)
[ -n "$start" ] || bad 'diag_main_loop definition is missing'
if [ -n "$start" ]; then
    body=$(sed -n "${start},$((start + 17))p" "$src/main.c")
    for banned in 'nvme_' 'uefi_launch(' 'usb_init(' 'display_init(' 'sep_init(' 'cpufreq_fixup(' 'hpm_arm_poll('; do
        echo "$body" | grep -F "$banned" && bad "diag_main_loop reaches forbidden text '$banned'"
    done
    echo "$body" | grep -q 'dbg_mbox_service();' || bad 'diag_main_loop does not service the mailbox'
    echo "$body" | grep -q 'main_hb++' || bad 'diag_main_loop does not keep the main heartbeat'
fi

grep -q '#include "dbg/diag_policy.h"' "$src/dbg/dbg_mon.c" || bad 'dbg_mon.c does not include diag_policy.h'
gate=$(grep -n 'diag_mon_allowed(argc, argv)' "$src/dbg/dbg_mon.c" | cut -d: -f1)
loop=$(grep -n 'for (u32 i = 0; i < sizeof mbox_cmds' "$src/dbg/dbg_mon.c" | cut -d: -f1)
[ -n "$gate" ] || bad 'dbg_mon.c has no diagnostic command gate'
[ -n "$loop" ] || bad 'dbg_mon.c command dispatch not found'
if [ -n "$gate" ] && [ -n "$loop" ] && [ "$gate" -gt "$loop" ]; then
    bad 'the diagnostic command gate is after normal command dispatch'
fi

grep -q 'OB_DIAG_BOOT ?= 0' "$mk" || bad 'Makefile does not default OB_DIAG_BOOT to 0'
grep -q 'DBG_CFG_VAL += OB_DIAG_BOOT=$(OB_DIAG_BOOT)' "$mk" || bad 'Makefile does not publish OB_DIAG_BOOT in dbg_cfg.h'
grep -q 'OB_DIAG_BOOT=1 is a no-write diagnostic profile' "$mk" || bad 'Makefile does not refuse a write-capable diagnostic build'
grep -q 'OB_DIAG_BOOT=1 is a development diagnostic profile' "$mk" || bad 'Makefile does not refuse a release diagnostic build'
grep -q 'dbg/diag_policy.o' "$mk" || bad 'Makefile does not link diag_policy.o for diagnostic builds'

if [ "$fail" -eq 0 ]; then
    echo 'check_diag_boot: ok'
fi
exit "$fail"
