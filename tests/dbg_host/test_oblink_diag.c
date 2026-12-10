// SPDX-License-Identifier: GPL-2.0-or-later
// SPDX-FileCopyrightText: 2026 Sasha Kot
/* oblink_core.c in an OB_DIAG_BOOT image: no PUSH capability and no push window even if a host sends PUSH frames. */
#include <string.h>
#include "dbg_test.h"
#include "dbg/oblink_core.h"

static struct oblink o;
static u8 rx[OBL_FRAME_MAX], txq[1 << 16];
static char monbuf[1024];
static u8 mem[256];
#define MEM_BASE 0x80000000ull
static int writes;

static int m_exec(void *c, const char *line, char *out, u32 max, u32 *len, u64 now)
{
    (void)c; (void)line; (void)out; (void)max; (void)len; (void)now;
    return OBL_M_OK;
}
static int m_poll(void *c, char *out, u32 max, u32 *len, u64 now)
{
    (void)c; (void)out; (void)max; (void)len; (void)now;
    return OBL_M_OK;
}
static bool m_busy(void *c) { (void)c; return false; }
static bool m_win(void *c, u64 *b, u64 *s) { (void)c; *b = 0; *s = 0; return false; }
static void m_wr(void *c, u64 a, const void *p, u32 n) { (void)c; (void)a; (void)p; (void)n; writes++; }
static u32 m_crc(void *c, u64 a, u64 n) { (void)c; (void)a; (void)n; return 0; }

static void setup(void)
{
    struct oblink_ops ops = {NULL, m_exec, m_poll, m_busy, m_win, m_wr, m_crc};

    writes = 0;
    memset(mem, 0, sizeof mem);
    oblink_init(&o, &ops, "diag-build", rx, txq, sizeof txq, monbuf, sizeof monbuf);
}

static void p16(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; }
static void p32(u8 *p, u32 v) { p16(p, v); p16(p + 2, v >> 16); }
static void p64(u8 *p, u64 v) { p32(p, v); p32(p + 4, v >> 32); }
static u32 g16(const u8 *p) { return p[0] | p[1] << 8; }
static u32 g32(const u8 *p) { return g16(p) | g16(p + 2) << 16; }

static void send(u8 type, const void *pl, u32 n)
{
    static u8 f[OBL_FRAME_MAX];
    u32 len = obl_encode(f, type, pl, n);

    oblink_feed(&o, f, len, 1);
}

static bool next_frame(u8 *type, u8 *pl, u32 *len)
{
    const u8 *p;
    static u8 all[4096];
    u32 n = 0, k;

    while ((k = oblink_tx_peek(&o, &p))) {
        if (n + k > sizeof all)
            return false;
        memcpy(all + n, p, k);
        n += k;
        oblink_tx_drop(&o, k);
    }
    if (n < 12 || all[0] != 0xff || all[1] != 0xfe || all[2] != 'O' || all[3] != 'B')
        return false;
    *len = all[6] | all[7] << 8;
    if (*len > OBL_MAX_PAYLOAD || n < *len + 12)
        return false;
    *type = all[5];
    memcpy(pl, all + 8, *len);
    return true;
}

TEST(hello_does_not_advertise_push)
{
    u8 h[12] = {1, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8}, type, pl[OBL_MAX_PAYLOAD];
    u32 len;

    setup();
    send(OBL_HELLO, h, sizeof h);
    CHECK(next_frame(&type, pl, &len));
    CHECK_EQ(type, OBL_HELLO_REPLY);
    CHECK_EQ(g16(pl + 2), OBL_CAP_MON | OBL_CAP_REPLAY);
}

TEST(push_begin_is_refused_without_a_window)
{
    u8 b[28], type, pl[OBL_MAX_PAYLOAD];
    u32 len;

    setup();
    memset(b, 0, sizeof b);
    p16(b, 9);
    p64(b + 4, MEM_BASE);
    p64(b + 12, 4);
    p32(b + 20, 4);
    p32(b + 24, 0x12345678);
    send(OBL_PUSH_BEGIN, b, sizeof b);
    CHECK(next_frame(&type, pl, &len));
    CHECK_EQ(type, OBL_PUSH_ACK);
    CHECK_EQ(pl[2], OBL_PS_NO_WINDOW);
    CHECK_EQ(writes, 0);
}
