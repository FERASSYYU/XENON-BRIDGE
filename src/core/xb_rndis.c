/* XENON-BRIDGE: RNDIS message serialization and parsing. See xb_rndis.h. */
#include <string.h>
#include "xb_rndis.h"

const char *xb_status_str(xb_status s)
{
    switch (s) {
    case XB_END: return "END";
    case XB_OK: return "OK";
    case XB_ERR_BAD_ARG: return "BAD_ARG";
    case XB_ERR_TRUNCATED: return "TRUNCATED";
    case XB_ERR_BAD_TYPE: return "BAD_TYPE";
    case XB_ERR_BAD_LENGTH: return "BAD_LENGTH";
    case XB_ERR_BAD_OFFSET: return "BAD_OFFSET";
    case XB_ERR_BUFFER_TOO_SMALL: return "BUFFER_TOO_SMALL";
    case XB_ERR_BUSY: return "BUSY";
    case XB_ERR_UNEXPECTED: return "UNEXPECTED";
    case XB_ERR_ILLEGAL_TRANSITION: return "ILLEGAL_TRANSITION";
    case XB_ERR_NOT_FOUND: return "NOT_FOUND";
    case XB_ERR_DEVICE_STATUS: return "DEVICE_STATUS";
    default: return "UNKNOWN";
    }
}

/* ---------- builders ---------- */

static xb_status begin_msg(uint8_t *buf, size_t cap, uint32_t type, size_t total, size_t *out_len)
{
    if (buf == NULL || out_len == NULL)
        return XB_ERR_BAD_ARG;
    if (total > XB_RNDIS_MAX_CTRL_MSG)
        return XB_ERR_BAD_LENGTH;
    if (cap < total)
        return XB_ERR_BUFFER_TOO_SMALL;
    memset(buf, 0, total);
    xb_put_le32(buf, type);
    xb_put_le32(buf + 4, (uint32_t)total);
    *out_len = total;
    return XB_OK;
}

xb_status xb_rndis_build_init(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t max_transfer, size_t *out_len)
{
    xb_status s = begin_msg(buf, cap, RNDIS_MSG_INIT, XB_RNDIS_INIT_LEN, out_len);
    if (s != XB_OK) return s;
    xb_put_le32(buf + 8, req_id);
    xb_put_le32(buf + 12, RNDIS_MAJOR_VERSION);
    xb_put_le32(buf + 16, RNDIS_MINOR_VERSION);
    xb_put_le32(buf + 20, max_transfer);
    return XB_OK;
}

static xb_status build_oid_msg(uint8_t *buf, size_t cap, uint32_t type, uint32_t req_id, uint32_t oid,
                               const uint8_t *info, uint32_t info_len, size_t *out_len)
{
    size_t total;
    xb_status s;
    if (info_len > 0 && info == NULL)
        return XB_ERR_BAD_ARG;
    if (info_len > XB_RNDIS_MAX_CTRL_MSG - XB_RNDIS_QUERY_HDR_LEN)
        return XB_ERR_BAD_LENGTH;
    total = (size_t)XB_RNDIS_QUERY_HDR_LEN + info_len;
    s = begin_msg(buf, cap, type, total, out_len);
    if (s != XB_OK) return s;
    xb_put_le32(buf + 8, req_id);
    xb_put_le32(buf + 12, oid);
    xb_put_le32(buf + 16, info_len);
    xb_put_le32(buf + 20, XB_RNDIS_QUERY_HDR_LEN - 8u); /* offset from request_id field */
    /* buf + 24: device VC handle, zero */
    if (info_len > 0)
        memcpy(buf + XB_RNDIS_QUERY_HDR_LEN, info, info_len);
    return XB_OK;
}

xb_status xb_rndis_build_query(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t oid,
                               const uint8_t *info, uint32_t info_len, size_t *out_len)
{
    return build_oid_msg(buf, cap, RNDIS_MSG_QUERY, req_id, oid, info, info_len, out_len);
}

xb_status xb_rndis_build_set(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t oid,
                             const uint8_t *info, uint32_t info_len, size_t *out_len)
{
    return build_oid_msg(buf, cap, RNDIS_MSG_SET, req_id, oid, info, info_len, out_len);
}

xb_status xb_rndis_build_keepalive(uint8_t *buf, size_t cap, uint32_t req_id, size_t *out_len)
{
    xb_status s = begin_msg(buf, cap, RNDIS_MSG_KEEPALIVE, XB_RNDIS_KEEPALIVE_LEN, out_len);
    if (s != XB_OK) return s;
    xb_put_le32(buf + 8, req_id);
    return XB_OK;
}

xb_status xb_rndis_build_keepalive_c(uint8_t *buf, size_t cap, uint32_t req_id, uint32_t status, size_t *out_len)
{
    xb_status s = begin_msg(buf, cap, RNDIS_MSG_KEEPALIVE_C, XB_RNDIS_KEEPALIVE_C_LEN, out_len);
    if (s != XB_OK) return s;
    xb_put_le32(buf + 8, req_id);
    xb_put_le32(buf + 12, status);
    return XB_OK;
}

xb_status xb_rndis_build_reset(uint8_t *buf, size_t cap, size_t *out_len)
{
    return begin_msg(buf, cap, RNDIS_MSG_RESET, XB_RNDIS_RESET_LEN, out_len); /* reserved = 0 */
}

xb_status xb_rndis_build_halt(uint8_t *buf, size_t cap, uint32_t req_id, size_t *out_len)
{
    xb_status s = begin_msg(buf, cap, RNDIS_MSG_HALT, XB_RNDIS_HALT_LEN, out_len);
    if (s != XB_OK) return s;
    xb_put_le32(buf + 8, req_id);
    return XB_OK;
}

xb_status xb_rndis_build_packet(uint8_t *buf, size_t cap, const uint8_t *frame, uint32_t frame_len,
                                uint32_t max_frame, size_t *out_len)
{
    uint64_t total;
    if (buf == NULL || frame == NULL || out_len == NULL)
        return XB_ERR_BAD_ARG;
    if (frame_len < XB_ETH_HLEN || frame_len > max_frame)
        return XB_ERR_BAD_LENGTH;
    total = (uint64_t)XB_RNDIS_PACKET_HDR_LEN + frame_len;
    if (total > cap)
        return XB_ERR_BUFFER_TOO_SMALL;
    memset(buf, 0, XB_RNDIS_PACKET_HDR_LEN);
    xb_put_le32(buf, RNDIS_MSG_PACKET);
    xb_put_le32(buf + 4, (uint32_t)total);
    xb_put_le32(buf + 8, XB_RNDIS_PACKET_HDR_LEN - 8u); /* data_offset = 36 */
    xb_put_le32(buf + 12, frame_len);
    memcpy(buf + XB_RNDIS_PACKET_HDR_LEN, frame, frame_len);
    *out_len = (size_t)total;
    return XB_OK;
}

/* ---------- parsers ---------- */

xb_status xb_rndis_peek(const uint8_t *buf, size_t len, uint32_t *msg_type, uint32_t *msg_len)
{
    uint32_t t, l;
    if (buf == NULL || msg_type == NULL || msg_len == NULL)
        return XB_ERR_BAD_ARG;
    if (len < XB_RNDIS_HDR_LEN)
        return XB_ERR_TRUNCATED;
    t = xb_get_le32(buf);
    l = xb_get_le32(buf + 4);
    if (l < XB_RNDIS_HDR_LEN || l > len)
        return XB_ERR_BAD_LENGTH;
    *msg_type = t;
    *msg_len = l;
    return XB_OK;
}

/* Checks type and that the message is at least min_len long; returns msg_len via *mlen. */
static xb_status check(const uint8_t *buf, size_t len, uint32_t type, uint32_t min_len, uint32_t *mlen)
{
    uint32_t t, l;
    xb_status s = xb_rndis_peek(buf, len, &t, &l);
    if (s != XB_OK) return s;
    if (t != type) return XB_ERR_BAD_TYPE;
    if (l < min_len) return XB_ERR_BAD_LENGTH;
    *mlen = l;
    return XB_OK;
}

xb_status xb_rndis_parse_init_c(const uint8_t *buf, size_t len, xb_rndis_init_c *out)
{
    uint32_t ml;
    xb_status s;
    if (out == NULL) return XB_ERR_BAD_ARG;
    s = check(buf, len, RNDIS_MSG_INIT_C, XB_RNDIS_INIT_C_LEN, &ml);
    if (s != XB_OK) return s;
    out->request_id = xb_get_le32(buf + 8);
    out->status = xb_get_le32(buf + 12);
    out->major = xb_get_le32(buf + 16);
    out->minor = xb_get_le32(buf + 20);
    out->device_flags = xb_get_le32(buf + 24);
    out->medium = xb_get_le32(buf + 28);
    out->max_packets_per_message = xb_get_le32(buf + 32);
    out->max_transfer_size = xb_get_le32(buf + 36);
    out->packet_alignment = xb_get_le32(buf + 40);
    return XB_OK;
}

xb_status xb_rndis_parse_query_c(const uint8_t *buf, size_t len, xb_rndis_query_c *out)
{
    uint32_t ml, ilen, ioff;
    uint64_t start, end;
    xb_status s;
    if (out == NULL) return XB_ERR_BAD_ARG;
    s = check(buf, len, RNDIS_MSG_QUERY_C, XB_RNDIS_QUERY_C_HDR_LEN, &ml);
    if (s != XB_OK) return s;
    out->request_id = xb_get_le32(buf + 8);
    out->status = xb_get_le32(buf + 12);
    out->info_len = 0;
    out->info = NULL;
    if (out->status != RNDIS_STATUS_SUCCESS)
        return XB_OK; /* caller inspects status; no payload is trusted */
    ilen = xb_get_le32(buf + 16);
    ioff = xb_get_le32(buf + 20);
    if (ilen == 0)
        return XB_OK;
    start = 8u + (uint64_t)ioff;
    end = start + ilen;
    if (start < XB_RNDIS_QUERY_C_HDR_LEN)
        return XB_ERR_BAD_OFFSET;
    if (end > ml)
        return XB_ERR_BAD_OFFSET;
    out->info = buf + (size_t)start;
    out->info_len = ilen;
    return XB_OK;
}

static xb_status parse_simple_c(const uint8_t *buf, size_t len, uint32_t type, uint32_t min_len, xb_rndis_simple_c *out)
{
    uint32_t ml;
    xb_status s;
    if (out == NULL) return XB_ERR_BAD_ARG;
    s = check(buf, len, type, min_len, &ml);
    if (s != XB_OK) return s;
    out->request_id = xb_get_le32(buf + 8);
    out->status = xb_get_le32(buf + 12);
    return XB_OK;
}

xb_status xb_rndis_parse_set_c(const uint8_t *buf, size_t len, xb_rndis_simple_c *out)
{
    return parse_simple_c(buf, len, RNDIS_MSG_SET_C, XB_RNDIS_SET_C_LEN, out);
}

xb_status xb_rndis_parse_keepalive_c(const uint8_t *buf, size_t len, xb_rndis_simple_c *out)
{
    return parse_simple_c(buf, len, RNDIS_MSG_KEEPALIVE_C, XB_RNDIS_KEEPALIVE_C_LEN, out);
}

xb_status xb_rndis_parse_keepalive(const uint8_t *buf, size_t len, uint32_t *req_id)
{
    uint32_t ml;
    xb_status s;
    if (req_id == NULL) return XB_ERR_BAD_ARG;
    s = check(buf, len, RNDIS_MSG_KEEPALIVE, XB_RNDIS_KEEPALIVE_LEN, &ml);
    if (s != XB_OK) return s;
    *req_id = xb_get_le32(buf + 8);
    return XB_OK;
}

xb_status xb_rndis_parse_reset_c(const uint8_t *buf, size_t len, xb_rndis_reset_c *out)
{
    uint32_t ml;
    xb_status s;
    if (out == NULL) return XB_ERR_BAD_ARG;
    s = check(buf, len, RNDIS_MSG_RESET_C, XB_RNDIS_RESET_C_LEN, &ml);
    if (s != XB_OK) return s;
    out->status = xb_get_le32(buf + 8);
    out->addressing_lost = xb_get_le32(buf + 12);
    return XB_OK;
}

xb_status xb_rndis_parse_indicate(const uint8_t *buf, size_t len, uint32_t *status)
{
    uint32_t ml;
    xb_status s;
    if (status == NULL) return XB_ERR_BAD_ARG;
    s = check(buf, len, RNDIS_MSG_INDICATE, 12u, &ml);
    if (s != XB_OK) return s;
    *status = xb_get_le32(buf + 8);
    return XB_OK;
}

/* [off+8, off+8+n) must lie inside [hdr_end, msg_len]; n == 0 needs no region. */
static int region_ok(uint32_t off, uint32_t n, uint32_t hdr_end, uint32_t msg_len)
{
    uint64_t start, end;
    if (n == 0)
        return 1;
    start = 8u + (uint64_t)off;
    end = start + n;
    return start >= hdr_end && end <= msg_len;
}

xb_status xb_rndis_next_packet(const uint8_t *buf, size_t len, size_t *pos, uint32_t max_frame,
                               xb_rndis_frame *out)
{
    const uint8_t *m;
    size_t remaining;
    uint32_t type, mlen, doff, dlen;
    uint64_t dstart;

    if (buf == NULL || pos == NULL || out == NULL)
        return XB_ERR_BAD_ARG;
    if (*pos >= len)
        return XB_END;

    remaining = len - *pos;
    m = buf + *pos;
#define FAIL(code) do { *pos = len; return (code); } while (0)
    if (remaining < XB_RNDIS_PACKET_HDR_LEN)
        FAIL(XB_ERR_TRUNCATED);
    type = xb_get_le32(m);
    mlen = xb_get_le32(m + 4);
    if (type != RNDIS_MSG_PACKET)
        FAIL(XB_ERR_BAD_TYPE);
    if (mlen < XB_RNDIS_PACKET_HDR_LEN || mlen > remaining)
        FAIL(XB_ERR_BAD_LENGTH);

    doff = xb_get_le32(m + 8);
    dlen = xb_get_le32(m + 12);
    dstart = 8u + (uint64_t)doff;
    if (dlen < XB_ETH_HLEN || dlen > max_frame)
        FAIL(XB_ERR_BAD_LENGTH);
    if (dstart < XB_RNDIS_PACKET_HDR_LEN || dstart + dlen > mlen)
        FAIL(XB_ERR_BAD_OFFSET);
    /* Out-of-band data and per-packet info are not used, but must not point outside the message. */
    if (!region_ok(xb_get_le32(m + 16), xb_get_le32(m + 20), XB_RNDIS_PACKET_HDR_LEN, mlen))
        FAIL(XB_ERR_BAD_OFFSET);
    if (!region_ok(xb_get_le32(m + 28), xb_get_le32(m + 32), XB_RNDIS_PACKET_HDR_LEN, mlen))
        FAIL(XB_ERR_BAD_OFFSET);
#undef FAIL

    out->frame = m + (size_t)dstart;
    out->frame_len = dlen;
    *pos += mlen;
    return XB_OK;
}

/* ---------- request tracker ---------- */

void xb_req_init(xb_req_tracker *t)
{
    memset(t, 0, sizeof(*t));
    t->next_id = 1;
}

xb_status xb_req_begin(xb_req_tracker *t, uint32_t request_type, uint32_t now_ms, uint32_t timeout_ms, uint32_t *id_out)
{
    if (t == NULL || id_out == NULL)
        return XB_ERR_BAD_ARG;
    if (t->active)
        return XB_ERR_BUSY;
    if (request_type == RNDIS_MSG_RESET) {
        t->pending_id = 0;
    } else {
        t->pending_id = t->next_id++;
        if (t->next_id == 0)
            t->next_id = 1; /* id 0 is never issued */
    }
    t->pending_type = request_type;
    t->deadline_ms = now_ms + timeout_ms;
    t->active = 1;
    *id_out = t->pending_id;
    return XB_OK;
}

xb_status xb_req_complete(xb_req_tracker *t, uint32_t completion_type, uint32_t request_id)
{
    if (t == NULL)
        return XB_ERR_BAD_ARG;
    if (!t->active)
        return XB_ERR_UNEXPECTED;
    if (completion_type != (t->pending_type | RNDIS_MSG_COMPLETION))
        return XB_ERR_UNEXPECTED;
    if (t->pending_type != RNDIS_MSG_RESET && request_id != t->pending_id)
        return XB_ERR_UNEXPECTED;
    t->active = 0;
    return XB_OK;
}

int xb_req_timed_out(const xb_req_tracker *t, uint32_t now_ms)
{
    return t != NULL && t->active && (int32_t)(now_ms - t->deadline_ms) >= 0;
}

void xb_req_cancel(xb_req_tracker *t)
{
    if (t != NULL)
        t->active = 0;
}
