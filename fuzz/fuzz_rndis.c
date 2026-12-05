/* libFuzzer target: untrusted RNDIS control responses and bulk-IN packet streams. */
#include <stddef.h>
#include <stdint.h>
#include "../src/core/xb_rndis.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    xb_rndis_init_c ic; xb_rndis_query_c qc; xb_rndis_simple_c sc; xb_rndis_reset_c rc;
    xb_rndis_frame fr; size_t pos = 0; uint32_t u;
    xb_rndis_parse_init_c(data, size, &ic);
    xb_rndis_parse_query_c(data, size, &qc);
    xb_rndis_parse_set_c(data, size, &sc);
    xb_rndis_parse_keepalive_c(data, size, &sc);
    xb_rndis_parse_keepalive(data, size, &u);
    xb_rndis_parse_reset_c(data, size, &rc);
    xb_rndis_parse_indicate(data, size, &u);
    while (xb_rndis_next_packet(data, size, &pos, 1518, &fr) == XB_OK) {
        if (fr.frame < data || fr.frame + fr.frame_len > data + size) __builtin_trap();
    }
    return 0;
}
