#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/core/xb_packet_queue.h"

static void test_fifo_and_wrap(void)
{
    xb_packet_queue q;
    uint8_t in[64], out[64];
    uint32_t length, n, i;
    xb_packet_queue_init(&q);
    for (n = 0u; n < 1000u; ++n) {
        for (i = 0u; i < sizeof in; ++i) in[i] = (uint8_t)(n + i);
        assert(xb_packet_queue_push(&q, in, sizeof in));
        memset(out, 0, sizeof out);
        assert(xb_packet_queue_pop(&q, out, sizeof out, &length));
        assert(length == sizeof in);
        assert(memcmp(in, out, sizeof in) == 0);
    }
    assert(xb_packet_queue_count(&q) == 0u);
}

static void test_full_and_drop_policy(void)
{
    xb_packet_queue q;
    uint8_t packet[32] = {0};
    uint8_t out[32];
    uint32_t length, i;
    xb_packet_queue_init(&q);
    for (i = 0u; i < XB_PACKET_QUEUE_CAPACITY; ++i) {
        packet[0] = (uint8_t)i;
        assert(xb_packet_queue_push(&q, packet, sizeof packet));
    }
    assert(xb_packet_queue_count(&q) == XB_PACKET_QUEUE_CAPACITY);
    assert(!xb_packet_queue_push(&q, packet, sizeof packet));
    assert(xb_packet_queue_dropped(&q) == 1u);
    __atomic_store_n(&q.dropped_packets, UINT32_MAX, __ATOMIC_RELAXED);
    assert(!xb_packet_queue_push(&q, packet, sizeof packet));
    assert(xb_packet_queue_dropped(&q) == UINT32_MAX);
    __atomic_store_n(&q.dropped_packets, 1u, __ATOMIC_RELAXED);
    for (i = 0u; i < XB_PACKET_QUEUE_CAPACITY; ++i) {
        assert(xb_packet_queue_pop(&q, out, sizeof out, &length));
        assert(length == sizeof out && out[0] == (uint8_t)i);
    }
    assert(!xb_packet_queue_pop(&q, out, sizeof out, &length));
    assert(length == 0u);
}

static void test_bounds_and_nulls(void)
{
    xb_packet_queue q;
    uint8_t packet[XB_PACKET_MAX_BYTES + 1u] = {0};
    uint8_t out[XB_PACKET_MAX_BYTES];
    uint32_t length = 99u;
    xb_packet_queue_init(&q);
    assert(!xb_packet_queue_push(&q, packet, 0u));
    assert(!xb_packet_queue_push(&q, packet, XB_PACKET_MAX_BYTES + 1u));
    assert(!xb_packet_queue_push(&q, NULL, 10u));
    assert(!xb_packet_queue_push(NULL, packet, 10u));
    assert(!xb_packet_queue_pop(&q, out, sizeof out, NULL));
    assert(!xb_packet_queue_pop(&q, NULL, sizeof out, &length));
    assert(!xb_packet_queue_pop(NULL, out, sizeof out, &length));
    assert(length == 0u);
    assert(xb_packet_queue_count(NULL) == 0u);
    assert(xb_packet_queue_dropped(NULL) == 0u);
}

static void test_short_destination_does_not_consume(void)
{
    xb_packet_queue q;
    uint8_t packet[128], out[128];
    uint32_t length;
    memset(packet, 0xA5, sizeof packet);
    xb_packet_queue_init(&q);
    assert(xb_packet_queue_push(&q, packet, sizeof packet));
    assert(!xb_packet_queue_pop(&q, out, 32u, &length));
    assert(xb_packet_queue_count(&q) == 1u);
    assert(xb_packet_queue_pop(&q, out, sizeof out, &length));
    assert(length == sizeof packet && memcmp(packet, out, sizeof packet) == 0);
}

static void test_index_wrap(void)
{
    xb_packet_queue q;
    uint8_t packet[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t out[8];
    uint32_t length, i;
    xb_packet_queue_init(&q);
    /* Exercise unsigned index wrap without requiring billions of operations. */
    __atomic_store_n(&q.head, UINT32_MAX - 3u, __ATOMIC_RELAXED);
    __atomic_store_n(&q.tail, UINT32_MAX - 3u, __ATOMIC_RELAXED);
    for (i = 0u; i < XB_PACKET_QUEUE_CAPACITY; ++i)
        assert(xb_packet_queue_push(&q, packet, sizeof packet));
    assert(xb_packet_queue_count(&q) == XB_PACKET_QUEUE_CAPACITY);
    for (i = 0u; i < XB_PACKET_QUEUE_CAPACITY; ++i) {
        assert(xb_packet_queue_pop(&q, out, sizeof out, &length));
        assert(length == sizeof packet && memcmp(packet, out, sizeof packet) == 0);
    }
    assert(xb_packet_queue_count(&q) == 0u);
}

static void test_zero_copy_reservations(void)
{
    xb_packet_queue q;
    uint8_t *write_buffer, *second_write_buffer;
    const uint8_t *read_buffer;
    uint32_t capacity, second_capacity, length, i;
    xb_packet_queue_init(&q);
    assert(xb_packet_queue_reserve_write(&q, &write_buffer, &capacity));
    assert(write_buffer != NULL && capacity == XB_PACKET_MAX_BYTES);
    assert(!xb_packet_queue_reserve_write(&q, &second_write_buffer, &second_capacity));
    for (i = 0u; i < 96u; ++i) write_buffer[i] = (uint8_t)(i ^ 0x5Au);
    assert(xb_packet_queue_commit_write(&q, 96u));
    assert(!xb_packet_queue_commit_write(&q, 96u));

    assert(xb_packet_queue_peek_read(&q, &read_buffer, &length));
    assert(read_buffer != NULL && length == 96u);
    {
        const uint8_t *second_read_buffer;
        uint32_t second_length;
        assert(!xb_packet_queue_peek_read(&q, &second_read_buffer, &second_length));
    }
    for (i = 0u; i < length; ++i)
        assert(read_buffer[i] == (uint8_t)(i ^ 0x5Au));
    assert(xb_packet_queue_release_read(&q));
    assert(!xb_packet_queue_release_read(&q));
    assert(xb_packet_queue_count(&q) == 0u);

    assert(xb_packet_queue_reserve_write(&q, &write_buffer, &capacity));
    assert(!xb_packet_queue_commit_write(&q, 0u));
    assert(xb_packet_queue_count(&q) == 0u);
    assert(xb_packet_queue_reserve_write(&q, &write_buffer, &capacity));
    xb_packet_queue_cancel_write(&q);
    assert(!xb_packet_queue_commit_write(&q, 12u));
}

int main(void)
{
    test_fifo_and_wrap();
    test_full_and_drop_policy();
    test_bounds_and_nulls();
    test_short_destination_does_not_consume();
    test_index_wrap();
    test_zero_copy_reservations();
    puts("packet queue tests: 6 groups passed");
    return 0;
}
