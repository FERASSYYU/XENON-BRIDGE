/*
 * XENON-BRIDGE: fixed-storage single-producer/single-consumer packet queue.
 *
 * Intended for a future USB/RNDIS data path. One producer may call push();
 * one consumer may call pop(). No malloc, locks, or per-packet allocation.
 * A full queue drops the newest packet and increments dropped_packets.
 *
 * The queue is transport-neutral and is NOT yet wired to Xbox USB or XNet.
 */
#ifndef XB_PACKET_QUEUE_H
#define XB_PACKET_QUEUE_H

#include <stdint.h>
#include <stddef.h>

#define XB_PACKET_QUEUE_CAPACITY 32u
#define XB_PACKET_QUEUE_MASK (XB_PACKET_QUEUE_CAPACITY - 1u)
#define XB_PACKET_MAX_BYTES 1536u

typedef struct {
    uint16_t length;
    uint8_t bytes[XB_PACKET_MAX_BYTES];
} xb_packet_slot;

typedef struct {
    /* head is written only by the producer; tail only by the consumer. */
    uint32_t head;
    uint32_t tail;
    uint32_t dropped_packets;
    /* Reservation state is private to its owning side of the SPSC queue. */
    uint32_t write_reserved;
    uint32_t write_reserve_head;
    uint32_t read_reserved;
    uint32_t read_reserve_tail;
    xb_packet_slot slots[XB_PACKET_QUEUE_CAPACITY];
} xb_packet_queue;

static inline void xb_packet_queue_init(xb_packet_queue *queue)
{
    uint32_t i;
    if (queue == NULL) return;
    __atomic_store_n(&queue->head, 0u, __ATOMIC_RELAXED);
    __atomic_store_n(&queue->tail, 0u, __ATOMIC_RELAXED);
    __atomic_store_n(&queue->dropped_packets, 0u, __ATOMIC_RELAXED);
    queue->write_reserved = 0u;
    queue->write_reserve_head = 0u;
    queue->read_reserved = 0u;
    queue->read_reserve_tail = 0u;
    for (i = 0u; i < XB_PACKET_QUEUE_CAPACITY; ++i)
        queue->slots[i].length = 0u;
}

/* Producer only: reserve a writable slot. Fill it directly, then commit its length. */
static inline int xb_packet_queue_reserve_write(xb_packet_queue *queue,
                                                uint8_t **packet_out,
                                                uint32_t *capacity_out)
{
    uint32_t head, tail;
    if (packet_out != NULL) *packet_out = NULL;
    if (capacity_out != NULL) *capacity_out = 0u;
    if (queue == NULL || packet_out == NULL || capacity_out == NULL ||
        queue->write_reserved != 0u)
        return 0;

    head = __atomic_load_n(&queue->head, __ATOMIC_RELAXED);
    tail = __atomic_load_n(&queue->tail, __ATOMIC_ACQUIRE);
    if ((uint32_t)(head - tail) >= XB_PACKET_QUEUE_CAPACITY) {
        /* Saturate diagnostics rather than wrapping after 2^32 drops. */
        {
            uint32_t dropped = __atomic_load_n(&queue->dropped_packets, __ATOMIC_RELAXED);
            while (dropped != UINT32_MAX &&
                   !__atomic_compare_exchange_n(&queue->dropped_packets, &dropped,
                                                dropped + 1u, 1,
                                                __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {
                /* compare_exchange refreshes dropped on failure */
            }
        }
        return 0;
    }

    queue->write_reserved = 1u;
    queue->write_reserve_head = head;
    *packet_out = queue->slots[head & XB_PACKET_QUEUE_MASK].bytes;
    *capacity_out = XB_PACKET_MAX_BYTES;
    return 1;
}

/* Producer only: publish a reserved packet after its bytes are fully written. */
static inline int xb_packet_queue_commit_write(xb_packet_queue *queue, uint32_t length)
{
    uint32_t head;
    if (queue == NULL || queue->write_reserved == 0u)
        return 0;
    if (length == 0u || length > XB_PACKET_MAX_BYTES || length > UINT16_MAX) {
        queue->write_reserved = 0u;
        return 0;
    }
    head = queue->write_reserve_head;
    queue->slots[head & XB_PACKET_QUEUE_MASK].length = (uint16_t)length;
    __atomic_store_n(&queue->head, head + 1u, __ATOMIC_RELEASE);
    queue->write_reserved = 0u;
    return 1;
}

/* Producer only: abandon a reservation after a failed/short transport operation. */
static inline void xb_packet_queue_cancel_write(xb_packet_queue *queue)
{
    if (queue != NULL) queue->write_reserved = 0u;
}

/* Consumer only: borrow the next packet without copying it; release it when finished. */
static inline int xb_packet_queue_peek_read(xb_packet_queue *queue,
                                            const uint8_t **packet_out,
                                            uint32_t *length_out)
{
    uint32_t head, tail, length;
    if (packet_out != NULL) *packet_out = NULL;
    if (length_out != NULL) *length_out = 0u;
    if (queue == NULL || packet_out == NULL || length_out == NULL ||
        queue->read_reserved != 0u)
        return 0;

    tail = __atomic_load_n(&queue->tail, __ATOMIC_RELAXED);
    head = __atomic_load_n(&queue->head, __ATOMIC_ACQUIRE);
    if (tail == head)
        return 0;

    length = queue->slots[tail & XB_PACKET_QUEUE_MASK].length;
    if (length == 0u || length > XB_PACKET_MAX_BYTES) {
        /* Corrupt slot: discard it so later packets are not blocked forever. Consumer-only write. */
        __atomic_store_n(&queue->tail, tail + 1u, __ATOMIC_RELEASE);
        return 0;
    }
    queue->read_reserved = 1u;
    queue->read_reserve_tail = tail;
    *packet_out = queue->slots[tail & XB_PACKET_QUEUE_MASK].bytes;
    *length_out = length;
    return 1;
}

/* Consumer only: finish using a packet borrowed by peek_read(). */
static inline int xb_packet_queue_release_read(xb_packet_queue *queue)
{
    uint32_t tail;
    if (queue == NULL || queue->read_reserved == 0u)
        return 0;
    tail = queue->read_reserve_tail;
    __atomic_store_n(&queue->tail, tail + 1u, __ATOMIC_RELEASE);
    queue->read_reserved = 0u;
    return 1;
}

/* Consumer only: keep the packet queued and abandon the borrowed pointer. */
static inline void xb_packet_queue_cancel_read(xb_packet_queue *queue)
{
    if (queue != NULL) queue->read_reserved = 0u;
}

/* Copying convenience wrapper. For maximum throughput, use reserve/commit and peek/release. */
static inline int xb_packet_queue_push(xb_packet_queue *queue,
                                       const void *packet, uint32_t length)
{
    uint8_t *destination;
    uint32_t capacity, i;
    const uint8_t *source = (const uint8_t *)packet;
    if (queue == NULL || packet == NULL || length == 0u || length > XB_PACKET_MAX_BYTES)
        return 0;
    if (!xb_packet_queue_reserve_write(queue, &destination, &capacity))
        return 0;
    if (length > capacity) {
        xb_packet_queue_cancel_write(queue);
        return 0;
    }
    for (i = 0u; i < length; ++i)
        destination[i] = source[i];
    return xb_packet_queue_commit_write(queue, length);
}

/* Copying convenience wrapper. Too-small output leaves the packet queued. */
static inline int xb_packet_queue_pop(xb_packet_queue *queue,
                                      void *destination, uint32_t capacity,
                                      uint32_t *length_out)
{
    const uint8_t *source;
    uint32_t length, i;
    uint8_t *destination_bytes = (uint8_t *)destination;
    if (length_out != NULL) *length_out = 0u;
    if (queue == NULL || destination == NULL || length_out == NULL)
        return 0;
    if (!xb_packet_queue_peek_read(queue, &source, &length))
        return 0;
    if (capacity < length) {
        xb_packet_queue_cancel_read(queue);
        return 0;
    }
    for (i = 0u; i < length; ++i)
        destination_bytes[i] = source[i];
    *length_out = length;
    return xb_packet_queue_release_read(queue);
}

static inline uint32_t xb_packet_queue_dropped(const xb_packet_queue *queue)
{
    if (queue == NULL) return 0u;
    return __atomic_load_n(&queue->dropped_packets, __ATOMIC_RELAXED);
}

static inline uint32_t xb_packet_queue_count(const xb_packet_queue *queue)
{
    uint32_t head, tail, count;
    if (queue == NULL) return 0u;
    /* Read tail first: a concurrent consumer may advance it after this
     * snapshot, but this ordering cannot underflow into a false-full count. */
    tail = __atomic_load_n(&queue->tail, __ATOMIC_ACQUIRE);
    head = __atomic_load_n(&queue->head, __ATOMIC_ACQUIRE);
    count = (uint32_t)(head - tail);
    return count > XB_PACKET_QUEUE_CAPACITY ? XB_PACKET_QUEUE_CAPACITY : count;
}

#endif
