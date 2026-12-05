/*
 * XENON-BRIDGE: RNDIS message serialization and parsing (host-testable core).
 *
 * All wire fields are little-endian regardless of host byte order (the Xbox 360
 * CPU is big-endian), so every access goes through byte-wise helpers.
 *
 * Constants and structure layouts follow the Linux kernel's include/linux/rndis.h
 * and include/linux/usb/rndis_host.h (checked in docs/protocol/RNDIS_PROTOCOL_SPECIFICATION.md).
 * Code here is original; no Linux source is copied.
 *
 * Offsets inside control messages are counted from the request_id field,
 * i.e. from byte 8 of the message.
 * Portable C99 plus <stdint.h>; keep it free of C++-only features.
 */
#ifndef XB_RNDIS_H
#define XB_RNDIS_H

#include <stddef.h>
#include <stdint.h>
#include "xb_status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Message types */
#define RNDIS_MSG_COMPLETION   0x80000000u
#define RNDIS_MSG_PACKET       0x00000001u
#define RNDIS_MSG_INIT         0x00000002u
#define RNDIS_MSG_HALT         0x00000003u
#define RNDIS_MSG_QUERY        0x00000004u
#define RNDIS_MSG_SET          0x00000005u
#define RNDIS_MSG_RESET        0x00000006u
#define RNDIS_MSG_INDICATE     0x00000007u
#define RNDIS_MSG_KEEPALIVE    0x00000008u
#define RNDIS_MSG_INIT_C       (RNDIS_MSG_INIT      | RNDIS_MSG_COMPLETION)
#define RNDIS_MSG_QUERY_C      (RNDIS_MSG_QUERY     | RNDIS_MSG_COMPLETION)
#define RNDIS_MSG_SET_C        (RNDIS_MSG_SET       | RNDIS_MSG_COMPLETION)
#define RNDIS_MSG_RESET_C      (RNDIS_MSG_RESET     | RNDIS_MSG_COMPLETION)
#define RNDIS_MSG_KEEPALIVE_C  (RNDIS_MSG_KEEPALIVE | RNDIS_MSG_COMPLETION)

/* Status codes */
#define RNDIS_STATUS_SUCCESS          0x00000000u
#define RNDIS_STATUS_FAILURE          0xC0000001u
#define RNDIS_STATUS_INVALID_DATA     0xC0010015u
#define RNDIS_STATUS_NOT_SUPPORTED    0xC00000BBu
#define RNDIS_STATUS_MEDIA_CONNECT    0x4001000Bu
#define RNDIS_STATUS_MEDIA_DISCONNECT 0x4001000Cu

/* OIDs */
#define RNDIS_OID_GEN_SUPPORTED_LIST        0x00010101u
#define RNDIS_OID_GEN_MAXIMUM_FRAME_SIZE    0x00010106u
#define RNDIS_OID_GEN_LINK_SPEED            0x00010107u
#define RNDIS_OID_GEN_CURRENT_PACKET_FILTER 0x0001010Eu
#define RNDIS_OID_GEN_MAXIMUM_TOTAL_SIZE    0x00010111u
#define RNDIS_OID_GEN_MEDIA_CONNECT_STATUS  0x00010114u
#define RNDIS_OID_802_3_PERMANENT_ADDRESS   0x01010101u
#define RNDIS_OID_802_3_CURRENT_ADDRESS     0x01010102u
#define RNDIS_OID_802_3_MULTICAST_LIST      0x01010103u

/* Packet filter bits */
#define RNDIS_PACKET_TYPE_DIRECTED       0x00000001u
#define RNDIS_PACKET_TYPE_MULTICAST      0x00000002u
#define RNDIS_PACKET_TYPE_ALL_MULTICAST  0x00000004u
#define RNDIS_PACKET_TYPE_BROADCAST      0x00000008u
#define RNDIS_PACKET_TYPE_PROMISCUOUS    0x00000020u

#define RNDIS_MAJOR_VERSION 1u
#define RNDIS_MINOR_VERSION 0u

/* Sizes */
#define XB_RNDIS_HDR_LEN        8u   /* msg_type + msg_len */
#define XB_RNDIS_INIT_LEN       24u
#define XB_RNDIS_INIT_C_LEN     52u
#define XB_RNDIS_QUERY_HDR_LEN  28u
#define XB_RNDIS_QUERY_C_HDR_LEN 24u
#define XB_RNDIS_SET_HDR_LEN    28u
#define XB_RNDIS_SET_C_LEN      16u
#define XB_RNDIS_KEEPALIVE_LEN  12u
#define XB_RNDIS_KEEPALIVE_C_LEN 16u
#define XB_RNDIS_RESET_LEN      12u
#define XB_RNDIS_RESET_C_LEN    16u
#define XB_RNDIS_HALT_LEN       12u
#define XB_RNDIS_PACKET_HDR_LEN 44u  /* 11 * u32 */
#define XB_ETH_HLEN             14u

/* Project limits for control messages (our own cap, not a protocol constant). */
#define XB_RNDIS_MAX_CTRL_MSG   1024u

static inline uint32_t xb_get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline void xb_put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

/* ---- Builders. On success *out_len is the message length. ---- */
xb_status xb_rndis_build_init(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t max_transfer, size_t *out_len);
xb_status xb_rndis_build_query(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t oid,
                               const uint8_t *info, uint32_t info_len, size_t *out_len);
xb_status xb_rndis_build_set(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t oid,
                             const uint8_t *info, uint32_t info_len, size_t *out_len);
xb_status xb_rndis_build_keepalive(uint8_t *buf, size_t cap, uint32_t req_id, size_t *out_len);
xb_status xb_rndis_build_keepalive_c(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t status, size_t *out_len);
xb_status xb_rndis_build_reset(uint8_t *buf, size_t cap, size_t *out_len);
xb_status xb_rndis_build_halt(uint8_t *buf, size_t cap, uint32_t req_id, size_t *out_len);
/* Wrap one Ethernet frame in RNDIS_PACKET_MSG. Frame length must be in [14, max_frame]. */
xb_status xb_rndis_build_packet(uint8_t *buf, size_t cap, const uint8_t *frame, uint32_t frame_len,
                                uint32_t max_frame, size_t *out_len);

/* ---- Parsers. Input is never trusted. Returned pointers alias the input buffer. ---- */
/* Validates 8-byte header and that 8 <= msg_len <= len. Does not require msg_len == len. */
xb_status xb_rndis_peek(const uint8_t *buf, size_t len, uint32_t *msg_type, uint32_t *msg_len);

typedef struct {
    uint32_t request_id, status, major, minor, device_flags, medium;
    uint32_t max_packets_per_message, max_transfer_size, packet_alignment;
} xb_rndis_init_c;
xb_status xb_rndis_parse_init_c(const uint8_t *buf, size_t len, xb_rndis_init_c *out);

typedef struct { uint32_t request_id, status, info_len; const uint8_t *info; } xb_rndis_query_c;
xb_status xb_rndis_parse_query_c(const uint8_t *buf, size_t len, xb_rndis_query_c *out);

typedef struct { uint32_t request_id, status; } xb_rndis_simple_c; /* SET_C and KEEPALIVE_C */
xb_status xb_rndis_parse_set_c(const uint8_t *buf, size_t len, xb_rndis_simple_c *out);
xb_status xb_rndis_parse_keepalive_c(const uint8_t *buf, size_t len, xb_rndis_simple_c *out);
/* Device-originated KEEPALIVE: only the request id. */
xb_status xb_rndis_parse_keepalive(const uint8_t *buf, size_t len, uint32_t *req_id);

typedef struct { uint32_t status, addressing_lost; } xb_rndis_reset_c;
xb_status xb_rndis_parse_reset_c(const uint8_t *buf, size_t len, xb_rndis_reset_c *out);

/* INDICATE_STATUS (e.g. media connect/disconnect). Returns the status code only. */
xb_status xb_rndis_parse_indicate(const uint8_t *buf, size_t len, uint32_t *status);

typedef struct { const uint8_t *frame; uint32_t frame_len; } xb_rndis_frame;
/*
 * Iterate RNDIS_PACKET_MSGs in one bulk-IN transfer. *pos starts at 0.
 * Returns XB_OK with a frame, XB_END when the buffer is consumed, or an error
 * (after which *pos == len so a caller loop cannot spin).
 */
xb_status xb_rndis_next_packet(const uint8_t *buf, size_t len, size_t *pos, uint32_t max_frame,
                               xb_rndis_frame *out);

/* ---- Control request tracking (one outstanding request at a time). ---- */
typedef struct {
    uint32_t next_id;
    uint32_t pending_id;
    uint32_t pending_type;   /* request message type, e.g. RNDIS_MSG_QUERY */
    uint32_t deadline_ms;
    int      active;
} xb_req_tracker;

void      xb_req_init(xb_req_tracker *t);
/* Reserves an id (never 0). RESET has no id on the wire; *id_out is 0 for it. */
xb_status xb_req_begin(xb_req_tracker *t, uint32_t request_type, uint32_t now_ms, uint32_t timeout_ms, uint32_t *id_out);
/* Matches a completion type + id against the pending request; clears it on success. */
xb_status xb_req_complete(xb_req_tracker *t, uint32_t completion_type, uint32_t request_id);
/* Wrap-safe: true when now_ms has reached the deadline of an active request. */
int       xb_req_timed_out(const xb_req_tracker *t, uint32_t now_ms);
void      xb_req_cancel(xb_req_tracker *t);

#ifdef __cplusplus
}
#endif
#endif
