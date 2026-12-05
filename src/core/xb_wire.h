/*
 * XENON-BRIDGE bounded wire-protocol readers.
 * No allocation, unaligned integer loads, or reads beyond the supplied span.
 * These are parsers only; they do not implement USB control transfers or XNet.
 */
#ifndef XB_WIRE_H
#define XB_WIRE_H

#include <stddef.h>
#include <stdint.h>

#define XB_ETH_HEADER_BYTES 14u
#define XB_VLAN_HEADER_BYTES 4u
#define XB_IPV4_MIN_HEADER_BYTES 20u
#define XB_UDP_HEADER_BYTES 8u
#define XB_RNDIS_PACKET_HEADER_BYTES 44u
#define XB_RNDIS_CONTROL_HEADER_BYTES 8u
#define XB_RNDIS_QUERY_COMPLETE_BYTES 24u
#define XB_DHCP_FIXED_BYTES 240u
#define XB_DNS_MAX_POINTER_HOPS 16u

typedef enum {
    XB_WIRE_OK = 0,
    XB_WIRE_TRUNCATED,
    XB_WIRE_MALFORMED,
    XB_WIRE_UNSUPPORTED,
    XB_WIRE_NOT_FOUND
} xb_wire_status;

typedef struct {
    uint16_t ether_type;
    size_t payload_offset;
    uint8_t vlan_tags;
} xb_ether_view;

typedef struct {
    size_t header_bytes;
    size_t total_bytes;
    size_t payload_offset;
    size_t payload_bytes;
    uint16_t identification;
    uint16_t fragment_field;
    uint8_t protocol;
    uint8_t ttl;
    uint32_t source;
    uint32_t destination;
} xb_ipv4_view;

typedef struct {
    uint16_t source_port;
    uint16_t destination_port;
    size_t payload_offset;
    size_t payload_bytes;
} xb_udp_view;

typedef struct {
    const uint8_t *data;
    size_t length;
} xb_bytes_view;

typedef struct {
    const uint8_t *data;
    size_t length;
} xb_rndis_view;

typedef struct {
    uint8_t length;
    uint8_t descriptor_type;
    const uint8_t *bytes;
    size_t offset;
} xb_usb_descriptor_view;

typedef struct {
    uint8_t address;
    uint8_t attributes;
    uint16_t max_packet_size;
    uint8_t interval;
} xb_usb_endpoint_view;

typedef struct {
    uint32_t status;
    const uint8_t *information;
    size_t information_length;
} xb_rndis_query_view;

static inline uint16_t xb_read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static inline uint16_t xb_read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t xb_read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static inline uint32_t xb_read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline uint16_t xb_checksum16(const uint8_t *data, size_t length)
{
    uint32_t sum = 0u;
    size_t i = 0u;
    while (i + 1u < length) {
        sum += xb_read_be16(data + i);
        i += 2u;
    }
    if (i < length)
        sum += (uint32_t)data[i] << 8;
    while ((sum >> 16) != 0u)
        sum = (sum & 0xFFFFu) + (sum >> 16);
    return (uint16_t)(~sum & 0xFFFFu);
}

/* Supports Ethernet II and up to two stacked 802.1Q/802.1ad tags. */
static inline xb_wire_status xb_parse_ethernet(const uint8_t *frame,
                                                size_t length,
                                                xb_ether_view *out)
{
    size_t offset = XB_ETH_HEADER_BYTES;
    uint16_t type;
    uint8_t tags = 0u;
    if (out == NULL || frame == NULL)
        return XB_WIRE_MALFORMED;
    out->ether_type = 0u;
    out->payload_offset = 0u;
    out->vlan_tags = 0u;
    if (length < XB_ETH_HEADER_BYTES)
        return XB_WIRE_TRUNCATED;
    type = xb_read_be16(frame + 12u);
    while (type == 0x8100u || type == 0x88A8u) {
        if (tags == 2u)
            return XB_WIRE_UNSUPPORTED;
        if (length - offset < XB_VLAN_HEADER_BYTES)
            return XB_WIRE_TRUNCATED;
        type = xb_read_be16(frame + offset + 2u);
        offset += XB_VLAN_HEADER_BYTES;
        ++tags;
    }
    if (type < 0x0600u)
        return XB_WIRE_UNSUPPORTED; /* IEEE 802.3 length field, not Ethernet II */
    out->ether_type = type;
    out->payload_offset = offset;
    out->vlan_tags = tags;
    return XB_WIRE_OK;
}

/* IPv4 header and total-length validation; checksum is mandatory by default. */
static inline xb_wire_status xb_parse_ipv4(const uint8_t *packet,
                                            size_t available,
                                            int verify_checksum,
                                            xb_ipv4_view *out)
{
    size_t header_bytes;
    size_t total_bytes;
    if (out == NULL || packet == NULL)
        return XB_WIRE_MALFORMED;
    out->header_bytes = out->total_bytes = out->payload_offset = out->payload_bytes = 0u;
    out->identification = out->fragment_field = 0u;
    out->protocol = out->ttl = 0u;
    out->source = out->destination = 0u;
    if (available < XB_IPV4_MIN_HEADER_BYTES)
        return XB_WIRE_TRUNCATED;
    if ((packet[0] >> 4) != 4u)
        return XB_WIRE_UNSUPPORTED;
    header_bytes = (size_t)(packet[0] & 0x0Fu) * 4u;
    if (header_bytes < XB_IPV4_MIN_HEADER_BYTES)
        return XB_WIRE_MALFORMED;
    if (header_bytes > available)
        return XB_WIRE_TRUNCATED;
    total_bytes = xb_read_be16(packet + 2u);
    if (total_bytes < header_bytes)
        return XB_WIRE_MALFORMED;
    if (total_bytes > available)
        return XB_WIRE_TRUNCATED;
    if ((xb_read_be16(packet + 6u) & 0x8000u) != 0u)
        return XB_WIRE_MALFORMED; /* reserved IPv4 fragment flag */
    if (verify_checksum && xb_checksum16(packet, header_bytes) != 0u)
        return XB_WIRE_MALFORMED;
    out->header_bytes = header_bytes;
    out->total_bytes = total_bytes;
    out->payload_offset = header_bytes;
    out->payload_bytes = total_bytes - header_bytes;
    out->identification = xb_read_be16(packet + 4u);
    out->fragment_field = xb_read_be16(packet + 6u);
    out->ttl = packet[8];
    out->protocol = packet[9];
    out->source = xb_read_be32(packet + 12u);
    out->destination = xb_read_be32(packet + 16u);
    return XB_WIRE_OK;
}

/* Parses a UDP datagram inside an already length-checked IPv4 payload. */
static inline int xb_ipv4_is_fragmented(const xb_ipv4_view *view)
{
    return view != NULL && (view->fragment_field & 0x3FFFu) != 0u;
}

static inline xb_wire_status xb_parse_udp(const uint8_t *segment,
                                           size_t available,
                                           xb_udp_view *out)
{
    size_t datagram_bytes;
    if (out == NULL || segment == NULL)
        return XB_WIRE_MALFORMED;
    out->source_port = out->destination_port = 0u;
    out->payload_offset = out->payload_bytes = 0u;
    if (available < XB_UDP_HEADER_BYTES)
        return XB_WIRE_TRUNCATED;
    datagram_bytes = xb_read_be16(segment + 4u);
    if (datagram_bytes < XB_UDP_HEADER_BYTES)
        return XB_WIRE_MALFORMED;
    if (datagram_bytes > available)
        return XB_WIRE_TRUNCATED;
    out->source_port = xb_read_be16(segment);
    out->destination_port = xb_read_be16(segment + 2u);
    out->payload_offset = XB_UDP_HEADER_BYTES;
    out->payload_bytes = datagram_bytes - XB_UDP_HEADER_BYTES;
    return XB_WIRE_OK;
}

/* RNDIS REMOTE_NDIS_PACKET_MSG (message type 1). DataOffset is relative
 * to the DataOffset field at byte 8, as specified by RNDIS. */
static inline xb_wire_status xb_parse_rndis_packet(const uint8_t *message,
                                                    size_t available,
                                                    xb_rndis_view *out)
{
    size_t message_bytes;
    size_t data_offset;
    size_t data_bytes;
    if (out == NULL || message == NULL)
        return XB_WIRE_MALFORMED;
    out->data = NULL;
    out->length = 0u;
    if (available < XB_RNDIS_PACKET_HEADER_BYTES)
        return XB_WIRE_TRUNCATED;
    if (xb_read_le32(message) != 1u)
        return XB_WIRE_UNSUPPORTED;
    message_bytes = xb_read_le32(message + 4u);
    if (message_bytes < XB_RNDIS_PACKET_HEADER_BYTES)
        return XB_WIRE_MALFORMED;
    if (message_bytes > available)
        return XB_WIRE_TRUNCATED;
    data_offset = xb_read_le32(message + 8u);
    data_bytes = xb_read_le32(message + 12u);
    if (data_offset < 36u || message_bytes < 8u || data_offset > message_bytes - 8u || data_bytes == 0u)
        return XB_WIRE_MALFORMED;
    if (data_bytes > message_bytes - data_offset - 8u)
        return XB_WIRE_MALFORMED;
    out->data = message + 8u + data_offset;
    out->length = data_bytes;
    return XB_WIRE_OK;
}


/* Iterates a USB descriptor byte stream. Caller starts offset at zero and
 * advances it to descriptor.offset + descriptor.length after each success. */
static inline xb_wire_status xb_usb_next_descriptor(const uint8_t *stream,
                                                     size_t length,
                                                     size_t offset,
                                                     xb_usb_descriptor_view *out)
{
    size_t descriptor_length;
    if (out == NULL || stream == NULL)
        return XB_WIRE_MALFORMED;
    out->length = out->descriptor_type = 0u;
    out->bytes = NULL;
    out->offset = offset;
    if (offset > length)
        return XB_WIRE_MALFORMED;
    if (offset == length)
        return XB_WIRE_NOT_FOUND;
    if (length - offset < 2u)
        return XB_WIRE_TRUNCATED;
    descriptor_length = stream[offset];
    if (descriptor_length < 2u)
        return XB_WIRE_MALFORMED;
    if (descriptor_length > length - offset)
        return XB_WIRE_TRUNCATED;
    out->length = (uint8_t)descriptor_length;
    out->descriptor_type = stream[offset + 1u];
    out->bytes = stream + offset;
    return XB_WIRE_OK;
}

/* USB standard endpoint descriptor (7 bytes minimum). */
static inline xb_wire_status xb_usb_parse_endpoint(const uint8_t *descriptor,
                                                    size_t length,
                                                    xb_usb_endpoint_view *out)
{
    uint8_t address, attributes;
    uint16_t max_packet;
    if (out == NULL || descriptor == NULL)
        return XB_WIRE_MALFORMED;
    out->address = out->attributes = out->interval = 0u;
    out->max_packet_size = 0u;
    if (length < 7u)
        return XB_WIRE_TRUNCATED;
    if (descriptor[0] < 7u || descriptor[1] != 5u)
        return XB_WIRE_MALFORMED;
    if (descriptor[0] > length)
        return XB_WIRE_TRUNCATED;
    address = descriptor[2];
    attributes = descriptor[3];
    max_packet = xb_read_le16(descriptor + 4u);
    if ((address & 0x0Fu) == 0u || (address & 0x70u) != 0u)
        return XB_WIRE_MALFORMED;
    if ((attributes & 0xC0u) != 0u || (max_packet & 0xE000u) != 0u)
        return XB_WIRE_MALFORMED;
    if ((attributes & 0x03u) != 0x01u && (attributes & 0x3Cu) != 0u)
        return XB_WIRE_MALFORMED; /* sync/usage bits are reserved outside isochronous */
    if (((attributes >> 4) & 0x03u) == 0x03u)
        return XB_WIRE_MALFORMED; /* reserved isochronous usage */
    if ((attributes & 0x03u) == 0x00u && (max_packet & 0x1800u) != 0u)
        return XB_WIRE_MALFORMED; /* high-bandwidth transaction bits on control */
    if ((attributes & 0x03u) == 0x02u && (max_packet & 0x1800u) != 0u)
        return XB_WIRE_MALFORMED; /* high-bandwidth transaction bits on bulk */
    if ((max_packet & 0x07FFu) == 0u || (max_packet & 0x1800u) == 0x1800u)
        return XB_WIRE_MALFORMED;
    out->address = address;
    out->attributes = attributes;
    out->max_packet_size = (uint16_t)(max_packet & 0x07FFu);
    out->interval = descriptor[6];
    return XB_WIRE_OK;
}

/* RNDIS QUERY_CMPLT (0x80000004); InformationBufferOffset is relative
 * to its own field at byte 20, not to the beginning of the message. */
static inline xb_wire_status xb_parse_rndis_query_complete(const uint8_t *message,
                                                            size_t available,
                                                            xb_rndis_query_view *out)
{
    size_t message_bytes, info_offset, info_length, absolute_offset;
    if (out == NULL || message == NULL)
        return XB_WIRE_MALFORMED;
    out->status = 0u;
    out->information = NULL;
    out->information_length = 0u;
    if (available < XB_RNDIS_QUERY_COMPLETE_BYTES)
        return XB_WIRE_TRUNCATED;
    if (xb_read_le32(message) != UINT32_C(0x80000004))
        return XB_WIRE_UNSUPPORTED;
    message_bytes = xb_read_le32(message + 4u);
    if (message_bytes < XB_RNDIS_QUERY_COMPLETE_BYTES)
        return XB_WIRE_MALFORMED;
    if (message_bytes > available)
        return XB_WIRE_TRUNCATED;
    info_length = xb_read_le32(message + 16u);
    info_offset = xb_read_le32(message + 20u);
    if (info_length == 0u) {
        out->status = xb_read_le32(message + 12u);
        return XB_WIRE_OK;
    }
    if (info_offset < 4u || info_offset > message_bytes - 20u)
        return XB_WIRE_MALFORMED;
    absolute_offset = 20u + info_offset;
    if (info_length > message_bytes - absolute_offset)
        return XB_WIRE_MALFORMED;
    out->status = xb_read_le32(message + 12u);
    out->information = message + absolute_offset;
    out->information_length = info_length;
    return XB_WIRE_OK;
}

/* DHCP option lookup in a BOOTP/DHCP payload including the 4-byte magic cookie. */
static inline xb_wire_status xb_dhcp_find_option(const uint8_t *dhcp,
                                                  size_t length,
                                                  uint8_t wanted,
                                                  xb_bytes_view *out)
{
    size_t offset = XB_DHCP_FIXED_BYTES;
    if (out == NULL || dhcp == NULL)
        return XB_WIRE_MALFORMED;
    out->data = NULL;
    out->length = 0u;
    if (length < XB_DHCP_FIXED_BYTES)
        return XB_WIRE_TRUNCATED;
    if (dhcp[236] != 99u || dhcp[237] != 130u || dhcp[238] != 83u || dhcp[239] != 99u)
        return XB_WIRE_MALFORMED;
    while (offset < length) {
        uint8_t code = dhcp[offset++];
        size_t option_length;
        if (code == 0u)
            continue;
        if (code == 255u)
            return XB_WIRE_NOT_FOUND;
        if (offset >= length)
            return XB_WIRE_TRUNCATED;
        option_length = dhcp[offset++];
        if (option_length > length - offset)
            return XB_WIRE_TRUNCATED;
        if (code == wanted) {
            out->data = dhcp + offset;
            out->length = option_length;
            return XB_WIRE_OK;
        }
        offset += option_length;
    }
    return XB_WIRE_TRUNCATED; /* options ended without END */
}

/* Skip one DNS QNAME, accepting compression pointers but bounding pointer hops. */
static inline xb_wire_status xb_dns_skip_name(const uint8_t *message,
                                               size_t length,
                                               size_t start,
                                               size_t *next_offset)
{
    size_t cursor = start;
    size_t next = 0u;
    size_t expanded = 0u;
    unsigned hops = 0u;
    int jumped = 0;
    if (message == NULL || next_offset == NULL)
        return XB_WIRE_MALFORMED;
    *next_offset = 0u;
    if (start >= length)
        return XB_WIRE_TRUNCATED;
    for (;;) {
        uint8_t label;
        if (cursor >= length)
            return XB_WIRE_TRUNCATED;
        label = message[cursor];
        if ((label & 0xC0u) == 0xC0u) {
            size_t target;
            if (length - cursor < 2u)
                return XB_WIRE_TRUNCATED;
            target = (size_t)(((uint16_t)(label & 0x3Fu) << 8) | message[cursor + 1u]);
            /* RFC 1035 compression pointers refer to a prior occurrence. */
            if (target >= cursor || ++hops > XB_DNS_MAX_POINTER_HOPS)
                return XB_WIRE_MALFORMED;
            if (!jumped) next = cursor + 2u;
            jumped = 1;
            cursor = target;
            continue;
        }
        if ((label & 0xC0u) != 0u)
            return XB_WIRE_MALFORMED;
        ++cursor;
        if (label == 0u) {
            if (!jumped) next = cursor;
            *next_offset = next;
            return XB_WIRE_OK;
        }
        if (label > 63u || (size_t)label > length - cursor)
            return XB_WIRE_TRUNCATED;
        expanded += (size_t)label + 1u;
        if (expanded > 255u)
            return XB_WIRE_MALFORMED;
        cursor += label;
    }
}

#endif
