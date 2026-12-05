#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../src/core/xb_rate.h"

static void test_baseline_and_exact_rate(void)
{
    xb_rate_sample s = {0u, 0u, 0u, 0u};
    xb_rate_result r = xb_rate_update(&s, 1000u, 2000u, 100u);
    assert(!r.valid);
    r = xb_rate_update(&s, 1125u, 2250u, 200u);
    assert(r.valid && r.rx_mbps_x1000 == 10u && r.tx_mbps_x1000 == 20u);
}

static void test_zero_elapsed_and_idle(void)
{
    xb_rate_sample s = {0u, 0u, 0u, 0u};
    xb_rate_result r = xb_rate_update(&s, 100u, 100u, 10u);
    assert(!r.valid);
    r = xb_rate_update(&s, 200u, 300u, 10u);
    assert(!r.valid);
    r = xb_rate_update(&s, 200u, 300u, 110u);
    assert(r.valid && r.rx_mbps_x1000 == 0u && r.tx_mbps_x1000 == 0u);
}

static void test_counter_rollback(void)
{
    xb_rate_sample s = {0u, 0u, 0u, 0u};
    xb_rate_result r = xb_rate_update(&s, 1000u, 2000u, 0u);
    assert(!r.valid);
    r = xb_rate_update(&s, 10u, 20u, 100u);
    assert(!r.valid);
    r = xb_rate_update(&s, 135u, 270u, 200u);
    assert(r.valid && r.rx_mbps_x1000 == 10u && r.tx_mbps_x1000 == 20u);
}

static void test_tick_wrap(void)
{
    xb_rate_sample s = {0u, 0u, 0u, 0u};
    xb_rate_result r = xb_rate_update(&s, 0u, 0u, UINT32_MAX - 49u);
    assert(!r.valid);
    r = xb_rate_update(&s, 125u, 250u, 50u);
    assert(r.valid && r.rx_mbps_x1000 == 10u && r.tx_mbps_x1000 == 20u);
}

static void test_fractional_rounding_and_large_rates(void)
{
    xb_rate_sample s = {0u, 0u, 0u, 0u};
    xb_rate_result r = xb_rate_update(&s, 0u, 0u, 1u);
    assert(!r.valid);
    r = xb_rate_update(&s, 1u, 2u, 4u);
    assert(r.valid && r.rx_mbps_x1000 == 2u && r.tx_mbps_x1000 == 5u);
    assert(xb_rate_milli_mbps(UINT64_C(125000000), 1000u) == 1000000u);
    assert(xb_rate_milli_mbps(UINT64_MAX, 1u) == UINT32_MAX);
}

static void test_reset_and_null(void)
{
    xb_rate_sample s = {1u, 2u, 3u, 1u};
    xb_rate_result r;
    xb_rate_reset(&s);
    assert(!s.valid && s.rx_bytes == 0u && s.tx_bytes == 0u && s.tick_ms == 0u);
    r = xb_rate_update(0, 1u, 1u, 1u);
    assert(!r.valid);
    xb_rate_reset(0);
    assert(xb_rate_milli_mbps(100u, 0u) == 0u);
}

int main(void)
{
    test_baseline_and_exact_rate();
    test_zero_elapsed_and_idle();
    test_counter_rollback();
    test_tick_wrap();
    test_fractional_rounding_and_large_rates();
    test_reset_and_null();
    puts("rate tests: 6 groups passed");
    return 0;
}
