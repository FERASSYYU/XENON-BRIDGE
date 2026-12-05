#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <sched.h>
#include "../src/core/xb_packet_queue.h"

#define PRODUCER_ITEMS 300000u

typedef struct {
    xb_packet_queue queue;
    uint32_t producer_done;
    uint32_t consumed;
    uint32_t last_sequence;
} test_context;

static void *producer_thread(void *opaque)
{
    test_context *ctx = (test_context *)opaque;
    uint32_t sequence;
    for (sequence = 1u; sequence <= PRODUCER_ITEMS; ++sequence) {
        uint32_t packet[4];
        packet[0] = sequence;
        packet[1] = ~sequence;
        packet[2] = sequence ^ UINT32_C(0xA5A55A5A);
        packet[3] = sequence + UINT32_C(0x13579BDF);
        (void)xb_packet_queue_push(&ctx->queue, packet, sizeof packet);
    }
    __atomic_store_n(&ctx->producer_done, 1u, __ATOMIC_RELEASE);
    return NULL;
}

static void *consumer_thread(void *opaque)
{
    test_context *ctx = (test_context *)opaque;
    uint32_t packet[4];
    uint32_t length;
    for (;;) {
        if (xb_packet_queue_pop(&ctx->queue, packet, sizeof packet, &length)) {
            assert(length == sizeof packet);
            assert(packet[1] == ~packet[0]);
            assert(packet[2] == (packet[0] ^ UINT32_C(0xA5A55A5A)));
            assert(packet[3] == packet[0] + UINT32_C(0x13579BDF));
            assert(packet[0] > ctx->last_sequence);
            ctx->last_sequence = packet[0];
            ++ctx->consumed;
        } else if (__atomic_load_n(&ctx->producer_done, __ATOMIC_ACQUIRE) &&
                   xb_packet_queue_count(&ctx->queue) == 0u) {
            break;
        } else {
            sched_yield();
        }
    }
    return NULL;
}

int main(void)
{
    test_context ctx;
    pthread_t producer, consumer;
    ctx.producer_done = 0u;
    ctx.consumed = 0u;
    ctx.last_sequence = 0u;
    xb_packet_queue_init(&ctx.queue);
    assert(pthread_create(&producer, NULL, producer_thread, &ctx) == 0);
    assert(pthread_create(&consumer, NULL, consumer_thread, &ctx) == 0);
    assert(pthread_join(producer, NULL) == 0);
    assert(pthread_join(consumer, NULL) == 0);
    assert(ctx.consumed > 0u);
    assert(ctx.consumed <= PRODUCER_ITEMS);
    assert(xb_packet_queue_count(&ctx.queue) == 0u);
    assert(xb_packet_queue_dropped(&ctx.queue) + ctx.consumed == PRODUCER_ITEMS);
    printf("packet queue concurrency: %u delivered, %u dropped\n",
           ctx.consumed, xb_packet_queue_dropped(&ctx.queue));
    return 0;
}
