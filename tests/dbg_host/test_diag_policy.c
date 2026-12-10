// SPDX-License-Identifier: GPL-2.0-or-later
// SPDX-FileCopyrightText: 2026 Sasha Kot
/* diag_policy.c: the diagnostic monitor whitelist admits observation and controlled reset only. */
#include "dbg_test.h"
#include "dbg/diag_policy.h"

static bool allow(const char *a)
{
    char *av[] = {(char *)a};

    return diag_mon_allowed(1, av);
}

TEST(safe_status_commands_are_allowed)
{
    const char *names[] = {"help", "info", "ms", "wait", "log", "dbglog", "base", "bootargs", "el2diag", "cpus"};

    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
        CHECK(allow(names[i]));
}

TEST(usb_status_is_allowed_but_actions_are_not)
{
    char *status[] = {(char *)"usb"};
    char *reset[] = {(char *)"usb", (char *)"reset"};

    CHECK(diag_mon_allowed(1, status));
    CHECK(!diag_mon_allowed(2, reset));
}

TEST(controlled_reboot_is_the_only_reboot_form)
{
    char *reboot[] = {(char *)"reboot"};
    char *wdt[] = {(char *)"reboot", (char *)"wdt"};

    CHECK(diag_mon_allowed(1, reboot));
    CHECK(!diag_mon_allowed(2, wdt));
}

TEST(action_probe_write_and_launch_commands_are_refused)
{
    const char *names[] = {"nvme", "sideload", "uefi", "wr32", "rd32", "crc32", "input", "obhid", "native", "hwprobe", "call", "obset"};

    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
        CHECK(!allow(names[i]));
    CHECK(!diag_mon_allowed(0, NULL));
}
