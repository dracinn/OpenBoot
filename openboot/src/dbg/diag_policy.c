/* SPDX-License-Identifier: GPL-2.0-or-later */
/* SPDX-FileCopyrightText: 2026 Sasha Kot */
/* OB_DIAG_BOOT leaves the monitor for observation and controlled reset only. This whitelist is deliberately
 * narrower than "read-only": even reads of arbitrary MMIO can have hardware side effects, so diagnostic images
 * expose named status commands rather than generic rd/crc/probe/launch commands. */

#include "diag_policy.h"

#include <string.h>

static bool one(const char *a, const char *b)
{
    return !strcmp(a, b);
}

bool diag_mon_allowed(int argc, char * const argv[])
{
    static const char *const safe[] = {
        "help", "info", "ms", "wait", "log", "dbglog", "base", "bootargs", "el2diag", "cpus",
    };

    if (argc < 1 || !argv || !argv[0])
        return false;
    for (unsigned i = 0; i < sizeof safe / sizeof safe[0]; i++)
        if (one(argv[0], safe[i]))
            return true;
    if (one(argv[0], "usb"))
        return argc == 1; /* no `usb reset` or other action */
    if (one(argv[0], "reboot"))
        return argc == 1; /* the controlled rollback action; no alternate mode words */
    return false;
}
