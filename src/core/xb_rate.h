/*
 * XENON-BRIDGE: monotonic traffic-rate helpers.
 * Rates are returned in milli-megabits/second (1000 == 1.000 Mbps).
 * Only counter deltas and monotonic milliseconds are used; no synthetic rate.
 */
#ifndef XB_RATE_H
#define XB_RATE_H
#include <stdint.h>

typedef struct {
    uint64_t rx_bytes;
    uint64_t tx_bytes;
    uint32_t tick_ms;
    uint8_t valid;
} xb_rate_sample;

typedef struct {
    uint32_t rx_mbps_x1000;
    uint32_t tx_mbps_x1000;
    uint8_t valid;
} xb_rate_result;

static inline void xb_rate_reset(xb_rate_sample *sample)
{
    if (sample == 0) return;
    sample->rx_bytes = 0u;
    sample->tx_bytes = 0u;
    sample->tick_ms = 0u;
    sample->valid = 0u;
}

/* Saturating conversion avoids overflowing delta*8 for very large counters. */
static inline uint32_t xb_rate_milli_mbps(uint64_t delta_bytes, uint32_t elapsed_ms)
{
    uint64_t whole, remainder, scaled;
    if (elapsed_ms == 0u) return 0u;
    whole = delta_bytes / (uint64_t)elapsed_ms;
    remainder = delta_bytes % (uint64_t)elapsed_ms;
    if (whole > (uint64_t)(UINT32_MAX / 8u)) return UINT32_MAX;
    scaled = whole * 8u + (remainder * 8u) / (uint64_t)elapsed_ms;
    return scaled > UINT32_MAX ? UINT32_MAX : (uint32_t)scaled;
}

/* First call establishes baseline. Unsigned tick subtraction handles one
 * uint32 millisecond wrap. Counter rollback resets the baseline and emits no rate. */
static inline xb_rate_result xb_rate_update(
    xb_rate_sample *sample, uint64_t rx_bytes, uint64_t tx_bytes, uint32_t tick_ms)
{
    xb_rate_result out = {0u, 0u, 0u};
    uint32_t elapsed;
    if (sample == 0) return out;
    if (sample->valid == 0u) {
        sample->rx_bytes = rx_bytes;
        sample->tx_bytes = tx_bytes;
        sample->tick_ms = tick_ms;
        sample->valid = 1u;
        return out;
    }
    elapsed = (uint32_t)(tick_ms - sample->tick_ms);
    if (elapsed == 0u || rx_bytes < sample->rx_bytes || tx_bytes < sample->tx_bytes) {
        sample->rx_bytes = rx_bytes;
        sample->tx_bytes = tx_bytes;
        sample->tick_ms = tick_ms;
        return out;
    }
    out.rx_mbps_x1000 = xb_rate_milli_mbps(rx_bytes - sample->rx_bytes, elapsed);
    out.tx_mbps_x1000 = xb_rate_milli_mbps(tx_bytes - sample->tx_bytes, elapsed);
    out.valid = 1u;
    sample->rx_bytes = rx_bytes;
    sample->tx_bytes = tx_bytes;
    sample->tick_ms = tick_ms;
    return out;
}
#endif
