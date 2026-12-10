/* SPDX-License-Identifier: GPL-2.0-or-later */
/* SPDX-FileCopyrightText: 2026 Sasha Kot */
/* The diagnostic profile's monitor-command whitelist (diag_policy.c). Pure: no I/O. */

#ifndef DIAG_POLICY_H
#define DIAG_POLICY_H

#include <stdbool.h>

/* true when the tokenized monitor command is allowed in an OB_DIAG_BOOT image. */
bool diag_mon_allowed(int argc, char * const argv[]);

#endif
