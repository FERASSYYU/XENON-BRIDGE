/*
 * XENON-BRIDGE host-side protocol tests.
 * Every check prints: test name, expected, actual, PASS/FAIL, source location.
 * Exit status is non-zero if any check fails. These tests do NOT prove the Xbox plugin works.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../../src/core/xb_rndis.h"
#include "../../src/core/xb_usbdesc.h"
#include "../../src/core/xb_sm.h"
#include "../../src/core/xb_diag.h"
#include "../../src/core/xb_packet_queue.h"

static int g_total, g_fail;
static const char *g_test = "";

#define TEST(name) static void name(void)
#define RUN(name) do { g_test = #name; name(); } while (0)

static void report(int ok, long long exp, long long act, const char *expr, const char *file, int line)
{
    g_total++;
    if (!ok) g_fail++;
    printf("%s | %s | expected=%lld actual=%lld | %s | %s:%d\n", ok ? "PASS" : "FAIL", g_test, exp, act, expr, file, line);
}
#define EXPECT_EQ(exp, act) do { long long e_ = (long long)(exp), a_ = (long long)(act); \
    report(e_ == a_, e_, a_, #act, __FILE__, __LINE__); } while (0)
#define EXPECT_TRUE(c) do { int c_ = (c) ? 1 : 0; report(c_, 1, c_, #c, __FILE__, __LINE__); } while (0)

static void le32(uint8_t *p, uint32_t v) { xb_put_le32(p, v); }

/* ---------- serialization ---------- */
TEST(build_init_layout)
{
    uint8_t b[64]; size_t n = 0;
    EXPECT_EQ(XB_OK, xb_rndis_build_init(b, sizeof b, 7, 0x4000, &n));
    EXPECT_EQ(24, n);
    EXPECT_EQ(RNDIS_MSG_INIT, xb_get_le32(b));
    EXPECT_EQ(24, xb_get_le32(b + 4));
    EXPECT_EQ(7, xb_get_le32(b + 8));
    EXPECT_EQ(1, xb_get_le32(b + 12));
    EXPECT_EQ(0, xb_get_le32(b + 16));
    EXPECT_EQ(0x4000, xb_get_le32(b + 20));
    /* byte-exact little-endian check, independent of host endianness */
    EXPECT_EQ(0x02, b[0]); EXPECT_EQ(0x00, b[3]); EXPECT_EQ(24, b[4]);
}
TEST(build_query_and_set_layout)
{
    uint8_t b[64]; size_t n = 0; const uint8_t f[4] = { 0x0F, 0, 0, 0 };
    EXPECT_EQ(XB_OK, xb_rndis_build_query(b, sizeof b, 2, RNDIS_OID_802_3_PERMANENT_ADDRESS, NULL, 0, &n));
    EXPECT_EQ(28, n);
    EXPECT_EQ(RNDIS_OID_802_3_PERMANENT_ADDRESS, xb_get_le32(b + 12));
    EXPECT_EQ(20, xb_get_le32(b + 20)); /* offset counted from request_id */
    EXPECT_EQ(XB_OK, xb_rndis_build_set(b, sizeof b, 3, RNDIS_OID_GEN_CURRENT_PACKET_FILTER, f, 4, &n));
    EXPECT_EQ(32, n);
    EXPECT_EQ(32, xb_get_le32(b + 4));
    EXPECT_EQ(4, xb_get_le32(b + 16));
    EXPECT_EQ(0x0F, b[28]);
}
TEST(build_rejects_bad_args)
{
    uint8_t b[16]; size_t n = 0;
    EXPECT_EQ(XB_ERR_BUFFER_TOO_SMALL, xb_rndis_build_init(b, 8, 1, 1, &n));
    EXPECT_EQ(XB_ERR_BAD_ARG, xb_rndis_build_init(NULL, 100, 1, 1, &n));
    EXPECT_EQ(XB_ERR_BAD_ARG, xb_rndis_build_set(b, sizeof b, 1, 1, NULL, 4, &n));
    {
        uint8_t big[2048]; static const uint8_t info[2048] = { 0 };
        EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_build_set(big, sizeof big, 1, 1, info, 0xFFFFFFF0u, &n));
        EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_build_set(big, sizeof big, 1, 1, info, 1100, &n));
    }
}
TEST(build_keepalive_reset_halt)
{
    uint8_t b[32]; size_t n = 0;
    EXPECT_EQ(XB_OK, xb_rndis_build_keepalive_c(b, sizeof b, 9, RNDIS_STATUS_SUCCESS, &n));
    EXPECT_EQ(16, n); EXPECT_EQ(RNDIS_MSG_KEEPALIVE_C, xb_get_le32(b));
    EXPECT_EQ(XB_OK, xb_rndis_build_reset(b, sizeof b, &n));
    EXPECT_EQ(12, n); EXPECT_EQ(RNDIS_MSG_RESET, xb_get_le32(b));
    EXPECT_EQ(XB_OK, xb_rndis_build_halt(b, sizeof b, 4, &n));
    EXPECT_EQ(RNDIS_MSG_HALT, xb_get_le32(b));
}

/* ---------- response parsing ---------- */
static size_t make_init_c(uint8_t *b, uint32_t id, uint32_t status)
{
    memset(b, 0, 52);
    le32(b, RNDIS_MSG_INIT_C); le32(b + 4, 52); le32(b + 8, id); le32(b + 12, status);
    le32(b + 16, 1); le32(b + 20, 0); le32(b + 36, 0x4000); le32(b + 40, 3);
    return 52;
}
TEST(parse_init_complete)
{
    uint8_t b[52]; xb_rndis_init_c c; size_t n = make_init_c(b, 5, 0);
    EXPECT_EQ(XB_OK, xb_rndis_parse_init_c(b, n, &c));
    EXPECT_EQ(5, c.request_id); EXPECT_EQ(0, c.status); EXPECT_EQ(0x4000, c.max_transfer_size);
    EXPECT_EQ(3, c.packet_alignment);
}
TEST(parse_init_truncated_and_wrong_type)
{
    uint8_t b[52]; xb_rndis_init_c c; size_t n = make_init_c(b, 5, 0);
    EXPECT_EQ(XB_ERR_TRUNCATED, xb_rndis_parse_init_c(b, 7, &c));
    EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_parse_init_c(b, n - 1, &c)); /* msg_len 52 > 51 */
    le32(b, RNDIS_MSG_QUERY_C);
    EXPECT_EQ(XB_ERR_BAD_TYPE, xb_rndis_parse_init_c(b, n, &c));
    le32(b, RNDIS_MSG_INIT_C); le32(b + 4, 40); /* declared shorter than the fixed structure */
    EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_parse_init_c(b, n, &c));
}
static size_t make_query_c(uint8_t *b, uint32_t id, uint32_t status, uint32_t ilen, uint32_t ioff, uint32_t total)
{
    memset(b, 0, total);
    le32(b, RNDIS_MSG_QUERY_C); le32(b + 4, total); le32(b + 8, id); le32(b + 12, status);
    le32(b + 16, ilen); le32(b + 20, ioff);
    return total;
}
TEST(parse_query_complete_mac)
{
    uint8_t b[64]; xb_rndis_query_c q; const uint8_t mac[6] = { 2, 0x11, 0x22, 0x33, 0x44, 0x55 };
    size_t n = make_query_c(b, 3, 0, 6, 16, 30); /* payload at 8+16 = 24 */
    memcpy(b + 24, mac, 6);
    EXPECT_EQ(XB_OK, xb_rndis_parse_query_c(b, n, &q));
    EXPECT_EQ(6, q.info_len);
    EXPECT_TRUE(q.info != NULL && memcmp(q.info, mac, 6) == 0);
}
TEST(parse_query_complete_rejects_bad_offsets)
{
    uint8_t b[64]; xb_rndis_query_c q; size_t n;
    n = make_query_c(b, 1, 0, 6, 100, 30);          EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_parse_query_c(b, n, &q));
    n = make_query_c(b, 1, 0, 40, 16, 30);          EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_parse_query_c(b, n, &q));
    n = make_query_c(b, 1, 0, 6, 0, 30);            EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_parse_query_c(b, n, &q)); /* overlaps header */
    n = make_query_c(b, 1, 0, 0xFFFFFFFFu, 16, 30); EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_parse_query_c(b, n, &q)); /* overflow of off+len */
    n = make_query_c(b, 1, 0, 6, 0xFFFFFFFFu, 30);  EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_parse_query_c(b, n, &q));
}
TEST(parse_query_complete_device_error_ignores_payload)
{
    uint8_t b[64]; xb_rndis_query_c q; size_t n = make_query_c(b, 1, RNDIS_STATUS_NOT_SUPPORTED, 0xFFFFFFFFu, 0xFFFFFFFFu, 24);
    EXPECT_EQ(XB_OK, xb_rndis_parse_query_c(b, n, &q));
    EXPECT_EQ(RNDIS_STATUS_NOT_SUPPORTED, q.status); EXPECT_EQ(0, q.info_len); EXPECT_TRUE(q.info == NULL);
}
TEST(parse_set_keepalive_reset_indicate)
{
    uint8_t b[32]; xb_rndis_simple_c s; xb_rndis_reset_c r; uint32_t id, st;
    memset(b, 0, sizeof b);
    le32(b, RNDIS_MSG_SET_C); le32(b + 4, 16); le32(b + 8, 6); le32(b + 12, 0);
    EXPECT_EQ(XB_OK, xb_rndis_parse_set_c(b, 16, &s)); EXPECT_EQ(6, s.request_id);
    le32(b, RNDIS_MSG_KEEPALIVE_C);
    EXPECT_EQ(XB_OK, xb_rndis_parse_keepalive_c(b, 16, &s));
    le32(b, RNDIS_MSG_KEEPALIVE); le32(b + 4, 12);
    EXPECT_EQ(XB_OK, xb_rndis_parse_keepalive(b, 12, &id)); EXPECT_EQ(6, id);
    le32(b, RNDIS_MSG_RESET_C); le32(b + 4, 16); le32(b + 8, 0); le32(b + 12, 1);
    EXPECT_EQ(XB_OK, xb_rndis_parse_reset_c(b, 16, &r)); EXPECT_EQ(1, r.addressing_lost);
    le32(b, RNDIS_MSG_INDICATE); le32(b + 4, 12); le32(b + 8, RNDIS_STATUS_MEDIA_DISCONNECT);
    EXPECT_EQ(XB_OK, xb_rndis_parse_indicate(b, 12, &st)); EXPECT_EQ(RNDIS_STATUS_MEDIA_DISCONNECT, st);
}

/* ---------- packets ---------- */
static uint8_t frame_a[60], frame_b[100];
static void fill_frames(void)
{
    size_t i;
    for (i = 0; i < sizeof frame_a; i++) frame_a[i] = (uint8_t)i;
    for (i = 0; i < sizeof frame_b; i++) frame_b[i] = (uint8_t)(0xFF - i);
}
TEST(packet_roundtrip_and_multi)
{
    uint8_t buf[512]; size_t n1 = 0, n2 = 0, pos = 0; xb_rndis_frame f;
    fill_frames();
    EXPECT_EQ(XB_OK, xb_rndis_build_packet(buf, sizeof buf, frame_a, sizeof frame_a, 1518, &n1));
    EXPECT_EQ(XB_OK, xb_rndis_build_packet(buf + n1, sizeof buf - n1, frame_b, sizeof frame_b, 1518, &n2));
    EXPECT_EQ(44 + 60, n1);
    EXPECT_EQ(XB_OK, xb_rndis_next_packet(buf, n1 + n2, &pos, 1518, &f));
    EXPECT_EQ(60, f.frame_len); EXPECT_TRUE(memcmp(f.frame, frame_a, 60) == 0);
    EXPECT_EQ(XB_OK, xb_rndis_next_packet(buf, n1 + n2, &pos, 1518, &f));
    EXPECT_EQ(100, f.frame_len); EXPECT_TRUE(memcmp(f.frame, frame_b, 100) == 0);
    EXPECT_EQ(XB_END, xb_rndis_next_packet(buf, n1 + n2, &pos, 1518, &f));
}
TEST(packet_rejects_invalid)
{
    uint8_t buf[256]; size_t n = 0, pos; xb_rndis_frame f;
    fill_frames();
    xb_rndis_build_packet(buf, sizeof buf, frame_a, sizeof frame_a, 1518, &n);

    pos = 0; EXPECT_EQ(XB_ERR_TRUNCATED, xb_rndis_next_packet(buf, 20, &pos, 1518, &f)); EXPECT_EQ(20, pos);
    pos = 0; EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_next_packet(buf, n - 1, &pos, 1518, &f)); /* msg_len > buffer */
    { uint8_t t[256]; memcpy(t, buf, n);
      le32(t, RNDIS_MSG_INIT_C);          pos = 0; EXPECT_EQ(XB_ERR_BAD_TYPE, xb_rndis_next_packet(t, n, &pos, 1518, &f));
      memcpy(t, buf, n); le32(t + 4, 0);  pos = 0; EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_next_packet(t, n, &pos, 1518, &f)); /* msg_len 0: no infinite loop */
      memcpy(t, buf, n); le32(t + 8, 200);pos = 0; EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_next_packet(t, n, &pos, 1518, &f));
      memcpy(t, buf, n); le32(t + 8, 0xFFFFFFFFu); pos = 0; EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_next_packet(t, n, &pos, 1518, &f)); /* overflow */
      memcpy(t, buf, n); le32(t + 8, 10);  pos = 0; EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_next_packet(t, n, &pos, 1518, &f)); /* data overlaps header */
      memcpy(t, buf, n); le32(t + 12, 0xFFFFFFF0u); pos = 0; EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_next_packet(t, n, &pos, 1518, &f)); /* oversized */
      memcpy(t, buf, n); le32(t + 12, 5);  pos = 0; EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_next_packet(t, n, &pos, 1518, &f)); /* shorter than Ethernet header */
      memcpy(t, buf, n); le32(t + 20, 4); le32(t + 16, 0x7FFFFFFFu); pos = 0; EXPECT_EQ(XB_ERR_BAD_OFFSET, xb_rndis_next_packet(t, n, &pos, 1518, &f)); /* bad OOB region */
    }
    { size_t i = 0; uint8_t big[2000] = { 0 }; EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_rndis_build_packet(big, sizeof big, big, 1600, 1518, &i)); }
}
TEST(packet_trailing_garbage_is_error_not_loop)
{
    uint8_t buf[256]; size_t n = 0, pos = 0, calls = 0; xb_rndis_frame f; xb_status s;
    fill_frames();
    xb_rndis_build_packet(buf, sizeof buf, frame_a, sizeof frame_a, 1518, &n);
    memset(buf + n, 0xAB, 10);
    do { s = xb_rndis_next_packet(buf, n + 10, &pos, 1518, &f); calls++; } while (s == XB_OK && calls < 10);
    EXPECT_EQ(XB_ERR_TRUNCATED, s); EXPECT_EQ(2, calls);
}

/* ---------- request tracking ---------- */
TEST(request_tracker_matching)
{
    xb_req_tracker t; uint32_t id = 0, id2 = 0;
    xb_req_init(&t);
    EXPECT_EQ(XB_OK, xb_req_begin(&t, RNDIS_MSG_QUERY, 1000, 500, &id));
    EXPECT_EQ(1, id);
    EXPECT_EQ(XB_ERR_BUSY, xb_req_begin(&t, RNDIS_MSG_SET, 1000, 500, &id2));
    EXPECT_EQ(XB_ERR_UNEXPECTED, xb_req_complete(&t, RNDIS_MSG_QUERY_C, 99));     /* wrong id */
    EXPECT_EQ(XB_ERR_UNEXPECTED, xb_req_complete(&t, RNDIS_MSG_SET_C, id));       /* wrong type */
    EXPECT_EQ(XB_OK, xb_req_complete(&t, RNDIS_MSG_QUERY_C, id));
    EXPECT_EQ(XB_ERR_UNEXPECTED, xb_req_complete(&t, RNDIS_MSG_QUERY_C, id));     /* repeated response */
    EXPECT_EQ(XB_OK, xb_req_begin(&t, RNDIS_MSG_SET, 1000, 500, &id2));
    EXPECT_EQ(2, id2);
}
TEST(request_tracker_reset_has_no_id)
{
    xb_req_tracker t; uint32_t id = 55;
    xb_req_init(&t);
    EXPECT_EQ(XB_OK, xb_req_begin(&t, RNDIS_MSG_RESET, 0, 100, &id));
    EXPECT_EQ(0, id);
    EXPECT_EQ(XB_OK, xb_req_complete(&t, RNDIS_MSG_RESET_C, 0));
}
TEST(request_tracker_timeout_and_wraparound)
{
    xb_req_tracker t; uint32_t id;
    xb_req_init(&t);
    EXPECT_EQ(0, xb_req_timed_out(&t, 5));                 /* nothing pending */
    xb_req_begin(&t, RNDIS_MSG_QUERY, 0xFFFFFF00u, 0x200, &id); /* deadline wraps to 0x100 */
    EXPECT_EQ(0, xb_req_timed_out(&t, 0xFFFFFFF0u));
    EXPECT_EQ(0, xb_req_timed_out(&t, 0x000000FFu));
    EXPECT_EQ(1, xb_req_timed_out(&t, 0x00000100u));
    xb_req_cancel(&t);
    EXPECT_EQ(0, xb_req_timed_out(&t, 0x1000u));
}
TEST(request_id_never_zero_after_wrap)
{
    xb_req_tracker t; uint32_t id;
    xb_req_init(&t); t.next_id = 0xFFFFFFFFu;
    xb_req_begin(&t, RNDIS_MSG_QUERY, 0, 1, &id); EXPECT_EQ(0xFFFFFFFFu, id);
    xb_req_complete(&t, RNDIS_MSG_QUERY_C, id);
    xb_req_begin(&t, RNDIS_MSG_QUERY, 0, 1, &id); EXPECT_EQ(1, id);
}

/* ---------- state machine ---------- */
static void walk_to_link_up(xb_sm *sm)
{
    static const xb_event path[] = { XB_EV_DEV_ARRIVED, XB_EV_IFACE_MATCHED, XB_EV_CTRL_OK, XB_EV_INIT_OK,
        XB_EV_PARAMS_OK, XB_EV_FILTER_OK, XB_EV_DATA_STARTED, XB_EV_LINK_UP };
    size_t i;
    for (i = 0; i < sizeof path / sizeof path[0]; i++) xb_sm_handle(sm, path[i]);
}
TEST(sm_happy_path)
{
    xb_sm sm; xb_sm_init(&sm);
    EXPECT_EQ(XB_ST_DETACHED, sm.state);
    walk_to_link_up(&sm);
    EXPECT_EQ(XB_ST_LINK_UP, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_LINK_DOWN)); EXPECT_EQ(XB_ST_LINK_DOWN, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_LINK_UP));   EXPECT_EQ(XB_ST_LINK_UP, sm.state);
}
TEST(sm_illegal_transitions_rejected)
{
    xb_sm sm; xb_sm_init(&sm);
    EXPECT_EQ(XB_ERR_ILLEGAL_TRANSITION, xb_sm_handle(&sm, XB_EV_INIT_OK));
    EXPECT_EQ(XB_ERR_ILLEGAL_TRANSITION, xb_sm_handle(&sm, XB_EV_LINK_UP));
    EXPECT_EQ(XB_ERR_ILLEGAL_TRANSITION, xb_sm_handle(&sm, XB_EV_DEV_REMOVED));
    EXPECT_EQ(XB_ST_DETACHED, sm.state); EXPECT_EQ(3, sm.rejected_events);
    xb_sm_handle(&sm, XB_EV_DEV_ARRIVED);
    EXPECT_EQ(XB_ERR_ILLEGAL_TRANSITION, xb_sm_handle(&sm, XB_EV_DATA_STARTED));
    EXPECT_EQ(XB_ST_DISCOVERED, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_IFACE_REJECTED)); EXPECT_EQ(XB_ST_DETACHED, sm.state);
}
TEST(sm_recovery_and_budget)
{
    xb_sm sm; int i; xb_sm_init(&sm); walk_to_link_up(&sm);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_ERROR_RECOVERABLE)); EXPECT_EQ(XB_ST_RECOVERING, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_RESET_REQUESTED));   EXPECT_EQ(XB_ST_RESETTING, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_RESET_DONE));        EXPECT_EQ(XB_ST_CONTROL_READY, sm.state);
    /* repeated failure without ever reaching LINK_UP exhausts the budget */
    for (i = 0; i < 5 && sm.state != XB_ST_FAILED; i++) xb_sm_handle(&sm, XB_EV_ERROR_RECOVERABLE);
    EXPECT_EQ(XB_ST_FAILED, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_DEV_ARRIVED)); /* retry after re-plug */
    EXPECT_EQ(XB_ST_DISCOVERED, sm.state); EXPECT_EQ(0, sm.recoveries);
}
TEST(sm_removal_and_shutdown)
{
    xb_sm sm; xb_sm_init(&sm); walk_to_link_up(&sm);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_DEV_REMOVED)); EXPECT_EQ(XB_ST_DETACHED, sm.state);
    walk_to_link_up(&sm);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_SHUTDOWN)); EXPECT_EQ(XB_ST_SHUTTING_DOWN, sm.state);
    EXPECT_EQ(XB_ERR_ILLEGAL_TRANSITION, xb_sm_handle(&sm, XB_EV_DEV_ARRIVED)); /* no new work while shutting down */
    EXPECT_EQ(XB_ERR_ILLEGAL_TRANSITION, xb_sm_handle(&sm, XB_EV_DEV_REMOVED)); /* shutdown must finish first */
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_SHUTDOWN_DONE)); EXPECT_EQ(XB_ST_DETACHED, sm.state);
}
TEST(sm_fatal_error)
{
    xb_sm sm; xb_sm_init(&sm); walk_to_link_up(&sm);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_ERROR_FATAL)); EXPECT_EQ(XB_ST_FAILED, sm.state);
    EXPECT_EQ(XB_OK, xb_sm_handle(&sm, XB_EV_DEV_REMOVED)); EXPECT_EQ(XB_ST_DETACHED, sm.state);
}
TEST(sm_no_event_corrupts_state)
{
    xb_sm sm; int s, e;
    for (s = 0; s < XB_ST_COUNT; s++) for (e = 0; e < XB_EV_COUNT; e++) {
        sm.state = (xb_state)s; sm.recoveries = 0; sm.rejected_events = 0;
        xb_sm_handle(&sm, (xb_event)e);
        if (!((unsigned)sm.state < XB_ST_COUNT)) { EXPECT_TRUE(0); return; }
    }
    EXPECT_TRUE(1);
}

/* ---------- USB descriptors ---------- */
/* Representative layout of an Android RNDIS-only configuration (E0/01/03 control, CDC data).
 * Synthetic example built from the public descriptor structure, NOT a capture from a real phone. */
static const uint8_t cfg_rndis[] = {
    9, 2, 0x4B, 0, 2, 1, 0, 0xC0, 0x32,
    8, 0x0B, 0, 2, 0xE0, 0x01, 0x03, 0,                    /* IAD */
    9, 4, 0, 0, 1, 0xE0, 0x01, 0x03, 0,                    /* control iface 0 */
    5, 0x24, 0x00, 0x10, 0x01,                             /* CDC header */
    5, 0x24, 0x06, 0x00, 0x01,                             /* union: control 0, data 1 */
    7, 5, 0x81, 3, 8, 0, 9,                                /* interrupt IN 0x81 */
    9, 4, 1, 0, 2, 0x0A, 0x00, 0x00, 0,                    /* data iface 1 */
    7, 5, 0x82, 2, 0x00, 0x02, 0,                          /* bulk IN 0x82, 512 */
    7, 5, 0x03, 2, 0x00, 0x02, 0                           /* bulk OUT 0x03, 512 */
};
TEST(usb_find_rndis_basic)
{
    xb_rndis_function f; uint8_t c[sizeof cfg_rndis]; memcpy(c, cfg_rndis, sizeof c);
    c[2] = (uint8_t)sizeof c; /* wTotalLength must match the actual blob */
    EXPECT_EQ(XB_OK, xb_usb_find_rndis(c, sizeof c, &f));
    EXPECT_EQ(0, f.control_iface); EXPECT_EQ(1, f.data_iface);
    EXPECT_EQ(0x81, f.intr_in_addr); EXPECT_EQ(0x82, f.bulk_in_addr); EXPECT_EQ(0x03, f.bulk_out_addr);
    EXPECT_EQ(512, f.bulk_in_max_packet); EXPECT_EQ(1, f.config_value);
}
TEST(usb_find_rndis_renumbered_interfaces)
{
    /* Same function at interface numbers 3/4 with endpoint addresses changed: nothing may be hardcoded. */
    xb_rndis_function f; uint8_t c[sizeof cfg_rndis]; memcpy(c, cfg_rndis, sizeof c);
    c[2] = (uint8_t)sizeof c;
    /* Byte offsets in cfg_rndis: control iface @17, union @31, data iface @43, bulk IN @52, bulk OUT @59. */
    c[17 + 2] = 3;                 /* control bInterfaceNumber */
    c[31 + 3] = 3; c[31 + 4] = 4;  /* union: control 3, data 4 */
    c[43 + 2] = 4;                 /* data bInterfaceNumber */
    c[52 + 2] = 0x85; c[59 + 2] = 0x06;
    EXPECT_EQ(XB_OK, xb_usb_find_rndis(c, sizeof c, &f));
    EXPECT_EQ(3, f.control_iface); EXPECT_EQ(4, f.data_iface);
    EXPECT_EQ(0x85, f.bulk_in_addr); EXPECT_EQ(0x06, f.bulk_out_addr);
}
TEST(usb_find_rndis_not_found_and_malformed)
{
    xb_rndis_function f; uint8_t c[sizeof cfg_rndis]; memcpy(c, cfg_rndis, sizeof c);
    c[2] = (uint8_t)sizeof c;
    EXPECT_EQ(XB_ERR_TRUNCATED, xb_usb_find_rndis(c, 5, &f));
    c[1] = 4;                      EXPECT_EQ(XB_ERR_BAD_TYPE, xb_usb_find_rndis(c, sizeof c, &f)); c[1] = 2;
    c[17 + 5] = 0xFF;              EXPECT_EQ(XB_ERR_NOT_FOUND, xb_usb_find_rndis(c, sizeof c, &f)); /* control iface class changed */
    memcpy(c, cfg_rndis, sizeof c); c[2] = (uint8_t)sizeof c;
    c[9] = 0;                      EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_usb_find_rndis(c, sizeof c, &f)); /* zero-length descriptor: no infinite loop */
    memcpy(c, cfg_rndis, sizeof c); c[2] = (uint8_t)sizeof c;
    c[9] = 250;                    EXPECT_EQ(XB_ERR_BAD_LENGTH, xb_usb_find_rndis(c, sizeof c, &f)); /* runs past buffer */
}
TEST(usb_find_rndis_needs_bulk_pair)
{
    xb_rndis_function f; uint8_t c[sizeof cfg_rndis]; memcpy(c, cfg_rndis, sizeof c);
    c[2] = (uint8_t)sizeof c;
    c[sizeof c - 7 + 2] = 0x84; /* second bulk endpoint becomes IN too: no OUT endpoint */
    EXPECT_EQ(XB_ERR_NOT_FOUND, xb_usb_find_rndis(c, sizeof c, &f));
}

/* ---------- packet queue regression ---------- */
TEST(packet_queue_skips_corrupt_slot)
{
    xb_packet_queue q; const uint8_t *pkt = NULL; uint32_t len = 0; uint8_t out[8]; uint32_t got = 0;
    static const uint8_t good[4] = { 1, 2, 3, 4 };
    xb_packet_queue_init(&q);
    EXPECT_EQ(1, xb_packet_queue_push(&q, good, sizeof good));
    q.slots[q.tail & XB_PACKET_QUEUE_MASK].length = 0u;   /* simulate a corrupt head slot */
    EXPECT_EQ(0, xb_packet_queue_peek_read(&q, &pkt, &len));
    EXPECT_EQ(0, xb_packet_queue_count(&q));               /* corrupt slot was discarded */
    EXPECT_EQ(1, xb_packet_queue_push(&q, good, sizeof good));
    EXPECT_EQ(1, xb_packet_queue_pop(&q, out, sizeof out, &got));
    EXPECT_EQ(4, got);
    EXPECT_EQ(3, out[2]);
}

/* ---------- diagnostics ---------- */
TEST(diag_counters)
{
    xb_diag d; xb_diag_init(&d);
    xb_diag_rx(&d, 60); xb_diag_rx(&d, 100); xb_diag_tx(&d, 42);
    xb_diag_rx_malformed(&d, XB_ERR_BAD_OFFSET);
    xb_diag_error(&d, XB_ERR_DEVICE_STATUS, RNDIS_STATUS_FAILURE);
    EXPECT_EQ(2, d.rx_packets); EXPECT_EQ(160, d.rx_bytes); EXPECT_EQ(1, d.tx_packets);
    EXPECT_EQ(1, d.rx_dropped_malformed); EXPECT_EQ(2, d.error_count);
    EXPECT_EQ(XB_ERR_DEVICE_STATUS, d.last_error); EXPECT_EQ(RNDIS_STATUS_FAILURE, d.last_device_status);
}

/* ---------- deterministic mutation fuzzing (run these under ASan/UBSan in CI) ---------- */
static uint32_t rng_state = 0x1234567u;
static uint32_t rnd(void) { rng_state = rng_state * 1664525u + 1013904223u; return rng_state >> 8; }

TEST(fuzz_lite_parsers_never_crash)
{
    uint8_t seed[3][128]; size_t seed_len[3], it;
    uint8_t m[160]; size_t n = 0;
    fill_frames();
    seed_len[0] = make_init_c(seed[0], 1, 0);
    seed_len[1] = make_query_c(seed[1], 1, 0, 6, 16, 30);
    xb_rndis_build_packet(seed[2], sizeof seed[2], frame_a, 60, 1518, &n);
    seed_len[2] = n;
    for (it = 0; it < 200000; it++) {
        size_t s = rnd() % 3, len = seed_len[s], k, flips = 1 + rnd() % 4;
        xb_rndis_init_c ic; xb_rndis_query_c qc; xb_rndis_simple_c sc; xb_rndis_reset_c rc;
        xb_rndis_frame fr; size_t pos = 0, guard = 0; uint32_t u32; xb_rndis_function fn;
        memcpy(m, seed[s], len);
        for (k = 0; k < flips; k++) m[rnd() % len] = (uint8_t)rnd();
        if (rnd() % 4 == 0) len = rnd() % (len + 1);
        xb_rndis_parse_init_c(m, len, &ic);
        xb_rndis_parse_query_c(m, len, &qc);
        xb_rndis_parse_set_c(m, len, &sc);
        xb_rndis_parse_keepalive_c(m, len, &sc);
        xb_rndis_parse_keepalive(m, len, &u32);
        xb_rndis_parse_reset_c(m, len, &rc);
        xb_rndis_parse_indicate(m, len, &u32);
        while (xb_rndis_next_packet(m, len, &pos, 1518, &fr) == XB_OK && guard++ < 1000) {
            /* returned frame must lie inside the input */
            if (fr.frame < m || fr.frame + fr.frame_len > m + len) { EXPECT_TRUE(0); return; }
        }
        {   uint8_t d[sizeof cfg_rndis]; memcpy(d, cfg_rndis, sizeof d);
            for (k = 0; k < flips; k++) d[rnd() % sizeof d] = (uint8_t)rnd();
            xb_usb_find_rndis(d, rnd() % (sizeof d + 1), &fn);
        }
    }
    EXPECT_TRUE(1); /* reaching this line without a sanitizer abort is the assertion */
}

int main(void)
{
    RUN(build_init_layout);
    RUN(build_query_and_set_layout);
    RUN(build_rejects_bad_args);
    RUN(build_keepalive_reset_halt);
    RUN(parse_init_complete);
    RUN(parse_init_truncated_and_wrong_type);
    RUN(parse_query_complete_mac);
    RUN(parse_query_complete_rejects_bad_offsets);
    RUN(parse_query_complete_device_error_ignores_payload);
    RUN(parse_set_keepalive_reset_indicate);
    RUN(packet_roundtrip_and_multi);
    RUN(packet_rejects_invalid);
    RUN(packet_trailing_garbage_is_error_not_loop);
    RUN(request_tracker_matching);
    RUN(request_tracker_reset_has_no_id);
    RUN(request_tracker_timeout_and_wraparound);
    RUN(request_id_never_zero_after_wrap);
    RUN(sm_happy_path);
    RUN(sm_illegal_transitions_rejected);
    RUN(sm_recovery_and_budget);
    RUN(sm_removal_and_shutdown);
    RUN(sm_fatal_error);
    RUN(sm_no_event_corrupts_state);
    RUN(usb_find_rndis_basic);
    RUN(usb_find_rndis_renumbered_interfaces);
    RUN(usb_find_rndis_not_found_and_malformed);
    RUN(usb_find_rndis_needs_bulk_pair);
    RUN(diag_counters);
    RUN(packet_queue_skips_corrupt_slot);
    RUN(fuzz_lite_parsers_never_crash);
    printf("SUMMARY: %d checks, %d failed\n", g_total, g_fail);
    return g_fail ? 1 : 0;
}
